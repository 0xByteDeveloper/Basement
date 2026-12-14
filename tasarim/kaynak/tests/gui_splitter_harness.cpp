// gui_splitter_harness.cpp
//
// End-to-end check of the panel layout, the splitters and the tab drag&drop of
// GUISkills: the real RenderFullFrame() runs frame by frame on the vendored
// Dear ImGui, with mouse input queued the way ImGui_ImplWin32 queues it
// (WM_MOUSEMOVE, WM_LBUTTONDOWN / WM_LBUTTONUP, WM_MOUSELEAVE). Nothing is
// drawn. Panel rectangles, column widths and tab lists are read back after every
// step and compared with values worked out in this file, independently of
// PanelLayout.h.
//
// Usage: gui_splitter_harness <scratch-directory>
//        scripts/test_gui_splitter.sh [source-dir] builds and runs it.

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "GUI_Skills.h"

// the IM_ASSERT sink of ImGui/imconfig.h: abort under the sanitizers so the
// assert shows up with a full stack instead of passing silently
extern "C" void MVPImGuiAssertFail(const char* expr, const char* file, int line) {
    std::fprintf(stderr, "IM_ASSERT: %s  (%s:%d)\n", expr, file, line);
    std::fflush(stderr);
    std::abort();
}

// ---------------------------------------------------------------- Win32 stubs
// GUI_Skills.cpp compiles against tests/win_shim/Windows.h. The harness never
// clicks the window border or the title bar, so none of these may ever be called.
static int g_win32Calls = 0;
static std::string g_win32Last;
static long long Note(const char* fn) { ++g_win32Calls; g_win32Last = fn; return 0; }
int GetWindowRect(HWND, RECT*) { return (int)Note("GetWindowRect"); }
int GetCursorPos(POINT*) { return (int)Note("GetCursorPos"); }
int SetWindowPos(HWND, HWND, int, int, int, int, UINT) { return (int)Note("SetWindowPos"); }
int ShowWindow(HWND, int) { return (int)Note("ShowWindow"); }
long long SendMessage(HWND, UINT, WPARAM, LPARAM) { return Note("SendMessage"); }
int ReleaseCapture() { return (int)Note("ReleaseCapture"); }
HMONITOR MonitorFromWindow(HWND, DWORD) { Note("MonitorFromWindow"); return nullptr; }
int GetMonitorInfo(HMONITOR, MONITORINFO*) { return (int)Note("GetMonitorInfo"); }

// ---------------------------------------------------------------- checks
static int g_checks = 0, g_failed = 0;
static std::string g_tag;

typedef std::vector<std::string> Strs;

static void Check(bool ok, const std::string& what, double got = 0.0, double want = 0.0) {
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("  FAIL [%s] %s (got %.3f, want %.3f)\n", g_tag.c_str(), what.c_str(), got, want);
    }
}

static void Near(double got, double want, const std::string& what, double tol = 0.02) {
    Check(std::isfinite(got) && std::fabs(got - want) <= tol, what, got, want);
}

static void SameTabs(const Strs& got, const Strs& want, const std::string& what) {
    ++g_checks;
    if (got != want) {
        ++g_failed;
        std::string a, b;
        for (auto& s : got) a += s + " ";
        for (auto& s : want) b += s + " ";
        std::printf("  FAIL [%s] %s (got {%s}, want {%s})\n", g_tag.c_str(), what.c_str(), a.c_str(), b.c_str());
    }
}

// ---------------------------------------------------------------- frames and input
static float g_w = 1600.0f, g_h = 950.0f;
static int g_frames = 0;

static void Frame() {
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(g_w, g_h);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    GUI.RenderFullFrame();
    ImGui::EndFrame();
    ++g_frames;
    if (g_frames > 50000) {                       // a scenario that never ends
        std::fprintf(stderr, "STUCK after %d frames in [%s]\n", g_frames, g_tag.c_str());
        std::fflush(stderr);
        std::abort();
    }
}

// The Win32 backend queues one event per message. With ImGui's default
// "trickle" setting an event needs at least one frame, and a pointer move queued
// together with a button change waits for the next one - so every event is
// followed by two frames. Idle frames never change the layout.
static void Frames(int n = 2) { for (int i = 0; i < n; i++) Frame(); }
// The Win32 backend hands ImGui whole pixels, and ImGui 1.88 floors the mouse
// position itself (UpdateMouseInputs), so the harness moves the pointer on
// whole pixels too - expectations are exact, not "about".
static float Pixel(float v) { return std::floor(v); }
static void Move(float x, float y) { ImGui::GetIO().AddMousePosEvent(Pixel(x), Pixel(y)); Frames(); }
static void Press() { ImGui::GetIO().AddMouseButtonEvent(0, true); Frames(); }
static void Release() { ImGui::GetIO().AddMouseButtonEvent(0, false); Frames(); }
static void Leave() { ImGui::GetIO().AddMousePosEvent(-FLT_MAX, -FLT_MAX); Frames(); }   // WM_MOUSELEAVE

// ---------------------------------------------------------------- reading the layout
static const PanelInfo* Panel(const char* id) {
    const auto& panels = GUI.GetPanels();
    auto it = panels.find(id);
    return it == panels.end() ? nullptr : &it->second;
}
static float PanelX(const char* id) { const PanelInfo* p = Panel(id); return p ? p->pos.x : NAN; }
static float PanelY(const char* id) { const PanelInfo* p = Panel(id); return p ? p->pos.y : NAN; }
static float PanelW(const char* id) { const PanelInfo* p = Panel(id); return p ? p->size.x : NAN; }
static float PanelH(const char* id) { const PanelInfo* p = Panel(id); return p ? p->size.y : NAN; }
static Strs Tabs(const char* id) {
    const PanelInfo* p = Panel(id);
    return p ? p->tabIds : Strs();
}
static std::string Active(const char* id) { const PanelInfo* p = Panel(id); return p ? p->activeTab : std::string("?"); }
static const char* TopOf(int col) { return GUI.GetColumn(col)->topPanelId.c_str(); }
static const char* BotOf(int col) { return GUI.GetColumn(col)->botPanelId.c_str(); }

static void FlexCentre() { Check(GUI.GetColumn(1) && GUI.GetColumn(1)->width < 0.0f, "centre column stays flex"); }

static void RightPanel(float x, float width, const std::string& what) {
    Near(PanelX("right_top"), x, what);
    Near(PanelX("right_bot"), x, what);
    Near(PanelW("right_top"), width, what);
    Near(PanelW("right_bot"), width, what);
}

// The whole layout against its own description: every column's two panels are
// where their widths put them, neighbours are one splitter apart, the last
// column ends at the right padding and no column is narrower than the minimum.
static void ExpectLayout(const char* what) {
    const Layout& L = GUI.GetLayout();
    const int n = GUI.GetColumnCount();
    Check(n >= 1, std::string("layout has columns (") + what + ")", n, 1);
    const float header = L.titleBarH + L.menuBarH + L.toolbarH;
    const float contentY = header + L.padding;
    const float contentH = g_h - header - 2.0f * L.padding;
    const float contentW = g_w - 2.0f * L.padding - L.splitterSize * (float)(n - 1);
    int flex = 0;
    float fixed = 0.0f;
    for (int i = 0; i < n; i++) {
        const float w = GUI.GetColumn(i)->width;
        if (w < 0.0f) flex++; else fixed += w;
    }
    Check(flex >= 1, std::string("layout keeps a flex column (") + what + ")", flex, 1);
    const float flexW = (flex > 0) ? contentW - fixed : 0.0f;
    float x = L.padding;
    for (int i = 0; i < n; i++) {
        const PanelColumn* c = GUI.GetColumn(i);
        const float cw = (c->width < 0.0f) ? std::max(flexW / (float)flex, L.minPanelW) : c->width;
        const float topH = contentH * c->ratio;
        const std::string tag = "column " + std::to_string(i);
        Check(cw >= L.minPanelW - 0.01f, tag + ": on-screen width >= the minimum (" + what + ")", cw, L.minPanelW);
        Near(PanelX(TopOf(i)), x, tag + " top panel x (" + what + ")");
        Near(PanelX(BotOf(i)), x, tag + " bottom panel x (" + what + ")");
        Near(PanelW(TopOf(i)), cw, tag + " top panel width (" + what + ")");
        Near(PanelW(BotOf(i)), cw, tag + " bottom panel width (" + what + ")");
        Near(PanelY(TopOf(i)), contentY, tag + " top panel y (" + what + ")");
        Near(PanelH(TopOf(i)), topH, tag + " top panel height (" + what + ")");
        Near(PanelY(BotOf(i)), contentY + topH + L.splitterSize, tag + " bottom panel y (" + what + ")");
        Near(PanelH(BotOf(i)), contentH - topH - L.splitterSize, tag + " bottom panel height (" + what + ")");
        x += cw + L.splitterSize;
    }
    Near(x - L.splitterSize, g_w - L.padding, std::string("last column ends at the right padding (") + what + ")", 0.05);
}

static std::string g_dir;
static void WriteFile(const char* name, const std::string& text) {
    std::ofstream f(g_dir + "/" + name, std::ios::binary | std::ios::trunc);
    f << text;
}
static std::string FilePath(const char* name) { return g_dir + "/" + name; }

// OnTabPanelChanged exists since the third build. Older sources are compiled
// into this harness too (to show what they do wrong), so the hook is set
// through an overload pair: the int overload is only viable when the member
// exists. g_reportsPanelChange tells whether a source reports tab moves.
static std::function<void(const std::string&, const std::string&)> g_panelChanged;
template <class G> static auto SetPanelChanged(G& g, int) -> decltype(g.OnTabPanelChanged = g_panelChanged, void()) {
    g.OnTabPanelChanged = g_panelChanged;
}
template <class G> static void SetPanelChanged(G&, long) {}
template <class G, class = void> struct ReportsPanelChange : std::false_type {};
template <class G> struct ReportsPanelChange<G, std::void_t<decltype(&G::OnTabPanelChanged)>> : std::true_type {};
static const bool g_reportsPanelChange = ReportsPanelChange<GUISkills>::value;

// A fresh application with the default columns (left 220 | centre flex | right
// 200) on a w x h window, the pointer parked where nothing is interactive.
static void Fresh(float w, float h, float leftW = 220.0f, float rightW = 200.0f) {
    GUI.Shutdown();
    GUI.Init(nullptr, "harness");
    g_panelChanged = nullptr;
    SetPanelChanged(GUI, 0);
    GUI.OnTabClosing = nullptr;
    GUI.OnTabClosed = nullptr;
    GUI.GetColumn(0)->width = leftW;
    GUI.GetColumn(1)->width = -1.0f;
    GUI.GetColumn(2)->width = rightW;
    GUI.GetColumn(0)->ratio = 0.65f;
    GUI.GetColumn(1)->ratio = 0.60f;
    GUI.GetColumn(2)->ratio = 0.50f;
    GUI.GetLayout().zoom = 1.0f;
    g_w = w;
    g_h = h;
    Move(w * 0.5f, h - 30.0f);
}

static void Tabs4() {
    GUI.CreateTab("t1", "One", []() {});
    GUI.CreateTab("t2", "Two", []() {});
    GUI.CreateTab("t3", "Three", []() {});
    GUI.CreateTab("t4", "Four", []() {});
}

// A fresh application with four tabs that then starts on the given layout.cfg
static void Load(const std::string& text, float w, float h) {
    Fresh(w, h);
    Tabs4();
    WriteFile("layout.cfg", text);
    GUI.LoadLayout(FilePath("layout.cfg"));
    Frames(3);
}

static std::string Col(int i, float width, float ratio = 0.5f, int resizable = 1) {
    char b[160];
    std::snprintf(b, sizeof b, "col%d_width=%.6g\ncol%d_ratio=%.6g\ncol%d_resizable=%d\n", i, width, i, ratio, i, resizable);
    return b;
}
static std::string Cfg(const std::string& head, const std::string& cols, const std::string& panels = "", const std::string& floats = "") {
    return "[Layout]\n" + head + "\n[Columns]\n" + cols + "\n[Panels]\n" + panels + "\n[Floats]\n" + floats + "\n";
}

// ---------------------------------------------------------------- drag helpers
// Press in the gap left of column col + 1 and drag by dx in small steps. On
// every step that column must be at clamp(xPress + pointer distance, lo, hi)
// - the edge follows the pointer exactly, both ways, and never jumps on the
// press or on the release. Returns the column's x afterwards.
static float DragSplitter(int col, float dx, int steps, float y, float lo, float hi) {
    const std::string panel = GUI.GetColumn(col + 1)->topPanelId;
    const float x0 = Pixel(PanelX(panel.c_str()) - 4.0f);
    const float xPress = PanelX(panel.c_str());
    Move(x0, y);
    Near(PanelX(panel.c_str()), xPress, "pointer arrives on the splitter: nothing moves");
    Press();
    Near(PanelX(panel.c_str()), xPress, "press on the splitter: nothing jumps");
    for (int i = 1; i <= steps; i++) {
        const float mx = x0 + Pixel(dx * (float)i / (float)steps);
        Move(mx, y);
        const double want = std::min(std::max((double)xPress + (mx - x0), (double)lo), (double)hi);
        Near(PanelX(panel.c_str()), want, "dragging: the edge follows the pointer", 0.05);
    }
    const float end = PanelX(panel.c_str());
    Release();
    Near(PanelX(panel.c_str()), end, "release: nothing moves", 0.05);
    return end;
}

// Press at an explicit point and drag by dx. Returns the watched panel's x.
static float DragAt(float x0, float dx, float y, const char* panel) {
    const float before = PanelX(panel);
    Move(x0, y);
    Press();
    Near(PanelX(panel), before, "press: nothing jumps", 0.05);
    for (int i = 1; i <= 5; i++) Move(x0 + Pixel(dx * (float)i / 5.0f), y);
    const float end = PanelX(panel);
    Release();
    Near(PanelX(panel), end, "release: nothing moves", 0.05);
    return end;
}

// Press on the horizontal splitter under a top panel and drag by dy.
static float DragH(const char* topId, const char* botId, float dy, int steps, float x, float lo, float hi) {
    const float y0 = Pixel(PanelY(topId) + PanelH(topId) + 2.0f);
    const float yPress = PanelY(botId);
    Move(x, y0);
    Near(PanelY(botId), yPress, "pointer arrives on the horizontal splitter: nothing moves");
    Press();
    Near(PanelY(botId), yPress, "press on the horizontal splitter: nothing jumps");
    for (int i = 1; i <= steps; i++) {
        const float my = y0 + Pixel(dy * (float)i / (float)steps);
        Move(x, my);
        const double want = std::min(std::max((double)yPress + (my - y0), (double)lo), (double)hi);
        Near(PanelY(botId), want, "dragging: the horizontal edge follows the pointer", 0.05);
    }
    const float end = PanelY(botId);
    Release();
    Near(PanelY(botId), end, "release: nothing moves", 0.05);
    return PanelY(botId);
}

// Tab rectangle as RenderTabBar draws it (tab bars are 28 px, tabs 22 px high).
struct Rect { float x0, y0, x1, y1; };
static Rect TabRect(const char* panel, int index) {
    const PanelInfo* p = Panel(panel);
    const int count = (int)p->tabIds.size();
    const float tw = std::clamp((p->size.x - 10.0f) / (float)count, 30.0f, 120.0f);
    const float x = p->pos.x + 5.0f + tw * (float)index;
    return Rect{ x, p->pos.y + 3.0f, x + tw - 4.0f, p->pos.y + 25.0f };
}

// Press on a tab and drag it to (x1, y1), release there.
static void DragTab(const char* panel, int index, float x1, float y1, int steps = 8) {
    const Rect r = TabRect(panel, index);
    const float x0 = (r.x0 + r.x1) * 0.5f, y0 = (r.y0 + r.y1) * 0.5f;
    Move(x0, y0);
    Press();
    for (int i = 1; i <= steps; i++)
        Move(x0 + (x1 - x0) * (float)i / (float)steps, y0 + (y1 - y0) * (float)i / (float)steps);
    Release();
}

// ================================================================= scenarios
static void G0(float w, float h) {
    char t[96]; std::snprintf(t, sizeof t, "G0 default layout %.0fx%.0f", w, h); g_tag = t;
    Fresh(w, h);
    const float splitter = GUI.GetLayout().splitterSize, pad = GUI.GetLayout().padding;
    const float contentW = w - 2.0f * pad - 2.0f * splitter;
    const float centre = contentW - 220.0f - 200.0f;
    const float contentY = 32.0f + 26.0f + 38.0f + pad;
    const float contentH = h - (32.0f + 26.0f + 38.0f) - 2.0f * pad;
    const float xCentre = pad + 220.0f + splitter;
    const float xRight = xCentre + centre + splitter;
    Near(PanelX("left_top"), pad, "left panel x");
    Near(PanelW("left_top"), 220.0f, "left panel width");
    Near(PanelX("center_top"), xCentre, "centre panel x");
    Near(PanelW("center_top"), centre, "centre panel width");
    Near(PanelX("right_top"), xRight, "right panel x");
    Near(PanelW("right_top"), 200.0f, "right panel width");
    Near(PanelX("right_top") + PanelW("right_top"), w - pad, "right panel ends at the right padding");
    Near(PanelY("center_top"), contentY, "content starts under the toolbars");
    Near(PanelH("center_top"), contentH * 0.60f, "centre top height (ratio 0.6)");
    Near(PanelY("center_bot"), contentY + contentH * 0.60f + splitter, "centre bottom y");
    FlexCentre();
    ExpectLayout("default layout");
}

static void G1(float w, float h, float leftW, float rightW) {
    char t[96]; std::snprintf(t, sizeof t, "G1 right panel %.0fx%.0f left %.0f right %.0f", w, h, leftW, rightW); g_tag = t;
    Fresh(w, h, leftW, rightW);
    const Layout& L = GUI.GetLayout();
    const float splitter = L.splitterSize, pad = L.padding, minW = L.minPanelW;
    const float contentW = w - 2.0f * pad - 2.0f * splitter;
    const float centre = contentW - leftW - rightW;
    const float b1 = pad + leftW + splitter + centre;        // right edge of the centre column
    const float y = 300.0f;
    // where the right panel's left edge ends up at the limits
    const float loX = pad + leftW + splitter + minW + splitter;   // centre down to its minimum
    const float hiX = w - pad - minW;                            // right panel down to its minimum

    RightPanel(b1 + splitter, rightW, "start: right panel");
    Near(PanelW("center_top"), centre, "start: centre width");
    FlexCentre();
    ExpectLayout("before any drag");

    // The reported gesture, small movements: grab the splitter and pull left.
    float x = DragSplitter(1, -60.0f, 6, y, loX, hiX);
    Near(x, b1 + splitter - 60.0f, "60 px left: the right panel grows by 60");
    Near(PanelW("right_top"), rightW + 60.0f, "right panel width after 60 px left");
    Near(PanelW("center_top"), centre - 60.0f, "the centre gives way");
    Near(PanelX("left_top"), pad, "left panel untouched");
    Near(PanelW("left_top"), leftW, "left panel untouched");
    FlexCentre();
    ExpectLayout("after 60 px left");

    // and back to the right, past the starting point
    x = DragSplitter(1, 100.0f, 5, y, loX, hiX);
    Near(x, b1 + splitter + 40.0f, "100 px right: the right panel shrinks by 100");
    Near(PanelW("right_top"), rightW - 40.0f, "right panel width after 100 px right");
    FlexCentre();
    ExpectLayout("after 100 px right");

    // far left: the centre stops at its minimum
    x = DragSplitter(1, -2000.0f, 8, y, loX, hiX);
    Near(x, loX, "far left: the edge stops where the centre is 50 px wide");
    Near(PanelW("center_top"), minW, "centre at its minimum");
    Near(PanelW("right_top"), w - pad - loX, "right panel takes the rest");
    FlexCentre();
    ExpectLayout("at the left limit");

    // from the left limit it must drag right again (the reported one-way drag)
    x = DragSplitter(1, 70.0f, 7, y, loX, hiX);
    Near(x, loX + 70.0f, "from the left limit: 70 px right");
    Near(PanelW("center_top"), minW + 70.0f, "centre grows again");

    // far right: the right panel stops at its minimum
    x = DragSplitter(1, 2000.0f, 8, y, loX, hiX);
    Near(x, hiX, "far right: the edge stops where the right panel is 50 px wide");
    Near(PanelW("right_top"), minW, "right panel at its minimum");
    Near(PanelW("center_top"), contentW - leftW - minW, "centre takes the rest");
    ExpectLayout("at the right limit");

    // and from the right limit it drags left again
    x = DragSplitter(1, -460.0f, 5, y, loX, hiX);
    Near(x, hiX - 460.0f, "from the right limit: 460 px left");
    FlexCentre();
    ExpectLayout("at the end");

    // touching the splitter without moving it
    const float before = PanelX("right_top");
    Move(x - 4.0f, y);
    Press();
    Near(PanelX("right_top"), before, "touch: press frame moves nothing");
    Release();
    Near(PanelX("right_top"), before, "touch: nothing moved");
    Frames(10);
    Near(PanelX("right_top"), before, "idle frames move nothing");
}

static void G2() {
    g_tag = "G2 grab zones 1600x950";
    Fresh(1600, 950);
    const float s = GUI.GetLayout().splitterSize;
    const float b0 = 6.0f + 220.0f;                       // right edge of the left column
    const float b1 = b0 + s + (1600.0f - 12.0f - 2.0f * s - 220.0f - 200.0f);   // right edge of the centre column
    const float y = 300.0f;
    Near(b0, 226.0f, "(hand-computed) left splitter at 226");
    Near(b1, 1386.0f, "(hand-computed) centre splitter at 1386");

    // --- centre | right: only the 8 px gap between the two panels reacts
    const float r = PanelX("right_top");
    Near(DragAt(b1 - 1.0f, -60.0f, y, "right_top"), r, "1 px left of the gap (centre panel edge): no drag");
    Near(DragAt(b1 + s, 60.0f, y, "right_top"), r, "1 px right of the gap (right panel edge): no drag");
    Near(DragAt(b1 + s * 0.5f, -10.0f, y, "right_top"), r - 10.0f, "inside the gap: drags");
    Near(DragAt(b1 - 10.0f - 1.0f, 10.0f, y, "right_top"), r - 10.0f, "gap moved with the edge: 1 px left of it no drag");
    Near(DragAt(b1 - 10.0f + s * 0.5f, 10.0f, y, "right_top"), r, "inside the moved gap: drags back");

    // above the content area nothing reacts (toolbar row, one row above the panels)
    Near(DragAt(b1 + s * 0.5f, -10.0f, 90.0f, "right_top"), r, "toolbar row: no drag");
    Near(DragAt(b1 + s * 0.5f, -10.0f, 101.0f, "right_top"), r, "one row above the panels: no drag");
    // the first content row reacts, the last one too
    Near(DragAt(b1 + s * 0.5f, -10.0f, 102.0f, "right_top"), r - 10.0f, "first content row: drags");
    Near(DragAt(b1 - 10.0f + s * 0.5f, 10.0f, 941.0f, "right_top"), r, "last content row: drags back");
    FlexCentre();
    ExpectLayout("after zone checks");

    // --- left | centre
    const float c = PanelX("center_top");
    const float rr = PanelX("right_top");
    const float cx = DragAt(b0 + s * 0.5f, -30.0f, y, "center_top");
    Near(cx, c - 30.0f, "left splitter: 30 px left shrinks the left column");
    Near(PanelW("left_top"), 190.0f, "left column width 190");
    Near(PanelX("right_top"), rr, "right panel untouched by the left splitter");
    FlexCentre();
    ExpectLayout("after left splitter drag");
    // exact bounds of the moved gap: [196, 204)
    Near(DragAt(195.0f, -10.0f, y, "center_top"), cx, "left panel's last pixel: no drag");
    Near(DragAt(204.0f, 10.0f, y, "center_top"), cx, "centre panel's first pixel: no drag");
    Near(DragAt(196.0f, -10.0f, y, "center_top"), cx - 10.0f, "first gap pixel: drags");
    // that drag moved the gap 10 px left as well: now [186, 194)
    Near(DragAt(185.0f, 10.0f, y, "center_top"), cx - 10.0f, "one pixel left of the moved gap: no drag");
    Near(DragAt(194.0f, 10.0f, y, "center_top"), cx - 10.0f, "first centre pixel of the moved layout: no drag");
    Near(DragAt(193.0f, 10.0f, y, "center_top"), cx, "last gap pixel: drags back");
    ExpectLayout("end");
}

static void G3() {
    const std::string tabsP = "panel_right_top_tabs=t1,t2\npanel_right_top_active=t2\npanel_center_top_tabs=t3\npanel_center_top_active=t3\n";
    const std::string three = "col_count=3\n" + Col(0, 220.0f, 0.65f) + Col(1, 200.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0);

    {
        g_tag = "G3a layout.cfg of the previous build (centre pinned at 50 px), 1280x800";
        Load(Cfg("zoom=1\n", "col_count=3\n" + Col(0, 220.0f, 0.65f) + Col(1, 50.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0), tabsP), 1280, 800);
        FlexCentre();
        RightPanel(1074, 200, "right panel is back at the right edge");
        Near(PanelW("center_top"), 832, "centre fills the space");
        Near(PanelX("left_top"), 6, "left panel");
        Near(PanelX("right_top") + PanelW("right_top"), 1274, "right edge at the window padding");
        ExpectLayout("repaired");
        SameTabs(Tabs("right_top"), { "t1", "t2" }, "tabs after the bad width");
        Check(Active("right_top") == "t2", "active tab after the bad width");
    }
    {
        g_tag = "G3b layout.cfg of the first build (centre clamped at 40% of the window), 1600x950";
        Load(Cfg("zoom=1\n", "col_count=3\n" + Col(0, 220.0f, 0.65f) + Col(1, 639.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0), tabsP), 1600, 950);
        FlexCentre();
        RightPanel(1394, 200, "right panel is back at the right edge");
        Near(PanelX("right_top") + PanelW("right_top"), 1594, "right edge at the window padding");
        ExpectLayout("repaired");
    }
    {
        const std::string cfg = Cfg("zoom=1\ngradient=1\n", "col_count=3\n" + Col(0, 640.0f, 0.65f) + Col(1, 768.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0), tabsP);
        g_tag = "G3c layout.cfg shipped with the upload (640 / 768 / 200), 1920x1080";
        Load(cfg, 1920, 1080);
        FlexCentre();
        RightPanel(1714, 200, "right panel fills to the right edge");
        Near(PanelX("right_top") + PanelW("right_top"), 1914, "right edge at the window padding");
        Near(PanelW("left_top"), 640, "left column keeps its width");
        Near(PanelW("center_top"), 1052, "centre takes what is left");
        ExpectLayout("repaired on a 1920 window");
        // col2_resizable=0 in that file must not block the right panel
        const float loX = 6.0f + 640.0f + 8.0f + 50.0f + 8.0f, hiX = 1920.0f - 6.0f - 50.0f;
        Near(DragSplitter(1, -300.0f, 6, 400.0f, loX, hiX), 1714.0f - 300.0f, "that file: 300 px left works");
        Near(DragSplitter(1, 1000.0f, 6, 400.0f, loX, hiX), hiX, "that file: far right stops at 50 px");
        Near(DragSplitter(1, -500.0f, 5, 400.0f, loX, hiX), hiX - 500.0f, "that file: back left again");
        FlexCentre();
        ExpectLayout("end");

        g_tag = "G3c layout.cfg shipped with the upload, 1280x800";
        Load(cfg, 1280, 800);
        FlexCentre(); RightPanel(1074, 200, "1280 wide"); ExpectLayout("repaired");
        g_tag = "G3c layout.cfg shipped with the upload, 1000x700";
        Load(cfg, 1000, 700);
        FlexCentre(); RightPanel(794, 200, "1000 wide"); ExpectLayout("repaired");
    }
    {
        g_tag = "G3d widths made for a larger window (700 / 800 / 900) on 1280x800";
        Load(Cfg("zoom=1\n", "col_count=3\n" + Col(0, 700.0f, 0.65f) + Col(1, 800.0f, 0.6f) + Col(2, 900.0f, 0.5f), tabsP), 1280, 800);
        // both fixed columns step down equally: 900 -> 700, then (700 + 700 - 1202) / 2 = 99 off each
        Near(GUI.GetColumn(0)->width, 601.0, "left column fitted", 0.5);
        Near(GUI.GetColumn(2)->width, 601.0, "right column fitted", 0.5);
        FlexCentre();
        Near(PanelX("center_top"), 6.0f + 601.0f + 8.0f, "centre panel x", 0.5);
        Near(PanelW("center_top"), 50, "centre keeps its minimum");
        RightPanel(6.0f + 601.0f + 8.0f + 50.0f + 8.0f, 601.0, "right panel fitted");
        ExpectLayout("fitted");
    }
    {
        g_tag = "G3e unreadable numbers in layout.cfg";
        Load(Cfg("zoom=nan\ngradient=abc\n",
                 "col_count=abc\ncol0_width=nan\ncol1_width=abc\ncol2_width=1e99\ncol0_ratio=7\ncol1_ratio=xyz\n", tabsP), 1600, 950);
        Check(GUI.GetColumnCount() == 3, "column count falls back to 3", GUI.GetColumnCount(), 3);
        Near(GUI.GetColumn(0)->width, 220, "unreadable width keeps the current one");
        FlexCentre();
        Near(GUI.GetColumn(2)->width, 200, "out-of-range width keeps the current one");
        Near(GUI.GetColumn(0)->ratio, 0.9, "ratio above range is clamped");
        Near(GUI.GetColumn(1)->ratio, 0.6, "unreadable ratio keeps the current one");
        Near(GUI.GetLayout().zoom, 1.0, "unreadable zoom keeps 1.0");
        Check(GUI.GetTheme().gradient == false, "gradient flag other than 1 means off", GUI.GetTheme().gradient, 0);
        RightPanel(1394, 200, "layout is the default");
        SameTabs(Tabs("right_top"), { "t1", "t2" }, "the tabs after the bad numbers are still loaded");
        Check(Active("right_top") == "t2", "active tab after the bad numbers");
        SameTabs(Tabs("center_top"), { "t3" }, "centre tabs still loaded");
        ExpectLayout("end");
    }
    {
        g_tag = "G3f float windows in layout.cfg";
        Load(Cfg("zoom=1\n", three, "panel_center_top_tabs=t3\n", "float_count=abc\n"), 1600, 950);
        Check(GUI.GetFloats().empty(), "unreadable float count adds nothing", GUI.GetFloats().size(), 0);
        Check(!GUI.IsTabFloating("t4"), "no float for the fourth tab");
        ExpectLayout("end");

        g_tag = "G3f float windows in layout.cfg (unreadable numbers)";
        Load(Cfg("zoom=1\n", three, "panel_center_top_tabs=t3\n",
                 "float_count=1\nfloat0_tab=t4\nfloat0_x=abc\nfloat0_y=20.5\nfloat0_w=abc\nfloat0_h=-5\n"), 1600, 950);
        Check(GUI.IsTabFloating("t4"), "tab from [Floats] is floating");
        Check(GUI.GetFloats().size() == 1, "one float window", GUI.GetFloats().size(), 1);
        if (!GUI.GetFloats().empty()) {
            Near(GUI.GetFloats()[0].pos.x, 200.0, "unreadable x keeps the default", 0.6);
            Near(GUI.GetFloats()[0].pos.y, 20.5, "y after the unreadable value is still read", 0.6);
            Near(GUI.GetFloats()[0].size.x, 400, "unreadable width keeps the default", 0.6);
            Near(GUI.GetFloats()[0].size.y, 60, "negative height becomes the minimum", 0.6);
        }
        SameTabs(Tabs("center_top"), { "t3" }, "panels still loaded after [Floats]");
        ExpectLayout("end");

        g_tag = "G3f float window for a tab that does not exist";
        Load(Cfg("zoom=1\n", three, "", "float_count=1\nfloat0_tab=nope\n"), 1600, 950);
        Check(GUI.GetFloats().empty(), "unknown tab id adds no float", GUI.GetFloats().size(), 0);
        ExpectLayout("end");
    }
    {
        g_tag = "G3g five columns";
        Load(Cfg("zoom=1\n", "col_count=5\n" + Col(0, 220.0f, 0.65f) + Col(1, 768.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0), tabsP), 1598, 950);
        Check(GUI.GetColumnCount() == 5, "five columns from the file", GUI.GetColumnCount(), 5);
        FlexCentre();
        RightPanel(976, 200, "right panel with two more columns");
        Near(PanelX(TopOf(3)), 976.0f + 200.0f + 8.0f, "first extra column");
        Near(PanelX(TopOf(4)) + PanelW(TopOf(4)), 1592, "last column ends at the padding");
        Near(GUI.GetColumn(3)->width, 200, "new column default width");
        ExpectLayout("five columns");

        g_tag = "G3g ten columns on an 800x600 window";
        const std::string cols = "col_count=40\n" + Col(0, 220.0f, 0.65f) + Col(1, 768.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0);
        Load(Cfg("zoom=1\n", cols, tabsP), 800, 600);
        Check(GUI.GetColumnCount() == 10, "capped at ten columns", GUI.GetColumnCount(), 10);
        FlexCentre();
        for (int i = 0; i < 10; i++)
            Check(Panel(TopOf(i)) && PanelW(TopOf(i)) >= 50.0f, "column " + std::to_string(i) + ": on screen with at least 50 px",
                  PanelW(TopOf(i)), 50.0);
        Near(GUI.GetColumn(0)->width, 74.0, "nine fixed columns share 666 px", 0.5);
        Near(GUI.GetColumn(9)->width, 74.0, "the last one too", 0.5);
        Near(PanelX(TopOf(9)) + PanelW(TopOf(9)), 794, "last column ends at the padding", 0.05);
        ExpectLayout("ten columns");

        g_tag = "G3g column counts below the default stay at three";
        const char* counts[] = { "col_count=2\n", "col_count=0\n", "col_count=-5\n" };
        for (const char* n : counts) {
            Load(Cfg("zoom=1\n", std::string(n) + Col(0, 300.0f, 0.65f) + Col(2, 150.0f, 0.5f), tabsP), 1600, 950);
            Check(GUI.GetColumnCount() == 3, std::string("three columns (") + n + ")", GUI.GetColumnCount(), 3);
            FlexCentre();
            RightPanel(6.0f + 300.0f + 8.0f + (1572.0f - 300.0f - 150.0f) + 8.0f, 150, "widths of the two known columns applied");
            ExpectLayout("three columns");
        }
    }
    {
        // the fitting waits for a window at least 600 px wide, then happens once
        g_tag = "G3h narrow window first (500 px), then 800 px";
        const std::string cols = "col_count=40\n" + Col(0, 220.0f, 0.65f) + Col(1, 768.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0);
        Load(Cfg("zoom=1\n", cols, tabsP), 500, 400);
        Check(GUI.GetColumnCount() == 10, "ten columns loaded", GUI.GetColumnCount(), 10);
        FlexCentre();
        g_w = 800; g_h = 600; Frames(4);
        Near(GUI.GetColumn(0)->width, 74.0, "fitted once the window is wide enough", 0.5);
        ExpectLayout("fitted");
    }
    {
        g_tag = "G3i loading a file with fewer columns removes the panels and keeps the tabs";
        const std::string cols = "col_count=5\n" + Col(0, 220.0f, 0.65f) + Col(1, 768.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0);
        Load(Cfg("zoom=1\n", cols, "panel_custom_1_tabs=t1,t2\npanel_custom_2_tabs=t3\npanel_right_top_tabs=t4\n"), 1600, 950);
        SameTabs(Tabs("custom_1"), { "t1", "t2" }, "tabs of the fourth column");
        SameTabs(Tabs("custom_2"), { "t3" }, "tabs of the fifth column");
        WriteFile("layout.cfg", Cfg("zoom=1\n", "col_count=3\n" + Col(0, 220.0f, 0.65f) + Col(1, 768.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0)));
        GUI.LoadLayout(FilePath("layout.cfg"));
        Frames(3);
        Check(GUI.GetColumnCount() == 3, "back to three columns", GUI.GetColumnCount(), 3);
        Check(!Panel("custom_1") && !Panel("custom_2"), "panels of the removed columns are gone");
        SameTabs(Tabs("right_top"), { "t4", "t1", "t2" }, "top tabs of the removed column moved next door");
        SameTabs(Tabs("right_bot"), { "t3" }, "bottom tabs of the removed column moved next door");
        DragSplitter(1, -100.0f, 5, 300.0f, 0.0f, 100000.0f);
        RightPanel(1294, 300, "splitter still works after the change: 100 px wider");
        FlexCentre();
        ExpectLayout("end");
    }
}

static void G4() {
    g_tag = "G4 window size changes after a drag";
    Fresh(1600, 950);
    const float loX = 6.0f + 220.0f + 8.0f + 50.0f + 8.0f, hiX = 1600.0f - 6.0f - 50.0f;
    Near(DragSplitter(1, -100.0f, 5, 300.0f, loX, hiX), 1394.0f - 100.0f, "right panel 100 px wider");
    Near(PanelW("right_top"), 300, "right panel width 300");
    FlexCentre();

    g_w = 1280; g_h = 800; Frames(4);       // smaller: the centre shrinks
    RightPanel(234.0f + 732.0f + 8.0f, 300, "1280x800: right panel keeps its width, the centre gives way");
    Near(PanelW("center_top"), 732, "centre 732");
    Near(PanelX("right_top") + PanelW("right_top"), 1274, "right edge at the padding");
    ExpectLayout("1280x800");

    g_w = 1920; g_h = 1080; Frames(4);      // larger: the centre grows
    RightPanel(234.0f + 1372.0f + 8.0f, 300, "1920x1080: the centre takes the extra width");
    Near(PanelX("right_top") + PanelW("right_top"), 1914, "right edge at the padding");
    ExpectLayout("1920x1080");

    g_w = 1600; g_h = 950; Frames(4);
    RightPanel(234.0f + 1052.0f + 8.0f, 300, "back on 1600x950");
    DragSplitter(1, 60.0f, 4, 300.0f, loX, hiX);
    RightPanel(234.0f + 1052.0f + 8.0f + 60.0f, 240, "drags both ways after the resizes");
    FlexCentre();
    ExpectLayout("end");
}

static void G5() {
    g_tag = "G5 top / bottom splitters 1600x950";
    Fresh(1600, 950);
    const float contentY = 102.0f, contentH = 842.0f, s = 8.0f;
    const float loY = contentY + 0.1f * contentH + s, hiY = contentY + 0.9f * contentH + s;
    const float c0 = contentY + 0.60f * contentH + s, l0 = contentY + 0.65f * contentH + s, r0 = contentY + 0.50f * contentH + s;
    Near(PanelY("center_bot"), c0, "centre bottom panel starts under its splitter", 0.05);
    Near(PanelY("left_bot"), l0, "left bottom panel starts under its splitter", 0.05);
    Near(DragH("center_top", "center_bot", 42.0f, 6, 800.0f, loY, hiY), c0 + 42.0f, "centre splitter 42 px down", 0.5);
    Near(DragH("center_top", "center_bot", 3000.0f, 6, 800.0f, loY, hiY), hiY, "far down stops at ratio 0.9", 0.5);
    Near(DragH("center_top", "center_bot", -3000.0f, 6, 800.0f, loY, hiY), loY, "far up stops at ratio 0.1", 0.5);
    Near(DragH("center_top", "center_bot", 500.0f, 6, 800.0f, loY, hiY), loY + 500.0f, "back down again", 0.5);
    Near(DragH("right_top", "right_bot", 84.2f, 6, 1490.0f, loY, hiY), r0 + 84.2f, "right panel splitter", 0.5);
    Near(DragH("left_top", "left_bot", -42.0f, 6, 100.0f, loY, hiY), l0 - 42.0f, "left panel splitter", 0.05);
    // the horizontal drags left the column widths alone
    Near(PanelW("left_top"), 220, "left width unchanged by horizontal drags");
    Near(PanelW("right_top"), 200, "right width unchanged by horizontal drags");
    FlexCentre();
    ExpectLayout("end");

    // a vertical drag leaves the ratios alone
    const float ratioBefore = GUI.GetColumn(1)->ratio;
    DragSplitter(1, -100.0f, 5, 300.0f, 0.0f, 100000.0f);
    Near(GUI.GetColumn(1)->ratio, ratioBefore, "centre ratio unchanged by a vertical drag");

    // a click without movement on either splitter changes nothing
    {
        const float y = PanelY("center_top") + PanelH("center_top") + 2.0f;
        const float beforeX = PanelX("right_top"), beforeY = PanelY("center_bot");
        Move(PanelX("right_top") - 10.0f, y); Press(); Release();
        Near(PanelX("right_top"), beforeX, "click on the horizontal splitter: no vertical change");
        Near(PanelY("center_bot"), beforeY, "click on the horizontal splitter: no horizontal jump");
        const float b1 = PanelX("right_top") - 8.0f;
        Move(b1 + 4.0f, 116.0f); Press(); Release();     // the vertical splitter, in the tab-bar row
        Near(PanelX("right_top"), beforeX, "click on the vertical splitter in the tab-bar row: nothing");
        Near(PanelY("center_bot"), beforeY, "click on the vertical splitter in the tab-bar row: no split change");
    }
}

static void G6() {
    g_tag = "G6 a fourth column 1600x950";
    Fresh(1600, 950);
    Check(GUI.AddColumn(), "AddColumn succeeds");
    Check(GUI.GetColumnCount() == 4, "four columns", GUI.GetColumnCount(), 4);
    Frames(3);
    RightPanel(1186, 200, "right panel keeps its width");
    Near(PanelX(TopOf(3)), 1394, "the new column is on the right");
    Near(PanelW("center_top"), 944, "the centre gives way");
    FlexCentre();
    ExpectLayout("four columns");

    // right | custom: two fixed columns, width changes hands between them
    const float x = PanelX(TopOf(3));
    const float loX = x - (200.0f - 50.0f), hiX = x + (200.0f - 50.0f);
    Near(DragSplitter(2, 30.0f, 5, 300.0f, loX, hiX), x + 30.0f, "custom column moves 30 px right");
    Near(GUI.GetColumn(2)->width, 230, "right column took 30 px");
    Near(GUI.GetColumn(3)->width, 170, "custom column gave 30 px");
    Near(PanelX("center_top"), 234, "centre untouched");
    // far left: the boundary moves left, so the left-hand column gives way
    Near(DragSplitter(2, -600.0f, 6, 300.0f, loX, hiX), loX, "far left: stops where the right column is 50 px");
    Near(GUI.GetColumn(2)->width, 50, "right column at its minimum");
    Near(GUI.GetColumn(3)->width, 350, "custom column has the rest");
    Near(DragSplitter(2, 900.0f, 6, 300.0f, loX, hiX), hiX, "far right: stops where the custom column is 50 px");
    Near(GUI.GetColumn(3)->width, 50, "custom column at its minimum");
    Near(GUI.GetColumn(2)->width, 350, "right column has the rest");
    FlexCentre();
    ExpectLayout("after right | custom drags");

    // centre | right: dragging left grows the right column into the centre
    const float x1 = PanelX("right_top");
    Near(DragSplitter(1, -100.0f, 5, 300.0f, 292.0f, x1 + 300.0f), x1 - 100.0f, "right column grows into the centre");
    Near(GUI.GetColumn(2)->width, 450, "right column width 450");
    Near(GUI.GetColumn(3)->width, 50, "custom column untouched");
    Near(PanelX(TopOf(3)), hiX, "custom column stays put: the right edge of the layout is fixed");
    FlexCentre();
    ExpectLayout("after centre | right drag");

    // left | centre: the left column takes from the centre
    const float xc = PanelX("center_top");
    const float slack = PanelW("center_top") - 50.0f;
    Near(DragSplitter(0, 40.0f, 5, 300.0f, 6.0f + 50.0f + 8.0f, xc + slack), xc + 40.0f, "left column 40 px wider");
    Near(GUI.GetColumn(0)->width, 260, "left column width 260");
    Near(PanelX("right_top"), x1 - 100.0f, "right panel untouched by the left splitter");
    FlexCentre();
    ExpectLayout("end with four columns");

    Check(GUI.RemoveColumn(), "RemoveColumn succeeds");
    Check(GUI.GetColumnCount() == 3, "three columns again", GUI.GetColumnCount(), 3);
    Frames(3);
    Check(!Panel("custom_1") && !Panel("custom_2"), "panels of the removed column are gone");
    RightPanel(6.0f + 260.0f + 8.0f + (1572.0f - 260.0f - 450.0f) + 8.0f, 450, "remaining widths kept");
    Near(PanelW("left_top"), 260, "left column keeps its width");
    FlexCentre();
    ExpectLayout("after RemoveColumn");

    // up to ten columns on a small window: nothing narrower than 50 px, nothing off-screen
    g_w = 800; g_h = 600; Frames(3);
    int added = 0;
    while (GUI.AddColumn()) ++added;
    Check(added == 7, "seven more columns up to the limit", added, 7);
    Check(!GUI.AddColumn(), "an eleventh column is refused");
    Check(GUI.GetColumnCount() == 10, "ten columns", GUI.GetColumnCount(), 10);
    Frames(3);
    FlexCentre();
    ExpectLayout("ten columns on 800x600");
    g_w = 1600; g_h = 950; Frames(3);
    ExpectLayout("ten columns on 1600x950");
    while (GUI.RemoveColumn()) {}
    Check(GUI.GetColumnCount() == 3, "back to three", GUI.GetColumnCount(), 3);
    Frames(3);
    FlexCentre();
    ExpectLayout("end");
    const float xr = PanelX("right_top");
    Near(DragSplitter(1, -100.0f, 5, 300.0f, 0.0f, 100000.0f), xr - 100.0f, "splitter works after add/remove");
}

static void G7() {
    g_tag = "G7 pointer leaves the window during a drag 1600x950";
    Fresh(1600, 950);
    const float hiX = 1600.0f - 6.0f - 50.0f;
    float x = PanelX("right_top");
    Near(x, 1394, "start");
    Move(x - 4.0f, 300.0f);
    Press();
    Move(x - 44.0f, 300.0f);                  // 40 px left while the button is held
    Near(PanelX("right_top"), x - 40.0f, "dragging while the pointer is inside");
    x -= 40.0f;
    Leave();                                  // WM_MOUSELEAVE
    Near(PanelX("right_top"), x, "pointer gone: nothing changes");
    Move(-200.0f, 300.0f);                    // outside the window on the left (mouse captured)
    Near(PanelX("right_top"), x, "first frame back: no jump");
    Move(-150.0f, 300.0f);                    // 50 px right of the last position
    Near(PanelX("right_top"), x + 50.0f, "the movement since the last frame is applied");
    x += 50.0f;
    Move(3000.0f, 300.0f);                    // far outside on the right
    Near(PanelX("right_top"), hiX, "outside far right: stops at the 50 px right panel");
    Move(5000.0f, 300.0f);
    Near(PanelX("right_top"), hiX, "still at the limit");
    Release();                                // released outside the window
    Move(1500.0f, 300.0f);
    Near(PanelX("right_top"), hiX, "no button: the pointer moves nothing");
    Move(800.0f, 300.0f);
    Near(PanelX("right_top"), hiX, "still nothing");
    FlexCentre();
    ExpectLayout("after the outside drag");

    // leaving and coming back in the middle of a drag: no jump at the re-entry
    x = PanelX("right_top");
    Move(x - 4.0f, 300.0f);
    Press();
    Move(x - 44.0f, 300.0f);
    Near(PanelX("right_top"), x - 40.0f, "dragged 40 px left");
    x -= 40.0f;
    Leave();
    Move(100.0f, 300.0f);                     // re-enters far away
    Near(PanelX("right_top"), x, "re-entry frame: no jump");
    Move(110.0f, 300.0f);
    Near(PanelX("right_top"), x + 10.0f, "then it follows again");
    x += 10.0f;
    Leave();
    Release();                                // button released while the pointer is out of the window
    Move(1500.0f, 300.0f);
    Near(PanelX("right_top"), x, "released outside: the drag is over");
    Move(1450.0f, 300.0f);
    Near(PanelX("right_top"), x, "pointer back inside, no button: nothing moves");
    ExpectLayout("end");

    // a click cannot start a drag while the pointer position is unknown
    Leave();
    const float before = PanelX("right_top");
    Press(); Release();
    Near(PanelX("right_top"), before, "click with no pointer position starts nothing");

    // press and a big move queued before the next frame: the real distance is applied, once
    const float loX = 6.0f + 220.0f + 8.0f + 50.0f + 8.0f;
    const float target = std::max(before - 500.0f, loX);
    Move(before - 4.0f, 300.0f);
    Press();
    Move(before - 4.0f - 500.0f, 300.0f);
    Near(PanelX("right_top"), target, "500 px move in the press frame");
    Release();
    Near(PanelX("right_top"), target, "release: same edge");
    FlexCentre();
    ExpectLayout("end");
}

static void G8() {
    g_tag = "G8 save and load";
    Fresh(1600, 950);
    Tabs4();
    GUI.AddTabToPanel("right_top", "t1");
    GUI.AddTabToPanel("right_top", "t2");
    GUI.AddTabToPanel("center_top", "t3");
    GUI.SetActiveTab("right_top", "t2");
    DragSplitter(1, -150.0f, 5, 300.0f, 0.0f, 100000.0f);          // right column 350
    DragSplitter(0, -30.0f, 5, 300.0f, 0.0f, 100000.0f);           // left column 190
    DragH("center_top", "center_bot", 50.4f, 5, 800.0f, 0.0f, 10000.0f);   // centre ratio 0.66
    GUI.SetZoom(1.25f);
    Frames(3);
    const float rx = PanelX("right_top"), rw = PanelW("right_top"), cx = PanelX("center_top"), by = PanelY("center_bot");
    Near(GUI.GetColumn(1)->ratio, 0.66f, "centre ratio 0.66 before saving", 0.002);
    FlexCentre();
    GUI.SaveLayout(FilePath("layout.cfg"));
    std::ifstream f(FilePath("layout.cfg"));
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    Check(text.find("col_count=3\n") != std::string::npos, "file: three columns");
    Check(text.find("col0_width=190\n") != std::string::npos, "file: left width 190");
    Check(text.find("col1_width=-1\n") != std::string::npos, "file: centre saved as flex (-1)");
    Check(text.find("col2_width=350\n") != std::string::npos, "file: right width 350");
    Check(text.find("zoom=1.25\n") != std::string::npos, "file: zoom");
    Check(text.find("panel_right_top_tabs=t1,t2\n") != std::string::npos, "file: right panel tabs");
    Check(text.find("panel_right_top_active=t2\n") != std::string::npos, "file: active tab");

    // a new application (the centre is flex again on its own)
    Fresh(1920, 1080);
    Tabs4();
    GUI.LoadLayout(FilePath("layout.cfg"));
    Frames(3);
    RightPanel(6.0f + 190.0f + 8.0f + (1892.0f - 190.0f - 350.0f) + 8.0f, 350, "loaded on 1920x1080");
    Near(GUI.GetColumn(0)->width, 190, "left width loaded");
    FlexCentre();
    Near(GUI.GetColumn(1)->ratio, 0.66f, "centre ratio loaded", 0.002);
    Near(GUI.GetLayout().zoom, 1.25, "zoom loaded");
    SameTabs(Tabs("right_top"), { "t1", "t2" }, "right panel tabs loaded");
    Check(Active("right_top") == "t2", "active tab loaded");
    SameTabs(Tabs("center_top"), { "t3" }, "centre tabs loaded");
    ExpectLayout("loaded");

    // the same file on the window it was made on gives the same picture
    Fresh(1600, 950);
    Tabs4();
    GUI.LoadLayout(FilePath("layout.cfg"));
    Frames(3);
    Near(PanelX("right_top"), rx, "right panel x as before saving");
    Near(PanelW("right_top"), rw, "right panel width as before saving");
    Near(PanelX("center_top"), cx, "centre panel x as before saving");
    Near(PanelY("center_bot"), by, "centre split as before saving", 0.05);
    ExpectLayout("round trip");

    // and the same file on a smaller window
    Fresh(1280, 800);
    Tabs4();
    GUI.LoadLayout(FilePath("layout.cfg"));
    Frames(3);
    RightPanel(6.0f + 190.0f + 8.0f + (1252.0f - 190.0f - 350.0f) + 8.0f, 350, "loaded on 1280x800");
    Near(PanelX("right_top") + PanelW("right_top"), 1274, "right edge at the padding");
    ExpectLayout("1280x800");

    // a file that cannot be opened leaves the layout alone
    const float keep = PanelX("right_top");
    GUI.LoadLayout(FilePath("no_such_file.cfg"));
    Frames(3);
    Near(PanelX("right_top"), keep, "missing file: layout unchanged");
}

static void G9() {
    g_tag = "G9 panels without a column / panels created twice";
    Fresh(1600, 950);
    Tabs4();
    GUI.CreatePanel("panel_3_top", {});           // the kind a session file with extra columns adds
    GUI.CreatePanel("panel_3_bot", { "t1" });
    Frames(3);
    Near(PanelW("panel_3_top"), 0, "a panel no column lays out is not drawn at the window corner");
    Near(PanelH("panel_3_top"), 0, "a panel no column lays out is not drawn at the window corner");
    Near(PanelW("panel_3_bot"), 0, "same for its bottom neighbour");
    SameTabs(Tabs("panel_3_bot"), { "t1" }, "its tabs are kept");
    ExpectLayout("with orphan panels");

    // Setup() creates the panels a second time after Init(); their tabs survive
    GUI.CreateTab("log2", "Log2", []() {});
    GUI.CreatePanel("left_bot", { "log2" });
    GUI.CreatePanel("left_bot", { "log2" });
    GUI.CreatePanel("left_bot", {});
    SameTabs(Tabs("left_bot"), { "log2" }, "a panel created again keeps its tabs");
    Check(Active("left_bot") == "log2", "a panel created again keeps its active tab");
    GUI.CreatePanel("right_top", { "t2", "t3" });
    SameTabs(Tabs("right_top"), { "t2", "t3" }, "a panel gets the tabs it is created with");
    Frames(3);
    Near(PanelW("left_bot"), 220, "left bottom panel still laid out");
    Near(PanelW("right_top"), 200, "right panel still laid out");
    ExpectLayout("end");
}

static int g_renders = 0;           // how often the imports tab's content was drawn
static std::string g_changedTab, g_changedPanel;

static void MakeTabs() {
    g_renders = 0;
    g_changedTab.clear();
    g_changedPanel.clear();
    GUI.CreateTab("disasm", "Disasm", []() {});
    GUI.CreateTab("imports", "Imports", []() { ++g_renders; });
    GUI.CreateTab("sections", "Sections", []() {});
    GUI.AddTabToPanel("center_top", "disasm");
    GUI.AddTabToPanel("left_top", "imports");
    GUI.AddTabToPanel("left_top", "sections");
    g_panelChanged = [](const std::string& tabId, const std::string& panelId) {
        g_changedTab = tabId;
        g_changedPanel = panelId;
    };
    SetPanelChanged(GUI, 0);
    Frames(3);
}

static void NoTabMoved(const char* what) {
    SameTabs(Tabs("left_top"), { "imports", "sections" }, what);
    SameTabs(Tabs("center_top"), { "disasm" }, what);
    SameTabs(Tabs("center_bot"), {}, what);
    SameTabs(Tabs("right_top"), {}, what);
    SameTabs(Tabs("right_bot"), {}, what);
    Check(GUI.GetFloats().empty(), std::string(what) + ": no float window", GUI.GetFloats().size(), 0);
    Check(Active("left_top") == "imports", std::string(what) + ": left active tab unchanged");
    Check(Active("center_top") == "disasm", std::string(what) + ": centre active tab unchanged");
}

static void G10() {
    {
        g_tag = "G10a x1: imports dragged next to disasm";
        Fresh(1600, 950);
        MakeTabs();
        const float xr = PanelX("right_top");
        DragTab("left_top", 0, 329.0f, 116.0f);      // onto the centre tab bar, right of disasm
        SameTabs(Tabs("center_top"), { "disasm", "imports" }, "imports docked next to disasm");
        SameTabs(Tabs("left_top"), { "sections" }, "and gone from the left panel");
        Check(GUI.GetTabPanel("imports") == "center_top", "imports now belongs to the centre panel");
        Check(!GUI.IsTabFloating("imports"), "imports did not become a float window");
        Check(GUI.GetFloats().empty(), "no float window", GUI.GetFloats().size(), 0);
        Check(!g_reportsPanelChange || (g_changedTab == "imports" && g_changedPanel == "center_top"), "the owner was told about the move");
        Check(Active("center_top") == "imports", "the dropped tab is the active one");
        const int drawn = g_renders;
        Frames(5);
        Check(g_renders > drawn, "the imports content still renders (nothing closed)");
        Near(PanelX("right_top"), xr, "a tab drag does not move a panel edge");
        FlexCentre();
        ExpectLayout("end");

        // the same panel: reordering
        // disasm dragged behind imports: the drop is an insertion gap counted in
        // the list BEFORE the tab is taken out (0 | 1 | 2), so 345 would be the
        // gap between the two tabs (= no change); 420 is the right half of imports
        DragTab("center_top", 0, 420.0f, 116.0f);
        SameTabs(Tabs("center_top"), { "imports", "disasm" }, "reordered inside the centre panel");
        Check(Active("center_top") == "disasm", "the dragged tab is active");
        Check(GUI.GetFloats().empty(), "still no float window", GUI.GetFloats().size(), 0);

        // pressing near a tab's edge and moving far in one frame still drags that tab
        g_tag = "G10a fast drag from the tab";
        // x = 60 is the left half of the only tab there (11 .. 131), so it goes in front
        DragTab("center_top", 1, 60.0f, 116.0f, 1); // disasm dropped on the left panel's tab bar
        SameTabs(Tabs("left_top"), { "disasm", "sections" }, "disasm dropped on the left panel, in front of sections");
        SameTabs(Tabs("center_top"), { "imports" }, "and gone from the centre");
        Check(GUI.GetTabPanel("disasm") == "left_top", "disasm now belongs to the left panel");
        Check(GUI.GetFloats().empty(), "still no float window", GUI.GetFloats().size(), 0);
    }
    {
        g_tag = "G10b no tab drag from a press that was not on a tab";
        const float loX = 6.0f + 220.0f + 8.0f + 50.0f + 8.0f;

        // the centre splitter grabbed in the tab-bar row and pulled past the
        // limit, straight over the left panel's tabs
        Fresh(1600, 950);
        MakeTabs();
        {
            const float press = PanelX("right_top") - 4.0f;
            Move(press, 116.0f);
            Press();
            for (int i = 1; i <= 20; i++) Move(press + (120.0f - press) * (float)i / 20.0f, 116.0f);
            Near(PanelX("right_top"), loX, "the splitter is at the left limit");
            Release();
            Near(PanelX("right_top"), loX, "released over the left panel's tabs: the edge stays");
            Move(800.0f, 300.0f);
            NoTabMoved("splitter drag over the tabs");
            FlexCentre();
            ExpectLayout("end of the splitter drag");
        }

        // pressed inside a tab's content, slid up over the tab bar, released there
        Fresh(1600, 950);
        MakeTabs();
        {
            const Rect r = TabRect("center_top", 0);
            Move((r.x0 + r.x1) * 0.5f, 400.0f);       // inside the centre panel's content
            Press();
            Move((r.x0 + r.x1) * 0.5f, 116.0f);
            Release();
            Move(800.0f, 300.0f);
            NoTabMoved("content press slid over the tab bar");
            Check(Active("center_top") == "disasm", "the centre active tab is still disasm");
        }

        // the left splitter grabbed in the tab-bar row and pulled over the left
        // panel's own tabs, released on their tab bar
        Fresh(1600, 950);
        MakeTabs();
        {
            Move(230.0f, 116.0f);
            Press();
            Move(60.0f, 116.0f);
            Near(PanelX("center_top"), 6.0f + 50.0f + 8.0f, "the left column is at its minimum", 1.0);
            Release();
            Move(800.0f, 300.0f);
            NoTabMoved("left splitter dragged over the tabs");
        }

        // a press in the content that crosses a tab bar and ends in the content
        Fresh(1600, 950);
        MakeTabs();
        {
            const Rect r = TabRect("left_top", 1);
            Move(800.0f, 400.0f);
            Press();
            Move((r.x0 + r.x1) * 0.5f, 116.0f);
            Move(900.0f, 500.0f);
            Release();
            Move(800.0f, 300.0f);
            NoTabMoved("press in the content, released in the content");
        }

        // a plain click on a tab selects it and starts nothing
        Fresh(1600, 950);
        MakeTabs();
        {
            const Rect r = TabRect("left_top", 1);
            Move((r.x0 + r.x1) * 0.5f, 116.0f);
            Press();
            Release();
            Move(800.0f, 300.0f);
            SameTabs(Tabs("left_top"), { "imports", "sections" }, "click on a tab: order unchanged");
            Check(Active("left_top") == "sections", "click on a tab: it becomes active");
            Check(GUI.GetFloats().empty(), "click on a tab: no float", GUI.GetFloats().size(), 0);
        }

        // a small move under the threshold is a click, not a drag
        Fresh(1600, 950);
        MakeTabs();
        {
            const Rect r = TabRect("left_top", 0);
            Move((r.x0 + r.x1) * 0.5f, 116.0f);
            Press();
            Move((r.x0 + r.x1) * 0.5f + 5.0f, 117.0f);
            Release();
            Move(800.0f, 300.0f);
            NoTabMoved("5 px move under the threshold");
            Check(Active("left_top") == "imports", "5 px move selects the pressed tab");
        }

        // click on a tab, release, press somewhere else and slide over tabs:
        // the earlier click must not arm a drag
        Fresh(1600, 950);
        MakeTabs();
        {
            const Rect r = TabRect("left_top", 0);
            Move((r.x0 + r.x1) * 0.5f, 116.0f);
            Press(); Release();
            Move(PanelX("right_top") - 4.0f, 300.0f);   // the centre splitter
            Press();
            Move(100.0f, 116.0f);                        // dragged past the limit, over the left panel's tabs
            Near(PanelX("right_top"), loX, "the splitter is at the left limit");
            Release();
            Move(800.0f, 300.0f);
            NoTabMoved("splitter drag after a tab click");
            Check(Active("left_top") == "imports", "left active tab still the one clicked before");
        }
    }
}

// v9 (x1): full column collapse. Pushing a side column's splitter past the
// minimum width collapses the column to zero; dragging the splitter back
// out (or double-clicking it) restores the remembered width.
// Click the collapse chevron in the middle of a vertical splitter.
static void ClickChev(float x, float y) {
    Move(x, y);
    Press();
    Release();
}

// v9 (x1): full column collapse. The chevron in the middle of a splitter
// collapses the side column to zero width; clicking it again (or dragging
// the splitter outward) restores the remembered width. A plain drag still
// stops at the minimum width (G1/G2 keep checking that).
static void G13() {
    g_tag = "G13 column collapse";
    Fresh(1600, 950);
    MakeTabs();
    const Layout& L = GUI.GetLayout();
    const float header = L.titleBarH + L.menuBarH + L.toolbarH;
    const float chevY = header + L.padding + (g_h - header - 2.0f * L.padding) * 0.5f;

    const float leftW0 = PanelW("left_top");
    Check(leftW0 > 100.0f, "left column starts with a real width", leftW0);

    // 1) the left|centre chevron collapses the left column
    ClickChev(PanelX("center_top") - 4.0f, chevY);
    Check(PanelW("left_top") == 0.0f, "chevron collapses the left column", PanelW("left_top"));
    Near(PanelX("center_top"), L.padding + L.splitterSize, "the centre column fills the freed space", 0.05);
    Check(PanelW("center_top") > 1000.0f, "centre grew");

    // 2) dragging the collapsed splitter outward restores the width
    const float restX0 = PanelX("center_top") - 4.0f;
    Move(restX0, 400.0f);
    Press();
    for (int i = 1; i <= 12; i++) Move(restX0 + Pixel(160.0f * (float)i / 12.0f), 400.0f);
    Release();
    Check(PanelW("left_top") > 100.0f, "dragging out restores the column", PanelW("left_top"));
    Check(PanelX("center_top") - (L.padding + L.splitterSize) > 100.0f, "centre gave the space back");

    // 3) the chevron collapses again and restores again
    ClickChev(PanelX("center_top") - 4.0f, chevY);
    Check(PanelW("left_top") == 0.0f, "second chevron click collapses again", PanelW("left_top"));
    ClickChev(PanelX("center_top") - 4.0f, chevY);
    Check(PanelW("left_top") > 100.0f, "third chevron click restores it", PanelW("left_top"));

    // 4) the right column: the centre|right chevron
    ClickChev(PanelX("center_top") + PanelW("center_top") + 4.0f, chevY);
    Check(PanelW("right_top") == 0.0f, "chevron collapses the right column", PanelW("right_top"));
    Check(PanelW("center_top") > 1000.0f, "centre took the right space too");
    ClickChev(PanelX("center_top") + PanelW("center_top") + 4.0f, chevY);
    Check(PanelW("right_top") > 100.0f, "chevron restores the right column", PanelW("right_top"));
    Frames(5);
}

static void G11() {    g_tag = "G11 float window: dock it next to disasm, close button";
    Fresh(1600, 950);
    MakeTabs();

    // dropping a tab on a panel's content (not its tab bar) floats it
    DragTab("left_top", 0, 800.0f, 500.0f);
    Check(GUI.IsTabFloating("imports"), "tab dropped on the content floats");
    SameTabs(Tabs("left_top"), { "sections" }, "and leaves the left panel");
    Check(!g_reportsPanelChange || (g_changedTab == "imports" && g_changedPanel.empty()), "the owner was told the tab has no panel now");
    if (GUI.GetFloats().size() == 1) {
        Near(GUI.GetFloats()[0].pos.x, 700.0, "float x = pointer - 100", 0.6);
        Near(GUI.GetFloats()[0].pos.y, 485.0, "float y = pointer - 15", 0.6);
    } else {
        Check(false, "one float window", GUI.GetFloats().size(), 1);
    }
    ExpectLayout("floating");

    // x1: the float's title bar dragged onto the centre tab bar, next to disasm
    if (GUI.GetFloats().size() == 1) {
        const float fx = GUI.GetFloats()[0].pos.x, fy = GUI.GetFloats()[0].pos.y, fw = GUI.GetFloats()[0].size.x;
        const int drawn = g_renders;
        g_changedTab.clear();
        Move(fx + fw * 0.5f, fy + 10.0f);
        Press();
        for (int i = 1; i <= 10; i++)
            Move(fx + fw * 0.5f + (329.0f - fx - fw * 0.5f) * (float)i / 10.0f, fy + 10.0f + (116.0f - fy - 10.0f) * (float)i / 10.0f);
        Release();
        Check(!GUI.IsTabFloating("imports"), "the float was docked, not closed");
        Check(GUI.GetFloats().empty(), "no float window left", GUI.GetFloats().size(), 0);
        SameTabs(Tabs("center_top"), { "disasm", "imports" }, "float docked next to disasm");
        Check(GUI.GetTabPanel("imports") == "center_top", "imports belongs to the centre panel again");
        Check(!g_reportsPanelChange || (g_changedTab == "imports" && g_changedPanel == "center_top"), "the owner was told about the dock");
        Frames(5);
        Check(g_renders > drawn, "the imports content renders in the panel again");
        FlexCentre();
        ExpectLayout("end");
    }

    // the [X] of a float returns the tab to a panel instead of closing it
    GUI.FloatTab("sections", ImVec2(200, 200));
    Frames(3);
    if (GUI.GetFloats().size() == 1 && GUI.IsTabFloating("sections")) {
        const float fx = GUI.GetFloats()[0].pos.x, fy = GUI.GetFloats()[0].pos.y, fw = GUI.GetFloats()[0].size.x;
        Move(fx + fw - 12.0f, fy + 10.0f);
        Press();
        Release();
        Frames(3);
        Check(!GUI.IsTabFloating("sections") && GUI.GetFloats().empty(), "float closed with [X]: no float left");
        Check(!GUI.GetTabPanel("sections").empty(), "the tab is in a panel", 0, 0);
        SameTabs(Tabs("center_bot"), { "sections" }, "the [X] put it in the first panel");
    } else {
        Check(false, "sections is floating", GUI.GetFloats().size(), 1);
    }
    ExpectLayout("end");
}

#ifdef WITH_G12
// ------------------------------------------------------------------------
// G12 replays the reported x1 flow with the real GUIManager: session restore,
// then a file is opened (tabs created BETWEEN frames, like the fixed app),
// then Imports is dragged next to Disasm, dragged back next to Sections and
// Sections is clicked. The manager's bookkeeping must follow every move.
#include "GUI_Manager.h"          // defines the GUIMgr macro (GUIManager::I())

static void G12CheckBook(const char* what) {
    for (auto& [id, tab] : GUIMgr.GetAllTabs()) {
        const std::string guiPanel = GUI.FindPanelContainingTab(id);
        if (GUI.IsTabFloating(id)) continue;
        Check(tab.panelId == guiPanel,
              std::string("manager and GUI agree where ") + id + " is (" + what + ")",
              0, 0);
        if (tab.panelId != guiPanel)
            std::printf("       (manager says %s, GUI says %s)\n", tab.panelId.c_str(), guiPanel.c_str());
    }
}

static void G12(bool interactFirst) {
    Fresh(1600, 950);
    InstMgr.Reset();

    // the wiring of main.cpp: bookkeeping follows tab moves, closes clean up
    GUI.OnTabClosed = [](const std::string& tabId) { GUIMgr.RemoveTab(tabId); };
    g_panelChanged = [](const std::string& tabId, const std::string& newPanelId) {
        if (DynamicTab* dt = GUIMgr.GetTab(tabId)) dt->panelId = newPanelId;
    };
    SetPanelChanged(GUI, 0);

    GUIMgr.InitDefaultLayout();
    for (int t = 0; t <= (int)DynamicTabType::Strings; t++)
        GUIMgr.RegisterTabRenderer((DynamicTabType)t, [t](InstanceInfo* inst) {
            (void)inst;
            ++g_renders;      // the renderers run under ASan: a bad state aborts here
        });

    GUI.CreateTab("log", "Log", []() {});
    GUI.CreatePanel("left_top", {});
    GUI.CreatePanel("left_bot", { "log" });
    GUI.CreatePanel("center_top", {});
    GUI.CreatePanel("center_bot", {});
    GUI.CreatePanel("right_top", {});
    GUI.CreatePanel("right_bot", {});

    // the session of the shipped Config.cfg: six tabs on their default panels
    std::map<std::string, std::string> ses;
    ses["columnCount"] = "3";
    ses["tabCount"] = "6";
    const char* ids[6] = { "imports_1", "sections_1", "disasm_1", "hexdump_1", "navdis_1", "navhex_1" };
    const int    typ[6] = { 0, 1, 2, 3, 5, 6 };
    const char*  pnl[6] = { "left_top", "left_top", "center_top", "center_bot", "right_top", "right_bot" };
    for (int i = 0; i < 6; i++) {
        ses["tab" + std::to_string(i) + "_id"] = ids[i];
        ses["tab" + std::to_string(i) + "_slotIndex"] = "1";
        ses["tab" + std::to_string(i) + "_type"] = std::to_string(typ[i]);
        ses["tab" + std::to_string(i) + "_panel"] = pnl[i];
    }
    GUIMgr.LoadSession(ses);
    WriteFile("layout.cfg", Cfg("zoom=1\n",
        "col_count=3\n" + Col(0, 220.0f, 0.65f) + Col(1, 768.0f, 0.6f) + Col(2, 200.0f, 0.5f, 0),
        "panel_left_top_tabs=imports_1,sections_1\npanel_left_top_active=sections_1\n"
        "panel_center_top_tabs=disasm_1\npanel_center_top_active=disasm_1\n"
        "panel_center_bot_tabs=hexdump_1\npanel_center_bot_active=hexdump_1\n"
        "panel_right_top_tabs=navdis_1\npanel_right_top_active=navdis_1\n"
        "panel_right_bot_tabs=navhex_1\npanel_right_bot_active=navhex_1\n"
        "panel_left_bot_tabs=log\npanel_left_bot_active=log\n"));
    GUI.LoadLayout(FilePath("layout.cfg"));
    Frames(3);
    SameTabs(Tabs("left_top"), { "imports_1", "sections_1" }, "session restore: left panel");
    SameTabs(Tabs("center_top"), { "disasm_1" }, "session restore: centre panel");
    SameTabs(Tabs("left_bot"), { "log" }, "session restore: log");
    G12CheckBook("after restore");

    // a file is opened: OnInstanceCreated -> AutoCreateTabsForInstance,
    // in the fixed app this runs after the frame, not inside it
    InstMgr.CreateFileInstance("target.exe");
    GUIMgr.CreateDefaultTabsForSlot(1);
    GUI.AddTabToPanel("left_bot", "log");
    Frames(interactFirst ? 20 : 2);
    SameTabs(Tabs("left_top"), { "imports_1", "sections_1" }, "file open: tabs unchanged, exactly once");
    SameTabs(Tabs("left_bot"), { "log" }, "file open: log not duplicated");
    SameTabs(Tabs("center_top"), { "disasm_1" }, "file open: centre unchanged");
    G12CheckBook("after file open");

    // imports is dragged next to disasm
    const float xr = PanelX("right_top");
    DragTab("left_top", 0, 420.0f, 116.0f);
    SameTabs(Tabs("center_top"), { "disasm_1", "imports_1" }, "imports docked next to disasm");
    SameTabs(Tabs("left_top"), { "sections_1" }, "and gone from the left panel");
    Check(GUI.GetTabPanel("imports_1") == "center_top", "imports belongs to the centre panel now");
    Frames(10);                    // renders run here; a bad state aborts under ASan
    G12CheckBook("after the dock");
    Near(PanelX("right_top"), xr, "the dock moved no panel edge");
    FlexCentre();
    ExpectLayout("after the dock");

    // back next to sections
    DragTab("center_top", 1, 60.0f, 116.0f);
    SameTabs(Tabs("left_top"), { "imports_1", "sections_1" }, "imports back next to sections");
    SameTabs(Tabs("center_top"), { "disasm_1" }, "disasm alone again");
    Check(GUI.GetTabPanel("imports_1") == "left_top", "imports belongs to the left panel again");
    Frames(10);
    G12CheckBook("after moving back");

    // click the sections tab, then the imports tab, then disasm
    for (const char* tab : { "sections_1", "imports_1", "sections_1", "disasm_1", "imports_1" }) {
        const std::string panel = GUI.GetTabPanel(tab);
        Strs lst = Tabs(panel.c_str());
        int idx = 0;
        for (int i = 0; i < (int)lst.size(); i++) if (lst[i] == tab) idx = i;
        const Rect r = TabRect(panel.c_str(), idx);
        Move((r.x0 + r.x1) * 0.5f, 116.0f);
        Press();
        Release();
        Check(Active(panel.c_str()) == tab, std::string("clicking ") + tab + " selects it");
        Frames(6);
    }
    G12CheckBook("after the clicks");
    ExpectLayout("end");

    // closing the tabs the way the context menu does keeps both sides consistent
    for (const char* id : ids) GUI.CloseTab(id);
    Frames(3);
    Check(GUIMgr.GetAllTabs().empty(), "all dynamic tabs closed", GUIMgr.GetAllTabs().size(), 0);
    for (const char* id : ids)
        Check(GUI.GetTabPanel(id).empty(), std::string(id) + " is gone from the GUI too", 0, 0);
    SameTabs(Tabs("left_top"), {}, "left panel empty after closing");
    SameTabs(Tabs("center_top"), {}, "centre panel empty after closing");
    G12CheckBook("after closing");
}

static void G12All() {
    g_tag = "G12 x1: drag right after opening the file";
    G12(false);
    g_tag = "G12 x1: interact first, then drag";
    G12(true);
}
#endif

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);                  // progress stays visible when redirected to a file
    g_dir = argc > 1 ? argv[1] : ".";
    std::printf("GUI splitter harness: Dear ImGui %s\n", ImGui::GetVersion());

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;                                 // same as the application
    io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
    unsigned char* px = nullptr; int tw = 0, th = 0, bpp = 0;
    io.Fonts->GetTexDataAsRGBA32(&px, &tw, &th, &bpp);

    g_tag = "startup";
    G0(1600, 950);
    G0(1598, 950);
    G0(1280, 800);
    G0(1920, 1080);
    G0(800, 600);
    G1(1600, 950, 220, 200);
    G1(1598, 950, 220, 200);
    G1(1280, 800, 640, 200);
    G1(1920, 1080, 220, 200);
    G1(1598, 950, 400, 300);
    G2();
    G3();
    G4();
    G5();
    G6();
    G7();
    G8();
    G9();
    G10();
    G11();
#ifdef WITH_G12
    G12All();
#endif
    G13();

    GUI.Shutdown();
    ImGui::DestroyContext();

    g_tag = "end";
    Check(g_win32Calls == 0, "the application called a Win32 window function", g_win32Calls, 0);
    if (g_win32Calls) std::printf("  (last: %s)\n", g_win32Last.c_str());

    std::printf("GUI HARNESS: %d frames, %d checks, %d failed\n", g_frames, g_checks, g_failed);
    std::printf(g_failed == 0 ? "GUI HARNESS PASSED\n" : "GUI HARNESS FAILED\n");
    return g_failed == 0 ? 0 : 1;
}
