#pragma once
// stub_InstanceManager.h - test stand-in for InstanceManager.h inside the
// GUI splitter harness build. The real header needs globals.h / Win32 / a
// loaded PE; the harness only needs the pieces GUIManager and the scenario
// code touch. scripts/test_gui_splitter.sh rewrites GUI_Manager.h's include
// to this file (one mechanical substitution, the rest of GUI_Manager.h is
// compiled verbatim).
#include <functional>
#include <map>
#include <string>
#include <vector>

enum class InstanceType { File, Process };

struct InstanceInfo {
    std::string id;           // i1, i2, ...
    std::string name;
    std::string shortName;
    unsigned long pid = 0;
    InstanceType type = InstanceType::File;
    bool loaded = false;
    void* hProcess = nullptr;
};

class InstanceManager {
public:
    static InstanceManager& I() { static InstanceManager m; return m; }

    std::function<void(const std::string&)> OnInstanceCreated;
    std::function<void(const std::string&)> OnInstanceRemoved;

    InstanceInfo* CreateFileInstance(const std::string& name) {
        InstanceInfo inst;
        inst.id = "i" + std::to_string(++m_seq);
        inst.name = name;
        inst.shortName = name;
        inst.type = InstanceType::File;
        inst.loaded = true;
        const std::string id = inst.id;
        m_instances[id] = inst;                       // map: pointers stay valid
        if (m_active.empty()) m_active = id;
        if (OnInstanceCreated) OnInstanceCreated(id);
        return &m_instances[id];
    }

    void RemoveInstance(const std::string& id) {
        if (!m_instances.count(id)) return;
        m_instances.erase(id);
        if (m_active == id) m_active = m_instances.empty() ? "" : m_instances.begin()->first;
        if (OnInstanceRemoved) OnInstanceRemoved(id);
    }

    int GetInstanceCount() const { return (int)m_instances.size(); }

    std::vector<std::string> GetInstanceIds() const {
        std::vector<std::string> ids;
        for (auto& [id, inst] : m_instances) ids.push_back(id);
        return ids;                                   // map order = slot order
    }

    InstanceInfo* GetInstance(const std::string& id) {
        auto it = m_instances.find(id);
        return it == m_instances.end() ? nullptr : &it->second;
    }

    std::string GetActiveInstanceId() const { return m_active; }
    void SetActiveInstance(const std::string& id) { if (m_instances.count(id)) m_active = id; }

    void Reset() {
        m_instances.clear();
        m_active.clear();
        OnInstanceCreated = nullptr;
        OnInstanceRemoved = nullptr;
    }

private:
    int m_seq = 0;
    std::map<std::string, InstanceInfo> m_instances;
    std::string m_active;
};

static InstanceManager& InstMgr = InstanceManager::I();
