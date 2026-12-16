#pragma once

// PanelLayout.h - column layout arithmetic of the docking area.
//
// Kept free of ImGui / Win32 so the native regression test
// (tests/panel_layout_test.cpp) runs the very same code the app uses.
//
// Model: columns are laid out left to right between the outer padding with
// one splitter between neighbours. A column with width < 0 is "flex": every
// flex column takes the space the fixed columns leave over and never gets
// narrower than Params::minW. A layout always keeps a flex column, so it fills
// the window at any size and the last column ends at the right edge.
//
// Dragging a splitter moves the boundary under the mouse by exactly the mouse
// distance while both neighbours stay >= minW:
//   fixed | fixed : width changes hands between the two neighbours
//   flex  | fixed : the fixed (right) column is resized, the flex one absorbs
//   fixed | flex  : the fixed (left) column is resized, the flex one absorbs
// A drag never turns the flex column next to the splitter into a fixed one.

#include <algorithm>
#include <cmath>

namespace PanelLayout {

struct Params {
    float winW = 1600.0f;      // client width in pixels
    float pad = 6.0f;          // outer padding, on both sides
    float splitter = 8.0f;     // width of one vertical splitter
    float minW = 50.0f;        // smallest on-screen width a column may have
};

// Width not taken by padding and splitters.
inline float ContentW(const Params& p, int n) {
    return p.winW - p.pad * 2.0f - p.splitter * (float)(n - 1);
}

inline int FlexCount(const float* w, int n) {
    int k = 0;
    for (int i = 0; i < n; i++)
        if (w[i] < 0.0f) k++;
    return k;
}

// Width every flex column gets on screen.
inline float FlexWidth(const float* w, int n, const Params& p) {
    int k = FlexCount(w, n);
    if (k <= 0) return 0.0f;
    float fixed = 0.0f;
    for (int i = 0; i < n; i++)
        if (w[i] >= 0.0f) fixed += w[i];
    return std::max((ContentW(p, n) - fixed) / (float)k, p.minW);
}

// On-screen width of column i.
inline float Effective(const float* w, int n, int i, const Params& p) {
    return (w[i] < 0.0f) ? FlexWidth(w, n, p) : w[i];
}

// Screen x where the grab zone of the splitter between column i and column i+1
// starts: the right edge of column i. The zone is p.splitter wide - exactly the
// gap between the two panels (column i+1 starts at the end of the zone).
inline float SplitterX(const float* w, int n, int i, const Params& p) {
    float x = p.pad + p.splitter * (float)i;
    for (int j = 0; j <= i && j < n; j++)
        x += Effective(w, n, j, p);
    return x;
}

// How much a fixed column may still grow before the flex columns are down to minW.
inline float FlexSlack(const float* w, int n, const Params& p) {
    int k = FlexCount(w, n);
    if (k <= 0) return 0.0f;
    return (float)k * std::max(0.0f, FlexWidth(w, n, p) - p.minW);
}

// Move the boundary of the splitter between column i and i+1 by dx pixels
// (dx > 0 = to the right). See the model note at the top of this file.
inline void DragSplitter(float* w, int n, int i, float dx, const Params& p) {
    if (n < 2 || i < 0 || i + 1 >= n || dx == 0.0f) return;
    const float minW = p.minW;

    // Only the flex column next to this splitter stays flex. Any other flex
    // column is pinned at the width it has on screen right now (nothing
    // visibly changes) - otherwise every flex column would share the width
    // this drag hands over and the boundary would trail behind the mouse.
    const bool aFlex = w[i] < 0.0f, bFlex = w[i + 1] < 0.0f;
    if (aFlex || bFlex) {
        const int keep = aFlex ? i : i + 1;
        for (int j = 0; j < n; j++)
            if (w[j] < 0.0f && j != keep) w[j] = FlexWidth(w, n, p);
    }

    if (w[i] >= 0.0f && w[i + 1] >= 0.0f) {
        const float a = w[i], b = w[i + 1];
        const float lo = minW - a;   // most a can give away
        const float hi = b - minW;   // most a can take
        if (lo > hi) return;         // not enough room for both minima
        const float d = std::min(std::max(dx, lo), hi);
        w[i] = a + d;
        w[i + 1] = b - d;
        return;
    }

    const int c = (w[i] >= 0.0f) ? i : i + 1;    // the fixed column that is resized
    const float sign = (c == i) ? 1.0f : -1.0f; // a right-hand column shrinks when dragged right
    const float slack = FlexSlack(w, n, p);
    w[c] = std::min(std::max(w[c] + sign * dx, minW), w[c] + std::max(0.0f, slack));
}

// Older builds could save a layout without a flex column (empty gap at the
// right edge, or columns running off-screen). Make the centre column flex
// again so it fills whatever is left.
inline void EnsureFlex(float* w, int n) {
    if (n <= 0) return;
    for (int i = 0; i < n; i++)
        if (w[i] < 0.0f) return;
    w[(n >= 2) ? 1 : 0] = -1.0f;
}

// Make stored widths usable: any negative value is the flex marker, a fixed
// width is never narrower than minW, non-finite values become flex.
inline void Sanitize(float* w, int n, const Params& p) {
    for (int i = 0; i < n; i++) {
        if (!std::isfinite(w[i]) || w[i] < 0.0f) w[i] = -1.0f;
        else w[i] = std::max(w[i], p.minW);
    }
}

// Shrink the widest fixed columns until every flex column gets at least minW.
// Used once after a layout was loaded, when the saved widths were made for a
// larger window (otherwise the last columns would sit off-screen).
inline void FitToWindow(float* w, int n, const Params& p) {
    int k = FlexCount(w, n);
    if (k <= 0) return;

    float budget = std::max(ContentW(p, n) - p.minW * (float)k, p.minW * (float)(n - k));

    // One pass per width level: the widest columns step down to the next level
    // (or just far enough to fit), smaller ones are left alone.
    for (int pass = 0; pass <= n; pass++) {
        float sum = 0.0f, maxW = 0.0f, below = p.minW;
        int tied = 0;
        for (int j = 0; j < n; j++) {
            if (w[j] < 0.0f) continue;
            sum += w[j];
            if (w[j] > maxW) { below = std::max(below, maxW); maxW = w[j]; tied = 1; }
            else if (w[j] == maxW) tied++;
            else below = std::max(below, w[j]);
        }
        float excess = sum - budget;
        if (maxW <= 0.0f || excess <= 0.01f) break;
        float step = std::min(excess / (float)tied, std::max(0.0f, maxW - below));
        if (step <= 0.0f) break;
        for (int j = 0; j < n; j++)
            if (w[j] >= 0.0f && w[j] == maxW) w[j] -= step;
    }
}

} // namespace PanelLayout
