#pragma once
#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#include <Windows.h>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <fstream>
#include <algorithm>
#include <cmath>

#include "PanelLayout.h"
#include "ImGui/imgui.h"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "ImGui/imgui_internal.h"
#include <cstdio>
#include <cstdarg>

// ---------------------------------------------------------------------------
// Flight recorder (v7 crash diagnostics): a small always-on trace of what the
// app was doing when it died. RenderTabContent names the tab/panel being
// rendered; the crash log dumps the buffer. Plain static buffers, UI thread
// only, and deliberately no allocation - a crash log must not depend on the
// heap (the observed crashes are heap reads inside system string functions).
inline char g_flight[3072] = {};
inline int g_flightLen = 0;
inline char g_flightWhere[160] = "startup";
inline void FlightLog(const char* fmt, ...) {
    if (!fmt || g_flightLen >= (int)sizeof(g_flight) - 96) return;
    va_list a;
    va_start(a, fmt);
    int n = vsnprintf(g_flight + g_flightLen, (size_t)(sizeof(g_flight) - 1 - g_flightLen), fmt, a);
    va_end(a);
    if (n > 0) g_flightLen += n;
}
inline void FlightWhere(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vsnprintf(g_flightWhere, sizeof(g_flightWhere), fmt, a);
    va_end(a);
}

using RenderFunc = std::function<void()>;

struct TabInfo {
    std::string id;
    std::string title;
    RenderFunc render;
    bool visible = true;
};

struct PanelInfo {
    std::string id;
    std::vector<std::string> tabIds;
    std::string activeTab;
    ImVec2 pos{ 0,0 };
    ImVec2 size{ 200,200 };
};

struct FloatWin {
    std::string tabId;
    ImVec2 pos{ 200,200 };
    ImVec2 size{ 400,300 };
    bool firstFrame = true;
    bool wantDock = false;
    std::string dockTarget;
    int dockIndex = -1;
};

struct MenuItem {
    std::string label;
    std::string shortcut;
    RenderFunc action;
    bool separator = false;
};

struct ToolbarBtn {
    std::string id;
    std::string label;
    std::string tooltip;
    RenderFunc action;
    RenderFunc widget;
    bool isSep = false;
};

struct Theme {
    ImVec4 tabActive{ 0.90f,0.45f,0.10f,1.0f };
    ImVec4 tabHover{ 0.70f,0.35f,0.10f,1.0f };
    ImVec4 tabInactive{ 0.22f,0.18f,0.15f,1.0f };
    ImVec4 tabText{ 1.0f,1.0f,1.0f,1.0f };
    ImVec4 tabTextDim{ 0.70f,0.65f,0.60f,1.0f };
    ImVec4 panelBg{ 0.08f,0.07f,0.06f,1.0f };
    ImVec4 panelBgAlt{ 0.10f,0.09f,0.08f,1.0f };
    ImVec4 border{ 0.30f,0.25f,0.20f,1.0f };
    ImVec4 header{ 0.14f,0.12f,0.10f,1.0f };
    ImVec4 titleBg{ 0.10f,0.08f,0.06f,1.0f };
    ImVec4 titleText{ 0.95f,0.90f,0.82f,1.0f };
    ImVec4 menuBg{ 0.12f,0.10f,0.08f,1.0f };
    ImVec4 menuHover{ 0.80f,0.45f,0.12f,1.0f };
    ImVec4 button{ 0.22f,0.18f,0.14f,1.0f };
    ImVec4 buttonHover{ 0.58f,0.35f,0.12f,1.0f };
    ImVec4 buttonActive{ 0.80f,0.45f,0.15f,1.0f };
    ImVec4 closeBtn{ 0.70f,0.20f,0.15f,1.0f };
    ImVec4 closeBtnHover{ 0.90f,0.25f,0.20f,1.0f };
    ImVec4 minmaxHover{ 0.50f,0.42f,0.35f,1.0f };
    ImVec4 splitter{ 0.20f,0.17f,0.14f,1.0f };
    ImVec4 splitterHover{ 0.65f,0.40f,0.15f,1.0f };
    ImVec4 splitterActive{ 0.85f,0.50f,0.20f,1.0f };
    ImVec4 accent{ 0.90f,0.50f,0.12f,1.0f };
    ImVec4 accentLight{ 1.0f,0.70f,0.40f,1.0f };
    ImVec4 dropZone{ 1.0f,0.55f,0.18f,0.35f };
    ImVec4 dropIndicator{ 1.0f,0.80f,0.30f,1.0f };
    ImVec4 text{ 0.95f,0.93f,0.90f,1.0f };
    ImVec4 textDim{ 0.55f,0.52f,0.48f,1.0f };
    bool gradient = true;
};

struct PanelColumn {
    std::string topPanelId;
    std::string botPanelId;
    float width = 200.0f;
    float ratio = 0.5f;
    bool resizable = true;
    // v9 (x1): a column can be collapsed to zero width - drag its splitter
    // past the minimum width (keep pushing) or double-click the splitter.
    // lastW remembers the width it had so it comes back at the same size.
    bool collapsed = false;
    float lastW = 220.0f;
};

struct Layout {
    float titleBarH = 32.0f;
    float menuBarH = 26.0f;
    float toolbarH = 38.0f;
    float padding = 6.0f;
    float splitterSize = 8.0f;
    float minPanelW = 50.0f;
    float zoom = 1.0f;
    float disasmZoom = 1.0f;
    float hexZoom = 1.0f;

    float leftW = 220.0f;
    float rightW = 200.0f;
    float leftRatio = 0.65f;
    float centerRatio = 0.60f;
    float rightRatio = 0.50f;
};

enum class LayoutPreset { Default, TwoColumn, Single, Horizontal, Custom };
enum class PanelSlot { LeftTop, LeftBot, CenterTop, CenterBot, RightTop, RightBot, Custom1, Custom2, Custom3, Custom4 };

class GUISkills {
public:
    static GUISkills& I() { static GUISkills g; return g; }

    void Init(HWND h, const std::string& title = "Application");
    void Shutdown();

    bool BeginFrame();
    void EndFrame();
    void RenderFullFrame();

    // Tab API
    void CreateTab(const std::string& id, const std::string& title, RenderFunc render);
    void RemoveTab(const std::string& id);
    void SetTabVisible(const std::string& id, bool visible);
    bool IsTabVisible(const std::string& id);
    void SetTabTitle(const std::string& id, const std::string& title);

    // === TAB CLOSE API ===
    void CloseActiveTab();                                          // Close active tab of focused panel
    void CloseTab(const std::string& tabId);                        // Close specific tab
    void CloseTabFromPanel(const std::string& panelId, const std::string& tabId);  // Close tab from specific panel
    std::string GetFocusedPanelId() const { return m_focusedPanelId; }
    void SetFocusedPanel(const std::string& panelId) { m_focusedPanelId = panelId; }

    // Tab close callback (called before tab is closed, return false to cancel)
    std::function<bool(const std::string& tabId)> OnTabClosing;
    // Tab closed callback (called after tab is closed)
    std::function<void(const std::string& tabId)> OnTabClosed;
    // FIX (x1-class, bookkeeping): called after a tab is moved by drag&drop
    // or session restore, so the owner (GUIManager) can update its panel
    // bookkeeping. Without this, DynamicTab.panelId went stale after docking
    // and later column operations moved tabs to dead panels.
    std::function<void(const std::string& tabId, const std::string& newPanelId)> OnTabPanelChanged;

    // Panel API
    void CreatePanel(PanelSlot slot, const std::vector<std::string>& tabIds);
    void CreatePanel(const std::string& customId, const std::vector<std::string>& tabIds);
    void RemovePanel(const std::string& panelId);
    void RemovePanel(PanelSlot slot);

    void AddTabToPanel(PanelSlot slot, const std::string& tabId, int index = -1);
    void AddTabToPanel(const std::string& panelId, const std::string& tabId, int index = -1);
    void SetActiveTab(PanelSlot slot, const std::string& tabId);
    void SetActiveTab(const std::string& panelId, const std::string& tabId);
    std::string GetActiveTab(PanelSlot slot);
    std::string GetActiveTab(const std::string& panelId);

    void SwitchToTab(const std::string& tabId);
    std::string FindPanelContainingTab(const std::string& tabId);

    // === DYNAMIC COLUMN API ===
    static constexpr int kMaxColumns = 10;   // also the size of the width arrays below
    int GetColumnCount() const { return (int)m_columns.size(); }

    bool AddColumn() {
        if ((int)m_columns.size() >= kMaxColumns) return false;

        int idx = (int)m_columns.size();
        PanelColumn col;

        if (idx == 0) {
            col.topPanelId = "left_top";
            col.botPanelId = "left_bot";
        }
        else if (idx == 1) {
            col.topPanelId = "center_top";
            col.botPanelId = "center_bot";
        }
        else if (idx == 2) {
            col.topPanelId = "right_top";
            col.botPanelId = "right_bot";
        }
        else {
            int customIdx = (idx - 3) * 2;
            col.topPanelId = "custom_" + std::to_string(customIdx + 1);
            col.botPanelId = "custom_" + std::to_string(customIdx + 2);
        }

        col.width = 200.0f;
        col.ratio = 0.5f;
        col.resizable = true;

        CreatePanel(col.topPanelId, {});
        CreatePanel(col.botPanelId, {});

        m_columns.push_back(col);

        // The new column takes its width from the flex one: with many columns
        // on a narrow window the fixed ones no longer fit, so have the next
        // frame fit them (PanelLayout::FitToWindow - a no-op when they fit).
        NormalizeColumns();
        return true;
    }

    bool RemoveColumn() {
        if ((int)m_columns.size() <= 3) return false;

        auto& col = m_columns.back();

        if (m_columns.size() >= 2) {
            auto& prevCol = m_columns[m_columns.size() - 2];

            if (PanelInfo* srcTop = FindPanel(col.topPanelId)) {
                if (PanelInfo* dstTop = FindPanel(prevCol.topPanelId)) {
                    // FIX (remove-column bug): tabs could be duplicated into the
                    // destination if they somehow already existed there; also the
                    // source panel kept dangling ids in activeTab. Copy-then-clear
                    // and re-validate the active tab.
                    for (auto& tabId : srcTop->tabIds) {
                        if (std::find(dstTop->tabIds.begin(), dstTop->tabIds.end(), tabId) == dstTop->tabIds.end())
                            dstTop->tabIds.push_back(tabId);
                    }
                    if (std::find(dstTop->tabIds.begin(), dstTop->tabIds.end(), dstTop->activeTab) == dstTop->tabIds.end()
                        && !dstTop->tabIds.empty()) {
                        dstTop->activeTab = dstTop->tabIds[0];
                    }
                }
            }

            if (PanelInfo* srcBot = FindPanel(col.botPanelId)) {
                if (PanelInfo* dstBot = FindPanel(prevCol.botPanelId)) {
                    for (auto& tabId : srcBot->tabIds) {
                        if (std::find(dstBot->tabIds.begin(), dstBot->tabIds.end(), tabId) == dstBot->tabIds.end())
                            dstBot->tabIds.push_back(tabId);
                    }
                    if (std::find(dstBot->tabIds.begin(), dstBot->tabIds.end(), dstBot->activeTab) == dstBot->tabIds.end()
                        && !dstBot->tabIds.empty()) {
                        dstBot->activeTab = dstBot->tabIds[0];
                    }
                }
            }
        }

        m_panels.erase(col.topPanelId);
        m_panels.erase(col.botPanelId);

        // FIX: if the focused panel belonged to the removed column, drop the
        // stale focus so Ctrl+W / CloseActiveTab no longer targets a dead panel.
        if (m_focusedPanelId == col.topPanelId || m_focusedPanelId == col.botPanelId)
            m_focusedPanelId.clear();

        m_columns.pop_back();

        // A flex marker on the removed column must not leave the rest without one
        NormalizeColumns();
        return true;
    }

    PanelColumn* GetColumn(int idx) {
        if (idx >= 0 && idx < (int)m_columns.size()) return &m_columns[idx];
        return nullptr;
    }

    void SetColumnWidth(int idx, float w) {
        if (idx >= 0 && idx < (int)m_columns.size()) {
            m_columns[idx].width = std::max(m_layout.minPanelW, w);
        }
        if (idx == 0) m_layout.leftW = m_columns[0].width;
        if (idx == 2 && m_columns.size() >= 3) m_layout.rightW = m_columns[2].width;
    }

    void SetColumnRatio(int idx, float r) {
        if (idx >= 0 && idx < (int)m_columns.size()) {
            m_columns[idx].ratio = std::clamp(r, 0.1f, 0.9f);
        }
        if (idx == 0) m_layout.leftRatio = m_columns[0].ratio;
        if (idx == 1 && m_columns.size() >= 2) m_layout.centerRatio = m_columns[1].ratio;
        if (idx == 2 && m_columns.size() >= 3) m_layout.rightRatio = m_columns[2].ratio;
    }

    // Menu API
    void CreateMenu(const std::string& name);
    void AddMenuItem(const std::string& menu, const std::string& label, RenderFunc action, const std::string& shortcut = "");
    void AddMenuSeparator(const std::string& menu);

    // Toolbar API
    void AddToolbarButton(const std::string& label, RenderFunc action, const std::string& tooltip = "");
    void AddToolbarSeparator();
    void AddToolbarWidget(RenderFunc widget);
    void ClearToolbar();

    // Layout API
    void SetLayoutPreset(LayoutPreset preset);
    void SetLeftWidth(float w);
    void SetRightWidth(float w);
    void SetLeftRatio(float r);
    void SetCenterRatio(float r);
    void SetRightRatio(float r);
    void SetPadding(float p);
    void SetMinPanelWidth(float w) { m_layout.minPanelW = w; }

    // Zoom API
    float GetZoom() const { return m_layout.zoom; }
    void SetZoom(float z) { m_layout.zoom = std::clamp(z, 0.5f, 3.0f); }
    void SetTabZoom(const std::string& tabId, float z);
    void ZoomIn(float step = 0.1f) { SetZoom(GetZoom() + step); }
    void ZoomOut(float step = 0.1f) { SetZoom(GetZoom() - step); }
    void ResetZoom() { m_layout.zoom = m_layout.disasmZoom = m_layout.hexZoom = 1.0f; }

    // Theme API
    Theme& GetTheme() { return m_theme; }
    void SetTheme(const Theme& t) { m_theme = t; }
    void SetAccentColor(ImVec4 col);
    void SetDarkMode(bool dark);

    // Window API
    void SetTitle(const std::string& title) { m_title = title; }
    void Minimize();
    void ToggleMaximize();
    void RequestClose() { m_close = true; }
    bool WantClose() const { return m_close; }
    bool IsMaximized() const { return m_max; }
    ImVec2 GetWindowSize() const { return m_winSize; }

    // Settings & Layout persistence
    void ShowSettings(bool* open);
    void SaveLayout(const std::string& path);
    void LoadLayout(const std::string& path);

    // Float/Dock API
    void FloatTab(const std::string& tabId, ImVec2 pos = ImVec2(-1, -1));
    void DockTab(const std::string& tabId, PanelSlot slot, int index = -1);
    void DockTab(const std::string& tabId, const std::string& panelId, int index = -1);
    bool IsTabFloating(const std::string& tabId);
    std::string GetTabPanel(const std::string& tabId);

    Layout& GetLayout() { return m_layout; }

    const std::map<std::string, PanelInfo>& GetPanels() const { return m_panels; }
    const std::vector<FloatWin>& GetFloats() const { return m_floats; }
    const std::vector<PanelColumn>& GetColumns() const { return m_columns; }

private:
    GUISkills() = default;

    void RenderTitleBar();
    void RenderMenuBar();
    void RenderToolbar();
    void RenderAllPanels();
    void RenderPanel(PanelInfo& p);
    void RenderFloatWindows();
    void RenderDragPreview();
    void RenderSplitters();

    void RenderTabBar(PanelInfo& p, ImVec2 pos, float w, float h);
    void RenderTabContent(PanelInfo& p, ImVec2 pos, ImVec2 sz);
    void RenderSingleTab(const TabInfo& t, PanelInfo& p, ImVec2 pos, ImVec2 sz, bool active, int tabIndex);
    void RenderDropIndicator(PanelInfo& p, ImVec2 tabBarPos, float tabBarW, float tabBarH);
    void RenderMenuDropdown(const std::string& name, ImVec2 pos);
    void RenderSingleFloatWindow(size_t idx);
    void RenderTabContextMenu();  // NEW: Tab context menu

    void RenderHSplitter(const char* id, float x, float w, float y, float contentH, float minR, float maxR, float& ratio);
    void RenderVSplitter(const char* id, float x, float y, float h, int colIndex);

    // Column widths as a plain array for the PanelLayout helpers (math shared
    // with tests/panel_layout_test.cpp). CollectWidths fills kMaxColumns
    // entries and returns how many columns there are.
    int CollectWidths(float* w) const;
    int CollectEffectiveWidths(float* w) const;   // v9 (x1): collapsed -> 0
    void StoreWidths(const float* w, int n);
    PanelLayout::Params ColumnParams() const;
    void ApplyColumnDrag(int colIndex, float dx);   // one frame of a splitter drag
    // v9 (x1): full column collapse (drag past the minimum / double-click)
    void CollapseColumn(int i);
    void ExpandColumn(int i);
    void ToggleColumnCollapse(int splitterIndex);
    void NormalizeColumns();                        // make a loaded layout usable

    void BeginTabDrag(const std::string& tabId, const std::string& panelId, ImVec2 mouseOff, int fromIndex);
    void EndTabDrag();
    void ProcessPendingOps();
    void HandleWindowResize();

    void CalculatePanelPositions();
    int CalculateDropIndex(PanelInfo& p, ImVec2 tabBarPos, float tabBarW, float tabBarH, ImVec2 mousePos);
    float GetTabWidth(PanelInfo& p, float totalWidth);
    std::string SlotToId(PanelSlot slot);

    ImU32 ToCol(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }
    ImVec4 Lerp(ImVec4 a, ImVec4 b, float t);
    void DrawGradient(ImDrawList* d, ImVec2 a, ImVec2 b, ImU32 c1, ImU32 c2);
    TabInfo* FindTab(const std::string& id);
    PanelInfo* FindPanel(const std::string& id);
    void RemoveTabFromAllPanels(const std::string& tabId);
    void RemoveTabFromFloats(const std::string& tabId);
    int GetTabIndex(PanelInfo& p, const std::string& tabId);
    void ApplyTheme();

    void InitDefaultColumns();

    std::map<std::string, TabInfo> m_tabs;
    std::map<std::string, PanelInfo> m_panels;
    std::vector<FloatWin> m_floats;
    std::map<std::string, std::vector<MenuItem>> m_menus;
    std::vector<std::string> m_menuOrder;
    std::vector<ToolbarBtn> m_toolbar;

    std::vector<PanelColumn> m_columns;

    struct PendingOp {
        enum Type { FLOAT, DOCK, REMOVE_FLOAT, REORDER, CLOSE_TAB } type;
        std::string tabId;
        std::string targetPanel;
        ImVec2 pos;
        int insertIndex = -1;
    };
    std::vector<PendingOp> m_pending;

    Theme m_theme;
    Layout m_layout;
    LayoutPreset m_preset = LayoutPreset::Default;
    std::string m_title = "Application";

    HWND m_hwnd = nullptr;
    ImVec2 m_winSize{ 1600,950 };
    bool m_max = false;
    bool m_close = false;
    RECT m_restoreRect{ 0,0,0,0 };

    bool m_resizing = false;
    int m_resizeEdge = 0;

    bool m_dragging = false;
    std::string m_dragTabId;
    std::string m_dragFromPanel;
    int m_dragFromIndex = -1;
    ImVec2 m_dragOffset{ 0,0 };
    ImVec2 m_dragStartPos{ 0,0 };

    // The tab the button was pressed on (and nothing else may start a tab drag).
    // Cleared when the button is released - see RenderTabBar.
    std::string m_tabPressId;
    std::string m_tabPressPanelId;
    int m_tabPressIndex = -1;
    ImVec2 m_tabPressRect{ 0,0 };

    std::string m_hoverPanelId;
    int m_hoverDropIndex = -1;

    std::string m_openMenu;
    bool m_menuActive = false;

    std::map<std::string, bool> m_splitterDrag;
    std::map<std::string, float> m_splitterLastX;   // mouse x of the previous frame of a splitter drag
    std::map<std::string, float> m_tabZoom;

    bool m_fitColumns = false;   // a loaded layout still has to be fitted to the real window size

    // === TAB CLOSE / CONTEXT MENU ===
    std::string m_focusedPanelId;           // Currently focused panel
    bool m_showTabContextMenu = false;      // Show context menu?
    bool m_contextMenuJustOpened = false;   // FIX: skip first-frame close check
    std::string m_contextMenuTabId;         // Tab for context menu
    std::string m_contextMenuPanelId;       // Panel containing context menu tab
    ImVec2 m_contextMenuPos;                // Position for context menu

    bool m_init = false;
};

#define GUI GUISkills::I()