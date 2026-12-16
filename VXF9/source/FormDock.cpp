// FormDock.cpp — v10 (x9): 20 YAPISAL ozellikli cikar-tak-sok sistemi.
//
// Yerlesik (native) davranislar: 1 kopar, 2 tak (merkez=sekme satirina ekleme),
// 3-6 bolme bolgeleri (sol/sag/ust/alt), 7 sekme sirasi (caret ile araya ekleme),
// 10 ayirici surukleme. Programatik (DockBuilder) olanlar: 6 on ayar, 8
// birlestir, 9 tasi, 11 dengele, 12 sabitle, 13 kapat/geri ac, 14 katla,
// 15 buyut, 17 kaydet/yukle, 18 aynala, 19 cogul, 20 sifirla.
//
// Cekirdek: anlik dock agacini kendi Snapshot agacina kopyalar, aynalama /
// dengeleme / geri alma islemlerini bu uzerinde yapıp DockBuilder ile
// yeniden kurar — boylece yapi KORUNUR, yalniz oran/yon degisir.

#include "FormDock.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <cstdio>
#include <cstring>

namespace dockform {

// ---------------------------------------------------------------- durum
static ImGuiID   g_dsId = 0;          // kok dockspace kimligi
static ImVec2    g_hostSize(1280, 700);
static float     g_menuH = 24.0f;
static bool      g_needInit = true;   // ilk kare sonrasi fabrika on ayari
static int       g_preset = 0;
static std::string g_active;          // odaktaki sekme basligi
static std::vector<bool> g_open, g_pinned, g_collapsed;
static std::vector<FormTab>* g_tabsPtr = nullptr;
static bool      g_showHud = true;
static bool      g_maximized = false;

// ---------------------------------------------------------------- komut kuyrugu
// DockBuilder islemleri YALNIZCA cerceve icinde, dock host penceresinin
// kapsaminda calistirilmali (komsu bilesenler CurrentWindow ister). Bu
// yuzden acik API komut KUYRUGA yazar; Render() bunlari host Begin'i
// icinde isler. Menudeki tiklamalar da ayni yoldan gecer (1 kare gecikme).
struct Cmd { int type, a; };
enum { CMD_PRESET, CMD_SPLIT, CMD_MERGE, CMD_MOVEALL, CMD_BALANCE, CMD_MIRROR,
       CMD_RESET, CMD_PIN, CMD_COLLAPSE, CMD_MAXIMIZE };
static std::vector<Cmd> g_cmds;
static void Queue(int type, int a = 0) { Cmd c{ type, a }; g_cmds.push_back(c); }

// ---------------------------------------------------------------- 15: anlik goruntu
struct SnapNode {
    bool leaf = true;
    int  axis = 0;                    // ImGuiAxis_X / Y (bolme yonu)
    float frac = 0.5f;                // cocuk[0] orani (SizeRef'ten)
    std::vector<std::string> wins;    // yaprak: sekmeler (tab sirasiyla)
    SnapNode* c[2] = { nullptr, nullptr };
};
static SnapNode* g_maxSnap = nullptr; // buyutme oncesi yedek

static void SnapFree(SnapNode* n) {
    if (!n) return;
    SnapFree(n->c[0]); SnapFree(n->c[1]); delete n;
}

// anlik dock agacindan Snapshot al (yapraklarda tab sirasi: TabBar->Tabs)
static SnapNode* SnapTake(ImGuiDockNode* node) {
    if (!node) return nullptr;
    SnapNode* s = new SnapNode();
    if (node->IsLeafNode()) {
        if (node->Windows.Size > 0 && node->TabBar) {
            for (int i = 0; i < node->TabBar->Tabs.Size; i++)
                s->wins.push_back(std::string(node->TabBar->Tabs[i].Window->Name));
        }
        else for (int i = 0; i < node->Windows.Size; i++)
            s->wins.push_back(std::string(node->Windows[i]->Name));
    }
    else {
        s->leaf = false;
        s->axis = node->SplitAxis;
        float a = node->ChildNodes[0] ? node->ChildNodes[0]->SizeRef[node->SplitAxis] : 1.0f;
        float b = node->ChildNodes[1] ? node->ChildNodes[1]->SizeRef[node->SplitAxis] : 1.0f;
        s->frac = (a + b > 0.01f) ? a / (a + b) : 0.5f;
        s->c[0] = SnapTake(node->ChildNodes[0]);
        s->c[1] = SnapTake(node->ChildNodes[1]);
    }
    return s;
}

// Snapshot'i DockBuilder ile yeniden kur (mirror: cocuklari takas, balance: 50/50)
static void SnapRestore(SnapNode* s, ImGuiID id, bool mirror, bool balance) {
    if (!s) return;
    if (s->leaf) {
        for (auto& w : s->wins)
            ImGui::DockBuilderDockWindow(w.c_str(), id);
        return;
    }
    float frac = balance ? 0.5f : s->frac;
    // ayna: cocuk sirasi degisir, frac da ters doner
    float f0 = mirror ? 1.0f - frac : frac;
    ImGuiID d0, d1;
    ImGuiDir dir = (s->axis == ImGuiAxis_X) ? ImGuiDir_Left : ImGuiDir_Up;
    ImGui::DockBuilderSplitNode(id, dir, f0, &d0, &d1);
    SnapNode *A = mirror ? s->c[1] : s->c[0];
    SnapNode *B = mirror ? s->c[0] : s->c[1];
    SnapRestore(A, d0, mirror, balance);
    SnapRestore(B, d1, mirror, balance);
}

// tum agaci yeniden kurma islemi (komutlarin ortak govdesi)
static void RebuildFrom(SnapNode* snap, bool mirror, bool balance) {
    if (g_dsId == 0) return;
    ImGui::DockBuilderRemoveNode(g_dsId);
    ImGui::DockBuilderAddNode(g_dsId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(g_dsId, g_hostSize);
    SnapRestore(snap, g_dsId, mirror, balance);
    ImGui::DockBuilderFinish(g_dsId);
}

// ---------------------------------------------------------------- yardimcilar
static ImGuiWindow* WinByName(const char* name) {
    return ImGui::FindWindowByName(name);
}

static int TabIndexOf(const std::string& title) {
    if (!g_tabsPtr) return -1;
    for (size_t i = 0; i < g_tabsPtr->size(); i++)
        if ((*g_tabsPtr)[i].title == title) return (int)i;
    return -1;
}

static void ResizeState() {
    if (!g_tabsPtr) return;
    g_open.resize(g_tabsPtr->size(), true);
    g_pinned.resize(g_tabsPtr->size(), false);
    g_collapsed.resize(g_tabsPtr->size(), false);
}

int PresetId() { return g_preset; }
int CountWindowsDocked() {
    if (!g_tabsPtr) return 0;
    int n = 0;
    for (auto& t : *g_tabsPtr) {
        ImGuiWindow* w = WinByName(t.title.c_str());
        if (w && (w->DockId != 0 || w->DockIsActive)) n++;
    }
    return n;
}
int CountWindowsFloating() {
    if (!g_tabsPtr) return 0;
    int n = 0;
    for (auto& t : *g_tabsPtr) {
        ImGuiWindow* w = WinByName(t.title.c_str());
        if (w && w->DockId == 0 && w->WasActive && !w->DockIsActive) n++;
    }
    return n;
}
int CountNodes() {
    if (g_dsId == 0) return 0;
    int count = 0;
    struct W { static void Walk(ImGuiDockNode* n, int* c) {
        if (!n) return;
        (*c)++;
        W::Walk(n->ChildNodes[0], c); W::Walk(n->ChildNodes[1], c);
    } };
    W::Walk(ImGui::DockBuilderGetNode(g_dsId), &count);
    return count;
}
const char* ActiveWindowTitle() { return g_active.c_str(); }
bool IsTabCollapsed(int idx) { return idx >= 0 && idx < (int)g_collapsed.size() && g_collapsed[idx]; }
bool IsWindowDocked(const char* title) {
    ImGuiWindow* w = WinByName(title);
    return w && (w->DockId != 0 || w->DockIsActive);
}

// ---------------------------------------------------------------- acik API (kuyruk)
void ApplyPreset(int preset) { g_preset = preset; Queue(CMD_PRESET, preset); }
void SplitActive(int dir) { Queue(CMD_SPLIT, dir); }
void MergeAll() { Queue(CMD_MERGE); }
void MoveAllToActive() { Queue(CMD_MOVEALL); }
void Balance() { Queue(CMD_BALANCE); }
void Mirror() { Queue(CMD_MIRROR); }
void ResetLayout() { Queue(CMD_RESET); }
void TogglePin(int tabIndex) { Queue(CMD_PIN, tabIndex); }
void ReopenAll() {
    for (size_t i = 0; i < g_open.size(); i++) g_open[i] = true;
}
void ToggleCollapseActive() { Queue(CMD_COLLAPSE); }
void ToggleMaximizeActive() { Queue(CMD_MAXIMIZE); }
void SetActive(const char* title) { g_active = title ? title : ""; }

// ---------------------------------------------------------------- 16: on ayarlar
static void ApplyPresetI(int preset) {
    if (!g_tabsPtr || g_dsId == 0) return;
    g_preset = preset;
    ImGui::DockBuilderRemoveNode(g_dsId);
    ImGui::DockBuilderAddNode(g_dsId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(g_dsId, g_hostSize);
    std::vector<std::string> names;
    for (size_t i = 0; i < g_tabsPtr->size(); i++)
        if (g_open.size() > i && g_open[i]) names.push_back((*g_tabsPtr)[i].title);
    if (names.empty()) { ImGui::DockBuilderFinish(g_dsId); return; }
    auto Dock = [&names](size_t from, size_t to, ImGuiID id) {
        for (size_t i = from; i < to && i < names.size(); i++)
            ImGui::DockBuilderDockWindow(names[i].c_str(), id);
    };
    size_t n = names.size();
    ImGuiID a, b, c, d;
    switch (preset) {
    case 1: {  // 2 sutun
        ImGui::DockBuilderSplitNode(g_dsId, ImGuiDir_Left, 0.5f, &a, &b);
        Dock(0, (n + 1) / 2, a); Dock((n + 1) / 2, n, b);
        break; }
    case 2: {  // 3 satir
        ImGui::DockBuilderSplitNode(g_dsId, ImGuiDir_Up, 0.3333f, &a, &b);
        ImGui::DockBuilderSplitNode(b, ImGuiDir_Up, 0.5f, &c, &d);
        Dock(0, (n + 2) / 3, a); Dock((n + 2) / 3, (2 * n + 1) / 3, c); Dock((2 * n + 1) / 3, n, d);
        break; }
    case 3: {  // L: sol buyuk + sagda iki kat
        ImGui::DockBuilderSplitNode(g_dsId, ImGuiDir_Left, 0.6f, &a, &b);
        ImGui::DockBuilderSplitNode(b, ImGuiDir_Up, 0.55f, &c, &d);
        Dock(0, 1, a); Dock(1, (n + 1) / 2, c); Dock((n + 1) / 2, n, d);
        break; }
    case 4: {  // 2x2
        ImGui::DockBuilderSplitNode(g_dsId, ImGuiDir_Left, 0.5f, &a, &b);
        ImGui::DockBuilderSplitNode(a, ImGuiDir_Up, 0.5f, &c, &d);
        ImGuiID e, f;
        ImGui::DockBuilderSplitNode(b, ImGuiDir_Up, 0.5f, &e, &f);
        Dock(0, 1, c); Dock(1, 2, d); Dock(2, 3, e); Dock(3, n, f);
        break; }
    case 5: {  // odak: buyuk alan + alt serit
        ImGui::DockBuilderSplitNode(g_dsId, ImGuiDir_Up, 0.72f, &a, &b);
        Dock(0, 1, a); Dock(1, n, b);
        break; }
    default: { // 0: fabrika — sol disasm, sag ust 2'li grup, sag alt 2'li grup
        ImGui::DockBuilderSplitNode(g_dsId, ImGuiDir_Left, 0.55f, &a, &b);
        ImGui::DockBuilderSplitNode(b, ImGuiDir_Up, 0.6f, &c, &d);
        Dock(0, 1, a); Dock(1, (n + 2) / 2, c); Dock((n + 2) / 2, n, d);
        break; }
    }
    ImGui::DockBuilderFinish(g_dsId);
}

static void ResetLayoutI() { ApplyPresetI(0); }

// ---------------------------------------------------------------- 3-6: aktif sekme ayir
static void SplitActiveI(int dir) {
    if (g_active.empty() || g_dsId == 0) return;
    ImGuiWindow* w = WinByName(g_active.c_str());
    if (!w) return;
    ImGuiID nid = w->DockId;
    if (nid == 0) {  // yuzen pencere: koke bol
        nid = g_dsId;
        ImGui::DockBuilderRemoveNode(g_dsId);
        ImGui::DockBuilderAddNode(g_dsId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(g_dsId, g_hostSize);
    }
    else {
        // grubun diger sekmeleri
        std::vector<std::string> others;
        ImGuiDockNode* node = ImGui::DockBuilderGetNode(nid);
        if (node && node->Windows.Size > 0 && node->TabBar) {
            for (int i = 0; i < node->TabBar->Tabs.Size; i++) {
                const char* nm = node->TabBar->Tabs[i].Window->Name;
                if (g_active != nm) others.push_back(std::string(nm));
            }
        }
        else if (node)
            for (int i = 0; i < node->Windows.Size; i++) {
                const char* nm = node->Windows[i]->Name;
                if (g_active != nm) others.push_back(std::string(nm));
            }
        ImGui::DockBuilderRemoveNode(nid);
        ImGui::DockBuilderAddNode(nid, 0);
        ImGui::DockBuilderSetNodeSize(nid, ImVec2(g_hostSize.x * 0.5f, g_hostSize.y * 0.5f));
        ImGuiID a, b;
        ImGuiDir d = (dir == 0) ? ImGuiDir_Left : (dir == 1) ? ImGuiDir_Right
            : (dir == 2) ? ImGuiDir_Up : ImGuiDir_Down;
        ImGui::DockBuilderSplitNode(nid, d, 0.5f, &a, &b);
        ImGui::DockBuilderDockWindow(g_active.c_str(), a);
        for (auto& o : others) ImGui::DockBuilderDockWindow(o.c_str(), b);
        ImGui::DockBuilderFinish(nid);
        return;
    }
    // yuzen pencere koke bolundu: aktif yeni tarafa, kalanlar koke
    std::vector<std::string> others;
    for (auto& t : *g_tabsPtr)
        if (t.title != g_active) others.push_back(t.title);
    ImGuiID a, b;
    ImGuiDir d = (dir == 0) ? ImGuiDir_Left : (dir == 1) ? ImGuiDir_Right
        : (dir == 2) ? ImGuiDir_Up : ImGuiDir_Down;
    ImGui::DockBuilderSplitNode(g_dsId, d, 0.5f, &a, &b);
    ImGui::DockBuilderDockWindow(g_active.c_str(), a);
    for (auto& o : others) ImGui::DockBuilderDockWindow(o.c_str(), b);
    ImGui::DockBuilderFinish(g_dsId);
}

// ---------------------------------------------------------------- 8/9: birlestir, tasi
static void MergeAllI() {
    if (!g_tabsPtr || g_dsId == 0) return;
    ImGui::DockBuilderRemoveNode(g_dsId);
    ImGui::DockBuilderAddNode(g_dsId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(g_dsId, g_hostSize);
    for (auto& t : *g_tabsPtr)
        ImGui::DockBuilderDockWindow(t.title.c_str(), g_dsId);
    ImGui::DockBuilderFinish(g_dsId);
}

static void MoveAllToActiveI() {
    if (g_active.empty() || !g_tabsPtr) return;
    ImGuiWindow* w = WinByName(g_active.c_str());
    if (!w || w->DockId == 0) { MergeAll(); return; }
    ImGuiID nid = w->DockId;
    for (auto& t : *g_tabsPtr)
        if (t.title != g_active)
            ImGui::DockBuilderDockWindow(t.title.c_str(), nid);
    ImGui::DockBuilderFinish(nid);
}

// ---------------------------------------------------------------- 11/18: dengele, aynala
static void BalanceI() {
    if (g_dsId == 0) return;
    SnapNode* s = SnapTake(ImGui::DockBuilderGetNode(g_dsId));
    if (!s) return;
    RebuildFrom(s, false, true);
    SnapFree(s);
}

static void MirrorI() {
    if (g_dsId == 0) return;
    SnapNode* s = SnapTake(ImGui::DockBuilderGetNode(g_dsId));
    if (!s) return;
    RebuildFrom(s, true, false);
    SnapFree(s);
}

// ---------------------------------------------------------------- 12-15
static void TogglePinI(int tabIndex) {
    if (tabIndex >= 0 && tabIndex < (int)g_pinned.size())
        g_pinned[tabIndex] = !g_pinned[tabIndex];
}

// 14: KATLA — dock'lu sekmede icerik gizlenir, sekme seridi kalir (ImGui
// 1.88 dock'lu pencerede window->Collapsed'i her kare sifirladigi icin kendi
// bayragimiz); yuzen pencerede ayrica gercek collapse (baslik seridine iner).
static void ToggleCollapseActiveI() {
    if (g_active.empty()) return;
    int idx = TabIndexOf(g_active);
    if (idx < 0 || idx >= (int)g_collapsed.size()) return;
    g_collapsed[idx] = !g_collapsed[idx];
    ImGuiWindow* w = WinByName(g_active.c_str());
    if (w && w->DockId == 0)
        ImGui::SetWindowCollapsed(g_active.c_str(), g_collapsed[idx], ImGuiCond_Always);
}

static void ToggleMaximizeActiveI() {
    if (g_active.empty() || g_dsId == 0) return;
    if (!g_maximized) {
        SnapFree(g_maxSnap);
        g_maxSnap = SnapTake(ImGui::DockBuilderGetNode(g_dsId));
        ImGui::DockBuilderRemoveNode(g_dsId);
        ImGui::DockBuilderAddNode(g_dsId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(g_dsId, g_hostSize);
        ImGui::DockBuilderDockWindow(g_active.c_str(), g_dsId);
        ImGui::DockBuilderFinish(g_dsId);
        g_maximized = true;
    }
    else {
        if (g_maxSnap) { RebuildFrom(g_maxSnap, false, false); SnapFree(g_maxSnap); g_maxSnap = nullptr; }
        g_maximized = false;
    }
}

// ---------------------------------------------------------------- 19: cogul
void DuplicateActive(std::vector<FormTab>& tabs) {
    for (size_t i = 0; i < tabs.size(); i++)
        if (tabs[i].title == g_active) {
            std::string t2 = tabs[i].title + " (2)";
            if (TabIndexOf(t2) < 0) {
                tabs.push_back({ t2, tabs[i].kind, tabs[i].render });
                g_tabsPtr = &tabs;
                ResizeState();
                g_open.back() = true;      // yeni kopya acik baslar (yuzen)
                g_active = t2;
            }
            return;
        }
}

// ---------------------------------------------------------------- 17: kaydet/yukle
void SaveLayoutSlot(int slot) {
    char p[64];
    snprintf(p, sizeof p, "docklayout_user%d.ini", slot);
    ImGui::SaveIniSettingsToDisk(p);
}
void LoadLayoutSlot(int slot) {
    char p[64];
    snprintf(p, sizeof p, "docklayout_user%d.ini", slot);
    ImGui::LoadIniSettingsFromDisk(p);
}

// ---------------------------------------------------------------- Init
void Init() {
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigDockingWithShift = false;
    io.IniFilename = "docklayout.ini";
}

// ---------------------------------------------------------------- 20 ozellik listesi
static const char* const kFeat[20] = {
    "1  KOPAR     : sekme basligini panelein disina surukle -> yuzen pencere",
    "2  TAK       : yuzeni hedefin ustune birak (merkez) -> sekme satirina girer",
    "3  BOL SOL   : birakma bolgesi sol veya menu > Aktifi Ayir > Sol",
    "4  BOL SAG   : birakma bolgesi sag veya menu > Aktifi Ayir > Sag",
    "5  BOL UST   : birakma bolgesi ust veya menu > Aktifi Ayir > Ust",
    "6  BOL ALT   : birakma bolgesi alt veya menu > Aktifi Ayir > Alt",
    "7  ARAYA EKLE: sekme seridinde surukle -> yesil caret konumu gosterir",
    "8  BIRLESTIR : menu > Yerlesim > Birlestir: hepsi tek sekme grubunda",
    "9  TASIMAL   : menu > Tumunu Aktif Gruba Tasi",
    "10 AYIRICI   : bolme cizgisini surukle -> paneller canli boyutlanir",
    "11 DENGELE   : menu > Dengele: tum bolmeler 50/50",
    "12 SABITLE   : menu > Gorunum > Sabitle: aktif pencere tasinamaz",
    "13 KAPAT/AC  : sekmedeki X ile kapat, menu > Gorunum'dan geri ac",
    "14 KATLA     : menu > Gorunum > Katla: icerik gizlenir, serit kalir",
    "15 BUYUT     : menu > Gorunum > Buyut: aktif grup tum alani kaplar",
    "16 ON AYAR   : menu > Yerlesim: fabrika/2sutun/3satir/L/2x2/odak",
    "17 KALICI    : yerlesim otomatik kaydolur + menu > Kaydet/Yukle (1-3)",
    "18 AYNALA    : menu > Aynala: sol ile sag yer degistir",
    "19 COGUL     : menu > Cogul: ayni icerikten 2. pencere acilir",
    "20 SIFIRLA   : menu > Sifirla: fabrika duzenine don",
};

// ---------------------------------------------------------------- HUD
static void RenderHud(std::vector<FormTab>& tabs) {
    if (!ImGui::Begin("Ozellikler (20)###feat", &g_showHud)) { ImGui::End(); return; }
    ImGui::TextUnformatted("CIKAR-TAK-SOK: 20 yapisal ozellik");
    ImGui::Separator();
    int docked = CountWindowsDocked(), fl = CountWindowsFloating(), nodes = CountNodes();
    ImGui::Text("durum: %d yuvada, %d yuzen, %d dugum, on ayar %d", docked, fl, nodes, g_preset);
    ImGui::Text("aktif sekme: %s", g_active.empty() ? "-" : g_active.c_str());
    ImGui::Separator();
    for (auto* f : kFeat) {
        ImGui::BulletText("%s", f);
    }
    ImGui::Separator();
    ImGui::TextUnformatted("kapali sekmeler (tikla: geri ac):");
    for (size_t i = 0; i < tabs.size(); i++) {
        if (!g_open[i] && ImGui::Selectable(tabs[i].title.c_str())) g_open[i] = true;
    }
    ImGui::End();
}

// ---------------------------------------------------------------- menu
static void RenderMenu(const MenuActions& acts) {
    if (!ImGui::BeginMainMenuBar()) return;
    if (ImGui::BeginMenu("Dosya")) {
        if (ImGui::MenuItem("Ac...", "Ctrl+O")) if (acts.open) acts.open();
        if (ImGui::MenuItem("Ekle...", "Ctrl+N")) if (acts.attach) acts.attach();
        ImGui::Separator();
        if (ImGui::MenuItem("Cikis")) if (acts.exit) acts.exit();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Yerlesim")) {
        const char* pn[6] = { "Fabrika", "2 Sutun", "3 Satir", "L Kose", "2x2 Dortlu", "Odak" };
        for (int i = 0; i < 6; i++) {
            char lb[48];
            snprintf(lb, sizeof lb, "On Ayar: %s", pn[i]);
            if (ImGui::MenuItem(lb, nullptr, g_preset == i)) ApplyPreset(i);
        }
        ImGui::Separator();
        if (ImGui::BeginMenu("Aktifi Ayir")) {
            if (ImGui::MenuItem("Sola")) SplitActive(0);
            if (ImGui::MenuItem("Saga")) SplitActive(1);
            if (ImGui::MenuItem("Uste")) SplitActive(2);
            if (ImGui::MenuItem("Alta")) SplitActive(3);
            ImGui::EndMenu();
        }
        if (ImGui::MenuItem("Birlestir (tek grup)")) MergeAll();
        if (ImGui::MenuItem("Tumunu Aktif Gruba Tasi")) MoveAllToActive();
        if (ImGui::MenuItem("Dengele (50/50)")) Balance();
        if (ImGui::MenuItem("Aynala (sol<->sag)")) Mirror();
        ImGui::Separator();
        if (ImGui::BeginMenu("Kaydet")) {
            for (int i = 1; i <= 3; i++) {
                char lb[32]; snprintf(lb, sizeof lb, "Yuva %d", i);
                if (ImGui::MenuItem(lb)) SaveLayoutSlot(i);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Yukle")) {
            for (int i = 1; i <= 3; i++) {
                char lb[32]; snprintf(lb, sizeof lb, "Yuva %d", i);
                if (ImGui::MenuItem(lb)) LoadLayoutSlot(i);
            }
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Sifirla (fabrika)")) ResetLayout();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Gorunum")) {
        if (g_tabsPtr) for (size_t i = 0; i < g_tabsPtr->size(); i++) {
            bool v = (i < g_open.size()) ? g_open[i] : false;
            if (ImGui::MenuItem((*g_tabsPtr)[i].title.c_str(), nullptr, v)) {
                if (i < g_open.size()) g_open[i] = !g_open[i];
            }
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Sabitle: Aktif (12)")) {
            int idx = TabIndexOf(g_active);
            TogglePin(idx);
        }
        if (ImGui::MenuItem("Katla: Aktif (14)")) ToggleCollapseActive();
        if (ImGui::MenuItem("Buyut: Aktif (15)")) ToggleMaximizeActive();
        if (ImGui::MenuItem("Cogul: Aktif (19)")) {
            if (g_tabsPtr) DuplicateActive(*g_tabsPtr);
        }
        ImGui::Separator();
        ImGui::MenuItem("Ozellikler HUD", nullptr, &g_showHud);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Yardim")) {
        ImGui::TextUnformatted("20 yapisal ozellik — hepsi menu ve surukle-birak");
        if (ImGui::MenuItem("Ozellikleri Goster")) g_showHud = true;
        ImGui::EndMenu();
    }
    g_menuH = ImGui::GetFrameHeight() + 1.0f;
    ImGui::EndMainMenuBar();
}

// ---------------------------------------------------------------- komut isleme
// DockBuilder cagrilari icin host pencere kapsami sart (bkz. komut kuyrugu).
static void ProcessCommands() {
    if (g_cmds.empty() || g_dsId == 0) return;
    std::vector<Cmd> run;
    run.swap(g_cmds);
    for (auto& c : run) {
        switch (c.type) {
        case CMD_PRESET:    ApplyPresetI(c.a); break;
        case CMD_SPLIT:     SplitActiveI(c.a); break;
        case CMD_MERGE:     MergeAllI(); break;
        case CMD_MOVEALL:   MoveAllToActiveI(); break;
        case CMD_BALANCE:   BalanceI(); break;
        case CMD_MIRROR:    MirrorI(); break;
        case CMD_RESET:     ResetLayoutI(); break;
        case CMD_PIN:       TogglePinI(c.a); break;
        case CMD_COLLAPSE:  ToggleCollapseActiveI(); break;
        case CMD_MAXIMIZE:  ToggleMaximizeActiveI(); break;
        default: break;
        }
    }
}

// ---------------------------------------------------------------- Render
void Render(std::vector<FormTab>& tabs, const MenuActions& acts) {
    g_tabsPtr = &tabs;
    ResizeState();

    // ilk kare: pencereleri olustur + fabrika on ayarini kuyruga koy
    // (komutlar siradaki karede, host penceresinin icinde islenir)
    if (g_needInit) {
        g_needInit = false;
        for (size_t i = 0; i < tabs.size(); i++)
            if (i >= g_open.size() || g_open[i]) {
                ImGui::SetNextWindowSize(ImVec2(520, 360), ImGuiCond_Appearing);
                ImGui::Begin(tabs[i].title.c_str(), nullptr, 0);
                ImGui::End();
            }
        Queue(CMD_PRESET, g_preset);
    }

    RenderMenu(acts);

    ImVec2 ws = ImGui::GetIO().DisplaySize;
    g_hostSize = ImVec2(ws.x, ws.y - g_menuH);

    // dock alani (host pencere)
    ImGui::SetNextWindowPos(ImVec2(0, g_menuH));
    ImGui::SetNextWindowSize(g_hostSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("###DockHost", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings);
    if (g_dsId == 0) g_dsId = ImGui::GetID("MVPDockDS");
    // kuyruktaki yapisal komutlar BURADA islenir: host penceresi aktif ve
    // DockSpace bu karede ayni kimlikle cizilir — DockBuilder guvenli.
    ProcessCommands();
    ImGui::DockSpace(g_dsId, ImVec2(0, 0));
    ImGui::End();
    ImGui::PopStyleVar(3);

    // sekmeli pencereler
    for (size_t i = 0; i < tabs.size(); i++) {
        if (i >= g_open.size() || !g_open[i]) continue;
        ImGuiWindowFlags wf = (i < g_pinned.size() && g_pinned[i]) ? ImGuiWindowFlags_NoDocking : 0;
        bool open = true;
        if (ImGui::Begin(tabs[i].title.c_str(), &open, wf)) {
            if (i < g_collapsed.size() && g_collapsed[i])
                ImGui::TextDisabled("-- katlandi (14) --");
            else if (tabs[i].render) tabs[i].render();
        }
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows)) g_active = tabs[i].title;
        ImGui::End();
        if (i < g_open.size()) g_open[i] = g_open[i] && open;
    }

    if (g_showHud) RenderHud(tabs);
}

} // namespace dockform
