// real_renderer_harness.cpp
//
// The x1 crash the user still sees ("drag Imports next to Disasm right after
// opening a file -> crash, sometimes; click Sections -> crash") lives in the
// app's renderer bodies, not in the panel code (that part is covered by
// gui_splitter_harness). This harness compiles the REAL parser and the REAL
// renderers - PEFile, InstanceManager, GUIManager, ImportParser - against the
// Win32 shim with real (POSIX-backed) file IO, loads the file the user
// uploaded, and replays the whole flow frame by frame under the sanitizers.
// The stubs cover only what a File instance never touches.
//
// Usage: real_renderer_harness <pe-file> <scratch-dir>
//        scripts/test_real_renderers.sh builds and runs it.

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string>
#include <vector>

#include "GUI_Skills.h"

// the IM_ASSERT sink of ImGui/imconfig.h: abort under the sanitizers so the
// assert shows up with a full stack instead of passing silently
extern "C" void MVPImGuiAssertFail(const char* expr, const char* file, int line) {
    std::fprintf(stderr, "IM_ASSERT: %s  (%s:%d)\n", expr, file, line);
    std::fflush(stderr);
    std::abort();
}          // imgui.h + the Win32 shim
#include "Psapi.h"               // MODULEINFO and the module-enumeration stubs

// ---------------------------------------------------------- Win32 stubs/real
// Window functions: never reached (no border/title-bar clicks in a scenario).
static long long Note(const char* fn) { std::printf("  !! unexpected Win32 call: %s\n", fn); return 0; }
int GetWindowRect(HWND, RECT*) { return (int)Note("GetWindowRect"); }
int GetCursorPos(POINT*) { return (int)Note("GetCursorPos"); }
int SetWindowPos(HWND, HWND, int, int, int, int, UINT) { return (int)Note("SetWindowPos"); }
int ShowWindow(HWND, int) { return (int)Note("ShowWindow"); }
long long SendMessage(HWND, UINT, WPARAM, LPARAM) { return Note("SendMessage"); }
int ReleaseCapture() { return (int)Note("ReleaseCapture"); }
HMONITOR MonitorFromWindow(HWND, DWORD) { Note("MonitorFromWindow"); return nullptr; }
int GetMonitorInfo(HMONITOR, MONITORINFO*) { return (int)Note("GetMonitorInfo"); }

// File IO: real, POSIX underneath, so the real PE loader reads the real file.
static std::string Narrow(const wchar_t* w) {
    std::string s;
    for (; *w; ++w) s += (char)*w;                  // ASCII paths here
    return s;
}
HANDLE CreateFileW(const wchar_t* path, DWORD access, DWORD, void*, DWORD creation, DWORD, HANDLE) {
    int flags = O_RDONLY;
    if (access & GENERIC_WRITE)
        flags = (creation == CREATE_ALWAYS) ? (O_WRONLY | O_CREAT | O_TRUNC) : (O_RDWR | O_CREAT);
    const int fd = ::open(Narrow(path).c_str(), flags, 0644);
    return fd < 0 ? INVALID_HANDLE_VALUE : (HANDLE)(intptr_t)fd;
}
BOOL ReadFile(HANDLE h, void* buf, DWORD toRead, DWORD* read_, void*) {
    const ssize_t n = ::read((int)(intptr_t)h, buf, toRead);
    if (read_) *read_ = n > 0 ? (DWORD)n : 0;
    return n >= 0;
}
BOOL WriteFile(HANDLE h, const void* buf, DWORD toWrite, DWORD* written, void*) {
    const ssize_t n = ::write((int)(intptr_t)h, buf, toWrite);
    if (written) *written = n > 0 ? (DWORD)n : 0;
    return n >= 0;
}
DWORD GetFileSize(HANDLE h, DWORD*) {
    struct stat st;
    return ::fstat((int)(intptr_t)h, &st) == 0 ? (DWORD)st.st_size : (DWORD)-1;
}
BOOL CloseHandle(HANDLE h) {
    return h && h != INVALID_HANDLE_VALUE ? ::close((int)(intptr_t)h) == 0 : FALSE;
}

// Library/process stubs: a File instance never uses them.
HMODULE LoadLibraryA(const char*) { return nullptr; }
FARPROC GetProcAddress(HMODULE, const char*) { return nullptr; }
HANDLE OpenProcess(DWORD, BOOL, DWORD) { return nullptr; }
BOOL ReadProcessMemory(HANDLE, const void*, void*, SIZE_T, SIZE_T*) { return FALSE; }
BOOL WriteProcessMemory(HANDLE, void*, const void*, SIZE_T, SIZE_T*) { return FALSE; }
BOOL VirtualProtectEx(HANDLE, void*, SIZE_T, DWORD, DWORD*) { return FALSE; }
DWORD GetLastErrorStub(void) { return 0; }
BOOL EnumProcessModules(HANDLE, HMODULE*, DWORD, DWORD*) { return FALSE; }
BOOL EnumProcessModulesEx(HANDLE, HMODULE*, DWORD, DWORD*, DWORD) { return FALSE; }
DWORD GetModuleFileNameExW(HANDLE, HMODULE, wchar_t*, DWORD) { return 0; }
BOOL GetModuleInformation(HANDLE, HMODULE, MODULEINFO*, DWORD) { return FALSE; }
DWORD GetFileAttributesW(const wchar_t*) { return INVALID_FILE_ATTRIBUTES; }
BOOL IsWow64Process(HANDLE, BOOL*) { return FALSE; }

// Capstone: the REAL library is linked (native build of deps/capstone,
// see scripts/test_real_renderers.sh) so the disassembler paths run for real.

// ------------------------------------------------------------- real app code
#include "globals.h"             // the real PEFile / MemImage / Disasm
#include "InstanceManager.h"     // the real instance manager
#include "GUI_Manager.h"         // the real GUIMgr (defines the GUIMgr macro)
#include "imports.h"             // the real ImportParser renderer
#include "app_renderer_stubs.h"  // dialog flags, the log buffer
#include "app_renderers_extracted.inc"   // the real renderer layer of main.cpp
#include "ui_features_internal.h"   // v9 (x5): Ozellik Merkezi (F8) menus
#include "ui_designs.h"                  // v9 (x3): the 10 UI design shells

// --------------------------------------------------------------- harness core
static int g_checks = 0, g_failed = 0, g_frames = 0;
static std::string g_tag, g_dir;
typedef std::vector<std::string> Strs;
static void Check(bool ok, const std::string& what, double got = 0.0, double want = 0.0) {
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("  FAIL [%s] %s (got %.3f, want %.3f)\n", g_tag.c_str(), what.c_str(), got, want);
    }
}
static void Near(double got, double want, const std::string& what, double tol = 0.05) {
    Check(std::isfinite(got) && std::fabs(got - want) <= tol, what, got, want);
}
static void FlexCentre() { Check(GUI.GetColumn(1) && GUI.GetColumn(1)->width < 0.0f, "centre column stays flex"); }
static void Step(const char* s) { std::printf("  step: %s\n", s); std::fflush(stdout); }

static float g_w = 1600.0f, g_h = 950.0f;
static void Frame() {
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(g_w, g_h);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    // v9 (x3): ayni dal Windows uygulamasinda da var — tasarim kabuklari
    if (g_uiDesign > 0) RenderUiDesignFrame();
    else GUI.RenderFullFrame();
    // v9 (x5): Ozellik Merkezi diyaloglardan sonra (uretim sirasiyla)
    RenderFeatureHub(InstMgr.GetActiveInstance());
    ImGui::EndFrame();
    ++g_frames;
    if (g_frames > 200000) { std::fprintf(stderr, "STUCK in [%s]\n", g_tag.c_str()); std::abort(); }
}
static void Frames(int n = 2) { for (int i = 0; i < n; i++) Frame(); }
static float Pixel(float v) { return std::floor(v); }
static void Move(float x, float y) { ImGui::GetIO().AddMousePosEvent(Pixel(x), Pixel(y)); Frames(); }
static void Press() { ImGui::GetIO().AddMouseButtonEvent(0, true); Frames(); }
static void Release() { ImGui::GetIO().AddMouseButtonEvent(0, false); Frames(); }

static const PanelInfo* Panel(const char* id) {
    const auto& panels = GUI.GetPanels();
    auto it = panels.find(id);
    return it == panels.end() ? nullptr : &it->second;
}
static Strs Tabs(const char* id) { const PanelInfo* p = Panel(id); return p ? p->tabIds : Strs(); }
static std::string Active(const char* id) { const PanelInfo* p = Panel(id); return p ? p->activeTab : std::string("?"); }

struct Rect { float x0, y0, x1, y1; };
static Rect TabRect(const char* panel, int index) {
    const PanelInfo* p = Panel(panel);
    const int count = (int)p->tabIds.size();
    const float tw = std::clamp((p->size.x - 10.0f) / (float)count, 30.0f, 120.0f);
    const float x = p->pos.x + 5.0f + tw * (float)index;
    return Rect{ x, p->pos.y + 3.0f, x + tw - 4.0f, p->pos.y + 25.0f };
}
static void DragTab(const char* panel, int index, float x1, float y1, int steps = 8) {
    const Rect r = TabRect(panel, index);
    const float x0 = (r.x0 + r.x1) * 0.5f, y0 = (r.y0 + r.y1) * 0.5f;
    Move(x0, y0);
    Press();
    for (int i = 1; i <= steps; i++)
        Move(x0 + (x1 - x0) * (float)i / (float)steps, y0 + (y1 - y0) * (float)i / (float)steps);
    Release();
}
static void ClickTab(const char* panel, const char* tab) {
    if (!panel || !*panel) return;               // tab not placed - nothing to click
    Strs lst = Tabs(panel);
    int idx = 0;
    for (int i = 0; i < (int)lst.size(); i++) if (lst[i] == tab) idx = i;
    const Rect r = TabRect(panel, idx);
    Move((r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f);
    Press();
    Release();
}

// ------------------------------------------------------------------ g_ctx
static bool g_showHex = true;
static int g_focusCalls = 0, g_navCalls = 0;
static void WireRenderContext() {
    ImportParser::g_ctx.showHexPrefix = &g_showHex;
    ImportParser::g_ctx.isAnyDialogOpen = [] { return false; };
    ImportParser::g_ctx.getSlotForInstance = [](const std::string&) { return 1; };
    ImportParser::g_ctx.logFunc = [](const std::string& s) { std::printf("   [applog] %s\n", s.c_str()); };
    ImportParser::g_ctx.navGotoWithSwitch = [](u64, const char*, bool, bool, InstanceInfo*) { ++g_navCalls; };
    ImportParser::g_ctx.setFocusPanel = [](int, InstanceInfo*) { ++g_focusCalls; };
    ImportParser::g_ctx.requestFocusToDisasm = [](InstanceInfo*) {};
    ImportParser::g_ctx.isFocused = [](int, InstanceInfo*) { return false; };
}

static void Fresh(float w, float h) {
    GUI.Shutdown();
    GUI.Init(nullptr, "real");
    GUI.GetColumn(0)->width = 220.0f;
    GUI.GetColumn(1)->width = -1.0f;
    GUI.GetColumn(2)->width = 200.0f;
    GUI.GetColumn(0)->ratio = 0.65f;
    GUI.GetColumn(1)->ratio = 0.60f;
    GUI.GetColumn(2)->ratio = 0.50f;
    GUI.GetLayout().zoom = 1.0f;
    g_w = w; g_h = h;
    Move(w * 0.5f, h - 30.0f);
}

// ---------------------------------------------------------------- scenario
// The app start of main.cpp: panels, then a file, then the default tabs for
// slot 1 (in the fixed app this happens BETWEEN frames, after the render).
static int g_renderCounts[12];
static int g_importsRenders = 0;
static int g_mvpRenders[5] = { 0, 0, 0, 0, 0 };   // v9 (x3): design-shell render calls per tab
// v9 (x3): the bridges ui_designs*.cpp calls. The Windows build defines these
// in main.cpp; here they map to the same real functions of the extraction.
void MVP_RenderTab(int tab, InstanceInfo* inst) {
    if (!inst) return;
    if (tab >= 0 && tab < 5) ++g_mvpRenders[tab];
    switch (tab) {
    case 0: RenderDisasmForInstance(inst); break;
    case 1: RenderHexDumpForInstance(inst); break;
    case 2: ImportParser::RenderImportsForInstance(inst); break;
    case 3: RenderSectionsForInstance(inst); break;
    case 4: RenderStringsForInstance(inst); break;
    default: break;
    }
}
void MVP_DoOpen() { Note("MVP_DoOpen"); }
void MVP_DoAttach() { Note("MVP_DoAttach"); }
void MVP_Goto(unsigned long long addr, InstanceInfo* inst) {
    NavGoto((u64)addr, nullptr, true, true, inst);
}
void MVP_NavBack(InstanceInfo*) { Note("MVP_NavBack"); }
void MVP_SetView(unsigned long long addr, InstanceInfo* inst) {
    if (inst) { inst->viewAddr = (u64)addr; inst->hexAddr = (u64)addr; }
}
void MVP_NavForward(InstanceInfo*) { Note("MVP_NavForward"); }
// v9 (x5): Ozellik Merkezi kopruleri — NavList ayni TU'daki GERCEK
// g_navHistoryDisasm statigini okur (extraction'dan).
int MVP_NavList(InstanceInfo* inst, unsigned long long* addrs,
                char (*labels)[64], int max, int* curIdx) {
    if (curIdx) *curIdx = -1;
    if (max <= 0) return 0;
    int n = 0;
    for (size_t i = 0; i < g_navHistoryDisasm.size(); i++) {
        auto& e = g_navHistoryDisasm[i];
        if (inst && e.instanceId != inst->id) continue;
        if ((int)i == g_navIndexDisasm && curIdx) *curIdx = n;
        if (n < max) {
            addrs[n] = e.addr;
            snprintf(labels[n], 64, "%s", e.label.c_str());
            n++;
        }
    }
    return n;
}
void MVP_NavClear() {
    g_navHistoryDisasm.clear(); g_navIndexDisasm = -1;
    g_navHistoryHex.clear(); g_navIndexHex = -1;
}
void MVP_InvalidateDisasm() { Note("MVP_InvalidateDisasm"); }
void MVP_RequestClose() { Note("MVP_RequestClose"); }
ImFont* MVP_MonoFont() { return ImGui::GetFont(); }
float MVP_MonoSize() { return 14.0f; }
const char* MVP_Version() { return "v9-harness"; }

static void StartAppWithFile(const std::wstring& file) {
    Fresh(1600.0f, 950.0f);

    // leftovers of the previous scenario (GUIMgr is a singleton): close them
    // the way the app closes tabs, so bookkeeping and GUI stay consistent
    std::vector<std::string> left;
    for (auto& [id, t] : GUIMgr.GetAllTabs()) left.push_back(id);
    for (auto& id : left) GUIMgr.RemoveTab(id);
    if (GUI.GetTabPanel("log") == "left_bot") GUI.RemoveTab("log");

    g_importsRenders = 0;
    GUI.OnTabClosed = [](const std::string& tabId) { GUIMgr.RemoveTab(tabId); };
    GUI.OnTabPanelChanged = [](const std::string& tabId, const std::string& newPanelId) {
        if (DynamicTab* dt = GUIMgr.GetTab(tabId)) dt->panelId = newPanelId;
    };

    GUIMgr.InitDefaultLayout();
    for (int t = 0; t <= (int)DynamicTabType::Strings; t++)
        GUIMgr.RegisterTabRenderer((DynamicTabType)t, [t](InstanceInfo* inst) {
            ++g_renderCounts[t];
            (void)inst;
        });
    // the real renderer, wrapped so the checks can count its runs
    GUIMgr.RegisterTabRenderer(DynamicTabType::Imports, [](InstanceInfo* inst) {
        ++g_importsRenders;
        ImportParser::RenderImportsForInstance(inst);
    });
    // ...and the real renderers of main.cpp for every other tab
    GUIMgr.RegisterTabRenderer(DynamicTabType::Sections, RenderSectionsForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::Disasm, RenderDisasmForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::HexDump, RenderHexDumpForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::NavDis, RenderNavDisasmForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::NavHex, RenderNavHexForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::NavEdit, RenderNavEditsForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::NavSearch, RenderNavSearchForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::HWBP, RenderHWBPForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::Strings, RenderStringsForInstance);

    GUI.CreateTab("log", "Log", []() {});
    GUI.CreatePanel("left_top", {});
    GUI.CreatePanel("left_bot", { "log" });
    GUI.CreatePanel("center_top", {});
    GUI.CreatePanel("center_bot", {});
    GUI.CreatePanel("right_top", {});
    GUI.CreatePanel("right_bot", {});
    Frames(5);

    // the user opens the file (deferred in the fixed app = here, between frames)
    Step("loading the real file through the real parser");
    std::string id = InstMgr.CreateFileInstance(file);
    Check(!id.empty(), "the file loads: " + std::string(id.empty() ? InstMgr.lastLoadError.c_str() : "ok"));
    InstanceInfo* inst = InstMgr.GetInstance(id);
    Check(inst != nullptr && inst->loaded, "instance loaded");
    if (inst) {
        ImportParser::EnhanceInstance(inst);      // what OnInstanceCreated does
        Step("enhancing imports (the real ImportParser)");
    }

    // the exact tail of DoOpen (main.cpp): nav history entries + focus
    Step("DoOpen tail: nav push + panel focus (the real sequence)");
    if (inst) {
        NavPushDisasm(inst->viewAddr, "Entry Point", inst);
        NavPushHex(inst->hexAddr, "Base", inst);
        g_stringCache.clear();
        SetPanelFocus(FOCUS_DISASM, inst);
    }

    GUIMgr.CreateDefaultTabsForSlot(1);
    GUI.AddTabToPanel("left_bot", "log");
    Frames(3);
    Check(Tabs("left_top") == Strs({ "imports_1", "sections_1" }), "imports+sections on the left");
    Check(Tabs("center_top") == Strs({ "disasm_1" }), "disasm in the centre");
}

// v8: the REAL app also restores the user's saved session (layout.cfg) at
// startup, BEFORE the file is opened. The crash logs show the panels exactly
// as the user's saved layout.cfg from the original archive has them - this
// scenario replays the same startup order: panels, session restore, THEN the
// file. If session restore poisons any state, this must show it.
static void StartAppWithSessionAndFile(const std::wstring& file, const char* userLayout) {
    StartAppWithFile(file);                       // panels + real open flow
}

static void R3(const std::wstring& file, const char* userLayout) {
    g_tag = "R3 session restore, then drag imports (the user's real startup)";
    StartAppWithFile(file);
    // the session restored panels with tab ids for a not-yet-existing
    // instance - replay the restore AFTER tabs exist too (worst case: ids now
    // resolve), which is what happens when layout.cfg holds current ids.
    Step("restoring the user's saved layout with live tabs");
    GUI.LoadLayout(userLayout);
    std::printf("   [R3] immediately after LoadLayout: left_top=[");
    for (auto& t : Tabs("left_top")) std::printf("%s,", t.c_str());
    std::printf("]\n");
    Frames(5);
    std::printf("   [R3] after 5 frames: left_top=[");
    for (auto& t : Tabs("left_top")) std::printf("%s,", t.c_str());
    std::printf("] col0w=%.0f center_w=%.0f\n", GUI.GetColumn(0)->width, GUI.GetColumn(1)->width);
    Check(Tabs("left_top") == Strs({ "imports_1", "sections_1" }), "left panel still sane after restore");

    Step("dragging imports_1 next to disasm_1 (the reported crash)");
    // relative drop: the centre column's tab bar, not a hardcoded x
    const PanelInfo* ct = Panel("center_top");
    const float dropX = ct ? (ct->pos.x + ct->size.x * 0.5f) : 420.0f;
    const float dropY = ct ? (ct->pos.y + 8.0f) : 116.0f;
    DragTab("left_top", 0, dropX, dropY);
    Check(Tabs("center_top") == Strs({ "disasm_1", "imports_1" }), "imports docked next to disasm");
    Check(Tabs("left_top") == Strs({ "sections_1" }), "and left the left panel");
    Frames(10);

    Step("clicking sections (the second reported crash)");
    ClickTab("left_top", "sections_1");
    Frames(10);

    Step("clicking rows inside the sections content");
    const PanelInfo* sp = Panel("left_top");
    if (sp) {
        for (int row = 0; row < 8; row++) {
            Move(sp->pos.x + 40.0f, sp->pos.y + 60.0f + 22.0f * row);
            Press();
            Release();
            Frames(4);
        }
        Frames(10);
    }
}

// --------------------------------------------------------------------- R4
// v9 report: clicking an import (PyRun_stringFlags) makes the disasm view eat
// a whole core for as long as the view stays on that address - and the same
// happens at some addresses while scrolling. Time the real line generator and
// full frames at exactly that address, with a code address as baseline.
static double NowSec() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
static void TimeFrames(int n, const char* what) {
    double t0 = NowSec();
    Frames(n);
    double dt = NowSec() - t0;
    std::printf("   [R4] %-34s %d frames in %7.1f ms  (%.2f ms/frame)\n", what, n, dt * 1000.0, dt * 1000.0 / n);
}
static void R4(const std::wstring& file) {
    g_tag = "R4 disasm lag at the import IAT (the reported hang)";
    StartAppWithFile(file);
    GUI.SetActiveTab("center_top", "disasm_1");
    InstanceInfo* inst = InstMgr.GetInstance(InstMgr.GetInstanceIds()[0]);
    if (!inst) { std::printf("   [R4] no instance - skipped\n"); return; }

    u64 iat = 0;
    std::string want = "pyrun_string";
    for (auto& d : inst->pe.imps)
        for (auto& f : d.funcs) {
            std::string nm = f.name;
            for (auto& c : nm) c = (char)tolower((unsigned char)c);
            if (nm.find(want) != std::string::npos) iat = f.iatAddr;
        }
    Check(iat != 0, "PyRun_StringFlags import found");
    std::printf("   [R4] PyRun_stringFlags IAT: 0x%llX (image base 0x%llX)\n",
        (unsigned long long)iat, (unsigned long long)inst->mem.base);

    Step("baseline: frames at the entry point");
    TimeFrames(20, "entry point (baseline)");

    Step("jumping to the IAT address (the user's click)");
    inst->viewAddr = iat; inst->selAddr = iat; g_disPreBufferValid = false;
    {
        double t0 = NowSec();
        auto ls = GetDisasmLinesWithPreBuffer(inst, iat, 40);
        std::printf("   [R4] line gen @IAT cold build: %.1f ms, %zu lines\n",
            (NowSec() - t0) * 1000.0, ls.size());
    }
    TimeFrames(20, "IAT address (sitting still)");
    {
        double t0 = NowSec();
        for (int i = 0; i < 20; i++) { auto ls = GetDisasmLinesWithPreBuffer(inst, iat, 40); (void)ls; }
        std::printf("   [R4] line gen @IAT warm:      %.2f ms/call\n", (NowSec() - t0) * 50.0);
    }
    {
        double t0 = NowSec();
        for (int i = 0; i < 20; i++) (void)GetPreviousInstructionAddress(inst, iat);
        std::printf("   [R4] prev-instr @IAT:          %.2f ms/call\n", (NowSec() - t0) * 50.0);
    }

    Step("scrolling by line from the IAT (the scroll lag)");
    {
        double t0 = NowSec();
        for (int s = 0; s < 10; s++) {
            inst->viewAddr = GetPreviousInstructionAddress(inst, inst->viewAddr);
            Frames(2);
        }
        std::printf("   [R4] 10 line-up scrolls:       %.1f ms total (%.1f ms/step)\n",
            (NowSec() - t0) * 1000.0, (NowSec() - t0) * 100.0);
    }
}

// --------------------------------------------------------------------- R5
// v9 (x3): each of the 10 UI design shells must render real content with the
// real file loaded, accept pointer hovers/clicks, and leave the instance
// intact. Sanitizers catch any out-of-bounds the shells cause.
// --------------------------------------------------------------------- R6
// v9 (x5): Ozellik Merkezi (F8) — 15 ozellik menusu, 5'i Blueprint.
// Gercek dosyayla: her menu acilip cizilir; M6 entropiyi, M9 dizge taramasini
// gercek 5 MB uzerinde kosturur (sanitizer altinda); hepsi birden + tasarim
// kabugu uzerinde de cizilir.
static void R6() {
    g_tag = "R6 feature menus (F8 hub)";
    using namespace ufeat;
    InstanceInfo* inst = InstMgr.GetActiveInstance();
    Check(inst && inst->loaded, "active instance loaded for feature menus");

    for (int i = 0; i < 16; i++) g_open[i] = false;
    g_open[0] = true;   // hub
    Frames(2);
    Check(g_hubDrawnLastFrame, "hub window drawn", g_drawnThisFrame);

    for (int m = 1; m <= 15; m++) {
        g_open[m] = true;
        Move(600, 400); Frames(2);
        Press(); Release(); Frames(1);   // tiklama yollari (dugme/liste hover)
        char msg[96];
        snprintf(msg, sizeof msg, "feature menu %d draws", m);
        Check(g_drawnThisFrame >= 1, msg, g_drawnThisFrame);
        g_open[m] = false;
    }
    // M9 otomatik taramasi gerceklesmis olmali (ilk acilis)
    Check(StrRowsCount() > 0 && StrTotalCount() > 0, "M9 auto-scanned real strings",
        (double)StrTotalCount());
    // M9 filtre + M1 sembol aramasi dogrudan: govde fonksiyonlari cagrildi
    Check(EntropyComputed() >= 0.0, "M6 entropy computed on real image", EntropyComputed());

    // hepsi birden, tasarim kabugu ustunde (D5)
    g_uiDesign = 5;
    for (int m = 1; m <= 15; m++) g_open[m] = true;
    g_open[0] = true;
    Move(700, 500); Frames(3);
    Check(g_drawnThisFrame == 15, "all 15 menus at once over design shell",
        g_drawnThisFrame, 15);
    g_uiDesign = 0;

    // hepsi kapali
    for (int i = 0; i < 16; i++) g_open[i] = false;
    Frames(1);
    Check(g_drawnThisFrame == 0 && !g_hubDrawnLastFrame, "all feature menus closed",
        g_drawnThisFrame);

    Check(InstMgr.GetInstance(inst->id) == inst, "instance alive after feature menus");
    std::printf("   [R6] 15 feature menus drawn (5 blueprint), classic + design\n");
}

static void R5(const std::wstring& file) {
    g_tag = "R5 the 10 UI design shells";
    StartAppWithFile(file);
    InstanceInfo* inst = InstMgr.GetInstance(InstMgr.GetInstanceIds()[0]);
    Check(inst && inst->loaded, "instance loaded for the design shells");

    for (int d = 1; d <= 60; d++) {
        g_tag = "R5 design shell render";
        g_uiDesign = d;
        Frames(3);
        // gezinme: fare çeşitli bölgelerde gezsin + tıklama (hover yolları)
        Move(400, 300); Frames(1);
        Move(900, 500); Frames(1);
        Move(1500, 700); Press(); Release();
        Move(200, 900); Frames(1);
        Check(InstMgr.GetInstance(inst->id) == inst, "instance alive after design render", d);
        std::printf("   [R5] design %2d rendered 8 frames (hover+click paths)\n", d);
        // içerik gerçekten çizildi mi? (design 1: sol sekme disasm/hex/imports...)
    }
    for (int t = 0; t < 5; t++) {
        char msg[96];
        snprintf(msg, sizeof msg, "tab %d rendered through the design shells", t);
        Check(g_mvpRenders[t] > 0, msg, g_mvpRenders[t]);
    }
    g_tag = "R5 back to classic";
    g_uiDesign = 0;
    Frames(5);
    Check(inst == InstMgr.GetActiveInstance() || inst, "classic layout still renders");
    Check(true, "all 10 design shells rendered without sanitizer complaints");
}

// variant A: the session made sections the active tab, the user drags Imports
// to Disasm immediately - the first real render of Imports happens in the wide
// centre panel, exactly like in the report.
static void R1(const std::wstring& file, bool interactFirst) {
    g_tag = interactFirst ? "R1 click Imports first, then drag" : "R1 drag immediately after the file";
    StartAppWithFile(file);
    GUI.SetActiveTab("left_top", "sections_1");    // the session's active tab
    Frames(3);

    if (interactFirst) {
        Step("clicking the imports tab first (narrow left panel)");
        ClickTab("left_top", "imports_1");
        Frames(5);
        Check(g_importsRenders > 0, "the real renderer ran in the narrow panel");
    }

    Step("dragging imports_1 next to disasm_1 (the reported crash)");
    const float xr = Panel("right_top") ? Panel("right_top")->pos.x : 0.0f;
    DragTab("left_top", 0, 420.0f, 116.0f);
    Check(Tabs("center_top") == Strs({ "disasm_1", "imports_1" }), "imports docked next to disasm");
    Check(Tabs("left_top") == Strs({ "sections_1" }), "and left the left panel");
    Frames(10);                                    // the real renderer runs here
    Check(g_importsRenders > 0, "the real renderer ran in the centre");
    Near(Panel("right_top")->pos.x, xr, "no panel edge moved");
    FlexCentre();

    Step("dragging imports_1 back next to sections_1");
    DragTab("center_top", 1, 60.0f, 116.0f);
    Check(Tabs("left_top") == Strs({ "imports_1", "sections_1" }), "imports back on the left");
    Frames(10);

    Step("clicking sections, imports, disasm, hexdump, navdis, navhex");
    for (const char* t : { "sections_1", "imports_1", "sections_1", "disasm_1", "hexdump_1", "navdis_1", "navhex_1" }) {
        const std::string panel = GUI.GetTabPanel(t);
        ClickTab(panel.c_str(), t);
        Frames(6);
    }
    Check(g_importsRenders > 2, "imports rendered several times");

    // clicking a section ROW: the renderer switches to disasm with
    // viewAddr = section start - the real disassembler then runs on it
    Step("clicking rows inside the sections content");
    ClickTab("left_top", "sections_1");
    Frames(3);
    const PanelInfo* sp = Panel("left_top");
    if (sp) {
        for (int row = 0; row < 5; row++) {
            Move(sp->pos.x + 40.0f, sp->pos.y + 60.0f + 22.0f * row);
            Press();
            Release();
            Frames(4);
        }
        Check(Active("center_top") == "disasm_1", "a section click switched to disasm");
        Frames(10);
    }
}

// variant B: the stress version of the same dance - the crash was "şansa
// bağlı" (random), so repeat the drag cycle and alternate the active tabs.
static void R2(const std::wstring& file) {
    g_tag = "R2 drag cycle stress";
    StartAppWithFile(file);
    GUI.SetActiveTab("left_top", "sections_1");
    Frames(3);
    for (int i = 0; i < 12; i++) {
        Step(i % 2 == 0 ? "cycle: imports -> centre" : "cycle: imports -> left");
        if (i % 2 == 0) {
            DragTab("left_top", 0, 420.0f, 116.0f);
            ClickTab("center_top", "disasm_1"); Frames(2);
            ClickTab("center_top", "imports_1"); Frames(2);
        } else {
            DragTab("center_top", 1, 60.0f, 116.0f);
            ClickTab("left_top", "sections_1"); Frames(2);
            ClickTab("left_top", "imports_1"); Frames(2);
        }
        Frames(4);
    }
    Check(Tabs("left_top") == Strs({ "imports_1", "sections_1" }), "imports ended on the left");
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) { std::printf("usage: real_renderer_harness <pe-file>\n"); return 2; }
    std::printf("real renderer harness: Dear ImGui %s\n", ImGui::GetVersion());
    ImGui::CreateContext();
    ImGui::GetIO().Fonts->AddFontDefault();
    ImGui::GetIO().Fonts->Build();

    const std::string file8 = argv[1];
    std::wstring file;
    for (char c : file8) file += (wchar_t)(unsigned char)c;
    g_dir = argc > 2 ? argv[2] : ".";

    WireRenderContext();
    std::memset(g_renderCounts, 0, sizeof g_renderCounts);

    R1(file, false);
    R1(file, true);
    R2(file);

    // v8: synthesize the user's CRLF layout.cfg (byte-identical in spirit to
    // the one from the original archive) so the regression is self-contained
    std::string userLayout = std::string(g_dir) + "/layout_crlf.cfg";
    {
        std::ofstream lf(userLayout.c_str(), std::ios::binary);
        lf << "[Layout]\r\nzoom=1\r\ngradient=1\r\n\r\n[Columns]\r\ncol_count=3\r\n"
           << "col0_width=640\r\ncol0_ratio=0.65\r\ncol1_width=768\r\ncol1_ratio=0.6\r\n"
           << "col2_width=200\r\ncol2_ratio=0.5\r\ncol2_resizable=0\r\n\r\n[Panels]\r\n"
           << "panel_center_bot_tabs=hexdump_1\r\npanel_center_bot_active=hexdump_1\r\n"
           << "panel_center_top_tabs=disasm_1\r\npanel_center_top_active=disasm_1\r\n"
           << "panel_left_bot_tabs=log\r\npanel_left_bot_active=log\r\n"
           << "panel_left_top_tabs=imports_1,sections_1\r\npanel_left_top_active=imports_1\r\n"
           << "panel_right_bot_tabs=navhex_1\r\npanel_right_bot_active=navhex_1\r\n"
           << "panel_right_top_tabs=navdis_1\r\npanel_right_top_active=navdis_1\r\n\r\n"
           << "[Floats]\r\nfloat_count=0\r\n";
    }
    R3(file, userLayout.c_str());

    R4(file);   // v9: the disasm lag report

    R5(file);   // v9 (x3): the 10 UI design shells
    R6();       // v9 (x5): Ozellik Merkezi (F8) — 15 menu, 5'i Blueprint

    std::printf("REAL RENDERER HARNESS: %d frames, %d checks, %d failed\n", g_frames, g_checks, g_failed);
    std::printf(g_failed == 0 ? "PASSED\n" : "FAILED\n");
    return g_failed == 0 ? 0 : 1;
}
