// ui_form.cpp — v11 (x10): motor cekirdegi — agac islemleri, geri al,
// serilestirme/kalici kayit, varyant yerlesimleri, ornek olaylari.
#include "ui_form_internal.h"
#include <fstream>
#include <sstream>
#include <algorithm>

namespace ui_form {

FormState g_fs;
FormCtx g_ctx;

// ---------------------------------------------------------------- yardimcilar
FNode* N(int id) {
    for (auto& n : g_fs.nodes) if (n.id == id) return &n;
    return nullptr;
}
static FNode* NParent(FNode* n) { return n && n->parent >= 0 ? N(n->parent) : nullptr; }

int NewNode(FKind kind) {
    FNode n;
    n.id = g_fs.nidSeq++;
    n.kind = kind;
    g_fs.nodes.push_back(n);
    return g_fs.nodes.back().id;
}

FTab* T(int uid) {
    for (auto& t : g_fs.tabs) if (t.uid == uid) return &t;
    return nullptr;
}

int TabSlot(int uid) { FTab* t = T(uid); return t ? t->slot : -1; }

int NodeOfTab(int uid) {
    for (auto& n : g_fs.nodes)
        if (n.kind == FK_GROUP)
            for (int id : n.tabs) if (id == uid) return n.id;
    return -1;
}

bool TabInFloat(int uid) {
    for (auto& f : g_fs.floats) if (f.uid == uid && f.open) return true;
    return false;
}

int GroupCount() {
    int c = 0;
    for (auto& n : g_fs.nodes) if (n.kind == FK_GROUP) c++;
    return c;
}

int PanelIndexOf(int nodeId) {
    int i = 0;
    for (auto& n : g_fs.nodes) {
        if (n.id == nodeId) return i;
        if (n.kind == FK_GROUP) i++;
    }
    return -1;
}

// ---------------------------------------------------------------- geri al
void PushUndo() {
    if (!g_fs.undoEnabled) return;
    g_fs.undo.push_back(SerializeLayout());
    if (g_fs.undo.size() > 50) g_fs.undo.erase(g_fs.undo.begin());
}

// ---------------------------------------------------------------- agac isleri
// bir cocugu parent'inda yeniId ile degistirir.
// x10-duzeltme-7: artik ID tabanli — g_fs.nodes vektoru NewNode/EraseNode
// ile buyuyup kuculdugunde TUM FNode* isaretcileri gecerligini yitirir
// (realloc/shift). Bu motorun "2 disasm'i bolup birini kapatinca her sey
// kapaniyordu" cokusunun kokuydu: SplitGroup, CollapseSplits, RemoveFromStrip
// ve MergeAllInto isaretcileri mutasyon arasinda tutuyordu.
static void ReplaceChild(int parentId, int oldId, int newId) {
    FNode* pa = N(parentId);
    if (!pa) { g_fs.root = newId; N(newId)->parent = -1; return; }
    if (pa->a == oldId) pa->a = newId;
    if (pa->b == oldId) pa->b = newId;
    N(newId)->parent = parentId;
}

// tek cocuklu bolmeyi kalinlastir (split -> cocugun kendisi)
static void CollapseSplits(int nodeId) {
    if (nodeId < 0) return;
    FNode* n = N(nodeId);
    if (!n || n->kind == FK_GROUP) return;
    // once cocuklari duzelt (alttan yukari) — id ile (asagi indikce silme olabilir)
    int ca = n->a, cb = n->b;
    if (ca >= 0) CollapseSplits(ca);
    if (cb >= 0) CollapseSplits(cb);
    n = N(nodeId);
    if (!n) return;                    // cocuk isleri sirasinda bu da silindi
    int paId = n->parent;
    int alive = -1;
    if (n->a >= 0 && N(n->a)) alive = n->a;
    else if (n->b >= 0 && N(n->b)) alive = n->b;
    if (alive < 0) { // iki cocuk da bos: dugumu sil
        if (paId >= 0) {
            FNode* pa = N(paId);
            if (pa) { if (pa->a == nodeId) pa->a = -1; if (pa->b == nodeId) pa->b = -1; }
        } else if (g_fs.root == nodeId) g_fs.root = -1;
        EraseNode(nodeId);
        CollapseSplits(paId);          // id: EraseNode sonrasi guvenli
        return;
    }
    if (n->a < 0 || n->b < 0) { // tek cocuk: split'tan kurtul
        ReplaceChild(paId, nodeId, alive);
        EraseNode(nodeId);
        CollapseSplits(paId);
    }
}

void EraseNode(int id) {
    for (auto it = g_fs.nodes.begin(); it != g_fs.nodes.end(); ++it)
        if (it->id == id) { g_fs.nodes.erase(it); return; }
}

// ---- x10-duzeltme-1: ertelenmis mutasyon kuyrugu --------------------------
// Render dongusunun icinde (dugum vektoru uzerinde) mutasyon YAPILAMAZ: X ile
// kapatma ortasinda grup silinirse dongu bos gostericiyle devam eder —
// paneller kaybolur, budama yarim kalir. Butun tiklama mutasyonlari Post()
// ile kuyruga atilir ve render+surukleme bittikten sonra uygulanir.
void Post(std::function<void()> fn) {
    g_fs.pending.push_back(std::move(fn));
}
void RunPending() {
    if (g_fs.pending.empty()) return;
    std::vector<std::function<void()>> v = std::move(g_fs.pending);
    g_fs.pending.clear();
    for (auto& f : v) f();
}

// dugumu parent'indan koparip havuzdan siler (HealTree yardimcisi)
static void DetachNodeFromTree(int id) {
    FNode* n = N(id);
    if (!n) return;
    FNode* pa = n->parent >= 0 ? N(n->parent) : nullptr;
    if (pa) {
        if (pa->a == id) pa->a = -1;
        if (pa->b == id) pa->b = -1;
    } else if (g_fs.root == id) {
        g_fs.root = -1;
    }
    EraseNode(id);
}

// ---- x10-duzeltme-3: agac kendini onarimi ---------------------------------
// Her karenin basinda calisir: bos grup kaldir, tek cocuklu/ikisi bos bolmeyi
// cocuga indir, kokten erisilemeyen yetimi at, oranlari makul aralikta tut.
// Bylece kapanan sekmenin yeri ANINDA kardes panele gecer; hortlak bolme
// (kapanan tabin boslugu) kalmaz — "bos yere kadar buyuyememe" hatasinin
// kok tedavisi.
void HealTree() {
    // olu yuzen kayitlari (sekmesi kalmayan)
    for (auto it = g_fs.floats.begin(); it != g_fs.floats.end(); ) {
        if (!it->open || !T(it->uid)) it = g_fs.floats.erase(it);
        else ++it;
    }
    for (int pass = 0; pass < 8; pass++) {
        bool changed = false;
        // bos gruplar (kok bos kalabilir: "bos panel" gosterilir)
        for (size_t i = 0; i < g_fs.nodes.size(); ) {
            FNode& n = g_fs.nodes[i];
            if (n.kind == FK_GROUP && n.tabs.empty() && n.id != g_fs.root) {
                DetachNodeFromTree(n.id);
                changed = true;
                continue;               // vektor kuculdu: ayni indekste devam
            }
            ++i;
        }
        // tek cocuklu / ikisi de bos bolmeler
        for (size_t i = 0; i < g_fs.nodes.size(); ) {
            FNode& n = g_fs.nodes[i];
            if (n.kind != FK_GROUP) {
                bool hasA = n.a >= 0 && N(n.a);
                bool hasB = n.b >= 0 && N(n.b);
                if (!hasA && !hasB) {
                    DetachNodeFromTree(n.id);
                    changed = true;
                    continue;
                }
                if (hasA != hasB) {
                    int alive = hasA ? n.a : n.b;
                    ReplaceChild(n.parent, n.id, alive);
                    EraseNode(n.id);
                    changed = true;
                    continue;
                }
            }
            ++i;
        }
        // kokten erisilemeyen yetimler
        std::vector<int> keep;
        std::vector<int> st;
        if (g_fs.root >= 0) st.push_back(g_fs.root);
        while (!st.empty()) {
            int id = st.back(); st.pop_back();
            FNode* n = N(id);
            if (!n) continue;
            keep.push_back(id);
            if (n->kind != FK_GROUP) { st.push_back(n->a); st.push_back(n->b); }
        }
        for (size_t i = 0; i < g_fs.nodes.size(); ) {
            int id = g_fs.nodes[i].id;
            bool found = false;
            for (int k : keep) if (k == id) { found = true; break; }
            if (!found && id != g_fs.root) {
                g_fs.nodes.erase(g_fs.nodes.begin() + (long)i);
                changed = true;
                continue;
            }
            ++i;
        }
        if (!changed) break;
    }
    // oran klamplari (min %5 / maks %95: serit hep gorunur kalir)
    for (auto& n : g_fs.nodes) {
        if (n.kind != FK_GROUP) {
            if (n.ratio < 0.05f) n.ratio = 0.05f;
            if (n.ratio > 0.95f) n.ratio = 0.95f;
        }
    }
    // kok gecerliligi
    if (g_fs.root < 0 || !N(g_fs.root)) {
        g_fs.root = -1;
        for (auto& n : g_fs.nodes) {
            if (n.parent < 0 || !N(n.parent)) { g_fs.root = n.id; n.parent = -1; break; }
        }
    }
    if (g_fs.root < 0 || !N(g_fs.root)) g_fs.root = NewNode(FK_GROUP);
    // buyutme hedefi olmusssa kaldir
    if (g_fs.maxNode >= 0 && !N(g_fs.maxNode)) g_fs.maxNode = -1;
}

// seritten cikar (sekme havuzda kalir; yuzene/split'e hazir)
static void RemoveFromStrip(int uid) {
    int gid = NodeOfTab(uid);
    if (gid < 0) return;
    FNode* g = N(gid);
    auto it = std::find(g->tabs.begin(), g->tabs.end(), uid);
    if (it != g->tabs.end()) g->tabs.erase(it);
    if (g->active == uid) g->active = g->tabs.empty() ? -1 : g->tabs.back();
    if (g->tabs.empty()) {
        // bos grup: bolmeleri kalinlastir (parent ID'sini once sakla:
        // EraseNode vektoru kaydirir, isaretci sonra baska dugume bakar)
        int paId = g->parent;
        if (paId >= 0) {
            FNode* pa = N(paId);
            if (pa) { if (pa->a == gid) pa->a = -1; if (pa->b == gid) pa->b = -1; }
        } else g_fs.root = -1;
        EraseNode(gid);
        CollapseSplits(paId);
        if (g_fs.root < 0 && g_fs.nodes.empty()) {
            // tum agac bitti: bos bir grup kur
            g_fs.root = NewNode(FK_GROUP);
        }
    }
}

// yuzen kaydini sil
void EraseFloat(int uid) {
    for (auto it = g_fs.floats.begin(); it != g_fs.floats.end(); ++it)
        if (it->uid == uid) { g_fs.floats.erase(it); return; }
}

void DetachTab(int uid, ImVec2 pos) {
    FTab* t = T(uid);
    if (!t || t->pinned) return;
    PushUndo();
    RemoveFromStrip(uid);
    if (TabInFloat(uid)) return;      // zaten yuzen (konum guncellenmis olur)
    FFloat f;
    f.uid = uid;
    f.pos = pos;
    f.size = ImVec2(430, 300);
    f.open = true;
    g_fs.floats.push_back(f);
    snprintf(g_fs.hint, sizeof g_fs.hint, "sekme koparildi -> yuzen pencere (basligini hedefe surukle: geri tak)");
}

void InsertTab(int uid, int groupId, int idx) {
    if (groupId < 0) return;
    FTab* t = T(uid);
    if (!t) return;
    // x10-duzeltme-5: sekmesini KENDI panelinin icerigine/seridine birakmak
    // artik no-op. Eskiden sirasi soyleydi: RemoveFromStrip → panel budaņir →
    // "hedef yok" → kok tek gruba DEGISIRDI → diger tum paneller silinirdi
    // ("her sey kapandi, ortada bos panel" hatasinin koku).
    FNode* gpre = N(groupId);
    if (gpre && gpre->kind == FK_GROUP && gpre->tabs.size() == 1 && gpre->tabs[0] == uid) {
        snprintf(g_fs.hint, sizeof g_fs.hint, "sekme zaten bu panelde");
        return;
    }
    bool fromFloat = TabInFloat(uid);
    PushUndo();
    RemoveFromStrip(uid);
    if (fromFloat) EraseFloat(uid);
    // hedef kaynagin koparilmasiyle yok olduysa: agac ASLA silinmez —
    // kokteki ilk gruba iner (id ile yeniden bak, gecici isaretci kullanma)
    FNode* g = N(groupId);
    if (g && g->kind != FK_GROUP) g = N(g->a >= 0 ? g->a : g->b);
    if (!g) {
        g = N(g_fs.root);
        while (g && g->kind != FK_GROUP) g = N(g->a >= 0 ? g->a : g->b);
    }
    if (!g) { // agacta tek bir grup bile kalmadi (gercekten bos): yeni kok
        g_fs.root = NewNode(FK_GROUP);
        g = N(g_fs.root);
    }
    if (idx < 0 || idx > (int)g->tabs.size()) idx = (int)g->tabs.size();
    g->tabs.insert(g->tabs.begin() + idx, uid);
    g->active = uid;
    snprintf(g_fs.hint, sizeof g_fs.hint, fromFloat
        ? "yuzen pencere geri takildi (sekmeler arasina)"
        : "sekme yerlestirildi: %s", t->title.c_str());
}

void SplitGroup(int groupId, int uid, int zone) {
    FTab* t = T(uid);
    if (!t || zone < 1 || zone > 4) { if (zone == 0) InsertTab(uid, groupId, -1); return; }
    // x10-duzeltme-5: kendi panelinin TEK sekmesini kendi panelinin kenarina
    // birakmak gorsel degisiklik uretmez (kaynak budaņir, bolme coker) —
    // no-op. (Surukleme tarafinda zone=0 korumasi da var; bu belt&braces.)
    {
        FNode* src = N(groupId);
        if (src && src->kind == FK_GROUP && src->tabs.size() == 1 && src->tabs[0] == uid
            && !TabInFloat(uid)) {
            snprintf(g_fs.hint, sizeof g_fs.hint, "tek sekme zaten bu paneli kapliyor");
            return;
        }
    }
    PushUndo();
    bool fromFloat = TabInFloat(uid);
    RemoveFromStrip(uid);
    if (fromFloat) EraseFloat(uid);
    // x10-duzeltme-7: bundan sonra yalnizca ID tutulur; her mutasyon
    // (NewNode/EraseNode) vektoru buyutup kaydirabildigi icin FNode* ancak
    // N(id) ile anlik alinir ve ayni ifade icinde kullanilir.
    int targetId = groupId;
    FNode* target = N(targetId);
    if (!target) { InsertTab(uid, g_fs.root, -1); return; }
    // hedefin GERCEK grubu: split uzerine birakildiysa cocuga in
    while (target && target->kind != FK_GROUP) {
        int over = zone;
        // bolge dikey split'e sol/sag ile birakildiysa ayni duzlemde ekle
        if ((target->kind == FK_SPLIT_H && (over == 1 || over == 2)) ||
            (target->kind == FK_SPLIT_V && (over == 3 || over == 4))) {
            int paId = target->parent;      // NewNode'dan ONCE sakla
            FKind dir = target->kind;
            // yeni kardes grubu + split'i ikiye bolen yeni dugum
            int newGId = NewNode(FK_GROUP);
            FNode* newG = N(newGId);
            if (newG) { newG->tabs.push_back(uid); newG->active = uid; }
            int s2Id = NewNode(dir);
            ReplaceChild(paId, targetId, s2Id);
            FNode* s2 = N(s2Id);
            if (s2) {
                if ((dir == FK_SPLIT_H && over == 1) || (dir == FK_SPLIT_V && over == 3)) {
                    s2->a = targetId; s2->b = newGId;
                } else {
                    s2->a = newGId; s2->b = targetId;
                }
                s2->ratio = 0.5f;
            }
            if (N(newGId)) N(newGId)->parent = s2Id;
            if (N(targetId)) N(targetId)->parent = s2Id;
            snprintf(g_fs.hint, sizeof g_fs.hint, "panel bolundu — yeni alan acildi");
            return;
        }
        targetId = target->a >= 0 ? target->a : target->b;
        target = N(targetId);
    }
    if (!target) { InsertTab(uid, g_fs.root, -1); return; }
    // hedef grubu bol: split -> (yeniGrup, hedef) veya (hedef, yeniGrup)
    FKind dir = (zone == 1 || zone == 2) ? FK_SPLIT_H : FK_SPLIT_V;
    int paId = target->parent;              // NewNode'dan ONCE sakla
    int newGId = NewNode(FK_GROUP);
    FNode* newG = N(newGId);
    if (newG) { newG->tabs.push_back(uid); newG->active = uid; }
    int spId = NewNode(dir);
    ReplaceChild(paId, targetId, spId);
    FNode* sp = N(spId);
    if (sp) {
        if ((dir == FK_SPLIT_H && zone == 1) || (dir == FK_SPLIT_V && zone == 3)) {
            sp->a = newGId; sp->b = targetId;
        } else {
            sp->a = targetId; sp->b = newGId;
        }
        sp->ratio = 0.5f;
    }
    if (N(newGId)) N(newGId)->parent = spId;
    if (N(targetId)) N(targetId)->parent = spId;
    snprintf(g_fs.hint, sizeof g_fs.hint, "panel bolundu — sekme yeni alana yerlesti");
}

void CloseTab(int uid) {
    FTab* t = T(uid);
    if (!t || t->pinned) return;
    PushUndo();
    RemoveFromStrip(uid);
    EraseFloat(uid);
    for (auto it = g_fs.tabs.begin(); it != g_fs.tabs.end(); ++it)
        if (it->uid == uid) { g_fs.tabs.erase(it); break; }
    snprintf(g_fs.hint, sizeof g_fs.hint, "sekme kapatildi");
}

void CloseOthers(int uid) {
    int gid = NodeOfTab(uid);
    if (gid < 0) return;
    FNode* g = N(gid);
    if (!g) return;
    std::vector<int> others;
    for (int id : g->tabs) if (id != uid) { FTab* t = T(id); if (t && !t->pinned) others.push_back(id); }
    if (others.empty()) return;
    PushUndo();
    for (int id : others) {
        RemoveFromStrip(id);
        for (auto it = g_fs.tabs.begin(); it != g_fs.tabs.end(); ++it)
            if (it->uid == id) { g_fs.tabs.erase(it); break; }
    }
    FNode* g2 = N(NodeOfTab(uid));
    if (g2) g2->active = uid;
    snprintf(g_fs.hint, sizeof g_fs.hint, "diger sekmeler kapatildi");
}

void MergeAllInto(int groupId) {
    FNode* target = N(groupId);
    if (!target || target->kind != FK_GROUP) return;
    PushUndo();
    std::vector<int> all;
    for (auto& n : g_fs.nodes)
        if (n.kind == FK_GROUP && n.id != groupId)
            for (int id : n.tabs) all.push_back(id);
    for (int id : all) {
        RemoveFromStrip(id);            // vektor kuculur: hedefi her turda taze al
        if (TabInFloat(id)) EraseFloat(id);
        FNode* g = N(groupId);
        if (!g) return;                 // hedef de budaņti: guvenle dur
        g->tabs.push_back(id);
    }
    FNode* g = N(groupId);
    if (!g) return;
    if (!g->tabs.empty()) g->active = g->tabs.back();
    // agaci tek gruba indir (KOPYA ile: clear sonrasi *target serbest bellek)
    FNode saved = *g;
    saved.parent = -1;
    g_fs.root = groupId;
    g_fs.nodes.clear();
    g_fs.nodes.push_back(saved);
    g_fs.maxNode = -1;
    snprintf(g_fs.hint, sizeof g_fs.hint, "tum sekmeler tek panelde birlesti");
}

void MirrorTree() {
    PushUndo();
    // her split'in cocuklarini ve oranini ters cevir
    for (auto& n : g_fs.nodes) {
        if (n.kind == FK_SPLIT_H || n.kind == FK_SPLIT_V) {
            std::swap(n.a, n.b);
            n.ratio = 1.0f - n.ratio;
        }
    }
    // seritleri de cevir (gorsel tam ayna hissi)
    for (auto& n : g_fs.nodes)
        if (n.kind == FK_GROUP) std::reverse(n.tabs.begin(), n.tabs.end());
    snprintf(g_fs.hint, sizeof g_fs.hint, "yerlesim aynalandi");
}

void BalanceAll() {
    PushUndo();
    for (auto& n : g_fs.nodes)
        if (n.kind == FK_SPLIT_H || n.kind == FK_SPLIT_V) n.ratio = 0.5f;
    snprintf(g_fs.hint, sizeof g_fs.hint, "tum bolmeler 50/50 dengelendi");
}

// ---------------------------------------------------------------- serilestirme
std::string SerializeLayout() {
    std::ostringstream o;
    o << "FORMV1\n";
    o << "V " << g_fs.variant << "\n";
    for (auto& t : g_fs.tabs)
        o << "T " << t.uid << " " << t.slot << " " << (t.pinned ? 1 : 0)
          << " " << t.viewKey << " " << t.title << "\n";
    for (auto& n : g_fs.nodes) {
        if (n.kind == FK_GROUP) {
            o << "N " << n.id << " G " << n.parent << " " << n.active
              << " " << (n.collapsed ? 1 : 0);
            for (int id : n.tabs) o << " " << id;
            o << "\n";
        } else {
            o << "N " << n.id << " " << (n.kind == FK_SPLIT_H ? "H" : "V")
              << " " << n.parent << " " << n.ratio << " " << n.a << " " << n.b << "\n";
        }
    }
    for (auto& f : g_fs.floats)
        if (f.open)
            o << "F " << f.uid << " " << f.pos.x << " " << f.pos.y
              << " " << f.size.x << " " << f.size.y << "\n";
    o << "R " << g_fs.root << "\n";
    o << "M " << g_fs.maxNode << "\n";
    return o.str();
}

bool ApplyLayout(const std::string& text) {
    std::istringstream in(text);
    std::string tag;
    in >> tag;
    if (tag != "FORMV1") return false;
    // temiz baslangic
    g_fs.nodes.clear();
    g_fs.floats.clear();
    g_fs.tabs.clear();
    int maxNid = 0, maxUid = 0;
    while (in >> tag) {
        if (tag == "V") { in >> g_fs.variant; }
        else if (tag == "T") {
            FTab t;
            int pin;
            in >> t.uid >> t.slot >> pin >> t.viewKey >> t.title;
            t.pinned = pin != 0;
            g_fs.tabs.push_back(t);
            maxUid = std::max(maxUid, t.uid);
        }
        else if (tag == "N") {
            int id; std::string k;
            in >> id >> k;
            FNode n;
            n.id = id;
            if (k == "G") {
                n.kind = FK_GROUP;
                int col;
                in >> n.parent >> n.active >> col;
                n.collapsed = col != 0;
                int id2;
                while (in.peek() == ' ') {
                    in.get();
                    if (!(in >> id2)) break;
                    n.tabs.push_back(id2);
                }
            } else {
                n.kind = (k == "H") ? FK_SPLIT_H : FK_SPLIT_V;
                in >> n.parent >> n.ratio >> n.a >> n.b;
            }
            g_fs.nodes.push_back(n);
            maxNid = std::max(maxNid, id);
        }
        else if (tag == "F") {
            FFloat f;
            in >> f.uid >> f.pos.x >> f.pos.y >> f.size.x >> f.size.y;
            f.open = true;
            g_fs.floats.push_back(f);
            maxUid = std::max(maxUid, f.uid);
        }
        else if (tag == "R") in >> g_fs.root;
        else if (tag == "M") in >> g_fs.maxNode;
        else { char buf[128]; in.getline(buf, sizeof buf); }
    }
    g_fs.nidSeq = maxNid + 1;
    g_fs.uidSeq = maxUid + 1;
    if (g_fs.root < 0 && g_fs.nodes.empty()) g_fs.root = NewNode(FK_GROUP);
    // kokluluk: parent'i olmayan birden fazla dugum varsa ilkini kok yap
    return g_fs.root >= 0;
}

void SaveLayoutFile(const char* path) {
    std::ofstream f(path);
    if (!f) return;
    f << SerializeLayout();
}

bool LoadLayoutFile(const char* path) {
    std::ifstream f(path);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    if (!ApplyLayout(ss.str())) return false;
    snprintf(g_fs.hint, sizeof g_fs.hint, "yerlesim yuklendi: %s", path);
    return true;
}

// ==== ui_form.cpp BOLUM 2: varyant yerlesimleri + ornek olaylari + public API ====
// (ayni dosyanin devami)

// ---------------------------------------------------------------- gorunum/sekme uretimi
static const FView* FindView(const std::string& key) {
    for (auto& v : g_fs.views) if (v.key == key) return &v;
    return nullptr;
}

static int MakeTab(const char* viewKey, int slot) {
    const FView* v = FindView(viewKey);
    if (!v) return -1;
    FTab t;
    t.uid = g_fs.uidSeq++;
    t.viewKey = viewKey;
    t.slot = slot;
    if (slot > 0) t.title = v->title + "(" + std::to_string(slot) + ")";
    else t.title = v->title;
    g_fs.tabs.push_back(t);
    return g_fs.tabs.back().uid;
}

static void AddToGroup(int gid, const char* viewKey, int slot, bool pin = false) {
    int uid = MakeTab(viewKey, slot);
    if (uid < 0) return;
    FNode* g = N(gid);
    if (!g) return;
    g->tabs.push_back(uid);
    g->active = uid;
    T(uid)->pinned = pin;
}

// a + b'yi yeni bir SPLIT'e sarar, split id dondurur (paylasik)
int WrapNodes(int a, int b, FKind dir, float ratio) {
    int s = NewNode(dir);
    FNode* sp = N(s);
    sp->a = a; sp->b = b; sp->ratio = ratio;
    sp->parent = -1;
    N(a)->parent = s;
    N(b)->parent = s;
    return s;
}

// ---------------------------------------------------------------- varyant agaclari
void BuildVariantLayout(int variant) {
    g_fs.nodes.clear();
    g_fs.tabs.clear();
    g_fs.floats.clear();
    g_fs.root = -1;
    g_fs.maxNode = -1;

    // aileler: yerlesim hedefi bulmak icin
    auto gidOf = [](const char** keys) -> int {
        // bu anahtarlardan birini iceren ilk GROUP (yoksa NULL)
        for (auto& n : g_fs.nodes) {
            if (n.kind != FK_GROUP) continue;
            for (int uid : n.tabs) {
                FTab* t = T(uid);
                if (!t) continue;
                for (int i = 0; keys[i]; i++)
                    if (t->viewKey == keys[i]) return n.id;
            }
        }
        return -1;
    };

    // her varyant YALNIZ kullandigi dugumleri olusturur (yetim dugum olmaz:
    // sayimlar ve isabet testleri agacin kendisiyle birebir tutar)
    auto G = []() { return NewNode(FK_GROUP); };

    switch (variant) {
    case 0: case 1: {  // fabrika / kopar-tak odakli
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gL, "sections", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        AddToGroup(gNav, "navhex", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, WrapNodes(gDis, gHex, FK_SPLIT_V, 0.62f), FK_SPLIT_H, 0.24f),
                         gNav, FK_SPLIT_H, 0.78f);
        break;
    }
    case 2: {         // 2x2 dort kadrant
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.5f), WrapNodes(gHex, gNav, FK_SPLIT_H, 0.5f),
                         FK_SPLIT_V, 0.5f);
        break;
    }
    case 3: {         // tek serit, 7 sekme (araya ekleme odakli)
        int gL = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gL, "sections", 1);
        AddToGroup(gL, "disasm", 1);
        AddToGroup(gL, "hexdump", 1);
        AddToGroup(gL, "navdis", 1);
        AddToGroup(gL, "navhex", 1);
        AddToGroup(gL, "log", 0);
        g_fs.root = gL;
        break;
    }
    case 4: {         // iki panel karisik sirali (siralama odakli)
        int gDis = G(), gNav = G();
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gDis, "hexdump", 1);
        AddToGroup(gDis, "strings", 1);
        AddToGroup(gNav, "imports", 1);
        AddToGroup(gNav, "navdis", 1);
        AddToGroup(gNav, "navhex", 1);
        g_fs.root = WrapNodes(gDis, gNav, FK_SPLIT_H, 0.58f);
        break;
    }
    case 5: {         // 3 sutun esitsiz oranlar (ayirici odakli)
        int gL = G(), gDis = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gL, "sections", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gNav, "navdis", 1);
        AddToGroup(gNav, "navhex", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.36f), gNav, FK_SPLIT_H, 0.70f);
        break;
    }
    case 6: {         // fabrika + 2 yuzen (kopma odakli)
        int gL = G(), gDis = G(), gHex = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        g_fs.root = WrapNodes(gL, WrapNodes(gDis, gHex, FK_SPLIT_V, 0.62f), FK_SPLIT_H, 0.24f);
        {
            int s1 = MakeTab("strings", 1), s2 = MakeTab("log", 0);
            FFloat f1; f1.uid = s1; f1.pos = ImVec2(140, 120); f1.size = ImVec2(430, 300); f1.open = true;
            FFloat f2; f2.uid = s2; f2.pos = ImVec2(600, 180); f2.size = ImVec2(380, 260); f2.open = true;
            g_fs.floats.push_back(f1);
            g_fs.floats.push_back(f2);
        }
        break;
    }
    case 7: {         // havuz: solda kapatilmamis gorunumler, icine suruklenir
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "log", 0);
        AddToGroup(gL, "strings", 1);
        AddToGroup(gL, "navedit", 1);
        AddToGroup(gL, "navsearch", 1);
        AddToGroup(gL, "hwbp", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, WrapNodes(gDis, gHex, FK_SPLIT_V, 0.62f), FK_SPLIT_H, 0.22f),
                         gNav, FK_SPLIT_H, 0.78f);
        (void)gidOf;
        break;
    }
    case 8: {         // 3 yatay sira (yigin)
        int g1 = G(), g2 = G(), g3 = G();
        AddToGroup(g1, "disasm", 1);
        AddToGroup(g2, "hexdump", 1);
        AddToGroup(g3, "imports", 1);
        AddToGroup(g3, "sections", 1);
        g_fs.root = WrapNodes(WrapNodes(g1, g2, FK_SPLIT_V, 0.34f), g3, FK_SPLIT_V, 0.66f);
        break;
    }
    case 9: {         // 2x2 + yuzenler izgaraya yapisir
        g_fs.gridSnap = true;
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.5f), WrapNodes(gHex, gNav, FK_SPLIT_H, 0.5f),
                         FK_SPLIT_V, 0.5f);
        break;
    }
    case 10: {        // ters L: buyuk sag, dar sol sutun
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gL, "sections", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gDis, gHex, FK_SPLIT_V, 0.62f),
                         WrapNodes(gL, gNav, FK_SPLIT_V, 0.5f), FK_SPLIT_H, 0.68f);
        break;
    }
    case 11: {        // katlanmis basla
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navhex", 1);
        N(gDis)->collapsed = true;
        N(gNav)->collapsed = true;
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.24f), WrapNodes(gHex, gNav, FK_SPLIT_V, 0.5f),
                         FK_SPLIT_H, 0.78f);
        break;
    }
    case 12: {        // buyutulmus merkez
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.24f), WrapNodes(gHex, gNav, FK_SPLIT_V, 0.5f),
                         FK_SPLIT_H, 0.78f);
        g_fs.maxNode = gDis;
        break;
    }
    case 13: {        // preset dongusu (F7)
        g_fs.presetCycle = true;
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.24f), WrapNodes(gHex, gNav, FK_SPLIT_V, 0.5f),
                         FK_SPLIT_H, 0.78f);
        break;
    }
    case 14: {        // kalici: dock.ini otomatik (yoksa fabrika)
        g_fs.autoLoad = true;
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.24f), WrapNodes(gHex, gNav, FK_SPLIT_V, 0.5f),
                         FK_SPLIT_H, 0.78f);
        break;
    }
    case 15: {        // sabitlenmis sekmeler
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1, true);
        AddToGroup(gL, "sections", 1, true);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, WrapNodes(gDis, gHex, FK_SPLIT_V, 0.62f), FK_SPLIT_H, 0.24f),
                         gNav, FK_SPLIT_H, 0.78f);
        break;
    }
    case 16: {        // coklu kopya: ayni gorunumden tekrar
        int gL = G();
        AddToGroup(gL, "disasm", 1);
        AddToGroup(gL, "disasm", 1);
        AddToGroup(gL, "hexdump", 1);
        AddToGroup(gL, "hexdump", 1);
        AddToGroup(gL, "navdis", 1);
        AddToGroup(gL, "navhex", 1);
        g_fs.root = gL;
        break;
    }
    case 17: {        // bagli paneller
        g_fs.linked = true;
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.24f), WrapNodes(gHex, gNav, FK_SPLIT_V, 0.5f),
                         FK_SPLIT_H, 0.78f);
        break;
    }
    case 18: {        // tek tik ayirma araç çubuğu (render tarafinda cizilir)
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.24f), WrapNodes(gHex, gNav, FK_SPLIT_V, 0.5f),
                         FK_SPLIT_H, 0.78f);
        break;
    }
    case 19: {        // serbest MDI: hepsi yuzen + basamak dizilimi
        const char* keys[] = { "disasm", "hexdump", "imports", "sections", "navdis", "navhex", "log", nullptr };
        for (int i = 0; keys[i]; i++) {
            int uid = MakeTab(keys[i], i < 6 ? 1 : 0);
            if (uid < 0) continue;
            FFloat f;
            f.uid = uid;
            f.pos = ImVec2(60.0f + i * 36.0f, 70.0f + i * 30.0f);
            f.size = ImVec2(430, 300);
            f.open = true;
            g_fs.floats.push_back(f);
        }
        g_fs.root = NewNode(FK_GROUP);   // bos kok: yuzenler buraya takilabilir
        break;
    }
    case 20: {        // ters kopya: fabrika + 1 kopya yuzen (menu: yapiyi cogalt)
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.24f), WrapNodes(gHex, gNav, FK_SPLIT_V, 0.5f),
                         FK_SPLIT_H, 0.78f);
        int cp = MakeTab("disasm", 1);
        FFloat f; f.uid = cp; f.pos = ImVec2(700, 140); f.size = ImVec2(400, 280); f.open = true;
        g_fs.floats.push_back(f);
        break;
    }
    default: {        // bilinmeyen: fabrika
        int gL = G(), gDis = G(), gHex = G(), gNav = G();
        AddToGroup(gL, "imports", 1);
        AddToGroup(gDis, "disasm", 1);
        AddToGroup(gHex, "hexdump", 1);
        AddToGroup(gNav, "navdis", 1);
        g_fs.root = WrapNodes(WrapNodes(gL, gDis, FK_SPLIT_H, 0.24f), WrapNodes(gHex, gNav, FK_SPLIT_V, 0.5f),
                         FK_SPLIT_H, 0.78f);
        break;
    }
    }
}

// ---------------------------------------------------------------- ornek olaylari
void FormOnInstanceCreatedImpl(int slot) {
    // fabrika atamasi: imports/sections sol aileye, disasm -> disasm ailesine...
    static const char* leftKeys[] = { "imports", "sections", "strings", nullptr };
    static const char* disKeys[] = { "disasm", nullptr };
    static const char* hexKeys[] = { "hexdump", nullptr };
    static const char* navKeys[] = { "navdis", "navhex", "navedit", "navsearch", "hwbp", nullptr };
    struct Place { const char* key; const char** fam; };
    Place places[] = {
        { "imports", leftKeys }, { "sections", leftKeys },
        { "disasm", disKeys }, { "hexdump", hexKeys },
        { "navdis", navKeys }, { "navhex", navKeys },
    };
    for (auto& p : places) {
        const FView* v = FindView(p.key);
        if (!v) continue;
        int gid = -1;
        // ailesinden bir sekme tasiyan ilk GROUP
        for (auto& n : g_fs.nodes) {
            if (n.kind != FK_GROUP) continue;
            for (int uid : n.tabs) {
                FTab* t = T(uid);
                if (!t) continue;
                for (int i = 0; p.fam[i]; i++)
                    if (t->viewKey == p.fam[i]) { gid = n.id; break; }
                if (gid >= 0) break;
            }
            if (gid >= 0) break;
        }
        if (gid < 0) {
            // yoksa: agactaki ilk GROUP
            for (auto& n : g_fs.nodes) if (n.kind == FK_GROUP) { gid = n.id; break; }
        }
        if (gid < 0) { g_fs.root = NewNode(FK_GROUP); gid = g_fs.root; }
        int uid = MakeTab(p.key, slot);
        if (uid < 0) continue;
        FNode* g = N(gid);
        g->tabs.push_back(uid);
        g->active = uid;
    }
    snprintf(g_fs.hint, sizeof g_fs.hint,
        "ornek %d: 6 sekme olusturuldu (sola/merkeze/saga yerlesti)", slot);
}

void FormOnInstanceRemovedImpl(int slot) {
    // slota ait tum sekmeleri kapat
    std::vector<int> dead;
    for (auto& t : g_fs.tabs) if (t.slot == slot) dead.push_back(t.uid);
    for (int uid : dead) CloseTab(uid);
    if (!dead.empty())
        snprintf(g_fs.hint, sizeof g_fs.hint, "ornek %d kalkti: %d sekme kapandi", slot, (int)dead.size());
}

// ---------------------------------------------------------------- public API
void FormInit(int variant) {
    // gorunum kayitleri motorun omru boyunca yasamalidir (FormRegisterView
    // FormInit'ten ONCE cagirilir) — sifirlamada korunur
    std::vector<FView> keepViews = g_fs.views;
    FormState fresh;
    fresh.variant = variant;
    fresh.views = keepViews;
    std::swap(g_fs, fresh);
    if (variant == 14) {
        if (LoadLayoutFile("dock.ini")) {
            snprintf(g_fs.hint, sizeof g_fs.hint, "kayitli yerlesim yuklendi (dock.ini)");
            return;
        }
    }
    BuildVariantLayout(variant);
    snprintf(g_fs.hint, sizeof g_fs.hint, "%s", VariantName(variant));
}

void FormShutdown() {
    SaveLayoutFile("dock.ini");
}

void FormRegisterView(const char* key, const char* title, ViewRenderer render) {
    for (auto& v : g_fs.views)
        if (v.key == key) { v.title = title; v.render = render; return; }
    FView v;
    v.key = key;
    v.title = title;
    v.render = render;
    g_fs.views.push_back(v);
}

void FormOnInstanceCreated(int slot) { FormOnInstanceCreatedImpl(slot); }
void FormOnInstanceRemoved(int slot) { FormOnInstanceRemovedImpl(slot); }

int  FormPanelCount() { return GroupCount(); }

bool FormTreeHealthy() {
    if (g_fs.root < 0 || !N(g_fs.root)) return false;
    // her dugum kokten tam bir kez erisilir (dongu/yetim yok)
    std::vector<int> st = { g_fs.root };
    std::vector<int> seen;
    while (!st.empty()) {
        int id = st.back(); st.pop_back();
        if (id < 0) continue;
        FNode* n = N(id);
        if (!n) return false;
        for (int s : seen) if (s == id) return false;
        seen.push_back(id);
        if (n->kind != FK_GROUP) { st.push_back(n->a); st.push_back(n->b); }
    }
    if ((int)seen.size() != (int)g_fs.nodes.size()) return false;
    // parent zinciri + bolme cocuklari + bos grup kontrolu
    for (auto& n : g_fs.nodes) {
        if (n.parent >= 0) {
            FNode* pa = N(n.parent);
            if (!pa) return false;
            if (pa->a != n.id && pa->b != n.id) return false;
        } else if (n.id != g_fs.root) return false;
        if (n.kind != FK_GROUP) {
            if (!N(n.a) || !N(n.b)) return false;
            if (n.ratio <= 0.0f || n.ratio >= 1.0f) return false;
        } else if (n.tabs.empty() && n.id != g_fs.root) return false;
    }
    // her sekme tam bir yerde: agacta (tek yerde) VEYA acik yuzende
    for (auto& t : g_fs.tabs) {
        int gid = NodeOfTab(t.uid);
        bool inFloat = false;
        for (auto& f : g_fs.floats) if (f.open && f.uid == t.uid) inFloat = true;
        if (gid < 0 && !inFloat) return false;
        if (gid >= 0 && inFloat) return false;
    }
    for (auto& f : g_fs.floats) if (f.open && !T(f.uid)) return false;
    return true;
}

void FormPanelRect(int panelIdx, float* x, float* y, float* w, float* h) {
    if (x) *x = 0; if (y) *y = 0; if (w) *w = 0; if (h) *h = 0;
    int i = 0;
    for (auto& n : g_fs.nodes) {
        if (n.kind != FK_GROUP) continue;
        if (i == panelIdx) {
            if (x) *x = n.stripMin.x - 1.0f;
            if (y) *y = n.stripMin.y - 1.0f;
            float ww = (n.contMax.x > n.contMin.x ? n.contMax.x : n.stripMax.x) - n.stripMin.x + 2.0f;
            float hh = (n.contMax.y > n.contMin.y ? n.contMax.y : n.stripMax.y) - n.stripMin.y + 2.0f;
            if (w) *w = ww;
            if (h) *h = hh;
            return;
        }
        i++;
    }
}
int  FormFloatCount() {
    int c = 0;
    for (auto& f : g_fs.floats) if (f.open) c++;
    return c;
}
int  FormTabCount() { return (int)g_fs.tabs.size(); }

static FTab* FindByTitle(const char* title) {
    for (auto& t : g_fs.tabs) if (t.title == title) return &t;
    return nullptr;
}
bool FormTabInFloat(const char* title) {
    FTab* t = FindByTitle(title);
    return t ? TabInFloat(t->uid) : false;
}
int FormTabPanelIndex(const char* title) {
    FTab* t = FindByTitle(title);
    if (!t) return -1;
    int gid = NodeOfTab(t->uid);
    return gid < 0 ? -1 : PanelIndexOf(gid);
}
int FormTabPosInPanel(const char* title) {
    FTab* t = FindByTitle(title);
    if (!t) return -1;
    int gid = NodeOfTab(t->uid);
    if (gid < 0) return -1;
    FNode* g = N(gid);
    for (size_t i = 0; i < g->tabs.size(); i++)
        if (g->tabs[i] == t->uid) return (int)i;
    return -1;
}
float FormSplitRatio(int panelIdx) {
    (void)panelIdx;
    for (auto& n : g_fs.nodes)
        if (n.kind == FK_SPLIT_H || n.kind == FK_SPLIT_V) return n.ratio;
    return -1.0f;
}
bool FormAnyMaximized() { return g_fs.maxNode >= 0; }

void FormUndo() {
    if (g_fs.undo.empty()) return;
    std::string snap = g_fs.undo.back();
    g_fs.undo.pop_back();
    g_fs.undoEnabled = false;       // geri alma gerisin geri kayit atmaz
    ApplyLayout(snap);
    g_fs.undoEnabled = true;
    snprintf(g_fs.hint, sizeof g_fs.hint, "geri alindi (%d adim kaldi)", (int)g_fs.undo.size());
}
void FormClearUndo() { g_fs.undo.clear(); }

// render katmaninin kullanimi icin: yeni sekme uret
int MakeTabPublic(const char* viewKey, int slot) {
    return MakeTab(viewKey, slot);
}

// ==== x11: YeniNesil kabuk (ui_systemtab) icin motor hizmetleri ============
FlashState g_flash;
int  g_panelDragSrc = -1;
bool g_areaSet = false;
ImVec4 g_area(0, 0, 0, 0);
bool g_menuEnabled = true;

static int GroupIdByOrdinal(int ord) {
    int i = 0;
    for (auto& n : g_fs.nodes) {
        if (n.kind != FK_GROUP) continue;
        if (i == ord) return n.id;
        i++;
    }
    return -1;
}
int FormPanelIdByOrdinal(int ord) { return GroupIdByOrdinal(ord); }

void FormSetArea(int x, int y, int w, int h) {
    // (0,0,0,0) = otomatik (tam alan) — kabuk sayfa gecisinde de boyle doner
    g_areaSet = (x != 0 || y != 0 || w != 0 || h != 0);
    g_area = ImVec4((float)x, (float)y, (float)w, (float)h);
}
void FormGetArea(int* x, int* y, int* w, int* h) {
    if (x) *x = (int)g_area.x; if (y) *y = (int)g_area.y;
    if (w) *w = (int)g_area.z; if (h) *h = (int)g_area.w;
}
void FormSetMenuEnabled(bool on) { g_menuEnabled = on; }

bool FormLayoutSave(std::string& out) {
    out = SerializeLayout();
    return !out.empty();
}
bool FormLayoutLoad(const std::string& in) {
    if (!ApplyLayout(in)) return false;
    g_fs.undo.clear();           // sayfa degisimi geri-alinabilir degil
    g_flash.group = g_flash.tab = -1;
    return true;
}
void FormApplyPreset(int idx) { if (idx >= 0 && idx <= 6) SetPreset(idx); }

void FormFlashPanel(int panelIdx, float secs) {
    int gid = GroupIdByOrdinal(panelIdx);
    if (gid < 0) return;
    g_flash.group = gid;
    g_flash.until = ImGui::GetTime() + (double)secs;
    g_fs.focusPanel = gid;      // odak da oraya tasinir
}
void FormFlashTabUid(int uid, float secs) {
    if (uid < 0 || !T(uid)) return;
    g_flash.tab = uid;
    g_flash.until = ImGui::GetTime() + (double)secs;
    // tabin OLDUGU yere git: aktif sekme yap + paneli odakla
    int gid = NodeOfTab(uid);
    if (gid >= 0) {
        FNode* g = N(gid);
        if (g) { g->active = uid; }
        g_fs.focusPanel = gid;
    }
}
bool FormFlashTab(const char* title, float secs) {
    FTab* t = FindByTitle(title);
    if (!t) return false;
    FormFlashTabUid(t->uid, secs);
    return true;
}
bool FormPanelFlashActive() { return ImGui::GetTime() < g_flash.until; }

int FormAddTab(const char* viewKey, int slot, bool newPanel) {
    // x11-duzeltme: undo anlik goruntusu YENI SEKME OLUSMADAN ONCE alinir.
    // Eskiden MakeTab→SplitGroup sirasinda atilan goruntu yeni sekmeyi
    // "seridin disinda" iceriyordu → geri al yetim sekme birakiyordu.
    PushUndo();                                   // temiz on-durum
    bool ue = g_fs.undoEnabled;
    g_fs.undoEnabled = false;                     // ic cagrilar tekrar atmasin
    int uid = MakeTab(viewKey, slot);
    if (uid < 0) { g_fs.undoEnabled = ue; return -1; }
    // hedef: odak paneli (GROUP degilse) → ilk GROUP → yoksa kok sarma
    int target = -1;
    if (g_fs.focusPanel >= 0 && N(g_fs.focusPanel) && N(g_fs.focusPanel)->kind == FK_GROUP)
        target = g_fs.focusPanel;
    if (target < 0) {
        for (auto& n : g_fs.nodes)
            if (n.kind == FK_GROUP) { target = n.id; break; }
    }
    if (target < 0) { InsertTab(uid, g_fs.root, -1); g_fs.undoEnabled = ue; return uid; }
    if (newPanel) {
        SplitGroup(target, uid, 2);   // SAGA BOL → tam olarak BIR yeni panel
        snprintf(g_fs.hint, sizeof g_fs.hint, "yeni panel: %s", T(uid)->title.c_str());
    } else {
        InsertTab(uid, target, -1);
    }
    g_fs.undoEnabled = ue;
    return uid;
}

bool FormMergePanels(int srcIdx, int dstIdx) {
    int srcG = GroupIdByOrdinal(srcIdx), dstG = GroupIdByOrdinal(dstIdx);
    if (srcG < 0 || dstG < 0 || srcG == dstG) return false;
    FNode* s = N(srcG);
    if (!s || s->kind != FK_GROUP || s->tabs.empty()) return false;
    PushUndo();
    std::vector<int> moving(s->tabs);
    for (int uid : moving) {
        RemoveFromStrip(uid);           // src son sekmede budaņir (id-guvenli)
        EraseFloat(uid);
        FNode* d = N(dstG);             // her adimda taze bak
        if (!d) break;
        d->tabs.push_back(uid);
    }
    FNode* d = N(dstG);
    if (d && !d->tabs.empty()) d->active = d->tabs.back();
    g_fs.focusPanel = dstG;
    snprintf(g_fs.hint, sizeof g_fs.hint, "paneller birlesti (%d sekme)", (int)moving.size());
    return true;
}

bool FormCutPanel(int panelIdx, std::vector<StashTab>& out) {
    out.clear();
    int gid = GroupIdByOrdinal(panelIdx);
    if (gid < 0) return false;
    FNode* g = N(gid);
    if (!g || g->kind != FK_GROUP) return false;
    PushUndo();
    std::vector<int> moving(g->tabs);
    for (int uid : moving) {
        FTab* t = T(uid);
        if (!t) continue;
        StashTab st;
        st.viewKey = t->viewKey;
        st.title = t->title;
        st.slot = t->slot;
        st.pinned = t->pinned;
        out.push_back(st);
        RemoveFromStrip(uid);           // seritten cikar
        EraseFloat(uid);
        for (auto it = g_fs.tabs.begin(); it != g_fs.tabs.end(); ++it)
            if (it->uid == uid) { g_fs.tabs.erase(it); break; }   // havuza degil, tamamen ayir
    }
    snprintf(g_fs.hint, sizeof g_fs.hint, "panel kesildi (%d sekme stash'te)", (int)out.size());
    return !out.empty();
}

bool FormPastePanel(const std::vector<StashTab>& in) {
    if (in.empty()) return false;
    PushUndo();
    // yeni grubu kur (id-guvenli: her NewNode sonrasi N(id) ile taze bak)
    int gId = NewNode(FK_GROUP);
    for (auto& st : in) {
        FTab t;
        t.uid = g_fs.uidSeq++;
        t.viewKey = st.viewKey;
        t.title = st.title;
        t.slot = st.slot;
        t.pinned = st.pinned;
        g_fs.tabs.push_back(t);
        FNode* g = N(gId);
        if (g) { g->tabs.push_back(t.uid); g->active = t.uid; }
    }
    // saga yeni panel olarak bagla: kok GROUP ise sar, degilse tum agaci sar
    int rootId = g_fs.root;
    if (rootId < 0 || !N(rootId)) {
        g_fs.root = gId;
        N(gId)->parent = -1;
    } else {
        int spId = NewNode(FK_SPLIT_H);
        FNode* sp = N(spId);
        if (sp) {
            sp->a = rootId;
            sp->b = gId;
            sp->ratio = 0.72f;
            sp->parent = N(rootId) ? N(rootId)->parent : -1;
        }
        if (N(rootId)) N(rootId)->parent = spId;
        if (N(gId)) N(gId)->parent = spId;
        // dedeye bagla
        int paId = sp ? sp->parent : -1;
        FNode* pa = paId >= 0 ? N(paId) : nullptr;
        if (pa) { if (pa->a == rootId) pa->a = spId; if (pa->b == rootId) pa->b = spId; }
        else g_fs.root = spId;
    }
    snprintf(g_fs.hint, sizeof g_fs.hint, "panel yapistirildi (saga yeni panel, %d sekme)", (int)in.size());
    return true;
}

std::vector<int> FormTabsOfPanel(int ord) {
    std::vector<int> v;
    int gid = GroupIdByOrdinal(ord);
    FNode* g = gid >= 0 ? N(gid) : nullptr;
    if (g && g->kind == FK_GROUP) v = g->tabs;
    return v;
}
std::vector<int> FormTabsOfSlot(int slot) {
    std::vector<int> v;
    for (auto& t : g_fs.tabs) if (t.slot == slot) v.push_back(t.uid);
    return v;
}
std::vector<int> FormFloatTabs() {
    std::vector<int> v;
    for (auto& f : g_fs.floats) if (f.open) v.push_back(f.uid);
    return v;
}
bool FormCloseTabUid(int uid) {
    FTab* t = T(uid);
    if (!t) return false;
    CloseTab(uid);
    return true;
}
const char* FormTabTitle(int uid) {
    FTab* t = T(uid);
    return t ? t->title.c_str() : nullptr;
}
int FormSlotOfTab(int uid) {
    FTab* t = T(uid);
    return t ? t->slot : -1;
}
int FormPanelOfTab(int uid) {
    int gid = NodeOfTab(uid);
    return gid < 0 ? -1 : PanelIndexOf(gid);
}

} // namespace ui_form
