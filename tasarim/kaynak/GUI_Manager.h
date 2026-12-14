#pragma once
#include "GUI_Skills.h"
#include "InstanceManager.h"
#include <map>
#include <set>
#include <functional>

// Tab türleri
enum class DynamicTabType {
    Imports,
    Sections,
    Disasm,
    HexDump,
    Log,
    NavDis,
    NavHex,
    NavEdit,
    NavSearch,
    HWBP,
    Strings
};

struct DynamicTab {
    std::string tabId;        // imports_1, disasm_2
    int slotIndex;            // 1, 2, 3... (instance sırasına denk gelir)
    DynamicTabType type;
    std::string displayName;  // Imports(1), Disasm(2)
    std::string panelId;
};

struct DynamicPanel {
    std::string id;
    int columnIndex;
    bool isTop;
    std::vector<std::string> tabIds;
    std::string activeTab;
};

class GUIManager {
public:
    static GUIManager& I() { static GUIManager m; return m; }

    // === Panel Column Management ===
    void AddPanelColumn() {
        if ((int)m_columns.size() >= m_maxColumns) return;

        int idx = (int)m_columns.size();
        PanelColumn col;
        col.index = idx;
        col.topPanelId = "panel_" + std::to_string(idx) + "_top";
        col.botPanelId = "panel_" + std::to_string(idx) + "_bot";
        col.ratio = 0.5f;
        col.width = 200.0f;
        m_columns.push_back(col);

        GUI.CreatePanel(col.topPanelId, {});
        GUI.CreatePanel(col.botPanelId, {});

        RecalculateLayout();

        if (OnPanelColumnAdded) OnPanelColumnAdded(idx);
    }

    void RemovePanelColumn() {
        if ((int)m_columns.size() <= m_minColumns) return;

        auto& col = m_columns.back();

        MoveTabsFromPanel(col.topPanelId);
        MoveTabsFromPanel(col.botPanelId);

        RemoveTabsInPanel(col.topPanelId);
        RemoveTabsInPanel(col.botPanelId);

        int idx = col.index;
        m_columns.pop_back();

        RecalculateLayout();

        if (OnPanelColumnRemoved) OnPanelColumnRemoved(idx);
    }

    int GetPanelColumnCount() const { return (int)m_columns.size(); }

    // === SLOT-BASED TAB SYSTEM ===

    // Slot index'e göre instance getir (1-indexed)
    InstanceInfo* GetInstanceForSlot(int slotIndex) {
        auto ids = InstMgr.GetInstanceIds();
        if (slotIndex > 0 && slotIndex <= (int)ids.size()) {
            return InstMgr.GetInstance(ids[slotIndex - 1]);
        }
        return nullptr;
    }

    // Belirli tip için sonraki slot numarasını bul
    int GetNextSlotForType(DynamicTabType type) {
        int maxSlot = 0;
        for (auto& [id, tab] : m_dynamicTabs) {
            if (tab.type == type && tab.slotIndex > maxSlot) {
                maxSlot = tab.slotIndex;
            }
        }
        return maxSlot + 1;
    }

    // Belirli tip için mevcut slot sayısı
    int GetSlotCountForType(DynamicTabType type) {
        int count = 0;
        for (auto& [id, tab] : m_dynamicTabs) {
            if (tab.type == type) count++;
        }
        return count;
    }

    // Slot-based tab oluştur
    std::string CreateSlotTab(DynamicTabType type, int slotIndex = 0, const std::string& targetPanel = "") {
        // slotIndex = 0 ise otomatik sonraki slot
        if (slotIndex <= 0) {
            slotIndex = GetNextSlotForType(type);
        }

        std::string tabId = GenerateSlotTabId(type, slotIndex);
        // Zaten varsa onu döndür
        if (m_dynamicTabs.count(tabId)) {
            // FIX (ADD TAB bug): if the caller explicitly requested a different
            // target panel, honour it instead of silently doing nothing.
            DynamicTab& existing = m_dynamicTabs[tabId];
            if (!targetPanel.empty() && targetPanel != existing.panelId) {
                existing.panelId = targetPanel;
                GUI.AddTabToPanel(targetPanel, tabId);
            }
            return tabId;
        }

        DynamicTab tab;
        tab.tabId = tabId;
        tab.slotIndex = slotIndex;
        tab.type = type;
        tab.displayName = GetTabTypeName(type) + "(" + std::to_string(slotIndex) + ")";
        tab.panelId = targetPanel.empty() ? GetDefaultPanelForType(type) : targetPanel;

        m_dynamicTabs[tabId] = tab;

        // Slot-based renderer oluştur
        auto renderer = CreateSlotTabRenderer(type, slotIndex);
        GUI.CreateTab(tabId, tab.displayName, renderer);

        // Panele ekle
        if (!tab.panelId.empty()) {
            GUI.AddTabToPanel(tab.panelId, tabId);
        }

        return tabId;
    }

    // Belirli slot için tüm default tab'ları oluştur
    void CreateDefaultTabsForSlot(int slotIndex) {
        CreateSlotTab(DynamicTabType::Imports, slotIndex, "left_top");
        CreateSlotTab(DynamicTabType::Sections, slotIndex, "left_top");
        CreateSlotTab(DynamicTabType::Disasm, slotIndex, "center_top");
        CreateSlotTab(DynamicTabType::HexDump, slotIndex, "center_bot");
        CreateSlotTab(DynamicTabType::NavDis, slotIndex, "right_top");
        CreateSlotTab(DynamicTabType::NavHex, slotIndex, "right_bot");
    }

    // Belirli slot'un tab'larını kaldır
    void RemoveSlotTabs(int slotIndex) {
        std::vector<std::string> toRemove;
        for (auto& [id, tab] : m_dynamicTabs) {
            if (tab.slotIndex == slotIndex) {
                toRemove.push_back(id);
            }
        }
        // FIX (x1): route through RemoveTab() so bookkeeping is erased BEFORE
        // GUI.RemoveTab fires OnTabClosed (recursion guard).
        for (auto& id : toRemove) {
            RemoveTab(id);
        }
    }

    // Tab kaldır
    void RemoveTab(const std::string& tabId) {
        if (m_dynamicTabs.count(tabId)) {
            // FIX (x1 CRASH, infinite recursion -> stack overflow): erase the
            // bookkeeping record BEFORE calling GUI.RemoveTab. The old order
            // (RemoveTab -> callback -> RemoveTab -> callback ...) never
            // reached the erase line, so closing any dynamic tab (Ctrl+W,
            // context menu, column removal) recursed until the stack died.
            m_dynamicTabs.erase(tabId);
            GUI.RemoveTab(tabId);
        }
    }

    // === Tab Queries ===
    DynamicTab* GetTab(const std::string& tabId) {
        auto it = m_dynamicTabs.find(tabId);
        return (it != m_dynamicTabs.end()) ? &it->second : nullptr;
    }

    std::vector<std::string> GetTabsForSlot(int slotIndex) {
        std::vector<std::string> result;
        for (auto& [id, tab] : m_dynamicTabs) {
            if (tab.slotIndex == slotIndex) {
                result.push_back(id);
            }
        }
        return result;
    }

    std::vector<std::string> GetTabsOfType(DynamicTabType type) {
        std::vector<std::string> result;
        for (auto& [id, tab] : m_dynamicTabs) {
            if (tab.type == type) {
                result.push_back(id);
            }
        }
        return result;
    }

    // Belirli tip ve slot için tab var mı?
    bool HasTab(DynamicTabType type, int slotIndex) {
        std::string tabId = GenerateSlotTabId(type, slotIndex);
        return m_dynamicTabs.count(tabId) > 0;
    }

    // Slot için tab ID'si oluştur
    std::string GetSlotTabId(DynamicTabType type, int slotIndex) {
        return GenerateSlotTabId(type, slotIndex);
    }

    // === Default Layout ===
    void InitDefaultLayout() {
        m_columns.clear();

        // 3 default column
        for (int i = 0; i < 3; i++) {
            PanelColumn col;
            col.index = i;
            col.topPanelId = GetStandardPanelId(i, true);
            col.botPanelId = GetStandardPanelId(i, false);
            col.ratio = (i == 1) ? 0.6f : 0.5f;
            col.width = (i == 1) ? -1.0f : 200.0f;
            m_columns.push_back(col);
        }
    }

    // === Layout Update ===
    void RecalculateLayout() {
        float totalWidth = GUI.GetWindowSize().x;
        float padding = 6.0f;
        float splitterSize = 8.0f;

        int flexCount = 0;
        float fixedWidth = padding * 2;

        for (auto& col : m_columns) {
            if (col.width < 0) flexCount++;
            else fixedWidth += col.width + splitterSize;
        }

        float flexWidth = (flexCount > 0) ? (totalWidth - fixedWidth) / flexCount : 0;

        if (m_columns.size() >= 1) GUI.SetLeftWidth(m_columns[0].width > 0 ? m_columns[0].width : flexWidth);
        if (m_columns.size() >= 3) GUI.SetRightWidth(m_columns[2].width > 0 ? m_columns[2].width : flexWidth);
    }

    // === Session Save/Load ===
    void SaveSession(std::ofstream& f) {
        f << "\n[GUIManager]\n";
        f << "columnCount=" << m_columns.size() << "\n";

        for (size_t i = 0; i < m_columns.size(); i++) {
            std::string p = "col" + std::to_string(i) + "_";
            f << p << "topPanel=" << m_columns[i].topPanelId << "\n";
            f << p << "botPanel=" << m_columns[i].botPanelId << "\n";
            f << p << "ratio=" << m_columns[i].ratio << "\n";
            f << p << "width=" << m_columns[i].width << "\n";
        }

        f << "\n[DynamicTabs]\n";
        f << "tabCount=" << m_dynamicTabs.size() << "\n";

        int idx = 0;
        for (auto& [id, tab] : m_dynamicTabs) {
            std::string p = "tab" + std::to_string(idx++) + "_";
            f << p << "id=" << tab.tabId << "\n";
            f << p << "slotIndex=" << tab.slotIndex << "\n";
            f << p << "type=" << (int)tab.type << "\n";
            f << p << "panel=" << tab.panelId << "\n";
        }
    }

    void LoadSession(std::map<std::string, std::string>& cfg) {
        try {
            // FIX: one unreadable number used to throw out of this block and
            // skip everything after it (the dynamic tabs). Bad values keep the
            // defaults, a width is flex or at least the panel minimum.
            auto readInt = [&cfg](const std::string& key, int fallback) -> int {
                try { size_t used = 0; const int v = std::stoi(cfg.at(key), &used); return used > 0 ? v : fallback; }
                catch (...) { return fallback; }
            };
            auto readFloat = [&cfg](const std::string& key, float fallback) -> float {
                try {
                    size_t used = 0;
                    const float v = std::stof(cfg.at(key), &used);
                    return (used > 0 && std::isfinite(v)) ? v : fallback;
                }
                catch (...) { return fallback; }
            };

            // Columns
            if (cfg.count("columnCount")) {
                const int count = readInt("columnCount", (int)m_columns.size());
                while ((int)m_columns.size() < count) AddPanelColumn();
                while ((int)m_columns.size() > count && (int)m_columns.size() > m_minColumns) RemovePanelColumn();

                for (int i = 0; i < count && i < (int)m_columns.size(); i++) {
                    std::string p = "col" + std::to_string(i) + "_";
                    if (cfg.count(p + "ratio")) m_columns[i].ratio = std::clamp(readFloat(p + "ratio", m_columns[i].ratio), 0.1f, 0.9f);
                    if (cfg.count(p + "width")) {
                        const float w = readFloat(p + "width", m_columns[i].width);
                        m_columns[i].width = (w < 0.0f) ? -1.0f : std::max(w, 50.0f);
                    }
                }
            }

            // Dynamic tabs
            if (cfg.count("tabCount")) {
                const int tabCount = std::clamp(readInt("tabCount", 0), 0, 4096);
                for (int i = 0; i < tabCount; i++) {
                    std::string p = "tab" + std::to_string(i) + "_";
                    if (!cfg.count(p + "id") || !cfg.count(p + "slotIndex")) continue;

                    const int slotIndex = readInt(p + "slotIndex", 0);
                    const int type = cfg.count(p + "type") ? readInt(p + "type", 0) : 0;
                    // an unknown type would create a tab that can never render anything
                    if (type < 0 || type > (int)DynamicTabType::Strings) continue;
                    std::string panel = cfg.count(p + "panel") ? cfg[p + "panel"] : "";

                    CreateSlotTab((DynamicTabType)type, slotIndex, panel);
                }
            }
        }
        catch (...) {}
    }

    // === Callbacks ===
    std::function<void(int)> OnPanelColumnAdded;
    std::function<void(int)> OnPanelColumnRemoved;

    // === Tab Renderers ===
    void RegisterTabRenderer(DynamicTabType type, std::function<void(InstanceInfo*)> renderer) {
        m_renderers[type] = renderer;
    }

    // Helpers
    std::string GetTabTypePrefix(DynamicTabType type) {
        switch (type) {
        case DynamicTabType::Imports: return "imports";
        case DynamicTabType::Sections: return "sections";
        case DynamicTabType::Disasm: return "disasm";
        case DynamicTabType::HexDump: return "hexdump";
        case DynamicTabType::Log: return "log";
        case DynamicTabType::NavDis: return "navdis";
        case DynamicTabType::NavHex: return "navhex";
        case DynamicTabType::NavEdit: return "navedit";
        case DynamicTabType::NavSearch: return "navsearch";
        case DynamicTabType::HWBP: return "hwbp";
        case DynamicTabType::Strings: return "strings";
        default: return "tab";
        }
    }

    std::string GetTabTypeName(DynamicTabType type) {
        switch (type) {
        case DynamicTabType::Imports: return "Imports";
        case DynamicTabType::Sections: return "Sections";
        case DynamicTabType::Disasm: return "Disasm";
        case DynamicTabType::HexDump: return "HexDump";
        case DynamicTabType::Log: return "Log";
        case DynamicTabType::NavDis: return "NavDis";
        case DynamicTabType::NavHex: return "NavHex";
        case DynamicTabType::NavEdit: return "Edits";
        case DynamicTabType::NavSearch: return "Search";
        case DynamicTabType::HWBP: return "HWBP";
        case DynamicTabType::Strings: return "Strings";
        default: return "Tab";
        }
    }

    // Mevcut tüm tab'ları getir
    const std::map<std::string, DynamicTab>& GetAllTabs() const {
        return m_dynamicTabs;
    }

private:
    GUIManager() = default;

    struct PanelColumn {
        int index;
        std::string topPanelId;
        std::string botPanelId;
        float ratio = 0.5f;
        float width = 200.0f;
    };

    std::vector<PanelColumn> m_columns;
    std::map<std::string, DynamicTab> m_dynamicTabs;
    std::map<DynamicTabType, std::function<void(InstanceInfo*)>> m_renderers;

    int m_minColumns = 3;
    int m_maxColumns = 10;

    std::string GenerateSlotTabId(DynamicTabType type, int slotIndex) {
        return GetTabTypePrefix(type) + "_" + std::to_string(slotIndex);
    }

    std::string GetDefaultPanelForType(DynamicTabType type) {
        switch (type) {
        case DynamicTabType::Imports:
        case DynamicTabType::Sections:
        case DynamicTabType::Strings:
            return "left_top";
        case DynamicTabType::Log:
            return "left_bot";
        case DynamicTabType::Disasm:
            return "center_top";
        case DynamicTabType::HexDump:
            return "center_bot";
        case DynamicTabType::NavDis:
        case DynamicTabType::NavSearch:
        case DynamicTabType::NavEdit:
            return "right_top";
        case DynamicTabType::NavHex:
        case DynamicTabType::HWBP:
            return "right_bot";
        default:
            return "left_top";
        }
    }

    std::string GetStandardPanelId(int colIndex, bool isTop) {
        if (colIndex == 0) return isTop ? "left_top" : "left_bot";
        if (colIndex == 1) return isTop ? "center_top" : "center_bot";
        if (colIndex == 2) return isTop ? "right_top" : "right_bot";
        return "panel_" + std::to_string(colIndex) + (isTop ? "_top" : "_bot");
    }

    RenderFunc CreateSlotTabRenderer(DynamicTabType type, int slotIndex) {
        return [this, type, slotIndex]() {
            // Slot'a denk gelen instance'ı bul
            InstanceInfo* inst = GetInstanceForSlot(slotIndex);

            auto it = m_renderers.find(type);
            if (it != m_renderers.end() && it->second) {
                it->second(inst);  // inst nullptr olabilir - renderer handle edecek
            }
            else {
                ImGui::Text("No renderer for tab type");
            }
        };
    }

    void MoveTabsFromPanel(const std::string& panelId) {
        // FIX (bug: was an empty stub): when a column/panel is removed, move its
        // tabs to the previous column's same-row panel instead of losing them.
        if (m_columns.empty()) return;

        // Find the column that owns this panel
        int colIdx = -1;
        for (size_t i = 0; i < m_columns.size(); i++) {
            if (m_columns[i].topPanelId == panelId || m_columns[i].botPanelId == panelId) {
                colIdx = (int)i;
                break;
            }
        }
        if (colIdx < 0) return; // not a column panel - nothing sensible to move to

        int dstIdx = (colIdx > 0) ? colIdx - 1 : (colIdx + 1 < (int)m_columns.size() ? colIdx + 1 : -1);
        if (dstIdx < 0) return; // single column - nowhere to move

        bool isTop = (m_columns[colIdx].topPanelId == panelId);
        const std::string& dstPanel = isTop ? m_columns[dstIdx].topPanelId : m_columns[dstIdx].botPanelId;

        // Update DynamicTab bookkeeping + panel membership
        for (auto& [id, tab] : m_dynamicTabs) {
            if (tab.panelId == panelId) {
                tab.panelId = dstPanel;
                GUI.AddTabToPanel(dstPanel, id);
            }
        }
    }

    void RemoveTabsInPanel(const std::string& panelId) {
        std::vector<std::string> toRemove;
        for (auto& [id, tab] : m_dynamicTabs) {
            if (tab.panelId == panelId) {
                toRemove.push_back(id);
            }
        }
        // FIX (x1): route through RemoveTab() (recursion guard, see above).
        for (auto& id : toRemove) {
            RemoveTab(id);
        }
    }
};

#define GUIMgr GUIManager::I()