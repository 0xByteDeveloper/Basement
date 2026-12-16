// ui_features2.cpp — v9 (x5): Özellik Merkezi menüleri M6..M10.
// Istatistik Merkezi (gerçek entropi/histogram), Bolum Kasifi (bayrak
// çözümü), Import Denetcisi (DLL ağacı), Dizge Madencisi (kendi ASCII+UTF16
// tarayıcısı), Sembol Cozumleyici (iki yönlü çözüm). Tüm sayılar gerçek.

#include "ui_features_internal.h"

namespace ufeat {

// ---------------------------------------------------------------- M6 Istatistik
static double g_entGlobal = -1;
static std::vector<double> g_entSecs;
static std::string g_entFor;             // hangi örnek için hesaplandı

void M6Stats(InstanceInfo* inst) {
    static int histWin = 0;              // 0 tümü 1 mevcut bölüm 2 görünüm çevresi
    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }

    bool need = (g_entFor != inst->id);
    ImGui::TextColored(ImVec4(0.6f, 0.85f, 1.0f, 1), "%s", inst->name.c_str());
    ImGui::SameLine();
    if (need) ImGui::TextDisabled("(hesaplanmadi)");
    if (ImGui::Button("Yeniden Hesapla")) need = true;
    if (need) {
        double t0 = ImGui::GetTime();
        g_entSecs.clear();
        g_entGlobal = Entropy(inst->mem.data.data(), inst->mem.data.size());
        for (auto& s : inst->pe.secs) {
            size_t avail = (size_t)s.va < inst->mem.data.size()
                ? inst->mem.data.size() - s.va : 0;
            size_t nn = (size_t)s.vSz < avail ? (size_t)s.vSz : avail;
            g_entSecs.push_back(Entropy(inst->mem.data.data() + s.va, nn));
        }
        g_entFor = inst->id;
        ImGui::SameLine();
        ImGui::TextDisabled("(%.1f ms)", (ImGui::GetTime() - t0) * 1000.0);
    }
    ImGui::Separator();

    // genel kartlar
    size_t zero = 0;
    const u8* d = inst->mem.data.data();
    size_t n = inst->mem.data.size();
    size_t step = n / 200000 ? n / 200000 : 1;
    size_t used = 0;
    for (size_t i = 0; i < n; i += step) { if (!d[i]) zero++; used++; }
    double zeroPct = used ? 100.0 * (double)zero / (double)used : 0;
    ImGui::BulletText("boyut: %u KB   taban: %s   EP: %s",
        (unsigned)(n / 1024), HexS(inst->mem.base),
        HexS(inst->mem.base + inst->pe.ep));
    ImGui::BulletText("GENEL ENTROPI: %.4f / 8.00   (7.9+ = sikistirilmis/sifreli olasiligi)",
        g_entGlobal);
    ImGui::BulletText("sifir orani: %.2f%%   bolum: %u   DLL: %zu",
        zeroPct, (unsigned)inst->pe.numSec, inst->pe.imps.size());

    // bolum bazli entropi
    ImGui::Separator();
    ImGui::TextUnformatted("BOLUM ENTROPIIERI");
    if (ImGui::BeginTable("ents", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("bolum");
        ImGui::TableSetupColumn("vSz");
        ImGui::TableSetupColumn("entropi");
        ImGui::TableSetupColumn("yazi");
        ImGui::TableHeadersRow();
        for (size_t i = 0; i < inst->pe.secs.size() && i < g_entSecs.size(); i++) {
            auto& s = inst->pe.secs[i];
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted(s.name);
            ImGui::TableNextColumn(); ImGui::Text("%u", s.vSz);
            ImGui::TableNextColumn(); ImGui::Text("%.3f", g_entSecs[i]);
            ImGui::TableNextColumn();
            float w = ImGui::GetContentRegionAvail().x;
            if (w > 4) {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImVec2 a = ImGui::GetCursorScreenPos();
                dl->AddRectFilled(a, ImVec2(a.x + w * (float)(g_entSecs[i] / 8.0), a.y + 10),
                    g_entSecs[i] > 7.0 ? IM_COL32(255, 150, 90, 255) : IM_COL32(110, 200, 130, 255));
                dl->AddRect(a, ImVec2(a.x + w, a.y + 10), IM_COL32(70, 74, 84, 255));
                ImGui::Dummy(ImVec2(w, 12));
            }
        }
        ImGui::EndTable();
    }

    // bayt histogrami
    ImGui::Separator();
    const char* hwins[3] = { "tum goruntu", "mevcut bolum", "gorunum cevresi (2 KB)" };
    ImGui::SetNextItemWidth(180);
    ImGui::Combo("pencere", &histWin, hwins, 3);
    ImGui::SameLine();
    float counts[256];
    memset(counts, 0, sizeof counts);
    const u8* hp = nullptr; size_t hn = 0;
    if (histWin == 0) { hp = d; hn = n; }
    else if (histWin == 1) {
        const SecInfo* s = SectionOf(inst, inst->viewAddr);
        if (s) { hp = d + s->va; hn = s->vSz; }
    }
    else {
        u64 a = inst->viewAddr - inst->mem.base;
        u64 lo = a > 1024 ? a - 1024 : 0;
        u64 hi = a + 1024 < n ? a + 1024 : n;
        hp = d + lo; hn = (size_t)(hi - lo);
    }
    float mx = 1;
    if (hp && hn) {
        size_t st = hn / 100000 ? hn / 100000 : 1;
        for (size_t i = 0; i < hn; i += st) { counts[hp[i]]++; }
        for (int i = 0; i < 256; i++) if (counts[i] > mx) mx = counts[i];
    }
    ImGui::TextDisabled("maks %.0f gorunme", mx);
    ImGui::PlotHistogram("##hist", counts, 256, 0, nullptr, 0.0f, mx,
        ImVec2(ImGui::GetContentRegionAvail().x, 110));
    ImGui::TextUnformatted("0x00  ........................  0xFF");
}

// ---------------------------------------------------------------- M7 Bolum Kasifi
void M7Sections(InstanceInfo* inst) {
    static char flt[32] = "";
    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }
    ImGui::SetNextItemWidth(200);
    ImGui::InputTextWithHint("##f", "bolum adina gore filtrele", flt, sizeof flt);
    ImGui::SameLine();
    ImGui::TextDisabled("%u bolum — satira tikla: git", (unsigned)inst->pe.numSec);
    u32 tot = 0;
    for (auto& s : inst->pe.secs) tot += s.vSz;
    if (ImGui::BeginTable("secs", 7, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("#");
        ImGui::TableSetupColumn("ad");
        ImGui::TableSetupColumn("va");
        ImGui::TableSetupColumn("vSz");
        ImGui::TableSetupColumn("kaplama");
        ImGui::TableSetupColumn("bayraklar");
        ImGui::TableSetupColumn("ham");
        ImGui::TableHeadersRow();
        int i = 0;
        for (auto& s : inst->pe.secs) {
            i++;
            if (flt[0] && !ContainsCI(s.name, flt)) continue;
            ImGui::PushID(i);
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("%d", i);
            ImGui::TableNextColumn();
            char rn[96];
            snprintf(rn, sizeof rn, "%s", s.name);
            if (ImGui::Selectable(rn)) MVP_Goto(inst->mem.base + s.va, inst);
            ImGui::TableNextColumn(); ImGui::Text("+%X", s.va);
            ImGui::TableNextColumn(); ImGui::Text("%u", s.vSz);
            ImGui::TableNextColumn();
            float w = ImGui::GetContentRegionAvail().x;
            if (w > 4 && tot) {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImVec2 a = ImGui::GetCursorScreenPos();
                float fr = (float)s.vSz / (float)tot;
                bool code = (s.chars & 0x20) != 0;
                dl->AddRectFilled(a, ImVec2(a.x + w * fr, a.y + 9),
                    code ? IM_COL32(110, 190, 130, 255) : IM_COL32(120, 140, 190, 255));
                dl->AddRect(a, ImVec2(a.x + w, a.y + 9), IM_COL32(70, 74, 84, 255));
                ImGui::Dummy(ImVec2(w, 11));
            }
            ImGui::TableNextColumn();
            char fl[80] = "";
            if (s.chars & 0x20) strcat(fl, "KOD ");
            if (s.chars & 0x40) strcat(fl, "VERI ");
            if (s.chars & 0x40000000u) strcat(fl, "OKUNUR ");
            if (s.chars & 0x80000000u) strcat(fl, "YAZILABILIR ");
            if (s.chars & 0x20000000u) strcat(fl, "CALISTIRILABILIR");
            ImGui::TextUnformatted(fl[0] ? fl : "-");
            ImGui::TableNextColumn();
            ImGui::TextDisabled("raw +%X (%u)", s.raw, s.rawSz);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::Separator();
    const SecInfo* big = nullptr;
    for (auto& s : inst->pe.secs) if (!big || s.vSz > big->vSz) big = &s;
    if (big) {
        ImGui::TextDisabled("en buyuk: %s (%u bayt — goruntunun %%%.1f'i)",
            big->name, big->vSz, tot ? 100.0f * (float)big->vSz / (float)tot : 0.0f);
    }
}

// ---------------------------------------------------------------- M8 Import
void M8Imports(InstanceInfo* inst) {
    static char flt[48] = "";
    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }
    u32 totF = 0, ordOnly = 0;
    for (auto& d : inst->pe.imps) {
        totF += (u32)d.funcs.size();
        for (auto& f : d.funcs) if (f.name.empty() || f.name[0] == '#') ordOnly++;
    }
    ImGui::BulletText("%zu DLL, %u fonksiyon, %u yalniz-ordinalli",
        inst->pe.imps.size(), totF, ordOnly);
    ImGui::SetNextItemWidth(260);
    ImGui::InputTextWithHint("##f", "dll/fonksiyon adina gore filtrele", flt, sizeof flt);
    ImGui::Separator();
    ImGui::BeginChild("imps", ImVec2(-1, -1), true);
    for (size_t di = 0; di < inst->pe.imps.size(); di++) {
        auto& d = inst->pe.imps[di];
        bool dllMatch = !flt[0] || ContainsCI(d.name.c_str(), flt);
        bool anyF = dllMatch;
        if (!anyF) for (auto& f : d.funcs) if (ContainsCI(f.name.c_str(), flt)) { anyF = true; break; }
        if (!anyF) continue;
        ImGui::PushID((int)di);
        if (ImGui::TreeNode(d.name.c_str(), "%s (%zu fonksiyon)", d.name.c_str(), d.funcs.size())) {
            for (size_t fi = 0; fi < d.funcs.size(); fi++) {
                auto& f = d.funcs[fi];
                if (flt[0] && !ContainsCI(f.name.c_str(), flt)) continue;
                ImGui::PushID((int)fi);
                char row[168];
                snprintf(row, sizeof row, "  %s  %s%s",
                    f.name[0] ? f.name.c_str() : "(isimsiz)",
                    HexS(f.iatAddr), f.ord ? " *" : "");
                if (ImGui::Selectable(row)) MVP_Goto(f.iatAddr, inst);
                ImGui::PopID();
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::TextDisabled("* = ordinalli import — liste satirina tikla: IAT'a git");
}

// ---------------------------------------------------------------- M9 Dizge
struct SRow { u64 addr; char text[112]; u32 len; bool utf16; };
static std::vector<SRow> g_strRows;
static std::string g_strFor;
static double g_strMs = 0;
static u32 g_strTotal = 0;

void M9Strings(InstanceInfo* inst) {
    static char flt[48] = "";
    static int minLen = 5, mode = 2;   // 0 ascii 1 utf16 2 ikisi
    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }

    ImGui::SetNextItemWidth(90);
    ImGui::InputInt("min uzunluk", &minLen);
    if (minLen < 3) minLen = 3;
    if (minLen > 64) minLen = 64;
    ImGui::SameLine();
    const char* modes[3] = { "ASCII", "UTF16", "ikisi" };
    ImGui::SetNextItemWidth(110);
    ImGui::Combo("mod", &mode, modes, 3);
    ImGui::SameLine();
    bool doScan = (g_strFor != inst->id);   // ilk açılışta otomatik
    if (ImGui::Button("Tara (tum goruntu)")) doScan = true;
    if (doScan) {
        double t0 = ImGui::GetTime();
        g_strRows.clear(); g_strTotal = 0;
        const u8* d = inst->mem.data.data();
        size_t n = inst->mem.data.size();
        // ASCII
        if (mode == 0 || mode == 2) {
            size_t rs = 0, rl = 0;
            for (size_t i = 0; i <= n; i++) {
                bool pr = i < n && d[i] >= 32 && d[i] < 127;
                if (pr) { if (!rl) rs = i; rl++; }
                else {
                    if (rl >= (size_t)minLen && rl <= 4096) {
                        g_strTotal++;
                        if (g_strRows.size() < 4000) {
                            SRow r; r.addr = inst->mem.base + rs; r.utf16 = false; r.len = (u32)rl;
                            size_t cl = rl < 111 ? rl : 111;
                            memcpy(r.text, d + rs, cl); r.text[cl] = 0;
                            g_strRows.push_back(r);
                        }
                    }
                    rl = 0;
                }
            }
        }
        // UTF16LE
        if (mode == 1 || mode == 2) {
            size_t rs = 0, rl = 0;
            for (size_t i = 0; i + 1 <= n; i += 2) {
                bool pr = i + 1 < n && d[i] >= 32 && d[i] < 127 && d[i + 1] == 0;
                if (pr) { if (!rl) rs = i; rl++; }
                else {
                    if (rl >= (size_t)minLen) {
                        g_strTotal++;
                        if (g_strRows.size() < 4000) {
                            SRow r; r.addr = inst->mem.base + rs; r.utf16 = true; r.len = (u32)(rl * 2);
                            size_t cl = rl < 55 ? rl : 55;
                            for (size_t k = 0; k < cl; k++) r.text[k] = (char)d[rs + k * 2];
                            r.text[cl] = 0;
                            g_strRows.push_back(r);
                        }
                    }
                    rl = 0;
                }
            }
        }
        g_strMs = (ImGui::GetTime() - t0) * 1000.0;
        g_strFor = inst->id;
    }
    ImGui::SameLine();
    if (ImGui::Button("CSV'ye Yaz")) {
        std::string out = "adres;uzunluk;kodlama;metin\n";
        for (auto& r : g_strRows) {
            char row[192];
            snprintf(row, sizeof row, "0x%llX;%u;%s;%s\n", (unsigned long long)r.addr,
                r.len, r.utf16 ? "utf16" : "ascii", r.text);
            out += row;
        }
        WriteTextFile("dizgeler.csv", out);
    }
    ImGui::Text("%u dizge (%zu listeli, %.1f ms)", g_strTotal, g_strRows.size(), g_strMs);
    ImGui::SetNextItemWidth(260);
    ImGui::InputTextWithHint("##sf", "metne gore filtrele", flt, sizeof flt);
    ImGui::Separator();
    if (g_strFor != inst->id) ImGui::TextDisabled("tarama yapilmadi — 'Tara' ile tum goruntuyu tara");
    else if (g_strRows.empty()) ImGui::TextDisabled("dizge bulunamadi");
    else {
        ImGui::BeginChild("strs", ImVec2(-1, -1), true);
        u32 shown = 0;
        for (auto& r : g_strRows) {
            if (flt[0] && !ContainsCI(r.text, flt)) continue;
            shown++;
            if (shown > 800) break;
            ImGui::PushID((int)(r.addr & 0xFFFFFFFF) ^ (int)r.len);
            char row[180];
            snprintf(row, sizeof row, "%s  %-6s %-4u %s", HexS(r.addr),
                r.utf16 ? "U16" : "ASC", r.len, r.text);
            if (ImGui::Selectable(row)) MVP_Goto(r.addr, inst);
            ImGui::PopID();
        }
        ImGui::EndChild();
        if (shown > 800) ImGui::TextDisabled("... ilk 800 satir gosterildi");
    }
}

// ---------------------------------------------------------------- M10 Sembol
void M10Symbols(InstanceInfo* inst) {
    static char addrT[32] = "", nameT[64] = "";
    if (!inst || !inst->loaded) { ImGui::TextDisabled("ornek yok"); return; }

    ImGui::TextUnformatted("ADRES -> SEMBOL");
    ImGui::SetNextItemWidth(140);
    ImGui::InputTextWithHint("##a", "0x adres", addrT, sizeof addrT);
    ImGui::SameLine();
    if (ImGui::Button("Coz")) {
        u64 a = ParseHex(addrT);
        if (a) MVP_Goto(a, inst);
    }
    u64 a = ParseHex(addrT);
    if (a) {
        std::string s = inst->syms.Resolve(a);
        char sec[24];
        SectionNameOf(inst, a, sec, sizeof sec);
        if (!s.empty()) ImGui::BulletText("sembol: %s  (%s)", s.c_str(), sec);
        else ImGui::BulletText("tam sembol yok — en yakin imports kaydini dene (%s)", sec);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("ISIM -> ADRES");
    ImGui::SetNextItemWidth(200);
    ImGui::InputTextWithHint("##n", "isim parcasi", nameT, sizeof nameT);
    ImGui::SameLine();
    ImGui::TextDisabled("canli filtre: %s", nameT[0] ? nameT : "(bos = ilk 400)");
    ImGui::BeginChild("syms", ImVec2(-1, -1), true);
    if (nameT[0]) {
        auto r = inst->syms.Search(nameT);
        int shown = 0;
        for (auto& p : r) {
            if (++shown > 300) break;
            ImGui::PushID(shown);
            char row[168];
            snprintf(row, sizeof row, "%s  %s", HexS(p.second), p.first.c_str());
            if (ImGui::Selectable(row)) MVP_Goto(p.second, inst);
            ImGui::PopID();
        }
        if (r.empty()) ImGui::TextDisabled("eslesme yok");
        if (shown > 300) ImGui::TextDisabled("... 300 satir");
    }
    else {
        // tam tablo (ilk 400)
        int shown = 0;
        for (auto& p : inst->syms.name2addr) {
            // yalniz "dll.func" tam adlari (kisa adlar ayni adresin tekrari)
            if (++shown > 400) break;
            ImGui::PushID(shown);
            char row[168];
            snprintf(row, sizeof row, "%s  %s", HexS(p.second), p.first.c_str());
            if (ImGui::Selectable(row)) MVP_Goto(p.second, inst);
            ImGui::PopID();
        }
        ImGui::TextDisabled("toplam %zu kayit (ilk 400)", inst->syms.name2addr.size());
    }
    ImGui::EndChild();
}

} // namespace ufeat

// ---- test sondaları (harness R6): gerçek tarama/hesap gerçekleşti mi ----
namespace ufeat {
size_t StrRowsCount() { return g_strRows.size(); }
u32 StrTotalCount() { return g_strTotal; }
double EntropyComputed() { return g_entGlobal; }
}
