// ui_features.cpp — v9 (x5): Özellik Merkezi (F8) — hub + M1..M5.
// Arama Merkezi, XRef Laboratuvarı, Yama Atölyesi, Yer İmleri,
// Zaman Çizelgesi. Tüm veriler gerçek: PE/bellek/refs/undo sembolleri
// doğrudan InstanceInfo üzerinden okunur; gezinme gerçek MVP_Goto.

#include "ui_features_internal.h"

namespace ufeat {

bool g_open[16] = {};
unsigned long long g_spiderCenter = 0;
int g_drawnThisFrame = 0;        // son karede cizilen menu sayisi (test/hata ayiklama)
bool g_hubDrawnLastFrame = false;

// ---------------------------------------------------------------- yardımcı gövdeleri
bool FeatBegin(int id, const char* title, ImVec2 defPos, ImVec2 defSize) {
    if (id < 0 || id > 15 || !g_open[id]) return false;
    ImGui::SetNextWindowPos(defPos, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(defSize, ImGuiCond_FirstUseEver);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(20, 22, 28, 242));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, IM_COL32(42, 48, 62, 255));
    bool open = g_open[id];
    bool ok = ImGui::Begin(title, &open, ImGuiWindowFlags_NoCollapse);
    g_open[id] = open;
    ImGui::PopStyleColor(2);
    return ok;
}

unsigned long long ParseHex(const char* s) {
    if (!s) return 0;
    while (*s == ' ') s++;
    return strtoull(s, nullptr, 16);
}

std::vector<unsigned char> ParseHexBytes(const char* s) {
    std::vector<unsigned char> o;
    if (!s) return o;
    for (const char* p = s; *p;) {
        while (*p == ' ' || *p == '\t' || *p == ',') p++;
        if (!*p) break;
        int hi = -1, lo = 0;
        if (p[0] && isxdigit((unsigned char)p[0])) hi = HexDigit(p[0]);
        if (hi < 0) break;
        p++;
        if (*p && isxdigit((unsigned char)p[0])) { lo = HexDigit(p[0]); p++; }
        o.push_back((unsigned char)(hi * 16 + lo));
    }
    return o;
}

const SecInfo* SectionOf(InstanceInfo* inst, unsigned long long addr) {
    if (!inst || !inst->loaded) return nullptr;
    u64 rva = (u64)addr - inst->mem.base;
    for (auto& s : inst->pe.secs)
        if (rva >= s.va && rva < (u64)s.va + s.vSz) return &s;
    return nullptr;
}

const char* SectionNameOf(InstanceInfo* inst, unsigned long long addr,
                          char* out, int outSz) {
    const SecInfo* s = SectionOf(inst, addr);
    if (!s) snprintf(out, outSz, "-bolum disi-");
    else snprintf(out, outSz, "%s", s->name);
    return out;
}

double Entropy(const unsigned char* p, size_t n) {
    if (!p || !n) return 0.0;
    size_t cnt[256] = {};
    size_t cap = n > (16u << 20) ? (16u << 20) : n;   // 16 MB üstünü örnekle
    size_t step = n / cap ? n / cap : 1;
    size_t used = 0;
    for (size_t i = 0; i < n; i += step) { cnt[p[i]]++; used++; }
    double e = 0.0;
    for (int i = 0; i < 256; i++) {
        if (!cnt[i]) continue;
        double pr = (double)cnt[i] / (double)used;
        e -= pr * log2(pr);
    }
    return e;
}

bool WriteTextFile(const char* path, const std::string& content) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write(content.data(), (std::streamsize)content.size());
    return (bool)f;
}

static char g_hexBuf[2][32];
static int g_hexFlip = 0;
const char* HexS(unsigned long long v) {
    g_hexFlip = 1 - g_hexFlip;
    snprintf(g_hexBuf[g_hexFlip], sizeof g_hexBuf[0], "0x%llX", v);
    return g_hexBuf[g_hexFlip];
}

const char* AddrSym(InstanceInfo* inst, unsigned long long a) {
    if (inst) {
        std::string s = inst->syms.Resolve((u64)a);
        if (!s.empty()) { static char b[128]; snprintf(b, sizeof b, "%s", s.c_str()); return b; }
    }
    return HexS(a);
}

bool ContainsCI(const char* hay, const char* needle) {
    if (!needle || !*needle) return true;
    if (!hay) return false;
    size_t nl = strlen(needle);
    for (const char* p = hay; *p; p++) {
        size_t i = 0;
        while (i < nl && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) i++;
        if (i == nl) return true;
    }
    return false;
}

// ---------------------------------------------------------------- hub
static void HubButton(int id, const char* name, const char* desc, bool bp) {
    bool on = g_open[id];
    ImGui::PushStyleColor(ImGuiCol_Button, bp ? IM_COL32(28, 46, 74, 255) : IM_COL32(34, 38, 48, 255));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bp ? IM_COL32(40, 70, 110, 255) : IM_COL32(48, 54, 68, 255));
    char lb[96];
    snprintf(lb, sizeof lb, "%s %s###m%d", on ? "[x]" : "[ ]", name, id);
    if (ImGui::Button(lb, ImVec2(228, 0))) g_open[id] = !g_open[id];
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    if (bp) ImGui::TextColored(ImVec4(0.45f, 0.75f, 1.0f, 1), "BP");
    else ImGui::TextDisabled("  ");
    ImGui::SameLine(46);
    ImGui::TextDisabled("%s", desc);
    if (bp && !on) {} // (renk satırı hizalaması için yer tutucu)
}

static void RenderHub(InstanceInfo* inst) {
    ImGui::SetNextWindowPos(ImVec2(60, 70), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(760, 430), ImGuiCond_FirstUseEver);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(18, 20, 27, 245));
    bool open = g_open[0];
    if (!ImGui::Begin("MVP Ozellik Merkezi (F8)", &open,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize)) {
        g_open[0] = open; ImGui::End(); ImGui::PopStyleColor(); return;
    }
    g_open[0] = open;
    ImGui::TextColored(ImVec4(0.55f, 0.85f, 1.0f, 1), "OZELLIK MERKEZI");
    ImGui::SameLine();
    ImGui::TextDisabled("15 menu — 5'i Blueprint (BP) cizimli; hepsi gercek veriyle calisir");
    ImGui::Separator();
    ImGui::Columns(2, "hubcols", false);
    ImGui::TextUnformatted("STANDART");
    ImGui::Separator();
    HubButton(FEAT_SEARCH,    "Arama Merkezi",      "sembol/dizge/import/hex/sokum metni ara", false);
    HubButton(FEAT_XREF,      "XRef Laboratuvari",  "adrese kim nereden bakiyor + en populer", false);
    HubButton(FEAT_PATCH,     "Yama Atolyesi",      "bayt yaz, geri al, dosyaya aktar", false);
    HubButton(FEAT_BOOKMARK,  "Yer Imleri",         "isimli adres koplari, CSV cikti", false);
    HubButton(FEAT_HISTORY,   "Zaman Cizelgesi",    "gercek gezinme gecmisi, geri/ileri", false);
    HubButton(FEAT_STATS,     "Istatistik Merkezi", "entropi, bayt histogrami, bolum analizi", false);
    HubButton(FEAT_SECTIONS,  "Bolum Kasifi",       "bolum tablosu + bayrak cozumu + git", false);
    HubButton(FEAT_IMPORTS,   "Import Denetcisi",   "DLL agaci, IAT adresleri, filtre", false);
    HubButton(FEAT_STRINGS,   "Dizge Madencisi",    "ASCII+UTF16 tarama, filtre, CSV", false);
    HubButton(FEAT_SYMBOLS,   "Sembol Cozumleyici", "adres<->isim iki yonlu cozum", false);
    ImGui::NextColumn();
    ImGui::TextUnformatted("BLUEPRINT");
    ImGui::Separator();
    HubButton(FEAT_BP_CALL,   "Cagri Agi",          "en cok cagrilanlar node-grafik, tikla zipla", true);
    HubButton(FEAT_BP_FLOW,   "Akis Haritasi",      "bulundugun yerin temel blok CFG'i", true);
    HubButton(FEAT_BP_SPIDER, "Referans Orumcegi",  "adres merkezli gelen/giden ag", true);
    HubButton(FEAT_BP_IMAGE,  "Goruntu Mimarisi",   "PE plani: baslik-bolum-DLL levhasi", true);
    HubButton(FEAT_BP_PIPE,   "Analiz Hatti",       "canli is hatti + refs insa dugmesi", true);
    ImGui::Separator();
    ImGui::TextDisabled("Tumunu Kapat:");
    ImGui::SameLine();
    if (ImGui::Button("Kapat")) for (int i = 1; i < 16; i++) g_open[i] = false;
    ImGui::Columns(1);
    ImGui::Separator();
    if (inst && inst->loaded) {
        char sec[24];
        SectionNameOf(inst, inst->viewAddr, sec, sizeof sec);
        ImGui::BulletText("ornek: %s  |  gorunum %s (%s)", inst->name.c_str(),
            HexS(inst->viewAddr), sec);
        ImGui::BulletText("refs %s (%zu)  |  duzeltme %zu  |  im %zu",
            inst->refsBuilt ? "hazir" : "yok", inst->refs.refs.size(),
            inst->undo.hist.size(), inst->bookmarks.size());
    }
    else ImGui::TextDisabled("ornek yok — dosya acinca sayilar burada gerceklesir");
    ImGui::End();
    ImGui::PopStyleColor();
}

// ---------------------------------------------------------------- M1 Arama
struct HitRow { u64 addr = 0; char label[96] = {}; char extra[48] = {}; };

static void M1Search(InstanceInfo* inst) {
    static int target = 0;                 // 0 sembol 1 dizge 2 import 3 hexdesen 4 sokum
    static char q[80] = "";
    static std::vector<HitRow> hits;
    static int totalHits = 0;
    static double ms = 0;
    static char status[128] = "arama yapilmadi";

    const char* tgts[5] = { "Sembol", "Dizge", "Import", "Hex Desen", "Sokum Metni" };
    ImGui::SetNextItemWidth(140);
    ImGui::Combo("hedef", &target, tgts, 5);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(260);
    bool searchNow = ImGui::InputText("##q", q, sizeof q,
        ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if (ImGui::Button("Bul")) searchNow = true;
    if (searchNow) {
        double t0 = ImGui::GetTime();
        hits.clear(); totalHits = 0;
        if (!inst || !inst->loaded) snprintf(status, sizeof status, "ornek yok");
        else {
            if (target == 0) {                       // sembol
                auto r = inst->syms.Search(q);
                totalHits = (int)r.size();
                for (size_t i = 0; i < r.size() && hits.size() < 300; i++) {
                    HitRow h; h.addr = r[i].second;
                    snprintf(h.label, sizeof h.label, "%s", r[i].first.c_str());
                    hits.push_back(h);
                }
                snprintf(status, sizeof status, "%d sembol", totalHits);
            }
            else if (target == 1) {                  // dizge (kendi tarayici)
                const u8* d = inst->mem.data.data();
                size_t n = inst->mem.data.size();
                u64 runStart = 0; size_t runLen = 0;
                for (size_t i = 0; i <= n; i++) {
                    bool pr = i < n && d[i] >= 32 && d[i] < 127;
                    if (pr) { if (!runLen) runStart = i; runLen++; }
                    else {
                        if (runLen >= 5) {
                            char buf[97];
                            size_t cl = runLen < 96 ? runLen : 96;
                            memcpy(buf, d + runStart, cl); buf[cl] = 0;
                            if (ContainsCI(buf, q)) {
                                totalHits++;
                                if (hits.size() < 300) {
                                    HitRow h; h.addr = inst->mem.base + runStart;
                                    snprintf(h.label, sizeof h.label, "%s", buf);
                                    snprintf(h.extra, sizeof h.extra, "%u bayt", (unsigned)runLen);
                                    hits.push_back(h);
                                }
                            }
                        }
                        runLen = 0;
                    }
                }
                snprintf(status, sizeof status, "%d dizge (ilk 300 listelenir)", totalHits);
            }
            else if (target == 2) {                  // import
                for (auto& dl : inst->pe.imps) {
                    if (ContainsCI(dl.name.c_str(), q) && hits.size() < 300) {
                        HitRow h; h.addr = dl.funcs.empty() ? 0 : dl.funcs[0].iatAddr;
                        snprintf(h.label, sizeof h.label, "[DLL] %s", dl.name.c_str());
                        snprintf(h.extra, sizeof h.extra, "%zu fonksiyon", dl.funcs.size());
                        if (h.addr) hits.push_back(h);
                        totalHits++;
                    }
                    for (auto& f : dl.funcs) {
                        if (ContainsCI(f.name.c_str(), q)) {
                            totalHits++;
                            if (hits.size() < 300 && f.iatAddr) {
                                HitRow h; h.addr = f.iatAddr;
                                snprintf(h.label, sizeof h.label, "%s.%s", dl.name.c_str(), f.name.c_str());
                                snprintf(h.extra, sizeof h.extra, "IAT %s", HexS(f.iatAddr));
                                hits.push_back(h);
                            }
                        }
                    }
                }
                snprintf(status, sizeof status, "%d import eslesmesi", totalHits);
            }
            else if (target == 3) {                  // hex desen
                std::vector<u8> pat = ParseHexBytes(q);
                if (pat.empty() || pat.size() < 2) snprintf(status, sizeof status, "en az 2 bayt: orn. '55 8B EC'");
                else {
                    const u8* d = inst->mem.data.data();
                    size_t n = inst->mem.data.size();
                    if (n >= pat.size())
                        for (size_t i = 0; i + pat.size() <= n; i++) {
                            if (memcmp(d + i, pat.data(), pat.size())) continue;
                            totalHits++;
                            if (hits.size() < 300) {
                                HitRow h; h.addr = inst->mem.base + i;
                                snprintf(h.label, sizeof h.label, "%zu bayt desen", pat.size());
                                snprintf(h.extra, sizeof h.extra, "ofset +0x%zX", i);
                                hits.push_back(h);
                            }
                        }
                    snprintf(status, sizeof status, "%d kez bulundu", totalHits);
                }
            }
            else {                                   // sokum metni (gercek capstone)
                if (!inst->dis.init) snprintf(status, sizeof status, "sokucu hazir degil");
                else {
                    u64 s = inst->viewAddr & ~0xFULL;
                    auto lines = inst->dis.DisasmRange(inst->mem, s, s + 0x400);
                    for (auto& L : lines) {
                        char full[192];
                        snprintf(full, sizeof full, "%s %s %s", L.mn.c_str(), L.op.c_str(), L.sym.c_str());
                        if (ContainsCI(full, q)) {
                            totalHits++;
                            if (hits.size() < 300) {
                                HitRow h; h.addr = L.addr;
                                snprintf(h.label, sizeof h.label, "%s %s", L.mn.c_str(), L.op.c_str());
                                snprintf(h.extra, sizeof h.extra, "%u bayt", (unsigned)L.len);
                                hits.push_back(h);
                            }
                        }
                    }
                    snprintf(status, sizeof status, "%d satir (gorunumden +0x400)", totalHits);
                }
            }
        }
        ms = (ImGui::GetTime() - t0) * 1000.0;
    }
    ImGui::SameLine();
    if (ImGui::Button("CSV'ye Yaz")) {
        std::string out = "adres;etiket;detay\n";
        for (auto& h : hits) {
            char row[192];
            snprintf(row, sizeof row, "0x%llX;%s;%s\n",
                (unsigned long long)h.addr, h.label, h.extra);
            out += row;
        }
        snprintf(status, sizeof status, WriteTextFile("arama_sonulari.csv", out) ?
            "arama_sonulari.csv yazildi (%zu satir)" : "yazma hatasi", hits.size());
    }
    ImGui::TextColored(ImVec4(0.7f, 0.85f, 1.0f, 1), "%s", status);
    ImGui::SameLine();
    if (ms > 0) ImGui::TextDisabled("(%.1f ms)", ms);

    ImGui::Separator();
    if (hits.empty()) ImGui::TextDisabled("sonuc yok");
    else {
        ImGui::BeginChild("res", ImVec2(-1, -1), false);
        for (auto& h : hits) {
            ImGui::PushID((int)(h.addr & 0xFFFFFFFF));
            char row[168];
            snprintf(row, sizeof row, "%s  %-52s %s", HexS(h.addr), h.label, h.extra);
            if (ImGui::Selectable(row)) MVP_Goto(h.addr, inst);
            ImGui::PopID();
        }
        ImGui::EndChild();
    }
}

// ---------------------------------------------------------------- M2 XRef
static void M2Xref(InstanceInfo* inst) {
    static char addrT[32] = "";
    static std::vector<RefInfo> toList, fromList;
    static std::vector<std::pair<u64, int>> topList;
    static u64 searched = 0;
    static bool done = false;

    ImGui::SetNextItemWidth(140);
    ImGui::InputTextWithHint("##adres", "0x adres", addrT, sizeof addrT);
    ImGui::SameLine();
    if (ImGui::Button("Mevcut")) snprintf(addrT, sizeof addrT, "0x%llX",
        (unsigned long long)(inst ? inst->viewAddr : 0));
    ImGui::SameLine();
    if (ImGui::Button("Bul")) {
        done = true; searched = ParseHex(addrT);
        toList.clear(); fromList.clear(); topList.clear();
        if (inst && inst->refsBuilt) {
            toList = inst->refs.FindTo(searched);
            for (auto& r : inst->refs.refs) if (r.src == searched) fromList.push_back(r);
            std::map<u64, int> cnt;
            for (auto& kv : inst->refs.toMap) cnt[kv.first]++;
            for (auto& kv : cnt) topList.push_back({ kv.first, kv.second });
            std::sort(topList.begin(), topList.end(),
                [](auto& a, auto& b) { return a.second > b.second; });
            if (topList.size() > 20) topList.resize(20);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Orumcekte Ac")) {
        g_spiderCenter = ParseHex(addrT);
        if (!g_spiderCenter && inst) g_spiderCenter = inst->viewAddr;
        g_open[FEAT_BP_SPIDER] = true;
    }
    if (inst && !inst->refsBuilt) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 190, 80, 255));
        ImGui::TextUnformatted("ref kurulu degil");
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::Button("Ins'a Et (bir kac saniye)")) {
            inst->refs.Build(inst->mem, inst->dis, nullptr);
            inst->refsBuilt = inst->refs.built;
        }
    }
    if (!done) { ImGui::TextDisabled("adres girip Bul'a basin"); return; }

    ImGui::Separator();
    if (!inst || !inst->refsBuilt) { ImGui::TextDisabled("refs yok"); return; }
    ImGui::Text("GELEN (%zu) — 0x%llX'i kim ariyor", toList.size(), (unsigned long long)searched);
    ImGui::BeginChild("to", ImVec2(-1, ImGui::GetFrameHeight() * 5), true);
    for (auto& r : toList) {
        ImGui::PushID((int)(r.src & 0xFFFFFFFF));
        char row[168];
        snprintf(row, sizeof row, "%-6s %s  %s", RefInfo::TypeStr(r.type),
            HexS(r.src), AddrSym(inst, r.src));
        if (ImGui::Selectable(row)) MVP_Goto(r.src, inst);
        ImGui::PopID();
    }
    if (toList.empty()) ImGui::TextDisabled("gelen yok");
    ImGui::EndChild();
    ImGui::Text("GIDEN (%zu)", fromList.size());
    ImGui::BeginChild("from", ImVec2(-1, ImGui::GetFrameHeight() * 4), true);
    for (auto& r : fromList) {
        ImGui::PushID((int)(r.dst & 0xFFFFFFFF));
        char row[168];
        snprintf(row, sizeof row, "%-6s %s  %s", RefInfo::TypeStr(r.type),
            HexS(r.dst), AddrSym(inst, r.dst));
        if (ImGui::Selectable(row)) MVP_Goto(r.dst, inst);
        ImGui::PopID();
    }
    if (fromList.empty()) ImGui::TextDisabled("giden yok");
    ImGui::EndChild();
    ImGui::Text("EN COK REFERANS ALAN (ilk 20)");
    ImGui::BeginChild("top", ImVec2(-1, -1), true);
    int i = 0;
    for (auto& t : topList) {
        ImGui::PushID(i++);
        char row[168];
        snprintf(row, sizeof row, "%2d. %s  %d ref  %s", i, HexS(t.first),
            t.second, AddrSym(inst, t.first));
        if (ImGui::Selectable(row)) MVP_Goto(t.first, inst);
        ImGui::PopID();
    }
    ImGui::EndChild();
}

// ---------------------------------------------------------------- M3 Yama
static void M3Patch(InstanceInfo* inst) {
    static char addrT[32] = "", bytesT[96] = "90", outName[96] = "";
    static char status[128] = "hazir";

    ImGui::SetNextItemWidth(120);
    ImGui::InputTextWithHint("##pa", "0x adres", addrT, sizeof addrT);
    ImGui::SameLine();
    if (inst && ImGui::Button("Mevcut")) snprintf(addrT, sizeof addrT, "0x%llX",
        (unsigned long long)inst->viewAddr);
    ImGui::SetNextItemWidth(260);
    ImGui::InputTextWithHint("##pb", "baytlar: 90 90 CC", bytesT, sizeof bytesT);
    ImGui::SameLine();
    std::vector<u8> nb = ParseHexBytes(bytesT);
    u64 pa = ParseHex(addrT);
    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }

    // onizleme
    if (pa && inst->mem.InRange(pa) && !nb.empty() && nb.size() <= 32) {
        ImGui::Separator();
        ImGui::TextUnformatted("ONIZLEME:");
        ImGui::BeginChild("prev", ImVec2(-1, ImGui::GetFrameHeight() * 3), true);
        for (size_t i = 0; i < nb.size(); i++) {
            u8 old = inst->mem.Read8(pa + i);
            u8 nw = nb[i];
            bool dif = old != nw;
            ImGui::Text("+%02d  %02X %s %02X %s", (int)i, old,
                dif ? "->" : "  ", nw, dif ? "*" : "");
        }
        ImGui::EndChild();
    }
    if (ImGui::Button("Uygula (gercek yazma + geri alinabilir)")) {
        if (!pa || !inst->mem.InRange(pa) || nb.empty() || nb.size() > 32)
            snprintf(status, sizeof status, "adres/bayt gecersiz");
        else {
            std::vector<u8> old(nb.size());
            for (size_t i = 0; i < nb.size(); i++) old[i] = inst->mem.Read8(pa + i);
            for (size_t i = 0; i < nb.size(); i++) inst->mem.Write8(pa + i, nb[i]);
            inst->undo.Record(pa, old.data(), nb.data(), nb.size());
            MVP_InvalidateDisasm();
            snprintf(status, sizeof status, "%zu bayt yazildi: 0x%llX",
                nb.size(), (unsigned long long)pa);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Geri Al")) {
        if (inst->undo.Undo(inst->mem)) { MVP_InvalidateDisasm(); snprintf(status, sizeof status, "geri alindi"); }
        else snprintf(status, sizeof status, "geri alinacak sey yok");
    }
    ImGui::SameLine();
    if (ImGui::Button("Yinele")) {
        if (inst->undo.Redo(inst->mem)) { MVP_InvalidateDisasm(); snprintf(status, sizeof status, "yenilendi"); }
        else snprintf(status, sizeof status, "yinelenecek sey yok");
    }
    ImGui::TextColored(ImVec4(0.75f, 0.9f, 1.0f, 1), "%s", status);

    ImGui::Separator();
    ImGui::Text("DUZELTME GECMISI (%zu kayit — uygulamanin kendi geri al sistemi)",
        inst->undo.hist.size());
    ImGui::BeginChild("edits", ImVec2(-1, ImGui::GetFrameHeight() * 5), true);
    size_t idx = 0;
    for (auto& e : inst->undo.hist) {
        char oldS[40] = "", newS[40] = "", row[160];
        for (size_t i = 0; i < e.oldData.size() && i < 4; i++)
            snprintf(oldS + strlen(oldS), sizeof oldS - strlen(oldS), "%02X", e.oldData[i]);
        for (size_t i = 0; i < e.newData.size() && i < 4; i++)
            snprintf(newS + strlen(newS), sizeof newS - strlen(newS), "%02X", e.newData[i]);
        snprintf(row, sizeof row, "%s[%zu] 0x%llX  %s -> %s (%zu bayt)",
            idx < inst->undo.pos ? "*" : " ", idx, (unsigned long long)e.addr,
            oldS, newS, e.oldData.size());
        if (ImGui::Selectable(row)) MVP_Goto(e.addr, inst);
        idx++;
    }
    if (inst->undo.hist.empty()) ImGui::TextDisabled("kayit yok");
    ImGui::EndChild();

    ImGui::Separator();
    if (!outName[0]) snprintf(outName, sizeof outName, "%s_yamali.bin", inst->shortName.c_str());
    ImGui::SetNextItemWidth(200);
    ImGui::InputText("##fn", outName, sizeof outName);
    ImGui::SameLine();
    if (ImGui::Button("Bellekteki Goruntuyu Dosyaya Yaz")) {
        std::ofstream f(outName, std::ios::binary);
        if (f) {
            f.write((const char*)inst->mem.data.data(),
                (std::streamsize)inst->mem.data.size());
            snprintf(status, sizeof status, "%s yazildi (%u KB) — exe klasorunde",
                outName, (unsigned)(inst->mem.data.size() / 1024));
        }
        else snprintf(status, sizeof status, "yazma hatasi");
    }
}

// ---------------------------------------------------------------- M4 Yer Imleri
static void M4Bookmarks(InstanceInfo* inst) {
    static char nm[64] = "";
    if (!inst) { ImGui::TextDisabled("ornek yok"); return; }
    if (ImGui::Button("Buraya Ekle")) {
        InstanceInfo::FeatBookmark b;
        b.addr = inst->viewAddr;
        if (!nm[0]) snprintf(nm, sizeof nm, "im-%d", (int)inst->bookmarks.size() + 1);
        b.name = nm;
        inst->bookmarks.push_back(b);
        nm[0] = 0;
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(160);
    ImGui::InputTextWithHint("##bn", "im adi", nm, sizeof nm);
    ImGui::SameLine();
    if (ImGui::Button("CSV'ye Yaz")) {
        std::string out = "ad;adres;bolum\n";
        for (auto& b : inst->bookmarks) {
            char sec[24]; char row[160];
            SectionNameOf(inst, b.addr, sec, sizeof sec);
            snprintf(row, sizeof row, "%s;0x%llX;%s\n", b.name.c_str(),
                (unsigned long long)b.addr, sec);
            out += row;
        }
        WriteTextFile("yer_imleri.csv", out);
    }
    ImGui::Separator();
    if (inst->bookmarks.empty()) { ImGui::TextDisabled("im yok — 'Buraya Ekle' ile mevcut gorunum adresini ekle"); return; }
    ImGui::BeginChild("bm", ImVec2(-1, -1), true);
    int del = -1;
    int i = 0;
    for (auto& b : inst->bookmarks) {
        ImGui::PushID(i);
        char sec[24]; char row[160];
        SectionNameOf(inst, b.addr, sec, sizeof sec);
        snprintf(row, sizeof row, "%-16s %s  (%s)", b.name.c_str(),
            HexS(b.addr), sec);
        if (ImGui::Selectable(row)) MVP_Goto(b.addr, inst);
        ImGui::SameLine();
        ImGui::PushID(100);
        if (ImGui::SmallButton("Git")) MVP_Goto(b.addr, inst);
        ImGui::PopID();
        ImGui::SameLine();
        ImGui::PushID(200);
        if (ImGui::SmallButton("Sil")) del = i;
        ImGui::PopID();
        ImGui::PopID();
        i++;
    }
    ImGui::EndChild();
    if (del >= 0 && del < (int)inst->bookmarks.size())
        inst->bookmarks.erase(inst->bookmarks.begin() + del);
}

// ---------------------------------------------------------------- M5 Zaman Cizelgesi
static void M5History(InstanceInfo* inst) {
    static unsigned long long addrs[60];
    static char labels[60][64];
    static int cur = -1;

    int n = MVP_NavList(inst, addrs, labels, 60, &cur);
    if (ImGui::Button("<< Geri")) MVP_NavBack(inst);
    ImGui::SameLine();
    if (ImGui::Button("Ileri >>")) MVP_NavForward(inst);
    ImGui::SameLine();
    if (ImGui::Button("Gecmisi Temizle")) MVP_NavClear();
    ImGui::SameLine();
    ImGui::TextDisabled("%d adim — uygulamanin gercek sokum gezinme kaydi", n);
    ImGui::Separator();
    if (n <= 0) { ImGui::TextDisabled("gecmis bos — bir yerlere atlayin"); return; }
    ImGui::BeginChild("nav", ImVec2(-1, -1), true);
    for (int i = 0; i < n; i++) {
        ImGui::PushID(i);
        char row[160];
        const char* mark = (i == cur) ? "=>" : "  ";
        snprintf(row, sizeof row, "%s %2d. %s  %s", mark, i, HexS(addrs[i]),
            labels[i][0] ? labels[i] : "");
        if (i == cur) ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.4f, 1), "%s", row);
        else if (ImGui::Selectable(row)) MVP_Goto(addrs[i], inst);
        ImGui::PopID();
    }
    ImGui::EndChild();
}

} // namespace ufeat

// ---------------------------------------------------------------- disa acik giri?ler? — in main.cpp
// (ui_features.cpp'den ça?r?lan köprüler main.cpp'te tan?ml?)

using namespace ufeat;

void RenderFeatureHub(InstanceInfo* inst) {
    // F8: hub'u aç/kapa (menüler açık kalabilir)
    if (ImGui::IsKeyPressed(ImGuiKey_F8, false)) g_open[0] = !g_open[0];
    g_drawnThisFrame = 0;
    g_hubDrawnLastFrame = false;

    if (g_open[0]) { RenderHub(inst); g_hubDrawnLastFrame = true; }

    // kapalıyken küçük kalıcı düğme (menülerden biri açıksa hep görünür)
    if (!g_open[0]) {
        bool any = false;
        for (int i = 1; i < 16; i++) any = any || g_open[i];
        if (any) {
            ImGui::SetNextWindowPos(ImVec2(8, 8), ImGuiCond_Always);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(20, 22, 28, 220));
            ImGui::Begin("##featbadge", nullptr, ImGuiWindowFlags_NoTitleBar |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize |
                ImGuiWindowFlags_NoFocusOnAppearing);
            ImGui::PopStyleColor();
            if (ImGui::Button("F8 Ozellik Merkezi")) g_open[0] = true;
            ImGui::End();
        }
    }

    // menü gövdeleri (klasik + tüm tasarımların üstünde). Begin daralırsa
    // gövde atlanır ama FeatEnd() her durumda çağrılır (ImGui kuralı).
    if (g_open[FEAT_SEARCH]) { if (FeatBegin(FEAT_SEARCH, "M1 Arama Merkezi",
        ImVec2(70, 90), ImVec2(620, 430))) { M1Search(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_XREF]) { if (FeatBegin(FEAT_XREF, "M2 XRef Laboratuvari",
        ImVec2(120, 120), ImVec2(560, 560))) { M2Xref(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_PATCH]) { if (FeatBegin(FEAT_PATCH, "M3 Yama Atolyesi",
        ImVec2(170, 140), ImVec2(560, 520))) { M3Patch(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_BOOKMARK]) { if (FeatBegin(FEAT_BOOKMARK, "M4 Yer Imleri",
        ImVec2(220, 160), ImVec2(480, 360))) { M4Bookmarks(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_HISTORY]) { if (FeatBegin(FEAT_HISTORY, "M5 Zaman Cizelgesi",
        ImVec2(270, 180), ImVec2(500, 420))) { M5History(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_STATS]) { if (FeatBegin(FEAT_STATS, "M6 Istatistik Merkezi",
        ImVec2(320, 200), ImVec2(620, 540))) { M6Stats(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_SECTIONS]) { if (FeatBegin(FEAT_SECTIONS, "M7 Bolum Kasifi",
        ImVec2(370, 220), ImVec2(640, 420))) { M7Sections(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_IMPORTS]) { if (FeatBegin(FEAT_IMPORTS, "M8 Import Denetcisi",
        ImVec2(420, 240), ImVec2(560, 520))) { M8Imports(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_STRINGS]) { if (FeatBegin(FEAT_STRINGS, "M9 Dizge Madencisi",
        ImVec2(470, 260), ImVec2(680, 480))) { M9Strings(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_SYMBOLS]) { if (FeatBegin(FEAT_SYMBOLS, "M10 Sembol Cozumleyici",
        ImVec2(520, 280), ImVec2(560, 460))) { M10Symbols(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_BP_CALL]) { if (FeatBegin(FEAT_BP_CALL, "M11 Cagri Agi (Blueprint)",
        ImVec2(90, 110), ImVec2(860, 560))) { M11CallGraph(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_BP_FLOW]) { if (FeatBegin(FEAT_BP_FLOW, "M12 Akis Haritasi (Blueprint)",
        ImVec2(140, 130), ImVec2(780, 600))) { M12FlowMap(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_BP_SPIDER]) { if (FeatBegin(FEAT_BP_SPIDER, "M13 Referans Orumcegi (Blueprint)",
        ImVec2(190, 150), ImVec2(820, 600))) { M13Spider(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_BP_IMAGE]) { if (FeatBegin(FEAT_BP_IMAGE, "M14 Goruntu Mimarisi (Blueprint)",
        ImVec2(240, 170), ImVec2(900, 600))) { M14ImageBoard(inst); g_drawnThisFrame++; } FeatEnd(); }
    if (g_open[FEAT_BP_PIPE]) { if (FeatBegin(FEAT_BP_PIPE, "M15 Analiz Hatti (Blueprint)",
        ImVec2(290, 190), ImVec2(880, 420))) { M15Pipeline(inst); g_drawnThisFrame++; } FeatEnd(); }
}
