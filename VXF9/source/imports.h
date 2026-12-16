#pragma once
// =============================================================================
// imports.h - RTTI-Finder-Dumper Style Import/Export Parser for Ultra Analyzer Pro
// =============================================================================
// Features:
//   - Smart search: highlights matches, auto-scrolls to first match
//   - "Hide Others" toggle: show all with highlights vs filter mode
//   - Blue addresses + Orange names color scheme
//   - Expandable modules with selectable sub-functions
//   - Full keyboard navigation (F3/Shift+F3 search, arrows, Enter)
//   - Focus system integration
// =============================================================================

#include "InstanceManager.h"
#include <map>
#include <set>
#include <algorithm>
#include <functional>

namespace ImportParser {

    // =============================================================================
    // Focus Panel IDs (must match main.cpp FocusedPanel enum)
    // =============================================================================

    namespace FocusPanel {
        constexpr int NONE = 0;
        constexpr int DISASM = 1;
        constexpr int HEXDUMP = 2;
        constexpr int IMPORTS = 3;
        constexpr int IMPORTS_SEARCH = 4;
    }

    // =============================================================================
    // Color scheme - RTTI-Finder-Dumper style
    // =============================================================================

    namespace Colors {
        constexpr ImVec4 Blue = { 0.0f, 0.5f, 1.0f, 1.0f };
        constexpr ImVec4 Orange = { 1.0f, 0.5f, 0.0f, 1.0f };
        constexpr ImVec4 Green = { 0.0f, 1.0f, 0.0f, 1.0f };
        constexpr ImVec4 Red = { 1.0f, 0.0f, 0.0f, 1.0f };
        constexpr ImVec4 White = { 1.0f, 1.0f, 1.0f, 1.0f };
        constexpr ImVec4 DimGray = { 0.5f, 0.5f, 0.5f, 1.0f };
        constexpr ImVec4 Yellow = { 1.0f, 1.0f, 0.0f, 1.0f };
        constexpr ImVec4 Cyan = { 0.0f, 0.8f, 0.8f, 1.0f };
        constexpr ImVec4 LightBlue = { 0.4f, 0.7f, 1.0f, 1.0f };
        constexpr ImVec4 DarkOrange = { 0.8f, 0.4f, 0.0f, 1.0f };

        // Highlight colors for search matches
        constexpr ImVec4 HighlightBg = { 0.3f, 0.5f, 0.2f, 0.6f };
        constexpr ImVec4 HighlightText = { 0.4f, 1.0f, 0.4f, 1.0f };
        constexpr ImVec4 MatchedDll = { 1.0f, 0.8f, 0.2f, 1.0f };

        // Selection colors
        constexpr ImVec4 SelectionBg = { 0.2f, 0.4f, 0.8f, 0.8f };
        constexpr ImVec4 SelectionBgDim = { 0.15f, 0.25f, 0.5f, 0.6f };
    }

    // =============================================================================
    // Extended Data Structures
    // =============================================================================

    struct ExtImpFunc {
        std::string name;
        u16 ord = 0;
        u16 hint = 0;
        u64 iatAddr = 0;
        u64 resolvedAddr = 0;
        u64 endAddr = 0;
        u32 funcSize = 0;
        bool isOrdinal = false;
        bool endAddrValid = false;
    };

    struct ExtImpDll {
        std::string name;
        bool fromDisk = false;
        std::vector<ExtImpFunc> funcs;
    };

    struct ExtExportFunc {
        std::string name;
        u32 ordinal = 0;
        u32 rva = 0;
        u64 va = 0;
        u64 endAddr = 0;
        u32 funcSize = 0;
        std::string forwarder;
        bool isForwarded = false;
        bool endAddrValid = false;
    };

    struct ExtModuleData {
        std::string moduleName;
        std::wstring modulePath;
        u64 baseAddr = 0;
        u32 moduleSize = 0;
        bool is32bit = true;
        bool isMainModule = false;
        std::vector<ExtImpDll> imports;
        std::vector<ExtExportFunc> exports;
        bool importsParsed = false;
        bool exportsParsed = false;
    };

    // Search match info
    struct SearchMatch {
        size_t moduleIdx = 0;
        size_t dllIdx = 0;
        size_t funcIdx = 0;
        bool isDll = false;
        bool isExport = false;
    };

    // =============================================================================
    // Selection/Navigation Item
    // =============================================================================

    enum class ItemType {
        None,
        Module,
        Dll,
        ImportFunc,
        Export
    };

    struct NavigationItem {
        ItemType type = ItemType::None;
        size_t moduleIdx = 0;
        size_t dllIdx = 0;
        size_t funcIdx = 0;
        u64 address = 0;

        bool operator==(const NavigationItem& o) const {
            return type == o.type && moduleIdx == o.moduleIdx &&
                dllIdx == o.dllIdx && funcIdx == o.funcIdx;
        }
        bool operator!=(const NavigationItem& o) const { return !(*this == o); }
        bool IsValid() const { return type != ItemType::None; }
    };

    // =============================================================================
    // Extended Instance Data
    // =============================================================================

    struct ExtInstanceData {
        bool isProcess = false;
        bool is64bit = false;
        std::vector<ExtModuleData> processModules;
        std::vector<ExtImpDll> fileImports;
        std::vector<ExtExportFunc> fileExports;
        bool enhanced = false;

        // Search state
        ImGuiTextFilter filter;
        char lastFilterText[256] = { 0 };
        bool hideNonMatching = false;

        // Match tracking
        std::vector<SearchMatch> matches;
        int currentMatchIndex = -1;  // For F3/Shift+F3 navigation
        std::set<size_t> matchedModuleIdxs;
        std::map<size_t, std::set<size_t>> matchedDllIdxs;
        std::map<std::pair<size_t, size_t>, std::set<size_t>> matchedFuncIdxs;
        std::set<size_t> matchedFileExportIdxs;

        // Scroll state
        bool needsScroll = false;
        SearchMatch scrollTarget;

        // Expand/collapse state
        std::set<size_t> expandedModules;
        std::map<size_t, std::set<size_t>> expandedDlls;  // Module -> expanded DLLs

        // Navigation/Selection state
        NavigationItem selectedItem;
        NavigationItem hoveredItem;
        bool listboxFocused = false;
        bool searchFocused = false;

        // Flat list for keyboard navigation (rebuilt when expand state changes)
        std::vector<NavigationItem> flatNavList;
        bool flatListDirty = true;
    };

    // =============================================================================
    // Render Context
    // =============================================================================

    struct RenderContext {
        const bool* showHexPrefix = nullptr;
        std::function<bool()> isAnyDialogOpen;
        std::function<int(const std::string&)> getSlotForInstance;
        std::function<void(const std::string&)> logFunc;
        std::function<void(u64, const char*, bool, bool, InstanceInfo*)> navGotoWithSwitch;

        // Focus system callbacks
        std::function<void(int panel, InstanceInfo*)> setFocusPanel;
        std::function<void(InstanceInfo*)> requestFocusToDisasm;
        std::function<bool(int panel, InstanceInfo*)> isFocused;
    };

    // =============================================================================
    // Data Store & Context
    // =============================================================================

    inline std::map<std::string, ExtInstanceData> g_data;
    inline RenderContext g_ctx;

    // =============================================================================
    // Public API
    // =============================================================================

    inline ExtInstanceData* GetData(const std::string& instanceId) {
        auto it = g_data.find(instanceId);
        return (it != g_data.end()) ? &it->second : nullptr;
    }

    inline void ClearData(const std::string& instanceId) {
        g_data.erase(instanceId);
    }

    inline void ClearAllData() {
        g_data.clear();
    }

    // =============================================================================
    // Internal: Helper Functions
    // =============================================================================

    namespace Detail {

        inline std::string ToLower(const std::string& s) {
            std::string r = s;
            for (auto& c : r) c = (char)tolower((unsigned char)c);
            return r;
        }

        inline bool ContainsIgnoreCase(const std::string& haystack, const std::string& needle) {
            if (needle.empty()) return true;
            std::string h = ToLower(haystack);
            std::string n = ToLower(needle);
            return h.find(n) != std::string::npos;
        }

        inline std::string ReadProcString(HANDLE hProc, u64 addr, DWORD maxLen = 512) {
            if (addr == 0) return "";
            std::vector<char> buf(maxLen, 0);
            SIZE_T read = 0;
            if (ReadProcessMemory(hProc, (LPCVOID)addr, buf.data(), maxLen - 1, &read) && read > 0) {
                buf[maxLen - 1] = '\0';
                return std::string(buf.data());
            }
            return "";
        }

        inline bool DetectModuleBitness(HANDLE hProc, u64 baseAddr, bool& is32) {
            IMAGE_DOS_HEADER dos = {};
            SIZE_T read = 0;
            if (!ReadProcessMemory(hProc, (LPCVOID)baseAddr, &dos, sizeof(dos), &read) || read < sizeof(dos))
                return false;
            if (dos.e_magic != IMAGE_DOS_SIGNATURE) return false;

            u64 ntAddr = baseAddr + dos.e_lfanew;
            DWORD sig = 0;
            if (!ReadProcessMemory(hProc, (LPCVOID)ntAddr, &sig, sizeof(sig), &read))
                return false;
            if (sig != IMAGE_NT_SIGNATURE) return false;

            WORD magic = 0;
            u64 magicAddr = ntAddr + offsetof(IMAGE_NT_HEADERS, OptionalHeader);
            if (!ReadProcessMemory(hProc, (LPCVOID)magicAddr, &magic, sizeof(magic), &read))
                return false;

            is32 = (magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC);
            return true;
        }

        inline u32 RvaToRaw(const std::vector<u8>& data, u32 rva) {
            if (data.size() < sizeof(IMAGE_DOS_HEADER)) return 0;
            auto dos = (PIMAGE_DOS_HEADER)data.data();
            if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
            if ((size_t)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS32) > data.size()) return 0;

            auto nt32 = (PIMAGE_NT_HEADERS32)(data.data() + dos->e_lfanew);
            if (nt32->Signature != IMAGE_NT_SIGNATURE) return 0;

            WORD numSections = nt32->FileHeader.NumberOfSections;
            auto sec = IMAGE_FIRST_SECTION(nt32);

            for (WORD i = 0; i < numSections && i < 96; i++) {
                u32 sVA = sec[i].VirtualAddress;
                u32 sVS = sec[i].Misc.VirtualSize;
                u32 sRS = sec[i].SizeOfRawData;
                u32 sRaw = sec[i].PointerToRawData;

                if (rva >= sVA && rva < sVA + (sVS > sRS ? sVS : sRS)) {
                    u32 offset = rva - sVA;
                    if (offset < sRS && sRaw + offset < data.size())
                        return sRaw + offset;
                    return 0;
                }
            }

            if (rva < nt32->OptionalHeader.SizeOfHeaders) return rva;
            return 0;
        }

        inline bool LoadPEFile(const wchar_t* path, std::vector<u8>& data) {
            HANDLE hFile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            if (hFile == INVALID_HANDLE_VALUE) return false;

            DWORD fileSize = GetFileSize(hFile, NULL);
            if (fileSize == 0 || fileSize > 200 * 1024 * 1024) {
                CloseHandle(hFile);
                return false;
            }

            data.resize(fileSize);
            DWORD bytesRead = 0;
            BOOL result = ReadFile(hFile, data.data(), fileSize, &bytesRead, NULL);
            CloseHandle(hFile);

            return result && bytesRead == fileSize;
        }

    } // namespace Detail

    // =============================================================================
    // Build Flat Navigation List
    // =============================================================================

    inline void RebuildFlatNavList(ExtInstanceData& data, bool isProcess) {
        data.flatNavList.clear();

        if (isProcess) {
            for (size_t mi = 0; mi < data.processModules.size(); mi++) {
                auto& mod = data.processModules[mi];

                // Add module
                NavigationItem modItem;
                modItem.type = ItemType::Module;
                modItem.moduleIdx = mi;
                modItem.address = mod.baseAddr;
                data.flatNavList.push_back(modItem);

                // If module is expanded, add its children
                if (data.expandedModules.count(mi)) {
                    // Add DLLs
                    for (size_t di = 0; di < mod.imports.size(); di++) {
                        auto& dll = mod.imports[di];

                        NavigationItem dllItem;
                        dllItem.type = ItemType::Dll;
                        dllItem.moduleIdx = mi;
                        dllItem.dllIdx = di;
                        dllItem.address = dll.funcs.empty() ? 0 : dll.funcs.front().iatAddr;
                        data.flatNavList.push_back(dllItem);

                        // If DLL is expanded, add its functions
                        if (data.expandedDlls[mi].count(di)) {
                            for (size_t fi = 0; fi < dll.funcs.size(); fi++) {
                                NavigationItem funcItem;
                                funcItem.type = ItemType::ImportFunc;
                                funcItem.moduleIdx = mi;
                                funcItem.dllIdx = di;
                                funcItem.funcIdx = fi;
                                funcItem.address = dll.funcs[fi].iatAddr;
                                data.flatNavList.push_back(funcItem);
                            }
                        }
                    }

                    // Add exports if module has them
                    for (size_t ei = 0; ei < mod.exports.size(); ei++) {
                        NavigationItem expItem;
                        expItem.type = ItemType::Export;
                        expItem.moduleIdx = mi;
                        expItem.funcIdx = ei;
                        expItem.address = mod.exports[ei].va;
                        data.flatNavList.push_back(expItem);
                    }
                }
            }
        }
        else {
            // File mode - DLLs at top level
            for (size_t di = 0; di < data.fileImports.size(); di++) {
                auto& dll = data.fileImports[di];

                NavigationItem dllItem;
                dllItem.type = ItemType::Dll;
                dllItem.moduleIdx = 0;
                dllItem.dllIdx = di;
                dllItem.address = dll.funcs.empty() ? 0 : dll.funcs.front().iatAddr;
                data.flatNavList.push_back(dllItem);

                // If DLL is expanded, add its functions
                if (data.expandedDlls[0].count(di)) {
                    for (size_t fi = 0; fi < dll.funcs.size(); fi++) {
                        NavigationItem funcItem;
                        funcItem.type = ItemType::ImportFunc;
                        funcItem.moduleIdx = 0;
                        funcItem.dllIdx = di;
                        funcItem.funcIdx = fi;
                        funcItem.address = dll.funcs[fi].iatAddr;
                        data.flatNavList.push_back(funcItem);
                    }
                }
            }

            // Add exports
            for (size_t ei = 0; ei < data.fileExports.size(); ei++) {
                NavigationItem expItem;
                expItem.type = ItemType::Export;
                expItem.moduleIdx = 0;
                expItem.funcIdx = ei;
                expItem.address = data.fileExports[ei].va;
                data.flatNavList.push_back(expItem);
            }
        }

        data.flatListDirty = false;
    }

    // =============================================================================
    // Find item index in flat list
    // =============================================================================

    inline int FindItemInFlatList(const ExtInstanceData& data, const NavigationItem& item) {
        for (int i = 0; i < (int)data.flatNavList.size(); i++) {
            if (data.flatNavList[i] == item) return i;
        }
        return -1;
    }

    // =============================================================================
    // Search/Match Update Function
    // =============================================================================

    inline void UpdateSearchMatches(ExtInstanceData& data, bool isProcess) {
        data.matches.clear();
        data.matchedModuleIdxs.clear();
        data.matchedDllIdxs.clear();
        data.matchedFuncIdxs.clear();
        data.matchedFileExportIdxs.clear();
        data.currentMatchIndex = -1;

        const char* filterText = data.filter.InputBuf;
        if (!filterText || filterText[0] == '\0') {
            data.needsScroll = false;
            return;
        }

        std::string searchTerm = filterText;
        bool firstMatch = true;

        // UpdateSearchMatches içinde, process mode kısmı:
        if (isProcess) {
            for (size_t mi = 0; mi < data.processModules.size(); mi++) {
                auto& mod = data.processModules[mi];
                bool moduleHasMatch = false;

                if (Detail::ContainsIgnoreCase(mod.moduleName, searchTerm)) {
                    data.matchedModuleIdxs.insert(mi);
                    moduleHasMatch = true;
                }

                // Search in EXPORTS (this is what user wants - PyDict_New etc.)
                for (size_t ei = 0; ei < mod.exports.size(); ei++) {
                    auto& exp = mod.exports[ei];

                    if (Detail::ContainsIgnoreCase(exp.name, searchTerm)) {
                        // Use unique key for process module exports
                        data.matchedFileExportIdxs.insert(mi * 100000 + ei);
                        moduleHasMatch = true;

                        // Auto-expand this module
                        data.expandedModules.insert(mi);

                        SearchMatch match;
                        match.moduleIdx = mi;
                        match.dllIdx = 0;
                        match.funcIdx = ei;
                        match.isDll = false;
                        match.isExport = true;
                        data.matches.push_back(match);

                        if (firstMatch) {
                            data.scrollTarget = match;
                            data.needsScroll = true;
                            data.currentMatchIndex = 0;
                            firstMatch = false;
                        }
                    }
                }

                // Also search in imports (less common use case)
                for (size_t di = 0; di < mod.imports.size(); di++) {
                    // ... existing import search code ...
                }

                if (moduleHasMatch) {
                    data.matchedModuleIdxs.insert(mi);
                }
            }
        }
        else {
            // File mode - bu kısım zaten çalışıyor, aynı mantıkla güncelle
            for (size_t di = 0; di < data.fileImports.size(); di++) {
                auto& dll = data.fileImports[di];
                bool dllHasMatch = false;

                if (Detail::ContainsIgnoreCase(dll.name, searchTerm)) {
                    data.matchedDllIdxs[0].insert(di);
                    dllHasMatch = true;
                }

                for (size_t fi = 0; fi < dll.funcs.size(); fi++) {
                    auto& func = dll.funcs[fi];

                    if (Detail::ContainsIgnoreCase(func.name, searchTerm)) {
                        auto key = std::make_pair((size_t)0, di);
                        data.matchedFuncIdxs[key].insert(fi);
                        data.matchedDllIdxs[0].insert(di);
                        dllHasMatch = true;

                        SearchMatch match;
                        match.moduleIdx = 0;
                        match.dllIdx = di;
                        match.funcIdx = fi;
                        match.isDll = false;
                        match.isExport = false;
                        data.matches.push_back(match);

                        // ======= FIX: File modunda da expand yap =======
                        data.expandedDlls[0].insert(di);
                        // ================================================

                        if (firstMatch) {
                            data.scrollTarget = match;
                            data.needsScroll = true;
                            data.currentMatchIndex = 0;
                            firstMatch = false;
                        }
                    }
                }

                if (dllHasMatch && firstMatch && data.matchedFuncIdxs[{0, di}].empty()) {
                    SearchMatch match;
                    match.moduleIdx = 0;
                    match.dllIdx = di;
                    match.funcIdx = 0;
                    match.isDll = true;
                    match.isExport = false;
                    data.matches.push_back(match);

                    data.scrollTarget = match;
                    data.needsScroll = true;
                    data.currentMatchIndex = 0;
                    firstMatch = false;
                }
            }

            for (size_t ei = 0; ei < data.fileExports.size(); ei++) {
                auto& exp = data.fileExports[ei];

                if (Detail::ContainsIgnoreCase(exp.name, searchTerm)) {
                    data.matchedFileExportIdxs.insert(ei);

                    SearchMatch match;
                    match.moduleIdx = 0;
                    match.dllIdx = 0;
                    match.funcIdx = ei;
                    match.isDll = false;
                    match.isExport = true;
                    data.matches.push_back(match);
                }
            }
        }

        data.flatListDirty = true;
    }
    // =============================================================================
    // Navigate to Next/Previous Match
    // =============================================================================

    inline void GoToNextMatch(ExtInstanceData& data, bool isProcess) {
        if (data.matches.empty()) return;

        data.currentMatchIndex++;
        if (data.currentMatchIndex >= (int)data.matches.size()) {
            data.currentMatchIndex = 0;
        }

        auto& match = data.matches[data.currentMatchIndex];
        data.scrollTarget = match;
        data.needsScroll = true;

        // Auto-expand to show match
        if (isProcess) {
            data.expandedModules.insert(match.moduleIdx);
            if (!match.isDll && !match.isExport) {
                data.expandedDlls[match.moduleIdx].insert(match.dllIdx);
            }
        }
        else {
            if (!match.isDll && !match.isExport) {
                data.expandedDlls[0].insert(match.dllIdx);
            }
        }

        // Update selection
        NavigationItem item;
        if (match.isExport) {
            item.type = ItemType::Export;
            item.moduleIdx = match.moduleIdx;
            item.funcIdx = match.funcIdx;
        }
        else if (match.isDll) {
            item.type = ItemType::Dll;
            item.moduleIdx = match.moduleIdx;
            item.dllIdx = match.dllIdx;
        }
        else {
            item.type = ItemType::ImportFunc;
            item.moduleIdx = match.moduleIdx;
            item.dllIdx = match.dllIdx;
            item.funcIdx = match.funcIdx;
        }
        data.selectedItem = item;
        data.flatListDirty = true;
    }

    inline void GoToPrevMatch(ExtInstanceData& data, bool isProcess) {
        if (data.matches.empty()) return;

        data.currentMatchIndex--;
        if (data.currentMatchIndex < 0) {
            data.currentMatchIndex = (int)data.matches.size() - 1;
        }

        auto& match = data.matches[data.currentMatchIndex];
        data.scrollTarget = match;
        data.needsScroll = true;

        if (isProcess) {
            data.expandedModules.insert(match.moduleIdx);
            if (!match.isDll && !match.isExport) {
                data.expandedDlls[match.moduleIdx].insert(match.dllIdx);
            }
        }
        else {
            if (!match.isDll && !match.isExport) {
                data.expandedDlls[0].insert(match.dllIdx);
            }
        }

        NavigationItem item;
        if (match.isExport) {
            item.type = ItemType::Export;
            item.moduleIdx = match.moduleIdx;
            item.funcIdx = match.funcIdx;
        }
        else if (match.isDll) {
            item.type = ItemType::Dll;
            item.moduleIdx = match.moduleIdx;
            item.dllIdx = match.dllIdx;
        }
        else {
            item.type = ItemType::ImportFunc;
            item.moduleIdx = match.moduleIdx;
            item.dllIdx = match.dllIdx;
            item.funcIdx = match.funcIdx;
        }
        data.selectedItem = item;
        data.flatListDirty = true;
    }

    // =============================================================================
    // Import/Export Parsing Functions
    // =============================================================================

    inline bool ParseImportsFromDisk(const std::wstring& filePath, std::vector<ExtImpDll>& outImports) {
        std::vector<u8> fileData;
        if (!Detail::LoadPEFile(filePath.c_str(), fileData)) return false;

        if (fileData.size() < sizeof(IMAGE_DOS_HEADER)) return false;
        auto dos = (PIMAGE_DOS_HEADER)fileData.data();
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
        if ((size_t)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS32) > fileData.size()) return false;

        auto nt = (PIMAGE_NT_HEADERS)(fileData.data() + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

        bool pe32 = (nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC);

        DWORD importRva = 0, importSize = 0;
        if (pe32) {
            auto nt32 = (PIMAGE_NT_HEADERS32)nt;
            importRva = nt32->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
            importSize = nt32->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size;
        }
        else {
            auto nt64 = (PIMAGE_NT_HEADERS64)nt;
            importRva = (DWORD)nt64->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
            importSize = (DWORD)nt64->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size;
        }

        if (importRva == 0 || importSize == 0) return true;

        DWORD rawOff = Detail::RvaToRaw(fileData, importRva);
        if (rawOff == 0 || rawOff >= fileData.size()) return false;

        auto desc = (PIMAGE_IMPORT_DESCRIPTOR)(fileData.data() + rawOff);
        DWORD maxDescs = importSize / sizeof(IMAGE_IMPORT_DESCRIPTOR);

        for (DWORD di = 0; di < maxDescs; di++) {
            if ((u8*)(desc + 1) > fileData.data() + fileData.size()) break;
            if (desc->Name == 0 && desc->FirstThunk == 0) break;

            DWORD nameRaw = Detail::RvaToRaw(fileData, desc->Name);
            std::string dllName;
            if (nameRaw && nameRaw < fileData.size())
                dllName = std::string((char*)(fileData.data() + nameRaw));

            if (dllName.empty()) { desc++; continue; }

            ExtImpDll impDll;
            impDll.name = dllName;
            impDll.fromDisk = true;

            DWORD thunkRva = desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk;
            if (thunkRva == 0) { desc++; continue; }

            DWORD thunkRaw = Detail::RvaToRaw(fileData, thunkRva);
            if (thunkRaw == 0 || thunkRaw >= fileData.size()) { desc++; continue; }

            DWORD thunkIdx = 0;
            while (true) {
                if (pe32) {
                    size_t entryOff = thunkRaw + thunkIdx * sizeof(IMAGE_THUNK_DATA32);
                    if (entryOff + sizeof(IMAGE_THUNK_DATA32) > fileData.size()) break;
                    auto thunk = (PIMAGE_THUNK_DATA32)(fileData.data() + entryOff);
                    if (thunk->u1.AddressOfData == 0) break;

                    ExtImpFunc func = {};
                    if (IMAGE_SNAP_BY_ORDINAL32(thunk->u1.Ordinal)) {
                        func.isOrdinal = true;
                        func.ord = (u16)IMAGE_ORDINAL32(thunk->u1.Ordinal);
                        char buf[32]; sprintf(buf, "Ordinal_%u", func.ord);
                        func.name = buf;
                    }
                    else {
                        DWORD hintRva = thunk->u1.AddressOfData;
                        DWORD hintRaw = Detail::RvaToRaw(fileData, hintRva);
                        if (hintRaw && hintRaw + 2 < fileData.size()) {
                            func.hint = *(WORD*)(fileData.data() + hintRaw);
                            func.name = std::string((char*)(fileData.data() + hintRaw + 2));
                        }
                        else {
                            char buf[64]; sprintf(buf, "func_RVA_0x%lX", hintRva);
                            func.name = buf;
                        }
                    }
                    impDll.funcs.push_back(func);
                }
                else {
                    size_t entryOff = thunkRaw + thunkIdx * sizeof(IMAGE_THUNK_DATA64);
                    if (entryOff + sizeof(IMAGE_THUNK_DATA64) > fileData.size()) break;
                    auto thunk = (PIMAGE_THUNK_DATA64)(fileData.data() + entryOff);
                    if (thunk->u1.AddressOfData == 0) break;

                    ExtImpFunc func = {};
                    if (IMAGE_SNAP_BY_ORDINAL64(thunk->u1.Ordinal)) {
                        func.isOrdinal = true;
                        func.ord = (u16)IMAGE_ORDINAL64(thunk->u1.Ordinal);
                        char buf[32]; sprintf(buf, "Ordinal_%u", func.ord);
                        func.name = buf;
                    }
                    else {
                        DWORD hintRva = (DWORD)thunk->u1.AddressOfData;
                        DWORD hintRaw = Detail::RvaToRaw(fileData, hintRva);
                        if (hintRaw && hintRaw + 2 < fileData.size()) {
                            func.hint = *(WORD*)(fileData.data() + hintRaw);
                            func.name = std::string((char*)(fileData.data() + hintRaw + 2));
                        }
                        else {
                            char buf[64]; sprintf(buf, "func_RVA_0x%lX", hintRva);
                            func.name = buf;
                        }
                    }
                    impDll.funcs.push_back(func);
                }
                thunkIdx++;
            }

            outImports.push_back(impDll);
            desc++;
        }

        return true;
    }

    inline bool FillIATFromProcess(HANDLE hProc, ExtModuleData& mod) {
        IMAGE_DOS_HEADER dos = {};
        SIZE_T read = 0;
        if (!ReadProcessMemory(hProc, (LPCVOID)mod.baseAddr, &dos, sizeof(dos), &read) ||
            dos.e_magic != IMAGE_DOS_SIGNATURE)
            return false;

        u64 ntAddr = mod.baseAddr + dos.e_lfanew;
        DWORD importRva = 0;

        if (mod.is32bit) {
            IMAGE_NT_HEADERS32 nt = {};
            if (!ReadProcessMemory(hProc, (LPCVOID)ntAddr, &nt, sizeof(nt), &read) ||
                nt.Signature != IMAGE_NT_SIGNATURE)
                return false;
            importRva = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
        }
        else {
            IMAGE_NT_HEADERS64 nt = {};
            if (!ReadProcessMemory(hProc, (LPCVOID)ntAddr, &nt, sizeof(nt), &read) ||
                nt.Signature != IMAGE_NT_SIGNATURE)
                return false;
            importRva = (DWORD)nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
        }

        if (importRva == 0) return false;

        DWORD descOff = 0;
        for (size_t di = 0; di < mod.imports.size(); di++) {
            IMAGE_IMPORT_DESCRIPTOR desc = {};
            u64 descAddr = mod.baseAddr + importRva + descOff;
            if (!ReadProcessMemory(hProc, (LPCVOID)descAddr, &desc, sizeof(desc), &read)) break;
            if (desc.Name == 0 && desc.FirstThunk == 0) break;

            u64 iatCurrent = mod.baseAddr + desc.FirstThunk;
            for (size_t fi = 0; fi < mod.imports[di].funcs.size(); fi++) {
                mod.imports[di].funcs[fi].iatAddr = iatCurrent;

                if (mod.is32bit) {
                    DWORD resolved32 = 0;
                    if (ReadProcessMemory(hProc, (LPCVOID)iatCurrent, &resolved32, sizeof(resolved32), &read) &&
                        read == sizeof(resolved32)) {
                        mod.imports[di].funcs[fi].resolvedAddr = resolved32;
                    }
                    iatCurrent += 4;
                }
                else {
                    DWORD64 resolved64 = 0;
                    if (ReadProcessMemory(hProc, (LPCVOID)iatCurrent, &resolved64, sizeof(resolved64), &read) &&
                        read == sizeof(resolved64)) {
                        mod.imports[di].funcs[fi].resolvedAddr = resolved64;
                    }
                    iatCurrent += 8;
                }
            }

            descOff += sizeof(IMAGE_IMPORT_DESCRIPTOR);
        }

        return true;
    }

    inline bool ParseImportsFromProcess(HANDLE hProc, ExtModuleData& mod) {
        mod.imports.clear();

        if (!mod.modulePath.empty()) {
            if (ParseImportsFromDisk(mod.modulePath, mod.imports)) {
                if (!mod.imports.empty()) {
                    FillIATFromProcess(hProc, mod);
                    mod.importsParsed = true;
                    return true;
                }
            }
        }

        IMAGE_DOS_HEADER dos = {};
        SIZE_T read = 0;
        if (!ReadProcessMemory(hProc, (LPCVOID)mod.baseAddr, &dos, sizeof(dos), &read)) return false;
        if (dos.e_magic != IMAGE_DOS_SIGNATURE) return false;

        u64 ntAddr = mod.baseAddr + dos.e_lfanew;
        DWORD importRva = 0, importSize = 0;

        if (mod.is32bit) {
            IMAGE_NT_HEADERS32 nt = {};
            if (!ReadProcessMemory(hProc, (LPCVOID)ntAddr, &nt, sizeof(nt), &read)) return false;
            if (nt.Signature != IMAGE_NT_SIGNATURE) return false;
            importRva = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
            importSize = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size;
        }
        else {
            IMAGE_NT_HEADERS64 nt = {};
            if (!ReadProcessMemory(hProc, (LPCVOID)ntAddr, &nt, sizeof(nt), &read)) return false;
            if (nt.Signature != IMAGE_NT_SIGNATURE) return false;
            importRva = (DWORD)nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
            importSize = (DWORD)nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size;
        }

        if (importRva == 0 || importSize == 0) return true;

        DWORD descOff = 0;
        DWORD maxDescs = importSize / sizeof(IMAGE_IMPORT_DESCRIPTOR);

        for (DWORD di = 0; di < maxDescs; di++) {
            IMAGE_IMPORT_DESCRIPTOR desc = {};
            u64 descAddr = mod.baseAddr + importRva + descOff;
            if (!ReadProcessMemory(hProc, (LPCVOID)descAddr, &desc, sizeof(desc), &read)) break;
            if (desc.Name == 0 && desc.OriginalFirstThunk == 0 && desc.FirstThunk == 0) break;

            std::string dllName = Detail::ReadProcString(hProc, mod.baseAddr + desc.Name);
            if (dllName.empty()) { descOff += sizeof(IMAGE_IMPORT_DESCRIPTOR); continue; }

            ExtImpDll impDll;
            impDll.name = dllName;
            impDll.fromDisk = false;

            DWORD iltRva = desc.OriginalFirstThunk;
            DWORD iatRva = desc.FirstThunk;

            if (iltRva == 0) {
                impDll.name = dllName + " [BOUND-ILT=0]";
                mod.imports.push_back(impDll);
                descOff += sizeof(IMAGE_IMPORT_DESCRIPTOR);
                continue;
            }

            u64 iatCurrent = mod.baseAddr + iatRva;
            DWORD thunkIdx = 0;

            while (true) {
                if (mod.is32bit) {
                    IMAGE_THUNK_DATA32 thunk = {};
                    u64 thunkAddr = mod.baseAddr + iltRva + thunkIdx * sizeof(IMAGE_THUNK_DATA32);
                    if (!ReadProcessMemory(hProc, (LPCVOID)thunkAddr, &thunk, sizeof(thunk), &read)) break;
                    if (thunk.u1.AddressOfData == 0) break;

                    ExtImpFunc func = {};

                    DWORD resolved32 = 0;
                    if (ReadProcessMemory(hProc, (LPCVOID)iatCurrent, &resolved32, sizeof(resolved32), &read) &&
                        read == sizeof(resolved32)) {
                        func.resolvedAddr = resolved32;
                    }

                    if (IMAGE_SNAP_BY_ORDINAL32(thunk.u1.Ordinal)) {
                        func.isOrdinal = true;
                        func.ord = (u16)IMAGE_ORDINAL32(thunk.u1.Ordinal);
                        char buf[32]; sprintf(buf, "Ordinal_%u", func.ord);
                        func.name = buf;
                    }
                    else {
                        DWORD hintRva = thunk.u1.AddressOfData;
                        u64 hintAddr = mod.baseAddr + hintRva;
                        u8 hintBuf[256] = {};
                        if (ReadProcessMemory(hProc, (LPCVOID)hintAddr, hintBuf, sizeof(hintBuf) - 1, &read) && read >= 3) {
                            func.hint = *(WORD*)hintBuf;
                            func.name = std::string((char*)(hintBuf + 2));
                        }
                        else {
                            char buf[64]; sprintf(buf, "func_RVA_0x%lX", hintRva);
                            func.name = buf;
                        }
                    }
                    func.iatAddr = iatCurrent;
                    impDll.funcs.push_back(func);
                    iatCurrent += 4;
                }
                else {
                    IMAGE_THUNK_DATA64 thunk = {};
                    u64 thunkAddr = mod.baseAddr + iltRva + thunkIdx * sizeof(IMAGE_THUNK_DATA64);
                    if (!ReadProcessMemory(hProc, (LPCVOID)thunkAddr, &thunk, sizeof(thunk), &read)) break;
                    if (thunk.u1.AddressOfData == 0) break;

                    ExtImpFunc func = {};

                    DWORD64 resolved64 = 0;
                    if (ReadProcessMemory(hProc, (LPCVOID)iatCurrent, &resolved64, sizeof(resolved64), &read) &&
                        read == sizeof(resolved64)) {
                        func.resolvedAddr = resolved64;
                    }

                    if (IMAGE_SNAP_BY_ORDINAL64(thunk.u1.Ordinal)) {
                        func.isOrdinal = true;
                        func.ord = (u16)IMAGE_ORDINAL64(thunk.u1.Ordinal);
                        char buf[32]; sprintf(buf, "Ordinal_%u", func.ord);
                        func.name = buf;
                    }
                    else {
                        DWORD hintRva = (DWORD)thunk.u1.AddressOfData;
                        u64 hintAddr = mod.baseAddr + hintRva;
                        u8 hintBuf[256] = {};
                        if (ReadProcessMemory(hProc, (LPCVOID)hintAddr, hintBuf, sizeof(hintBuf) - 1, &read) && read >= 3) {
                            func.hint = *(WORD*)hintBuf;
                            func.name = std::string((char*)(hintBuf + 2));
                        }
                        else {
                            char buf[64]; sprintf(buf, "func_RVA_0x%lX", hintRva);
                            func.name = buf;
                        }
                    }
                    func.iatAddr = iatCurrent;
                    impDll.funcs.push_back(func);
                    iatCurrent += 8;
                }
                thunkIdx++;
            }

            mod.imports.push_back(impDll);
            descOff += sizeof(IMAGE_IMPORT_DESCRIPTOR);
        }

        mod.importsParsed = true;
        return true;
    }

    inline bool ParseExportsFromDisk(const std::wstring& filePath, u64 imgBase, std::vector<ExtExportFunc>& outExports) {
        std::vector<u8> fileData;
        if (!Detail::LoadPEFile(filePath.c_str(), fileData)) return false;

        if (fileData.size() < sizeof(IMAGE_DOS_HEADER)) return false;
        auto dos = (PIMAGE_DOS_HEADER)fileData.data();
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
        if ((size_t)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS32) > fileData.size()) return false;

        auto nt = (PIMAGE_NT_HEADERS)(fileData.data() + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

        bool pe32 = (nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC);
        if (imgBase == 0) {
            if (pe32) imgBase = ((PIMAGE_NT_HEADERS32)nt)->OptionalHeader.ImageBase;
            else imgBase = ((PIMAGE_NT_HEADERS64)nt)->OptionalHeader.ImageBase;
        }

        DWORD exportRva = 0, exportSize = 0;
        if (pe32) {
            auto nt32 = (PIMAGE_NT_HEADERS32)nt;
            exportRva = nt32->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
            exportSize = nt32->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].Size;
        }
        else {
            auto nt64 = (PIMAGE_NT_HEADERS64)nt;
            exportRva = (DWORD)nt64->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
            exportSize = (DWORD)nt64->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].Size;
        }

        if (exportRva == 0 || exportSize == 0) return true;

        DWORD expRaw = Detail::RvaToRaw(fileData, exportRva);
        if (expRaw == 0 || expRaw + sizeof(IMAGE_EXPORT_DIRECTORY) > fileData.size()) return false;

        auto expDir = (PIMAGE_EXPORT_DIRECTORY)(fileData.data() + expRaw);
        DWORD baseOrdinal = expDir->Base;
        DWORD numNames = expDir->NumberOfNames;
        DWORD numFunctions = expDir->NumberOfFunctions;

        DWORD namePtrRaw = Detail::RvaToRaw(fileData, expDir->AddressOfNames);
        DWORD ordinalRaw = Detail::RvaToRaw(fileData, expDir->AddressOfNameOrdinals);
        DWORD funcPtrRaw = Detail::RvaToRaw(fileData, expDir->AddressOfFunctions);

        if (namePtrRaw == 0 || ordinalRaw == 0 || funcPtrRaw == 0) return false;

        for (DWORD i = 0; i < numNames; i++) {
            if (namePtrRaw + (i + 1) * sizeof(DWORD) > fileData.size()) break;

            DWORD nameRva = *(DWORD*)(fileData.data() + namePtrRaw + i * sizeof(DWORD));
            DWORD nameRaw = Detail::RvaToRaw(fileData, nameRva);

            std::string funcName;
            if (nameRaw && nameRaw < fileData.size())
                funcName = std::string((char*)(fileData.data() + nameRaw));

            if (ordinalRaw + (i + 1) * sizeof(WORD) > fileData.size()) break;
            WORD ordinalIdx = *(WORD*)(fileData.data() + ordinalRaw + i * sizeof(WORD));

            if (funcPtrRaw + ((DWORD)ordinalIdx + 1) * sizeof(DWORD) > fileData.size()) break;
            DWORD funcRva = *(DWORD*)(fileData.data() + funcPtrRaw + ordinalIdx * sizeof(DWORD));

            ExtExportFunc exp;
            exp.name = funcName;
            exp.ordinal = baseOrdinal + ordinalIdx;
            exp.rva = funcRva;
            exp.va = funcRva ? (imgBase + funcRva) : 0;

            if (funcRva >= exportRva && funcRva < exportRva + exportSize) {
                exp.isForwarded = true;
                DWORD fwdRaw = Detail::RvaToRaw(fileData, funcRva);
                if (fwdRaw && fwdRaw < fileData.size())
                    exp.forwarder = std::string((char*)(fileData.data() + fwdRaw));
            }

            outExports.push_back(exp);
        }

        std::set<WORD> namedOrdinals;
        for (DWORD i = 0; i < numNames && ordinalRaw + (i + 1) * sizeof(WORD) <= fileData.size(); i++)
            namedOrdinals.insert(*(WORD*)(fileData.data() + ordinalRaw + i * sizeof(WORD)));

        for (DWORD fi = 0; fi < numFunctions; fi++) {
            if (namedOrdinals.count((WORD)fi)) continue;
            if (funcPtrRaw + (fi + 1) * sizeof(DWORD) > fileData.size()) break;
            DWORD funcRva = *(DWORD*)(fileData.data() + funcPtrRaw + fi * sizeof(DWORD));
            if (funcRva == 0) continue;

            ExtExportFunc exp;
            char buf[32]; sprintf(buf, "Ordinal_%lu", baseOrdinal + fi);
            exp.name = buf;
            exp.ordinal = baseOrdinal + fi;
            exp.rva = funcRva;
            exp.va = imgBase + funcRva;

            if (funcRva >= exportRva && funcRva < exportRva + exportSize) {
                exp.isForwarded = true;
                DWORD fwdRaw = Detail::RvaToRaw(fileData, funcRva);
                if (fwdRaw && fwdRaw < fileData.size())
                    exp.forwarder = std::string((char*)(fileData.data() + fwdRaw));
            }

            outExports.push_back(exp);
        }

        return true;
    }

    inline bool ParseExportsFromProcess(HANDLE hProc, ExtModuleData& mod) {
        mod.exports.clear();

        if (!mod.modulePath.empty()) {
            if (ParseExportsFromDisk(mod.modulePath, mod.baseAddr, mod.exports)) {
                mod.exportsParsed = true;
                return true;
            }
        }

        IMAGE_DOS_HEADER dos = {};
        SIZE_T read = 0;
        if (!ReadProcessMemory(hProc, (LPCVOID)mod.baseAddr, &dos, sizeof(dos), &read)) return false;
        if (dos.e_magic != IMAGE_DOS_SIGNATURE) return false;

        u64 ntAddr = mod.baseAddr + dos.e_lfanew;
        DWORD exportRva = 0, exportSize = 0;

        if (mod.is32bit) {
            IMAGE_NT_HEADERS32 nt = {};
            if (!ReadProcessMemory(hProc, (LPCVOID)ntAddr, &nt, sizeof(nt), &read)) return false;
            if (nt.Signature != IMAGE_NT_SIGNATURE) return false;
            exportRva = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
            exportSize = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].Size;
        }
        else {
            IMAGE_NT_HEADERS64 nt = {};
            if (!ReadProcessMemory(hProc, (LPCVOID)ntAddr, &nt, sizeof(nt), &read)) return false;
            if (nt.Signature != IMAGE_NT_SIGNATURE) return false;
            exportRva = (DWORD)nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
            exportSize = (DWORD)nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].Size;
        }

        if (exportRva == 0 || exportSize == 0) { mod.exportsParsed = true; return true; }

        IMAGE_EXPORT_DIRECTORY expDir = {};
        u64 expAddr = mod.baseAddr + exportRva;
        if (!ReadProcessMemory(hProc, (LPCVOID)expAddr, &expDir, sizeof(expDir), &read)) return false;

        DWORD numNames = expDir.NumberOfNames;
        DWORD numFunctions = expDir.NumberOfFunctions;

        std::vector<DWORD> namePtrs(numNames, 0);
        if (numNames > 0) {
            u64 namePtrAddr = mod.baseAddr + expDir.AddressOfNames;
            if (!ReadProcessMemory(hProc, (LPCVOID)namePtrAddr, namePtrs.data(), numNames * sizeof(DWORD), &read))
                numNames = 0;
        }

        std::vector<WORD> ordinals(numNames, 0);
        if (numNames > 0) {
            u64 ordAddr = mod.baseAddr + expDir.AddressOfNameOrdinals;
            if (!ReadProcessMemory(hProc, (LPCVOID)ordAddr, ordinals.data(), numNames * sizeof(WORD), &read))
                numNames = 0;
        }

        std::vector<DWORD> funcAddrs(numFunctions, 0);
        if (numFunctions > 0) {
            u64 funcAddr = mod.baseAddr + expDir.AddressOfFunctions;
            if (!ReadProcessMemory(hProc, (LPCVOID)funcAddr, funcAddrs.data(), numFunctions * sizeof(DWORD), &read))
                numFunctions = 0;
        }

        for (DWORD i = 0; i < numNames; i++) {
            std::string funcName = Detail::ReadProcString(hProc, mod.baseAddr + namePtrs[i]);
            WORD ordinalIdx = (i < ordinals.size()) ? ordinals[i] : 0;
            DWORD funcRva = (ordinalIdx < numFunctions) ? funcAddrs[ordinalIdx] : 0;

            ExtExportFunc exp;
            exp.name = funcName;
            exp.ordinal = expDir.Base + ordinalIdx;
            exp.rva = funcRva;
            exp.va = funcRva ? (mod.baseAddr + funcRva) : 0;

            if (funcRva >= exportRva && funcRva < exportRva + exportSize) {
                exp.isForwarded = true;
                exp.forwarder = Detail::ReadProcString(hProc, mod.baseAddr + funcRva);
            }

            mod.exports.push_back(exp);
        }

        mod.exportsParsed = true;
        return true;
    }

    inline void CalculateExportEndAddresses(std::vector<ExtExportFunc>& exports) {
        if (exports.empty()) return;

        struct ExpRef { u64 va; size_t idx; };
        std::vector<ExpRef> sorted;

        for (size_t i = 0; i < exports.size(); i++) {
            if (exports[i].va && !exports[i].isForwarded)
                sorted.push_back({ exports[i].va, i });
        }

        std::sort(sorted.begin(), sorted.end(), [](const ExpRef& a, const ExpRef& b) {
            return a.va < b.va;
            });

        for (size_t i = 0; i < sorted.size(); i++) {
            if (i + 1 < sorted.size()) {
                u64 endAddr = sorted[i + 1].va;
                size_t idx = sorted[i].idx;
                exports[idx].endAddr = endAddr;
                exports[idx].funcSize = (u32)(endAddr - sorted[i].va);
                exports[idx].endAddrValid = true;
            }
        }
    }

    inline void CalculateImportEndAddresses(HANDLE hProc, std::vector<ExtModuleData>& modules) {
        std::map<std::string, size_t> dllToModule;
        for (size_t mi = 0; mi < modules.size(); mi++)
            dllToModule[Detail::ToLower(modules[mi].moduleName)] = mi;

        for (size_t mi = 0; mi < modules.size(); mi++) {
            if (!modules[mi].importsParsed) continue;

            for (auto& impDll : modules[mi].imports) {
                std::string dllLower = Detail::ToLower(impDll.name);

                auto it = dllToModule.find(dllLower);
                if (it == dllToModule.end()) {
                    for (auto& kv : dllToModule) {
                        if (kv.first.find(dllLower) != std::string::npos ||
                            dllLower.find(kv.first) != std::string::npos) {
                            it = dllToModule.find(kv.first);
                            break;
                        }
                    }
                }

                if (it == dllToModule.end()) continue;

                size_t expModIdx = it->second;
                ExtModuleData& expMod = modules[expModIdx];

                if (!expMod.exportsParsed) {
                    ParseExportsFromProcess(hProc, expMod);
                    CalculateExportEndAddresses(expMod.exports);
                }

                if (expMod.exports.empty()) continue;

                struct ExpEntry { u64 va; u64 endAddr; u32 size; bool valid; };
                std::vector<ExpEntry> expSorted;

                for (auto& exp : expMod.exports) {
                    if (exp.va && !exp.isForwarded)
                        expSorted.push_back({ exp.va, exp.endAddr, exp.funcSize, exp.endAddrValid });
                }

                std::sort(expSorted.begin(), expSorted.end(), [](const ExpEntry& a, const ExpEntry& b) {
                    return a.va < b.va;
                    });

                for (auto& func : impDll.funcs) {
                    if (func.resolvedAddr == 0) continue;

                    int lo = 0, hi = (int)expSorted.size() - 1;
                    int bestIdx = -1;

                    while (lo <= hi) {
                        int mid = lo + (hi - lo) / 2;
                        if (expSorted[mid].va == func.resolvedAddr) {
                            bestIdx = mid;
                            break;
                        }
                        else if (expSorted[mid].va < func.resolvedAddr) {
                            bestIdx = mid;
                            lo = mid + 1;
                        }
                        else {
                            hi = mid - 1;
                        }
                    }

                    if (bestIdx >= 0 && expSorted[bestIdx].va == func.resolvedAddr) {
                        func.endAddr = expSorted[bestIdx].endAddr;
                        func.funcSize = expSorted[bestIdx].size;
                        func.endAddrValid = expSorted[bestIdx].valid;
                    }
                    else if (bestIdx >= 0 && bestIdx + 1 < (int)expSorted.size()) {
                        u64 nextStart = expSorted[bestIdx + 1].va;
                        func.endAddr = nextStart;
                        func.funcSize = (u32)(nextStart - func.resolvedAddr);
                        func.endAddrValid = true;
                    }
                }
            }
        }
    }

    // =============================================================================
    // EnhanceInstance - Main API
    // =============================================================================

    inline void EnhanceInstance(InstanceInfo* inst) {
        if (!inst || !inst->loaded) return;

        ExtInstanceData& data = g_data[inst->id];
        data.isProcess = (inst->type == InstanceType::Process);
        data.is64bit = inst->is64bit;

        if (inst->type == InstanceType::Process && inst->hProcess) {
            data.processModules.clear();

            HMODULE hMods[1024];
            DWORD cbNeeded = 0;
            DWORD modCount = 0;

            if (EnumProcessModulesEx(inst->hProcess, hMods, sizeof(hMods), &cbNeeded, LIST_MODULES_ALL))
                modCount = cbNeeded / sizeof(HMODULE);
            else if (EnumProcessModulesEx(inst->hProcess, hMods, sizeof(hMods), &cbNeeded, LIST_MODULES_32BIT))
                modCount = cbNeeded / sizeof(HMODULE);
            else if (EnumProcessModules(inst->hProcess, hMods, sizeof(hMods), &cbNeeded))
                modCount = cbNeeded / sizeof(HMODULE);

            for (DWORD i = 0; i < modCount && i < 1024; i++) {
                ExtModuleData mdata;
                mdata.baseAddr = (u64)hMods[i];
                mdata.isMainModule = (i == 0);

                MODULEINFO modInfo = {};
                if (GetModuleInformation(inst->hProcess, hMods[i], &modInfo, sizeof(modInfo)))
                    mdata.moduleSize = modInfo.SizeOfImage;

                wchar_t modPath[MAX_PATH] = {};
                if (GetModuleFileNameExW(inst->hProcess, hMods[i], modPath, MAX_PATH)) {
                    mdata.modulePath = modPath;
                    std::wstring wfn = modPath;
                    size_t lslash = wfn.find_last_of(L"\\/");
                    if (lslash != std::wstring::npos) wfn = wfn.substr(lslash + 1);
                    for (wchar_t wc : wfn) mdata.moduleName += (wc < 128) ? (char)wc : '?';
                }
                else {
                    char buf[32]; sprintf(buf, "mod_0x%llX", mdata.baseAddr);
                    mdata.moduleName = buf;
                }

                if (!Detail::DetectModuleBitness(inst->hProcess, mdata.baseAddr, mdata.is32bit))
                    mdata.is32bit = inst->is64bit ? false : true;

                // Parse imports (what this module imports FROM other DLLs)
                ParseImportsFromProcess(inst->hProcess, mdata);

                // ======= FIX: Parse exports (what this module EXPORTS to others) =======
                ParseExportsFromProcess(inst->hProcess, mdata);
                CalculateExportEndAddresses(mdata.exports);
                // ========================================================================

                data.processModules.push_back(std::move(mdata));
            }

            CalculateImportEndAddresses(inst->hProcess, data.processModules);

            // Build symbol table from all modules' exports
            inst->syms.addr2name.clear();
            inst->syms.name2addr.clear();
            for (auto& mod : data.processModules) {
                // ======= FIX: Add exports to symbol table =======
                for (auto& exp : mod.exports) {
                    if (exp.va && !exp.name.empty() && !exp.isForwarded) {
                        std::string fullName = mod.moduleName + "." + exp.name;
                        inst->syms.addr2name[exp.va] = fullName;
                        inst->syms.name2addr[fullName] = exp.va;
                        inst->syms.name2addr[exp.name] = exp.va;

                        // Short name without extension
                        std::string shortMod = mod.moduleName;
                        size_t dot = shortMod.find_last_of('.');
                        if (dot != std::string::npos) shortMod = shortMod.substr(0, dot);
                        inst->syms.name2addr[shortMod + "." + exp.name] = exp.va;
                    }
                }
                // =================================================

                // Keep IAT entries too
                for (auto& imp : mod.imports) {
                    for (auto& func : imp.funcs) {
                        if (func.iatAddr && !func.name.empty()) {
                            std::string fullName = imp.name + "." + func.name;
                            inst->syms.addr2name[func.iatAddr] = fullName;
                            inst->syms.name2addr[fullName] = func.iatAddr;

                            std::string shortDll = imp.name;
                            size_t dot = shortDll.find_last_of('.');
                            if (dot != std::string::npos) shortDll = shortDll.substr(0, dot);
                            std::string shortName = shortDll + "." + func.name;
                            inst->syms.name2addr[shortName] = func.iatAddr;
                            inst->syms.name2addr[func.name] = func.iatAddr;
                        }
                    }
                }
            }
        }
        else if (inst->type == InstanceType::File) {
            // ... file mode unchanged ...
            data.fileImports.clear();
            data.fileExports.clear();

            for (auto& d : inst->pe.imps) {
                ExtImpDll extDll;
                extDll.name = d.name;
                extDll.fromDisk = true;

                for (auto& f : d.funcs) {
                    ExtImpFunc extFunc;
                    extFunc.name = f.name;
                    extFunc.ord = f.ord;
                    extFunc.iatAddr = f.iatAddr;

                    if (inst->mem.InRange(f.iatAddr)) {
                        if (inst->pe.is64)
                            extFunc.resolvedAddr = inst->mem.Read64(f.iatAddr);
                        else
                            extFunc.resolvedAddr = inst->mem.Read32(f.iatAddr);
                    }

                    extDll.funcs.push_back(extFunc);
                }

                data.fileImports.push_back(extDll);
            }

            if (!inst->filePath.empty()) {
                ParseExportsFromDisk(inst->filePath, inst->pe.imgBase, data.fileExports);
                CalculateExportEndAddresses(data.fileExports);
            }
        }

        data.enhanced = true;
        data.flatListDirty = true;

        if (g_ctx.logFunc) {
            if (inst->type == InstanceType::Process) {
                size_t totalExports = 0;
                for (auto& mod : data.processModules)
                    totalExports += mod.exports.size();
                g_ctx.logFunc("Enhanced " + inst->name + ": " +
                    std::to_string(data.processModules.size()) + " modules, " +
                    std::to_string(totalExports) + " total exports");
            }
            else {
                size_t totalFuncs = 0;
                for (auto& dll : data.fileImports) totalFuncs += dll.funcs.size();
                g_ctx.logFunc("Enhanced imports for " + inst->name + ": " +
                    std::to_string(data.fileImports.size()) + " DLLs, " +
                    std::to_string(totalFuncs) + " functions, " +
                    std::to_string(data.fileExports.size()) + " exports");
            }
        }
    }
    // =============================================================================
    // Helper: Go to address in disasm
    // =============================================================================

    inline void GoToAddress(InstanceInfo* inst, u64 addr, bool dop) {
        if (!inst || dop || addr == 0) return;
        inst->viewAddr = addr;
        inst->selAddr = addr;
        InstMgr.SetActiveInstance(inst->id);
        if (g_ctx.getSlotForInstance) {
            int slot = g_ctx.getSlotForInstance(inst->id);
            if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
        }
        if (g_ctx.requestFocusToDisasm) {
            g_ctx.requestFocusToDisasm(inst);
        }
    }

    // =============================================================================
    // Rendering - With Full Keyboard Navigation
    // =============================================================================

    inline void RenderImportsForInstance(InstanceInfo* inst) {
        bool dop = g_ctx.isAnyDialogOpen ? g_ctx.isAnyDialogOpen() : false;
        bool showHex = g_ctx.showHexPrefix ? *g_ctx.showHexPrefix : false;
        ImGuiIO& io = ImGui::GetIO();

        auto fmtAddr = [showHex](u64 addr, bool pad64 = false) -> std::string {
            char buf[32];
            if (pad64 || addr > 0xFFFFFFFF)
                sprintf(buf, showHex ? "0x%016llX" : "%016llX", addr);
            else
                sprintf(buf, showHex ? "0x%08llX" : "%08llX", addr);
            return buf;
        };

        // === No Instance ===
        if (!inst) {
            ImGui::TextColored(Colors::DimGray, "No instance bound to this slot");
            ImGui::Separator();
            ImGui::TextWrapped("Open a file (Ctrl+O) or attach a process (Ctrl+N) to populate this view.");
            return;
        }

        if (!inst->loaded) {
            ImGui::TextColored(Colors::Red, "Instance not accessible");
            return;
        }

        ExtInstanceData* data = GetData(inst->id);
        bool isProcess = (inst->type == InstanceType::Process);

        // Check if imports panel is focused
        bool listboxFocused = g_ctx.isFocused ? g_ctx.isFocused(FocusPanel::IMPORTS, inst) : false;
        bool searchFocused = g_ctx.isFocused ? g_ctx.isFocused(FocusPanel::IMPORTS_SEARCH, inst) : false;

        // =========================================================================
        // HEADER
        // =========================================================================
        if (isProcess) {
            ImGui::Text("Process:"); ImGui::SameLine();
            ImGui::TextColored(Colors::Blue, "%s", inst->shortName.c_str());
            ImGui::SameLine();
            ImGui::Text("PID:"); ImGui::SameLine();
            ImGui::TextColored(Colors::Blue, "%lu", inst->pid);

            ImGui::Text("Base:"); ImGui::SameLine();
            ImGui::TextColored(Colors::Blue, "%s", fmtAddr(inst->processBaseAddr).c_str());
            ImGui::SameLine();
            ImGui::Text("Size:"); ImGui::SameLine();
            ImGui::TextColored(Colors::Blue, "%s%X", showHex ? "0x" : "", inst->processImageSize);
        }
        else {
            ImGui::Text("Module:"); ImGui::SameLine();
            ImGui::TextColored(Colors::Blue, "%s", inst->shortName.c_str());
            ImGui::SameLine();
            ImGui::Text("Base:"); ImGui::SameLine();
            ImGui::TextColored(Colors::Blue, "%s", fmtAddr(inst->mem.base).c_str());
            ImGui::SameLine();
            ImGui::Text("Arch:"); ImGui::SameLine();
            ImGui::TextColored(Colors::Blue, "%s", inst->pe.is64 ? "64-bit" : "32-bit");
        }

        ImGui::Separator();

        // =========================================================================
        // SEARCH BAR WITH KEYBOARD HANDLING
        // =========================================================================
        if (data) {
            // Search input
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 150);

            // Track if search box has keyboard focus
            bool searchWasFocused = ImGui::IsItemActive();

            ImGuiInputTextFlags searchFlags = ImGuiInputTextFlags_EnterReturnsTrue;
            bool enterPressed = data->filter.Draw("###search_imports");

            bool searchIsNowFocused = ImGui::IsItemActive();

            // If user clicked into search box, set focus
            if (searchIsNowFocused && !searchWasFocused && g_ctx.setFocusPanel) {
                g_ctx.setFocusPanel(FocusPanel::IMPORTS_SEARCH, inst);
            }

            // Handle search keyboard shortcuts when search is focused
            if (searchFocused && !dop) {
                // Enter or F3 = next match
                if (enterPressed || ImGui::IsKeyPressed(ImGuiKey_F3, false)) {
                    if (io.KeyShift) {
                        GoToPrevMatch(*data, isProcess);
                    }
                    else {
                        // If text changed, update matches first
                        if (strcmp(data->lastFilterText, data->filter.InputBuf) != 0) {
                            strcpy(data->lastFilterText, data->filter.InputBuf);
                            UpdateSearchMatches(*data, isProcess);
                        }
                        else {
                            GoToNextMatch(*data, isProcess);
                        }
                    }
                }

                // Shift+F3 = previous match
                if (io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_F3, false)) {
                    GoToPrevMatch(*data, isProcess);
                }

                // Arrow Down/Up = transfer focus to listbox
                if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, false) ||
                    ImGui::IsKeyPressed(ImGuiKey_UpArrow, false)) {
                    // Clear keyboard focus from search box
                    ImGui::ClearActiveID();

                    // Set focus to listbox
                    if (g_ctx.setFocusPanel) {
                        g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                    }

                    // Select first/last item if nothing selected
                    if (!data->selectedItem.IsValid() && !data->flatNavList.empty()) {
                        if (data->flatListDirty) {
                            RebuildFlatNavList(*data, isProcess);
                        }
                        data->selectedItem = data->flatNavList[0];
                    }
                }
            }

            // Check if filter text changed
            if (strcmp(data->lastFilterText, data->filter.InputBuf) != 0) {
                strcpy(data->lastFilterText, data->filter.InputBuf);
                UpdateSearchMatches(*data, isProcess);
            }

            ImGui::SameLine();
            ImGui::Checkbox("Hide", &data->hideNonMatching);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Hide non-matching items");

            // Match count and navigation buttons
            if (data->filter.IsActive() && !data->matches.empty()) {
                ImGui::SameLine();
                ImGui::TextColored(Colors::Green, "%d/%zu",
                    data->currentMatchIndex + 1, data->matches.size());
                ImGui::SameLine();
                if (ImGui::SmallButton("<")) GoToPrevMatch(*data, isProcess);
                ImGui::SameLine();
                if (ImGui::SmallButton(">")) GoToNextMatch(*data, isProcess);
            }
        }

        // Refresh button
        if (isProcess) {
            if (ImGui::Button("Refresh")) {
                InstMgr.RefreshProcessMemory(inst->id);
                EnhanceInstance(inst);
                if (data) UpdateSearchMatches(*data, true);
                if (g_ctx.logFunc) g_ctx.logFunc("Refreshed imports for " + inst->name);
            }
            ImGui::SameLine();
        }

        size_t totalImports = 0, totalExports = 0;
        if (data) {
            if (isProcess) {
                for (auto& mod : data->processModules) {
                    for (auto& dll : mod.imports) totalImports += dll.funcs.size();
                    totalExports += mod.exports.size();
                }
            }
            else {
                for (auto& dll : data->fileImports) totalImports += dll.funcs.size();
                totalExports = data->fileExports.size();
            }
        }

        ImGui::TextColored(Colors::DimGray, "Imports: %zu | Exports: %zu", totalImports, totalExports);

        ImGui::Separator();

        if (!data) {
            ImGui::TextColored(Colors::DimGray, "No enhanced data. Click Refresh.");
            return;
        }

        bool hasActiveFilter = data->filter.IsActive();
        bool hideOthers = data->hideNonMatching && hasActiveFilter;

        // Rebuild flat list if needed
        if (data->flatListDirty) {
            RebuildFlatNavList(*data, isProcess);
        }

        // =========================================================================
        // LISTBOX KEYBOARD HANDLING
        // =========================================================================
        if (listboxFocused && !dop) {
            int currentIdx = FindItemInFlatList(*data, data->selectedItem);

            // Up arrow
            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, true)) {
                if (currentIdx > 0) {
                    data->selectedItem = data->flatNavList[currentIdx - 1];
                    data->needsScroll = true;
                }
            }

            // Down arrow
            if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, true)) {
                if (currentIdx >= 0 && currentIdx < (int)data->flatNavList.size() - 1) {
                    data->selectedItem = data->flatNavList[currentIdx + 1];
                    data->needsScroll = true;
                }
                else if (currentIdx < 0 && !data->flatNavList.empty()) {
                    data->selectedItem = data->flatNavList[0];
                    data->needsScroll = true;
                }
            }

            // Right arrow = expand
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, false)) {
                auto& sel = data->selectedItem;
                if (sel.type == ItemType::Module) {
                    data->expandedModules.insert(sel.moduleIdx);
                    data->flatListDirty = true;
                }
                else if (sel.type == ItemType::Dll) {
                    data->expandedDlls[sel.moduleIdx].insert(sel.dllIdx);
                    data->flatListDirty = true;
                }
            }

            // Left arrow = collapse
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false)) {
                auto& sel = data->selectedItem;
                if (sel.type == ItemType::Module) {
                    data->expandedModules.erase(sel.moduleIdx);
                    data->flatListDirty = true;
                }
                else if (sel.type == ItemType::Dll) {
                    data->expandedDlls[sel.moduleIdx].erase(sel.dllIdx);
                    data->flatListDirty = true;
                }
                else if (sel.type == ItemType::ImportFunc) {
                    // Go to parent DLL
                    NavigationItem parent;
                    parent.type = ItemType::Dll;
                    parent.moduleIdx = sel.moduleIdx;
                    parent.dllIdx = sel.dllIdx;
                    data->selectedItem = parent;
                    data->needsScroll = true;
                }
            }

            // Enter = go to disasm
            if (ImGui::IsKeyPressed(ImGuiKey_Enter, false)) {
                auto& sel = data->selectedItem;
                if (sel.address != 0) {
                    GoToAddress(inst, sel.address, dop);
                }
            }

            // F3 = next match, Shift+F3 = prev match
            if (ImGui::IsKeyPressed(ImGuiKey_F3, false)) {
                if (io.KeyShift) {
                    GoToPrevMatch(*data, isProcess);
                }
                else {
                    GoToNextMatch(*data, isProcess);
                }
            }

            // Page Up/Down
            if (ImGui::IsKeyPressed(ImGuiKey_PageUp, false)) {
                int newIdx = std::max(0, currentIdx - 10);
                if (!data->flatNavList.empty()) {
                    data->selectedItem = data->flatNavList[newIdx];
                    data->needsScroll = true;
                }
            }
            if (ImGui::IsKeyPressed(ImGuiKey_PageDown, false)) {
                int newIdx = std::min((int)data->flatNavList.size() - 1, currentIdx + 10);
                if (newIdx >= 0) {
                    data->selectedItem = data->flatNavList[newIdx];
                    data->needsScroll = true;
                }
            }

            // Home/End
            if (ImGui::IsKeyPressed(ImGuiKey_Home, false) && !data->flatNavList.empty()) {
                data->selectedItem = data->flatNavList[0];
                data->needsScroll = true;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_End, false) && !data->flatNavList.empty()) {
                data->selectedItem = data->flatNavList.back();
                data->needsScroll = true;
            }
        }

        // =========================================================================
        // PROCESS MODE LISTBOX
        // =========================================================================
        if (isProcess) {
            if (data->processModules.empty()) {
                ImGui::TextColored(Colors::DimGray, "No modules found.");
                return;
            }

            ImGui::BeginChild("###module_list", ImVec2(0, 0), true);

            // Click to focus listbox
            if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
                if (g_ctx.setFocusPanel) {
                    g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                }
            }

            for (size_t mi = 0; mi < data->processModules.size(); mi++) {
                auto& pmod = data->processModules[mi];
                ImGui::PushID((int)mi);

                bool moduleHasMatch = data->matchedModuleIdxs.count(mi) > 0;
                bool moduleHasChildMatch = data->matchedDllIdxs.count(mi) > 0;
                bool moduleExpanded = data->expandedModules.count(mi) > 0;

                // Skip if hiding non-matches
                if (hideOthers && !moduleHasMatch && !moduleHasChildMatch) {
                    ImGui::PopID();
                    continue;
                }

                size_t modImports = 0;
                for (auto& dll : pmod.imports) modImports += dll.funcs.size();

                // Check if this module is selected
                NavigationItem modItem;
                modItem.type = ItemType::Module;
                modItem.moduleIdx = mi;
                modItem.address = pmod.baseAddr;
                bool isSelected = (data->selectedItem == modItem);

                // Module header
                char modLabel[512];
                sprintf(modLabel, "%s%s %s [%s] (%u KB, %zu imp)",
                    moduleExpanded ? "[-] " : "[+] ",
                    mi == 0 ? "[MAIN]" : "",
                    pmod.moduleName.c_str(),
                    fmtAddr(pmod.baseAddr).c_str(),
                    pmod.moduleSize / 1024, modImports);

                // Selection background
                if (isSelected) {
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                    ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                        ImGui::ColorConvertFloat4ToU32(listboxFocused ? Colors::SelectionBg : Colors::SelectionBgDim));
                }

                // Scroll to selected
                if (isSelected && data->needsScroll) {
                    ImGui::SetScrollHereY(0.3f);
                    data->needsScroll = false;
                }

                // Color based on match state
                ImVec4 modColor = mi == 0 ? Colors::Yellow : Colors::LightBlue;
                if (hasActiveFilter && moduleHasChildMatch) {
                    modColor = Colors::MatchedDll;
                }

                ImGui::PushStyleColor(ImGuiCol_Text, modColor);

                if (ImGui::Selectable(modLabel, isSelected, ImGuiSelectableFlags_AllowDoubleClick)) {
                    data->selectedItem = modItem;
                    if (g_ctx.setFocusPanel) {
                        g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                    }

                    // Toggle expand on click
                    if (moduleExpanded) {
                        data->expandedModules.erase(mi);
                    }
                    else {
                        data->expandedModules.insert(mi);
                    }
                    data->flatListDirty = true;

                    // Double-click to go
                    if (ImGui::IsMouseDoubleClicked(0)) {
                        GoToAddress(inst, pmod.baseAddr, dop);
                    }
                }

                ImGui::PopStyleColor();

                // Render expanded content
// Process mode render - moduleExpanded içi:
                if (moduleExpanded) {
                    ImGui::Indent(20.0f);

                    // ======= FIX: Show EXPORTS first (PyDict_New, etc.) =======
                    if (!pmod.exports.empty()) {
                        // Exports header
                        ImGui::TextColored(Colors::Cyan, "Exports (%zu):", pmod.exports.size());
                        ImGui::Indent(10.0f);

                        for (size_t ei = 0; ei < pmod.exports.size(); ei++) {
                            auto& exp = pmod.exports[ei];
                            ImGui::PushID((int)(ei + 50000));

                            // Check if this export matches search
                            size_t expKey = mi * 100000 + ei;
                            bool expIsMatch = data->matchedFileExportIdxs.count(expKey) > 0;

                            if (hideOthers && !expIsMatch) {
                                ImGui::PopID();
                                continue;
                            }

                            NavigationItem expItem;
                            expItem.type = ItemType::Export;
                            expItem.moduleIdx = mi;
                            expItem.funcIdx = ei;
                            expItem.address = exp.va;
                            bool expSelected = (data->selectedItem == expItem);

                            char expLabel[256];
                            if (exp.isForwarded) {
                                sprintf(expLabel, "[%u] %s -> %s",
                                    exp.ordinal, exp.name.c_str(), exp.forwarder.c_str());
                            }
                            else {
                                sprintf(expLabel, "[%u] %s [%s]",
                                    exp.ordinal, exp.name.c_str(), fmtAddr(exp.va).c_str());
                            }

                            // Selection background
                            if (expSelected) {
                                ImVec2 p = ImGui::GetCursorScreenPos();
                                ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                                ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                                    ImGui::ColorConvertFloat4ToU32(listboxFocused ? Colors::SelectionBg : Colors::SelectionBgDim));
                            }

                            // Match highlight
                            if (expIsMatch && hasActiveFilter) {
                                ImVec2 p = ImGui::GetCursorScreenPos();
                                ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                                ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                                    ImGui::ColorConvertFloat4ToU32(Colors::HighlightBg));
                            }

                            // Scroll to this item if needed
                            if (expSelected && data->needsScroll) {
                                ImGui::SetScrollHereY(0.3f);
                                data->needsScroll = false;
                            }

                            ImVec4 expColor = Colors::Green;
                            if (expIsMatch && hasActiveFilter) {
                                expColor = Colors::HighlightText;
                            }

                            ImGui::PushStyleColor(ImGuiCol_Text, expColor);

                            if (ImGui::Selectable(expLabel, expSelected, ImGuiSelectableFlags_AllowDoubleClick)) {
                                data->selectedItem = expItem;
                                if (g_ctx.setFocusPanel) {
                                    g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                                }

                                if (ImGui::IsMouseDoubleClicked(0) && exp.va) {
                                    GoToAddress(inst, exp.va, dop);
                                }
                            }

                            ImGui::PopStyleColor();

                            // Tooltip
                            if (ImGui::IsItemHovered()) {
                                ImGui::BeginTooltip();
                                ImGui::Text("Export:"); ImGui::SameLine();
                                ImGui::TextColored(Colors::Green, "%s", exp.name.c_str());
                                ImGui::Text("Ordinal:"); ImGui::SameLine();
                                ImGui::TextColored(Colors::Blue, "%u", exp.ordinal);
                                if (exp.va) {
                                    ImGui::Text("Address:"); ImGui::SameLine();
                                    ImGui::TextColored(Colors::Blue, "%s", fmtAddr(exp.va).c_str());
                                }
                                if (exp.isForwarded) {
                                    ImGui::Text("Forwarded:"); ImGui::SameLine();
                                    ImGui::TextColored(Colors::Orange, "%s", exp.forwarder.c_str());
                                }
                                if (exp.funcSize > 0) {
                                    ImGui::Text("Size:"); ImGui::SameLine();
                                    ImGui::TextColored(Colors::Blue, "0x%X bytes", exp.funcSize);
                                }
                                ImGui::Separator();
                                ImGui::TextColored(Colors::DimGray, "Enter: Go to address");
                                ImGui::EndTooltip();
                            }

                            ImGui::PopID();
                        }

                        ImGui::Unindent(10.0f);
                        ImGui::Spacing();
                    }
                    // ===========================================================

                    // === IMPORTS (what this module imports from others) ===
                    if (!pmod.imports.empty()) {
                        ImGui::TextColored(Colors::DimGray, "Imports (%zu DLLs):", pmod.imports.size());
                        ImGui::Indent(10.0f);

                        for (size_t di = 0; di < pmod.imports.size(); di++) {
                            // ... existing import DLL rendering code ...
                            auto& dll = pmod.imports[di];
                            ImGui::PushID((int)(di + 10000));

                            bool dllHasMatch = data->matchedDllIdxs[mi].count(di) > 0;
                            auto funcMatchKey = std::make_pair(mi, di);
                            bool dllHasFuncMatch = data->matchedFuncIdxs.count(funcMatchKey) > 0 &&
                                !data->matchedFuncIdxs[funcMatchKey].empty();
                            bool dllExpanded = data->expandedDlls[mi].count(di) > 0;

                            if (hideOthers && !dllHasMatch && !dllHasFuncMatch) {
                                ImGui::PopID();
                                continue;
                            }

                            u64 iatStart = dll.funcs.empty() ? 0 : dll.funcs.front().iatAddr;

                            NavigationItem dllItem;
                            dllItem.type = ItemType::Dll;
                            dllItem.moduleIdx = mi;
                            dllItem.dllIdx = di;
                            dllItem.address = iatStart;
                            bool dllSelected = (data->selectedItem == dllItem);

                            char dllLabel[256];
                            sprintf(dllLabel, "%s%s (%zu)",
                                dllExpanded ? "[-] " : "[+] ",
                                dll.name.c_str(), dll.funcs.size());

                            if (dllSelected) {
                                ImVec2 p = ImGui::GetCursorScreenPos();
                                ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                                ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                                    ImGui::ColorConvertFloat4ToU32(listboxFocused ? Colors::SelectionBg : Colors::SelectionBgDim));
                            }

                            if (dllSelected && data->needsScroll) {
                                ImGui::SetScrollHereY(0.3f);
                                data->needsScroll = false;
                            }

                            ImVec4 dllColor = Colors::DimGray; // Dimmed for imports
                            if (hasActiveFilter && (dllHasMatch || dllHasFuncMatch)) {
                                dllColor = Colors::Orange;
                            }

                            ImGui::PushStyleColor(ImGuiCol_Text, dllColor);

                            if (ImGui::Selectable(dllLabel, dllSelected, ImGuiSelectableFlags_AllowDoubleClick)) {
                                data->selectedItem = dllItem;
                                if (g_ctx.setFocusPanel) {
                                    g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                                }

                                if (dllExpanded) {
                                    data->expandedDlls[mi].erase(di);
                                }
                                else {
                                    data->expandedDlls[mi].insert(di);
                                }
                                data->flatListDirty = true;
                            }

                            ImGui::PopStyleColor();

                            // Render import functions if DLL is expanded
                            if (dllExpanded) {
                                ImGui::Indent(20.0f);

                                for (size_t fi = 0; fi < dll.funcs.size(); fi++) {
                                    auto& func = dll.funcs[fi];
                                    ImGui::PushID((int)fi);

                                    bool funcIsMatch = data->matchedFuncIdxs[funcMatchKey].count(fi) > 0;

                                    if (hideOthers && !funcIsMatch) {
                                        ImGui::PopID();
                                        continue;
                                    }

                                    NavigationItem funcItem;
                                    funcItem.type = ItemType::ImportFunc;
                                    funcItem.moduleIdx = mi;
                                    funcItem.dllIdx = di;
                                    funcItem.funcIdx = fi;
                                    funcItem.address = func.iatAddr;
                                    bool funcSelected = (data->selectedItem == funcItem);

                                    char funcLabel[256];
                                    sprintf(funcLabel, "%s", func.name.c_str());

                                    if (funcSelected) {
                                        ImVec2 p = ImGui::GetCursorScreenPos();
                                        ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                                        ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                                            ImGui::ColorConvertFloat4ToU32(listboxFocused ? Colors::SelectionBg : Colors::SelectionBgDim));
                                    }

                                    ImVec4 funcColor = Colors::DimGray;
                                    if (funcIsMatch && hasActiveFilter) {
                                        funcColor = Colors::HighlightText;
                                    }

                                    ImGui::PushStyleColor(ImGuiCol_Text, funcColor);

                                    if (ImGui::Selectable(funcLabel, funcSelected)) {
                                        data->selectedItem = funcItem;
                                    }

                                    ImGui::PopStyleColor();
                                    ImGui::PopID();
                                }

                                ImGui::Unindent(20.0f);
                            }

                            ImGui::PopID();
                        }

                        ImGui::Unindent(10.0f);
                    }

                    ImGui::Unindent(20.0f);
                }
                ImGui::PopID();
            }

            ImGui::EndChild();
            return;
        }

        // =========================================================================
        // FILE MODE
        // =========================================================================
        if (ImGui::BeginTabBar("###file_import_tabs")) {

            // === IMPORTS TAB ===
            if (ImGui::BeginTabItem("Imports###file_imp_tab")) {
                ImGui::BeginChild("###file_imports_child", ImVec2(0, 0), true);

                if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
                    if (g_ctx.setFocusPanel) {
                        g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                    }
                }

                for (size_t di = 0; di < data->fileImports.size(); di++) {
                    auto& dll = data->fileImports[di];
                    ImGui::PushID((int)di);

                    bool dllHasMatch = data->matchedDllIdxs[0].count(di) > 0;
                    auto funcMatchKey = std::make_pair((size_t)0, di);
                    bool dllHasFuncMatch = data->matchedFuncIdxs.count(funcMatchKey) > 0 &&
                        !data->matchedFuncIdxs[funcMatchKey].empty();
                    bool dllExpanded = data->expandedDlls[0].count(di) > 0;

                    if (hideOthers && !dllHasMatch && !dllHasFuncMatch) {
                        ImGui::PopID();
                        continue;
                    }

                    u64 iatStart = dll.funcs.empty() ? 0 : dll.funcs.front().iatAddr;

                    NavigationItem dllItem;
                    dllItem.type = ItemType::Dll;
                    dllItem.moduleIdx = 0;
                    dllItem.dllIdx = di;
                    dllItem.address = iatStart;
                    bool dllSelected = (data->selectedItem == dllItem);

                    char dllLabel[256];
                    sprintf(dllLabel, "%s%s (%zu) [%s]",
                        dllExpanded ? "[-] " : "[+] ",
                        dll.name.c_str(), dll.funcs.size(), fmtAddr(iatStart).c_str());

                    if (dllSelected) {
                        ImVec2 p = ImGui::GetCursorScreenPos();
                        ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                        ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                            ImGui::ColorConvertFloat4ToU32(listboxFocused ? Colors::SelectionBg : Colors::SelectionBgDim));
                    }

                    if (dllSelected && data->needsScroll) {
                        ImGui::SetScrollHereY(0.3f);
                        data->needsScroll = false;
                    }

                    ImVec4 dllColor = Colors::Orange;
                    if (hasActiveFilter && (dllHasMatch || dllHasFuncMatch)) {
                        dllColor = Colors::HighlightText;
                    }

                    ImGui::PushStyleColor(ImGuiCol_Text, dllColor);

                    if (ImGui::Selectable(dllLabel, dllSelected, ImGuiSelectableFlags_AllowDoubleClick)) {
                        data->selectedItem = dllItem;
                        if (g_ctx.setFocusPanel) {
                            g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                        }

                        if (dllExpanded) {
                            data->expandedDlls[0].erase(di);
                        }
                        else {
                            data->expandedDlls[0].insert(di);
                        }
                        data->flatListDirty = true;

                        if (ImGui::IsMouseDoubleClicked(0)) {
                            GoToAddress(inst, iatStart, dop);
                        }
                    }

                    ImGui::PopStyleColor();

                    if (dllExpanded) {
                        ImGui::Indent(20.0f);

                        for (size_t fi = 0; fi < dll.funcs.size(); fi++) {
                            auto& func = dll.funcs[fi];
                            ImGui::PushID((int)fi);

                            bool funcIsMatch = data->matchedFuncIdxs[funcMatchKey].count(fi) > 0;

                            if (hideOthers && !funcIsMatch) {
                                ImGui::PopID();
                                continue;
                            }

                            NavigationItem funcItem;
                            funcItem.type = ItemType::ImportFunc;
                            funcItem.moduleIdx = 0;
                            funcItem.dllIdx = di;
                            funcItem.funcIdx = fi;
                            funcItem.address = func.iatAddr;
                            bool funcSelected = (data->selectedItem == funcItem);

                            char funcLabel[256];
                            sprintf(funcLabel, "  %s [%s]", func.name.c_str(), fmtAddr(func.iatAddr).c_str());

                            if (funcSelected) {
                                ImVec2 p = ImGui::GetCursorScreenPos();
                                ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                                ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                                    ImGui::ColorConvertFloat4ToU32(listboxFocused ? Colors::SelectionBg : Colors::SelectionBgDim));
                            }

                            if (funcIsMatch && hasActiveFilter) {
                                ImVec2 p = ImGui::GetCursorScreenPos();
                                ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                                ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                                    ImGui::ColorConvertFloat4ToU32(Colors::HighlightBg));
                            }

                            if (funcSelected && data->needsScroll) {
                                ImGui::SetScrollHereY(0.3f);
                                data->needsScroll = false;
                            }

                            ImVec4 funcColor = Colors::White;
                            if (funcIsMatch && hasActiveFilter) {
                                funcColor = Colors::HighlightText;
                            }

                            ImGui::PushStyleColor(ImGuiCol_Text, funcColor);

                            if (ImGui::Selectable(funcLabel, funcSelected, ImGuiSelectableFlags_AllowDoubleClick)) {
                                data->selectedItem = funcItem;
                                if (g_ctx.setFocusPanel) {
                                    g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                                }

                                if (ImGui::IsMouseDoubleClicked(0)) {
                                    GoToAddress(inst, func.iatAddr, dop);
                                }
                            }

                            ImGui::PopStyleColor();

                            if (ImGui::IsItemHovered()) {
                                ImGui::BeginTooltip();
                                ImGui::Text("Name:"); ImGui::SameLine();
                                ImGui::TextColored(Colors::Orange, "%s", func.name.c_str());
                                ImGui::Text("IAT:"); ImGui::SameLine();
                                ImGui::TextColored(Colors::Blue, "%s", fmtAddr(func.iatAddr).c_str());
                                ImGui::EndTooltip();
                            }

                            ImGui::PopID();
                        }

                        ImGui::Unindent(20.0f);
                    }

                    ImGui::PopID();
                }

                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            // === EXPORTS TAB ===
            if (!data->fileExports.empty() && ImGui::BeginTabItem("Exports###file_exp_tab")) {
                ImGui::BeginChild("###file_exports_child", ImVec2(0, 0), true);

                if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
                    if (g_ctx.setFocusPanel) {
                        g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                    }
                }

                for (size_t ei = 0; ei < data->fileExports.size(); ei++) {
                    auto& exp = data->fileExports[ei];
                    ImGui::PushID((int)ei);

                    bool expIsMatch = data->matchedFileExportIdxs.count(ei) > 0;

                    if (hideOthers && !expIsMatch) {
                        ImGui::PopID();
                        continue;
                    }

                    NavigationItem expItem;
                    expItem.type = ItemType::Export;
                    expItem.moduleIdx = 0;
                    expItem.funcIdx = ei;
                    expItem.address = exp.va;
                    bool expSelected = (data->selectedItem == expItem);

                    char expLabel[256];
                    sprintf(expLabel, "[%u] %s [%s]%s",
                        exp.ordinal, exp.name.c_str(),
                        exp.va ? fmtAddr(exp.va).c_str() : "-",
                        exp.isForwarded ? (" -> " + exp.forwarder).c_str() : "");

                    if (expSelected) {
                        ImVec2 p = ImGui::GetCursorScreenPos();
                        ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                        ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                            ImGui::ColorConvertFloat4ToU32(listboxFocused ? Colors::SelectionBg : Colors::SelectionBgDim));
                    }

                    if (expIsMatch && hasActiveFilter) {
                        ImVec2 p = ImGui::GetCursorScreenPos();
                        ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing());
                        ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                            ImGui::ColorConvertFloat4ToU32(Colors::HighlightBg));
                    }

                    if (expSelected && data->needsScroll) {
                        ImGui::SetScrollHereY(0.3f);
                        data->needsScroll = false;
                    }

                    ImVec4 expColor = Colors::Green;
                    if (expIsMatch && hasActiveFilter) {
                        expColor = Colors::HighlightText;
                    }

                    ImGui::PushStyleColor(ImGuiCol_Text, expColor);

                    if (ImGui::Selectable(expLabel, expSelected, ImGuiSelectableFlags_AllowDoubleClick)) {
                        data->selectedItem = expItem;
                        if (g_ctx.setFocusPanel) {
                            g_ctx.setFocusPanel(FocusPanel::IMPORTS, inst);
                        }

                        if (ImGui::IsMouseDoubleClicked(0)) {
                            GoToAddress(inst, exp.va, dop);
                        }
                    }

                    ImGui::PopStyleColor();

                    ImGui::PopID();
                }

                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }
    }

} // namespace ImportParser