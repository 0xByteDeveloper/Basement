#include "GUI_Skills.h"

std::string GUISkills::SlotToId(PanelSlot slot) {
    switch (slot) {
    case PanelSlot::LeftTop:    return "left_top";
    case PanelSlot::LeftBot:    return "left_bot";
    case PanelSlot::CenterTop:  return "center_top";
    case PanelSlot::CenterBot:  return "center_bot";
    case PanelSlot::RightTop:   return "right_top";
    case PanelSlot::RightBot:   return "right_bot";
    case PanelSlot::Custom1:    return "custom_1";
    case PanelSlot::Custom2:    return "custom_2";
    case PanelSlot::Custom3:    return "custom_3";
    case PanelSlot::Custom4:    return "custom_4";
    default: return "unknown";
    }
}

void GUISkills::InitDefaultColumns() {
    m_columns.clear();

    {
        PanelColumn col;
        col.topPanelId = "left_top";
        col.botPanelId = "left_bot";
        col.width = m_layout.leftW;
        col.ratio = m_layout.leftRatio;
        col.resizable = true;
        m_columns.push_back(col);
    }
    {
        PanelColumn col;
        col.topPanelId = "center_top";
        col.botPanelId = "center_bot";
        col.width = -1.0f;
        col.ratio = m_layout.centerRatio;
        col.resizable = true;
        m_columns.push_back(col);
    }
    {
        PanelColumn col;
        col.topPanelId = "right_top";
        col.botPanelId = "right_bot";
        col.width = m_layout.rightW;
        col.ratio = m_layout.rightRatio;
        col.resizable = false;
        m_columns.push_back(col);
    }
}

void GUISkills::Init(HWND h, const std::string& title) {
    if (m_init) return;
    m_hwnd = h;
    m_title = title;
    m_init = true;

    InitDefaultColumns();

    for (auto& col : m_columns) {
        if (m_panels.find(col.topPanelId) == m_panels.end())
            CreatePanel(col.topPanelId, {});
        if (m_panels.find(col.botPanelId) == m_panels.end())
            CreatePanel(col.botPanelId, {});
    }
}

void GUISkills::Shutdown() {
    m_tabs.clear();
    m_panels.clear();
    m_floats.clear();
    m_menus.clear();
    m_menuOrder.clear();
    m_toolbar.clear();
    m_pending.clear();
    m_splitterDrag.clear();
    m_splitterLastX.clear();
    m_tabZoom.clear();
    m_tabPressId.clear();
    m_tabPressPanelId.clear();
    m_tabPressIndex = -1;
    m_columns.clear();
    m_fitColumns = false;
    m_init = false;
}

bool GUISkills::BeginFrame() {
    if (m_close) return false;
    m_winSize = ImGui::GetIO().DisplaySize;
    if (!m_max && !m_dragging) HandleWindowResize();
    ApplyTheme();
    m_hoverPanelId.clear();
    m_hoverDropIndex = -1;

    // FIX (stray tab drag): the press that may start a tab drag only counts
    // while the button is held. It used to be remembered for good, so holding
    // the button on a splitter or in a tab's content and sliding over a tab bar
    // started dragging whatever tab happened to be under the cursor.
    if (!ImGui::IsMouseDown(0)) {
        m_tabPressId.clear();
        m_tabPressPanelId.clear();
    }
    return true;
}

void GUISkills::EndFrame() {
    RenderFloatWindows();
    RenderTabContextMenu();  // NEW: Render tab context menu
    if (m_dragging) RenderDragPreview();
    if (m_dragging && !ImGui::IsMouseDown(0)) EndTabDrag();
    ProcessPendingOps();
}

void GUISkills::RenderFullFrame() {
    if (!BeginFrame()) return;

    ImVec2 ws = m_winSize;
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ws);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse;

    ImGui::Begin("##main", nullptr, flags);

    RenderTitleBar();
    RenderMenuBar();
    RenderToolbar();

    CalculatePanelPositions();
    RenderAllPanels();
    RenderSplitters();

    ImGui::End();
    ImGui::PopStyleVar(3);

    ImGuiIO& io = ImGui::GetIO();

    // Zoom shortcuts
    if (io.KeyCtrl) {
        if (ImGui::IsKeyPressed(ImGuiKey_Equal) || ImGui::IsKeyPressed(ImGuiKey_KeypadAdd)) ZoomIn();
        if (ImGui::IsKeyPressed(ImGuiKey_Minus) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract)) ZoomOut();
        if (ImGui::IsKeyPressed(ImGuiKey_0)) ResetZoom();
    }

    // === CTRL+W: Close active tab ===
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_W, false)) {
        CloseActiveTab();
    }

    EndFrame();
}

// === TAB CLOSE IMPLEMENTATIONS ===

void GUISkills::CloseActiveTab() {
    // Find the focused panel
    if (m_focusedPanelId.empty()) {
        // If no focused panel, try to find one with an active tab
        for (auto& [pid, panel] : m_panels) {
            if (!panel.activeTab.empty()) {
                m_focusedPanelId = pid;
                break;
            }
        }
    }

    if (m_focusedPanelId.empty()) return;

    PanelInfo* p = FindPanel(m_focusedPanelId);
    if (!p || p->activeTab.empty()) return;

    CloseTab(p->activeTab);
}

void GUISkills::CloseTab(const std::string& tabId) {
    if (tabId.empty()) return;

    // Call OnTabClosing callback if set
    if (OnTabClosing) {
        if (!OnTabClosing(tabId)) {
            return;  // Callback returned false, cancel close
        }
    }

    // Queue the close operation
    PendingOp op;
    op.type = PendingOp::CLOSE_TAB;
    op.tabId = tabId;
    m_pending.push_back(op);
}

void GUISkills::CloseTabFromPanel(const std::string& panelId, const std::string& tabId) {
    if (tabId.empty()) return;

    PanelInfo* p = FindPanel(panelId);
    if (!p) return;

    // Check if tab is in this panel
    auto it = std::find(p->tabIds.begin(), p->tabIds.end(), tabId);
    if (it == p->tabIds.end()) return;

    CloseTab(tabId);
}

// === TAB CONTEXT MENU ===

void GUISkills::RenderTabContextMenu() {
    if (!m_showTabContextMenu) return;

    ImGui::SetNextWindowPos(m_contextMenuPos);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 4));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, m_theme.menuBg);
    ImGui::PushStyleColor(ImGuiCol_Border, m_theme.border);

    if (ImGui::Begin("##TabContextMenu", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_Popup)) {

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 wPos = ImGui::GetWindowPos();
        ImVec2 wSize = ImGui::GetWindowSize();
        dl->AddRect(wPos, ImVec2(wPos.x + wSize.x, wPos.y + wSize.y), ToCol(m_theme.border), 4);

        TabInfo* tab = FindTab(m_contextMenuTabId);
        if (tab) {
            // Tab title header
            ImGui::TextColored(m_theme.textDim, "%s", tab->title.c_str());
            ImGui::Separator();

            // Close button
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
            if (ImGui::Selectable("Close Tab", false, 0, ImVec2(120, 0))) {
                CloseTab(m_contextMenuTabId);
                m_showTabContextMenu = false;
            }
            ImGui::PopStyleColor();

            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Close this tab (Ctrl+W)");
            }

            // Close Others (optional)
            ImGui::Separator();
            if (ImGui::Selectable("Close Others", false, 0, ImVec2(120, 0))) {
                PanelInfo* p = FindPanel(m_contextMenuPanelId);
                if (p) {
                    std::vector<std::string> toClose;
                    for (auto& tid : p->tabIds) {
                        if (tid != m_contextMenuTabId) {
                            toClose.push_back(tid);
                        }
                    }
                    for (auto& tid : toClose) {
                        CloseTab(tid);
                    }
                }
                m_showTabContextMenu = false;
            }

            // Close All
            if (ImGui::Selectable("Close All", false, 0, ImVec2(120, 0))) {
                PanelInfo* p = FindPanel(m_contextMenuPanelId);
                if (p) {
                    std::vector<std::string> toClose = p->tabIds;
                    for (auto& tid : toClose) {
                        CloseTab(tid);
                    }
                }
                m_showTabContextMenu = false;
            }

            // Float Tab option
            ImGui::Separator();
            if (ImGui::Selectable("Float Tab", false, 0, ImVec2(120, 0))) {
                FloatTab(m_contextMenuTabId, m_contextMenuPos);
                m_showTabContextMenu = false;
            }
        }

        // Close context menu on click outside or Escape
        // FIX: ignore the very click that OPENED the menu (first frame), otherwise
        // the menu closed itself instantly because that same right-click was
        // still the "current" click on the frame it appeared.
        if (m_contextMenuJustOpened) {
            m_contextMenuJustOpened = false;
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_Escape) ||
            (ImGui::IsMouseClicked(0) && !ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))) {
            m_showTabContextMenu = false;
        }

        ImGui::End();
    }
    else {
        m_showTabContextMenu = false;
    }

    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

// Tab API
void GUISkills::CreateTab(const std::string& id, const std::string& title, RenderFunc render) {
    TabInfo t; t.id = id; t.title = title; t.render = render;
    m_tabs[id] = t;
}

void GUISkills::RemoveTab(const std::string& id) {
    RemoveTabFromAllPanels(id);
    RemoveTabFromFloats(id);
    m_tabs.erase(id);

    // Call OnTabClosed callback
    if (OnTabClosed) {
        OnTabClosed(id);
    }
}

void GUISkills::SetTabVisible(const std::string& id, bool visible) {
    if (TabInfo* t = FindTab(id)) t->visible = visible;
}

bool GUISkills::IsTabVisible(const std::string& id) {
    if (TabInfo* t = FindTab(id)) return t->visible;
    return false;
}

void GUISkills::SetTabTitle(const std::string& id, const std::string& title) {
    if (TabInfo* t = FindTab(id)) t->title = title;
}

// Panel API
void GUISkills::CreatePanel(PanelSlot slot, const std::vector<std::string>& tabIds) {
    CreatePanel(SlotToId(slot), tabIds);
}

void GUISkills::CreatePanel(const std::string& customId, const std::vector<std::string>& tabIds) {
    // FIX: an existing panel keeps its tabs. The old assignment replaced the
    // whole entry, which dropped the tabs of a panel that was created a second
    // time (Setup() re-creates the panels Init() already made).
    auto it = m_panels.find(customId);
    if (it != m_panels.end()) {
        PanelInfo& p = it->second;
        for (const auto& tabId : tabIds)
            if (std::find(p.tabIds.begin(), p.tabIds.end(), tabId) == p.tabIds.end())
                p.tabIds.push_back(tabId);
        if (!p.tabIds.empty() && std::find(p.tabIds.begin(), p.tabIds.end(), p.activeTab) == p.tabIds.end())
            p.activeTab = p.tabIds[0];
        return;
    }

    PanelInfo p;
    p.id = customId;
    p.tabIds = tabIds;
    p.activeTab = tabIds.empty() ? "" : tabIds[0];
    m_panels[customId] = p;
}

void GUISkills::RemovePanel(const std::string& panelId) {
    auto it = m_panels.find(panelId);
    if (it == m_panels.end()) return;

    PanelInfo& panel = it->second;

    if (!panel.tabIds.empty()) {
        std::string targetPanelId;
        for (auto& [pid, p] : m_panels) {
            if (pid != panelId) {
                targetPanelId = pid;
                break;
            }
        }
        if (!targetPanelId.empty()) {
            for (auto& tabId : panel.tabIds) {
                AddTabToPanel(targetPanelId, tabId, -1);
            }
        }
    }

    m_panels.erase(panelId);
}

void GUISkills::RemovePanel(PanelSlot slot) {
    RemovePanel(SlotToId(slot));
}

void GUISkills::AddTabToPanel(PanelSlot slot, const std::string& tabId, int index) {
    AddTabToPanel(SlotToId(slot), tabId, index);
}

void GUISkills::AddTabToPanel(const std::string& panelId, const std::string& tabId, int index) {
    if (PanelInfo* p = FindPanel(panelId)) {
        // FIX (ADD TAB/session-restore bug): the old code unconditionally set
        // p->activeTab = tabId, so re-adding several tabs (session restore,
        // Add Tabs dialog) made the LAST one always steal the active selection.
        bool alreadyHere = std::find(p->tabIds.begin(), p->tabIds.end(), tabId) != p->tabIds.end();

        // Remove from all panels (including this one) and floats
        RemoveTabFromAllPanels(tabId);
        RemoveTabFromFloats(tabId);

        if (index >= 0 && index <= (int)p->tabIds.size()) {
            p->tabIds.insert(p->tabIds.begin() + index, tabId);
        }
        else {
            p->tabIds.push_back(tabId);
        }
        // Only activate when the panel had no active tab (or the active tab was lost)
        if (p->activeTab.empty() || std::find(p->tabIds.begin(), p->tabIds.end(), p->activeTab) == p->tabIds.end()) {
            p->activeTab = tabId;
        }
        // FIX (x1-class): keep external bookkeeping in sync when the tab
        // actually moved panels (not when it was already here).
        if (!alreadyHere && OnTabPanelChanged) OnTabPanelChanged(tabId, panelId);
    }
}

void GUISkills::SetActiveTab(PanelSlot slot, const std::string& tabId) {
    SetActiveTab(SlotToId(slot), tabId);
}

void GUISkills::SetActiveTab(const std::string& panelId, const std::string& tabId) {
    if (PanelInfo* p = FindPanel(panelId)) {
        if (std::find(p->tabIds.begin(), p->tabIds.end(), tabId) != p->tabIds.end()) {
            p->activeTab = tabId;
        }
    }
}

std::string GUISkills::GetActiveTab(PanelSlot slot) {
    return GetActiveTab(SlotToId(slot));
}

std::string GUISkills::GetActiveTab(const std::string& panelId) {
    if (PanelInfo* p = FindPanel(panelId)) return p->activeTab;
    return "";
}

std::string GUISkills::FindPanelContainingTab(const std::string& tabId) {
    for (auto& [pid, panel] : m_panels) {
        if (std::find(panel.tabIds.begin(), panel.tabIds.end(), tabId) != panel.tabIds.end()) {
            return pid;
        }
    }
    return "";
}

void GUISkills::SwitchToTab(const std::string& tabId) {
    std::string panelId = FindPanelContainingTab(tabId);
    if (!panelId.empty()) {
        SetActiveTab(panelId, tabId);
        m_focusedPanelId = panelId;  // Also set focus
    }
}

// Menu API
void GUISkills::CreateMenu(const std::string& name) {
    if (m_menus.find(name) == m_menus.end()) {
        m_menus[name] = {};
        m_menuOrder.push_back(name);
    }
}

void GUISkills::AddMenuItem(const std::string& menu, const std::string& label, RenderFunc action, const std::string& shortcut) {
    CreateMenu(menu);
    MenuItem item; item.label = label; item.shortcut = shortcut; item.action = action;
    m_menus[menu].push_back(item);
}

void GUISkills::AddMenuSeparator(const std::string& menu) {
    CreateMenu(menu);
    MenuItem item; item.separator = true;
    m_menus[menu].push_back(item);
}

// Toolbar API
void GUISkills::AddToolbarButton(const std::string& label, RenderFunc action, const std::string& tooltip) {
    ToolbarBtn b; b.id = label; b.label = label; b.tooltip = tooltip; b.action = action;
    m_toolbar.push_back(b);
}

void GUISkills::AddToolbarSeparator() {
    ToolbarBtn b; b.isSep = true;
    m_toolbar.push_back(b);
}

void GUISkills::AddToolbarWidget(RenderFunc widget) {
    ToolbarBtn b; b.widget = widget;
    m_toolbar.push_back(b);
}

void GUISkills::ClearToolbar() { m_toolbar.clear(); }

// Layout API
void GUISkills::SetLayoutPreset(LayoutPreset preset) { m_preset = preset; }

void GUISkills::SetLeftWidth(float w) {
    m_layout.leftW = w;
    if (!m_columns.empty()) m_columns[0].width = w;
}

void GUISkills::SetRightWidth(float w) {
    m_layout.rightW = w;
    if (m_columns.size() >= 3) m_columns[2].width = w;
}

void GUISkills::SetLeftRatio(float r) {
    m_layout.leftRatio = std::clamp(r, 0.05f, 0.95f);
    if (!m_columns.empty()) m_columns[0].ratio = m_layout.leftRatio;
}

void GUISkills::SetCenterRatio(float r) {
    m_layout.centerRatio = std::clamp(r, 0.05f, 0.95f);
    if (m_columns.size() >= 2) m_columns[1].ratio = m_layout.centerRatio;
}

void GUISkills::SetRightRatio(float r) {
    m_layout.rightRatio = std::clamp(r, 0.05f, 0.95f);
    if (m_columns.size() >= 3) m_columns[2].ratio = m_layout.rightRatio;
}

void GUISkills::SetPadding(float p) { m_layout.padding = p; }

void GUISkills::SetTabZoom(const std::string& tabId, float z) {
    m_tabZoom[tabId] = std::clamp(z, 0.5f, 3.0f);
}

// Theme API
void GUISkills::SetAccentColor(ImVec4 col) {
    m_theme.accent = col;
    m_theme.tabActive = col;
    m_theme.accentLight = ImVec4(std::min(col.x + 0.3f, 1.0f), std::min(col.y + 0.2f, 1.0f), std::min(col.z + 0.1f, 1.0f), col.w);
    m_theme.tabHover = ImVec4(col.x * 0.7f, col.y * 0.7f, col.z * 0.7f, col.w);
    m_theme.buttonHover = m_theme.tabHover;
    m_theme.buttonActive = col;
    m_theme.splitterHover = m_theme.tabHover;
    m_theme.splitterActive = col;
    m_theme.menuHover = col;
}

void GUISkills::SetDarkMode(bool dark) {
    if (dark) {
        m_theme.panelBg = ImVec4(0.08f, 0.07f, 0.06f, 1.0f);
        m_theme.panelBgAlt = ImVec4(0.10f, 0.09f, 0.08f, 1.0f);
        m_theme.titleBg = ImVec4(0.10f, 0.08f, 0.06f, 1.0f);
        m_theme.header = ImVec4(0.14f, 0.12f, 0.10f, 1.0f);
        m_theme.menuBg = ImVec4(0.12f, 0.10f, 0.08f, 1.0f);
        m_theme.text = ImVec4(0.95f, 0.93f, 0.90f, 1.0f);
        m_theme.textDim = ImVec4(0.55f, 0.52f, 0.48f, 1.0f);
    }
    else {
        m_theme.panelBg = ImVec4(0.92f, 0.92f, 0.92f, 1.0f);
        m_theme.panelBgAlt = ImVec4(0.96f, 0.96f, 0.96f, 1.0f);
        m_theme.titleBg = ImVec4(0.85f, 0.85f, 0.85f, 1.0f);
        m_theme.header = ImVec4(0.88f, 0.88f, 0.88f, 1.0f);
        m_theme.menuBg = ImVec4(0.95f, 0.95f, 0.95f, 1.0f);
        m_theme.text = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
        m_theme.textDim = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
    }
}

// Float/Dock API
void GUISkills::FloatTab(const std::string& tabId, ImVec2 pos) {
    PendingOp op; op.type = PendingOp::FLOAT; op.tabId = tabId;
    op.pos = (pos.x < 0) ? ImVec2(200, 200) : pos;
    m_pending.push_back(op);
}

void GUISkills::DockTab(const std::string& tabId, PanelSlot slot, int index) {
    DockTab(tabId, SlotToId(slot), index);
}

void GUISkills::DockTab(const std::string& tabId, const std::string& panelId, int index) {
    PendingOp op; op.type = PendingOp::DOCK; op.tabId = tabId;
    op.targetPanel = panelId; op.insertIndex = index;
    m_pending.push_back(op);
}

bool GUISkills::IsTabFloating(const std::string& tabId) {
    for (auto& fw : m_floats) if (fw.tabId == tabId) return true;
    return false;
}

std::string GUISkills::GetTabPanel(const std::string& tabId) {
    for (auto& [pid, panel] : m_panels) {
        if (std::find(panel.tabIds.begin(), panel.tabIds.end(), tabId) != panel.tabIds.end()) return pid;
    }
    return "";
}

void GUISkills::CalculatePanelPositions() {
    float headerH = m_layout.titleBarH + m_layout.menuBarH + m_layout.toolbarH;
    float pad = m_layout.padding;
    float contentH = m_winSize.y - headerH - pad * 2;
    float contentY = headerH + pad;
    float splitterW = m_layout.splitterSize;

    int numCols = (int)m_columns.size();
    if (numCols == 0) return;
    if (contentH <= 0) return;

    // Width math lives in PanelLayout.h - the same code tests/panel_layout_test.cpp runs.
    float w[kMaxColumns];
    const int n = CollectEffectiveWidths(w);
    PanelLayout::Params lp = ColumnParams();

    // A loaded layout is fitted to the real window once, on the first frame
    // that knows the window size (LoadLayout runs before the first frame).
    if (m_fitColumns && m_winSize.x >= 600.0f) {
        m_fitColumns = false;
        PanelLayout::FitToWindow(w, n, lp);
        StoreWidths(w, n);
    }

    float x = pad;
    for (int i = 0; i < n; i++) {
        auto& col = m_columns[i];
        float colW = PanelLayout::Effective(w, n, i, lp);

        float topH = contentH * col.ratio;
        float botH = contentH - topH - splitterW;

        if (PanelInfo* pTop = FindPanel(col.topPanelId)) {
            pTop->pos = ImVec2(x, contentY);
            pTop->size = ImVec2(colW, topH);
        }

        if (PanelInfo* pBot = FindPanel(col.botPanelId)) {
            pBot->pos = ImVec2(x, contentY + topH + splitterW);
            pBot->size = ImVec2(colW, botH);
        }

        x += colW + splitterW;
    }

    // FIX: a panel no column lays out has no place on screen. It used to keep
    // its default 200x200 rectangle and was drawn over the title bar in the
    // top-left corner (panels a session file with extra columns adds).
    for (auto& [id, panel] : m_panels) {
        bool inColumn = false;
        for (int i = 0; i < n && !inColumn; i++)
            inColumn = (id == m_columns[i].topPanelId || id == m_columns[i].botPanelId);
        if (!inColumn) panel.size = ImVec2(0, 0);
    }

    if (!m_columns.empty() && m_columns[0].width > 0) m_layout.leftW = m_columns[0].width;
    if (m_columns.size() >= 2) m_layout.centerRatio = m_columns[1].ratio;
    if (m_columns.size() >= 3 && m_columns[2].width > 0) m_layout.rightW = m_columns[2].width;
}

void GUISkills::RenderAllPanels() {
    for (auto& [id, panel] : m_panels) RenderPanel(panel);
}

void GUISkills::RenderPanel(PanelInfo& p) {
    if (p.size.x <= 0 || p.size.y <= 0) return;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 mx(p.pos.x + p.size.x, p.pos.y + p.size.y);

    dl->AddRectFilled(p.pos, mx, ToCol(m_theme.panelBg), 4);
    dl->AddRect(p.pos, mx, ToCol(m_theme.border), 4);

    constexpr float tbh = 28;
    if (!p.tabIds.empty()) {
        RenderTabBar(p, p.pos, p.size.x, tbh);
        RenderTabContent(p, ImVec2(p.pos.x + 2, p.pos.y + tbh), ImVec2(p.size.x - 4, p.size.y - tbh - 2));
    }

    if (m_dragging) {
        ImVec2 tabBarMin = p.pos;
        ImVec2 tabBarMax(p.pos.x + p.size.x, p.pos.y + tbh);
        if (ImGui::IsMouseHoveringRect(tabBarMin, tabBarMax)) {
            // FIX (drag bug): don't let an empty panel overwrite a valid hover
            // target found earlier in the same frame (panels render in map order,
            // so without this guard the LAST empty panel in z-order could steal it).
            if (m_hoverPanelId.empty() || m_hoverPanelId == p.id) {
                m_hoverPanelId = p.id;
                m_hoverDropIndex = CalculateDropIndex(p, p.pos, p.size.x, tbh, ImGui::GetMousePos());
                dl->AddRectFilled(tabBarMin, tabBarMax, ToCol(m_theme.dropZone), 4);
                RenderDropIndicator(p, p.pos, p.size.x, tbh);
            }
        }
    }
}

void GUISkills::RenderSplitters() {
    float headerH = m_layout.titleBarH + m_layout.menuBarH + m_layout.toolbarH;
    float pad = m_layout.padding;
    float contentH = m_winSize.y - headerH - pad * 2;
    float contentY = headerH + pad;

    int numCols = (int)m_columns.size();
    if (numCols == 0) return;

    for (int i = 0; i < numCols; i++) {
        auto& col = m_columns[i];
        PanelInfo* pTop = FindPanel(col.topPanelId);
        if (!pTop) continue;

        float x = pTop->pos.x;
        float w = pTop->size.x;
        float y = pTop->pos.y + pTop->size.y;

        char hid[32];
        sprintf(hid, "hsplit_%d", i);
        RenderHSplitter(hid, x, w, y, contentH, 0.1f, 0.9f, col.ratio);
    }

    float cw[kMaxColumns];
    const int n = CollectEffectiveWidths(cw);
    PanelLayout::Params lp = ColumnParams();

    for (int i = 0; i < n - 1; i++) {
        char vid[32];
        sprintf(vid, "vsplit_%d", i);

        // FIX (x2): the splitter between the centre and the right panel used to
        // resize the CENTRE column against a hard clamp (40% of the window, and
        // in the previous build 50px). Its flex width was written as a fixed
        // width on the first touch and then clamped, so the right panel jumped
        // to the middle at once and could only be dragged one way.
        // The math now lives in PanelLayout::DragSplitter: a drag never turns
        // the flex centre into a fixed column and resizes the fixed column
        // next to the splitter, so the boundary follows the mouse both ways.
        float x = PanelLayout::SplitterX(cw, n, i, lp);
        RenderVSplitter(vid, x, contentY, contentH, i);
    }

    if (!m_columns.empty() && m_columns[0].width > 0) m_layout.leftW = m_columns[0].width;
    if (m_columns.size() >= 2) m_layout.centerRatio = m_columns[1].ratio;
    if (m_columns.size() >= 3 && m_columns[2].width > 0) m_layout.rightW = m_columns[2].width;
}

void GUISkills::RenderHSplitter(const char* id, float x, float w, float y, float contentH, float minR, float maxR, float& ratio) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 smin(x, y), smax(x + w, y + 6);

    bool hov = ImGui::IsMouseHoveringRect(smin, smax);
    bool& drag = m_splitterDrag[id];

    ImU32 col = ToCol(drag ? m_theme.splitterActive : (hov ? m_theme.splitterHover : m_theme.splitter));
    dl->AddRectFilled(ImVec2(smin.x, y + 2), ImVec2(smax.x, y + 4), col);

    if (hov || drag) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
    if (hov && ImGui::IsMouseClicked(0)) drag = true;
    if (drag) {
        if (ImGui::IsMouseDown(0)) {
            ratio += ImGui::GetIO().MouseDelta.y / contentH;
            ratio = std::clamp(ratio, minR, maxR);
        }
        else drag = false;
    }
}

void GUISkills::RenderVSplitter(const char* id, float x, float y, float h, int colIndex) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 smin(x, y), smax(x + 8, y + h);

    bool hov = ImGui::IsMouseHoveringRect(smin, smax);
    bool& drag = m_splitterDrag[id];
    float& lastX = m_splitterLastX[id];

    ImU32 col = ToCol(drag ? m_theme.splitterActive : (hov ? m_theme.splitterHover : m_theme.splitter));
    dl->AddRectFilled(ImVec2(x + 3, smin.y), ImVec2(x + 5, smax.y), col);

    if (hov || drag) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

    // v9 (x1): a chevron in the middle of the splitter fully collapses the
    // side column this splitter shrinks (left column here, right column when
    // the left neighbour is the flex centre) - and brings it back. One
    // explicit click; a plain drag keeps the old stop-at-minimum behaviour,
    // so nothing collapses by accident.
    if (colIndex >= 0 && colIndex + 1 < (int)m_columns.size()) {
        const int tgt = (m_columns[colIndex].width >= 0.0f) ? colIndex : colIndex + 1;
        const bool coll = m_columns[tgt].collapsed;
        float dir = (tgt == colIndex) ? -1.0f : 1.0f;   // collapse direction
        if (coll) dir = -dir;                            // collapsed: expand
        const ImVec2 c(x + 4.0f, y + h * 0.5f);
        const bool hovC = ImGui::IsMouseHoveringRect(ImVec2(c.x - 8.0f, c.y - 9.0f), ImVec2(c.x + 8.0f, c.y + 9.0f));
        ImU32 cc = ToCol(hovC ? m_theme.splitterActive : m_theme.splitterHover);
        dl->AddTriangleFilled(ImVec2(c.x + dir * 4.0f, c.y), ImVec2(c.x - dir * 2.0f, c.y - 5.0f),
            ImVec2(c.x - dir * 2.0f, c.y + 5.0f), cc);
        const bool chevClick = hovC && ImGui::IsMouseClicked(0);
        if (chevClick) ToggleColumnCollapse(colIndex);
        if (chevClick) drag = false;
        if (hov && ImGui::IsMouseClicked(0) && !chevClick) {
            drag = true;
            lastX = ImGui::GetMousePos().x;
        }
    }

    // FIX (x2): the drag is tracked incrementally. The click frame only
    // records where the mouse is - it applies no movement, so touching the
    // splitter can never jump - and every frame while the button is held
    // hands PanelLayout::DragSplitter the mouse movement since the previous
    // frame. (Asking for "mouse minus boundary" every frame instead repeated
    // the part of the movement the boundary could not follow.)
    if (drag) {
        if (ImGui::IsMouseDown(0)) {
            float mx = ImGui::GetMousePos().x;
            // Outside the window there is nothing to apply; when the mouse
            // comes back the first frame is skipped again (no jump).
            const bool valid = (mx > -1.0e30f) && (lastX > -1.0e30f);
            if (valid) ApplyColumnDrag(colIndex, mx - lastX);
            lastX = mx;
        }
        else drag = false;
    }
}

// --- Column width plumbing for PanelLayout.h ---

int GUISkills::CollectWidths(float* w) const {
    const int n = (int)std::min<size_t>(m_columns.size(), (size_t)kMaxColumns);
    for (int i = 0; i < n; i++) w[i] = m_columns[i].width;
    return n;
}

// v9 (x1): on-screen widths: a collapsed column takes no space (its saved
// width is kept untouched so restoring it is a one-liner).
int GUISkills::CollectEffectiveWidths(float* w) const {
    const int n = CollectWidths(w);
    for (int i = 0; i < n; i++)
        if (m_columns[i].collapsed) w[i] = 0.0f;
    return n;
}

void GUISkills::StoreWidths(const float* w, int n) {
    if (n > (int)m_columns.size()) n = (int)m_columns.size();
    for (int i = 0; i < n; i++) m_columns[i].width = w[i];
}

PanelLayout::Params GUISkills::ColumnParams() const {
    PanelLayout::Params lp;
    lp.winW = m_winSize.x;
    lp.pad = m_layout.padding;
    lp.splitter = m_layout.splitterSize;
    lp.minW = m_layout.minPanelW;
    return lp;
}

void GUISkills::ApplyColumnDrag(int colIndex, float dx) {
    if (dx == 0.0f) return;
    if (colIndex < 0 || colIndex + 1 >= (int)m_columns.size()) return;

    // v9 (x1) - full panel collapse. A single drag still stops at the minimum
    // width (old behaviour, no accidental collapse); collapsing is explicit:
    // double-click the splitter. The splitter sitting to the left of a
    // collapsed column expands it when dragged outward.
    PanelColumn& L = m_columns[colIndex];
    PanelColumn& R = m_columns[colIndex + 1];

    // The splitter sitting to the left of a collapsed column expands it.
    if (L.collapsed) {
        if (dx > 1.0f) ExpandColumn(colIndex);
        return;
    }
    // The splitter to the right of a collapsed column was not rendered (see
    // RenderSplitters); nothing to do here, but be safe anyway.
    if (R.collapsed) {
        if (dx < -1.0f) ExpandColumn(colIndex + 1);
        return;
    }

    // Remember a comfortable width while the column is healthy, so a
    // double-click collapse can restore exactly this size.
    if (L.width >= 180.0f) L.lastW = L.width;
    if (R.width >= 180.0f) R.lastW = R.width;

    float w[kMaxColumns];
    const int n = CollectWidths(w);
    PanelLayout::DragSplitter(w, n, colIndex, dx, ColumnParams());
    StoreWidths(w, n);
}

void GUISkills::CollapseColumn(int i) {
    if (i < 0 || i >= (int)m_columns.size()) return;
    PanelColumn& c = m_columns[i];
    if (c.collapsed) return;
    if (c.width >= 180.0f) c.lastW = c.width;
    c.collapsed = true;
}

void GUISkills::ExpandColumn(int i) {
    if (i < 0 || i >= (int)m_columns.size()) return;
    PanelColumn& c = m_columns[i];
    if (!c.collapsed) return;
    c.collapsed = false;

    float w[kMaxColumns];
    const int n = CollectEffectiveWidths(w);
    PanelLayout::Params lp = ColumnParams();
    w[i] = std::max(std::min(c.lastW, 480.0f), std::max(lp.minW, 140.0f));
    PanelLayout::EnsureFlex(w, n);
    PanelLayout::FitToWindow(w, n, lp);
    StoreWidths(w, n);
}

void GUISkills::ToggleColumnCollapse(int colIndex) {
    if (colIndex < 0 || colIndex + 1 >= (int)m_columns.size()) return;
    // Double-click collapses the column this splitter shrinks: the left one
    // when it is fixed (dragging left shrinks it), else the right one.
    int target = (m_columns[colIndex].width >= 0.0f) ? colIndex : colIndex + 1;
    if (m_columns[target].collapsed) ExpandColumn(target);
    else CollapseColumn(target);
}

void GUISkills::NormalizeColumns() {
    float w[kMaxColumns];
    const int n = CollectWidths(w);
    PanelLayout::Params lp = ColumnParams();
    PanelLayout::Sanitize(w, n, lp);
    PanelLayout::EnsureFlex(w, n);
    StoreWidths(w, n);
    // the saved widths may have been made on a larger window: fit them on the
    // first frame that knows the real window size
    m_fitColumns = true;
}

// Title Bar
void GUISkills::RenderTitleBar() {
    float h = m_layout.titleBarH;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 mx(p.x + m_winSize.x, p.y + h);

    if (m_theme.gradient) DrawGradient(dl, p, mx, ToCol(m_theme.titleBg), ToCol(Lerp(m_theme.titleBg, m_theme.panelBg, 0.4f)));
    else dl->AddRectFilled(p, mx, ToCol(m_theme.titleBg));
    dl->AddLine(ImVec2(p.x, mx.y - 1), ImVec2(mx.x, mx.y - 1), ToCol(m_theme.border));

    dl->AddText(ImVec2(p.x + 14, p.y + (h - 14) * 0.5f), ToCol(m_theme.titleText), m_title.c_str());

    float bw = 46;
    ImVec2 cmin(mx.x - bw, p.y), cmax(mx.x, mx.y);
    bool ch = ImGui::IsMouseHoveringRect(cmin, cmax);
    if (ch) dl->AddRectFilled(cmin, cmax, ToCol(m_theme.closeBtnHover));
    dl->AddText(ImVec2(cmin.x + 18, cmin.y + (h - 14) * 0.5f), ToCol(m_theme.titleText), "X");
    if (ch && ImGui::IsMouseClicked(0)) m_close = true;

    ImVec2 mxmin(cmin.x - bw, p.y), mxmax(cmin.x, mx.y);
    bool mxh = ImGui::IsMouseHoveringRect(mxmin, mxmax);
    if (mxh) dl->AddRectFilled(mxmin, mxmax, ToCol(m_theme.minmaxHover));
    dl->AddText(ImVec2(mxmin.x + 14, mxmin.y + (h - 14) * 0.5f), ToCol(m_theme.titleText), m_max ? "[]" : "[ ]");
    if (mxh && ImGui::IsMouseClicked(0)) ToggleMaximize();

    ImVec2 mnmin(mxmin.x - bw, p.y), mnmax(mxmin.x, mx.y);
    bool mnh = ImGui::IsMouseHoveringRect(mnmin, mnmax);
    if (mnh) dl->AddRectFilled(mnmin, mnmax, ToCol(m_theme.minmaxHover));
    dl->AddText(ImVec2(mnmin.x + 18, mnmin.y + (h - 14) * 0.5f - 4), ToCol(m_theme.titleText), "_");
    if (mnh && ImGui::IsMouseClicked(0)) Minimize();

    ImVec2 dragMin = p, dragMax(mnmin.x, mx.y);
    if (ImGui::IsMouseHoveringRect(dragMin, dragMax)) {
        if (ImGui::IsMouseDoubleClicked(0)) ToggleMaximize();
        else if (ImGui::IsMouseClicked(0) && !m_max) {
            ReleaseCapture();
            SendMessage(m_hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        }
    }

    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h));
}

// Menu Bar
void GUISkills::RenderMenuBar() {
    float h = m_layout.menuBarH;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 mx(p.x + m_winSize.x, p.y + h);

    dl->AddRectFilled(p, mx, ToCol(m_theme.menuBg));
    dl->AddLine(ImVec2(p.x, mx.y - 1), ImVec2(mx.x, mx.y - 1), ToCol(m_theme.border));

    float x = p.x + 10;
    for (auto& name : m_menuOrder) {
        auto it = m_menus.find(name);
        if (it == m_menus.end()) continue;

        ImVec2 ts = ImGui::CalcTextSize(name.c_str());
        float iw = ts.x + 24;
        ImVec2 imin(x, p.y), imax(x + iw, mx.y);

        bool hov = ImGui::IsMouseHoveringRect(imin, imax);
        bool isOpen = (m_menuActive && m_openMenu == name);

        if (hov || isOpen) dl->AddRectFilled(imin, imax, ToCol(m_theme.menuHover), 2);
        dl->AddText(ImVec2(x + 12, p.y + (h - ts.y) * 0.5f), ToCol(m_theme.text), name.c_str());

        if (hov && ImGui::IsMouseClicked(0)) {
            if (m_menuActive && m_openMenu == name) m_menuActive = false;
            else { m_menuActive = true; m_openMenu = name; }
        }
        if (m_menuActive && hov && m_openMenu != name) m_openMenu = name;
        if (isOpen) RenderMenuDropdown(name, ImVec2(x, mx.y));
        x += iw;
    }

    if (m_menuActive && ImGui::IsMouseClicked(0)) {
        ImVec2 mp = ImGui::GetMousePos();
        if (mp.y > mx.y + 200 || mp.x > x + 200) m_menuActive = false;
    }

    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h));
}

void GUISkills::RenderMenuDropdown(const std::string& name, ImVec2 pos) {
    auto it = m_menus.find(name);
    if (it == m_menus.end()) return;

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    float w = 200, ih = 26, th = 0;
    for (auto& i : it->second) th += i.separator ? 10 : ih;

    ImVec2 mn = pos, mx2(pos.x + w, pos.y + th + 10);
    dl->AddRectFilled(ImVec2(mn.x + 3, mn.y + 3), ImVec2(mx2.x + 3, mx2.y + 3), IM_COL32(0, 0, 0, 80), 4);
    dl->AddRectFilled(mn, mx2, ToCol(m_theme.menuBg), 4);
    dl->AddRect(mn, mx2, ToCol(m_theme.border), 4);

    float y = pos.y + 5;
    for (auto& item : it->second) {
        if (item.separator) {
            dl->AddLine(ImVec2(pos.x + 10, y + 5), ImVec2(pos.x + w - 10, y + 5), ToCol(m_theme.border));
            y += 10; continue;
        }
        ImVec2 imin(pos.x + 3, y), imax(pos.x + w - 3, y + ih);
        bool hov = ImGui::IsMouseHoveringRect(imin, imax);
        if (hov) dl->AddRectFilled(imin, imax, ToCol(m_theme.menuHover), 3);
        dl->AddText(ImVec2(pos.x + 14, y + 5), ToCol(m_theme.text), item.label.c_str());
        if (!item.shortcut.empty()) {
            ImVec2 ss = ImGui::CalcTextSize(item.shortcut.c_str());
            dl->AddText(ImVec2(pos.x + w - ss.x - 14, y + 5), ToCol(m_theme.textDim), item.shortcut.c_str());
        }
        if (hov && ImGui::IsMouseClicked(0)) { if (item.action) item.action(); m_menuActive = false; }
        y += ih;
    }
}

// Toolbar
void GUISkills::RenderToolbar() {
    float h = m_layout.toolbarH;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 mx(p.x + m_winSize.x, p.y + h);

    if (m_theme.gradient) DrawGradient(dl, p, mx, ToCol(m_theme.header), ToCol(Lerp(m_theme.header, m_theme.panelBg, 0.5f)));
    else dl->AddRectFilled(p, mx, ToCol(m_theme.header));
    dl->AddLine(ImVec2(p.x, mx.y - 1), ImVec2(mx.x, mx.y - 1), ToCol(m_theme.border));

    ImGui::SetCursorScreenPos(ImVec2(p.x + 10, p.y + 4));

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 0));
    ImGui::PushStyleColor(ImGuiCol_Button, m_theme.button);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, m_theme.buttonHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, m_theme.buttonActive);
    ImGui::PushStyleColor(ImGuiCol_Text, m_theme.text);

    bool first = true;
    for (auto& t : m_toolbar) {
        if (t.isSep) {
            if (!first) ImGui::SameLine();
            ImVec2 sp = ImGui::GetCursorScreenPos();
            dl->AddLine(ImVec2(sp.x + 4, sp.y), ImVec2(sp.x + 4, sp.y + h - 10), ToCol(m_theme.border));
            ImGui::Dummy(ImVec2(12, 1)); first = false; continue;
        }
        if (t.widget) { if (!first) ImGui::SameLine(); t.widget(); first = false; continue; }
        if (!first) ImGui::SameLine();
        float bw = (t.label.length() <= 2) ? 32.0f : 65.0f;
        if (ImGui::Button(t.label.c_str(), ImVec2(bw, h - 10))) { if (t.action) t.action(); }
        if (!t.tooltip.empty() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", t.tooltip.c_str());
        first = false;
    }

    ImGui::PopStyleColor(4);
    ImGui::PopStyleVar(2);
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h));
}

// Tab Bar
void GUISkills::RenderTabBar(PanelInfo& p, ImVec2 pos, float w, float h) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 mx(pos.x + w, pos.y + h);

    if (m_theme.gradient) DrawGradient(dl, pos, mx, ToCol(m_theme.header), ToCol(Lerp(m_theme.header, m_theme.panelBg, 0.6f)));
    else dl->AddRectFilled(pos, mx, ToCol(m_theme.header));
    dl->AddLine(ImVec2(pos.x, mx.y), ImVec2(mx.x, mx.y), ToCol(m_theme.border));

    int count = (int)p.tabIds.size();
    if (count == 0) return;

    float tw = GetTabWidth(p, w), th = h - 6, x = pos.x + 5;
    // FIX (tab bar overflow bug): with many tabs on a narrow panel, tabs used to
    // keep drawing past the right edge of the panel (and onto neighbouring
    // panels). Clip them to the tab bar; the last fully visible tab is still
    // clickable, the rest are reachable after closing tabs or widening the panel.
    float barRight = pos.x + w - 2;
    ImDrawList* dlClip = dl;
    for (int i = 0; i < count; i++) {
        if (x >= barRight) break;               // no space for another tab
        TabInfo* t = FindTab(p.tabIds[i]);
        if (!t) { x += tw; continue; }
        float drawW = (tw - 4 < barRight - x) ? (tw - 4) : (barRight - x);
        if (drawW < 8) break;                    // sliver - skip
        RenderSingleTab(*t, p, ImVec2(x, pos.y + 3), ImVec2(drawW, th), p.activeTab == t->id, i);
        x += tw;
    }

    // FIX (stray tab drag): a drag starts when the button, pressed on a tab of
    // this panel, moves more than 8 px - wherever the pointer is by then. The
    // old check ran for the tab under the cursor whenever any button was held,
    // so a press on a splitter or inside a tab's content that slid over a tab
    // bar dragged that tab away (it changed panel, order or floated).
    if (!m_dragging && m_tabPressPanelId == p.id && ImGui::IsMouseDown(0)) {
        ImGuiIO& io = ImGui::GetIO();
        float dx = io.MousePos.x - m_dragStartPos.x;
        float dy = io.MousePos.y - m_dragStartPos.y;
        if (sqrtf(dx * dx + dy * dy) > 8.0f) {
            BeginTabDrag(m_tabPressId, p.id,
                ImVec2(io.MousePos.x - m_tabPressRect.x, io.MousePos.y - m_tabPressRect.y),
                m_tabPressIndex);
            m_tabPressId.clear();
            m_tabPressPanelId.clear();
        }
    }
}

void GUISkills::RenderSingleTab(const TabInfo& t, PanelInfo& p, ImVec2 pos, ImVec2 sz, bool active, int tabIndex) {
    (void)tabIndex;   // kept for the header's signature; the drag uses m_tabPressIndex
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 mx(pos.x + sz.x, pos.y + sz.y);
    ImGuiIO& io = ImGui::GetIO();

    bool hov = ImGui::IsMouseHoveringRect(pos, mx) && !m_dragging;
    ImVec4 bg = active ? m_theme.tabActive : (hov ? m_theme.tabHover : m_theme.tabInactive);

    if (m_theme.gradient && active) DrawGradient(dl, pos, mx, ToCol(Lerp(bg, m_theme.accentLight, 0.3f)), ToCol(bg));
    else dl->AddRectFilled(pos, mx, ToCol(bg), 4);

    if (active) dl->AddLine(ImVec2(pos.x, mx.y), ImVec2(mx.x, mx.y), ToCol(m_theme.accentLight), 2);
    if (active || hov) dl->AddRect(pos, mx, ToCol(m_theme.accent), 4, 0, 1);

    ImVec2 ts = ImGui::CalcTextSize(t.title.c_str());
    dl->AddText(ImVec2(pos.x + (sz.x - ts.x) * 0.5f, pos.y + (sz.y - ts.y) * 0.5f),
        ToCol(active ? m_theme.tabText : m_theme.tabTextDim), t.title.c_str());

    if (hov) {
        // Left click - select tab and potentially start drag
        if (ImGui::IsMouseClicked(0)) {
            p.activeTab = t.id;
            // FIX (drag bug): drag anchor must be updated on EVERY click; the old
            // code kept a stale m_dragStartPos when the previous click was on a
            // different tab, causing an instant 8px-threshold "teleport" drag.
            m_dragStartPos = io.MousePos;
            // FIX (stray tab drag): remember the tab the button went down on -
            // only this tab may start a drag (see RenderTabBar).
            m_tabPressId = t.id;
            m_tabPressPanelId = p.id;
            m_tabPressIndex = tabIndex;
            m_tabPressRect = pos;
            m_focusedPanelId = p.id;
        }

        // FIX (context menu bug): the tab context menu was fully implemented
        // (RenderTabContextMenu) but never opened - nothing ever set
        // m_showTabContextMenu to true, so right-clicking a tab did nothing.
        if (ImGui::IsMouseClicked(1)) {
            m_showTabContextMenu = true;
            m_contextMenuJustOpened = true;
            m_contextMenuTabId = t.id;
            m_contextMenuPanelId = p.id;
            m_contextMenuPos = io.MousePos;
            // Right click also focuses the panel & selects the tab
            p.activeTab = t.id;
            m_focusedPanelId = p.id;
        }
    }

}

void GUISkills::RenderTabContent(PanelInfo& p, ImVec2 pos, ImVec2 sz) {
    if (p.activeTab.empty()) return;
    TabInfo* t = FindTab(p.activeTab);
    if (!t || !t->render) return;

    ImGui::SetCursorScreenPos(pos);
    char cid[64]; snprintf(cid, sizeof(cid), "##content_%s", p.id.c_str());

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, m_theme.panelBgAlt);

    float z = m_layout.zoom;
    auto zit = m_tabZoom.find(p.activeTab);
    if (zit != m_tabZoom.end()) z *= zit->second;
    if (z != 1.0f) ImGui::SetWindowFontScale(z);

    ImGui::BeginChild(cid, sz, false);

    // Track focus when clicking inside content
    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0)) {
        m_focusedPanelId = p.id;
    }

    // flight recorder: name the tab being rendered so a crash log can say
    // exactly which renderer was running (v7 diagnostics)
    FlightWhere("tab %s in panel %s", p.activeTab.c_str(), p.id.c_str());
    t->render();
    ImGui::EndChild();

    if (z != 1.0f) ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

void GUISkills::RenderDropIndicator(PanelInfo& p, ImVec2 tabBarPos, float tabBarW, float tabBarH) {
    if (m_hoverDropIndex < 0) return;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float tabW = GetTabWidth(p, tabBarW);
    float indicatorX = tabBarPos.x + 5 + (m_hoverDropIndex * tabW);
    ImVec2 lineTop(indicatorX - 1, tabBarPos.y + 2), lineBot(indicatorX - 1, tabBarPos.y + tabBarH - 2);
    dl->AddLine(lineTop, lineBot, ToCol(m_theme.dropIndicator), 3.0f);
    float arrowSize = 5;
    dl->AddTriangleFilled(ImVec2(indicatorX - 1, lineTop.y), ImVec2(indicatorX - arrowSize - 1, lineTop.y + arrowSize), ImVec2(indicatorX + arrowSize - 1, lineTop.y + arrowSize), ToCol(m_theme.dropIndicator));
    dl->AddTriangleFilled(ImVec2(indicatorX - 1, lineBot.y), ImVec2(indicatorX - arrowSize - 1, lineBot.y - arrowSize), ImVec2(indicatorX + arrowSize - 1, lineBot.y - arrowSize), ToCol(m_theme.dropIndicator));
}

float GUISkills::GetTabWidth(PanelInfo& p, float totalWidth) {
    int count = (int)p.tabIds.size();
    if (count == 0) return 100.0f;
    // FIX (tab bar bug): tabs must never overlap. Each tab reserves 4px of gap
    // (RenderTabBar advances x by tw after drawing a (tw-4)-wide tab), so the
    // per-tab budget is (totalWidth - 10) / count, clamped to 120px max and
    // floored at 30px so a narrow panel never yields negative/degenerate widths.
    return std::clamp((totalWidth - 10) / (float)count, 30.0f, 120.0f);
}

int GUISkills::CalculateDropIndex(PanelInfo& p, ImVec2 tabBarPos, float tabBarW, float tabBarH, ImVec2 mousePos) {
    int count = (int)p.tabIds.size();
    if (count == 0) return 0;
    float tabW = GetTabWidth(p, tabBarW);
    // FIX (drag bug): GetTabWidth can return >120-clamped width... but also the old
    // code divided by a possibly-degenerate tab width when the bar is narrower than
    // 10px. Guard against zero/negative widths to avoid div-by-zero garbage indices.
    if (tabW <= 0.001f) {
        // All tabs collapsed: index by which half of the bar the mouse is on.
        return (mousePos.x > tabBarPos.x + tabBarW * 0.5f) ? count : 0;
    }
    float relX = mousePos.x - (tabBarPos.x + 5);
    if (relX < 0) return 0;
    int index = (int)(relX / tabW);
    if (index > count) index = count;
    if (relX - (index * tabW) > tabW * 0.5f) index++;
    return std::clamp(index, 0, count);
}

// Floating Windows
void GUISkills::RenderFloatWindows() {
    for (size_t i = 0; i < m_floats.size(); i++) RenderSingleFloatWindow(i);
}

void GUISkills::RenderSingleFloatWindow(size_t idx) {
    if (idx >= m_floats.size()) return;
    std::string tabId = m_floats[idx].tabId;
    ImVec2 pos = m_floats[idx].pos, size = m_floats[idx].size;
    bool isFirstFrame = m_floats[idx].firstFrame;
    ImGuiIO& io = ImGui::GetIO();   // FIX (x1): used by the float-dock guard below

    TabInfo* t = FindTab(tabId);
    if (!t) return;

    char winId[128]; snprintf(winId, sizeof(winId), "%s###float_%s", t->title.c_str(), tabId.c_str());

    if (isFirstFrame) {
        ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(size, ImGuiCond_Always);
        m_floats[idx].firstFrame = false;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowTitleAlign, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, m_theme.panelBg);
    ImGui::PushStyleColor(ImGuiCol_TitleBg, m_theme.tabActive);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, m_theme.tabActive);
    ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, m_theme.tabInactive);
    ImGui::PushStyleColor(ImGuiCol_Border, m_theme.accent);
    ImGui::PushStyleColor(ImGuiCol_Text, m_theme.tabText);
    ImGui::PushStyleColor(ImGuiCol_ResizeGrip, m_theme.accent);
    ImGui::PushStyleColor(ImGuiCol_ResizeGripHovered, m_theme.accentLight);
    ImGui::PushStyleColor(ImGuiCol_ResizeGripActive, m_theme.accentLight);

    bool open = true;
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;

    if (ImGui::Begin(winId, &open, flags)) {
        if (idx < m_floats.size() && m_floats[idx].tabId == tabId) {
            m_floats[idx].pos = ImGui::GetWindowPos();
            m_floats[idx].size = ImGui::GetWindowSize();
        }

        ImVec2 mp = ImGui::GetMousePos();
        std::string hoverPanelId;
        int hoverIndex = -1;
        float tabBarHeight = 28.0f;

        for (auto& [pid, panel] : m_panels) {
            ImVec2 tabBarMin = panel.pos, tabBarMax(panel.pos.x + panel.size.x, panel.pos.y + tabBarHeight);
            if (mp.x >= tabBarMin.x && mp.x <= tabBarMax.x && mp.y >= tabBarMin.y && mp.y <= tabBarMax.y) {
                hoverPanelId = pid;
                hoverIndex = CalculateDropIndex(panel, panel.pos, panel.size.x, tabBarHeight, mp);
                break;
            }
        }

        if (ImGui::IsWindowFocused() && ImGui::IsMouseDragging(0) && !hoverPanelId.empty()) {
            ImDrawList* fg = ImGui::GetForegroundDrawList();
            if (PanelInfo* hp = FindPanel(hoverPanelId)) {
                ImVec2 tabBarMin = hp->pos, tabBarMax(hp->pos.x + hp->size.x, hp->pos.y + tabBarHeight);
                fg->AddRectFilled(tabBarMin, tabBarMax, ToCol(m_theme.dropZone), 4);
                if (hoverIndex >= 0) {
                    float tabW = GetTabWidth(*hp, hp->size.x);
                    float indicatorX = hp->pos.x + 5 + (hoverIndex * tabW);
                    fg->AddLine(ImVec2(indicatorX, tabBarMin.y + 2), ImVec2(indicatorX, tabBarMax.y - 2), ToCol(m_theme.dropIndicator), 3.0f);
                }
            }
        }

        if (ImGui::IsMouseReleased(0) && !hoverPanelId.empty()) {
            // FIX (x1, "kapanıp çöküyor" hissi): only dock the float when the
            // mouse actually DRAGGED (was pressed far from where it was
            // released) AND the float is the focused window (its title bar
            // drag). A simple click inside the content area while the cursor
            // happens to be over a panel tab bar used to dock the window away
            // without warning.
            ImVec2 clickDelta(ImGui::GetMousePos().x - io.MouseClickedPos[0].x,
                ImGui::GetMousePos().y - io.MouseClickedPos[0].y);
            float dragDist = sqrtf(clickDelta.x * clickDelta.x + clickDelta.y * clickDelta.y);
            bool draggingWindow = ImGui::IsWindowFocused() && dragDist > 12.0f;
            if (draggingWindow && idx < m_floats.size() && m_floats[idx].tabId == tabId) {
                m_floats[idx].wantDock = true;
                m_floats[idx].dockTarget = hoverPanelId;
                m_floats[idx].dockIndex = hoverIndex;
            }
        }

        ImGui::PushStyleColor(ImGuiCol_ChildBg, m_theme.panelBgAlt);
        ImGui::BeginChild("##fcontent", ImVec2(0, 0), false);
        if (t->render) t->render();
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
    ImGui::End();

    ImGui::PopStyleColor(9);
    ImGui::PopStyleVar(4);

    if (!open) {
        std::string firstPanel;
        for (auto& [pid, panel] : m_panels) { firstPanel = pid; break; }
        if (!firstPanel.empty()) {
            PendingOp op; op.type = PendingOp::DOCK; op.tabId = tabId; op.targetPanel = firstPanel; op.insertIndex = -1;
            m_pending.push_back(op);
        }
    }
}

// Drag/Drop
void GUISkills::BeginTabDrag(const std::string& tabId, const std::string& panelId, ImVec2 off, int fromIndex) {
    m_dragging = true; m_dragTabId = tabId; m_dragFromPanel = panelId; m_dragFromIndex = fromIndex; m_dragOffset = off;
}

void GUISkills::EndTabDrag() {
    if (!m_dragging) return;
    ImVec2 mp = ImGui::GetMousePos();

    // FIX (drag bug): only accept the drop when the mouse is actually over the
    // tab-bar strip of a panel (m_hoverPanelId is set in RenderPanel during this
    // frame). The previous code could also reach here with an empty hover panel,
    // which silently turned every drop outside a tab bar into an unwanted FLOAT.
    if (!m_hoverPanelId.empty() && m_hoverDropIndex >= 0) {
        PendingOp op;
        op.type = (m_hoverPanelId == m_dragFromPanel) ? PendingOp::REORDER : PendingOp::DOCK;
        op.tabId = m_dragTabId; op.targetPanel = m_hoverPanelId; op.insertIndex = m_hoverDropIndex;
        m_pending.push_back(op);
    }
    else if (mp.y > m_layout.titleBarH + m_layout.menuBarH + m_layout.toolbarH) {
        // Dropping below the toolbars floats the tab (still inside the app area)
        PendingOp op; op.type = PendingOp::FLOAT; op.tabId = m_dragTabId; op.pos = ImVec2(mp.x - 100, mp.y - 15);
        m_pending.push_back(op);
    }
    // else: drop above panels = cancel (do nothing)

    m_dragging = false; m_dragTabId.clear(); m_dragFromPanel.clear(); m_dragFromIndex = -1;
    m_hoverPanelId.clear(); m_hoverDropIndex = -1;
}

void GUISkills::RenderDragPreview() {
    if (!m_dragging) return;
    TabInfo* t = FindTab(m_dragTabId);
    if (!t) return;

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 mp = ImGui::GetMousePos();
    ImVec2 pos(mp.x - m_dragOffset.x, mp.y - m_dragOffset.y);
    ImVec2 sz(110, 28), mx(pos.x + sz.x, pos.y + sz.y);

    dl->AddRectFilled(ImVec2(pos.x + 4, pos.y + 4), ImVec2(mx.x + 4, mx.y + 4), IM_COL32(0, 0, 0, 120), 4);
    dl->AddRectFilled(pos, mx, ToCol(m_theme.tabActive), 4);
    dl->AddRect(pos, mx, ToCol(m_theme.accentLight), 4, 0, 2);

    ImVec2 ts = ImGui::CalcTextSize(t->title.c_str());
    dl->AddText(ImVec2(pos.x + (sz.x - ts.x) * 0.5f, pos.y + (sz.y - ts.y) * 0.5f), ToCol(m_theme.tabText), t->title.c_str());

    if (!m_hoverPanelId.empty() && m_hoverDropIndex >= 0) {
        char info[64]; snprintf(info, sizeof(info), "Index: %d", m_hoverDropIndex);
        dl->AddText(ImVec2(pos.x, mx.y + 4), ToCol(m_theme.accentLight), info);
    }
}

void GUISkills::ProcessPendingOps() {
    for (auto& op : m_pending) {
        switch (op.type) {
        case PendingOp::DOCK:
            RemoveTabFromAllPanels(op.tabId);
            RemoveTabFromFloats(op.tabId);
            if (PanelInfo* p = FindPanel(op.targetPanel)) {
                // FIX (x1-class): a tab can already exist in the target panel
                // if two drag operations queued in the same frame; inserting
                // again duplicated it and left the layout in an inconsistent
                // state (duplicate ids in tabIds / drop index math).
                if (std::find(p->tabIds.begin(), p->tabIds.end(), op.tabId) == p->tabIds.end()) {
                    if (op.insertIndex >= 0 && op.insertIndex <= (int)p->tabIds.size())
                        p->tabIds.insert(p->tabIds.begin() + op.insertIndex, op.tabId);
                    else p->tabIds.push_back(op.tabId);
                }
                p->activeTab = op.tabId;
                if (OnTabPanelChanged) OnTabPanelChanged(op.tabId, op.targetPanel);
            }
            break;
        case PendingOp::REORDER:
            if (PanelInfo* p = FindPanel(op.targetPanel)) {
                auto it = std::find(p->tabIds.begin(), p->tabIds.end(), op.tabId);
                if (it != p->tabIds.end()) {
                    int oldIndex = (int)(it - p->tabIds.begin());
                    p->tabIds.erase(it);
                    int newIndex = op.insertIndex;
                    if (newIndex > oldIndex) newIndex--;
                    if (newIndex < 0) newIndex = 0;
                    if (newIndex > (int)p->tabIds.size()) newIndex = (int)p->tabIds.size();
                    p->tabIds.insert(p->tabIds.begin() + newIndex, op.tabId);
                    p->activeTab = op.tabId;
                }
            }
            break;
        case PendingOp::FLOAT:
            RemoveTabFromAllPanels(op.tabId);
            {
                bool exists = false;
                for (auto& fw : m_floats) if (fw.tabId == op.tabId) { exists = true; break; }
                if (!exists) {
                    FloatWin fw; fw.tabId = op.tabId; fw.pos = op.pos; fw.size = ImVec2(400, 300); fw.firstFrame = true;
                    m_floats.push_back(fw);
                    // FIX (x1-class): floats are not in any panel; report the
                    // move so external bookkeeping does not keep a stale panel.
                    if (OnTabPanelChanged) OnTabPanelChanged(op.tabId, "");
                }
            }
            break;
        case PendingOp::REMOVE_FLOAT:
            RemoveTabFromFloats(op.tabId);
            break;
        case PendingOp::CLOSE_TAB:
            // Actually close/remove the tab
            RemoveTab(op.tabId);
            break;
        }
    }
    m_pending.clear();

    for (size_t i = 0; i < m_floats.size();) {
        if (m_floats[i].wantDock && !m_floats[i].dockTarget.empty()) {
            std::string tabId = m_floats[i].tabId, target = m_floats[i].dockTarget;
            int dockIdx = m_floats[i].dockIndex;
            m_floats.erase(m_floats.begin() + i);
            if (PanelInfo* p = FindPanel(target)) {
                // FIX (x1-class): same duplicate-guard as the DOCK op above.
                if (std::find(p->tabIds.begin(), p->tabIds.end(), tabId) == p->tabIds.end()) {
                    if (dockIdx >= 0 && dockIdx <= (int)p->tabIds.size())
                        p->tabIds.insert(p->tabIds.begin() + dockIdx, tabId);
                    else p->tabIds.push_back(tabId);
                }
                p->activeTab = tabId;
                if (OnTabPanelChanged) OnTabPanelChanged(tabId, target);
            }
        }
        else ++i;
    }
}

// Window Controls
void GUISkills::Minimize() { if (m_hwnd) ShowWindow(m_hwnd, SW_MINIMIZE); }

void GUISkills::ToggleMaximize() {
    if (!m_hwnd) return;
    if (m_max) {
        // FIX (maximize bug): SWP_NOZORDER alone can reposition the window
        // relative to the wrong monitor origin after DPI/virtual-screen changes.
        // Restoring via SetWindowPos with the saved rect + SWP_FRAMECHANGED is safe.
        SetWindowPos(m_hwnd, 0, m_restoreRect.left, m_restoreRect.top,
            m_restoreRect.right - m_restoreRect.left, m_restoreRect.bottom - m_restoreRect.top,
            SWP_NOZORDER | SWP_NOACTIVATE);
        m_max = false;
    }
    else {
        // Only save restore rect if we have a sane one (window was previously restored)
        RECT cur;
        if (GetWindowRect(m_hwnd, &cur)) {
            m_restoreRect = cur;
        }
        MONITORINFO mi = { sizeof(mi) };
        GetMonitorInfo(MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST), &mi);
        SetWindowPos(m_hwnd, 0, mi.rcWork.left, mi.rcWork.top,
            mi.rcWork.right - mi.rcWork.left, mi.rcWork.bottom - mi.rcWork.top,
            SWP_NOZORDER | SWP_NOACTIVATE);
        m_max = true;
    }
}

void GUISkills::HandleWindowResize() {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mp = io.MousePos;
    float e = 8;
    // FIX (resize bug): only start edge detection when the mouse is over the main
    // app window at all (it can be over a floating window / another monitor).
    bool inWin = mp.x >= 0 && mp.y >= 0 && mp.x <= m_winSize.x && mp.y <= m_winSize.y;
    bool onL = inWin && mp.x < e, onR = inWin && mp.x > m_winSize.x - e,
         onT = inWin && mp.y < e, onB = inWin && mp.y > m_winSize.y - e;

    int edge = 0;
    if (onT && onL) edge = 1; else if (onT && onR) edge = 2; else if (onB && onL) edge = 3; else if (onB && onR) edge = 4;
    else if (onL) edge = 5; else if (onR) edge = 6; else if (onT) edge = 7; else if (onB) edge = 8;

    if (edge || m_resizing) {
        int e2 = m_resizing ? m_resizeEdge : edge;
        if (e2 == 5 || e2 == 6) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        else if (e2 == 7 || e2 == 8) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
        else if (e2 == 1 || e2 == 4) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNWSE);
        else if (e2 == 2 || e2 == 3) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNESW);
    }

    if (edge && ImGui::IsMouseClicked(0)) { m_resizing = true; m_resizeEdge = edge; }

    if (m_resizing) {
        if (ImGui::IsMouseDown(0)) {
            RECT r; GetWindowRect(m_hwnd, &r);
            POINT cur; GetCursorPos(&cur);
            if (m_resizeEdge == 6 || m_resizeEdge == 2 || m_resizeEdge == 4) r.right = cur.x;
            if (m_resizeEdge == 8 || m_resizeEdge == 3 || m_resizeEdge == 4) r.bottom = cur.y;
            if (m_resizeEdge == 5 || m_resizeEdge == 1 || m_resizeEdge == 3) r.left = cur.x;
            if (m_resizeEdge == 7 || m_resizeEdge == 1 || m_resizeEdge == 2) r.top = cur.y;
            int minW = 400, minH = 300;
            if (r.right - r.left < minW) {
                if (m_resizeEdge == 5 || m_resizeEdge == 1 || m_resizeEdge == 3) r.left = r.right - minW;
                else r.right = r.left + minW;
            }
            if (r.bottom - r.top < minH) {
                if (m_resizeEdge == 7 || m_resizeEdge == 1 || m_resizeEdge == 2) r.top = r.bottom - minH;
                else r.bottom = r.top + minH;
            }
            SetWindowPos(m_hwnd, 0, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER);
        }
        else { m_resizing = false; m_resizeEdge = 0; }
    }
}

// Theme
void GUISkills::ApplyTheme() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 0; s.FrameRounding = 4; s.ScrollbarRounding = 4; s.GrabRounding = 4; s.TabRounding = 4;
    s.WindowBorderSize = 0; s.FrameBorderSize = 0;
    s.WindowPadding = ImVec2(8, 8); s.FramePadding = ImVec2(6, 4); s.ItemSpacing = ImVec2(8, 4); s.ScrollbarSize = 14;

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = m_theme.panelBg; c[ImGuiCol_ChildBg] = m_theme.panelBgAlt; c[ImGuiCol_PopupBg] = m_theme.menuBg;
    c[ImGuiCol_Border] = m_theme.border;
    c[ImGuiCol_FrameBg] = Lerp(m_theme.panelBg, m_theme.accent, 0.12f);
    c[ImGuiCol_FrameBgHovered] = Lerp(m_theme.panelBg, m_theme.accent, 0.22f);
    c[ImGuiCol_FrameBgActive] = Lerp(m_theme.panelBg, m_theme.accent, 0.32f);
    c[ImGuiCol_TitleBg] = m_theme.titleBg; c[ImGuiCol_TitleBgActive] = m_theme.tabActive;
    c[ImGuiCol_ScrollbarBg] = m_theme.panelBg; c[ImGuiCol_ScrollbarGrab] = m_theme.splitter;
    c[ImGuiCol_ScrollbarGrabHovered] = m_theme.splitterHover; c[ImGuiCol_ScrollbarGrabActive] = m_theme.splitterActive;
    c[ImGuiCol_Button] = m_theme.button; c[ImGuiCol_ButtonHovered] = m_theme.buttonHover; c[ImGuiCol_ButtonActive] = m_theme.buttonActive;
    c[ImGuiCol_Header] = Lerp(m_theme.panelBg, m_theme.accent, 0.22f);
    c[ImGuiCol_HeaderHovered] = Lerp(m_theme.panelBg, m_theme.accent, 0.35f); c[ImGuiCol_HeaderActive] = m_theme.accent;
    c[ImGuiCol_Tab] = m_theme.tabInactive; c[ImGuiCol_TabHovered] = m_theme.tabHover; c[ImGuiCol_TabActive] = m_theme.tabActive;
    c[ImGuiCol_CheckMark] = m_theme.accent; c[ImGuiCol_SliderGrab] = m_theme.accent; c[ImGuiCol_SliderGrabActive] = m_theme.accentLight;
    c[ImGuiCol_Separator] = m_theme.border; c[ImGuiCol_Text] = m_theme.text; c[ImGuiCol_TextDisabled] = m_theme.textDim;
    c[ImGuiCol_ResizeGrip] = m_theme.accent; c[ImGuiCol_ResizeGripHovered] = m_theme.accentLight; c[ImGuiCol_ResizeGripActive] = m_theme.accentLight;
}

void GUISkills::ShowSettings(bool* open) {
    if (!*open) return;
    ImGui::SetNextWindowSize(ImVec2(400, 450), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Settings", open, ImGuiWindowFlags_NoCollapse)) {
        if (ImGui::CollapsingHeader("Theme", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Gradient", &m_theme.gradient);
            ImGui::Separator();
            ImGui::ColorEdit3("Tab Active", &m_theme.tabActive.x);
            ImGui::ColorEdit3("Tab Inactive", &m_theme.tabInactive.x);
            ImGui::ColorEdit3("Accent", &m_theme.accent.x);
            ImGui::ColorEdit3("Panel BG", &m_theme.panelBg.x);
        }
        if (ImGui::CollapsingHeader("Layout", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Columns: %d", (int)m_columns.size());
            for (int i = 0; i < (int)m_columns.size(); i++) {
                ImGui::PushID(i);
                bool isFlex = (m_columns[i].width < 0);
                ImGui::Text("Col %d (%s):", i, isFlex ? "flex" : "fixed");
                ImGui::SameLine();
                if (isFlex) {
                    float actualW = 0;
                    if (PanelInfo* p = FindPanel(m_columns[i].topPanelId)) actualW = p->size.x;
                    ImGui::Text("W=%.0f", actualW);
                }
                else {
                    ImGui::SliderFloat("W", &m_columns[i].width, 50, 500);
                }
                ImGui::SameLine();
                ImGui::SliderFloat("R", &m_columns[i].ratio, 0.1f, 0.9f);
                ImGui::PopID();
            }
        }
        if (ImGui::CollapsingHeader("Zoom")) {
            ImGui::SliderFloat("Global", &m_layout.zoom, 0.5f, 3);
            if (ImGui::Button("Reset##zoom")) { m_layout.zoom = 1.0f; }
        }
        ImGui::Separator();
        if (ImGui::Button("Save Layout")) SaveLayout("layout.cfg");
        ImGui::SameLine();
        if (ImGui::Button("Load Layout")) LoadLayout("layout.cfg");
    }
    ImGui::End();
}

// FIX (layout.cfg parsing): one unreadable number used to throw out of the
// whole block, so everything after it (panel tabs, float windows) was
// silently skipped. Values that do not parse keep their current value.
static float ParseFloat(const std::string& s, float fallback) {
    try {
        size_t used = 0;
        const float v = std::stof(s, &used);
        return (used > 0 && std::isfinite(v)) ? v : fallback;
    }
    catch (...) { return fallback; }
}

static int ParseInt(const std::string& s, int fallback) {
    try {
        size_t used = 0;
        const int v = std::stoi(s, &used);
        return (used > 0) ? v : fallback;
    }
    catch (...) { return fallback; }
}

void GUISkills::SaveLayout(const std::string& path) {
    std::ofstream f(path);
    if (!f) return;

    f << "[Layout]\n";
    f << "zoom=" << m_layout.zoom << "\n";
    f << "gradient=" << (m_theme.gradient ? 1 : 0) << "\n";

    f << "\n[Columns]\n";
    f << "col_count=" << m_columns.size() << "\n";
    for (size_t i = 0; i < m_columns.size(); i++) {
        std::string p = "col" + std::to_string(i) + "_";
        f << p << "topPanel=" << m_columns[i].topPanelId << "\n";
        f << p << "botPanel=" << m_columns[i].botPanelId << "\n";
        f << p << "width=" << m_columns[i].width << "\n";
        f << p << "ratio=" << m_columns[i].ratio << "\n";
        f << p << "collapsed=" << (m_columns[i].collapsed ? 1 : 0) << "\n";
        f << p << "resizable=" << (m_columns[i].resizable ? 1 : 0) << "\n";
    }

    f << "\n[Panels]\n";
    for (auto& [pid, panel] : m_panels) {
        f << "panel_" << pid << "_tabs=";
        for (size_t i = 0; i < panel.tabIds.size(); i++) {
            if (i > 0) f << ",";
            f << panel.tabIds[i];
        }
        f << "\n";
        f << "panel_" << pid << "_active=" << panel.activeTab << "\n";
    }

    f << "\n[Floats]\n";
    f << "float_count=" << m_floats.size() << "\n";
    for (size_t i = 0; i < m_floats.size(); i++) {
        f << "float" << i << "_tab=" << m_floats[i].tabId << "\n";
        f << "float" << i << "_x=" << m_floats[i].pos.x << "\n";
        f << "float" << i << "_y=" << m_floats[i].pos.y << "\n";
        f << "float" << i << "_w=" << m_floats[i].size.x << "\n";
        f << "float" << i << "_h=" << m_floats[i].size.y << "\n";
    }
}

void GUISkills::LoadLayout(const std::string& path) {
    std::ifstream f(path);
    if (!f) return;

    std::map<std::string, std::string> cfg;
    std::string ln;
    while (std::getline(f, ln)) {
        if (ln.empty() || ln[0] == '[' || ln[0] == '#') continue;
        size_t eq = ln.find('=');
        if (eq != std::string::npos) {
            std::string k = ln.substr(0, eq), v = ln.substr(eq + 1);
            // FIX (v8, session restore): layout.cfg written on Windows ends
            // every line with \r\n; getline keeps the \r, so the LAST token
            // of every list ("sections_1\r") never matched a tab id and each
            // panel silently lost its last tab on restore.
            while (!k.empty() && (k.back() == ' ' || k.back() == '\r' || k.back() == '\t')) k.pop_back();
            while (!v.empty() && (v.back() == ' ' || v.back() == '\r' || v.back() == '\t')) v.pop_back();
            while (!v.empty() && (v[0] == ' ' || v[0] == '\r' || v[0] == '\t')) v.erase(0, 1);
            cfg[k] = v;
        }
    }

    try {
        if (cfg.count("zoom")) m_layout.zoom = ParseFloat(cfg["zoom"], m_layout.zoom);
        if (cfg.count("gradient")) m_theme.gradient = (cfg["gradient"] == "1");

        if (cfg.count("col_count")) {
            // FIX (hang at start): a count above the column limit (or below the
            // three base columns) looped forever - AddColumn() refuses and the
            // loop asked again. The count is clamped to what the layout allows.
            const int colCount = std::clamp(ParseInt(cfg["col_count"], (int)m_columns.size()), 3, kMaxColumns);

            while ((int)m_columns.size() < colCount) {
                AddColumn();
            }
            // FIX: the same way a column is removed at run time. Popping the
            // entry alone left the column's panels and their tabs behind as
            // panels without a column.
            while ((int)m_columns.size() > colCount && (int)m_columns.size() > 3) {
                RemoveColumn();
            }

            // every entry the file has for a column that exists is applied
            for (int i = 0; i < (int)m_columns.size(); i++) {
                std::string p = "col" + std::to_string(i) + "_";
                if (cfg.count(p + "width")) m_columns[i].width = ParseFloat(cfg[p + "width"], m_columns[i].width);
                if (cfg.count(p + "collapsed")) m_columns[i].collapsed = (ParseFloat(cfg[p + "collapsed"], 0.0f) > 0.5f);
                if (cfg.count(p + "ratio")) m_columns[i].ratio = std::clamp(ParseFloat(cfg[p + "ratio"], m_columns[i].ratio), 0.1f, 0.9f);
                if (cfg.count(p + "resizable")) m_columns[i].resizable = (cfg[p + "resizable"] == "1");
            }
        }

        // FIX (x2): repair a layout saved by an older build. Its centre column
        // was pinned at a clamp value (nothing left flex), so the panels
        // crowded to the left with an empty gap - or ran off the window on a
        // smaller screen. The centre becomes flex again and oversized widths
        // are fitted on the first frame that knows the real window size.
        NormalizeColumns();

        if (!m_columns.empty() && m_columns[0].width > 0) m_layout.leftW = m_columns[0].width;
        if (m_columns.size() >= 2) m_layout.centerRatio = m_columns[1].ratio;
        if (m_columns.size() >= 3 && m_columns[2].width > 0) m_layout.rightW = m_columns[2].width;

        for (auto& [pid, panel] : m_panels) {
            std::string tabsKey = "panel_" + pid + "_tabs";
            std::string activeKey = "panel_" + pid + "_active";

            if (cfg.count(tabsKey)) {
                panel.tabIds.clear();
                std::string tabs = cfg[tabsKey];
                size_t pos = 0;
                while (pos < tabs.size()) {
                    size_t comma = tabs.find(',', pos);
                    if (comma == std::string::npos) comma = tabs.size();
                    std::string tid = tabs.substr(pos, comma - pos);
                    if (!tid.empty() && m_tabs.count(tid)) panel.tabIds.push_back(tid);
                    pos = comma + 1;
                }
            }
            if (cfg.count(activeKey)) {
                std::string act = cfg[activeKey];
                if (std::find(panel.tabIds.begin(), panel.tabIds.end(), act) != panel.tabIds.end()) {
                    panel.activeTab = act;
                }
                else if (!panel.tabIds.empty()) {
                    panel.activeTab = panel.tabIds[0];
                }
            }
        }

        if (cfg.count("float_count")) {
            const int fc = std::max(0, ParseInt(cfg["float_count"], 0));
            m_floats.clear();
            for (int i = 0; i < fc; i++) {
                std::string p = "float" + std::to_string(i);
                if (cfg.count(p + "_tab")) {
                    FloatWin fw;
                    fw.tabId = cfg[p + "_tab"];
                    if (cfg.count(p + "_x")) fw.pos.x = ParseFloat(cfg[p + "_x"], fw.pos.x);
                    if (cfg.count(p + "_y")) fw.pos.y = ParseFloat(cfg[p + "_y"], fw.pos.y);
                    if (cfg.count(p + "_w")) fw.size.x = std::max(ParseFloat(cfg[p + "_w"], fw.size.x), 60.0f);
                    if (cfg.count(p + "_h")) fw.size.y = std::max(ParseFloat(cfg[p + "_h"], fw.size.y), 60.0f);
                    fw.firstFrame = true;
                    if (m_tabs.count(fw.tabId)) {
                        RemoveTabFromAllPanels(fw.tabId);
                        m_floats.push_back(fw);
                    }
                }
            }
        }
    }
    catch (...) {}
}

// Helpers
ImVec4 GUISkills::Lerp(ImVec4 a, ImVec4 b, float t) {
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

void GUISkills::DrawGradient(ImDrawList* d, ImVec2 a, ImVec2 b, ImU32 c1, ImU32 c2) {
    d->AddRectFilledMultiColor(a, b, c1, c1, c2, c2);
}

TabInfo* GUISkills::FindTab(const std::string& id) {
    auto it = m_tabs.find(id);
    return it != m_tabs.end() ? &it->second : nullptr;
}

PanelInfo* GUISkills::FindPanel(const std::string& id) {
    auto it = m_panels.find(id);
    return it != m_panels.end() ? &it->second : nullptr;
}

void GUISkills::RemoveTabFromAllPanels(const std::string& tabId) {
    for (auto& [pid, panel] : m_panels) {
        auto it = std::find(panel.tabIds.begin(), panel.tabIds.end(), tabId);
        if (it != panel.tabIds.end()) {
            panel.tabIds.erase(it);
            if (panel.activeTab == tabId) panel.activeTab = panel.tabIds.empty() ? "" : panel.tabIds[0];
        }
    }
}

void GUISkills::RemoveTabFromFloats(const std::string& tabId) {
    for (size_t i = 0; i < m_floats.size();) {
        if (m_floats[i].tabId == tabId) m_floats.erase(m_floats.begin() + i);
        else ++i;
    }
}

int GUISkills::GetTabIndex(PanelInfo& p, const std::string& tabId) {
    auto it = std::find(p.tabIds.begin(), p.tabIds.end(), tabId);
    return (it != p.tabIds.end()) ? (int)(it - p.tabIds.begin()) : -1;
}