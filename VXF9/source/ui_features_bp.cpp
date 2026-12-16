// ui_features_bp.cpp — v9 (x5): Blueprint menüleri M11..M15.
// Unreal-vari node-grafik: koyu ızgara zemin, yuvarlatılmış düğümler (renkli
// başlık şeridi + pinler), bezier kablolar, akan noktalar. Düğümler gerçek
// adresler; tıkla = MVP_Goto (gerçek zıplama), sürükle = taşı.

#include "ui_features_internal.h"
#include <cmath>

namespace ufeat {

// ---------------------------------------------------------------- BP yardımcıları
struct BPNode {
    u64 key = 0;            // sürükleme durumu için benzersiz kimlik
    ImVec2 pos, size;
    const char* title = ""; // kısa başlık
    char sub[80] = {};      // başlık altı (adres/adet)
    char body[160] = {};    // gövde satırları (\n ile)
    ImU32 headCol = IM_COL32(60, 110, 170, 255);
    u64 gotoAddr = 0;       // 0 = tıklanınca zıplama yok
    bool glow = false;      // vurgu (bulunulan blok vb.)
};

static std::map<u64, ImVec2> g_bpPos;      // düğüm konumları (kalıcı)
static u64 g_dragKey = 0;
static bool g_dragMoved = false;

static void BPGrid(ImDrawList* dl, ImVec2 a, ImVec2 b) {
    dl->AddRectFilled(a, b, IM_COL32(13, 16, 22, 255));
    dl->PushClipRect(a, b, true);
    for (float x = a.x; x < b.x; x += 34)
        dl->AddLine(ImVec2(x, a.y), ImVec2(x, b.y), IM_COL32(28, 36, 50, 255));
    for (float y = a.y; y < b.y; y += 34)
        dl->AddLine(ImVec2(a.x, y), ImVec2(b.x, y), IM_COL32(28, 36, 50, 255));
    for (float x = a.x; x < b.x; x += 34)
        for (float y = a.y; y < b.y; y += 34)
            dl->AddCircleFilled(ImVec2(x, y), 1.0f, IM_COL32(45, 58, 80, 255));
    dl->PopClipRect();
}

// Düğüm çizer. Dönen: 0 hiç, 1 tıklama, 2 sürüklendi (bu karede hareket).
static int BPDraw(ImDrawList* dl, BPNode& n) {
    auto it = g_bpPos.find(n.key);
    if (it != g_bpPos.end()) n.pos = it->second;
    ImVec2 a = n.pos, b(n.pos.x + n.size.x, n.pos.y + n.size.y);
    // gölge + gövde
    dl->AddRectFilled(ImVec2(a.x + 3, a.y + 4), ImVec2(b.x + 3, b.y + 4), IM_COL32(0, 0, 0, 110), 6.0f);
    dl->AddRectFilled(a, b, IM_COL32(30, 36, 48, 255), 6.0f);
    dl->AddRect(a, b, n.glow ? IM_COL32(255, 210, 120, 235) : IM_COL32(70, 82, 104, 255), 6.0f, 0, n.glow ? 2.0f : 1.0f);
    // başlık şeridi
    dl->AddRectFilled(a, ImVec2(b.x, a.y + 22), n.headCol, 6.0f, 1 | 2 | 4);
    dl->AddRectFilled(ImVec2(a.x, a.y + 12), ImVec2(b.x, a.y + 22), n.headCol);
    dl->AddText(ImVec2(a.x + 10, a.y + 4), IM_COL32(240, 245, 255, 255), n.title);
    dl->AddText(ImVec2(a.x + 10, a.y + 26), IM_COL32(150, 160, 180, 255), n.sub);
    // gövde satırları
    float ty = a.y + 44;
    const char* p = n.body;
    while (*p && ty < b.y - 10) {
        const char* nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        char line[64];
        snprintf(line, sizeof line, "%.*s", (int)(len < 50 ? len : 50), p);
        dl->AddText(ImVec2(a.x + 10, ty), IM_COL32(190, 200, 215, 255), line);
        ty += 16;
        if (!nl) break;
        p = nl + 1;
    }
    // pinler (sol/sağ)
    dl->AddCircleFilled(ImVec2(a.x, a.y + n.size.y * 0.5f), 4, IM_COL32(255, 200, 90, 255), 10);
    dl->AddCircle(ImVec2(a.x, a.y + n.size.y * 0.5f), 5.5f, IM_COL32(255, 230, 160, 255), 10, 1.5f);
    dl->AddCircleFilled(ImVec2(b.x, a.y + n.size.y * 0.5f), 4, IM_COL32(255, 200, 90, 255), 10);
    dl->AddCircle(ImVec2(b.x, a.y + n.size.y * 0.5f), 5.5f, IM_COL32(255, 230, 160, 255), 10, 1.5f);

    // etkileşim: sürükle / tıkla
    bool hov = ImGui::IsMouseHoveringRect(a, b);
    int act = 0;
    if (hov && ImGui::IsMouseClicked(0) && g_dragKey == 0) {
        g_dragKey = n.key;
        g_dragMoved = false;
    }
    if (g_dragKey == n.key) {
        if (ImGui::IsMouseDown(0)) {
            ImVec2 d = ImGui::GetIO().MouseDelta;
            if (fabsf(d.x) + fabsf(d.y) > 0.2f) {
                n.pos.x += d.x; n.pos.y += d.y;
                g_bpPos[n.key] = n.pos;
                if (fabsf(d.x) + fabsf(d.y) > 2.0f) g_dragMoved = true;
                act = 2;
            }
        }
        else {
            if (!g_dragMoved && n.gotoAddr) act = 1;
            g_dragKey = 0;
        }
    }
    return act;
}

// Kablo: sağ pinden sol pine bezier; animated ise akan noktalar.
static void BPWire(ImDrawList* dl, ImVec2 from, ImVec2 to, ImU32 col,
                   bool animated = false, float th = 2.0f) {
    ImVec2 mid((from.x + to.x) * 0.5f, (from.y + to.y) * 0.5f - 20);
    dl->AddBezierQuadratic(from, mid, to, IM_COL32(20, 24, 32, 160), th + 3.0f);
    dl->AddBezierQuadratic(from, mid, to, col, th);
    if (animated) {
        float t = fmodf((float)ImGui::GetTime() * 0.55f, 1.0f);
        for (int k = 0; k < 3; k++) {
            float tt = fmodf(t + k / 3.0f, 1.0f);
            float u = 1.0f - tt;
            ImVec2 p(u * u * from.x + 2 * u * tt * mid.x + tt * tt * to.x,
                     u * u * from.y + 2 * u * tt * mid.y + tt * tt * to.y);
            dl->AddCircleFilled(p, 3.0f, IM_COL32(255, 240, 190, 230), 8);
        }
    }
}

static ImVec2 RPin(BPNode& n) { return ImVec2(n.pos.x + n.size.x, n.pos.y + n.size.y * 0.5f); }
static ImVec2 LPin(BPNode& n) { return ImVec2(n.pos.x, n.pos.y + n.size.y * 0.5f); }

// ---------------------------------------------------------------- M11 Çağrı Ağı
void M11CallGraph(InstanceInfo* inst) {
    static std::string builtFor;
    static bool built = false;
    static BPNode nodes[24];
    static int nn = 0;
    static std::pair<int, int> wires[40];   // (dstIdx, srcIdx) — src->dst
    static int nw = 0;

    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }
    if (!inst->refsBuilt) {
        ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1), "refs kurulu degil");
        ImGui::SameLine();
        if (ImGui::Button("Ins'a Et (tum goruntuyu sokerek, bir kac saniye)")) {
            inst->refs.Build(inst->mem, inst->dis, nullptr);
            inst->refsBuilt = inst->refs.built;
            builtFor.clear();
        }
        return;
    }
    if (!built || builtFor != inst->id) {
        builtFor = inst->id; built = true; nn = 0; nw = 0;
        // en çok referans alan hedefler
        std::map<u64, int> cnt;
        for (auto& kv : inst->refs.toMap) cnt[kv.first]++;
        std::vector<std::pair<u64, int>> top(cnt.begin(), cnt.end());
        std::sort(top.begin(), top.end(),
            [](std::pair<u64, int>& x, std::pair<u64, int>& y) { return x.second > y.second; });
        if (top.size() > 10) top.resize(10);
        // onlari çağıran adresler
        std::map<u64, int> srcCnt;
        for (auto& t : top)
            for (auto& r : inst->refs.FindTo(t.first)) srcCnt[r.src]++;
        std::vector<std::pair<u64, int>> srcs(srcCnt.begin(), srcCnt.end());
        std::sort(srcs.begin(), srcs.end(),
            [](std::pair<u64, int>& x, std::pair<u64, int>& y) { return x.second > y.second; });
        if (srcs.size() > 10) srcs.resize(10);
        for (auto& t : top) {
            BPNode& N = nodes[nn];
            N.key = 0x100000000ULL + t.first; N.size = ImVec2(190, 84);
            N.gotoAddr = t.first;
            static char titles[10][40], subs[10][80], bodies[10][160];
            int i = nn;
            std::string sym = inst->syms.Resolve(t.first);
            snprintf(titles[i], 40, "%s", sym.empty() ? "FONKSIYON" : sym.c_str());
            snprintf(subs[i], 80, "%d gelen ref  %s", t.second, HexS(t.first));
            snprintf(bodies[i], 160, "hedef: %s\ntur: cagri/ziplama", HexS(t.first));
            N.title = titles[i]; memcpy(N.sub, subs[i], 80); memcpy(N.body, bodies[i], 160);
            N.headCol = IM_COL32(70, 130, 200, 255);
            if (g_bpPos.find(N.key) == g_bpPos.end())
                g_bpPos[N.key] = ImVec2(430.0f, 40.0f + (float)nn * 96.0f);
            nn++;
        }
        for (auto& s : srcs) {
            if (nn >= 24) break;
            BPNode& N = nodes[nn];
            N.key = 0x200000000ULL + s.first; N.size = ImVec2(190, 70);
            N.gotoAddr = s.first;
            static char st[10][40], ss[10][80], sb[10][160];
            int i = nn - 10;
            std::string sym = inst->syms.Resolve(s.first);
            snprintf(st[i], 40, "%s", sym.empty() ? "CAGIRAN" : sym.c_str());
            snprintf(ss[i], 80, "%d cikis  %s", s.second, HexS(s.first));
            snprintf(sb[i], 160, "kaynak: %s", HexS(s.first));
            N.title = st[i]; memcpy(N.sub, ss[i], 80); memcpy(N.body, sb[i], 160);
            N.headCol = IM_COL32(70, 160, 120, 255);
            if (g_bpPos.find(N.key) == g_bpPos.end())
                g_bpPos[N.key] = ImVec2(60.0f, 60.0f + (float)(nn - 10) * 92.0f);
            nn++;
        }
        // kenarlar: kaynaklardan hedeflere (gerçek ref kayıtlarından)
        for (int si = 10; si < nn; si++) {
            u64 sa = nodes[si].key - 0x200000000ULL;
            for (int di = 0; di < 10 && di < nn; di++) {
                u64 da = nodes[di].key - 0x100000000ULL;
                for (auto& r : inst->refs.refs)
                    if (r.src == sa && r.dst == da && nw < 40) {
                        wires[nw++] = { di, si };
                        break;
                    }
            }
        }
    }
    if (ImGui::Button("Yeniden Ins'a Et")) built = false;
    ImGui::SameLine();
    ImGui::TextDisabled("%d dugum, %d kablo — dugume tikla: zipla, surukle: tasi",
        nn, nw);

    ImGui::BeginChild("c11", ImVec2(-1, -1), false, ImGuiWindowFlags_NoScrollbar);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wa = ImGui::GetCursorScreenPos();
    ImVec2 wb(wa.x + ImGui::GetContentRegionAvail().x, wa.y + ImGui::GetContentRegionAvail().y);
    BPGrid(dl, wa, wb);
    for (int i = 0; i < nw; i++)
        if (wires[i].first < nn && wires[i].second < nn)
            BPWire(dl, RPin(nodes[wires[i].second]), LPin(nodes[wires[i].first]),
                IM_COL32(150, 170, 200, 180));
    for (int i = 0; i < nn; i++)
        if (BPDraw(dl, nodes[i]) == 1 && inst) MVP_Goto(nodes[i].gotoAddr, inst);
    ImGui::EndChild();
}

// ---------------------------------------------------------------- M12 Akış Haritası
void M12FlowMap(InstanceInfo* inst) {
    static std::string builtFor;
    static u64 builtAt = 0;
    static BPNode blocks[16];
    static int nb = 0;
    static std::pair<int, int> fw[24];    // (hedef blok, kaynak blok)
    static std::pair<int, u64> jw[24];    // (kaynak blok, hedef adres)
    static int nfw = 0, njw = 0;
    static char bt[16][48], bs[16][80], bb[16][160];

    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }
    bool need = builtFor != inst->id || builtAt != inst->viewAddr;
    ImGui::TextDisabled("kaynak: %s'den itibaren gercek sokum (capstone)",
        HexS(inst->viewAddr));
    ImGui::SameLine();
    if (ImGui::Button("Yenile")) need = true;
    if (!inst->dis.init) { ImGui::TextDisabled("sokucu hazir degil (ornek acilirken kurulur)"); return; }

    if (need) {
        builtFor = inst->id; builtAt = inst->viewAddr;
        nb = 0; nfw = 0; njw = 0;
        u64 s = inst->viewAddr & ~0xFULL;
        auto lines = inst->dis.DisasmRange(inst->mem, s, s + 0xA0);
        if (lines.empty()) { ImGui::TextDisabled("burada sokum yok"); return; }
        // blok sınırları: zıplama satırlarından SONRA ve zıplama hedeflerinden ÖNCE
        std::vector<u64> splits;
        u64 cur = lines.empty() ? s : lines[0].addr;
        std::vector<DisLine> kept;
        for (auto& L : lines) {
            if (L.isJmp || L.isRet) splits.push_back(L.addr + L.len);
            if (L.target && L.target >= s && L.target < s + 0xA0) splits.push_back(L.target);
        }
        std::sort(splits.begin(), splits.end());
        splits.erase(std::unique(splits.begin(), splits.end()), splits.end());
        // blokları kur
        u64 bs_ = lines[0].addr;
        int li = 0;
        while (li < (int)lines.size() && nb < 16) {
            u64 be = s + 0xA0;
            int le = (int)lines.size() - 1;
            for (int k = li; k < (int)lines.size(); k++) {
                auto& L = lines[k];
                u64 end = L.addr + L.len;
                if (L.isJmp || L.isRet) { be = end; le = k; break; }
                for (u64 sp : splits) if (sp == L.addr) { be = L.addr; le = k - 1; break; }
                if (be != s + 0xA0) break;
            }
            if (le < li - 1) le = li - 1;
            BPNode& N = blocks[nb];
            N.key = 0x300000000ULL + (u64)nb; N.size = ImVec2(300, 96);
            N.gotoAddr = lines[li].addr;
            int i = nb;
            int cnt = le - li + 1;
            snprintf(bt[i], 48, "BLOK %d  (%d komut)", i, cnt > 0 ? cnt : 1);
            snprintf(bs[i], 80, "%s .. %s", HexS(lines[li].addr), HexS(be));
            snprintf(bb[i], 160, "%-8s %s\n%-8s %s",
                HexS(lines[li].addr), lines[li].mn.c_str(),
                HexS(lines[le].addr), lines[le].mn.c_str());
            N.title = bt[i]; memcpy(N.sub, bs[i], 80); memcpy(N.body, bb[i], 160);
            const SecInfo* sec = SectionOf(inst, lines[li].addr);
            N.headCol = (sec && (sec->chars & 0x20)) ? IM_COL32(80, 120, 210, 255) : IM_COL32(110, 110, 160, 255);
            N.glow = (inst->viewAddr >= lines[li].addr && inst->viewAddr < be);
            if (g_bpPos.find(N.key) == g_bpPos.end())
                g_bpPos[N.key] = ImVec2(50.0f, 20.0f + (float)nb * 108.0f);
            // kenarlar: bu bloğu bitiren satır zıplamaysa
            if (le >= li && le < (int)lines.size()) {
                auto& L = lines[le];
                if (L.isJmp || L.isCond) {
                    u64 t = L.target;
                    if (t >= s && t < s + 0xA0) {
                        // hedef blok henüz bilinmiyor — adres olarak sakla
                        if (njw < 24) jw[njw++] = { nb, t };
                    }
                }
                if (!L.isJmp && !L.isRet && nb + 1 < 16 && le + 1 < (int)lines.size())
                    if (nfw < 24) fw[nfw++] = { nb + 1, nb };   // akış (sonraki blok)
            }
            nb++;
            if (be >= s + 0xA0 || le + 1 >= (int)lines.size()) break;
            li = le + 1;
        }
        // zıplama kenarlarını bloklara bağla
        for (int e = 0; e < njw; e++)
            for (int b2 = 0; b2 < nb; b2++)
                if (blocks[b2].gotoAddr == jw[e].second && nfw < 24) fw[nfw++] = { b2, jw[e].first };
    }
    ImGui::BeginChild("c12", ImVec2(-1, -1), false, ImGuiWindowFlags_NoScrollbar);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wa = ImGui::GetCursorScreenPos();
    BPGrid(dl, wa, ImVec2(wa.x + ImGui::GetContentRegionAvail().x,
        wa.y + ImGui::GetContentRegionAvail().y));
    for (int i = 0; i < nfw; i++)
        if (fw[i].first < nb && fw[i].second < nb)
            BPWire(dl, RPin(blocks[fw[i].second]), LPin(blocks[fw[i].first]),
                IM_COL32(255, 190, 90, 220), true);
    for (int i = 0; i < nb; i++)
        if (BPDraw(dl, blocks[i]) == 1 && inst) MVP_Goto(blocks[i].gotoAddr, inst);
    ImGui::EndChild();
    ImGui::TextDisabled("turuncu = ziplama/akis (animasyonlu), parlayan cerceve = bulundugun blok");
}

// ---------------------------------------------------------------- M13 Örümcek
void M13Spider(InstanceInfo* inst) {
    static bool follow = true;
    static std::string builtFor;
    static u64 builtAt = 0;
    static BPNode ring[12];
    static int nr = 0;
    static int kind[12];          // 0 gelen 1 giden
    static char st[12][48], ss[12][80], sb[12][160];
    static BPNode centerN;
    static char ct[48], cs[80], cb[160];

    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }
    ImGui::Checkbox("gorunumu takip et", &follow);
    ImGui::SameLine();
    ImGui::TextDisabled("merkez: %s", HexS(g_spiderCenter ? g_spiderCenter : inst->viewAddr));
    if (!g_spiderCenter) g_spiderCenter = inst->viewAddr;
    u64 c = (follow && !g_spiderCenter) ? inst->viewAddr : g_spiderCenter;

    bool need = builtFor != inst->id || builtAt != c;
    if (follow) { c = inst->viewAddr; need = builtAt != c; }
    if (need) {
        builtFor = inst->id; builtAt = c; nr = 0;
        centerN.key = 0x400000000ULL + c; centerN.size = ImVec2(230, 96);
        centerN.gotoAddr = 0;   // merkezde zıplama anlamsız
        std::string sym = inst->syms.Resolve(c);
        snprintf(ct, 48, "%s", sym.empty() ? "MERKEZ" : sym.c_str());
        snprintf(cs, 80, "%s", HexS(c));
        const SecInfo* sec = SectionOf(inst, c);
        snprintf(cb, 160, "bolum: %s", sec ? sec->name : "-");
        centerN.title = ct; memcpy(centerN.sub, cs, 80); memcpy(centerN.body, cb, 160);
        centerN.headCol = IM_COL32(180, 140, 60, 255);
        if (inst->refsBuilt) {
            // gelenler
            auto to = inst->refs.FindTo(c);
            for (size_t i = 0; i < to.size() && nr < 12; i++) {
                ring[nr].key = 0x500000000ULL + to[i].src; ring[nr].size = ImVec2(200, 70);
                ring[nr].gotoAddr = to[i].src; kind[nr] = 0;
                int k = nr;
                std::string s2 = inst->syms.Resolve(to[i].src);
                snprintf(st[k], 48, "GELEN %s", RefInfo::TypeStr(to[i].type));
                snprintf(ss[k], 80, "%s", HexS(to[i].src));
                snprintf(sb[k], 160, "%s", s2.empty() ? "(sembol yok)" : s2.c_str());
                ring[nr].title = st[k]; memcpy(ring[nr].sub, ss[k], 80); memcpy(ring[nr].body, sb[k], 160);
                ring[nr].headCol = IM_COL32(70, 160, 120, 255);
                float ang = 3.14159f * (0.15f + 0.7f * (float)(nr % 6) / 5.0f) + (nr >= 6 ? 3.14159f : 0);
                if (g_bpPos.find(ring[nr].key) == g_bpPos.end())
                    g_bpPos[ring[nr].key] = ImVec2(330.0f + cosf(ang) * 260.0f, 190.0f + sinf(ang) * 150.0f);
                nr++;
            }
            // gidenler
            auto rg = inst->refs.fromMap.equal_range(c);
            for (auto it = rg.first; it != rg.second && nr < 12; ++it) {
                if (it->second >= inst->refs.refs.size()) continue;
                u64 dst = inst->refs.refs[it->second].dst;
                ring[nr].key = 0x600000000ULL + dst; ring[nr].size = ImVec2(200, 70);
                ring[nr].gotoAddr = dst; kind[nr] = 1;
                int k = nr;
                std::string s2 = inst->syms.Resolve(dst);
                snprintf(st[k], 48, "GIDEN %s", RefInfo::TypeStr(inst->refs.refs[it->second].type));
                snprintf(ss[k], 80, "%s", HexS(dst));
                snprintf(sb[k], 160, "%s", s2.empty() ? "(sembol yok)" : s2.c_str());
                ring[nr].title = st[k]; memcpy(ring[nr].sub, ss[k], 80); memcpy(ring[nr].body, sb[k], 160);
                ring[nr].headCol = IM_COL32(190, 110, 90, 255);
                float ang = 3.14159f * (0.15f + 0.7f * (float)((nr - 6 + 6) % 6) / 5.0f) + ((nr - 6) >= 0 ? 3.14159f : 0);
                if (g_bpPos.find(ring[nr].key) == g_bpPos.end())
                    g_bpPos[ring[nr].key] = ImVec2(330.0f + cosf(ang) * 260.0f, 190.0f + sinf(ang) * 150.0f);
                nr++;
            }
        }
        if (g_bpPos.find(centerN.key) == g_bpPos.end())
            g_bpPos[centerN.key] = ImVec2(330.0f, 160.0f);
    }
    if (!inst->refsBuilt)
        ImGui::TextDisabled("refs kurulu degil — M2'den veya menuden ins'a et");
    ImGui::BeginChild("c13", ImVec2(-1, -1), false, ImGuiWindowFlags_NoScrollbar);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wa = ImGui::GetCursorScreenPos();
    BPGrid(dl, wa, ImVec2(wa.x + ImGui::GetContentRegionAvail().x,
        wa.y + ImGui::GetContentRegionAvail().y));
    for (int i = 0; i < nr; i++)
        BPWire(dl, kind[i] == 0 ? RPin(ring[i]) : LPin(ring[i]),
               kind[i] == 0 ? LPin(centerN) : RPin(centerN),
               kind[i] == 0 ? IM_COL32(120, 200, 160, 200) : IM_COL32(230, 130, 100, 200), true);
    BPDraw(dl, centerN);
    for (int i = 0; i < nr; i++)
        if (BPDraw(dl, ring[i]) == 1 && inst) MVP_Goto(ring[i].gotoAddr, inst);
    ImGui::EndChild();
    ImGui::TextDisabled("yesil = merkeze bakan, kirmizi = merkezden cikan — tikla: zipla");
}

// ---------------------------------------------------------------- M14 Görüntü Mimarisi
void M14ImageBoard(InstanceInfo* inst) {
    static std::string builtFor;
    static BPNode head, secs[12], dlls[12];
    static int ns = 0, nd = 0;
    static char ht[48], hs[80], hb[160];
    static char sT[12][40], sS[12][80], sB[12][160];
    static char dT[12][40], dS[12][80], dB[12][160];
    static int idataIdx = -1;

    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }
    if (builtFor != inst->id) {
        builtFor = inst->id; ns = 0; nd = 0; idataIdx = -1;
        head.key = 0x700000001ULL; head.size = ImVec2(240, 110); head.gotoAddr = inst->mem.base;
        snprintf(ht, 48, "PE BASLIGI");
        snprintf(hs, 80, "%d bit  %s", inst->is64bit ? 64 : 32, inst->name.c_str());
        snprintf(hb, 160, "taban %s\nEP %s  bolum %u\nDLL %zu",
            HexS(inst->mem.base), HexS(inst->mem.base + inst->pe.ep),
            (unsigned)inst->pe.numSec, inst->pe.imps.size());
        head.title = ht; memcpy(head.sub, hs, 80); memcpy(head.body, hb, 160);
        head.headCol = IM_COL32(150, 120, 200, 255);
        if (g_bpPos.find(head.key) == g_bpPos.end()) g_bpPos[head.key] = ImVec2(40.0f, 30.0f);
        for (auto& s : inst->pe.secs) {
            if (ns >= 12) break;
            BPNode& N = secs[ns];
            N.key = 0x800000000ULL + s.va; N.size = ImVec2(210, 84);
            N.gotoAddr = inst->mem.base + s.va;
            int i = ns;
            snprintf(sT[i], 40, "%s", s.name);
            snprintf(sS[i], 80, "va +%X  vSz %u", s.va, s.vSz);
            snprintf(sB[i], 160, "ham +%X (%u)\n%s", s.raw, s.rawSz,
                (s.chars & 0x20) ? "kod" : "veri");
            N.title = sT[i]; memcpy(N.sub, sS[i], 80); memcpy(N.body, sB[i], 160);
            N.headCol = (s.chars & 0x20) ? IM_COL32(80, 130, 210, 255) : IM_COL32(110, 130, 170, 255);
            if (g_bpPos.find(N.key) == g_bpPos.end())
                g_bpPos[N.key] = ImVec2(40.0f + (float)ns * 74.0f, 190.0f + (float)(ns % 2) * 110.0f);
            if (strncmp(s.name, ".idata", 6) == 0) idataIdx = ns;
            ns++;
        }
        // DLL'ler .idata'ya (yoksa başlığa) bağlanır
        u64 firstIat = 0;
        for (auto& d : inst->pe.imps) {
            if (nd >= 12) break;
            BPNode& N = dlls[nd];
            if (!firstIat && !d.funcs.empty()) firstIat = d.funcs[0].iatAddr;
            N.key = 0x900000000ULL + (u64)nd; N.size = ImVec2(190, 70);
            N.gotoAddr = d.funcs.empty() ? 0 : d.funcs[0].iatAddr;
            int i = nd;
            snprintf(dT[i], 40, "%s", d.name.c_str());
            snprintf(dS[i], 80, "%zu fonksiyon", d.funcs.size());
            snprintf(dB[i], 160, "%s", d.funcs.empty() ? "(bos)" :
                (d.funcs[0].name.empty() ? "(ordinalli)" : d.funcs[0].name.c_str()));
            N.title = dT[i]; memcpy(N.sub, dS[i], 80); memcpy(N.body, dB[i], 160);
            N.headCol = IM_COL32(200, 150, 90, 255);
            if (g_bpPos.find(N.key) == g_bpPos.end())
                g_bpPos[N.key] = ImVec2(620.0f, 30.0f + (float)nd * 82.0f);
            nd++;
        }
    }
    ImGui::BeginChild("c14", ImVec2(-1, -40), false, ImGuiWindowFlags_NoScrollbar);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wa = ImGui::GetCursorScreenPos();
    BPGrid(dl, wa, ImVec2(wa.x + ImGui::GetContentRegionAvail().x,
        wa.y + ImGui::GetContentRegionAvail().y));
    // başlık -> bölümler
    for (int i = 0; i < ns; i++)
        BPWire(dl, RPin(head), LPin(secs[i]), IM_COL32(150, 170, 210, 190));
    // .idata -> DLL'ler (yoksa hangi bölüm ilk IAT'ı içeriyorsa)
    int linkSec = idataIdx;
    if (linkSec < 0) {
        u64 fi = 0;
        for (auto& d : inst->pe.imps) if (!d.funcs.empty()) { fi = d.funcs[0].iatAddr; break; }
        if (fi) {
            const SecInfo* s = SectionOf(inst, fi);
            for (int i = 0; i < ns; i++)
                if (s && !strcmp(s->name, secs[i].title)) { linkSec = i; break; }
        }
    }
    if (linkSec >= 0)
        for (int i = 0; i < nd; i++)
            BPWire(dl, RPin(secs[linkSec]), LPin(dlls[i]), IM_COL32(220, 180, 110, 200), true);
    else
        for (int i = 0; i < nd; i++)
            BPWire(dl, RPin(head), LPin(dlls[i]), IM_COL32(220, 180, 110, 200), true);
    if (BPDraw(dl, head) == 1) MVP_Goto(head.gotoAddr, inst);
    for (int i = 0; i < ns; i++)
        if (BPDraw(dl, secs[i]) == 1) MVP_Goto(secs[i].gotoAddr, inst);
    for (int i = 0; i < nd; i++)
        if (BPDraw(dl, dlls[i]) == 1 && dlls[i].gotoAddr) MVP_Goto(dlls[i].gotoAddr, inst);
    // mühendislik levhası köşe kutusu
    ImVec2 tb(wa.x + ImGui::GetContentRegionAvail().x - 250,
              wa.y + ImGui::GetContentRegionAvail().y - 74);
    dl->AddRectFilled(tb, ImVec2(tb.x + 240, tb.y + 70), IM_COL32(30, 36, 48, 235), 4);
    dl->AddRect(tb, ImVec2(tb.x + 240, tb.y + 70), IM_COL32(90, 100, 120, 255), 4);
    dl->AddText(ImVec2(tb.x + 10, tb.y + 6), IM_COL32(200, 210, 230, 255), "MVPimguiForm");
    dl->AddText(ImVec2(tb.x + 10, tb.y + 22), IM_COL32(150, 160, 180, 255),
        "LEVHA: goruntu mimarisi");
    dl->AddText(ImVec2(tb.x + 10, tb.y + 38), IM_COL32(150, 160, 180, 255),
        inst->is64bit ? "olcek: 64 bit PE" : "olcek: 32 bit PE");
    dl->AddText(ImVec2(tb.x + 10, tb.y + 54), IM_COL32(150, 160, 180, 255),
        "tum veriler ornektan");
    ImGui::EndChild();
    ImGui::TextDisabled("baslik -> bolumler -> DLL'ler; dll'ler animasyonlu hatla bagli — tikla: zipla");
}

// ---------------------------------------------------------------- M15 Analiz Hattı
void M15Pipeline(InstanceInfo* inst) {
    static BPNode pn[6];
    static bool inited = false;
    static char pt[6][48], ps[6][80], pb[6][160];
    if (!inited) {
        inited = true;
        const char* names[6] = { "DOSYA", "PE AYRISTIRMA", "SOKUM", "REFS", "ARAMA", "YAMA" };
        ImU32 cols[6] = {
            IM_COL32(120, 130, 150, 255), IM_COL32(150, 120, 200, 255),
            IM_COL32(80, 130, 210, 255),   IM_COL32(200, 150, 90, 255),
            IM_COL32(80, 170, 130, 255),   IM_COL32(200, 100, 100, 255) };
        for (int i = 0; i < 6; i++) {
            pn[i].key = 0xA00000000ULL + (u64)i;
            pn[i].size = ImVec2(200, 108);
            pn[i].title = names[i];
            pn[i].headCol = cols[i];
            g_bpPos[pn[i].key] = ImVec2(20.0f + (float)i * 215.0f, 30.0f);
            pn[i].gotoAddr = 0;
        }
    }
    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok — dosya acinca hat gerceklesir"); }
    else {
        // düğüm gövdeleri: gerçek durum
        snprintf(ps[0], 80, "%s", inst->shortName.c_str());
        snprintf(pb[0], 160, "%u KB yuklendi", (unsigned)(inst->mem.data.size() / 1024));
        snprintf(ps[1], 80, "%u bolum  %zu DLL",
            (unsigned)inst->pe.numSec, inst->pe.imps.size());
        snprintf(pb[1], 160, "%s taban", HexS(inst->mem.base));
        snprintf(ps[2], 80, "canli (capstone)");
        snprintf(pb[2], 160, "gorunum: %s", HexS(inst->viewAddr));
        snprintf(ps[3], 80, "%s (%zu ref)",
            inst->refsBuilt ? "HAZIR" : "kurulu degil", inst->refs.refs.size());
        snprintf(pb[3], 160, "hatti besleyen ag");
        snprintf(ps[4], 80, "5 hedefli arama");
        snprintf(pb[4], 160, "M1'i ac");
        snprintf(ps[5], 80, "%zu duzeltme", inst->undo.hist.size());
        snprintf(pb[5], 160, "M3'u ac");
        for (int i = 0; i < 6; i++) {
            pn[i].title = pn[i].title;  // (başlıklar sabit)
            memcpy(pn[i].sub, ps[i], 80);
            memcpy(pn[i].body, pb[i], 160);
        }
    }
    // alt kumanda: gerçek eylemler
    if (ImGui::Button("Refs Ins'a Et (gercek, bir kac saniye)") && inst) {
        inst->refs.Build(inst->mem, inst->dis, nullptr);
        inst->refsBuilt = inst->refs.built;
    }
    ImGui::SameLine();
    if (ImGui::Button("Arama'yi Ac")) g_open[FEAT_SEARCH] = true;
    ImGui::SameLine();
    if (ImGui::Button("Yama'yi Ac")) g_open[FEAT_PATCH] = true;

    ImGui::BeginChild("c15", ImVec2(-1, -1), false, ImGuiWindowFlags_NoScrollbar);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wa = ImGui::GetCursorScreenPos();
    BPGrid(dl, wa, ImVec2(wa.x + ImGui::GetContentRegionAvail().x,
        wa.y + ImGui::GetContentRegionAvail().y));
    for (int i = 0; i < 5; i++)
        BPWire(dl, RPin(pn[i]), LPin(pn[i + 1]), IM_COL32(140, 190, 240, 210), true, 3.0f);
    for (int i = 0; i < 6; i++) {
        int act = BPDraw(dl, pn[i]);
        if (act == 1 && inst) {
            if (i == 0) MVP_Goto(inst->mem.base, inst);
            else if (i == 1) MVP_Goto(inst->mem.base + inst->pe.ep, inst);
            else if (i == 2) MVP_Goto(inst->viewAddr, inst);
            else if (i == 3 && !inst->refsBuilt) {
                inst->refs.Build(inst->mem, inst->dis, nullptr);
                inst->refsBuilt = inst->refs.built;
            }
            else if (i == 4) g_open[FEAT_SEARCH] = true;
            else if (i == 5) g_open[FEAT_PATCH] = true;
        }
    }
    ImGui::EndChild();
    ImGui::TextDisabled("noktalar akit: hat canli — dugum tiki gercek eylem yapar (refs ins'a, menu ac)");
}

} // namespace ufeat
