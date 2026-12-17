// Native regression test for PanelLayout.h, the column / splitter arithmetic
// behind the docking area. It mirrors exactly how GUISkills drives the header:
//   layout : PanelLayout::Effective / SplitterX   (CalculatePanelPositions, RenderSplitters)
//   drag   : on click only the mouse position is recorded; while the button is
//            held each frame hands DragSplitter the mouse movement since the
//            previous frame (RenderVSplitter -> ApplyColumnDrag)
// Build & run: scripts/test_panel_layout.sh

#include "../PanelLayout.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <random>
#include <string>
#include <vector>

using namespace PanelLayout;

static int g_checks = 0;
static int g_failed = 0;
static std::string g_failLog;

static void Check(bool ok, const std::string& what) {
    g_checks++;
    if (!ok) {
        g_failed++;
        g_failLog += "  FAIL: " + what + "\n";
    }
}

static void CheckNear(float a, float b, const std::string& what, float tol = 0.05f) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), " [got %.3f, expected %.3f]", (double)a, (double)b);
    Check(std::fabs(a - b) <= tol, what + buf);
}

// The app's layout constants.
static Params DefaultParams(float winW) {
    Params p;
    p.winW = winW;
    p.pad = 6.0f;
    p.splitter = 8.0f;
    p.minW = 50.0f;
    return p;
}

struct Sim {
    std::vector<float> w;
    Params p;

    Sim(std::initializer_list<float> widths, float winW) : w(widths), p(DefaultParams(winW)) {}

    int N() const { return (int)w.size(); }
    float Eff(int i) const { return Effective(w.data(), N(), i, p); }
    float X(int i) const {
        float x = p.pad;
        for (int j = 0; j < i; j++) x += Eff(j) + p.splitter;
        return x;
    }
    float Right(int i) const { return X(i) + Eff(i); }
    float B(int i) const { return SplitterX(w.data(), N(), i, p); } // splitter i (0 .. n-2), as on screen
    float UsedW() const {
        float s = p.pad * 2.0f + p.splitter * (float)(N() - 1);
        for (int i = 0; i < N(); i++) s += Eff(i);
        return s;
    }
    int Flex() const { return FlexCount(w.data(), N()); }

    // One frame of RenderVSplitter while the button is held: the drag gets the
    // mouse movement since the previous frame.
    float m_lastMouse = 0.0f;
    void Move(int i, float mouse) {
        DragSplitter(w.data(), N(), i, mouse - m_lastMouse, p);
        m_lastMouse = mouse;
    }

    // Click inside the grab zone of splitter i. The click frame only records
    // where the mouse is; it applies no movement at all.
    void Click(int i, float grab = 3.0f) {
        m_lastMouse = B(i) + grab;
    }

    // Click, then move the mouse by totalDx in `steps` frames.
    void Drag(int i, float totalDx, int steps, float grab = 3.0f) {
        Click(i, grab);
        float mouse = B(i) + grab;
        float step = totalDx / (float)steps;
        for (int s = 0; s < steps; s++) {
            mouse += step;
            Move(i, mouse);
        }
    }
};

// On-screen width and boundary for an arbitrary width array.
static float EffOf(const std::vector<float>& wv, int i, const Params& p) {
    return Effective(wv.data(), (int)wv.size(), i, p);
}

// Boundary without the minW floor. An overflowing layout has its flex columns
// pinned at minW, so on screen such a layout only shows the part of a drag that
// is not swallowed by the invisible overflow; BFree is what the drag really
// did to the column widths.
static float BFreeOf(const std::vector<float>& wv, int i, const Params& p) {
    const int n = (int)wv.size();
    const int k = FlexCount(wv.data(), n);
    float fixed = 0.0f;
    for (int j = 0; j < n; j++)
        if (wv[j] >= 0.0f) fixed += wv[j];
    const float fw = (k > 0) ? (ContentW(p, n) - fixed) / (float)k : 0.0f;
    float x = p.pad + p.splitter * (float)i;
    for (int j = 0; j <= i; j++) x += (wv[j] < 0.0f ? fw : wv[j]);
    return x;
}

// How far boundary i may move, derived from first principles: which of the
// two neighbours changes width and what each of them is allowed to do. Expects
// the state after any pinning (see PinOthers).
static void LimitsOf(const std::vector<float>& wv, int i, const Params& p, float& lo, float& hi) {
    const float minW = p.minW;
    const float a = wv[i], b = wv[i + 1];
    if (a < 0.0f && b < 0.0f) {
        // the right neighbour gets pinned at fw, only the left one stays flex
        float fw = FlexWidth(wv.data(), (int)wv.size(), p);
        lo = -std::max(0.0f, fw - minW);
        hi = fw - minW;
    }
    else if (a >= 0.0f && b >= 0.0f) {
        lo = minW - a;
        hi = b - minW;
    }
    else if (a < 0.0f) {
        lo = -FlexSlack(wv.data(), (int)wv.size(), p);
        hi = b - minW;
    }
    else {
        lo = minW - a;
        hi = FlexSlack(wv.data(), (int)wv.size(), p);
    }
    if (lo > hi) { lo = 0.0f; hi = 0.0f; }   // degenerate: the splitter does not move
}

// The rule the app applies when a drag starts: every flex column except the
// one next to the splitter is pinned at its on-screen width.
static std::vector<float> PinOthers(const std::vector<float>& wv, int i, const Params& p) {
    std::vector<float> ow = wv;
    const bool aFlex = wv[i] < 0.0f, bFlex = wv[i + 1] < 0.0f;
    if (aFlex || bFlex) {
        const int keep = aFlex ? i : i + 1;
        for (int j = 0; j < (int)ow.size(); j++)
            if (ow[j] < 0.0f && j != keep) ow[j] = EffOf(wv, j, p);
    }
    return ow;
}

static bool InvariantsHold(const Sim& s, const std::string& tag) {
    bool ok = true;
    for (int i = 0; i < s.N(); i++) {
        if (!std::isfinite(s.w[i])) {
            Check(false, tag + " column " + std::to_string(i) + " width is not finite");
            ok = false;
        }
        if (s.Eff(i) < s.p.minW - 1e-3f) {
            Check(false, tag + " column " + std::to_string(i) + " narrower than minW: " + std::to_string(s.Eff(i)));
            ok = false;
        }
    }
    // Every grab zone is the gap between its two panels: it starts at the right
    // edge of column i and ends where column i+1 starts.
    for (int i = 0; i + 1 < s.N(); i++) {
        if (std::fabs(s.B(i) - s.Right(i)) > 0.05f || std::fabs(s.B(i) + s.p.splitter - s.X(i + 1)) > 0.05f) {
            Check(false, tag + " grab zone of splitter " + std::to_string(i) + " is not the gap between the panels [got "
                  + std::to_string(s.B(i)) + ", expected " + std::to_string(s.Right(i)) + "]");
            ok = false;
        }
    }
    return ok;
}

// ---------------------------------------------------------------------------
// 0. Where the splitters are on screen: the gap between the neighbouring panels
// ---------------------------------------------------------------------------
static void TestGrabZones() {
    for (int n : { 3, 4, 10 }) {
        Sim s({ 220.0f, -1.0f, 200.0f }, 1598.0f);
        while (s.N() < n) s.w.push_back(200.0f);
        for (int i = 0; i + 1 < n; i++) {
            // the panel positions come from CalculatePanelPositions' loop: x += width + splitter
            float x = s.p.pad;
            for (int j = 0; j <= i; j++) x += s.Eff(j) + s.p.splitter;
            CheckNear(s.B(i), x - s.p.splitter, "S0 zone starts at the right edge of column " + std::to_string(i) + " of " + std::to_string(n));
            CheckNear(s.B(i) + s.p.splitter, x, "S0 zone ends where the next panel starts (splitter " + std::to_string(i) + ", " + std::to_string(n) + " columns)");
        }
        InvariantsHold(s, "S0");
    }
    {
        Sim s({ 220.0f, -1.0f, 200.0f }, 1598.0f);
        CheckNear(s.B(0), 226.0f, "S0 left|centre zone at 226..234");
        CheckNear(s.B(1), 1384.0f, "S0 centre|right zone at 1384..1392");
    }
    std::printf("  S0  1598px window: left|centre grab zone 226..234, centre|right 1384..1392\n");
}

// ---------------------------------------------------------------------------
// 1. The reported case: right panel of the default layout, 1598px wide window
// ---------------------------------------------------------------------------
static void TestRightPanel() {
    const float rightEdge = 1598.0f - 6.0f;   // window width minus the right padding

    {   // touching it and dragging both ways
        Sim s({ 220.0f, -1.0f, 200.0f }, 1598.0f);
        CheckNear(s.Eff(1), 1150.0f, "S1 initial centre width");
        CheckNear(s.X(2), 1392.0f, "S1 initial right panel x");
        CheckNear(s.B(1), 1384.0f, "S1 initial centre|right boundary");

        // Touching the splitter (mouse down, no move) must change nothing at all.
        s.Click(1);
        Check(s.w[1] < 0.0f, "S1 centre column must stay flex after a touch");
        CheckNear(s.Eff(1), 1150.0f, "S1 centre width unchanged by the click frame");
        CheckNear(s.Eff(2), 200.0f, "S1 right width unchanged by the click frame");

        // The first pixel of movement moves the boundary by exactly one pixel.
        s.Drag(1, 1.0f, 1);
        CheckNear(s.B(1), 1385.0f, "S1 boundary after a 1px drag");
        CheckNear(s.Eff(2), 199.0f, "S1 right width after a 1px drag");
        CheckNear(s.Eff(1), 1151.0f, "S1 centre width after a 1px drag");

        // Grow the right panel by dragging its left edge 60px to the left.
        s.Drag(1, -60.0f, 12);
        CheckNear(s.Eff(2), 259.0f, "S1 right width after dragging left 60px");
        CheckNear(s.Eff(1), 1091.0f, "S1 centre width after dragging left 60px");
        CheckNear(s.B(1), 1325.0f, "S1 boundary after dragging left 60px");
        CheckNear(s.Right(2), rightEdge, "S1 right panel still glued to the window's right edge");

        // Shrink it again: dragging right must work right after dragging left.
        s.Drag(1, 150.0f, 30);
        CheckNear(s.Eff(2), 109.0f, "S1 right width after dragging right 150px");
        CheckNear(s.B(1), 1475.0f, "S1 boundary after dragging right 150px");
        CheckNear(s.Right(2), rightEdge, "S1 right panel glued to the right edge after both drags");
        Check(s.w[1] < 0.0f, "S1 centre column was never turned into a fixed column");
        InvariantsHold(s, "S1");
    }
    {   // the limits, and that both directions still work after hitting one
        Sim s({ 220.0f, -1.0f, 200.0f }, 1598.0f);
        s.Drag(1, -3000.0f, 60);
        CheckNear(s.Eff(2), 1300.0f, "S1 right width at the upper limit (centre = minW)");
        CheckNear(s.Eff(1), 50.0f, "S1 centre width at the lower limit");
        CheckNear(s.B(1), 284.0f, "S1 boundary at the upper limit");
        s.Drag(1, 10.0f, 2);
        CheckNear(s.Eff(2), 1290.0f, "S1 dragging right right after the upper limit");
        s.Drag(1, 3000.0f, 60);
        CheckNear(s.Eff(2), 50.0f, "S1 right width at the minimum");
        CheckNear(s.B(1), 1534.0f, "S1 boundary at the minimum");
        s.Drag(1, -25.0f, 5);
        CheckNear(s.Eff(2), 75.0f, "S1 dragging left right after the minimum");
        CheckNear(s.Right(2), rightEdge, "S1 right panel glued to the right edge after all drags");
        InvariantsHold(s, "S1 limits");
    }
    {   // the left splitter resizes the left column only; the right panel is untouched
        Sim s({ 220.0f, -1.0f, 200.0f }, 1598.0f);
        const float rightX = s.X(2);
        s.Drag(0, 100.0f, 20);
        CheckNear(s.Eff(0), 320.0f, "S1 left width after dragging its edge right 100px");
        CheckNear(s.X(0), s.p.pad, "S1 left panel glued to the window's left edge");
        CheckNear(s.Eff(1), 1050.0f, "S1 centre absorbs the left panel's growth");
        CheckNear(s.X(2), rightX, "S1 right panel did not move");
        CheckNear(s.Eff(2), 200.0f, "S1 right panel width did not change");
        s.Drag(0, 5000.0f, 50);
        CheckNear(s.Eff(0), 1320.0f, "S1 left width at its upper limit (centre = minW)");
        CheckNear(s.Eff(1), 50.0f, "S1 centre at minW behind a wide left panel");
        s.Drag(0, -5000.0f, 50);
        CheckNear(s.Eff(0), 50.0f, "S1 left width at the minimum");
        CheckNear(s.Eff(1), 1320.0f, "S1 centre takes the room of a narrow left panel");
        InvariantsHold(s, "S1 left splitter");
    }
    std::printf("  S1  window 1598: centre 1150, right panel 1392..1592; "
                "drag -60px -> right 259 (centre 1091); +150px -> right 109 (centre 1241); "
                "limits: right in [50, 1300], centre >= 50\n");
}

// ---------------------------------------------------------------------------
// 2. Resizing the window: the centre takes the difference
// ---------------------------------------------------------------------------
static void TestWindowResize() {
    const float widths[] = { 1280.0f, 1600.0f, 1920.0f, 2560.0f, 1024.0f };
    for (float winW : widths) {
        Sim s({ 220.0f, -1.0f, 400.0f }, winW);
        char tag[64];
        std::snprintf(tag, sizeof(tag), "S2 @%.0f", (double)winW);
        CheckNear(s.Right(2), winW - s.p.pad, std::string(tag) + " right panel glued to the right edge");
        CheckNear(s.Eff(2), 400.0f, std::string(tag) + " right panel keeps its width");
        CheckNear(s.Eff(1), winW - 28.0f - 620.0f, std::string(tag) + " centre takes the rest");
        Check(s.UsedW() <= winW + 0.05f, std::string(tag) + " layout does not overflow");
    }
    std::printf("  S2  1280/1600/1920/2560/1024: centre = window - 28 - 620, right panel stays 400 at the right edge\n");
}

// ---------------------------------------------------------------------------
// 3. Four columns (after "+ Column"): every splitter follows the mouse
// ---------------------------------------------------------------------------
static void TestFourColumns() {
    const float rightEdge = 1600.0f - 6.0f;   // 1594
    {   // left | centre(flex) | right | custom : centre = 1600 - 12 - 24 - 620 = 944
        Sim s({ 220.0f, -1.0f, 200.0f, 200.0f }, 1600.0f);
        CheckNear(s.Eff(1), 944.0f, "S3 centre width with 4 columns");

        // right | custom: both fixed, width changes hands
        const float cx = s.X(1), cwid = s.Eff(1), b2 = s.B(2);
        s.Drag(2, -100.0f, 20);
        CheckNear(s.B(2), b2 - 100.0f, "S3 boundary moved with the mouse");
        CheckNear(s.Eff(2), 100.0f, "S3 right width after dragging right|custom left 100px");
        CheckNear(s.Eff(3), 300.0f, "S3 custom width after dragging right|custom left 100px");
        CheckNear(s.X(1), cx, "S3 centre column did not move");
        CheckNear(s.Eff(1), cwid, "S3 centre width unchanged by a fixed|fixed drag");
        CheckNear(s.Right(3), rightEdge, "S3 last column still ends at the right edge");
        s.Drag(2, 500.0f, 10);
        CheckNear(s.B(2), b2 - 100.0f + 250.0f, "S3 boundary moved back as far as the minimum allows");
        CheckNear(s.Eff(2), 350.0f, "S3 right width at the limit (custom = minW)");
        CheckNear(s.Eff(3), 50.0f, "S3 custom width after the limit");
        s.Drag(2, -250.0f, 10);
        CheckNear(s.Eff(2), 100.0f, "S3 right width after dragging back left");
        CheckNear(s.Eff(3), 300.0f, "S3 custom width after dragging back left");
        InvariantsHold(s, "S3 fixed|fixed");

        // centre | right: flex on the left, the right column is resized
        const float customW = s.Eff(3), b1 = s.B(1);
        s.Drag(1, -232.0f, 20);
        CheckNear(s.B(1), b1 - 232.0f, "S3 centre|right boundary moved with the mouse");
        CheckNear(s.Eff(2), 332.0f, "S3 right width after dragging centre|right left 232px");
        CheckNear(s.Eff(3), customW, "S3 custom width untouched by the centre|right drag");
        CheckNear(s.Eff(1), 712.0f, "S3 centre gives the room");
        Check(s.w[1] < 0.0f, "S3 centre column stays flex");
        CheckNear(s.Right(3), rightEdge, "S3 last column ends at the right edge after all drags");
        InvariantsHold(s, "S3 flex|fixed");
    }
    {   // flex column in third position: the splitter on its left resizes the column before it
        Sim s({ 220.0f, 200.0f, -1.0f, 200.0f }, 1600.0f);
        const float x0 = s.X(0), w0 = s.Eff(0), x3 = s.X(3);
        s.Drag(1, 100.0f, 20);
        CheckNear(s.Eff(1), 300.0f, "S3 second column widened by dragging its right edge");
        CheckNear(s.Eff(0), w0, "S3 first column untouched");
        CheckNear(s.X(0), x0, "S3 first column did not move");
        CheckNear(s.Eff(2), 844.0f, "S3 flex column absorbs the growth");
        CheckNear(s.X(3), x3, "S3 last column did not move");
        s.Drag(2, -100.0f, 20);
        CheckNear(s.Eff(3), 300.0f, "S3 last column widened by dragging its left edge");
        CheckNear(s.Right(3), rightEdge, "S3 last column glued to the right edge");
        InvariantsHold(s, "S3 flex in third position");
    }
    std::printf("  S3  4 columns: centre 944; right|custom 200/200 -> 100/300, limit 350/50; centre|right -> right 332 (centre 712)\n");
}

// ---------------------------------------------------------------------------
// 4. Stale layout.cfg files: no flex column, tiny centre, oversize widths
// ---------------------------------------------------------------------------
static void TestStaleLayouts() {
    {
        // What the broken build saved: the centre collapsed to minW and pinned.
        Sim s({ 220.0f, 50.0f, 200.0f }, 1598.0f);
        Check(s.UsedW() < s.p.winW - 500.0f, "S4 broken layout really leaves a gap");
        Sanitize(s.w.data(), s.N(), s.p);
        EnsureFlex(s.w.data(), s.N());
        CheckNear(s.Eff(1), 1150.0f, "S4 repaired centre width");
        CheckNear(s.X(2), 1392.0f, "S4 repaired right panel x");
        CheckNear(s.Right(2), 1592.0f, "S4 repaired right panel ends at the window edge");
        // and it is draggable straight away
        s.Drag(1, -100.0f, 20);
        CheckNear(s.Eff(2), 300.0f, "S4 right panel draggable after the repair");
        Check(s.w[1] < 0.0f, "S4 centre stays flex after dragging");
    }
    {
        // layout.cfg shipped with the source: 640 / 768 / 200, nothing flex.
        Sim s({ 640.0f, 768.0f, 200.0f }, 1600.0f);
        Check(s.UsedW() > s.p.winW, "S4 shipped layout overflows a 1600px window");
        Sanitize(s.w.data(), s.N(), s.p);
        EnsureFlex(s.w.data(), s.N());
        for (float winW : { 1280.0f, 1600.0f, 1920.0f }) {
            s.p.winW = winW;
            char tag[64];
            std::snprintf(tag, sizeof(tag), "S4 shipped @%.0f", (double)winW);
            CheckNear(s.Eff(0), 640.0f, std::string(tag) + " left width kept");
            CheckNear(s.Eff(2), 200.0f, std::string(tag) + " right width kept");
            CheckNear(s.Eff(1), winW - 28.0f - 840.0f, std::string(tag) + " centre fills the rest");
            Check(s.UsedW() <= winW + 0.05f, std::string(tag) + " no overflow any more");
        }
    }
    {
        // EnsureFlex / Sanitize on healthy and on garbage widths
        Sim s({ 220.0f, -1.0f, 200.0f }, 1600.0f);
        EnsureFlex(s.w.data(), s.N());
        CheckNear(s.Eff(1), 1152.0f, "S4 healthy layout untouched");
        float bad[3] = { std::nanf(""), 10.0f, 400.0f };
        Sanitize(bad, 3, DefaultParams(1600.0f));
        EnsureFlex(bad, 3);
        Check(bad[0] < 0.0f && bad[2] == 400.0f, "S4 NaN becomes flex, other widths kept");
        CheckNear(bad[1], 50.0f, "S4 a too narrow column is raised to minW");
        Check(FlexCount(bad, 3) == 1, "S4 one flex column is enough");
    }
    std::printf("  S4  [220,50,200] -> centre 1150, right 1392..1592; shipped [640,768,200] -> centre 412/732/1052 at 1280/1600/1920\n");
}

// ---------------------------------------------------------------------------
// 5. Saved for a bigger window than it is opened on
// ---------------------------------------------------------------------------
static void TestFitToWindow() {
    {
        Sim s({ 220.0f, -1.0f, 1500.0f }, 1600.0f);
        Check(s.UsedW() > s.p.winW, "S5 oversize layout overflows before the fit");
        FitToWindow(s.w.data(), s.N(), s.p);
        CheckNear(s.Eff(0), 220.0f, "S5 small left column left alone");
        CheckNear(s.Eff(2), 1302.0f, "S5 widest column shrunk to fit");
        CheckNear(s.Eff(1), 50.0f, "S5 centre keeps its minimum");
        Check(s.UsedW() <= s.p.winW + 0.05f, "S5 fits after the fit");
        // still fully usable afterwards
        s.Drag(1, 200.0f, 20);
        CheckNear(s.Eff(2), 1102.0f, "S5 right panel shrinkable after the fit");
        s.Drag(1, -100.0f, 10);
        CheckNear(s.Eff(2), 1202.0f, "S5 right panel growable after the fit");
    }
    {
        Sim s({ 600.0f, -1.0f, 600.0f }, 1000.0f);
        FitToWindow(s.w.data(), s.N(), s.p);
        CheckNear(s.Eff(0), 461.0f, "S5 two equally wide columns levelled (left)");
        CheckNear(s.Eff(2), 461.0f, "S5 two equally wide columns levelled (right)");
        CheckNear(s.Eff(1), 50.0f, "S5 centre keeps its minimum after levelling");
        Check(s.UsedW() <= s.p.winW + 0.05f, "S5 fits after levelling");
    }
    {
        Sim s({ 220.0f, -1.0f, 200.0f }, 1600.0f);
        FitToWindow(s.w.data(), s.N(), s.p);
        CheckNear(s.Eff(1), 1152.0f, "S5 a fitting layout is not touched");
    }
    {
        // ten columns: the window cannot hold them at 200 each
        Sim s({ 220.0f, -1.0f, 200.0f, 200.0f, 200.0f, 200.0f, 200.0f, 200.0f, 200.0f, 200.0f }, 1920.0f);
        Check(s.UsedW() > s.p.winW, "S5 ten columns overflow before the fit");
        FitToWindow(s.w.data(), s.N(), s.p);
        Check(s.UsedW() <= s.p.winW + 0.05f, "S5 ten columns fit after the fit");
        CheckNear(s.Eff(1), 50.0f, "S5 centre keeps its minimum with ten columns");
        InvariantsHold(s, "S5 ten columns");
    }
    std::printf("  S5  [220,flex,1500]@1600 -> right 1302; [600,flex,600]@1000 -> 461/461; 10 columns@1920 fit\n");
}

// ---------------------------------------------------------------------------
// 6. Two flex neighbours
// ---------------------------------------------------------------------------
static void TestTwoFlex() {
    Sim s({ -1.0f, -1.0f, 200.0f }, 1598.0f);
    CheckNear(s.Eff(0), 685.0f, "S6 flex columns share the room (left)");
    CheckNear(s.Eff(1), 685.0f, "S6 flex columns share the room (centre)");
    CheckNear(s.B(0), 691.0f, "S6 boundary before the drag");
    s.Drag(0, -100.0f, 20);
    CheckNear(s.B(0), 591.0f, "S6 boundary moved with the mouse");
    Check(s.Flex() == 1, "S6 one flex column is left after pinning the right neighbour");
    InvariantsHold(s, "S6");

    {   // several flex columns, none of them next to the pair except one
        Sim t({ -1.0f, 300.0f, -1.0f, 200.0f }, 1598.0f);
        Check(t.Flex() == 2, "S6 two flex columns before the drag");
        CheckNear(t.Eff(0), 531.0f, "S6 shared flex width before the drag");   // (1598 - 12 - 24 - 500) / 2
        const float b1 = t.B(1), x0 = t.X(0);
        t.Drag(1, -100.0f, 20);                       // splitter between 300 and the flex column
        CheckNear(t.B(1), b1 - 100.0f, "S6 boundary followed the mouse exactly");
        CheckNear(t.Eff(1), 200.0f, "S6 the fixed column before the splitter shrank by the mouse distance");
        Check(t.Flex() == 1, "S6 the other flex column was pinned");
        CheckNear(t.w[0], 531.0f, "S6 pinned at its on-screen width");
        CheckNear(t.X(0), x0, "S6 pinning did not move anything on screen");
        InvariantsHold(t, "S6 pinned");
    }
}

// ---------------------------------------------------------------------------
// 7. A layout that does not fit its window any more (window made smaller):
//    the flex column is pinned at minW and the overflow has to go first
// ---------------------------------------------------------------------------
static void TestOverflow() {
    // 220 + 1500 fixed leave -148 for the centre: it is shown at 50 and the
    // right panel runs 198px past the window edge.
    Sim s({ 220.0f, -1.0f, 1500.0f }, 1600.0f);
    Check(s.UsedW() > s.p.winW + 150.0f, "S7 layout overflows before the drag");
    const float b0 = s.B(1);
    s.Drag(1, 100.0f, 20);
    CheckNear(s.w[2], 1400.0f, "S7 the stored width follows the drag");
    Check(s.UsedW() < 1698.05f, "S7 the overflow shrinks with it");
    CheckNear(s.B(1), b0, "S7 boundary still pinned while the overflow is not gone");
    s.Drag(1, 200.0f, 20);
    CheckNear(s.w[2], 1200.0f, "S7 stored width keeps following the drag");
    Check(s.UsedW() <= s.p.winW + 0.05f, "S7 overflow gone");
    CheckNear(s.B(1), b0 + 102.0f, "S7 boundary moved by the part of the drag beyond the overflow");
    s.Drag(1, 100.0f, 10);
    CheckNear(s.w[2], 1100.0f, "S7 follows the mouse again");
    CheckNear(s.B(1), b0 + 202.0f, "S7 boundary follows the mouse once the layout fits");
    InvariantsHold(s, "S7");
    std::printf("  S7  overflowing layout: the drag is applied to the width, the visible boundary follows once it fits\n");
}

// ---------------------------------------------------------------------------
// 8. Randomised drags against an independent limit oracle
// ---------------------------------------------------------------------------
static void TestFuzz() {
    std::mt19937 rng(20261213u);
    int drags = 0, clamped = 0, widthsTouched = 0;

    for (int round = 0; round < 400; round++) {
        std::uniform_int_distribution<int> nDist(3, 10);
        const int n = nDist(rng);
        Sim s({ 220.0f, -1.0f, 200.0f }, 1600.0f);   // only for its params; the widths are replaced
        s.w.clear();
        std::uniform_real_distribution<float> wDist(50.0f, 900.0f);
        std::uniform_real_distribution<float> winDist(800.0f, 3000.0f);
        for (int i = 0; i < n; i++) s.w.push_back((rng() % 5 == 0) ? -1.0f : wDist(rng));
        EnsureFlex(s.w.data(), n);
        s.p.winW = winDist(rng);
        const bool fitsAtStart = s.UsedW() <= s.p.winW + 0.05f;
        widthsTouched += n;

        std::uniform_int_distribution<int> spDist(0, n - 2);
        std::uniform_real_distribution<float> dxDist(-300.0f, 300.0f);
        for (int step = 0; step < 60; step++) {
            const int i = spDist(rng);
            const float dx = (rng() % 4 == 0) ? 0.0f : dxDist(rng);
            const float freeBefore = BFreeOf(s.w, i, s.p);
            const float visibleBefore = s.B(i);
            const float usedBefore = s.UsedW();
            const int flexBefore = s.Flex();
            const bool flexAdjacent = (s.w[i] < 0.0f || s.w[i + 1] < 0.0f);
            const int flexAfter = flexAdjacent ? 1 : flexBefore;
            const float leftW = s.Eff(i), rightW = s.Eff(i + 1);
            const bool fitsBefore = usedBefore <= s.p.winW + 0.05f;
            const std::vector<float> widthsBefore = s.w;

            // Oracle state: the layout as it is once the drag has pinned every
            // flex column except the one next to the splitter.
            const std::vector<float> ow = PinOthers(widthsBefore, i, s.p);
            const float before = BFreeOf(ow, i, s.p);
            float lo, hi;
            LimitsOf(ow, i, s.p, lo, hi);

            DragSplitter(s.w.data(), n, i, dx, s.p);
            drags++;

            if (dx == 0.0f) {
                Check(std::fabs(BFreeOf(s.w, i, s.p) - freeBefore) <= 1e-4f && s.Flex() == flexBefore && s.Eff(i) == leftW && s.Eff(i + 1) == rightW,
                      "Fuzz: a zero drag changes nothing");
                continue;
            }

            // Oracle: the boundary does exactly clamp(dx, limits), nothing more.
            const float expected = std::min(std::max(dx, lo), hi);
            if (std::fabs(dx - expected) > 1e-3f) clamped++;
            char state[420];
            std::snprintf(state, sizeof(state),
                          " | n=%d win=%.0f splitter=%d dx=%.2f limits=[%.2f, %.2f] before=%.1f after=%.1f widths:",
                          n, (double)s.p.winW, i, (double)dx, (double)lo, (double)hi, (double)before, (double)BFreeOf(s.w, i, s.p));
            for (int j = 0; j < n && std::strlen(state) < 340; j++)
                std::snprintf(state + std::strlen(state), sizeof(state) - std::strlen(state), " %.0f", (double)s.w[j]);
            CheckNear(BFreeOf(s.w, i, s.p) - before, expected, "Fuzz: boundary did not follow the mouse" + std::string(state));

            // In a layout that fits on screen the visible boundary is the real one.
            if (fitsBefore) {
                CheckNear(s.B(i) - visibleBefore, expected, "Fuzz: visible boundary did not follow the mouse");
            }

            InvariantsHold(s, "Fuzz");
            Check(s.Flex() == flexAfter, "Fuzz: only the flex column next to the splitter stays flex");
            Check(s.UsedW() <= usedBefore + 0.05f, "Fuzz: a drag never uses more width than before");
            if (fitsAtStart) Check(s.UsedW() <= s.p.winW + 0.05f, "Fuzz: a layout that fitted still fits");
            for (int j = 0; j < n; j++) {
                // columns away from the splitter may only be pinned, never resized
                if (j == i || j == i + 1) continue;
                const bool pinnedAway = (widthsBefore[j] < 0.0f && flexAdjacent && s.w[j] >= 0.0f);
                if (pinnedAway) continue;
                CheckNear(s.w[j], widthsBefore[j], "Fuzz: a column away from the splitter changed width", 0.01f);
            }
        }
    }
    std::printf("  Fuzz  %d drags on %d random column layouts, %d hit a limit; boundary always = clamp(mouse, limits)\n",
                drags, widthsTouched, clamped);
}

int main() {
    std::printf("PanelLayout regression test\n");
    TestGrabZones();
    TestRightPanel();
    TestWindowResize();
    TestFourColumns();
    TestStaleLayouts();
    TestFitToWindow();
    TestTwoFlex();
    TestOverflow();
    TestFuzz();

    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    if (g_failed) {
        std::printf("%s", g_failLog.c_str());
        return 1;
    }
    std::printf("ALL PASSED\n");
    return 0;
}
