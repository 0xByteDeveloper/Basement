// form_dock_harness.cpp — v10 (x9)
//
// Iki yeni FORM sisteminin gercek-motor testi (ImGui cercevesi uzerinde,
// fare olaylari simule edilerek):
//   A) NormalForm  : GUISkills::RenderSimplifiedFrame — yalniz menu +
//                    sekmeler; surukle (panel degistir), kopar (yuzdur),
//                    geri tak, menu ogesi gercekten calisir.
//   B) Dock20      : dockform — 20 yapisal ozellik: on ayarlar, ayirma,
//                    birlestirme, tasima, dengeleme, aynalama, sabitleme,
//                    katlama, buyutme, cogul, kaydet/yukle, NATIVE
//                    koparma/takma (gercek fare suruklemesiyle).
//
// Kullanim: scripts/test_forms.sh derleyip calistirir.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <functional>

// the IM_ASSERT sink of ImGui/imconfig.h: abort under the sanitizers so the
// assert shows up with a full stack instead of passing silently
extern "C" void MVPImGuiAssertFail(const char* expr, const char* file, int line) {
    std::fprintf(stderr, "IM_ASSERT: %s  (%s:%d)\n", expr, file, line);
    std::fflush(stderr);
    std::abort();
}
#include "Windows.h"             // imgui.h + the Win32 shim

// ---------------------------------------------------------- Win32 stubs
// Pencere fonksiyonlari: bu senaryolarda hic erisilmemeli (kose yeri,
// baslik cubugu tiklari yok). Erisilirse not duser ve test gosterir.
static long long Note(const char* fn) { std::printf("  !! Win32 cagrisi: %s\n", fn); return 0; }
int GetWindowRect(HWND, RECT*) { return (int)Note("GetWindowRect"); }
int GetCursorPos(POINT*) { return (int)Note("GetCursorPos"); }
int SetWindowPos(HWND, HWND, int, int, int, int, UINT) { return (int)Note("SetWindowPos"); }
int ShowWindow(HWND, int) { return (int)Note("ShowWindow"); }
long long SendMessage(HWND, UINT, WPARAM, LPARAM) { return Note("SendMessage"); }
int ReleaseCapture() { return (int)Note("ReleaseCapture"); }
HMONITOR MonitorFromWindow(HWND, DWORD) { Note("MonitorFromWindow"); return nullptr; }
int GetMonitorInfo(HMONITOR, MONITORINFO*) { return (int)Note("GetMonitorInfo"); }

#include "imgui.h"
#include "imgui_internal.h"
#include "GUI_Skills.h"
#include "FormDock.h"

static int g_checks = 0, g_failed = 0, g_frames = 0;
static float g_w = 1600, g_h = 950;
static const char* g_tag = "";

static void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("  FAIL [%s] %s\n", g_tag, what);
    }
}
static std::function<void()> g_drawFn;   // cekirdek surucu (NormalForm / Dock20)
static void Frames(int n = 2) {
    for (int i = 0; i < n; i++) {
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(g_w, g_h);
        io.DeltaTime = 1.0f / 60.0f;
        ImGui::NewFrame();
        g_drawFn();
        ImGui::Render();   // EndFrame + cizim verisi (NonBlank icin)
        ++g_frames;
    }
}

static float Pixel(float v) { return std::floor(v); }
static void Move(float x, float y) { ImGui::GetIO().AddMousePosEvent(Pixel(x), Pixel(y)); Frames(); }
static void Press() { ImGui::GetIO().AddMouseButtonEvent(0, true); Frames(); }
static void Release() { ImGui::GetIO().AddMouseButtonEvent(0, false); Frames(); }
static void Click(float x, float y) { Move(x, y); Press(); Release(); }
static void Drag(float x0, float y0, float x1, float y1) {
    Move(x0, y0); Press();
    int steps = 6;
    for (int i = 1; i <= steps; i++)
        Move(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps);
    Release();
}
static bool NonBlank() { return ImGui::GetDrawData()->TotalVtxCount > 100; }

// GUISkills geometri yardimcilari (eski harness ile ayni formul)
struct Rect { float x0, y0, x1, y1; };
static const PanelInfo* Panel(const char* id) {
    auto& ps = GUI.GetPanels();
    auto it = ps.find(id);
    return it == ps.end() ? nullptr : &it->second;
}
static Rect TabRect(const char* panel, int index) {
    const PanelInfo* p = Panel(panel);
    const int count = (int)p->tabIds.size();
    const float tw = count > 0 ? (p->size.x - 10.0f) / (float)count : 100.0f;
    const float x = p->pos.x + 5.0f + tw * (float)index;
    return Rect{ x, p->pos.y + 3.0f, x + tw - 4.0f, p->pos.y + 25.0f };
}

// ==================================================================== A
static void ScenarioNormalForm() {
    g_tag = "A NormalForm";
    std::printf("== A) NormalForm: menu + sekme hareketi\n");

    GUI.Init(nullptr, "nfharness");
    static int menuHits = 0;
    GUI.CreateMenu("Dosya");
    GUI.AddMenuItem("Dosya", "Ac", []() { menuHits++; });
    GUI.AddMenuItem("Dosya", "Cikis", []() { menuHits++; });

    auto tr = [](const char* t) { return [t]() { ImGui::TextUnformatted(t); }; };
    GUI.CreateTab("tA", "Alfa", tr("Alfa"));
    GUI.CreateTab("tB", "Beta", tr("Beta"));
    GUI.CreateTab("tC", "Ceta", tr("Ceta"));
    GUI.CreateTab("tD", "Delta", tr("Delta"));
    GUI.CreatePanel(PanelSlot::LeftTop, { "tA", "tB" });
    GUI.CreatePanel(PanelSlot::LeftBot, { "tC" });
    GUI.CreatePanel(PanelSlot::CenterTop, { "tD" });
    GUI.CreatePanel(PanelSlot::CenterBot, {});
    GUI.CreatePanel(PanelSlot::RightTop, {});
    GUI.CreatePanel(PanelSlot::RightBot, {});

    Frames(6);
    Check(NonBlank(), "kare bos degil (menu + paneller cizildi)");

    // panel yerlesimi (PanelSlot id'leri: left_top / center_top ...)
    std::string p0top = GUI.GetTabPanel("tA");
    std::string p2top = GUI.GetTabPanel("tD");
    Check(p0top == "left_top", "tA sol ust panelde");
    Check(p2top == "center_top", "tD orta ust panelde");

    // --- 1) menu gercekten calisiyor mu: Dosya > Ac
    // menu etiketi x=10, genislik ~ text+24; acilir liste y=26, oge y=26+5+13
    Click(42, 12);           // Dosya etiketi
    Frames(2);
    Click(100, 44);          // "Ac" ogesi
    Frames(2);
    Check(menuHits == 1, "menu ogesi 'Ac' calisti (menu kaldi)");

    // --- 2) surukle: tA'yi orta-ust panelin sekme seridine birak
    // (gercek geometri: PanelInfo pos/size + sekme seridi pos.y+3..+25)
    const PanelInfo* ct = Panel("center_top");
    const PanelInfo* lt = Panel("left_top");
    const PanelInfo* lb = Panel("left_bot");
    Check(ct && lt && lb, "panel erisimi");
    if (ct && lt && lb) {
        Rect r = TabRect("left_top", 0);           // tA sekmeleri
        float x0 = (r.x0 + r.x1) * 0.5f, y0 = (r.y0 + r.y1) * 0.5f;
        float x1 = ct->pos.x + ct->size.x * 0.5f;  // hedef seridin ortasi
        float y1 = ct->pos.y + 14.0f;
        Move(x0, y0); Press();
        for (int i = 1; i <= 8; i++)
            Move(x0 + (x1 - x0) * i / 8.0f, y0 + (y1 - y0) * i / 8.0f);
        Release();
        Frames(3);
        Check(GUI.GetTabPanel("tA") == "center_top", "tA suruklenince orta panele tasindi");

        // --- 3) kopar: tC'yi seridin disina birak (yuzen pencere)
        Check(!GUI.IsTabFloating("tC"), "tC baslangicta yuvada");
        r = TabRect("left_bot", 0);
        x0 = (r.x0 + r.x1) * 0.5f; y0 = (r.y0 + r.y1) * 0.5f;
        Drag(x0, y0, 800.0f, 780.0f);   // icerik alani (611..944), serit degil
        Frames(3);
        Check(GUI.IsTabFloating("tC"), "tC disina birakilince koptu (yuzen pencere)");

        // --- 4) geri tak: yuzen tC'yi tut, orta panelin seridine birak
        // yuzen pencere FloatWin.pos'da (kopardigimiz yerin yakininda):
        // basligindan (ust seridi) bas, hedef seride birak.
        const std::vector<FloatWin>& fl = GUI.GetFloats();
        Check(!fl.empty(), "yuzen pencere listesi");
        if (!fl.empty()) {
            float fx = fl[0].pos.x + 60.0f, fy = fl[0].pos.y + 12.0f;
            float tx = ct->pos.x + ct->size.x * 0.7f, ty = ct->pos.y + 14.0f;
            Drag(fx, fy, tx, ty);
            Frames(4);
            Check(!GUI.IsTabFloating("tC"), "yuzen tC geri takildi");
            Check(GUI.GetTabPanel("tC") == "center_top", "tC hedef panele baglandi");
        }
    }

    Frames(4);
    std::printf("   A tamam: menuHits=%d, tA panel=%s\n", menuHits, GUI.GetTabPanel("tA").c_str());
    GUI.Shutdown();
}

// ==================================================================== B
static std::vector<dockform::FormTab>* g_dtabs = nullptr;

static void ScenarioDock20() {
    g_tag = "B Dock20";
    std::printf("== B) Dock20: 20 yapisal ozellik\n");

    static std::vector<dockform::FormTab> tabs;
    auto mk = [](const char* t) { return [t]() { ImGui::TextUnformatted(t); }; };
    tabs.push_back({ "Disasm(1)",   "Disasm",   mk("D") });
    tabs.push_back({ "Hex(1)",      "HexDump",  mk("H") });
    tabs.push_back({ "Imports(1)",  "Imports",  mk("I") });
    tabs.push_back({ "Sections(1)", "Sections", mk("S") });
    tabs.push_back({ "Strings(1)",  "Strings",  mk("T") });
    g_dtabs = &tabs;

    dockform::Init();
    dockform::MenuActions acts;
    acts.open = []() {};
    acts.attach = []() {};
    acts.exit = []() {};

    g_drawFn = [&tabs, acts]() { dockform::Render(tabs, acts); };
    Frames(4);      // ilk kare kurulum + sonraki karede fabrika on ayari
    Frames(2);
    Check(dockform::CountWindowsDocked() == 5, "16 fabrika: 5 pencere yuvada");
    Check(NonBlank(), "kare bos degil (menu + dock alani + HUD)");

    // 16: on ayarlar
    int nodes0 = dockform::CountNodes();
    dockform::ApplyPreset(1); Frames(3);
    Check(dockform::CountWindowsDocked() == 5, "16 2sutun: 5 yuvada");
    dockform::ApplyPreset(2); Frames(3);
    Check(dockform::CountWindowsDocked() == 5, "16 3satir: 5 yuvada");
    dockform::ApplyPreset(3); Frames(3);
    Check(dockform::CountNodes() >= 4, "16 L kose: bolme agaci kurulu");
    dockform::ApplyPreset(4); Frames(3);
    Check(dockform::CountWindowsDocked() == 5, "16 2x2: 5 yuvada");
    dockform::ApplyPreset(5); Frames(3);
    Check(dockform::CountWindowsDocked() == 5, "16 odak: 5 yuvada");
    dockform::ApplyPreset(0); Frames(3);
    Check(dockform::CountNodes() == nodes0, "16 fabrika geri: agac ayni");

    // 8: birlestir
    dockform::MergeAll(); Frames(3);
    Check(dockform::CountNodes() <= 2, "8 birlestir: tek grup (kok + yaprak)");
    Check(dockform::CountWindowsDocked() == 5, "8 birlestir: 5 yuvada");

    // 15: buyut / geri al
    dockform::SetActive("Disasm(1)"); Frames(2);
    Check(std::string(dockform::ActiveWindowTitle()) == "Disasm(1)", "aktif secim");
    dockform::ToggleMaximizeActive(); Frames(3);
    Check(dockform::CountWindowsDocked() == 1, "15 buyut: yalniz aktif yuvada");
    dockform::ToggleMaximizeActive(); Frames(3);
    Check(dockform::CountWindowsDocked() == 5, "15 geri al: 5 geri yuvada");

    // 3-6: aktifi ayir (sag)
    dockform::SplitActive(1); Frames(3);
    int nodesAfterSplit = dockform::CountNodes();
    Check(nodesAfterSplit >= 3, "3-6 ayirma: bolme cogaldi");
    // 11: dengele
    dockform::Balance(); Frames(3);
    Check(dockform::CountNodes() == nodesAfterSplit, "11 dengele: yapi korundu");
    // 18: aynala
    dockform::Mirror(); Frames(3);
    Check(dockform::CountNodes() == nodesAfterSplit, "18 aynala: yapi korundu");
    Check(dockform::CountWindowsDocked() == 5, "18 aynala: 5 yuvada");

    // 9: tumunu aktif gruba tasi
    dockform::MergeAll(); Frames(2);
    dockform::MoveAllToActive(); Frames(3);
    Check(dockform::CountWindowsDocked() == 5, "9 tasi: hepsi aktif grubun yuvunda");

    // 12: sabitle
    dockform::SetActive("Hex(1)"); Frames(2);
    dockform::TogglePin(1); Frames(2);
    {
        ImGuiWindow* w = ImGui::FindWindowByName("Hex(1)");
        Check(w && (w->Flags & ImGuiWindowFlags_NoDocking), "12 sabitle: NoDocking bayragi");
    }
    dockform::TogglePin(1); Frames(2);
    {
        ImGuiWindow* w = ImGui::FindWindowByName("Hex(1)");
        Check(w && !(w->Flags & ImGuiWindowFlags_NoDocking), "12 sabit kaldirildi");
    }

    // 14: katla (icerik gizlenir, sekme seridi kalir)
    dockform::SetActive("Imports(1)"); Frames(2);
    dockform::ToggleCollapseActive(); Frames(2);
    Check(dockform::IsTabCollapsed(2), "14 katla: Imports(1) katlandi");
    dockform::ToggleCollapseActive(); Frames(2);
    Check(!dockform::IsTabCollapsed(2), "14 ac: katlama geri alindi");

    // 19: cogul
    dockform::SetActive("Disasm(1)"); Frames(2);
    size_t nTabs = tabs.size();
    dockform::DuplicateActive(tabs); Frames(3);
    Check(tabs.size() == nTabs + 1, "19 cogul: 2. kopya yaratildi");
    Check(dockform::CountWindowsFloating() >= 1, "19 cogul: kopya yuzen baslar");

    // 20: sifirla
    dockform::ResetLayout(); Frames(3);
    Check(dockform::CountWindowsDocked() == (int)tabs.size(), "20 sifirla: hepsi yuvada");
    dockform::ReopenAll(); Frames(2);
    Check(dockform::CountWindowsDocked() == (int)tabs.size(), "13 geri ac: hepsi acik");

    // 17: kaydet / yukle
    dockform::SaveLayoutSlot(1);
    dockform::LoadLayoutSlot(1); Frames(3);
    Check(dockform::CountWindowsDocked() == (int)tabs.size(), "17 kaydet/yukle: yerlesim geldi");

    // 1-2-7-10: NATIVE kopar ve geri tak (gercek fare suruklemesiyle)
    dockform::ApplyPreset(1); Frames(3);
    ImGuiWindow* wD = ImGui::FindWindowByName("Disasm(1)");
    Check(wD && wD->DockNode && wD->DockNode->TabBar, "sekme seridi hazir");
    if (wD && wD->DockNode && wD->DockNode->TabBar) {
        ImRect bar = wD->DockNode->TabBar->BarRect;
        // aktif sekmeye bas, disari surukle (yuzen), sonra diger pencerenin
        // ustune birak (merkez bolgesi -> ayni sekme grubuna takilir)
        float sx = (bar.Min.x + bar.Max.x) * 0.25f, sy = (bar.Min.y + bar.Max.y) * 0.5f;
        Move(sx, sy); Press();
        Move(60, 600); Frames(3);              // kopma esigi gecildi
        Check(dockform::CountWindowsFloating() >= 1, "1 KOPAR: native surukle yuzdurdur");
        ImGuiWindow* wH = ImGui::FindWindowByName("Hex(1)");
        if (wH) {
            ImRect rc = wH->Rect();
            float dx = (rc.Min.x + rc.Max.x) * 0.5f, dy = (rc.Min.y + rc.Max.y) * 0.5f;
            Move(dx, dy); Frames(3);
            Release(); Frames(3);
            Check(dockform::IsWindowDocked("Disasm(1)"), "2 TAK: hedefin merkezine yapisti");
        }
        else Release();
    }

    // 7: sekme sirasi (kendi grubunda surukle) — ayni mekanizma;
    // 10: ayirici (native) — bunlar cizim-motorunda; bos olmayan kare +
    // yapi bozulmadigini dogrula:
    Frames(4);
    Check(NonBlank(), "son kareler bos degil");
    Check(dockform::CountWindowsDocked() + dockform::CountWindowsFloating() >= (int)tabs.size(),
        "7/10: butun pencereler yerlesimde");

    std::printf("   B tamam: nodes=%d docked=%d floating=%d\n",
        dockform::CountNodes(), dockform::CountWindowsDocked(), dockform::CountWindowsFloating());
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("form_dock_harness: Dear ImGui %s\n", ImGui::GetVersion());
    ImGui::CreateContext();
    ImGui::GetIO().Fonts->AddFontDefault();
    ImGui::GetIO().Fonts->Build();

    g_drawFn = []() { GUI.RenderSimplifiedFrame(); };
    ScenarioNormalForm();

    g_drawFn = []() {};
    ScenarioDock20();

    std::printf("FORM DOCK HARNESS: %d frames, %d checks, %d failed\n", g_frames, g_checks, g_failed);
    std::printf(g_failed ? "FAILED\n" : "PASSED\n");
    ImGui::DestroyContext();
    return g_failed ? 1 : 0;
}
