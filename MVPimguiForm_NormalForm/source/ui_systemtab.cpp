// ui_systemtab.cpp — x11 YeniNesil kabuk govdesi. Bkz ui_systemtab.h.
#include "ui_systemtab.h"
#include "ui_form.h"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"
#include <cstring>
#include <cstdio>
#include <cmath>
#include <algorithm>

namespace sys {

// ---------------------------------------------------------------- sabitler
static const float RAIL_W   = 86.0f;
static const float ROW1_H   = 30.0f;   // Open/Attach/Save/Inst satiri
static const float ROW2_H   = 30.0f;   // Arama + Alan satiri
static const float STATUS_H = 26.0f;   // motor durum cubugu
static const float PART_W_DEF = 250.0f;
static const float CIRC_R    = 19.0f;  // yuvarlak sayfa dugmeleri

// ---------------------------------------------------------------- durum
struct SysPage {
    std::string label;
    std::string layout;      // FORMV1 (bos = motor hali "sayfa 1")
    int panels = 0, tabs = 0;
};

static SysCtx             g_ctx;
static int                g_tab = SYS_FIRSTLOOK;
static std::vector<SysPage> g_pages[SYS_COUNT];
static int                g_curPage[SYS_COUNT] = { 0, 0, 0 };
static std::vector<std::string> g_recents;
static int                g_selRecent = -1;
static int                g_flTab = 0;              // FirstLook TabBar
static bool               g_partVisible = true;     // PartYonetimPanel acik
static bool               g_partTopmost = true;     // default ACIK
static float              g_partW = PART_W_DEF;
static float              g_partAnim = 1.0f;        // 0=daralmis,1=tam (kayma)
static int                g_selInstSlot = 1;         // Instance Manager secimi
static std::vector<int>   g_instChecked;             // checkbox durumlari (slot)
static std::vector<char>  g_pmCollapsed;             // Panel Manager satir katlama
static char               g_search[128] = "";
static int                g_alanIdx = 0;             // "Alan:" preset secimi
static float              g_slideT = 0.0f, g_slideDir = 0.0f; // sayfa kaydirma
static int                g_nextPageOrd = 0;

// ---- PE-lite analiz (FirstLook PackerViewer) -------------------------------
struct PESec { char name[12]; unsigned vsize = 0, rawsize = 0, chars = 0; double ent = 0.0; };
struct PEAna {
    bool ok = false;
    std::string file, err;
    unsigned short machine = 0;
    unsigned ep = 0;
    int epSec = -1;
    std::vector<PESec> secs;
};
static PEAna g_ana;

static unsigned RdU32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (unsigned)(p[3] << 24); }
static unsigned short RdU16(const unsigned char* p) { return (unsigned short)(p[0] | (p[1] << 8)); }

static double Entropy(const unsigned char* p, size_t n) {
    if (!n) return 0.0;
    size_t cnt[256] = { 0 };
    for (size_t i = 0; i < n; i++) cnt[p[i]]++;
    double h = 0.0;
    for (int i = 0; i < 256; i++) {
        if (!cnt[i]) continue;
        double pr = (double)cnt[i] / (double)n;
        h -= pr * std::log2(pr);
    }
    return h;
}

static PEAna AnalyzePEFile(const std::string& path) {
    PEAna a;
    a.file = path;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { a.err = "dosya acilamadi"; return a; }
    std::vector<unsigned char> buf;
    unsigned char chunk[65536];
    size_t got;
    while ((got = fread(chunk, 1, sizeof chunk, f)) > 0) {
        buf.insert(buf.end(), chunk, chunk + got);
        if (buf.size() > 64u * 1024 * 1024) break;   // 64 MB tavan
    }
    fclose(f);
    if (buf.size() < 0x100) { a.err = "dosya cok kucuk (PE degil?)"; return a; }
    if (buf[0] != 'M' || buf[1] != 'Z') { a.err = "MZ imzasi yok"; return a; }
    unsigned lfan = RdU32(&buf[0x3c]);
    if (lfan + 24 > buf.size() || buf[lfan] != 'P' || buf[lfan + 1] != 'E') {
        a.err = "PE imzasi yok"; return a;
    }
    const unsigned char* coff = &buf[lfan + 4];
    a.machine = RdU16(coff);
    unsigned nsec = RdU16(coff + 2);
    unsigned optSize = RdU16(coff + 16);
    const unsigned char* opt = coff + 20;
    if (optSize >= 20) a.ep = RdU32(opt + 16);       // PE32 ve PE32+ ayni ofset
    const unsigned char* st = opt + optSize;         // bolum tablosu
    a.secs.resize(std::min(nsec, 96u));
    for (size_t i = 0; i < a.secs.size(); i++) {
        const unsigned char* r = st + i * 40;
        if (r + 40 > &buf[buf.size()]) { a.secs.resize(i); break; }
        PESec& s = a.secs[i];
        memcpy(s.name, r, 8);
        s.name[8] = 0;
        s.vsize = RdU32(r + 8);
        s.rawsize = RdU32(r + 16);
        s.chars = RdU32(r + 36);
        size_t n = std::min<size_t>(s.rawsize, 1024u * 1024u);
        if (r - &buf[0] + 40 <= buf.size() && n) {
            size_t off = (size_t)(RdU32(r + 20));    // PointerToRawData
            if (off < buf.size())
                s.ent = Entropy(&buf[off], std::min(n, buf.size() - off));
        }
        // EP bu bolumde mi? (RVA araligi)
        if (a.epSec < 0 && s.vsize && a.ep >= RdU32(r + 12) && a.ep < RdU32(r + 12) + s.vsize)
            a.epSec = (int)i;
    }
    a.ok = true;
    return a;
}

// paketleyici karari — saf fonksiyon (birim test edilebilir)
static std::string DetectPacker(const std::vector<PESec>& secs, int epSec) {
    auto has = [&](const char* n) {
        for (auto& s : secs) if (!strncmp(s.name, n, strlen(n))) return true;
        return false; };
    if (has("UPX0") || has("UPX1") || has("UPX2") || has(".UPX")) return "UPX";
    if (has(".aspack") || has(".adata")) return "ASPack";
    if (has(".themida") || has("themida")) return "Themida";
    if (has(".vmp0") || has(".vmp1") || has(".vmp2")) return "VMProtect";
    if (has(".nsp0") || has(".nsp1") || has(".nsp2")) return "NSPack";
    if (has(".petite")) return "Petite";
    if (has(".pebundle")) return "PEBundle";
    if (has(".mew")) return "MEW";
    if (has("pecompact") || has(".pcs")) return "PECompact";
    // davranis: son bolum calistirilabilir + yuksek entropi (paketlenmis veri)
    for (int i = (int)secs.size() - 1; i >= 0; i--) {
        const PESec& s = secs[i];
        if (s.chars & 0x20000000 /*EXECUTE*/) {
            if (s.ent > 7.2) return "bilinmeyen paketleyici (yuksek entropili kod bolumu)";
            break;
        }
    }
    if (epSec >= 0 && (unsigned)epSec + 1 == secs.size() && secs[epSec].ent > 6.8)
        return "giris noktasi son bolumde — supheli (paketleyici olasiligi)";
    return "packer bulunamadi (temiz gorunuyor)";
}

// ---------------------------------------------------------------- yardimcilar
static std::string BaseName(const std::string& p) {
    size_t s1 = p.find_last_of("/\\");
    std::string b = (s1 == std::string::npos) ? p : p.substr(s1 + 1);
    return b;
}
static std::string DirName(const std::string& p) {
    size_t s1 = p.find_last_of("/\\");
    return (s1 == std::string::npos) ? "." : p.substr(0, s1);
}

static void LoadRecents() {
    g_recents.clear();
    FILE* f = fopen("recents.txt", "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (n) g_recents.push_back(line);
    }
    fclose(f);
}
static void SaveRecents() {
    FILE* f = fopen("recents.txt", "w");
    if (!f) return;
    for (auto& r : g_recents) fprintf(f, "%s\n", r.c_str());
    fclose(f);
}

static std::string EmptyPageLayout() {
    // tek bos panel: kok GROUP (id 1), sekme yok
    return "FORMV1\nV 1\nN 1 G -1 -1 0\nR 1\nM -1\n";
}

static void SyncPageStats(int tabIdx) {
    if (tabIdx != SYS_SIMREV) return;
    SysPage& pg = g_pages[tabIdx][g_curPage[tabIdx]];
    pg.panels = ui_form::FormPanelCount();
    pg.tabs = ui_form::FormTabCount();
}

// sayfa gecisi: simdiki agaci KAYDET, hedef agaci geri yukle
static void EnterPage(int tabIdx, int newIdx) {
    if (tabIdx < 0 || tabIdx >= SYS_COUNT) return;
    auto& pages = g_pages[tabIdx];
    if (newIdx < 0 || newIdx >= (int)pages.size() || newIdx == g_curPage[tabIdx]) return;
    SysPage& from = pages[g_curPage[tabIdx]];
    SysPage& to = pages[newIdx];
    if (tabIdx == SYS_SIMREV) {
        ui_form::FormLayoutSave(from.layout);
        from.panels = ui_form::FormPanelCount();
        from.tabs = ui_form::FormTabCount();
        if (to.layout.empty()) to.layout = EmptyPageLayout();
        ui_form::FormLayoutLoad(to.layout);
    }
    g_curPage[tabIdx] = newIdx;
    if (tabIdx == SYS_SIMREV) {
        g_slideDir = (newIdx > 0) ? 1.0f : -1.0f;   // kayma yonu
        g_slideT = 1.0f;
    }
}

static void EnterTab(int idx) {
    if (idx == g_tab || idx < 0 || idx >= SYS_COUNT) return;
    SyncPageStats(g_tab);
    g_tab = idx;
}

// ---------------------------------------------------------------- sol ray
static void DrawRail(ImVec2 s) {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(RAIL_W, s.y), IM_COL32(16, 18, 24, 255));
    dl->AddLine(ImVec2(RAIL_W - 1, 0), ImVec2(RAIL_W - 1, s.y), IM_COL32(45, 50, 62, 255), 1.0f);
    dl->AddText(ImVec2(10, 8), IM_COL32(255, 176, 46, 255), "SYSTEM");
    dl->AddText(ImVec2(10, 24), IM_COL32(110, 118, 132, 255), "TAB");

    struct Item { const char* label; const char* glyph; };
    Item items[3] = {
        { "FirstLook",   "\xEF\x81\xB2" },
        { "SimRevWorld", "\xEF\x84\xA0" },
        { "Resources",   "\xEF\x81\xBB" },
    };
    float y = 64.0f;
    for (int i = 0; i < 3; i++) {
        ImVec2 a(0, y), b(RAIL_W - 1, y + 78);
        bool active = (g_tab == i);
        bool hov = ImGui::IsMouseHoveringRect(a, b, false);
        if (active) {
            dl->AddRectFilled(a, b, IM_COL32(30, 34, 46, 255));
            dl->AddRectFilled(ImVec2(0, y + 4), ImVec2(3.5f, y + 74), IM_COL32(255, 176, 46, 255));
        } else if (hov) {
            dl->AddRectFilled(a, b, IM_COL32(24, 27, 36, 255));
        }
        // bas harf rozeti (varsayilan fontta garantili)
        char bb[2] = { items[i].label[0], 0 };
        float by = y + 10;
        dl->AddRectFilled(ImVec2((RAIL_W - 34) / 2, by), ImVec2((RAIL_W + 34) / 2, by + 22),
            active ? IM_COL32(46, 40, 18, 255) : IM_COL32(24, 27, 36, 255), 5.0f);
        dl->AddRect(ImVec2((RAIL_W - 34) / 2, by), ImVec2((RAIL_W + 34) / 2, by + 22),
            active ? IM_COL32(255, 176, 46, 200) : IM_COL32(60, 66, 80, 255), 5.0f, 0, 1.2f);
        ImVec2 bts = ImGui::CalcTextSize(bb);
        dl->AddText(ImVec2((RAIL_W - bts.x) / 2, by + 4), active ? IM_COL32(255, 176, 46, 255) : IM_COL32(150, 158, 172, 255), bb);
        // etiketi satirlara bol (dar ray)
        const char* lbl = items[i].label;
        float ty = y + 36;
        const char* p = lbl;
        while (*p) {
            const char* q = p; int n = 0;
            while (*q && n < 9) { q++; n++; }
            char piece[12]; memcpy(piece, p, n); piece[n] = 0;
            ImVec2 ts = ImGui::CalcTextSize(piece);
            dl->AddText(ImVec2((RAIL_W - ts.x) / 2, ty), active ? IM_COL32(235, 238, 245, 255) : IM_COL32(150, 158, 172, 255), piece);
            ty += ts.y + 1;
            p = q;
        }
        if (ImGui::IsMouseHoveringRect(a, b, false) && ImGui::IsMouseClicked(0) && g_tab != i)
            EnterTab(i);
        y += 84.0f;
    }
    // alt bilgi: sayfa rozetleri
    char badge[32];
    snprintf(badge, sizeof badge, "%d sayfa", (int)g_pages[g_tab].size());
    ImVec2 bs = ImGui::CalcTextSize(badge);
    dl->AddText(ImVec2((RAIL_W - bs.x) / 2, s.y - 46), IM_COL32(96, 104, 120, 255), badge);
}

// ---------------------------------------------------------------- FirstLook
static void DrawFirstLook(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos(ImVec2(x, y));
    ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.061f, 0.070f, 0.094f, 1.0f));
    ImGui::Begin("##firstlook", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);
    ImGui::Dummy(ImVec2(0, 10));
    {
        const char* t1 = "FIRSTLOOK";
        ImVec2 t1s = ImGui::CalcTextSize(t1);
        ImGui::SameLine((w - t1s.x) / 2 - 10);
        ImGui::TextColored(ImVec4(1.0f, 0.69f, 0.18f, 1), "%s", t1);
    }
    ImGui::TextDisabled("projeye giris kapisindasin — bir exe/dll sec, packer'a bak, sonra SimRevWorld'e gec");
    ImGui::Spacing();

    if (ImGui::BeginTabBar("##fltab")) {
        if (ImGui::BeginTabItem("Projeler")) {
            g_flTab = 0;
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.85f, 0.87f, 0.92f, 1), "SON ACILAN PROJELER (exe / dll)");
            ImGui::Separator();
            if (g_recents.empty()) {
                ImGui::Spacing();
                ImGui::TextDisabled("henutz proje yok — 'Proje Ac' ile basla veya 'Process Sec'");
            } else {
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.16f, 0.16f, 0.16f, 1.0f));
                if (ImGui::BeginListBox("##recents", ImVec2(-1, std::min(28.0f * g_recents.size() + 12.0f, h * 0.55f)))) {
                    for (size_t i = 0; i < g_recents.size(); i++) {
                        bool sel = ((int)i == g_selRecent);
                        const std::string& r = g_recents[i];
                        if (ImGui::Selectable((BaseName(r) + "##r" + std::to_string(i)).c_str(), sel)) {
                            g_selRecent = (int)i;
                            g_ana = AnalyzePEFile(r);
                            g_flTab = 1;   // proje secildi → PackerViewer'a gec
                        }
                        ImGui::SameLine(0, 8);
                        ImGui::TextDisabled("%s", DirName(r).c_str());
                    }
                    ImGui::EndListBox();
                }
                ImGui::PopStyleColor();
                if (g_selRecent >= 0 && g_selRecent < (int)g_recents.size())
                    if (ImGui::Button(("Seciliyi Ac: " + BaseName(g_recents[g_selRecent])).c_str(), ImVec2(-1, 0)))
                        if (g_ctx.openFile) g_ctx.openFile();
            }
            ImGui::Spacing();
            // dugmeler: yeni button1 = proje ac, button2 = process sec
            float bw = (w - 40) / 2;
            if (ImGui::Button("Proje Ac", ImVec2(bw, 34))) { if (g_ctx.openFile) g_ctx.openFile(); }
            ImGui::SameLine(0, 12);
            if (ImGui::Button("Process Sec", ImVec2(bw, 34))) { if (g_ctx.attachProcess) g_ctx.attachProcess(); }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("PackerViewer")) {
            g_flTab = 1;
            ImGui::Spacing();
            if (!g_ana.ok && g_ana.err.empty()) {
                ImGui::TextDisabled("once Projeler sekmesinden bir proje sec ya da Proje Ac");
            } else if (!g_ana.ok) {
                ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "analiz basarisiz: %s", g_ana.err.c_str());
            } else {
                std::string verdict = DetectPacker(g_ana.secs, g_ana.epSec);
                bool suspicious = verdict.find("bulunamadi") == std::string::npos;
                ImGui::TextColored(suspicious ? ImVec4(1, 0.69f, 0.18f, 1) : ImVec4(0.5f, 1, 0.5f, 1),
                    "PACKER: %s", verdict.c_str());
                ImGui::TextDisabled("dosya: %s", BaseName(g_ana.file).c_str());
                ImGui::Text("machine: 0x%04X   giris noktasi: 0x%08X   bolum: %zu",
                    g_ana.machine, g_ana.ep, g_ana.secs.size());
                if (g_ana.epSec >= 0 && g_ana.epSec < (int)g_ana.secs.size())
                    ImGui::Text("EP bolumu: %s (entropi %.2f)", g_ana.secs[g_ana.epSec].name, g_ana.secs[g_ana.epSec].ent);
                ImGui::Separator();
                if (ImGui::BeginTable("##secs", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    ImGui::TableSetupColumn("Bolum");
                    ImGui::TableSetupColumn("Sanal");
                    ImGui::TableSetupColumn("Ham");
                    ImGui::TableSetupColumn("Entropi");
                    ImGui::TableSetupColumn("R/W/X");
                    ImGui::TableHeadersRow();
                    for (auto& sc : g_ana.secs) {
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn(); ImGui::TextUnformatted(sc.name);
                        ImGui::TableNextColumn(); ImGui::Text("0x%X", sc.vsize);
                        ImGui::TableNextColumn(); ImGui::Text("0x%X", sc.rawsize);
                        ImGui::TableNextColumn(); ImGui::Text("%.2f", sc.ent);
                        ImGui::TableNextColumn(); ImGui::Text("%c%c%c",
                            (sc.chars & 0x40000000) ? 'R' : '-',
                            (sc.chars & 0x80000000) ? 'W' : '-',
                            (sc.chars & 0x20000000) ? 'X' : '-');
                    }
                    ImGui::EndTable();
                }
                ImGui::TextDisabled("entropi > 7.2 + calistirilabilir son bolum = paketlenme sinyali");
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
    ImGui::PopStyleColor();
}

// ---------------------------------------------------------------- Resources
static void DrawResources(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos(ImVec2(x, y));
    ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.061f, 0.070f, 0.094f, 1.0f));
    ImGui::Begin("##resources", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::Dummy(ImVec2(0, 10));
    {
        const char* t1 = "RESOURCES";
        ImVec2 t1s = ImGui::CalcTextSize(t1);
        ImGui::SameLine((w - t1s.x) / 2 - 10);
        ImGui::TextColored(ImVec4(1.0f, 0.69f, 0.18f, 1), "%s", t1);
    }
    ImGui::Spacing();
    if (ImGui::CollapsingHeader("Motor Kaynaklari", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::BulletText("panel: %d   sekme: %d   yuzen: %d",
            ui_form::FormPanelCount(), ui_form::FormTabCount(), ui_form::FormFloatCount());
        ImGui::BulletText("sayfalar — FirstLook %d, SimRevWorld %d, Resources %d",
            SysPageCount(SYS_FIRSTLOOK), SysPageCount(SYS_SIMREV), SysPageCount(SYS_RESOURCES));
        ImGui::BulletText("kabuk: SystemTab x11 (sol ray kaybolmaz)");
    }
    if (ImGui::CollapsingHeader("Sistem", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::BulletText("ImGui %s", IMGUI_VERSION);
        ImGui::BulletText("display: %.0f x %.0f", ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);
        ImGui::BulletText("frame sayisi: %d", (int)ImGui::GetFrameCount());
    }
    if (ImGui::CollapsingHeader("Kisayollar", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::BulletText("Shift + panel ustu kolu: paneli tasi (merkez=birlestir, kenar=ayir)");
        ImGui::BulletText("Ctrl+O / Ctrl+N / Ctrl+S: ac / ekle / kaydet");
        ImGui::BulletText("Ctrl+Alt+Z: yerlesim geri al   F5: dock.ini yeniden yukle");
        ImGui::BulletText("sekmeyi cift tik: paneli buyut   orta tik: kapat");
    }
    ImGui::End();
    ImGui::PopStyleColor();
}

// ---------------------------------------------------------------- satirlar
// ust satir: Open/Attach/Save ... Inst:N — altina arama + Alan (SimRevWorld)
static void DrawSimRows(float x, float w) {
    ImGui::SetNextWindowPos(ImVec2(x, 0));
    ImGui::SetNextWindowSize(ImVec2(w, ROW1_H + ROW2_H));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.078f, 0.086f, 0.11f, 1.0f));
    ImGui::Begin("##simrows", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);
    if (ImGui::Button("Open", ImVec2(74, ROW1_H - 8))) { if (g_ctx.openFile) g_ctx.openFile(); }
    ImGui::SameLine(); if (ImGui::Button("Attach", ImVec2(74, ROW1_H - 8))) { if (g_ctx.attachProcess) g_ctx.attachProcess(); }
    ImGui::SameLine(); if (ImGui::Button("Save", ImVec2(74, ROW1_H - 8))) { if (g_ctx.saveFile) g_ctx.saveFile(); }
    ImGui::SameLine();
    ImGui::Dummy(ImVec2(10, 1));
    ImGui::SameLine();
    // sag tarafa: instance sayaci (F9 tarzi "Inst:0" etiketi)
    char inst[32];
    int nInst = g_ctx.listInstances ? (int)g_ctx.listInstances().size() : 0;
    snprintf(inst, sizeof inst, "Inst: %d", nInst);
    float instW = ImGui::CalcTextSize(inst).x + 16;
    float rightX = w - instW - 12;
    float curX = ImGui::GetCursorPosX();
    if (curX < rightX) ImGui::SetCursorPosX(rightX);
    ImGui::TextDisabled("%s", inst);

    // ---- ikinci satir: ARAMA KUTUSU + "Alan:" (Inst satirinin ALTINDA)
    ImGui::Separator();
    ImGui::PushItemWidth(260);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.11f, 0.14f, 1.0f));
    bool enter = ImGui::InputTextWithHint("##ara", "ara: adres (hex) veya simge — Enter", g_search, sizeof g_search,
        ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopStyleColor();
    ImGui::PopItemWidth();
    if (enter && g_search[0] && g_ctx.gotoAddress) { g_ctx.gotoAddress(g_search); }
    ImGui::SameLine(0, 10);
    ImGui::TextDisabled("Alan:");
    ImGui::SameLine(0, 6);
    ImGui::PushItemWidth(150);
    const char* alanlar[] = { "Classic 6 panel", "2 sutun", "3 sutun", "L kose", "2x2", "Odak", "Yigin" };
    if (ImGui::Combo("##alan", &g_alanIdx, alanlar, 7))
        ui_form::FormApplyPreset(g_alanIdx);
    ImGui::PopItemWidth();
    ImGui::SameLine(0, 10);
    ImGui::TextDisabled("sayfa %d/%d — Shift: panel kolu", g_curPage[SYS_SIMREV] + 1, (int)g_pages[SYS_SIMREV].size());
    ImGui::End();
    ImGui::PopStyleColor();
}

static void FormLayoutSaveInto(int pageIdx);   // ileri bildirim

// ------------------------------------------------------- yuvarlak sayfa dugmeleri
// sag kenar: ">" sonraki sayfa + "+" yeni sayfa; sol kenar: "<" onceki.
// Panel Manager'dan suruklenen paneli da buraya birakabilirsin → sayfaya tasir.
static void DrawPageCircles(float dockX, float areaTop, float areaH, float areaW) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImGuiIO& io = ImGui::GetIO();
    auto& pages = g_pages[SYS_SIMREV];
    int cur = g_curPage[SYS_SIMREV];
    float midY = areaTop + areaH / 2;

    struct Circ { ImVec2 c; const char* glyph; const char* tip; int act; }; // act: -1 yok, 0 onceki, 1 sonraki, 2 ekle
    Circ cs[3];
    int n = 0;
    if (cur > 0)            cs[n++] = { ImVec2(dockX + 30, midY),      "<", "onceki sayfa", 0 };
    if (cur < (int)pages.size() - 1) cs[n++] = { ImVec2(dockX + areaW - 30, midY), ">", "sonraki sayfa", 1 };
    cs[n++] = { ImVec2(dockX + areaW - 30, midY - 64), "+", "yeni sayfa ekle", 2 };

    for (int i = 0; i < n; i++) {
        ImVec2 c = cs[i].c;
        float r = CIRC_R;
        ImVec2 a(c.x - r, c.y - r), b(c.x + r, c.y + r);
        // gorsel
        bool dropHov = false;
        // tut
        ImGui::PushID(i * 31 + cs[i].act);
        ImGui::SetCursorScreenPos(a);
        ImGui::InvisibleButton("##circ", ImVec2(r * 2, r * 2));
        bool hov = ImGui::IsItemHovered();
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* pl = ImGui::AcceptDragDropPayload("SYS_PANEL_ORD")) {
                int ord = *(const int*)pl->Data;
                // paneli bu dugmenin gittigi sayfaya tasi
                int dstPage = (cs[i].act == 2) ? (int)pages.size() : (cs[i].act == 1 ? cur + 1 : cur - 1);
                if (dstPage >= (int)pages.size()) SysAddPage(SYS_SIMREV);
                if (dstPage >= 0 && dstPage < (int)pages.size() && dstPage != cur) {
                    std::vector<ui_form::StashTab> stash;
                    if (ui_form::FormCutPanel(ord, stash)) {
                        FormLayoutSaveInto(cur);
                        if (pages[dstPage].layout.empty()) pages[dstPage].layout = EmptyPageLayout();
                        ui_form::FormLayoutLoad(pages[dstPage].layout);
                        ui_form::FormPastePanel(stash);
                        ui_form::FormLayoutSave(pages[dstPage].layout);
                        pages[dstPage].panels = ui_form::FormPanelCount();
                        pages[dstPage].tabs = ui_form::FormTabCount();
                        ui_form::FormLayoutLoad(g_pages[SYS_SIMREV][cur].layout);
                    }
                }
            }
            ImGui::EndDragDropTarget();
        }
        ImGui::PopID();
        dropHov = ImGui::IsItemHovered();   // surukleme sirasinda vurgu
        ImU32 bg = dropHov ? IM_COL32(90, 70, 20, 235) : (hov ? IM_COL32(44, 48, 62, 235) : IM_COL32(28, 32, 42, 215));
        dl->AddCircleFilled(c, r, bg, 24);
        dl->AddCircle(c, r, (hov || dropHov) ? IM_COL32(255, 176, 46, 235) : IM_COL32(70, 78, 94, 255), 24, 2.0f);
        ImVec2 gs = ImGui::CalcTextSize(cs[i].glyph);
        dl->AddText(ImVec2(c.x - gs.x / 2, c.y - gs.y / 2), IM_COL32(235, 238, 245, 255), cs[i].glyph);
        if (hov) {
            ImVec2 ts = ImGui::CalcTextSize(cs[i].tip);
            dl->AddRectFilled(ImVec2(c.x - ts.x / 2 - 6, c.y + r + 4), ImVec2(c.x + ts.x / 2 + 6, c.y + r + 22), IM_COL32(18, 20, 26, 230), 4.0f);
            dl->AddText(ImVec2(c.x - ts.x / 2, c.y + r + 7), IM_COL32(200, 205, 215, 255), cs[i].tip);
        }
        // tik: sayfa gecisi / ekleme
        if (hov && ImGui::IsMouseClicked(0)) {
            if (cs[i].act == 2) SysAddPage(SYS_SIMREV);       // + → yeni sayfa VE gec
            else if (cs[i].act == 1) EnterPage(SYS_SIMREV, cur + 1);
            else if (cs[i].act == 0) EnterPage(SYS_SIMREV, cur - 1);
        }
    }
    // sayfa noktalari (sol kenarda dikey)
    for (size_t i = 0; i < pages.size(); i++) {
        ImVec2 c(dockX + 30, midY + 64 + (float)i * 18);
        dl->AddCircleFilled(c, 5.0f, (int)i == cur ? IM_COL32(255, 176, 46, 255) : IM_COL32(80, 88, 104, 255), 12);
    }
}

// yardimci: su anki agaci sayfa kaydina yaz (DrawPageCircles icin)
static void FormLayoutSaveInto(int pageIdx) {
    if (pageIdx < 0 || pageIdx >= (int)g_pages[SYS_SIMREV].size()) return;
    ui_form::FormLayoutSave(g_pages[SYS_SIMREV][pageIdx].layout);
    g_pages[SYS_SIMREV][pageIdx].panels = ui_form::FormPanelCount();
    g_pages[SYS_SIMREV][pageIdx].tabs = ui_form::FormTabCount();
}

// ------------------------------------------------------------ Tab Manager
// Instance Manager'in ICINDE en altta: secili instance'a istenilen sekme ekler
static void DrawTabManager(float availW) {
    if (!ImGui::CollapsingHeader("Tab Manager (Instance Manager'in ici)"))
        return;
    ImGui::TextDisabled("secili instance: %d — sekme ekle:", g_selInstSlot);
    struct V { const char* key, * title; };
    static const V views[] = {
        { "disasm", "Disasm" }, { "hexdump", "Hex" }, { "imports", "Imports" },
        { "sections", "Sections" }, { "strings", "Strings" },
        { "navdis", "NavDis" }, { "navhex", "NavHex" }, { "hwbp", "HWBP" },
    };
    for (size_t vi = 0; vi < sizeof(views) / sizeof(views[0]); vi++) {
        if (ImGui::Button((std::string(views[vi].title) + "##add").c_str(), ImVec2(availW / 4 - 6, 24)))
            ui_form::FormAddTab(views[vi].key, g_selInstSlot, false);   // odaktaki panele
        if ((vi + 1) % 4 != 0) ImGui::SameLine(0, 4);
    }
    ImGui::Spacing();
    ImGui::TextDisabled("yeni TEK panel olarak ekle (saga bol):");
    for (size_t vi = 0; vi < sizeof(views) / sizeof(views[0]); vi++) {
        char bid[96];
        snprintf(bid, sizeof bid, "+panel %s##np", views[vi].title);
        if (ImGui::Button(bid, ImVec2(availW / 4 - 6, 22)))
            ui_form::FormAddTab(views[vi].key, g_selInstSlot, true);    // TAM OLARAK 1 yeni panel
        if ((vi + 1) % 4 != 0) ImGui::SameLine(0, 4);
    }
    // instance'in mevcut sekmeleri
    ImGui::Spacing();
    ImGui::Text("sekmeleri:");
    auto tabs = ui_form::FormTabsOfSlot(g_selInstSlot);
    for (int uid : tabs) {
        const char* ti = ui_form::FormTabTitle(uid);
        if (!ti) continue;
        ImGui::BulletText("%s", ti);
        ImGui::SameLine();
        ImGui::PushID(uid);
        if (ImGui::SmallButton("kapat##x")) ui_form::FormCloseTabUid(uid);
        ImGui::PopID();
    }
}

// -------------------------------------------------------- Instance Manager
static bool InstChecked(int slot) {
    for (size_t i = 0; i < g_instChecked.size(); i += 2)
        if (g_instChecked[i] == slot) return g_instChecked[i + 1] != 0;
    return true;    // default isaretli (instance 1 dahil)
}
static void SetInstChecked(int slot, bool on) {
    for (size_t i = 0; i < g_instChecked.size(); i += 2)
        if (g_instChecked[i] == slot) { g_instChecked[i + 1] = on ? 1 : 0; return; }
    g_instChecked.push_back(slot);
    g_instChecked.push_back(on ? 1 : 0);
}

static void DrawInstanceManager(float availW) {
    if (!ImGui::CollapsingHeader("Instance Manager", ImGuiTreeNodeFlags_DefaultOpen))
        return;
    // satirlar: instance 1 HER ZAMAN gorunur + isaretli; sonrasi listelerden
    std::vector<InstBrief> insts;
    if (g_ctx.listInstances) insts = g_ctx.listInstances();
    struct Row { int slot; std::string name; bool loaded; };
    std::vector<Row> rows;
    rows.push_back({ 1, "(bos)", false });
    for (auto& i : insts) {
        if (i.slot <= 1) { rows[0] = { 1, i.name, i.loaded }; continue; }
        rows.push_back({ i.slot, i.name, i.loaded });
    }
    for (auto& r : rows) {
        ImGui::PushID(r.slot);
        bool ck = InstChecked(r.slot);
        ImGui::Checkbox("##ck", &ck);
        SetInstChecked(r.slot, ck);
        ImGui::SameLine();
        char lbl[128];
        snprintf(lbl, sizeof lbl, "Instance %d — %s", r.slot, r.name.c_str());
        if (ImGui::Selectable(lbl, g_selInstSlot == r.slot)) {
            g_selInstSlot = r.slot;
            if (g_ctx.selectInstance) g_ctx.selectInstance(r.slot);
        }
        ImGui::PopID();
    }
    // dugmeler: ekle (dosya / process), seciliyi sil
    if (ImGui::Button("Ekle: Dosya", ImVec2(availW / 3 - 4, 24))) { if (g_ctx.openFile) g_ctx.openFile(); }
    ImGui::SameLine(0, 4);
    if (ImGui::Button("Ekle: Process", ImVec2(availW / 3 - 4, 24))) { if (g_ctx.attachProcess) g_ctx.attachProcess(); }
    ImGui::SameLine(0, 4);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.16f, 0.16f, 1));
    if (ImGui::Button("Seciliyi Sil", ImVec2(availW / 3 - 4, 24))) {
        if (g_selInstSlot > 1 && g_ctx.removeInstance) g_ctx.removeInstance(g_selInstSlot);
        else if (g_ctx.listInstances && !g_ctx.listInstances().empty()) { /* slot 1 korunur */ }
    }
    ImGui::PopStyleColor();
    // Tab Manager: Instance Manager'in ICINDE, en altta
    ImGui::Spacing();
    DrawTabManager(availW);
}

// ---------------------------------------------------------- Panel Manager
// imgod_editor "kod gezgini" tarzi: satir = panel, cocuk = sekmeler.
// * satira tikla → odak + kenar YANIP SONER (baska sayfadaysa once sayfaya gec)
// * bastaki isarete tikla → tablari gizle/goster (odaklanMAZ)
// * sekmeye tikla → sekme kenarlari yanip soner, gerekiyorsa yerine gider
// * panel satirini surukle → sayfa dairelerine / sayfa satirlarina birak
static void DrawPanelManager(float availW) {
    if (!ImGui::CollapsingHeader("Panel Manager", ImGuiTreeNodeFlags_DefaultOpen))
        return;
    auto& pages = g_pages[SYS_SIMREV];
    int cur = g_curPage[SYS_SIMREV];
    int nPanels = ui_form::FormPanelCount();
    if ((int)g_pmCollapsed.size() < nPanels) g_pmCollapsed.resize(nPanels, 0);

    ImGui::TextDisabled("sayfa %d/%d — paneller:", cur + 1, (int)pages.size());
    for (int ord = 0; ord < nPanels; ord++) {
        ImGui::PushID(ord);
        auto tabs = ui_form::FormTabsOfPanel(ord);
        char lbl[96];
        snprintf(lbl, sizeof lbl, "Panel %d  ·  %d sekme  ·  (S%d)", ord + 1, (int)tabs.size(), cur + 1);
        // ---- bastaki isaret: tablari gizle/goster (ODAKLANMAZ)
        bool open = !g_pmCollapsed[ord];
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.16f, 0.17f, 0.2f, 1));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2f, 0.21f, 0.26f, 1));
        if (ImGui::ArrowButton("##mk", open ? ImGuiDir_Down : ImGuiDir_Right)) {
            g_pmCollapsed[ord] = open ? 1 : 0;   // sadece gizle/goster
        }
        ImGui::PopStyleColor(3);
        ImGui::SameLine(0, 4);
        // ---- satir govdesi: tikla → odak + YANIP SONME
        if (ImGui::Selectable(lbl, false, ImGuiSelectableFlags_SpanAllColumns)) {
            ui_form::FormFlashPanel(ord, 1.8f);
        }
        // ---- surukle-birak kaynagi (panel ordinal tasir)
        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
            int payload = ord;
            ImGui::SetDragDropPayload("SYS_PANEL_ORD", &payload, sizeof(int));
            ImGui::Text("Panel %d (%d sekme)", ord + 1, (int)tabs.size());
            ImGui::EndDragDropSource();
        }
        // ---- tablar (gizli degilse)
        if (open) {
            ImGui::Indent(20);
            for (int uid : tabs) {
                const char* ti = ui_form::FormTabTitle(uid);
                if (!ti) continue;
                ImGui::PushID(uid + 700000);
                if (ImGui::Selectable(ti)) {
                    // sekme kenarlari yanip soner + yerini acar (aktif yapar)
                    ui_form::FormFlashTabUid(uid, 1.8f);
                }
                ImGui::PopID();
            }
            ImGui::Unindent(20);
        }
        ImGui::PopID();
    }
    // ---- serbest (yuzen) sekmeler
    auto floats = ui_form::FormFloatTabs();
    ImGui::Separator();
    ImGui::TextDisabled("serbest sekmeler (yuzen): %d", (int)floats.size());
    for (int uid : floats) {
        const char* ti = ui_form::FormTabTitle(uid);
        if (!ti) continue;
        ImGui::PushID(uid + 900000);
        if (ImGui::Selectable(ti)) ui_form::FormFlashTabUid(uid, 1.8f);
        ImGui::PopID();
    }
    // ---- diger sayfalar (tikla: gec — surukle-birak: paneli oraya tasi)
    if (pages.size() > 1) {
        ImGui::Separator();
        ImGui::TextDisabled("diger sayfalar:");
        for (size_t pi = 0; pi < pages.size(); pi++) {
            if ((int)pi == cur) continue;
            ImGui::PushID((int)pi + 500);
            char lbl[96];
            snprintf(lbl, sizeof lbl, "Sayfa %zu — %d panel · %d sekme", pi + 1, pages[pi].panels, pages[pi].tabs);
            if (ImGui::Selectable(lbl)) EnterPage(SYS_SIMREV, (int)pi);
            if (ImGui::BeginDragDropTarget()) {
                if (const ImGuiPayload* pl = ImGui::AcceptDragDropPayload("SYS_PANEL_ORD")) {
                    int ord = *(const int*)pl->Data;
                    std::vector<ui_form::StashTab> stash;
                    if (ui_form::FormCutPanel(ord, stash)) {
                        FormLayoutSaveInto(cur);
                        if (pages[pi].layout.empty()) pages[pi].layout = EmptyPageLayout();
                        ui_form::FormLayoutLoad(pages[pi].layout);
                        ui_form::FormPastePanel(stash);
                        ui_form::FormLayoutSave(pages[pi].layout);
                        pages[pi].panels = ui_form::FormPanelCount();
                        pages[pi].tabs = ui_form::FormTabCount();
                        ui_form::FormLayoutLoad(pages[cur].layout);
                    }
                }
                ImGui::EndDragDropTarget();
            }
            ImGui::PopID();
        }
    }
}

// ------------------------------------------------------ PartYonetimPanel
// Normal panellerden farkli: kapanip acilir; ustte Topmost secenegi (acik =
// diger panellerin ustune biner; kapali = paneller daralip SAGA kayar).
static void DrawPartPanel(float x, float areaTop, float areaH) {
    float w = g_partW * g_partAnim;
    if (w < 24) w = 24;
    ImGui::SetNextWindowPos(ImVec2(x, areaTop));
    ImGui::SetNextWindowSize(ImVec2(w, areaH));
    ImGui::SetNextWindowBgAlpha(g_partTopmost ? 0.965f : 1.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.082f, 0.09f, 0.114f, 1.0f));
    ImGui::Begin("##part", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoScrollbar);
    // baslik: kapatma oku + Topmost secenegi
    if (ImGui::ArrowButton("##col", ImGuiDir_Left)) g_partVisible = false;
    ImGui::SameLine();
    ImGui::TextUnformatted("Part Yonetimi");
    ImGui::SameLine();
    {
        float ww = ImGui::GetContentRegionAvail().x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ww - 62);
        ImGui::Checkbox("Topmost", &g_partTopmost);
    }
    ImGui::Separator();
    float availW = ImGui::GetContentRegionAvail().x;
    DrawInstanceManager(availW);
    ImGui::Spacing();
    ImGui::Separator();
    DrawPanelManager(availW);
    // saga dogru yeniden boyutlandirma ayirici
    ImGui::End();
    ImGui::PopStyleColor();
    // ayirici (partW ayari)
    ImVec2 winMax(x + w, areaTop + areaH);
    if (!g_partTopmost) {   // yerlesikken kola gerek var; topmost'ta kenar
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImVec2 a(x + w - 3, areaTop + 40), b(x + w + 3, areaTop + areaH - 40);
        dl->AddRectFilled(a, b, IM_COL32(255, 176, 46, 40), 2.0f);
        if (ImGui::IsMouseHoveringRect(a, b, false) && ImGui::IsMouseDown(0)) {
            g_partW += ImGui::GetIO().MouseDelta.x;
            g_partW = std::min(420.0f, std::max(190.0f, g_partW));
        }
    }
    (void)winMax;
}

// kapaliyken yeniden acma kolu (dikey sekmek)
static void DrawPartHandle(float x, float areaTop, float areaH) {
    float midY = areaTop + areaH / 2;
    ImGui::SetNextWindowPos(ImVec2(x, midY - 60));
    ImGui::SetNextWindowSize(ImVec2(22, 120));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.10f, 0.11f, 0.14f, 1.0f));
    ImGui::Begin("##parth", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    if (ImGui::ArrowButton("##open", ImGuiDir_Right)) g_partVisible = true;
    ImGui::Text("P");
    ImGui::End();
    ImGui::PopStyleColor();
}

// ---------------------------------------------------------------- ana kare
void SystemTabFrame() {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 s = io.DisplaySize;
    DrawRail(s);

    if (g_tab == SYS_FIRSTLOOK) {
        DrawFirstLook(RAIL_W, 0, s.x - RAIL_W, s.y);
        return;
    }
    if (g_tab == SYS_RESOURCES) {
        DrawResources(RAIL_W, 0, s.x - RAIL_W, s.y);
        return;
    }

    // ---- SimRevWorld: motor + ust satirlar + Part + sayfa dugmeleri
    // Part animasyonu: topmost kapali → panel tam genislik (part ustune biner);
    // acik degilse → dock alani part sagindan baslar (paneller daralir)
    float target = g_partVisible && !g_partTopmost ? 1.0f : 0.0f;
    float dt = std::min(0.05f, io.DeltaTime);
    g_partAnim += (target - g_partAnim) * std::min(1.0f, dt * 9.0f);
    if (std::fabs(target - g_partAnim) < 0.002f) g_partAnim = target;

    float partW = g_partW * g_partAnim;
    float dockX = RAIL_W + partW;
    float areaTop = ROW1_H + ROW2_H;
    float areaH = s.y - areaTop - STATUS_H;
    float areaW = s.x - dockX;
    if (areaW < 100) areaW = 100;

    // sayfa kaydirma animasyonu (gecis aninda yanasmali giris)
    if (g_slideT > 0.0f) {
        g_slideT -= dt * 3.4f;
        if (g_slideT < 0.0f) g_slideT = 0.0f;
    }
    float slideX = g_slideDir * g_slideT * areaW * 0.45f;

    ui_form::FormSetArea((int)(dockX + slideX), (int)areaTop, (int)areaW, (int)areaH);
    ui_form::FormFrame();
    ui_form::FormSetArea(0, 0, 0, 0);   // alan sadece bu kare icin

    // ust satirlar (Open/Attach/Save/Inst + arama + Alan) — motorun ALTINDA,
    // Inst etiketinin saginda degil ALTA gecmis duzende
    DrawSimRows(RAIL_W, s.x - RAIL_W);

    // sayfa daireleri
    DrawPageCircles(dockX, areaTop, areaH, areaW);

    // PartYonetimPanel (SimRevWorld'e ozgu — sayfa degisse de kaybolmaz)
    if (g_partVisible) DrawPartPanel(RAIL_W, areaTop, areaH);
    else DrawPartHandle(RAIL_W, areaTop, areaH);
}

// ---------------------------------------------------------------- public API
void SystemTabInit(SysCtx ctx) {
    g_ctx = ctx;
    for (int t = 0; t < SYS_COUNT; t++) {
        g_pages[t].clear();
        SysPage pg;
        pg.label = "Sayfa 1";
        g_pages[t].push_back(pg);
    }
    g_curPage[SYS_SIMREV] = 0;
    g_tab = SYS_FIRSTLOOK;
    g_selInstSlot = 1;
    g_partVisible = true;
    g_partTopmost = true;           // default ACIK: diger panellerin ustune biner
    g_partW = PART_W_DEF;
    g_partAnim = 0.0f;              // topmost oldugu icin dock etkisi yok (0)
    g_slideT = 0;
    g_selRecent = -1;
    g_flTab = 0;
    g_search[0] = 0;
    g_alanIdx = 0;
    g_ana = PEAna();
    LoadRecents();
    ui_form::FormSetMenuEnabled(false);   // kabuk modunda form menusu gizli
}

int  SysActiveTab() { return g_tab; }
void SysSetTab(int idx) { EnterTab(idx); }

int SysPageCount(int tabIdx) {
    if (tabIdx < 0 || tabIdx >= SYS_COUNT) return 0;
    return (int)g_pages[tabIdx].size();
}

void SysAddPage(int tabIdx) {
    if (tabIdx < 0 || tabIdx >= SYS_COUNT) return;
    SysPage pg;
    pg.label = "Sayfa " + std::to_string(g_pages[tabIdx].size() + 1);
    // SimRevWorld: yeni sayfa girisde tek bos panel ile kurulur
    g_pages[tabIdx].push_back(pg);
    if (tabIdx == SYS_SIMREV) EnterPage(SYS_SIMREV, (int)g_pages[SYS_SIMREV].size() - 1);
}

void SysSetPage(int tabIdx, int pageIdx) { EnterPage(tabIdx, pageIdx); }

void SysNotifyProjectOpened(const std::string& path, const std::string& name) {
    // kopye engeli: ayni yol en basa
    for (auto it = g_recents.begin(); it != g_recents.end(); )
        it = (*it == path) ? g_recents.erase(it) : it + 1;
    g_recents.insert(g_recents.begin(), path);
    if (g_recents.size() > 12) g_recents.resize(12);
    SaveRecents();
    g_selRecent = 0;
    g_ana = AnalyzePEFile(path);
    if (!name.empty()) {
        // analiz bilgisi sadece gosterge; name kayit olarak yeter
    }
    EnterTab(SYS_SIMREV);   // proje acildi → analiz dunyasina gec
}

std::vector<std::string> SysRecents() { return g_recents; }
bool SysPartVisible() { return g_partVisible; }
bool SysPartTopmost() { return g_partTopmost; }
void SysSetPartTopmost(bool on) { g_partTopmost = on; }

void SysGetFormArea(int* x, int* y, int* w, int* h) {
    // son hesaplanan dock alanini dondur (test: topmost/daralma dogrulamasi)
    ImVec2 s = ImGui::GetIO().DisplaySize;
    float partW = g_partW * ((g_partVisible && !g_partTopmost) ? g_partAnim : 0.0f);
    if (x) *x = (int)(RAIL_W + partW);
    if (y) *y = (int)(ROW1_H + ROW2_H);
    if (w) *w = (int)(s.x - RAIL_W - partW);
    if (h) *h = (int)(s.y - ROW1_H - ROW2_H - STATUS_H);
}

int SysSelectedInstanceSlot() { return g_selInstSlot; }

} // namespace sys
