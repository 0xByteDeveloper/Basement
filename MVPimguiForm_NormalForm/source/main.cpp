#include "stdafx.h"
#ifdef MVP_NORMAL_FORM
#include "ui_form.h"
#include "ui_systemtab.h"
#endif
#include <windowsx.h>
#include <commdlg.h>
#include <d3d11.h>
#include <chrono>
#include <thread>
#include <atomic>
#include <mutex>
#include <regex>
#include <cmath>
#include <tlhelp32.h>
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")

#include "ImGui/imgui_impl_dx11.h"
#include "ImGui/imgui_impl_win32.h"
#include "globals.h"
#include "GUI_Skills.h"
#include "InstanceManager.h"
#include "GUI_Manager.h"
#include "Theme.h"
#include "Fonts.h"
#include "imports.h"


// STRING STORAGE

static int g_stringStorageMode = 0;// 0=.hook,1=.text


// INJECTION

static bool g_injDlgOpen = false;
static char g_injAddrBuf[64] = { 0 };
static char g_injCodeBuf[9000] = { 0 };
static int g_injMode = 1;// 0=Smart,1=Hook
static std::string g_injLog;
static ByteInjector g_injector;
static int g_injSmartMode = 0;// 0=Consuming,1=Shift
static bool g_injKeepBoundary = true;
static int g_injTargetMode = 0;
static char g_injManualAddrBuf[64] = { 0 };
static char g_injCaveSizeBuf[32] = "256";


// FREE MEMORY ALLOCATION

static bool g_freeMemDlgOpen = false;
static char g_freeMemSizeBuf[32] = "4096";
static char g_freeMemNameBuf[32] = ".data2";
static int g_freeMemMode = 0;// 0=Section,1=Cave
static u64 g_lastAllocatedAddr = 0;
static u64 g_lastAllocatedSize = 0;


// NEW INSTANCE DIALOG

static bool g_newInstanceDlgOpen = false;
static int g_newInstanceType = 0; // 0=File,1=Process
static char g_newInstancePidBuf[32] = { 0 };


// SAVE INSTANCE SELECT

static bool g_saveSelectDlgOpen = false;


// INSTANCE MANAGER DIALOGS

static bool g_instanceManagerDlgOpen = false;
static bool g_addTabsDlgOpen = false;
static int g_instanceManagerSelected = -1;


// HEXDUMP AUTO ROW

static bool g_hexAutoRowBytes = true;


// D3D

static ID3D11Device* g_dev = nullptr;
static ID3D11DeviceContext* g_ctx = nullptr;
static IDXGISwapChain* g_swap = nullptr;
static ID3D11RenderTargetView* g_rtv = nullptr;
static HWND g_hwnd = nullptr;
static int g_w = 1600, g_h = 950;


// COLUMN ORDER

enum class DisasmColumn { Address = 0, Bytes, Jump, Opcode, Comments, COUNT };
struct ColumnConfig { DisasmColumn type; float width; bool visible; const char* name; };
static std::vector<ColumnConfig> g_columnOrder = {
{DisasmColumn::Address,180,true,"Address"},
{DisasmColumn::Bytes,180,true,"Bytes"},
{DisasmColumn::Jump,80,true,"Jump"},
{DisasmColumn::Opcode,320,true,"Opcode"},
{DisasmColumn::Comments,250,true,"Comments"}
};
static int g_draggingColumnIdx = -1, g_dropTargetColumnIdx = -1, g_resizingColumn = -1;
static float g_resizeStartX = 0, g_resizeStartWidth = 0;
static constexpr float MIN_COL_WIDTH[] = { 80,100,40,150,100 };


// HEXDUMP VIEW TYPE

enum class HexViewType {
    ByteHex, ByteDec, Word2Hex, Word2Dec, Word4Hex, Word4Dec, Word8Hex, Word8Dec, Float, Double
};
static HexViewType g_hexViewType = HexViewType::ByteHex;

static const char* GetHexViewName(HexViewType t) {
    switch (t) {
    case HexViewType::ByteHex: return "Byte Hex";
    case HexViewType::ByteDec: return "Byte Dec";
    case HexViewType::Word2Hex: return "2B Hex";
    case HexViewType::Word2Dec: return "2B Dec";
    case HexViewType::Word4Hex: return "4B Hex";
    case HexViewType::Word4Dec: return "4B Dec";
    case HexViewType::Word8Hex: return "8B Hex";
    case HexViewType::Word8Dec: return "8B Dec";
    case HexViewType::Float: return "Float";
    case HexViewType::Double: return "Double";
    default: return "Byte Hex";
    }
}

static int GetHexViewSize(HexViewType t) {
    switch (t) {
    case HexViewType::ByteHex: case HexViewType::ByteDec: return 1;
    case HexViewType::Word2Hex: case HexViewType::Word2Dec: return 2;
    case HexViewType::Word4Hex: case HexViewType::Word4Dec: case HexViewType::Float: return 4;
    case HexViewType::Word8Hex: case HexViewType::Word8Dec: case HexViewType::Double: return 8;
    default: return 1;
    }
}


// DISPLAY

static u64 g_displayBase = 0;
static bool g_useCustomBase = false, g_showHexPrefix = false, g_showModuleNames = false;
static int g_hexBytesPerRow = 16;

// Register sets
static const std::set<std::string> g_regs32 = { "eax","ebx","ecx","edx","esi","edi","ebp","esp","eip" };
static const std::set<std::string> g_regs64 = { "rax","rbx","rcx","rdx","rsi","rdi","rbp","rsp","rip","r8","r9","r10","r11","r12","r13","r14","r15" };
static const std::set<std::string> g_regsSeg = { "cs","ds","es","fs","gs","ss" };
static const std::set<std::string> g_regsXmm = { "xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","xmm8","xmm9","xmm10","xmm11","xmm12","xmm13","xmm14","xmm15" };
static const std::set<std::string> g_regs8 = { "al","ah","bl","bh","cl","ch","dl","dh" };
static const std::set<std::string> g_regs16 = { "ax","bx","cx","dx","si","di","bp","sp" };


// STATE - Per-instance olacak olanlar için InstanceInfo kullanılacak

static int g_disVisibleLines = 40, g_disPreBufferLines = 100;
static int g_hexScrollMode = 0;

// HexDump selection state (per-instance olabilir ama şimdilik global)
static u64 g_hexAnchor = 0, g_hexCursor = 0;
static bool g_hexHasSelection = false, g_hexDragging = false, g_hexEditAscii = false;
static bool g_hexSelectionFromAscii = false;
static bool g_hexHighNibble = true;

// Dialogs
static bool g_gotoOpen = false, g_editOpen = false, g_copyOpen = false, g_searchOpen = false, g_refsPopupOpen = false;
static bool g_displaySettingsOpen = false, g_columnSettingsOpen = false;
static char g_gotoBuf[256] = { 0 }, g_editBuf[128] = { 0 }, g_copyFromBuf[32] = { 0 }, g_copyToBuf[32] = { 0 };
static u64 g_editAddr = 0, g_copyFrom = 0, g_copyTo = 0, g_refsPopupAddr = 0;
static bool g_gotoSelectAddress = true, g_gotoBothPanels = false;
static bool g_copyAddr = true, g_copyBytes = true, g_copyOpcode = true, g_copyComment = true;


// =============================================================================
// ENHANCED FOCUS SYSTEM
// =============================================================================

enum FocusedPanel {
    FOCUS_NONE,
    FOCUS_DISASM,
    FOCUS_HEXDUMP,
    FOCUS_IMPORTS,      // Imports listbox focused
    FOCUS_IMPORTS_SEARCH, // Imports search textbox focused
    FOCUS_LOG,
    FOCUS_HWBP,
    FOCUS_NAVHIST,
    FOCUS_NAVSEARCH,
    FOCUS_SECTIONS,
    FOCUS_STRINGS
};
static FocusedPanel g_focusedPanel = FOCUS_NONE;

// Focus system helper - hangi instance'ın hangi paneli focused
static std::string g_focusedInstanceId;

// Focus transfer request (imports'tan disasm'a geçiş için)
static bool g_requestFocusToDisasm = false;
static std::string g_requestFocusInstanceId;


// Focus Helper Functions

static bool IsPanelFocused(FocusedPanel panel, InstanceInfo* inst = nullptr) {
    if (g_focusedPanel != panel) return false;
    if (inst && !g_focusedInstanceId.empty() && g_focusedInstanceId != inst->id) return false;
    return true;
}

static void SetPanelFocus(FocusedPanel panel, InstanceInfo* inst = nullptr) {
    g_focusedPanel = panel;
    if (inst) {
        g_focusedInstanceId = inst->id;
        InstMgr.SetActiveInstance(inst->id);
    }
}

static void RequestFocusTransfer(FocusedPanel targetPanel, const std::string& instanceId = "") {
    if (targetPanel == FOCUS_DISASM) {
        g_requestFocusToDisasm = true;
        g_requestFocusInstanceId = instanceId;
    }
}

static void ProcessFocusRequests() {
    if (g_requestFocusToDisasm) {
        g_focusedPanel = FOCUS_DISASM;
        if (!g_requestFocusInstanceId.empty()) {
            g_focusedInstanceId = g_requestFocusInstanceId;
            InstMgr.SetActiveInstance(g_requestFocusInstanceId);
        }
        g_requestFocusToDisasm = false;
        g_requestFocusInstanceId.clear();
    }
}

// Check if current panel should handle keyboard input
static bool ShouldHandleKeyboard(FocusedPanel panel, InstanceInfo* inst = nullptr) {
    // Dialog açıksa hiçbir panel keyboard almasın
    // (Global shortcuts HandleGlobalShortcuts'da ayrı işleniyor)
    if (g_focusedPanel != panel) return false;
    if (inst && !g_focusedInstanceId.empty() && g_focusedInstanceId != inst->id) return false;
    return true;
}


// Key repeat
static std::chrono::steady_clock::time_point g_keyDownTime, g_scrollHoldTime;
static ImGuiKey g_lastKey = ImGuiKey_None;
static bool g_keyRepeating = false, g_scrollHolding = false;
static int g_scrollHoldDir = 0;
static const int KEY_REPEAT_DELAY_MS = 400, KEY_REPEAT_RATE_MS = 30, SCROLL_HOLD_DELAY_MS = 300, SCROLL_HOLD_RATE_MS = 50;

// HWBP,Nav,Edit history - artık instanceId içerecek
struct HWBPEntry { u64 addr = 0; int type = 0, size = 1; bool enabled = false; std::string instanceId; };
struct NavEntry { u64 addr; std::string label; FocusedPanel source; std::string instanceId; };
struct EditHistoryEntry { u64 startAddr, endAddr; std::string label; std::vector<u8> oldBytes, newBytes; std::string instanceId; };

// NAV SEARCH
struct SearchResult { u64 srcAddr; std::string instruction; std::string type; std::string instanceId; };
static std::vector<SearchResult> g_navSearchResults;
static char g_navSearchBuf[256] = { 0 };
static std::set<int> g_navSearchSelected;
static int g_navSearchLastClicked = -1;

static std::vector<HWBPEntry> g_hwbps;
static std::vector<NavEntry> g_navHistoryDisasm, g_navHistoryHex;
static int g_navIndexDisasm = -1, g_navIndexHex = -1, g_navHistoryTab = 0;
static std::vector<EditHistoryEntry> g_editHistory;
static std::vector<RefInfo> g_refsPopupList;
static std::atomic<bool> g_refBuilding{ false };
static std::atomic<int> g_refProg{ 0 };
static std::string g_refBuildingInstanceId;
static std::vector<std::string> g_log;
static std::mutex g_logMtx;
static std::vector<std::pair<std::string, u64>> g_searchRes;

// Per-instance caches - bunlar InstanceInfo'ya taşınabilir
static std::unordered_map<u64, std::string> g_stringCache;

// Branch lines for disasm
struct BranchLine { int srcInstrIdx, dstInstrIdx; u64 srcAddr, dstAddr; int lane; ImU32 color; bool isCall, isConditional, isForward, isSelected; };
static std::vector<BranchLine> g_branchLines;
static int g_maxBranchLane = 0;
static std::unordered_map<u64, float> g_instrYPositions;

// Pre-buffer for disasm (per-instance olabilir)
static std::vector<DisLine> g_disLines, g_disPreBuffer;
static u64 g_disPreBufferStart = 0, g_disPreBufferEnd = 0;
static bool g_disPreBufferValid = false;
static std::string g_disPreBufferInstanceId;
// v9 (disasm lag): the last (instance, target) pair a pre-buffer build ran
// for - the same target must never trigger the alignment scan again
static bool g_disPreBufferBuilt = false;
static u64 g_disPreBufferBuiltForTgt = 0;

// Multi-selection in disasm
static std::set<u64> g_selectedAddrs;

// HexDump edit dialog
static bool g_hexEditDlgOpen = false;
static u64 g_hexEditDlgAddr = 0;
static char g_hexEditDlgBuf[256] = { 0 };
static HexViewType g_hexEditDlgType = HexViewType::ByteHex;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

// CONFIG
static const char* CONFIG_FILE = "Config.cfg";


// FORWARD DECLARATIONS

static void Log(const char* fmt, ...);
static std::wstring OpenFileDlg();
static std::wstring SaveFileDlg();
static void DoOpen();
static void RenderSectionsForInstance(InstanceInfo* inst);
static void RenderDisasmForInstance(InstanceInfo* inst);
static void RenderHexDumpForInstance(InstanceInfo* inst);
static void RenderLogTab();
static void RenderNavDisasmForInstance(InstanceInfo* inst);
static void RenderNavHexForInstance(InstanceInfo* inst);
static void RenderNavEditsForInstance(InstanceInfo* inst);
static void RenderNavSearchForInstance(InstanceInfo* inst);
static void RenderHWBPForInstance(InstanceInfo* inst);
static void RenderStringsForInstance(InstanceInfo* inst);

// WORK THAT MUST NOT RUN WHILE AN IMGUI FRAME IS OPEN
// Creating or removing an instance creates/removes tabs and invalidates the
// InstanceInfo* pointers the tab renderers of THIS frame are still holding
// (opening a file from a button inside a tab, or from Ctrl+O, ran the modal
// file dialog and then created the tabs in the middle of a half-drawn frame).
// That is what crashed the app right after "select a file, then drag Imports
// next to Disasm". Queue such work here; the main loop runs it after
// ImGui::Render(), i.e. between two frames.
static std::vector<std::function<void()>> g_afterFrame;
static void RunAfterFrame(std::function<void()> f) { g_afterFrame.push_back(std::move(f)); }


// HELPERS

static void Log(const char* fmt, ...) {
    char buf[512];
    va_list a;
    va_start(a, fmt);
    vsnprintf(buf, sizeof(buf), fmt, a);
    va_end(a);
    std::lock_guard<std::mutex> lk(g_logMtx);
    g_log.push_back(buf);
    if (g_log.size() > 500) g_log.erase(g_log.begin());
}

static bool IsAnyDialogOpen() {
    return g_gotoOpen || g_editOpen || g_copyOpen || g_searchOpen || g_refsPopupOpen ||
        g_displaySettingsOpen || IsFontSettingsOpen() || g_columnSettingsOpen ||
        g_hexEditDlgOpen || g_injDlgOpen || g_freeMemDlgOpen || g_newInstanceDlgOpen ||
        g_saveSelectDlgOpen || g_instanceManagerDlgOpen || g_addTabsDlgOpen;
}

static void GetHexSelection(u64& start, u64& end) {
    if (g_hexAnchor <= g_hexCursor) { start = g_hexAnchor; end = g_hexCursor; }
    else { start = g_hexCursor; end = g_hexAnchor; }
}


// SLOT HELPER

static int GetSlotForInstance(const std::string& instanceId) {
    auto ids = InstMgr.GetInstanceIds();
    for (int i = 0; i < (int)ids.size(); i++) {
        if (ids[i] == instanceId) return i + 1;
    }
    return 0;
}


// ADDRESS FORMATTING

static u64 GetDisplayBase(InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    if (!inst || !inst->loaded) return g_useCustomBase ? g_displayBase : 0;
    return g_useCustomBase ? g_displayBase : inst->mem.base;
}

static std::string FormatDisplayAddress(u64 addr, bool is64, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    u64 db = GetDisplayBase(inst);
    u64 da = (g_useCustomBase && inst && inst->loaded && addr >= inst->mem.base) ?
        (addr - inst->mem.base) + g_displayBase : addr;
    char buf[20];
    sprintf(buf, is64 ? "%016llX" : "%08llX", da);
    return buf;
}

static std::string FormatModuleOffset(u64 off) {
    char buf[32];
    sprintf(buf, g_showHexPrefix ? "0x%llX" : "%llX", off);
    return buf;
}

static std::string FormatAddressForGoto(u64 addr, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    if (!inst || !inst->loaded) {
        char buf[32];
        sprintf(buf, g_showHexPrefix ? "0x%llX" : "%llX", addr);
        return buf;
    }
    if (g_showModuleNames && addr >= inst->mem.base && addr < inst->mem.base + inst->mem.data.size()) {
        char buf[256];
        sprintf(buf, "%s+%s", inst->shortName.c_str(), FormatModuleOffset(addr - inst->mem.base).c_str());
        return buf;
    }
    char buf[32];
    sprintf(buf, g_showHexPrefix ? "0x%llX" : "%llX", addr);
    return buf;
}


// TOKEN PARSING

static bool IsRegister(const std::string& s) {
    std::string l = s;
    for (auto& c : l) c = tolower(c);
    return g_regs32.count(l) || g_regs64.count(l) || g_regsSeg.count(l) ||
        g_regsXmm.count(l) || g_regs8.count(l) || g_regs16.count(l);
}

static bool IsHexNumber(const std::string& s) {
    if (s.empty()) return false;
    size_t st = 0;
    if (s[0] == '-') st = 1;
    if (s.size() > st + 2 && s[st] == '0' && (s[st + 1] == 'x' || s[st + 1] == 'X')) {
        for (size_t i = st + 2; i < s.size(); i++)
            if (!isxdigit(s[i])) return false;
        return s.size() > st + 2;
    }
    if (s.back() == 'h' || s.back() == 'H') {
        for (size_t i = st; i < s.size() - 1; i++)
            if (!isxdigit(s[i])) return false;
        return true;
    }
    for (size_t i = st; i < s.size(); i++)
        if (!isxdigit(s[i])) return false;
    return !s.empty() && st < s.size();
}

static bool IsModuleOffset(const std::string& s) {
    size_t dp = s.find('.');
    if (dp == std::string::npos) return false;
    std::string ad = s.substr(dp);
    for (auto& c : ad) c = tolower(c);
    if (ad.find(".dll") != 0 && ad.find(".exe") != 0 && ad.find(".sys") != 0) return false;
    size_t pp = s.find('+');
    if (pp == std::string::npos) return true;
    std::string op = s.substr(pp + 1);
    if (op.empty()) return false;
    if (op.size() >= 2 && op[0] == '0' && (op[1] == 'x' || op[1] == 'X')) return true;
    for (char c : op) if (!isxdigit(c)) return false;
    return !op.empty();
}

struct OperandToken { std::string text; ImU32 color; };

static std::vector<OperandToken> ParseOperandTokens(const std::string& op, bool modNames) {
    std::vector<OperandToken> toks;
    if (op.empty()) return toks;
    std::string cur;

    auto endsWithExt = [](const std::string& s) {
        if (s.size() < 4) return false;
        std::string l = s;
        for (auto& c : l) c = tolower(c);
        std::string sf = l.substr(l.size() - 4);
        return sf == ".exe" || sf == ".dll" || sf == ".sys";
    };

    auto flush = [&]() {
        if (cur.empty()) return;
        OperandToken t;
        t.text = cur;
        std::string l = cur;
        for (auto& c : l) c = tolower(c);
        if (modNames && IsModuleOffset(cur)) t.color = g_colors.Green;
        else if (IsRegister(cur)) t.color = g_colors.Red;
        else if (IsHexNumber(cur)) t.color = g_colors.Blue;
        else if (l == "ptr" || l == "dword" || l == "qword" || l == "word" || l == "byte" ||
            l == "fword" || l == "tbyte" || l == "oword" || l == "xmmword") t.color = g_colors.White;
        else t.color = g_colors.White;
        toks.push_back(t);
        cur.clear();
    };

    for (size_t i = 0; i < op.size(); i++) {
        char c = op[i];
        if (c == '[' || c == ']' || c == ',' || c == ':' || c == '*') {
            flush();
            toks.push_back({ std::string(1,c),g_colors.White });
        }
        else if (c == ' ' || c == '\t') {
            flush();
            toks.push_back({ std::string(1,c),g_colors.White });
        }
        else if (c == '+' || c == '-') {
            if (modNames && !cur.empty() && endsWithExt(cur)) cur += c;
            else { flush(); toks.push_back({ std::string(1,c),g_colors.White }); }
        }
        else cur += c;
    }
    flush();
    return toks;
}


// SYMBOL RESOLUTION

struct SymbolResult { std::string name; u64 baseAddr, offset; bool found, isExact; };

static SymbolResult FindSymbolAtAddress(u64 addr, InstanceInfo* inst = nullptr) {
    SymbolResult r = { "",0,0,false,false };
    if (!inst) inst = InstMgr.GetActiveInstance();
    if (!inst || !inst->loaded) return r;

    std::string es = inst->syms.Resolve(addr);
    if (!es.empty()) {
        r.name = es;
        r.baseAddr = addr;
        r.found = r.isExact = true;
        return r;
    }

    u64 ba = 0;
    std::string bn;
    int ps = inst->pe.is64 ? 8 : 4;
    for (auto& p : inst->syms.addr2name) {
        if (p.first <= addr && addr - p.first < (u64)ps && p.first > ba) {
            ba = p.first;
            bn = p.second;
        }
    }
    if (!bn.empty()) {
        r.name = bn;
        r.baseAddr = ba;
        r.offset = addr - ba;
        r.found = true;
        r.isExact = (r.offset == 0);
    }
    return r;
}

static std::string FormatAddressWithModule(u64 addr, bool showMod, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    if (!inst || !inst->loaded) return FormatDisplayAddress(addr, false, inst);

    char buf[256];
    if (!showMod) return FormatDisplayAddress(addr, inst->pe.is64, inst);

    SymbolResult sym = FindSymbolAtAddress(addr, inst);
    if (sym.found) {
        if (sym.isExact) return sym.name;
        sprintf(buf, "%s+%s", sym.name.c_str(), FormatModuleOffset(sym.offset).c_str());
        return buf;
    }
    if (addr >= inst->mem.base && addr < inst->mem.base + inst->mem.data.size()) {
        sprintf(buf, "%s+%s", inst->shortName.c_str(), FormatModuleOffset(addr - inst->mem.base).c_str());
        return buf;
    }
    sprintf(buf, g_showHexPrefix ? "0x%llX" : "%llX", addr);
    return buf;
}

static std::string FormatOperandWithModule(const std::string& orig, u64 tgt, u64 memTgt, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    if (!g_showModuleNames || !inst || !inst->loaded) return orig;
    u64 addr = tgt ? tgt : memTgt;
    if (addr < 0x1000) return orig;
    std::regex hr("0x([0-9a-fA-F]{4,})|([0-9a-fA-F]{4,})h");
    std::smatch m;
    if (std::regex_search(orig, m, hr)) {
        std::string fh = m[0].str();
        u64 fv = 0;
        if (fh.substr(0, 2) == "0x" || fh.substr(0, 2) == "0X")
            fv = strtoull(fh.c_str() + 2, nullptr, 16);
        else
            fv = strtoull(fh.substr(0, fh.length() - 1).c_str(), nullptr, 16);
        if (fv == addr)
            return orig.substr(0, m.position()) + FormatAddressWithModule(addr, true, inst) + orig.substr(m.position() + m.length());
    }
    return orig;
}


// NAVIGATION - Instance-aware

static void NavPushDisasm(u64 addr, const char* lbl = nullptr, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    std::string instId = inst ? inst->id : "";

    if (g_navIndexDisasm >= 0 && g_navIndexDisasm < (int)g_navHistoryDisasm.size() - 1)
        g_navHistoryDisasm.erase(g_navHistoryDisasm.begin() + g_navIndexDisasm + 1, g_navHistoryDisasm.end());
    if (!g_navHistoryDisasm.empty() && g_navHistoryDisasm.back().addr == addr && g_navHistoryDisasm.back().instanceId == instId)
        return;

    NavEntry e;
    e.addr = addr;
    e.source = FOCUS_DISASM;
    e.instanceId = instId;
    if (lbl) e.label = lbl;
    else {
        char b[32];
        sprintf(b, g_showHexPrefix ? "0x%llX" : "%llX", addr);
        e.label = b;
    }

    g_navHistoryDisasm.push_back(e);
    g_navIndexDisasm = (int)g_navHistoryDisasm.size() - 1;
    if (g_navHistoryDisasm.size() > 100) {
        g_navHistoryDisasm.erase(g_navHistoryDisasm.begin());
        g_navIndexDisasm--;
    }
}

static void NavPushHex(u64 addr, const char* lbl = nullptr, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    std::string instId = inst ? inst->id : "";

    if (g_navIndexHex >= 0 && g_navIndexHex < (int)g_navHistoryHex.size() - 1)
        g_navHistoryHex.erase(g_navHistoryHex.begin() + g_navIndexHex + 1, g_navHistoryHex.end());
    if (!g_navHistoryHex.empty() && g_navHistoryHex.back().addr == addr && g_navHistoryHex.back().instanceId == instId)
        return;

    NavEntry e;
    e.addr = addr;
    e.source = FOCUS_HEXDUMP;
    e.instanceId = instId;
    if (lbl) e.label = lbl;
    else {
        char b[32];
        sprintf(b, g_showHexPrefix ? "0x%llX" : "%llX", addr);
        e.label = b;
    }

    g_navHistoryHex.push_back(e);
    g_navIndexHex = (int)g_navHistoryHex.size() - 1;
    if (g_navHistoryHex.size() > 100) {
        g_navHistoryHex.erase(g_navHistoryHex.begin());
        g_navIndexHex--;
    }
}

static void RecordEditHistory(u64 addr, const std::vector<u8>& ob, const std::vector<u8>& nb, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();

    EditHistoryEntry e;
    e.startAddr = addr;
    e.endAddr = addr + nb.size() - 1;
    e.oldBytes = ob;
    e.newBytes = nb;
    e.instanceId = inst ? inst->id : "";

    char buf[64];
    if (nb.size() == 1) sprintf(buf, g_showHexPrefix ? "0x%llX: %02X->%02X" : "%llX: %02X->%02X", addr, ob[0], nb[0]);
    else sprintf(buf, g_showHexPrefix ? "0x%llX-0x%llX (%zu B)" : "%llX-%llX (%zu B)", e.startAddr, e.endAddr, nb.size());
    e.label = buf;

    g_editHistory.push_back(e);
    if (g_editHistory.size() > 200) g_editHistory.erase(g_editHistory.begin());
}

static bool NavBackDisasm() {
    if (g_navIndexDisasm > 0) {
        g_navIndexDisasm--;
        auto& e = g_navHistoryDisasm[g_navIndexDisasm];
        InstanceInfo* inst = InstMgr.GetInstance(e.instanceId);
        if (inst) {
            inst->viewAddr = e.addr;
            if (g_gotoSelectAddress) inst->selAddr = e.addr;
            InstMgr.SetActiveInstance(e.instanceId);
            int slot = GetSlotForInstance(e.instanceId);
            if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
        }
        g_disPreBufferValid = false;
        return true;
    }
    return false;
}

static bool NavForwardDisasm() {
    if (g_navIndexDisasm < (int)g_navHistoryDisasm.size() - 1) {
        g_navIndexDisasm++;
        auto& e = g_navHistoryDisasm[g_navIndexDisasm];
        InstanceInfo* inst = InstMgr.GetInstance(e.instanceId);
        if (inst) {
            inst->viewAddr = e.addr;
            if (g_gotoSelectAddress) inst->selAddr = e.addr;
            InstMgr.SetActiveInstance(e.instanceId);
            int slot = GetSlotForInstance(e.instanceId);
            if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
        }
        g_disPreBufferValid = false;
        return true;
    }
    return false;
}

static bool NavBackHex() {
    if (g_navIndexHex > 0) {
        g_navIndexHex--;
        auto& e = g_navHistoryHex[g_navIndexHex];
        InstanceInfo* inst = InstMgr.GetInstance(e.instanceId);
        if (inst) {
            inst->hexAddr = e.addr;
            InstMgr.SetActiveInstance(e.instanceId);
            int slot = GetSlotForInstance(e.instanceId);
            if (slot > 0) GUI.SwitchToTab("hexdump_" + std::to_string(slot));
        }
        return true;
    }
    return false;
}

static bool NavForwardHex() {
    if (g_navIndexHex < (int)g_navHistoryHex.size() - 1) {
        g_navIndexHex++;
        auto& e = g_navHistoryHex[g_navIndexHex];
        InstanceInfo* inst = InstMgr.GetInstance(e.instanceId);
        if (inst) {
            inst->hexAddr = e.addr;
            InstMgr.SetActiveInstance(e.instanceId);
            int slot = GetSlotForInstance(e.instanceId);
            if (slot > 0) GUI.SwitchToTab("hexdump_" + std::to_string(slot));
        }
        return true;
    }
    return false;
}

static void NavGoto(u64 addr, const char* lbl = nullptr, bool upD = true, bool upH = true, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    if (!inst) return;

    if (upD) {
        NavPushDisasm(addr, lbl, inst);
        inst->viewAddr = addr;
        if (g_gotoSelectAddress) inst->selAddr = addr;
        g_disPreBufferValid = false;
    }
    if (upH) {
        NavPushHex(addr, lbl, inst);
        inst->hexAddr = addr;
    }
}

static void NavGotoWithSwitch(u64 addr, const char* lbl = nullptr, bool upD = true, bool upH = true, InstanceInfo* inst = nullptr) {
    NavGoto(addr, lbl, upD, upH, inst);
    if (upD && inst) {
        int slot = GetSlotForInstance(inst->id);
        if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
    }
}

static void NavGotoWithSource(u64 srcAddr, u64 dstAddr, const char* lbl, bool upD, bool upH, InstanceInfo* inst = nullptr) {
    if (!inst) inst = InstMgr.GetActiveInstance();
    if (upD && srcAddr != dstAddr && inst) {
        char srcLbl[64];
        sprintf(srcLbl, "from %s%llX", g_showHexPrefix ? "0x" : "", srcAddr);
        if (g_navHistoryDisasm.empty() || g_navHistoryDisasm.back().addr != srcAddr) {
            NavEntry e;
            e.addr = srcAddr;
            e.source = FOCUS_DISASM;
            e.label = srcLbl;
            e.instanceId = inst->id;
            g_navHistoryDisasm.push_back(e);
            g_navIndexDisasm = (int)g_navHistoryDisasm.size() - 1;
        }
    }
    NavGoto(dstAddr, lbl, upD, upH, inst);
    if (upD && inst) {
        int slot = GetSlotForInstance(inst->id);
        if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
    }
}

static void NavClearAll() {
    g_navHistoryDisasm.clear();
    g_navIndexDisasm = -1;
    g_navHistoryHex.clear();
    g_navIndexHex = -1;
    g_editHistory.clear();
}


// DISASM PRE-BUFFER

static void BuildDisasmPreBuffer(InstanceInfo* inst, u64 tgt, bool force = false) {
    if (!inst || !inst->loaded) return;

    // v9 FIX (disasm eats a whole core at some addresses): in data regions
    // (an import's IAT entry, for example) NO start offset of the backward
    // alignment scan produces an instruction boundary exactly at the target,
    // so the buffer never became valid and the full scan re-ran EVERY FRAME
    // (measured at the PyRun_StringFlags IAT: ~1.4 s per frame, ~70 ms per
    // scroll step). Remember the last build: the same target is served from
    // the existing buffer, never rescanned. A memo hit on an invalidated
    // buffer (jump away and back) is ignored so the rebuild still happens.
    if (g_disPreBufferBuilt && g_disPreBufferInstanceId == inst->id &&
        g_disPreBufferBuiltForTgt == tgt && (g_disPreBufferValid || !inst->mem.InRange(tgt)))
        return;
    g_disPreBufferBuilt = true;
    g_disPreBufferBuiltForTgt = tgt;

    // Check if prebuffer is still valid for this instance
    if (!force && g_disPreBufferValid && g_disPreBufferInstanceId == inst->id && !g_disPreBuffer.empty()) {
        int ti = -1;
        for (size_t i = 0; i < g_disPreBuffer.size(); i++)
            if (g_disPreBuffer[i].addr == tgt) { ti = (int)i; break; }
        if (ti >= 30) return;
    }

    u64 ss = (tgt > 300) ? tgt - 300 : 0;
    std::vector<DisLine> br;
    u64 bsa = ss;
    int bti = -1;

    // v9: fewer probes (48, not 200) and a right-sized window: enough lines
    // past the target to prove ti >= 50, instead of a flat 3000 bytes. The
    // old scan disassembled up to 600 KB per rebuild; this is ~50 KB.
    u64 wend = tgt + 50 * 15;
    for (u64 ts = ss; ts < tgt && ts < ss + 48; ts++) {
        auto ls = inst->dis.DisasmRange(inst->mem, ts, wend);
        int ti = -1;
        for (size_t i = 0; i < ls.size(); i++) {
            if (ls[i].addr == tgt) { ti = (int)i; break; }
            if (ls[i].addr > tgt) break;
        }
        if (ti >= 50) {
            br = ls;
            bsa = ts;
            bti = ti;
            break;
        }
        if (ti > bti) {
            br = ls;
            bsa = ts;
            bti = ti;
        }
    }

    if (br.empty()) {
        // v9: no instruction boundary reaches the target (data region or
        // undecodable run). Build FORWARD from the target itself so the
        // buffer is valid and the frame loop stops rebuilding: the view
        // starts at index 0 (no lookback), and scrolling up byte-steps via
        // GetPreviousInstructionAddress exactly like before.
        if (inst->mem.InRange(tgt)) {
            br = inst->dis.DisasmRange(inst->mem, tgt, tgt + (u64)g_disPreBufferLines * 15);
            if (!br.empty()) {
                bsa = tgt;
                bti = 0;
            }
        }
    }

    if (!br.empty()) {
        g_disPreBuffer = br;
        g_disPreBufferStart = bsa;
        g_disPreBufferEnd = br.back().addr + br.back().len;
        g_disPreBufferValid = true;
        g_disPreBufferInstanceId = inst->id;
    }
}

static DisLine MakePlaceholderLine(u64 addr) {
    DisLine l;
    l.addr = addr;
    l.len = 1;
    l.bytes[0] = 0;
    l.mn = "??";
    l.op = "";
    l.isCall = l.isJmp = l.isCond = l.isRet = false;
    l.target = 0;
    l.hasMemTarget = false;
    l.memTarget = 0;
    return l;
}

static std::vector<DisLine> GetDisasmLinesWithPreBuffer(InstanceInfo* inst, u64 va, int lc) {
    if (!inst || !inst->loaded || !inst->mem.InRange(va)) {
        std::vector<DisLine> r;
        for (int i = 0; i < lc; i++) r.push_back(MakePlaceholderLine(va + i));
        return r;
    }

    if (!g_disPreBufferValid || g_disPreBuffer.empty() || g_disPreBufferInstanceId != inst->id)
        BuildDisasmPreBuffer(inst, va);

    // Check if we need to rebuild
    if (g_disPreBufferValid && !g_disPreBuffer.empty() && g_disPreBufferInstanceId == inst->id) {
        int vi = -1;
        for (size_t i = 0; i < g_disPreBuffer.size(); i++)
            if (g_disPreBuffer[i].addr == va) { vi = (int)i; break; }
        if (vi >= 0 && vi < 20)
            BuildDisasmPreBuffer(inst, va, true);
    }

    int vi = -1;
    for (size_t i = 0; i < g_disPreBuffer.size(); i++) {
        if (g_disPreBuffer[i].addr == va) {
            vi = (int)i;
            break;
        }
        if (g_disPreBuffer[i].addr > va) {
            BuildDisasmPreBuffer(inst, va, true);
            for (size_t j = 0; j < g_disPreBuffer.size(); j++)
                if (g_disPreBuffer[j].addr == va) { vi = (int)j; break; }
            break;
        }
    }

    if (vi >= 0) {
        std::vector<DisLine> r;
        for (int i = vi; i < (int)g_disPreBuffer.size() && (int)r.size() < lc; i++)
            r.push_back(g_disPreBuffer[i]);
        if ((int)r.size() < lc && !r.empty()) {
            auto m = inst->dis.DisasmRange(inst->mem, r.back().addr + r.back().len,
                r.back().addr + r.back().len + (lc - (int)r.size()) * 15);
            r.insert(r.end(), m.begin(), m.end());
        }
        return r;
    }

    return inst->dis.DisasmRange(inst->mem, va, va + lc * 15);
}

static u64 GetPreviousInstructionAddress(InstanceInfo* inst, u64 ca) {
    if (ca == 0) return 0xFFFFFFFFFFFFFFFFULL;
    if (!inst || !inst->loaded || !inst->mem.InRange(ca)) return ca - 1;

    if (g_disPreBufferValid && !g_disPreBuffer.empty() && g_disPreBufferInstanceId == inst->id) {
        for (size_t i = 1; i < g_disPreBuffer.size(); i++)
            if (g_disPreBuffer[i].addr == ca)
                return g_disPreBuffer[i - 1].addr;
    }

    BuildDisasmPreBuffer(inst, ca);
    if (g_disPreBufferValid && !g_disPreBuffer.empty() && g_disPreBufferInstanceId == inst->id) {
        for (size_t i = 1; i < g_disPreBuffer.size(); i++)
            if (g_disPreBuffer[i].addr == ca)
                return g_disPreBuffer[i - 1].addr;
    }

    for (int i = 1; i <= 15; i++) {
        if (ca < (u64)i) break;
        auto ls = inst->dis.DisasmRange(inst->mem, ca - i, ca - i + 16);
        if (!ls.empty() && ls[0].addr + ls[0].len == ca)
            return ls[0].addr;
    }
    return ca - 1;
}


// FILE DIALOGS

static std::wstring OpenFileDlg() {
    wchar_t p[MAX_PATH] = { 0 };
    OPENFILENAMEW o = { sizeof(o),g_hwnd,0,L"Executables\0*.exe;*.dll\0All\0*.*\0",0,0,0,p,MAX_PATH,0,0,0,0,OFN_FILEMUSTEXIST };
    return GetOpenFileNameW(&o) ? p : L"";
}

static std::wstring SaveFileDlg() {
    wchar_t p[MAX_PATH] = { 0 };
    OPENFILENAMEW o = { sizeof(o),g_hwnd,0,L"Executables\0*.exe;*.dll\0All\0*.*\0",0,0,0,p,MAX_PATH,0,0,0,0,OFN_OVERWRITEPROMPT };
    return GetSaveFileNameW(&o) ? p : L"";
}


// INPUT

static bool IsKeyPressedManual(ImGuiKey k, bool rep = true) {
    auto now = std::chrono::steady_clock::now();
    if (ImGui::IsKeyPressed(k, false)) {
        g_lastKey = k;
        g_keyDownTime = now;
        g_keyRepeating = false;
        return true;
    }
    if (rep && ImGui::IsKeyDown(k) && g_lastKey == k) {
        auto el = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_keyDownTime).count();
        if (!g_keyRepeating) {
            if (el >= KEY_REPEAT_DELAY_MS) {
                g_keyRepeating = true;
                g_keyDownTime = now;
                return true;
            }
        }
        else {
            if (el >= KEY_REPEAT_RATE_MS) {
                g_keyDownTime = now;
                return true;
            }
        }
    }
    if (!ImGui::IsKeyDown(k) && g_lastKey == k) {
        g_lastKey = ImGuiKey_None;
        g_keyRepeating = false;
    }
    return false;
}

static bool IsValidStringChar(u8 c) {
    return (c >= 32 && c < 127) || c == '\t' || c == '\n' || c == '\r';
}

static std::string TryReadString(const MemImage& m, u64 a, int ml = 64) {
    if (!m.InRange(a)) return "";
    std::string r;
    for (int i = 0; i < ml; i++) {
        if (!m.InRange(a + i)) break;
        u8 c = m.Read8(a + i);
        if (c == 0) break;
        if (!IsValidStringChar(c)) return "";
        r += (char)c;
    }
    return r.length() >= 4 ? r : "";
}

static std::string DetectStringAtAddress(const MemImage& m, u64 a) {
    auto it = g_stringCache.find(a);
    if (it != g_stringCache.end()) return it->second;
    std::string r = TryReadString(m, a);
    g_stringCache[a] = r;
    return r;
}


// PARSE ADDRESS - Instance-aware

struct ParsedAddress { u64 address; bool valid; std::string originalInput; };

static ParsedAddress ParseAddressInput(const std::string& inp, InstanceInfo* inst = nullptr) {
    ParsedAddress r = { 0,false,inp };
    if (!inst) inst = InstMgr.GetActiveInstance();

    std::string s = inp;
    while (!s.empty() && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
    if (s.empty()) return r;

    // 0x prefix
    if (s.size() >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        r.address = strtoull(s.c_str(), nullptr, 16);
        r.valid = true;
        return r;
    }

    // Expression with + or -
    size_t fp = s.find('+'), fm = s.find('-'), fo = std::string::npos;
    if (fp != std::string::npos && fm != std::string::npos) fo = std::min(fp, fm);
    else if (fp != std::string::npos) fo = fp;
    else if (fm != std::string::npos) fo = fm;

    if (fo != std::string::npos && inst && inst->loaded) {
        std::string bp = s.substr(0, fo), op = s.substr(fo);
        while (!bp.empty() && bp.back() == ' ') bp.pop_back();
        u64 ba = 0;
        bool bf = false;

        std::string lb = bp, lf = inst->shortName;
        for (auto& x : lb) x = tolower(x);
        for (auto& x : lf) x = tolower(x);
        if (lb == lf || lb + ".exe" == lf || lb + ".dll" == lf) {
            ba = inst->mem.base;
            bf = true;
        }
        if (!bf) {
            ba = inst->syms.Lookup(bp);
            if (ba) bf = true;
        }

        if (bf) {
            i64 to = 0;
            size_t pos = 0;
            while (pos < op.size()) {
                char o = op[pos];
                if (o != '+' && o != '-') break;
                pos++;
                while (pos < op.size() && op[pos] == ' ') pos++;
                size_t ns = pos;
                bool hx = false;
                if (pos + 1 < op.size() && op[pos] == '0' && (op[pos + 1] == 'x' || op[pos + 1] == 'X')) {
                    hx = true;
                    pos += 2;
                }
                while (pos < op.size() && isxdigit(op[pos])) pos++;
                std::string num = hx ? op.substr(ns, pos - ns) : op.substr(ns, pos - ns);
                while (!num.empty() && isspace(num.back())) num.pop_back();
                if (!num.empty()) {
                    i64 v = (i64)strtoull(num.c_str() + (hx ? 2 : 0), nullptr, 16);
                    if (o == '+') to += v;
                    else to -= v;
                }
                while (pos < op.size() && op[pos] != '+' && op[pos] != '-') pos++;
            }
            r.address = (u64)((i64)ba + to);
            r.valid = true;
            return r;
        }
    }

    // Module name alone
    if (inst && inst->loaded) {
        std::string l = s, lf = inst->shortName;
        for (auto& x : l) x = tolower(x);
        for (auto& x : lf) x = tolower(x);
        if (l == lf || l + ".exe" == lf || l + ".dll" == lf) {
            r.address = inst->mem.base;
            r.valid = true;
            return r;
        }

        // Symbol lookup
        u64 sa = inst->syms.Lookup(s);
        if (sa) {
            r.address = sa;
            r.valid = true;
            return r;
        }

        // DLL name lookup
        {
            std::string l2 = s;
            for (auto& x : l2) x = tolower(x);
            for (auto& d : inst->pe.imps) {
                std::string dl = d.name;
                for (auto& x : dl) x = tolower(x);
                std::string dn = dl;
                if (dn.size() > 4 && dn.substr(dn.size() - 4) == ".dll")
                    dn = dn.substr(0, dn.size() - 4);
                if ((l2 == dl || l2 == dn) && !d.funcs.empty()) {
                    r.address = d.funcs[0].iatAddr;
                    r.valid = true;
                    return r;
                }
            }
        }
    }

    // Plain hex
    bool allHex = true;
    for (char ch : s) if (!isxdigit(ch)) { allHex = false; break; }
    if (allHex && !s.empty()) {
        r.address = strtoull(s.c_str(), nullptr, 16);
        r.valid = true;
        return r;
    }

    // Generic number
    char* ep = nullptr;
    u64 nv = strtoull(s.c_str(), &ep, 0);
    if (ep != s.c_str() && (*ep == '\0' || *ep == ' ')) {
        r.address = nv;
        r.valid = true;
    }
    return r;
}


// NAV SEARCH - Instance-aware

static void DoNavSearch(InstanceInfo* inst = nullptr) {
    g_navSearchResults.clear();
    g_navSearchSelected.clear();
    g_navSearchLastClicked = -1;

    if (!inst) inst = InstMgr.GetActiveInstance();
    if (!inst || !inst->loaded || !inst->refsBuilt) {
        Log("Build refs first (Ctrl+Shift+R)");
        return;
    }

    std::string query = g_navSearchBuf;
    while (!query.empty() && (query[0] == ' ' || query[0] == '\t')) query.erase(0, 1);
    while (!query.empty() && (query.back() == ' ' || query.back() == '\t')) query.pop_back();
    if (query.empty()) return;

    std::string qLower = query;
    for (auto& ch : qLower) ch = tolower(ch);

    std::string instrType, addrPart;
    if (qLower.substr(0, 5) == "call ") { instrType = "call"; addrPart = query.substr(5); }
    else if (qLower.substr(0, 4) == "jmp ") { instrType = "jmp"; addrPart = query.substr(4); }
    else if (qLower.substr(0, 4) == "jcc ") { instrType = "jcc"; addrPart = query.substr(4); }
    else { addrPart = query; }

    while (!addrPart.empty() && addrPart[0] == ' ') addrPart.erase(0, 1);

    ParsedAddress pa = ParseAddressInput(addrPart, inst);
    if (!pa.valid) {
        Log("Invalid address: %s", addrPart.c_str());
        return;
    }

    u64 targetAddr = pa.address;
    auto refs = inst->refs.FindTo(targetAddr);

    for (auto& ref : refs) {
        bool match = instrType.empty();
        if (!match) {
            if (instrType == "call" && ref.type == RefInfo::CALL) match = true;
            else if (instrType == "jmp" && ref.type == RefInfo::JMP) match = true;
            else if (instrType == "jcc" && ref.type == RefInfo::JCC) match = true;
        }

        if (match) {
            SearchResult sr;
            sr.srcAddr = ref.src;
            sr.type = RefInfo::TypeStr(ref.type);
            sr.instanceId = inst->id;

            auto lines = inst->dis.DisasmRange(inst->mem, ref.src, ref.src + 16);
            if (!lines.empty()) {
                auto& l = lines[0];
                std::string formattedAddr = g_showModuleNames ?
                    FormatAddressWithModule(l.addr, true, inst) : FormatDisplayAddress(l.addr, inst->pe.is64, inst);
                std::string formattedOp = g_showModuleNames ?
                    FormatOperandWithModule(l.op, l.target, l.memTarget, inst) : l.op;
                sr.instruction = formattedAddr + " - " + l.mn + " " + formattedOp;
            }
            else {
                char buf[64];
                sprintf(buf, g_showHexPrefix ? "0x%llX" : "%llX", ref.src);
                sr.instruction = buf;
            }
            g_navSearchResults.push_back(sr);
        }
    }

    Log("Found %zu references to %s", g_navSearchResults.size(), addrPart.c_str());
}


// SCROLLBAR

static bool RenderCustomScrollbar(const char* id, float x, float y, float w, float h, int* sd) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    auto now = std::chrono::steady_clock::now();
    *sd = 0;
    float bh = 20;
    ImVec2 pos(x, y);

    ImU32 bg = (g_themeMode == ThemeMode::Dark) ? IM_COL32(30, 30, 35, 255) : IM_COL32(235, 235, 238, 255);
    ImU32 tr = (g_themeMode == ThemeMode::Dark) ? IM_COL32(45, 45, 55, 255) : IM_COL32(220, 220, 225, 255);
    ImU32 th = (g_themeMode == ThemeMode::Dark) ? IM_COL32(80, 80, 100, 255) : IM_COL32(180, 180, 195, 255);
    ImU32 thh = (g_themeMode == ThemeMode::Dark) ? IM_COL32(100, 100, 130, 255) : IM_COL32(160, 160, 180, 255);
    ImU32 bt = (g_themeMode == ThemeMode::Dark) ? IM_COL32(60, 60, 75, 255) : IM_COL32(200, 200, 210, 255);
    ImU32 bth = (g_themeMode == ThemeMode::Dark) ? IM_COL32(80, 80, 100, 255) : IM_COL32(180, 180, 200, 255);
    ImU32 bta = (g_themeMode == ThemeMode::Dark) ? IM_COL32(100, 100, 140, 255) : IM_COL32(160, 160, 190, 255);
    ImU32 ar = (g_themeMode == ThemeMode::Dark) ? IM_COL32(200, 200, 200, 255) : IM_COL32(80, 80, 80, 255);

    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg);

    // Up button
    ImVec2 umi = pos, uma(pos.x + w, pos.y + bh);
    bool uh = ImGui::IsMouseHoveringRect(umi, uma), ua = uh && ImGui::IsMouseDown(0);
    dl->AddRectFilled(umi, uma, ua ? bta : (uh ? bth : bt));
    ImVec2 ac(pos.x + w / 2, pos.y + bh / 2);
    dl->AddTriangleFilled(ImVec2(ac.x, ac.y - 4), ImVec2(ac.x - 5, ac.y + 3), ImVec2(ac.x + 5, ac.y + 3), ar);
    if (uh && ImGui::IsMouseClicked(0)) {
        *sd = -1;
        g_scrollHolding = true;
        g_scrollHoldTime = now;
        g_scrollHoldDir = -1;
    }

    // Down button
    ImVec2 dmi(pos.x, pos.y + h - bh), dma(pos.x + w, pos.y + h);
    bool dh = ImGui::IsMouseHoveringRect(dmi, dma), da = dh && ImGui::IsMouseDown(0);
    dl->AddRectFilled(dmi, dma, da ? bta : (dh ? bth : bt));
    ac = ImVec2(pos.x + w / 2, pos.y + h - bh / 2);
    dl->AddTriangleFilled(ImVec2(ac.x, ac.y + 4), ImVec2(ac.x - 5, ac.y - 3), ImVec2(ac.x + 5, ac.y - 3), ar);
    if (dh && ImGui::IsMouseClicked(0)) {
        *sd = 1;
        g_scrollHolding = true;
        g_scrollHoldTime = now;
        g_scrollHoldDir = 1;
    }

    // Track
    float ty = pos.y + bh, th2 = h - bh * 2;
    dl->AddRectFilled(ImVec2(pos.x, ty), ImVec2(pos.x + w, ty + th2), tr);

    // Thumb
    float tbh = 40, tby = ty + (th2 - tbh) / 2;
    ImVec2 tbmi(pos.x + 2, tby), tbma(pos.x + w - 2, tby + tbh);
    bool tbhv = ImGui::IsMouseHoveringRect(tbmi, tbma);
    dl->AddRectFilled(tbmi, tbma, tbhv ? thh : th, 3);

    // Page clicks
    bool ta = ImGui::IsMouseHoveringRect(ImVec2(pos.x, ty), ImVec2(pos.x + w, tby));
    bool tb = ImGui::IsMouseHoveringRect(ImVec2(pos.x, tby + tbh), ImVec2(pos.x + w, ty + th2));
    if (ta && ImGui::IsMouseClicked(0)) { *sd = -10; g_scrollHolding = true; g_scrollHoldTime = now; g_scrollHoldDir = -10; }
    if (tb && ImGui::IsMouseClicked(0)) { *sd = 10; g_scrollHolding = true; g_scrollHoldTime = now; g_scrollHoldDir = 10; }

    // Hold repeat
    if (g_scrollHolding && ImGui::IsMouseDown(0)) {
        bool sv = (g_scrollHoldDir < 0 && (uh || ta)) || (g_scrollHoldDir > 0 && (dh || tb));
        if (sv) {
            auto el = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_scrollHoldTime).count();
            if (el >= SCROLL_HOLD_DELAY_MS + SCROLL_HOLD_RATE_MS) {
                *sd = (g_scrollHoldDir > 0) ? 1 : -1;
                if (abs(g_scrollHoldDir) > 1) *sd *= 10;
                g_scrollHoldTime = now - std::chrono::milliseconds(SCROLL_HOLD_DELAY_MS);
            }
        }
    }
    if (ImGui::IsMouseReleased(0)) g_scrollHolding = false;

    return *sd != 0;
}


// D3D

static bool InitD3D(HWND h) {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate = { 60,1 };
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = h;
    sd.SampleDesc = { 1,0 };
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL fl, fls[] = { D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_0 };
    if (FAILED(D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, fls, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_dev, &fl, &g_ctx)))
        return false;
    ID3D11Texture2D* bb = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&bb));
    g_dev->CreateRenderTargetView(bb, 0, &g_rtv);
    bb->Release();
    return true;
}

static void CleanD3D() {
    if (g_rtv) g_rtv->Release();
    if (g_swap) g_swap->Release();
    if (g_ctx) g_ctx->Release();
    if (g_dev) g_dev->Release();
}

static void ResizeD3D() {
    if (!g_swap) return;
    if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
    g_swap->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0);
    ID3D11Texture2D* bb = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&bb));
    g_dev->CreateRenderTargetView(bb, 0, &g_rtv);
    bb->Release();
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
    if (m == WM_SIZE && g_dev && w != SIZE_MINIMIZED) {
        g_w = LOWORD(l);
        g_h = HIWORD(l);
        ResizeD3D();
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, m, w, l);
}


// BRANCH LINES

static int FindLineIndex(const std::vector<DisLine>& ls, u64 a) {
    for (size_t i = 0; i < ls.size(); i++)
        if (ls[i].addr == a) return (int)i;
    return -1;
}

static void CalculateBranchLines(const std::vector<DisLine>& ls, int vl, u64 selAddr) {
    g_branchLines.clear();
    g_maxBranchLane = 0;
    if (ls.empty()) return;

    std::unordered_map<u64, int> a2i;
    int mx = std::min((int)ls.size(), vl);
    for (int i = 0; i < mx; i++) a2i[ls[i].addr] = i;

    std::vector<std::vector<std::pair<int, int>>> lo;

    auto findLane = [&](int y1, int y2)->int {
        int mi = std::min(y1, y2), ma = std::max(y1, y2);
        for (int l = 0; l < (int)lo.size(); l++) {
            bool oc = false;
            for (auto& r : lo[l])
                if (!(ma < r.first || mi > r.second)) { oc = true; break; }
            if (!oc) {
                lo[l].push_back({ mi,ma });
                return l;
            }
        }
        int nl = (int)lo.size();
        lo.push_back({ {mi,ma} });
        return nl;
    };

    for (int i = 0; i < mx; i++) {
        auto& l = ls[i];
        if (!l.isJmp && !l.isCall && !l.isCond) continue;
        u64 tgt = l.target ? l.target : (l.hasMemTarget ? l.memTarget : 0);
        if (!tgt) continue;

        auto it = a2i.find(tgt);
        if (it == a2i.end()) continue;

        int di = it->second;
        if (di == i) continue;

        BranchLine bl;
        bl.srcInstrIdx = i;
        bl.dstInstrIdx = di;
        bl.srcAddr = l.addr;
        bl.dstAddr = tgt;
        bl.isCall = l.isCall;
        bl.isConditional = l.isCond;
        bl.isForward = (tgt > l.addr);
        bl.isSelected = (l.addr == selAddr || tgt == selAddr || g_selectedAddrs.count(l.addr) || g_selectedAddrs.count(tgt));
        bl.color = bl.isSelected ? g_colors.White : (l.isCall ? g_colors.Green : (l.isCond ? g_colors.Red : g_colors.Orange));
        bl.lane = findLane(i, di);
        if (bl.lane > g_maxBranchLane) g_maxBranchLane = bl.lane;
        g_branchLines.push_back(bl);
    }
}


// COLUMN HEADERS

static void RenderColumnHeaders(ImDrawList* dl, ImVec2 pos, float tw, float hh, float jw) {
    ImGuiIO& io = ImGui::GetIO();

    ImU32 bg = (g_themeMode == ThemeMode::Dark) ? IM_COL32(35, 35, 45, 255) : IM_COL32(225, 225, 230, 255);
    ImU32 br = (g_themeMode == ThemeMode::Dark) ? IM_COL32(60, 60, 80, 255) : IM_COL32(200, 200, 210, 255);
    ImU32 hv = (g_themeMode == ThemeMode::Dark) ? IM_COL32(100, 100, 130, 255) : IM_COL32(180, 180, 200, 255);

    dl->AddRectFilled(pos, ImVec2(pos.x + tw, pos.y + hh), bg);
    dl->AddLine(ImVec2(pos.x, pos.y + hh - 1), ImVec2(pos.x + tw, pos.y + hh - 1), br);

    float x = pos.x;
    for (int i = 0; i < (int)g_columnOrder.size(); i++) {
        auto& c = g_columnOrder[i];
        if (!c.visible) continue;
        float cw = c.width;
        if (c.type == DisasmColumn::Jump) cw = std::max(cw, jw);

        dl->AddText(ImVec2(x + 6, pos.y + (hh - 14) / 2), g_colors.Text, c.name);

        float sx = x + cw;
        dl->AddLine(ImVec2(sx, pos.y + 2), ImVec2(sx, pos.y + hh - 2), br);

        // Resize handle
        ImVec2 hmi(sx - 4, pos.y), hma(sx + 4, pos.y + hh);
        bool hh2 = ImGui::IsMouseHoveringRect(hmi, hma);
        if (hh2 || g_resizingColumn == i) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
            dl->AddRectFilled(ImVec2(sx - 2, pos.y + 2), ImVec2(sx + 2, pos.y + hh - 2), hv);
        }
        if (hh2 && ImGui::IsMouseClicked(0) && !IsAnyDialogOpen()) {
            g_resizingColumn = i;
            g_resizeStartX = io.MousePos.x;
            g_resizeStartWidth = c.width;
        }

        x += cw;
    }

    // Handle resize drag
    if (g_resizingColumn >= 0 && g_resizingColumn < (int)g_columnOrder.size()) {
        if (ImGui::IsMouseDown(0)) {
            float d = io.MousePos.x - g_resizeStartX;
            g_columnOrder[g_resizingColumn].width = std::max(g_resizeStartWidth + d,
                MIN_COL_WIDTH[(int)g_columnOrder[g_resizingColumn].type]);
        }
        else {
            g_resizingColumn = -1;
        }
    }
}


// INJECTION DIALOG

static void RenderInjectionDlg() {
    if (!g_injDlgOpen) return;

    InstanceInfo* inst = InstMgr.GetActiveInstance();
    ImVec2 ws = GUI.GetWindowSize();

    ImGui::SetNextWindowSize(ImVec2(800, 800), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 400, ws.y / 2 - 400), ImGuiCond_Appearing);

    if (ImGui::Begin("Code Injection", &g_injDlgOpen, ImGuiWindowFlags_NoCollapse)) {
        if (!inst || !inst->loaded) {
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "No file loaded!");
            ImGui::End();
            return;
        }

        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Injection Mode");
        ImGui::Separator();

        ImGui::RadioButton("Smart (INT3 Padding)", &g_injMode, 0);
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "- Uses INT3/NOP blocks as buffer");

        ImGui::RadioButton("Hook (Detour)", &g_injMode, 1);
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "- JMP to new location");

        if (g_injMode == 0) {
            ImGui::Indent(20);
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Smart Mode Options:");
            ImGui::RadioButton("Consuming", &g_injSmartMode, 0);
            ImGui::SameLine();
            ImGui::RadioButton("Full Shift", &g_injSmartMode, 1);
            ImGui::Checkbox("Keep 1 INT3 boundary between regions", &g_injKeepBoundary);
            ImGui::Unindent(20);
        }

        if (g_injMode == 1) {
            ImGui::Indent(20);
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Hook Target Location:");
            ImGui::RadioButton("Auto (.hook section)", &g_injTargetMode, 0);
            ImGui::RadioButton("Code Cave (find free space)", &g_injTargetMode, 1);
            ImGui::RadioButton("Manual Address", &g_injTargetMode, 2);

            if (g_injTargetMode == 1) {
                ImGui::Indent(20);
                ImGui::Spacing();
                ImGui::Text("Minimum cave size:");
                ImGui::SameLine();
                ImGui::SetNextItemWidth(80);
                ImGui::InputText("##cavesz", g_injCaveSizeBuf, sizeof(g_injCaveSizeBuf));
                ImGui::SameLine();
                if (ImGui::SmallButton("32")) strcpy(g_injCaveSizeBuf, "32");
                ImGui::SameLine();
                if (ImGui::SmallButton("64")) strcpy(g_injCaveSizeBuf, "64");
                ImGui::SameLine();
                if (ImGui::SmallButton("128")) strcpy(g_injCaveSizeBuf, "128");

                // Find code caves
                size_t minSize = (size_t)atoi(g_injCaveSizeBuf);
                if (minSize < 16) minSize = 16;

                struct CaveInfo { u64 addr; size_t size; std::string section; };
                std::vector<CaveInfo> caves;

                for (auto& sec : inst->pe.secs) {
                    if (!(sec.chars & 0x20000000)) continue;
                    u64 secStart = inst->mem.base + sec.va;
                    u64 secEnd = secStart + sec.vSz;
                    size_t currentCave = 0;
                    u64 currentCaveStart = 0;

                    for (u64 addr = secStart; addr < secEnd; addr++) {
                        if (inst->mem.InRange(addr)) {
                            u8 b = inst->mem.Read8(addr);
                            if (b == 0xCC || b == 0x90) {
                                if (currentCave == 0) currentCaveStart = addr;
                                currentCave++;
                            }
                            else {
                                if (currentCave >= minSize) {
                                    caves.push_back({ currentCaveStart,currentCave,sec.name });
                                }
                                currentCave = 0;
                            }
                        }
                    }
                    if (currentCave >= minSize) {
                        caves.push_back({ currentCaveStart,currentCave,sec.name });
                    }
                }

                std::sort(caves.begin(), caves.end(), [](const CaveInfo& a, const CaveInfo& b) {
                    return a.size > b.size;
                    });

                ImGui::Spacing();
                ImGui::TextColored(ImVec4(0.6f, 0.8f, 0.6f, 1), "Available Code Caves:");

                if (caves.empty()) {
                    ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "No suitable caves found (min %zu bytes)!", minSize);
                }
                else {
                    ImGui::Text("Found %zu caves:", caves.size());
                    ImGui::BeginChild("##cavelist", ImVec2(0, 120), true);
                    for (size_t i = 0; i < caves.size(); i++) {
                        auto& cv = caves[i];
                        char buf[128];
                        sprintf(buf, "%s%llX - %zu bytes [%s]%s",
                            g_showHexPrefix ? "0x" : "", cv.addr, cv.size, cv.section.c_str(),
                            i == 0 ? " (largest)" : "");

                        bool selected = false;
                        if (strlen(g_injManualAddrBuf) > 0) {
                            u64 manAddr = strtoull(g_injManualAddrBuf, nullptr, 16);
                            selected = (manAddr == cv.addr);
                        }

                        if (ImGui::Selectable(buf, selected)) {
                            sprintf(g_injManualAddrBuf, "%llX", cv.addr);
                            g_injTargetMode = 2;
                        }
                    }
                    ImGui::EndChild();
                }
                ImGui::Unindent(20);
            }

            if (g_injTargetMode == 2) {
                ImGui::Indent(20);
                ImGui::Spacing();
                ImGui::Text("Hook code address:");
                ImGui::SameLine();
                ImGui::SetNextItemWidth(150);
                ImGui::InputText("##manaddr", g_injManualAddrBuf, sizeof(g_injManualAddrBuf),
                    ImGuiInputTextFlags_CharsHexadecimal);

                if (strlen(g_injManualAddrBuf) > 0) {
                    u64 manAddr = strtoull(g_injManualAddrBuf, nullptr, 16);
                    if (inst->mem.InRange(manAddr)) {
                        int freeBytes = 0;
                        for (int i = 0; i < 256 && inst->mem.InRange(manAddr + i); i++) {
                            u8 b = inst->mem.Read8(manAddr + i);
                            if (b == 0x00 || b == 0xCC || b == 0x90) freeBytes++;
                            else break;
                        }

                        if (freeBytes >= 32)
                            ImGui::TextColored(ImVec4(0.5f, 1, 0.5f, 1), "Valid! Free space: %d bytes", freeBytes);
                        else if (freeBytes > 0)
                            ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Warning: Only %d free bytes", freeBytes);
                        else
                            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "Warning: No free space detected!");
                    }
                    else {
                        ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "Address not in memory range!");
                    }
                }
                ImGui::Unindent(20);
            }
            ImGui::Unindent(20);
        }

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "String Storage");
        ImGui::Separator();
        ImGui::RadioButton(".hook section", &g_stringStorageMode, 0);
        ImGui::SameLine();
        ImGui::RadioButton(".text section", &g_stringStorageMode, 1);

        inst->stringStorage.currentMode = (g_stringStorageMode == 0) ?
            StringStorage::StorageMode::HookSection : StringStorage::StorageMode::TextSection;

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Injection Point");
        ImGui::Separator();
        ImGui::Text("Hook/Inject at:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180);
        ImGui::InputText("##ia", g_injAddrBuf, sizeof(g_injAddrBuf));
        ImGui::SameLine();
        if (ImGui::Button("Selection")) sprintf(g_injAddrBuf, "%llX", inst->selAddr);

        ParsedAddress pa = ParseAddressInput(g_injAddrBuf, inst);
        if (pa.valid && inst->mem.InRange(pa.address)) {
            auto lines = inst->dis.DisasmRange(inst->mem, pa.address, pa.address + 48);
            if (!lines.empty()) {
                ImGui::Text("Instructions at injection point:");
                for (size_t i = 0; i < std::min(lines.size(), (size_t)3); i++) {
                    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "  %llX: %s %s",
                        lines[i].addr, lines[i].mn.c_str(), lines[i].op.c_str());
                }
            }
        }

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Code");
        ImGui::Separator();
        ImGui::Text("Assembly (one per line):");
        ImGui::InputTextMultiline("##ic", g_injCodeBuf, sizeof(g_injCodeBuf), ImVec2(-1, 120), ImGuiInputTextFlags_AllowTabInput);

        // Templates
        ImGui::Text("Templates:");
        ImGui::SameLine();
        if (ImGui::SmallButton("MsgBox"))
            strcpy(g_injCodeBuf, "push 0\npush 0\npush 0\npush 0\ncall USER32.MessageBoxA");
        ImGui::SameLine();
        if (ImGui::SmallButton("MsgBox+STR"))
            strcpy(g_injCodeBuf, "push 0x40\npush @STR:\"Hello Title\"\npush @STR:\"Hello Message!\"\npush 0\ncall USER32.MessageBoxA");
        ImGui::SameLine();
        if (ImGui::SmallButton("NOPs")) strcpy(g_injCodeBuf, "nop\nnop\nnop\nnop\nnop");
        ImGui::SameLine();
        if (ImGui::SmallButton("INT3")) strcpy(g_injCodeBuf, "int3");

        ImGui::Spacing();
        ImGui::Separator();

        bool canDo = pa.valid && inst->mem.InRange(pa.address) && strlen(g_injCodeBuf) > 0;
        if (g_injMode == 1 && g_injTargetMode == 2) {
            if (strlen(g_injManualAddrBuf) == 0) canDo = false;
            else {
                u64 manAddr = strtoull(g_injManualAddrBuf, nullptr, 16);
                if (!inst->mem.InRange(manAddr)) canDo = false;
            }
        }

        if (!canDo) ImGui::BeginDisabled();

        if (ImGui::Button("Preview", ImVec2(90, 0))) {
            g_injLog = "\n=== PREVIEW ===\n\n";

            // Setup assembler callbacks
            inst->asmb.symbolLookup = [inst](const std::string& n)->u64 { return inst->syms.Lookup(n); };
            inst->asmb.iatLookup = [inst](const std::string& n)->u64 {
                std::string ln = n;
                for (auto& c : ln) c = tolower(c);
                for (auto& d : inst->pe.imps) {
                    std::string dl = d.name;
                    for (auto& c : dl) c = tolower(c);
                    std::string dn = dl;
                    if (dn.size() > 4 && dn.substr(dn.size() - 4) == ".dll")
                        dn = dn.substr(0, dn.size() - 4);
                    for (auto& f : d.funcs) {
                        std::string fl = f.name;
                        for (auto& c : fl) c = tolower(c);
                        if (fl == ln || dn + "." + fl == ln || dl + "." + fl == ln)
                            return f.iatAddr;
                    }
                }
                return 0;
            };

            u64 addr = pa.address;
            std::istringstream iss(g_injCodeBuf);
            std::string line;
            size_t total = 0;

            while (std::getline(iss, line)) {
                while (!line.empty() && (line[0] == ' ' || line[0] == '\t')) line.erase(0, 1);
                while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r')) line.pop_back();
                if (line.empty()) continue;

                auto bytes = inst->asmb.Asm(line, addr);
                if (!bytes.empty()) {
                    char buf[256];
                    sprintf(buf, "%llX: ", addr);
                    g_injLog += buf;
                    for (u8 b : bytes) {
                        sprintf(buf, "%02X ", b);
                        g_injLog += buf;
                    }
                    g_injLog += " ;" + line + "\n";
                    total += bytes.size();
                    addr += bytes.size();
                }
                else {
                    g_injLog += "ERROR: Cannot assemble: " + line + "\n";
                }
            }

            char buf[256];
            sprintf(buf, "\nTotal: %zu bytes\n", total);
            g_injLog += buf;
        }

        ImGui::SameLine();
        if (ImGui::Button("Inject!", ImVec2(90, 0))) {
            inst->stringStorage.currentMode = (g_stringStorageMode == 0) ?
                StringStorage::StorageMode::HookSection : StringStorage::StorageMode::TextSection;

            // Setup assembler callbacks
            inst->asmb.symbolLookup = [inst](const std::string& n)->u64 { return inst->syms.Lookup(n); };
            inst->asmb.iatLookup = [inst](const std::string& n)->u64 {
                std::string ln = n;
                for (auto& c : ln) c = tolower(c);
                for (auto& d : inst->pe.imps) {
                    std::string dl = d.name;
                    for (auto& c : dl) c = tolower(c);
                    std::string dn = dl;
                    if (dn.size() > 4 && dn.substr(dn.size() - 4) == ".dll")
                        dn = dn.substr(0, dn.size() - 4);
                    for (auto& f : d.funcs) {
                        std::string fl = f.name;
                        for (auto& c : fl) c = tolower(c);
                        if (fl == ln || dn + "." + fl == ln || dl + "." + fl == ln)
                            return f.iatAddr;
                    }
                }
                return 0;
            };
            inst->asmb.allocateString = [inst](const std::string& c)->u64 {
                return inst->stringStorage.AllocateString(inst->pe, inst->mem, c);
            };

            g_injector.smartMode = (g_injSmartMode == 0) ?
                ByteInjector::SmartMode::Consuming : ByteInjector::SmartMode::Shift;
            g_injector.keepBoundaryInt3 = g_injKeepBoundary;

            ByteInjector::Result res;

            if (g_injMode == 0) {
                // Smart inject
                std::vector<u8> bytes;
                u64 addr = pa.address;
                std::istringstream iss(g_injCodeBuf);
                std::string line;
                bool asmOk = true;

                while (std::getline(iss, line) && asmOk) {
                    while (!line.empty() && (line[0] == ' ' || line[0] == '\t')) line.erase(0, 1);
                    while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r')) line.pop_back();
                    if (line.empty()) continue;

                    auto lb = inst->asmb.Asm(line, addr);
                    if (lb.empty()) {
                        asmOk = false;
                        g_injLog = "Assemble failed: " + line + "\n";
                    }
                    else {
                        bytes.insert(bytes.end(), lb.begin(), lb.end());
                        addr += lb.size();
                    }
                }

                if (asmOk && !bytes.empty()) {
                    res = g_injector.SmartInject(inst->pe, inst->mem, inst->dis, inst->refs, pa.address, bytes);
                }
            }
            else {
                // Hook inject
                if (g_injTargetMode == 0) {
                    res = g_injector.CreateHook(inst->pe, inst->mem, inst->dis, inst->asmb, pa.address, g_injCodeBuf);
                }
                else if (g_injTargetMode == 2 && strlen(g_injManualAddrBuf) > 0) {
                    u64 targetAddr = strtoull(g_injManualAddrBuf, nullptr, 16);
                    res = g_injector.CreateHookAt(inst->pe, inst->mem, inst->dis, inst->asmb, pa.address, g_injCodeBuf, targetAddr);
                }
                else if (g_injTargetMode == 1) {
                    // Find largest cave
                    u64 targetAddr = 0;
                    size_t largestSize = 0;

                    for (auto& sec : inst->pe.secs) {
                        if (!(sec.chars & 0x20000000)) continue;
                        u64 secStart = inst->mem.base + sec.va;
                        u64 secEnd = secStart + sec.vSz;
                        size_t currentCave = 0;
                        u64 currentCaveStart = 0;

                        for (u64 addr = secStart; addr < secEnd; addr++) {
                            if (inst->mem.InRange(addr)) {
                                u8 b = inst->mem.Read8(addr);
                                if (b == 0xCC || b == 0x90) {
                                    if (currentCave == 0) currentCaveStart = addr;
                                    currentCave++;
                                }
                                else {
                                    if (currentCave > largestSize) {
                                        largestSize = currentCave;
                                        targetAddr = currentCaveStart;
                                    }
                                    currentCave = 0;
                                }
                            }
                        }
                        if (currentCave > largestSize) {
                            largestSize = currentCave;
                            targetAddr = currentCaveStart;
                        }
                    }

                    if (targetAddr == 0) {
                        g_injLog = "ERROR: No suitable code cave found!\n";
                        res.ok = false;
                        res.err = "No code cave found";
                    }
                    else {
                        res = g_injector.CreateHookAt(inst->pe, inst->mem, inst->dis, inst->asmb, pa.address, g_injCodeBuf, targetAddr);
                    }
                }
            }

            if (res.ok) {
                g_injLog = res.log;
                g_disPreBufferValid = false;
                inst->refs.refs.clear();
                inst->refs.toMap.clear();
                inst->refs.fromMap.clear();
                inst->refsBuilt = false;
                Log("Injected at %llX (%zu bytes),hook code at %llX", res.addr, res.size, res.hookAddr);
            }
            else {
                g_injLog = "\n=== FAILED ===\n\n";
                g_injLog += "Error: " + res.err + "\n\n";
                g_injLog += res.log;
            }
        }

        if (!canDo) ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Copy Log", ImVec2(90, 0))) {
            if (!g_injLog.empty()) {
                ImGui::SetClipboardText(g_injLog.c_str());
                Log("Log copied to clipboard");
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(90, 0))) g_injDlgOpen = false;

        if (!g_injLog.empty()) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Log");
            ImGui::Separator();
            float lh = ImGui::GetContentRegionAvail().y - 10;
            if (lh < 100) lh = 100;
            ImGui::BeginChild("##il", ImVec2(-1, lh), true, ImGuiWindowFlags_HorizontalScrollbar);
            if (GetDisasmFont()) ImGui::PushFont(GetDisasmFont());
            ImGui::TextUnformatted(g_injLog.c_str());
            if (GetDisasmFont()) ImGui::PopFont();
            ImGui::EndChild();
        }
    }
    ImGui::End();
}


// COLUMN SETTINGS DIALOG

static void RenderColumnSettings() {
    if (!g_columnSettingsOpen) return;

    ImVec2 ws = GUI.GetWindowSize();
    ImGui::SetNextWindowSize(ImVec2(400, 350), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 200, ws.y / 2 - 175), ImGuiCond_Appearing);

    if (ImGui::Begin("Column Settings", &g_columnSettingsOpen, ImGuiWindowFlags_NoCollapse)) {
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Drag to reorder");
        ImGui::Separator();

        ImGui::BeginChild("##cl", ImVec2(0, 200), true);
        for (int i = 0; i < (int)g_columnOrder.size(); i++) {
            auto& c = g_columnOrder[i];
            ImGui::PushID(i);
            ImGui::Checkbox("##v", &c.visible);
            ImGui::SameLine();
            ImGui::Button("::", ImVec2(20, 0));
            if (ImGui::IsItemActive() && !ImGui::IsItemHovered()) {
                int ni = i + (ImGui::GetMouseDragDelta(0).y < 0 ? -1 : 1);
                if (ni >= 0 && ni < (int)g_columnOrder.size()) {
                    std::swap(g_columnOrder[i], g_columnOrder[ni]);
                    ImGui::ResetMouseDragDelta();
                }
            }
            ImGui::SameLine();
            ImGui::Text("%s", c.name);
            ImGui::SameLine(200);
            ImGui::SetNextItemWidth(80);
            ImGui::DragFloat("##w", &c.width, 1, MIN_COL_WIDTH[(int)c.type], 500, "%.0f");
            ImGui::PopID();
        }
        ImGui::EndChild();

        ImGui::Separator();
        if (ImGui::Button("Reset", ImVec2(80, 0))) {
            g_columnOrder = {
            {DisasmColumn::Address,180,true,"Address"},
            {DisasmColumn::Bytes,180,true,"Bytes"},
            {DisasmColumn::Jump,80,true,"Jump"},
            {DisasmColumn::Opcode,320,true,"Opcode"},
            {DisasmColumn::Comments,250,true,"Comments"}
            };
        }
        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(80, 0))) {
            g_columnSettingsOpen = false;
        }
    }
    ImGui::End();
}


// REFS POPUP

static void RenderRefsPopup() {
    if (!g_refsPopupOpen) return;

    ImVec2 ws = GUI.GetWindowSize();
    ImGui::SetNextWindowSize(ImVec2(400, 300), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 200, ws.y / 2 - 150), ImGuiCond_Appearing);

    char t[64];
    sprintf(t, "Refs to %s%llX (%zu)", g_showHexPrefix ? "0x" : "", g_refsPopupAddr, g_refsPopupList.size());

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
    if (ImGui::Begin(t, &g_refsPopupOpen, ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("Click to go:");
        ImGui::Separator();

        ImGui::BeginChild("##rl", ImVec2(0, -30), true);
        InstanceInfo* activeInst = InstMgr.GetActiveInstance();
        for (size_t i = 0; i < g_refsPopupList.size(); i++) {
            auto& r = g_refsPopupList[i];
            ImGui::PushID((int)i);
            char buf[128];
            sprintf(buf, "%s from %s%llX", RefInfo::TypeStr(r.type), g_showHexPrefix ? "0x" : "", r.src);
            if (ImGui::Selectable(buf)) {
                char l[64];
                sprintf(l, "%s->%s%llX", RefInfo::TypeStr(r.type), g_showHexPrefix ? "0x" : "", g_refsPopupAddr);
                NavGotoWithSwitch(r.src, l, true, false, activeInst);
                SetPanelFocus(FOCUS_DISASM, activeInst);
                g_refsPopupOpen = false;
            }
            ImGui::PopID();
        }
        ImGui::EndChild();

        if (ImGui::Button("Close", ImVec2(-1, 0))) g_refsPopupOpen = false;
    }
    ImGui::End();
    ImGui::PopStyleVar();
}


// GOTO DIALOG

static void RenderGoto() {
    if (!g_gotoOpen) return;

    InstanceInfo* inst = InstMgr.GetActiveInstance();
    ImVec2 ws = GUI.GetWindowSize();

    ImGui::SetNextWindowFocus();
    ImGui::SetNextWindowSize(ImVec2(550, 280), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 275, ws.y / 2 - 140), ImGuiCond_Appearing);
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ws, IM_COL32(0, 0, 0, 128));

    if (ImGui::Begin("Go To", &g_gotoOpen, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove)) {
        if (inst) {
            ImGui::Text("Instance: %s", inst->name.c_str());
        }
        else {
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "No instance loaded");
        }

        ImGui::Text("Enter address,symbol,or module:");
        ImGui::SetNextItemWidth(-1);
        bool go = ImGui::InputText("##a", g_gotoBuf, sizeof(g_gotoBuf), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1);

        ImGui::Checkbox("Select after goto", &g_gotoSelectAddress);
        ImGui::Checkbox("Both panels", &g_gotoBothPanels);
        ImGui::Separator();

        if (inst) {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "Formats: %s401000 | %s+D75D0",
                g_showHexPrefix ? "0x" : "", inst->shortName.c_str());
        }

        if (ImGui::Button("Go", ImVec2(80, 0)) || go) {
            ParsedAddress p = ParseAddressInput(g_gotoBuf, inst);
            if (p.valid) {
                NavGotoWithSwitch(p.address, g_gotoBuf,
                    (g_focusedPanel == FOCUS_DISASM) || g_gotoBothPanels,
                    (g_focusedPanel == FOCUS_HEXDUMP) || g_gotoBothPanels, inst);
                g_gotoOpen = false;
            }
            else {
                Log("Invalid: %s", g_gotoBuf);
            }
            g_gotoBuf[0] = 0;
        }
        ImGui::SameLine();
        if (inst && ImGui::Button("Search", ImVec2(80, 0))) {
            g_searchRes = inst->syms.Search(g_gotoBuf);
            if (!g_searchRes.empty()) g_searchOpen = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(80, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            g_gotoOpen = false;
        }
    }
    ImGui::End();
}


// COPY DIALOG

static void RenderCopyDialog() {
    if (!g_copyOpen) return;

    InstanceInfo* inst = InstMgr.GetActiveInstance();
    ImVec2 ws = GUI.GetWindowSize();

    ImGui::SetNextWindowFocus();
    ImGui::SetNextWindowSize(ImVec2(420, 240), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 210, ws.y / 2 - 120), ImGuiCond_Appearing);
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ws, IM_COL32(0, 0, 0, 100));

    if (ImGui::Begin("Copy", &g_copyOpen, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse)) {
        ImGui::Checkbox("Addr", &g_copyAddr);
        ImGui::SameLine(100);
        ImGui::Checkbox("Bytes", &g_copyBytes);
        ImGui::SameLine(200);
        ImGui::Checkbox("Opcode", &g_copyOpcode);
        ImGui::SameLine(300);
        ImGui::Checkbox("Comment", &g_copyComment);
        ImGui::Separator();

        ImGui::Text("From:");
        ImGui::SameLine(50);
        ImGui::SetNextItemWidth(150);
        ImGui::InputText("##f", g_copyFromBuf, sizeof(g_copyFromBuf), ImGuiInputTextFlags_CharsHexadecimal);

        ImGui::Text("To:");
        ImGui::SameLine(50);
        ImGui::SetNextItemWidth(150);
        ImGui::InputText("##t", g_copyToBuf, sizeof(g_copyToBuf), ImGuiInputTextFlags_CharsHexadecimal);

        u64 fromPreview = strtoull(g_copyFromBuf, nullptr, 16);
        u64 toPreview = strtoull(g_copyToBuf, nullptr, 16);
        if (toPreview > fromPreview) {
            size_t byteDiff = toPreview - fromPreview;
            int estLines = (int)(byteDiff / 3) + 10;
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "~%d bytes,~%d lines", (int)byteDiff, estLines);
        }

        ImGui::Separator();
        bool ds = ImGui::Button("Copy", ImVec2(80, 0));
        if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) && !ImGui::IsAnyItemActive()) ds = true;

        if (ds && inst && inst->loaded) {
            u64 from = strtoull(g_copyFromBuf, nullptr, 16);
            u64 to = strtoull(g_copyToBuf, nullptr, 16);
            if (to >= from) {
                std::string res;
                size_t byteDiff = to - from;
                int estimatedLines = std::clamp((int)(byteDiff)+100, 100, 100000);
                auto ls = inst->dis.DisasmRange(inst->mem, from, from + estimatedLines * 15);
                int copiedLines = 0;

                for (auto& l : ls) {
                    if (l.addr > to) break;
                    if (l.addr < from) continue;

                    std::string ln;
                    if (g_copyAddr)
                        ln += g_showModuleNames ? FormatAddressWithModule(l.addr, true, inst) :
                        FormatDisplayAddress(l.addr, inst->pe.is64, inst);
                    if (g_copyBytes) {
                        if (!ln.empty()) ln += " - ";
                        for (int i = 0; i < l.len; i++) {
                            char b[4];
                            sprintf(b, "%02X", l.bytes[i]);
                            ln += b;
                        }
                    }
                    if (g_copyOpcode) {
                        if (!ln.empty()) ln += " - ";
                        ln += l.mn + " " + (g_showModuleNames ? FormatOperandWithModule(l.op, l.target, l.memTarget, inst) : l.op);
                    }
                    if (g_copyComment) {
                        std::string cm;
                        if ((l.mn == "mov" || l.mn == "lea" || l.mn == "push") && (l.target || l.memTarget)) {
                            std::string s = DetectStringAtAddress(inst->mem, l.target ? l.target : l.memTarget);
                            if (!s.empty()) cm = "\"" + s + "\"";
                        }
                        if (cm.empty() && !l.sym.empty() && l.sym != l.op) cm = l.sym;
                        if (!cm.empty()) ln += " {" + cm + "}";
                    }
                    res += ln + "\n";
                    copiedLines++;
                }

                ImGui::SetClipboardText(res.c_str());
                Log("Copied %d lines (%zu chars) from %s%llX to %s%llX",
                    copiedLines, res.size(),
                    g_showHexPrefix ? "0x" : "", from,
                    g_showHexPrefix ? "0x" : "", to);
                g_copyOpen = false;
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(80, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            g_copyOpen = false;
        }
    }
    ImGui::End();
}


// SEARCH RESULTS DIALOG

static void RenderSearch() {
    if (!g_searchOpen || g_searchRes.empty()) return;

    ImGui::SetNextWindowSize(ImVec2(450, 300), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Search", &g_searchOpen)) {
        ImGui::Text("%zu results:", g_searchRes.size());
        ImGui::Separator();

        ImGui::BeginChild("##r");
        InstanceInfo* inst = InstMgr.GetActiveInstance();
        for (size_t i = 0; i < g_searchRes.size(); i++) {
            auto& r = g_searchRes[i];
            ImGui::PushID((int)i);
            char b[128];
            sprintf(b, "%s%llX: %s", g_showHexPrefix ? "0x" : "", r.second, r.first.c_str());
            if (ImGui::Selectable(b)) {
                NavGotoWithSwitch(r.second, r.first.c_str(), true, false, inst);
                g_searchOpen = false;
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
    }
    ImGui::End();
}


// EDIT DIALOG

static void RenderEdit() {
    if (!g_editOpen) return;

    InstanceInfo* inst = InstMgr.GetActiveInstance();
    ImVec2 ws = GUI.GetWindowSize();

    ImGui::SetNextWindowFocus();
    ImGui::SetNextWindowSize(ImVec2(500, 150), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 250, ws.y / 2 - 75), ImGuiCond_Appearing);
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ws, IM_COL32(0, 0, 0, 100));

    if (ImGui::Begin("Edit", &g_editOpen, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("Address: %s%llX", g_showHexPrefix ? "0x" : "", g_editAddr);
        ImGui::Text("Instruction/bytes (e.g. nop,ret,call USER32.MessageBoxA):");
        ImGui::SetNextItemWidth(-1);
        bool ap = ImGui::InputText("##e", g_editBuf, sizeof(g_editBuf), ImGuiInputTextFlags_EnterReturnsTrue);
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1);

        if (ImGui::Button("Apply", ImVec2(80, 0)) || ap) {
            if (inst && inst->loaded) {
                // Setup assembler callbacks
                inst->asmb.symbolLookup = [inst](const std::string& n)->u64 { return inst->syms.Lookup(n); };
                inst->asmb.iatLookup = [inst](const std::string& n)->u64 {
                    std::string ln = n;
                    for (auto& c : ln) c = tolower(c);
                    for (auto& d : inst->pe.imps) {
                        std::string dl = d.name;
                        for (auto& c : dl) c = tolower(c);
                        std::string dn = dl;
                        if (dn.size() > 4 && dn.substr(dn.size() - 4) == ".dll")
                            dn = dn.substr(0, dn.size() - 4);
                        for (auto& f : d.funcs) {
                            std::string fl = f.name;
                            for (auto& c : fl) c = tolower(c);
                            if (fl == ln || dn + "." + fl == ln || dl + "." + fl == ln)
                                return f.iatAddr;
                        }
                    }
                    return 0;
                };

                auto bytes = inst->asmb.Asm(g_editBuf, g_editAddr);
                if (!bytes.empty() && inst->mem.InRange(g_editAddr)) {
                    std::vector<u8> oldBytes(bytes.size());
                    for (size_t i = 0; i < bytes.size(); i++) {
                        oldBytes[i] = inst->mem.Read8(g_editAddr + i);
                        inst->mem.Write8(g_editAddr + i, bytes[i]);
                    }
                    inst->undo.Record(g_editAddr, oldBytes.data(), bytes.data(), bytes.size());
                    RecordEditHistory(g_editAddr, oldBytes, bytes, inst);
                    Log("Edited %s%llX: %s", g_showHexPrefix ? "0x" : "", g_editAddr, g_editBuf);
                    g_disPreBufferValid = false;
                }
            }
            g_editOpen = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(80, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            g_editOpen = false;
        }
    }
    ImGui::End();
}


// DISPLAY SETTINGS DIALOG

static void RenderDisplaySettings() {
    if (!g_displaySettingsOpen) return;

    ImVec2 ws = GUI.GetWindowSize();
    ImGui::SetNextWindowSize(ImVec2(420, 350), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 210, ws.y / 2 - 175), ImGuiCond_Appearing);

    if (ImGui::Begin("Display Settings", &g_displaySettingsOpen, ImGuiWindowFlags_NoCollapse)) {
        InstanceInfo* inst = InstMgr.GetActiveInstance();

        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Address");
        ImGui::Separator();
        ImGui::Checkbox("Show 0x prefix", &g_showHexPrefix);
        ImGui::Checkbox("Custom Base", &g_useCustomBase);

        if (g_useCustomBase) {
            static char bb[32] = { 0 };
            if (bb[0] == 0) sprintf(bb, "%llX", g_displayBase);
            ImGui::Text("Base:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(150);
            if (ImGui::InputText("##db", bb, sizeof(bb), ImGuiInputTextFlags_CharsHexadecimal))
                g_displayBase = strtoull(bb, nullptr, 16);
            ImGui::SameLine();
            if (ImGui::Button("0")) { g_displayBase = 0; sprintf(bb, "0"); }
            ImGui::SameLine();
            if (ImGui::Button("Reset") && inst) {
                g_displayBase = inst->mem.base;
                sprintf(bb, "%llX", g_displayBase);
            }
        }

        if (inst && inst->loaded) {
            ImGui::Text("Image Base: %s%llX", g_showHexPrefix ? "0x" : "", inst->mem.base);
            if (g_useCustomBase) ImGui::Text("Display: %s%llX", g_showHexPrefix ? "0x" : "", g_displayBase);
        }

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "HexDump");
        ImGui::Separator();

        ImGui::Text("Bytes/Row:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(80);
        if (ImGui::InputInt("##bpr", &g_hexBytesPerRow, 0, 0))
            g_hexBytesPerRow = std::clamp(g_hexBytesPerRow, 4, 64);
        ImGui::SameLine();
        if (ImGui::Button("8")) g_hexBytesPerRow = 8;
        ImGui::SameLine();
        if (ImGui::Button("16")) g_hexBytesPerRow = 16;
        ImGui::SameLine();
        if (ImGui::Button("32")) g_hexBytesPerRow = 32;

        ImGui::Spacing();
        ImGui::Separator();
        if (ImGui::Button("Columns...", ImVec2(100, 0))) g_columnSettingsOpen = true;
        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(100, 0))) {
            g_displaySettingsOpen = false;
        }
    }
    ImGui::End();
}


// HEX EDIT DIALOG

static void OpenHexEditDialog(u64 addr, HexViewType type, InstanceInfo* inst) {
    if (!inst || !inst->loaded || !inst->mem.InRange(addr)) return;

    g_hexEditDlgAddr = addr;
    g_hexEditDlgType = type;
    g_hexEditDlgOpen = true;

    int sz = GetHexViewSize(type);
    u8 data[8] = { 0 };
    for (int i = 0; i < sz && inst->mem.InRange(addr + i); i++) {
        data[i] = inst->mem.Read8(addr + i);
    }

    switch (type) {
    case HexViewType::ByteHex: sprintf(g_hexEditDlgBuf, "%02X", data[0]); break;
    case HexViewType::ByteDec: sprintf(g_hexEditDlgBuf, "%d", data[0]); break;
    case HexViewType::Word2Hex: sprintf(g_hexEditDlgBuf, "%04X", *(u16*)data); break;
    case HexViewType::Word2Dec: sprintf(g_hexEditDlgBuf, "%d", *(u16*)data); break;
    case HexViewType::Word4Hex: sprintf(g_hexEditDlgBuf, "%08X", *(u32*)data); break;
    case HexViewType::Word4Dec: sprintf(g_hexEditDlgBuf, "%u", *(u32*)data); break;
    case HexViewType::Word8Hex: sprintf(g_hexEditDlgBuf, "%016llX", *(u64*)data); break;
    case HexViewType::Word8Dec: sprintf(g_hexEditDlgBuf, "%llu", *(u64*)data); break;
    case HexViewType::Float: sprintf(g_hexEditDlgBuf, "%.15g", *(float*)data); break;
    case HexViewType::Double: sprintf(g_hexEditDlgBuf, "%.15g", *(double*)data); break;
    }
}

static void RenderHexEditDialog() {
    if (!g_hexEditDlgOpen) return;

    InstanceInfo* inst = InstMgr.GetActiveInstance();
    ImVec2 ws = GUI.GetWindowSize();

    ImGui::SetNextWindowFocus();
    ImGui::SetNextWindowSize(ImVec2(400, 150), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 200, ws.y / 2 - 75), ImGuiCond_Appearing);
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ws, IM_COL32(0, 0, 0, 100));

    char title[64];
    sprintf(title, "Edit %s at %s%llX", GetHexViewName(g_hexEditDlgType), g_showHexPrefix ? "0x" : "", g_hexEditDlgAddr);

    if (ImGui::Begin(title, &g_hexEditDlgOpen, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("Address: %s%llX", g_showHexPrefix ? "0x" : "", g_hexEditDlgAddr);
        ImGui::Text("Type: %s", GetHexViewName(g_hexEditDlgType));
        ImGui::Separator();

        ImGui::Text("Value:");
        ImGui::SetNextItemWidth(-1);
        bool apply = ImGui::InputText("##hev", g_hexEditDlgBuf, sizeof(g_hexEditDlgBuf),
            ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);

        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1);

        ImGui::Separator();

        if (ImGui::Button("Apply", ImVec2(80, 0)) || apply) {
            if (inst && inst->loaded) {
                int sz = GetHexViewSize(g_hexEditDlgType);
                u8 oldData[8] = { 0 }, newData[8] = { 0 };

                for (int i = 0; i < sz && inst->mem.InRange(g_hexEditDlgAddr + i); i++) {
                    oldData[i] = inst->mem.Read8(g_hexEditDlgAddr + i);
                }

                bool valid = true;
                switch (g_hexEditDlgType) {
                case HexViewType::ByteHex: { u32 v; if (sscanf(g_hexEditDlgBuf, "%x", &v) == 1) newData[0] = (u8)v; else valid = false; break; }
                case HexViewType::ByteDec: { int v; if (sscanf(g_hexEditDlgBuf, "%d", &v) == 1) newData[0] = (u8)v; else valid = false; break; }
                case HexViewType::Word2Hex: { u32 v; if (sscanf(g_hexEditDlgBuf, "%x", &v) == 1) *(u16*)newData = (u16)v; else valid = false; break; }
                case HexViewType::Word2Dec: { int v; if (sscanf(g_hexEditDlgBuf, "%d", &v) == 1) *(u16*)newData = (u16)v; else valid = false; break; }
                case HexViewType::Word4Hex: { u32 v; if (sscanf(g_hexEditDlgBuf, "%x", &v) == 1) *(u32*)newData = v; else valid = false; break; }
                case HexViewType::Word4Dec: { u32 v; if (sscanf(g_hexEditDlgBuf, "%u", &v) == 1) *(u32*)newData = v; else valid = false; break; }
                case HexViewType::Word8Hex: { u64 v; if (sscanf(g_hexEditDlgBuf, "%llx", &v) == 1) *(u64*)newData = v; else valid = false; break; }
                case HexViewType::Word8Dec: { u64 v; if (sscanf(g_hexEditDlgBuf, "%llu", &v) == 1) *(u64*)newData = v; else valid = false; break; }
                case HexViewType::Float: { float v; if (sscanf(g_hexEditDlgBuf, "%f", &v) == 1) *(float*)newData = v; else valid = false; break; }
                case HexViewType::Double: { double v; if (sscanf(g_hexEditDlgBuf, "%lf", &v) == 1) *(double*)newData = v; else valid = false; break; }
                }

                if (valid) {
                    for (int i = 0; i < sz; i++) {
                        if (inst->mem.InRange(g_hexEditDlgAddr + i)) {
                            inst->mem.Write8(g_hexEditDlgAddr + i, newData[i]);
                        }
                    }
                    inst->undo.Record(g_hexEditDlgAddr, oldData, newData, sz);
                    std::vector<u8> ov(oldData, oldData + sz), nv(newData, newData + sz);
                    RecordEditHistory(g_hexEditDlgAddr, ov, nv, inst);
                    Log("Edited %s%llX: %s", g_showHexPrefix ? "0x" : "", g_hexEditDlgAddr, g_hexEditDlgBuf);
                    g_hexEditDlgOpen = false;
                }
                else {
                    Log("Invalid value: %s", g_hexEditDlgBuf);
                }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(80, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            g_hexEditDlgOpen = false;
        }
    }
    ImGui::End();
}


// FREE MEMORY ALLOCATION DIALOG

static void RenderFreeMemDlg() {
    if (!g_freeMemDlgOpen) return;

    InstanceInfo* inst = InstMgr.GetActiveInstance();
    ImVec2 ws = GUI.GetWindowSize();

    ImGui::SetNextWindowSize(ImVec2(450, 300), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 225, ws.y / 2 - 150), ImGuiCond_Appearing);

    if (ImGui::Begin("Allocate Free Memory", &g_freeMemDlgOpen, ImGuiWindowFlags_NoCollapse)) {
        if (!inst || !inst->loaded) {
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "No file loaded!");
            ImGui::End();
            return;
        }

        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Allocation Mode");
        ImGui::Separator();

        ImGui::RadioButton("New Section", &g_freeMemMode, 0);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Create a new PE section with the specified size.\nThis is the standard and safest method.");
        }
        ImGui::SameLine();
        ImGui::RadioButton("Code Cave", &g_freeMemMode, 1);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Find and use existing empty space (INT3/NOP padding).\nNo new section,but limited size.");
        }

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Parameters");
        ImGui::Separator();

        ImGui::Text("Size (bytes):");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(150);
        ImGui::InputText("##fms", g_freeMemSizeBuf, sizeof(g_freeMemSizeBuf));
        ImGui::SameLine();
        if (ImGui::SmallButton("256")) strcpy(g_freeMemSizeBuf, "256");
        ImGui::SameLine();
        if (ImGui::SmallButton("1K")) strcpy(g_freeMemSizeBuf, "1024");
        ImGui::SameLine();
        if (ImGui::SmallButton("4K")) strcpy(g_freeMemSizeBuf, "4096");

        if (g_freeMemMode == 0) {
            ImGui::Text("Section Name:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(150);
            ImGui::InputText("##fmn", g_freeMemNameBuf, sizeof(g_freeMemNameBuf));

            size_t nameLen = strlen(g_freeMemNameBuf);
            if (nameLen > 8) {
                ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "Name too long (max 8 chars)");
            }
        }

        ImGui::Spacing();
        ImGui::Separator();

        size_t reqSize = 0;
        try {
            std::string sizeStr = g_freeMemSizeBuf;
            if (sizeStr.find("0x") == 0 || sizeStr.find("0X") == 0) {
                reqSize = (size_t)strtoull(sizeStr.c_str(), nullptr, 16);
            }
            else {
                reqSize = (size_t)strtoull(sizeStr.c_str(), nullptr, 0);
            }
        }
        catch (...) {}

        if (g_freeMemMode == 0) {
            u64 newSectionVA = 0;
            if (!inst->pe.secs.empty()) {
                auto& lastSec = inst->pe.secs.back();
                u64 lastEnd = lastSec.va + lastSec.vSz;
                u64 alignment = 0x1000;
                newSectionVA = ((lastEnd + alignment - 1) / alignment) * alignment;
            }
            ImGui::Text("New section will be created at: %s%llX",
                g_showHexPrefix ? "0x" : "", inst->mem.base + newSectionVA);
            ImGui::Text("Size: %zu bytes (0x%zX)", reqSize, reqSize);
        }
        else {
            ImGui::Text("Scanning for code caves...");

            size_t largestCave = 0;
            u64 largestCaveAddr = 0;

            for (auto& sec : inst->pe.secs) {
                if (!(sec.chars & 0x20000000)) continue;
                u64 secStart = inst->mem.base + sec.va;
                u64 secEnd = secStart + sec.vSz;
                size_t currentCave = 0;
                u64 currentCaveStart = 0;

                for (u64 addr = secStart; addr < secEnd; addr++) {
                    if (inst->mem.InRange(addr)) {
                        u8 b = inst->mem.Read8(addr);
                        if (b == 0xCC || b == 0x90) {
                            if (currentCave == 0) currentCaveStart = addr;
                            currentCave++;
                        }
                        else {
                            if (currentCave > largestCave) {
                                largestCave = currentCave;
                                largestCaveAddr = currentCaveStart;
                            }
                            currentCave = 0;
                        }
                    }
                }
                if (currentCave > largestCave) {
                    largestCave = currentCave;
                    largestCaveAddr = currentCaveStart;
                }
            }

            if (largestCave > 0) {
                ImGui::TextColored(ImVec4(0.5f, 1, 0.5f, 1),
                    "Largest cave: %zu bytes at %s%llX",
                    largestCave, g_showHexPrefix ? "0x" : "", largestCaveAddr);
                if (reqSize > largestCave) {
                    ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1),
                        "Requested size (%zu) exceeds largest cave!", reqSize);
                }
            }
            else {
                ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "No suitable code caves found!");
            }
        }

        ImGui::Spacing();
        ImGui::Separator();

        bool canAllocate = reqSize > 0;
        if (g_freeMemMode == 0) {
            canAllocate = canAllocate && strlen(g_freeMemNameBuf) > 0 && strlen(g_freeMemNameBuf) <= 8;
        }

        if (!canAllocate) ImGui::BeginDisabled();
        if (ImGui::Button("Allocate", ImVec2(100, 0))) {
            if (g_freeMemMode == 0) {
                u64 newAddr = inst->pe.AddSection(g_freeMemNameBuf, reqSize, 0xE0000020);
                if (newAddr) {
                    inst->mem.Expand(reqSize);
                    for (size_t i = 0; i < reqSize; i++) {
                        if (inst->mem.InRange(newAddr + i)) {
                            inst->mem.Write8(newAddr + i, 0xCC);
                        }
                    }
                    g_lastAllocatedAddr = newAddr;
                    g_lastAllocatedSize = reqSize;
                    Log("Allocated section '%s' at %s%llX-%s%llX (%zu bytes)",
                        g_freeMemNameBuf,
                        g_showHexPrefix ? "0x" : "", newAddr,
                        g_showHexPrefix ? "0x" : "", newAddr + reqSize - 1, reqSize);
                    inst->viewAddr = newAddr;
                    inst->selAddr = newAddr;
                    g_disPreBufferValid = false;
                    g_freeMemDlgOpen = false;
                }
                else {
                    Log("Failed to allocate section!");
                }
            }
            else {
                // Find largest cave
                size_t largestCave = 0;
                u64 largestCaveAddr = 0;

                for (auto& sec : inst->pe.secs) {
                    if (!(sec.chars & 0x20000000)) continue;
                    u64 secStart = inst->mem.base + sec.va;
                    u64 secEnd = secStart + sec.vSz;
                    size_t currentCave = 0;
                    u64 currentCaveStart = 0;

                    for (u64 addr = secStart; addr < secEnd; addr++) {
                        if (inst->mem.InRange(addr)) {
                            u8 b = inst->mem.Read8(addr);
                            if (b == 0xCC || b == 0x90) {
                                if (currentCave == 0) currentCaveStart = addr;
                                currentCave++;
                            }
                            else {
                                if (currentCave > largestCave) {
                                    largestCave = currentCave;
                                    largestCaveAddr = currentCaveStart;
                                }
                                currentCave = 0;
                            }
                        }
                    }
                    if (currentCave > largestCave) {
                        largestCave = currentCave;
                        largestCaveAddr = currentCaveStart;
                    }
                }

                if (largestCave >= reqSize) {
                    g_lastAllocatedAddr = largestCaveAddr;
                    g_lastAllocatedSize = reqSize;
                    Log("Found code cave at %s%llX-%s%llX (%zu bytes available,using %zu)",
                        g_showHexPrefix ? "0x" : "", largestCaveAddr,
                        g_showHexPrefix ? "0x" : "", largestCaveAddr + largestCave - 1,
                        largestCave, reqSize);
                    inst->viewAddr = largestCaveAddr;
                    inst->selAddr = largestCaveAddr;
                    g_disPreBufferValid = false;
                    g_freeMemDlgOpen = false;
                }
                else {
                    Log("No code cave large enough! (need %zu,largest is %zu)", reqSize, largestCave);
                }
            }
        }
        if (!canAllocate) ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100, 0))) {
            g_freeMemDlgOpen = false;
        }

        if (g_lastAllocatedAddr != 0) {
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::TextColored(ImVec4(0.5f, 1, 0.5f, 1), "Last allocation:");
            ImGui::Text("  Base: %s%llX", g_showHexPrefix ? "0x" : "", g_lastAllocatedAddr);
            ImGui::Text("  End:  %s%llX", g_showHexPrefix ? "0x" : "", g_lastAllocatedAddr + g_lastAllocatedSize - 1);
            ImGui::Text("  Size: %llu bytes", (unsigned long long)g_lastAllocatedSize);

            if (ImGui::SmallButton("Go to Base")) {
                inst->viewAddr = g_lastAllocatedAddr;
                inst->selAddr = g_lastAllocatedAddr;
                g_disPreBufferValid = false;
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Copy Base")) {
                char buf[32];
                sprintf(buf, "%s%llX", g_showHexPrefix ? "0x" : "", g_lastAllocatedAddr);
                ImGui::SetClipboardText(buf);
            }
        }
    }
    ImGui::End();
}


// CONFIG SAVE/LOAD

static void SaveConfig() {
    std::ofstream f(CONFIG_FILE);
    if (!f) return;

    SaveThemeConfig(f);
    g_fonts.SaveConfig(f);

    f << "\n[Display]\n";
    f << "showModuleNames=" << (g_showModuleNames ? 1 : 0) << "\n";
    f << "showHexPrefix=" << (g_showHexPrefix ? 1 : 0) << "\n";
    f << "hexBytesPerRow=" << g_hexBytesPerRow << "\n";
    f << "hexScrollMode=" << g_hexScrollMode << "\n";
    f << "hexViewType=" << (int)g_hexViewType << "\n";
    f << "hexAutoRowBytes=" << (g_hexAutoRowBytes ? 1 : 0) << "\n";
    f << "useCustomBase=" << (g_useCustomBase ? 1 : 0) << "\n";
    f << "displayBase=" << g_displayBase << "\n";
    f << "disVisibleLines=" << g_disVisibleLines << "\n";

    f << "\n[Columns]\ncount=" << g_columnOrder.size() << "\n";
    for (size_t i = 0; i < g_columnOrder.size(); i++) {
        f << "col" << i << "_type=" << (int)g_columnOrder[i].type << "\n";
        f << "col" << i << "_width=" << g_columnOrder[i].width << "\n";
        f << "col" << i << "_visible=" << (g_columnOrder[i].visible ? 1 : 0) << "\n";
    }

    InstMgr.SaveSession(f);
    GUIMgr.SaveSession(f);

    f.close();
#ifdef MVP_NORMAL_FORM
    ui_form::FormShutdown();   // dock.ini otomatik kaydi
#endif
    GUI.SaveLayout("layout.cfg");
}

static void LoadConfig() {
    std::ifstream f(CONFIG_FILE);
    if (!f) return;

    std::map<std::string, std::string> cfg;
    std::string ln;
    while (std::getline(f, ln)) {
        if (ln.empty() || ln[0] == '[' || ln[0] == '#') continue;
        size_t eq = ln.find('=');
        if (eq != std::string::npos) {
            std::string k = ln.substr(0, eq), v = ln.substr(eq + 1);
            while (!k.empty() && k.back() == ' ') k.pop_back();
            while (!v.empty() && v[0] == ' ') v.erase(0, 1);
            cfg[k] = v;
        }
    }
    f.close();

    LoadThemeConfig(cfg);
    g_fonts.LoadConfig(cfg);

    try {
        // FIX (startup crash): one unreadable number used to throw out of this
        // block and silently skip everything after it. Worse, an unknown
        // column type from config.cfg was used as an array index (name table,
        // MIN_COL_WIDTH) and read out of bounds, so the app crashed on every
        // start until config.cfg was deleted by hand. Values that do not
        // parse keep their current value, the column type is limited to the
        // known types, the width to the range the UI allows.
        auto readInt = [](const std::map<std::string, std::string>& m, const std::string& key, int fallback) -> int {
            try { size_t used = 0; const int v = std::stoi(m.at(key), &used); return used > 0 ? v : fallback; }
            catch (...) { return fallback; }
        };
        auto readFloat = [](const std::map<std::string, std::string>& m, const std::string& key, float fallback) -> float {
            try {
                size_t used = 0;
                const float v = std::stof(m.at(key), &used);
                return (used > 0 && std::isfinite(v)) ? v : fallback;
            }
            catch (...) { return fallback; }
        };

        if (cfg.count("showModuleNames")) g_showModuleNames = (cfg["showModuleNames"] == "1");
        if (cfg.count("showHexPrefix")) g_showHexPrefix = (cfg["showHexPrefix"] == "1");
        if (cfg.count("hexBytesPerRow")) g_hexBytesPerRow = readInt(cfg, "hexBytesPerRow", g_hexBytesPerRow);
        if (cfg.count("hexScrollMode")) g_hexScrollMode = readInt(cfg, "hexScrollMode", g_hexScrollMode);
        if (cfg.count("hexViewType")) g_hexViewType = (HexViewType)std::clamp(readInt(cfg, "hexViewType", (int)g_hexViewType), 0, (int)HexViewType::Double);
        if (cfg.count("hexAutoRowBytes")) g_hexAutoRowBytes = (cfg["hexAutoRowBytes"] == "1");
        if (cfg.count("useCustomBase")) g_useCustomBase = (cfg["useCustomBase"] == "1");
        if (cfg.count("displayBase")) { try { g_displayBase = std::stoull(cfg["displayBase"]); } catch (...) {} }
        if (cfg.count("disVisibleLines")) g_disVisibleLines = readInt(cfg, "disVisibleLines", g_disVisibleLines);

        if (cfg.count("count")) {
            const int count = readInt(cfg, "count", 0);
            if (count == (int)g_columnOrder.size()) {
                for (int i = 0; i < count; i++) {
                    std::string p = "col" + std::to_string(i);
                    if (cfg.count(p + "_type")) {
                        const int t = std::clamp(readInt(cfg, p + "_type", (int)g_columnOrder[i].type), 0, (int)DisasmColumn::COUNT - 1);
                        g_columnOrder[i].type = (DisasmColumn)t;
                    }
                    if (cfg.count(p + "_width")) {
                        const int ti = (int)g_columnOrder[i].type;
                        g_columnOrder[i].width = std::clamp(readFloat(cfg, p + "_width", g_columnOrder[i].width), MIN_COL_WIDTH[ti], 500.0f);
                    }
                    if (cfg.count(p + "_visible")) g_columnOrder[i].visible = (cfg[p + "_visible"] == "1");
                    const char* names[] = { "Address","Bytes","Jump","Opcode","Comments" };
                    g_columnOrder[i].name = names[(int)g_columnOrder[i].type];
                }
            }
        }

        InstMgr.LoadSession(cfg);
        GUIMgr.LoadSession(cfg);
    }
    catch (...) {}

    g_hexBytesPerRow = std::clamp(g_hexBytesPerRow, 4, 64);
    g_hexScrollMode = std::clamp(g_hexScrollMode, 0, 1);
    g_disVisibleLines = std::clamp(g_disVisibleLines, 10, 200);
}

// END OF PART 1 - Continue in Part 2
// PART 2 - Tab Renderers, Dialogs, Setup, Main

// RenderImportsForInstance KALDIRILDI - Artık imports.h'dan geliyor (ImportParser::RenderImportsForInstance)


// RENDER SECTIONS FOR INSTANCE

// Helper: Parse sections from raw PE bytes in memory
static bool ParseSectionsFromProcessMemory(
    const u8* data,
    size_t dataSize,
    std::vector<SecInfo>& outSections,
    u64& outImageBase,
    u32& outImageSize,
    u32& outEntryPoint,
    bool& outIs64)
{
    outSections.clear();
    outImageBase = 0;
    outImageSize = 0;
    outEntryPoint = 0;
    outIs64 = false;

    if (!data || dataSize < sizeof(IMAGE_DOS_HEADER))
        return false;

    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(data);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return false;

    if ((size_t)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS32) > dataSize)
        return false;

    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(data + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return false;

    outIs64 = (nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC);

    WORD numSections = nt->FileHeader.NumberOfSections;
    auto secHeaders = IMAGE_FIRST_SECTION(nt);

    size_t secEnd = reinterpret_cast<const u8*>(secHeaders + numSections) - data;
    if (secEnd > dataSize)
        return false;

    if (outIs64) {
        auto nt64 = reinterpret_cast<const IMAGE_NT_HEADERS64*>(data + dos->e_lfanew);
        outImageBase = (u64)nt64->OptionalHeader.ImageBase;
        outImageSize = nt64->OptionalHeader.SizeOfImage;
        outEntryPoint = nt64->OptionalHeader.AddressOfEntryPoint;
    }
    else {
        auto nt32 = reinterpret_cast<const IMAGE_NT_HEADERS32*>(data + dos->e_lfanew);
        outImageBase = (u64)nt32->OptionalHeader.ImageBase;
        outImageSize = nt32->OptionalHeader.SizeOfImage;
        outEntryPoint = nt32->OptionalHeader.AddressOfEntryPoint;
    }

    for (WORD i = 0; i < numSections; i++) {
        SecInfo si = {};
        memcpy(si.name, secHeaders[i].Name, 8);
        si.name[8] = '\0';
        si.va = secHeaders[i].VirtualAddress;
        si.vSz = secHeaders[i].Misc.VirtualSize;
        si.raw = secHeaders[i].PointerToRawData;
        si.rawSz = secHeaders[i].SizeOfRawData;
        si.chars = secHeaders[i].Characteristics;
        outSections.push_back(si);
    }

    return true;
}

// Helper: Compute entropy for section analysis
static float ComputeSectionEntropy(const u8* data, size_t size) {
    if (!data || size == 0) return 0.0f;

    int freq[256] = {};
    for (size_t i = 0; i < size; i++) freq[data[i]]++;

    float entropy = 0.0f;
    for (int k = 0; k < 256; k++) {
        if (freq[k] > 0) {
            float p = (float)freq[k] / (float)size;
            entropy -= p * log2f(p);
        }
    }
    return entropy;
}

// Helper: Get section flags as string
static std::string GetSectionFlagsStr(u32 chars) {
    std::string s;
    if (chars & 0x20000000) s += "X";  // Execute
    if (chars & 0x40000000) s += "R";  // Read
    if (chars & 0x80000000) s += "W";  // Write
    if (chars & 0x00000020) s += "C";  // Code
    if (chars & 0x00000040) s += "I";  // Initialized data
    if (chars & 0x00000080) s += "U";  // Uninitialized data
    if (s.empty()) s = "-";
    return s;
}

// RENDER SECTIONS FOR INSTANCE - Updated with Process Support
static void RenderSectionsForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen();

    if (!inst) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "No instance bound to this slot");
        ImGui::Separator();
        ImGui::Text("Open a file to view sections.");
        return;
    }

    // Focus handling
    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
        SetPanelFocus(FOCUS_SECTIONS, inst);
    }

    // =========================================================================
    // PROCESS MODE
    // =========================================================================
    if (inst->type == InstanceType::Process) {
        if (!inst->hProcess) {
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "Process handle not available");
            ImGui::Text("PID: %lu", inst->pid);
            return;
        }

        ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1), "Process: %s", inst->name.c_str());
        ImGui::Text("PID: %lu | Modules: %zu", inst->pid, inst->processModules.size());
        ImGui::Separator();

        if (inst->processModules.empty()) {
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "No modules enumerated");
            if (ImGui::Button("Refresh Modules")) {
                InstMgr.RefreshProcessMemory(inst->id);
            }
            return;
        }

        // Cache for parsed sections per module
        static std::unordered_map<u64, std::vector<SecInfo>> sectionCache;
        static std::unordered_map<u64, bool> cacheValid;

        // Refresh button
        if (ImGui::Button("Refresh", ImVec2(70, 0))) {
            sectionCache.clear();
            cacheValid.clear();
            InstMgr.RefreshProcessMemory(inst->id);
        }
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "Click module to expand sections");
        ImGui::Separator();

        // Render each module
        for (size_t mi = 0; mi < inst->processModules.size(); mi++) {
            auto& mod = inst->processModules[mi];
            bool isMain = (mi == 0);

            ImGui::PushID((int)mi);

            // Module header color
            if (isMain) {
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.3f, 0.5f, 0.3f, 1));
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.4f, 0.6f, 0.4f, 1));
            }

            char header[256];
            sprintf(header, "%s%s  [0x%llX]  (%u KB)",
                isMain ? "[MAIN] " : "",
                mod.moduleName.c_str(),
                mod.baseAddr,
                mod.moduleSize / 1024);

            bool expanded = ImGui::CollapsingHeader(header,
                isMain ? ImGuiTreeNodeFlags_DefaultOpen : 0);

            if (isMain) {
                ImGui::PopStyleColor(2);
            }

            if (expanded) {
                ImGui::Indent(15);

                // Check cache or parse sections
                bool needsParse = !cacheValid[mod.baseAddr];
                std::vector<SecInfo>& sections = sectionCache[mod.baseAddr];

                if (needsParse) {
                    // Read PE header from process memory
                    std::vector<u8> headerBuf(8192, 0);
                    SIZE_T bytesRead = 0;

                    if (ReadProcessMemory(inst->hProcess, (LPCVOID)mod.baseAddr,
                        headerBuf.data(), headerBuf.size(), &bytesRead) && bytesRead > sizeof(IMAGE_DOS_HEADER)) {

                        u64 imgBase = 0;
                        u32 imgSize = 0, ep = 0;
                        bool is64 = false;

                        if (ParseSectionsFromProcessMemory(headerBuf.data(), bytesRead,
                            sections, imgBase, imgSize, ep, is64)) {
                            cacheValid[mod.baseAddr] = true;
                        }
                        else {
                            sections.clear();
                            cacheValid[mod.baseAddr] = true; // Mark as attempted
                        }
                    }
                    else {
                        sections.clear();
                        cacheValid[mod.baseAddr] = true;
                    }
                }

                if (sections.empty()) {
                    ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "Cannot read sections");
                }
                else {
                    // Section table header
                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1),
                        "%-8s  %-10s  %-10s  %-18s  %s",
                        "Name", "RVA", "Size", "VA", "Flags");
                    ImGui::Separator();

                    // Render sections
                    for (size_t si = 0; si < sections.size(); si++) {
                        auto& sec = sections[si];
                        u64 sectionVA = mod.baseAddr + sec.va;
                        std::string flags = GetSectionFlagsStr(sec.chars);

                        // Color by section type
                        ImVec4 color = ImVec4(0.8f, 0.8f, 0.8f, 1);
                        if (sec.chars & 0x20000000) color = ImVec4(0.4f, 0.8f, 1.0f, 1);      // Executable - Cyan
                        else if (sec.chars & 0x80000000) color = ImVec4(1.0f, 0.8f, 0.4f, 1); // Writable - Yellow
                        else if (sec.chars & 0x00000080) color = ImVec4(0.5f, 0.5f, 0.5f, 1); // Uninit - Gray

                        char secLine[256];
                        sprintf(secLine, "%-8s  %08X  %08X  %016llX  [%s]",
                            sec.name, sec.va, sec.vSz, sectionVA, flags.c_str());

                        ImGui::PushStyleColor(ImGuiCol_Text, color);

                        if (ImGui::Selectable(secLine, false) && !dop) {
                            // Navigate to section in disasm
                            inst->viewAddr = sectionVA;
                            inst->selAddr = sectionVA;
                            g_disPreBufferValid = false;
                            InstMgr.SetActiveInstance(inst->id);
                            int slot = GetSlotForInstance(inst->id);
                            if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
                            SetPanelFocus(FOCUS_DISASM, inst);
                        }

                        ImGui::PopStyleColor();

                        // Tooltip with details
                        if (ImGui::IsItemHovered()) {
                            ImGui::BeginTooltip();
                            ImGui::Text("Section: %s", sec.name);
                            ImGui::Text("RVA: 0x%08X", sec.va);
                            ImGui::Text("Virtual Address: 0x%llX", sectionVA);
                            ImGui::Text("Virtual Size: 0x%X (%u bytes)", sec.vSz, sec.vSz);
                            ImGui::Text("Raw Size: 0x%X (%u bytes)", sec.rawSz, sec.rawSz);
                            ImGui::Separator();
                            ImGui::Text("Characteristics: 0x%08X", sec.chars);
                            if (sec.chars & 0x00000020) ImGui::Text("  - CODE");
                            if (sec.chars & 0x00000040) ImGui::Text("  - INITIALIZED_DATA");
                            if (sec.chars & 0x00000080) ImGui::Text("  - UNINITIALIZED_DATA");
                            if (sec.chars & 0x20000000) ImGui::Text("  - EXECUTE");
                            if (sec.chars & 0x40000000) ImGui::Text("  - READ");
                            if (sec.chars & 0x80000000) ImGui::Text("  - WRITE");

                            // Compute entropy if hovering
                            if (sec.vSz > 0 && sec.vSz < 1024 * 1024) { // Limit to 1MB
                                std::vector<u8> secData(std::min((u32)65536, sec.vSz), 0);
                                SIZE_T secRead = 0;
                                if (ReadProcessMemory(inst->hProcess, (LPCVOID)sectionVA,
                                    secData.data(), secData.size(), &secRead) && secRead > 0) {
                                    float entropy = ComputeSectionEntropy(secData.data(), secRead);
                                    ImGui::Separator();
                                    ImGui::Text("Entropy: %.4f", entropy);
                                    if (entropy > 7.5f) ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "[HIGH - packed/encrypted?]");
                                    else if (entropy < 1.0f) ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "[LOW - padding/empty]");
                                }
                            }
                            ImGui::EndTooltip();
                        }
                    }
                }

                ImGui::Unindent(15);
            }

            ImGui::PopID();
        }
        return;
    }

    // =========================================================================
    // FILE MODE (existing code)
    // =========================================================================
    if (!inst->loaded) {
        ImGui::Text("Instance not loaded");
        return;
    }

    ImGui::Text("File: %s", inst->name.c_str());
    ImGui::Text("Base: 0x%llX | Size: 0x%llX | %s",
        inst->mem.base, (unsigned long long)inst->mem.data.size(),
        inst->pe.is64 ? "64-bit" : "32-bit");
    ImGui::Separator();

    for (size_t si = 0; si < inst->pe.secs.size(); si++) {
        auto& s = inst->pe.secs[si];
        ImGui::PushID((int)si);

        // Section flags string
        std::string flags = GetSectionFlagsStr(s.chars);

        // Color by section type
        ImVec4 color = ImVec4(0.8f, 0.8f, 0.8f, 1);
        if (s.chars & 0x20000000) color = ImVec4(0.4f, 0.8f, 1.0f, 1);      // Executable
        else if (s.chars & 0x80000000) color = ImVec4(1.0f, 0.8f, 0.4f, 1); // Writable
        else if (s.chars & 0x00000080) color = ImVec4(0.5f, 0.5f, 0.5f, 1); // Uninit

        char buf[128];
        sprintf(buf, "%-8s  %s%08X  (0x%X)  [%s]",
            s.name,
            g_showHexPrefix ? "0x" : "",
            s.va, s.vSz, flags.c_str());

        ImGui::PushStyleColor(ImGuiCol_Text, color);

        if (ImGui::Selectable(buf) && !dop) {
            char lbl[32];
            sprintf(lbl, "Section %s", s.name);
            inst->viewAddr = inst->mem.base + s.va;
            inst->selAddr = inst->viewAddr;
            g_disPreBufferValid = false;
            InstMgr.SetActiveInstance(inst->id);
            int slot = GetSlotForInstance(inst->id);
            if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
            SetPanelFocus(FOCUS_DISASM, inst);
        }

        ImGui::PopStyleColor();

        // Tooltip
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("Section: %s", s.name);
            ImGui::Text("Virtual Address: 0x%llX", inst->mem.base + s.va);
            ImGui::Text("Virtual Size: 0x%X (%u bytes)", s.vSz, s.vSz);
            ImGui::Text("Raw Offset: 0x%X", s.raw);
            ImGui::Text("Raw Size: 0x%X (%u bytes)", s.rawSz, s.rawSz);
            ImGui::Separator();
            ImGui::Text("Characteristics: 0x%08X", s.chars);
            if (s.chars & 0x00000020) ImGui::Text("  - CODE");
            if (s.chars & 0x00000040) ImGui::Text("  - INITIALIZED_DATA");
            if (s.chars & 0x00000080) ImGui::Text("  - UNINITIALIZED_DATA");
            if (s.chars & 0x20000000) ImGui::Text("  - EXECUTE");
            if (s.chars & 0x40000000) ImGui::Text("  - READ");
            if (s.chars & 0x80000000) ImGui::Text("  - WRITE");

            // Entropy for file sections
            if (s.rawSz > 0 && s.raw + s.rawSz <= inst->pe.raw.size()) {
                float entropy = ComputeSectionEntropy(inst->pe.raw.data() + s.raw, s.rawSz);
                ImGui::Separator();
                ImGui::Text("Entropy: %.4f", entropy);
                if (entropy > 7.5f) ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "[HIGH - packed/encrypted?]");
                else if (entropy < 1.0f) ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "[LOW - padding/empty]");
            }
            ImGui::EndTooltip();
        }

        ImGui::PopID();
    }
}

// RENDER STRINGS FOR INSTANCE

static void RenderStringsForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen();

    if (!inst) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "No instance bound to this slot");
        return;
    }

    // Focus handling
    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
        SetPanelFocus(FOCUS_STRINGS, inst);
    }

    if (!inst->loaded) {
        ImGui::Text("Instance not loaded");
        return;
    }

    ImGui::Text("Instance: %s", inst->name.c_str());

    if (ImGui::Button("Rescan", ImVec2(70, 0))) {
        inst->stringStorage.ScanExistingStrings(inst->pe, inst->mem);
        Log("Rescanned strings: found %zu", inst->stringStorage.entries.size());
    }
    ImGui::SameLine();
    ImGui::Text("%zu strings", inst->stringStorage.entries.size());
    ImGui::Separator();

    ImGui::BeginChild("##strings", ImVec2(0, 0), true);
    for (size_t i = 0; i < inst->stringStorage.entries.size(); i++) {
        auto& e = inst->stringStorage.entries[i];
        if (!e.valid) continue;

        ImGui::PushID((int)i);
        char buf[512];
        std::string displayStr = e.content;
        if (displayStr.length() > 50) displayStr = displayStr.substr(0, 50) + "...";
        sprintf(buf, "%s%llX: \"%s\"", g_showHexPrefix ? "0x" : "", e.addr, displayStr.c_str());

        if (e.wasExisting) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.8f, 0.5f, 1));
        }
        else {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.5f, 1));
        }

        if (ImGui::Selectable(buf) && !dop) {
            inst->viewAddr = e.addr;
            inst->selAddr = e.addr;
            g_disPreBufferValid = false;
            InstMgr.SetActiveInstance(inst->id);
            int slot = GetSlotForInstance(inst->id);
            if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
            SetPanelFocus(FOCUS_DISASM, inst);
        }

        ImGui::PopStyleColor();
        ImGui::PopID();
    }
    ImGui::EndChild();
}

// Process belleğinden disassembly - bunu RenderDisasmForInstance içinde kullan
static std::vector<DisLine> DisasmFromProcess(InstanceInfo* inst, u64 startAddr, int maxLines) {
    std::vector<DisLine> result;
    if (!inst || inst->type != InstanceType::Process || !inst->hProcess) {
        return result;
    }

    // Önce belleği oku
    size_t bufSize = maxLines * 15 + 256;// Her instruction max 15 byte
    std::vector<u8> buf(bufSize, 0);

    SIZE_T bytesRead = 0;
    if (!ReadProcessMemory(inst->hProcess, (LPCVOID)startAddr, buf.data(), bufSize, &bytesRead)) {
        return result;
    }

    // Disassemble
    u64 addr = startAddr;
    size_t offset = 0;

    while (offset < bytesRead && (int)result.size() < maxLines) {
        DisLine line;
        line.addr = addr;

        // Zeroize
        memset(line.bytes, 0, sizeof(line.bytes));
        line.len = 0;
        line.mn = "";
        line.op = "";
        line.sym = "";
        line.target = 0;
        line.memTarget = 0;
        line.hasMemTarget = false;
        line.isCall = false;
        line.isJmp = false;
        line.isCond = false;
        line.isRet = false;

        // Disassemble single instruction
        int len = inst->dis.DisasmOne(buf.data() + offset, bytesRead - offset, addr, line);

        if (len <= 0) {
            // Invalid instruction
            line.len = 1;
            line.bytes[0] = buf[offset];
            line.mn = "db";
            char hex[8];
            sprintf(hex, "%02Xh", buf[offset]);
            line.op = hex;
            len = 1;
        }

        // Copy bytes
        for (int i = 0; i < len && i < 15; i++) {
            line.bytes[i] = buf[offset + i];
        }
        line.len = len;

        // Symbol lookup
        if (line.target) {
            std::string sym = inst->syms.Resolve(line.target);
            if (!sym.empty()) line.sym = sym;
        }

        result.push_back(line);
        addr += len;
        offset += len;
    }

    return result;
}


// RENDER DISASM FOR INSTANCE

static void RenderDisasmForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen();

    if (!inst) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "No instance bound to this slot");
        ImGui::Separator();
        ImGui::TextWrapped("Open a file or attach a process to view disassembly.");
        ImGui::Spacing();
        if (ImGui::Button("Open File...", ImVec2(120, 0))) {
            // FIX (crash after file open): do not open the file from inside
            // this button - the modal dialog plus instance/tab creation used
            // to run while this very frame was half-drawn (g_afterFrame).
            RunAfterFrame([] { DoOpen(); });
        }
        ImGui::SameLine();
        if (ImGui::Button("Attach Process...", ImVec2(120, 0))) {
            g_newInstanceDlgOpen = true;
        }
        return;
    }

    if (!inst->loaded) {
        if (inst->type == InstanceType::Process) {
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "Process memory not readable");
            ImGui::Text("PID: %lu", inst->pid);
            if (inst->hProcess) {
                ImGui::TextColored(ImVec4(0.5f, 1, 0.5f, 1), "Handle: Open");
                ImGui::Text("Try refreshing or check permissions.");
                if (ImGui::Button("Retry Load")) {
                    InstMgr.RefreshProcessMemory(inst->id);
                }
            }
            ImGui::Separator();
            ImGui::TextWrapped("The process module could not be loaded for disassembly.");
        }
        else {
            ImGui::Text("Load a file to view disassembly");
        }
        return;
    }

    ImVec2 reg = ImGui::GetContentRegionAvail();
    float sbw = 18, cw = reg.x - sbw - 4;

    ImGui::PushAllowKeyboardFocus(false);
    ImGui::BeginChild("##dc", ImVec2(cw, 0), true,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoNav);

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && g_resizingColumn < 0 && !dop) {
        SetPanelFocus(FOCUS_DISASM, inst);
    }

    // Enhanced focus check
    bool isFoc = ShouldHandleKeyboard(FOCUS_DISASM, inst) && !dop;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
    // FIX (null-font crash): if the font files are missing, the Mono font is
    // null and every CalcTextSizeA on it crashed. Fall back to the built-in
    // font so the tab renders instead of taking the app down.
    ImFont* fn = GetDisasmFont();
    if (!fn) fn = ImGui::GetFont();
    ImFont* fb = GetDisasmFontBold();
    if (!fb) fb = ImGui::GetFont();
    float fs = GetDisasmFontSize();

    // Info bar
    float ibh = 24;
    {
        ImU32 ibg = (g_themeMode == ThemeMode::Dark) ? IM_COL32(25, 30, 40, 255) : IM_COL32(220, 225, 235, 255);
        ImU32 ibd = (g_themeMode == ThemeMode::Dark) ? IM_COL32(50, 60, 80, 255) : IM_COL32(190, 195, 205, 255);
        ImVec2 imi = wp, ima(wp.x + cw - 4, wp.y + ibh);
        dl->AddRectFilled(imi, ima, ibg);
        dl->AddLine(ImVec2(imi.x, ima.y), ImVec2(ima.x, ima.y), ibd);

        std::string is = "Disasm - ";

        // Process mode için farklı format
        if (inst->type == InstanceType::Process) {
            char addrBuf[64];
            sprintf(addrBuf, "%s%llX", g_showHexPrefix ? "0x" : "", inst->viewAddr);
            is += addrBuf;

            // Hangi modülde olduğunu bul
            for (auto& mod : inst->processModules) {
                if (inst->viewAddr >= mod.baseAddr && inst->viewAddr < mod.baseAddr + mod.moduleSize) {
                    is += " [" + mod.moduleName + "]";
                    break;
                }
            }
        }
        else {
            is += g_showModuleNames ?
                FormatAddressWithModule(inst->viewAddr, true, inst) :
                FormatDisplayAddress(inst->viewAddr, inst->pe.is64, inst);
        }

        char mi[128];
        if (inst->type == InstanceType::Process) {
            sprintf(mi, " | %s (PID:%lu): %s%llX-%s%llX",
                inst->shortName.c_str(),
                inst->pid,
                g_showHexPrefix ? "0x" : "", inst->processBaseAddr,
                g_showHexPrefix ? "0x" : "", inst->processBaseAddr + inst->processImageSize);
        }
        else {
            sprintf(mi, " | %s: %s%llX-%s%llX", inst->shortName.c_str(),
                g_showHexPrefix ? "0x" : "", g_useCustomBase ? g_displayBase : inst->mem.base,
                g_showHexPrefix ? "0x" : "", (g_useCustomBase ? g_displayBase : inst->mem.base) + inst->mem.data.size());
        }
        is += mi;

        dl->AddText(fn, fs, ImVec2(wp.x + 8, wp.y + (ibh - fs) / 2), g_colors.Text, is.c_str());
    }

    float hh = 26, thh = ibh + hh, lh = fs + 4, ah = reg.y - thh - 8;
    int actualVisibleLines = std::max((int)(ah / lh), 10);
    int bufferLines = std::max(actualVisibleLines + 10, g_disVisibleLines);
    int vl = actualVisibleLines;

    // Get disasm lines - Process veya File moduna göre
    std::vector<DisLine> ls;

    if (inst->type == InstanceType::Process && inst->hProcess) {
        // Process modunda direkt bellekten oku ve disassemble et
        ls = DisasmFromProcess(inst, inst->viewAddr, bufferLines);
    }
    else {
        // File modunda normal pre-buffer kullan
        ls = GetDisasmLinesWithPreBuffer(inst, inst->viewAddr, bufferLines);
    }

    g_disLines = ls;
    CalculateBranchLines(ls, vl, inst->selAddr);

    // Calculate jump column width
    float jlw = 80;
    if (g_maxBranchLane > 0) jlw = std::max(jlw, (g_maxBranchLane + 2) * 8.0f + 10);
    for (auto& col : g_columnOrder)
        if (col.type == DisasmColumn::Jump) { col.width = std::max(col.width, jlw); break; }

    RenderColumnHeaders(dl, ImVec2(wp.x, wp.y + ibh), cw - 4, hh, jlw);
    ImVec2 cs(wp.x, wp.y + thh);

    // Keyboard handling - ONLY if this panel is focused
    if (isFoc && g_resizingColumn < 0) {
        bool sh = io.KeyShift;
        int si = FindLineIndex(ls, inst->selAddr);

        if (IsKeyPressedManual(ImGuiKey_LeftArrow)) {
            if (inst->viewAddr > 0) inst->viewAddr--;
            g_disPreBufferValid = false;
        }
        if (IsKeyPressedManual(ImGuiKey_RightArrow)) {
            inst->viewAddr++;
            g_disPreBufferValid = false;
        }
        if (IsKeyPressedManual(ImGuiKey_UpArrow)) {
            u64 pa = GetPreviousInstructionAddress(inst, inst->selAddr);
            if (sh) {
                if (g_selectedAddrs.empty()) {
                    g_selectedAddrs.insert(inst->selAddr);
                    g_selectedAddrs.insert(pa);
                }
                else {
                    u64 maxAddr = *g_selectedAddrs.rbegin();
                    if (maxAddr == inst->selAddr && g_selectedAddrs.size() > 1)
                        g_selectedAddrs.erase(maxAddr);
                    else
                        g_selectedAddrs.insert(pa);
                }
            }
            else {
                g_selectedAddrs.clear();
            }
            inst->selAddr = pa;

            if (inst->selAddr < inst->viewAddr) {
                inst->viewAddr = inst->selAddr;
                g_disPreBufferValid = false;
            }
        }
        if (IsKeyPressedManual(ImGuiKey_DownArrow)) {
            si = FindLineIndex(ls, inst->selAddr);
            if (si >= 0 && si + 1 < (int)ls.size()) {
                u64 nextAddr = ls[si + 1].addr;
                if (sh) {
                    if (g_selectedAddrs.empty()) {
                        g_selectedAddrs.insert(inst->selAddr);
                        g_selectedAddrs.insert(nextAddr);
                    }
                    else {
                        u64 minAddr = *g_selectedAddrs.begin();
                        if (minAddr == inst->selAddr && g_selectedAddrs.size() > 1)
                            g_selectedAddrs.erase(minAddr);
                        else
                            g_selectedAddrs.insert(nextAddr);
                    }
                }
                else {
                    g_selectedAddrs.clear();
                }
                inst->selAddr = nextAddr;

                int newSi = FindLineIndex(ls, inst->selAddr);
                if (newSi >= actualVisibleLines - 2 && ls.size() > 1) {
                    inst->viewAddr = ls[1].addr;
                    g_disPreBufferValid = false;
                }
            }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_PageUp, false)) {
            for (int i = 0; i < actualVisibleLines - 2; i++)
                inst->viewAddr = GetPreviousInstructionAddress(inst, inst->viewAddr);
            inst->selAddr = inst->viewAddr;
            g_selectedAddrs.clear();
            g_disPreBufferValid = false;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_PageDown, false)) {
            if (ls.size() > (size_t)(actualVisibleLines - 2))
                inst->viewAddr = ls[actualVisibleLines - 2].addr;
            inst->selAddr = inst->viewAddr;
            g_selectedAddrs.clear();
            g_disPreBufferValid = false;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
            int i = FindLineIndex(ls, inst->selAddr);
            if (i >= 0) {
                auto& l = ls[i];
                u64 t = l.target ? l.target : (l.hasMemTarget ? l.memTarget : 0);
                if (t) {
                    char lb[64];
                    sprintf(lb, "%s %s%llX", l.mn.c_str(), g_showHexPrefix ? "0x" : "", t);
                    NavGotoWithSource(l.addr, t, lb, true, false, inst);
                }
            }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_F2, false)) {
            int i = FindLineIndex(ls, inst->selAddr);
            if (i >= 0) {
                g_editAddr = ls[i].addr;
                sprintf(g_editBuf, "%s %s", ls[i].mn.c_str(), ls[i].op.c_str());
                g_editOpen = true;
            }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Backspace, false)) {
            NavBackDisasm();
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_C, false)) {
            if (!g_selectedAddrs.empty()) {
                g_copyFrom = *g_selectedAddrs.begin();
                g_copyTo = *g_selectedAddrs.rbegin();
            }
            else {
                g_copyFrom = g_copyTo = inst->selAddr;
            }
            sprintf(g_copyFromBuf, "%llX", g_copyFrom);
            sprintf(g_copyToBuf, "%llX", g_copyTo);
            g_copyOpen = true;
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_X, false)) {
            if (inst->refsBuilt && inst->refs.HasRefsTo(inst->selAddr)) {
                g_refsPopupAddr = inst->selAddr;
                g_refsPopupList = inst->refs.FindTo(inst->selAddr);
                g_refsPopupOpen = true;
            }
        }
    }

    // Mouse wheel
    if (ImGui::IsWindowHovered() && g_resizingColumn < 0 && !dop) {
        float w = io.MouseWheel;
        if (w != 0) {
            if (w > 0) {
                for (int i = 0; i < (int)(w * 3); i++)
                    inst->viewAddr = GetPreviousInstructionAddress(inst, inst->viewAddr);
            }
            else {
                int sl = (int)(-w * 3);
                if (sl < (int)ls.size())
                    inst->viewAddr = ls[sl].addr;
            }
            g_disPreBufferValid = false;
        }
    }

    // Calculate column positions
    g_instrYPositions.clear();
    std::map<DisasmColumn, float> cx;
    float x = wp.x;
    for (auto& col : g_columnOrder) {
        if (!col.visible) continue;
        cx[col.type] = x;
        float w = col.width;
        if (col.type == DisasmColumn::Jump) w = std::max(w, jlw);
        x += w;
    }

    // Adres geçerliliğini kontrol eden lambda
    auto IsAddrValid = [inst](u64 addr) -> bool {
        if (inst->type == InstanceType::Process) {
            // Process modunda - herhangi bir yüklenmiş modülde mi?
            for (auto& mod : inst->processModules) {
                if (addr >= mod.baseAddr && addr < mod.baseAddr + mod.moduleSize)
                    return true;
            }
            return false;
        }
        return inst->mem.InRange(addr);
    };

    // Render lines
    int rl = 0;
    float cy = cs.y;

    for (size_t li = 0; li < ls.size() && rl < vl; li++) {
        auto& l = ls[li];
        bool sel = (l.addr == inst->selAddr) || g_selectedAddrs.count(l.addr);
        bool va = IsAddrValid(l.addr);

        // Render refs to this address (sadece File modunda refs built ise)
        if (inst->type == InstanceType::File && inst->refsBuilt && inst->refs.HasRefsTo(l.addr)) {
            auto refs = inst->refs.FindTo(l.addr);
            int mx = 3, rs = std::min((int)refs.size(), mx), ex = (int)refs.size() - mx;
            float rsx = cx.count(DisasmColumn::Address) ? cx[DisasmColumn::Address] : wp.x;

            for (int ri = 0; ri < rs && rl < vl; ri++) {
                auto& r = refs[ri];
                ImVec2 rls(rsx, cy), rle(wp.x + cw - 4, cy + lh);
                if (rl % 2 == 1) dl->AddRectFilled(rls, rle, g_colors.BackgroundAlt);
                char rb[128];
                sprintf(rb, "<- %s (%s%llX)", RefInfo::TypeStr(r.type), g_showHexPrefix ? "0x" : "", r.src);
                dl->AddText(fn, fs, ImVec2(rsx + 20, cy + (lh - fs) / 2), g_colors.Green, rb);

                if (ImGui::IsMouseHoveringRect(rls, rle) && !dop) {
                    dl->AddRectFilled(rls, rle, IM_COL32(60, 80, 60, 100));
                    if (ImGui::IsMouseClicked(0)) {
                        char lb[64];
                        sprintf(lb, "%s->%s%llX", RefInfo::TypeStr(r.type), g_showHexPrefix ? "0x" : "", l.addr);
                        NavGotoWithSwitch(r.src, lb, true, false, inst);
                        SetPanelFocus(FOCUS_DISASM, inst);
                    }
                }
                rl++;
                cy += lh;
            }

            if (ex > 0 && rl < vl) {
                ImVec2 mls(rsx, cy), mle(wp.x + cw - 4, cy + lh);
                char mb[64];
                sprintf(mb, "<- ... (%d more)", ex);
                dl->AddText(fn, fs, ImVec2(rsx + 20, cy + (lh - fs) / 2), g_colors.TextMuted, mb);

                if (ImGui::IsMouseHoveringRect(mls, mle) && !dop) {
                    dl->AddRectFilled(mls, mle, IM_COL32(60, 80, 60, 100));
                    if (ImGui::IsMouseClicked(0)) {
                        g_refsPopupAddr = l.addr;
                        g_refsPopupList = refs;
                        g_refsPopupOpen = true;
                    }
                }
                rl++;
                cy += lh;
            }
            if (rl >= vl) break;
        }

        g_instrYPositions[l.addr] = cy + lh / 2;
        float lsx = cx.empty() ? wp.x : cx.begin()->second;

        // Selection highlight
        if (sel) {
            ImVec2 smi(lsx, cy), sma(wp.x + cw - 4, cy + lh);
            dl->AddRectFilled(smi, sma, g_colors.Selection);
            dl->AddLine(ImVec2(lsx, cy), ImVec2(lsx, cy + lh), g_colors.SelectionBorder, 2);
        }
        else if (rl % 2 == 1) {
            dl->AddRectFilled(ImVec2(lsx, cy), ImVec2(wp.x + cw - 4, cy + lh), g_colors.BackgroundAlt);
        }

        float ty = cy + (lh - fs) / 2;

        // Render columns
        for (auto& cc : g_columnOrder) {
            if (!cc.visible || cx.find(cc.type) == cx.end()) continue;
            float xx = cx[cc.type], ww = cc.width;
            if (cc.type == DisasmColumn::Jump) ww = std::max(ww, jlw);

            switch (cc.type) {
            case DisasmColumn::Address: {
                std::string as;
                if (inst->type == InstanceType::Process) {
                    char buf[32];
                    if (inst->is64bit)
                        sprintf(buf, "%s%016llX", g_showHexPrefix ? "0x" : "", l.addr);
                    else
                        sprintf(buf, "%s%08llX", g_showHexPrefix ? "0x" : "", l.addr);
                    as = buf;
                }
                else {
                    as = g_showModuleNames && va ?
                        FormatAddressWithModule(l.addr, true, inst) :
                        FormatDisplayAddress(l.addr, inst->pe.is64, inst);
                }
                dl->PushClipRect(ImVec2(xx, cy), ImVec2(xx + ww - 4, cy + lh), true);
                dl->AddText(fn, fs, ImVec2(xx + 4, ty), g_colors.White, as.c_str());
                dl->PopClipRect();
                dl->AddLine(ImVec2(xx + ww, cy), ImVec2(xx + ww, cy + lh), g_colors.Border);
                break;
            }
            case DisasmColumn::Bytes: {
                dl->PushClipRect(ImVec2(xx, cy), ImVec2(xx + ww - 4, cy + lh), true);
                if (!va || l.mn == "??") {
                    dl->AddText(fn, fs, ImVec2(xx + 4, ty), g_colors.Gray, "??");
                }
                else {
                    char bs[40] = { 0 };
                    for (int i = 0; i < l.len && i < 8; i++)
                        sprintf(bs + i * 3, "%02X ", l.bytes[i]);
                    if (l.len > 8) strcat(bs, "...");
                    dl->AddText(fn, fs, ImVec2(xx + 4, ty), g_colors.White, bs);
                }
                dl->PopClipRect();
                dl->AddLine(ImVec2(xx + ww, cy), ImVec2(xx + ww, cy + lh), g_colors.Border);
                break;
            }
            case DisasmColumn::Jump: {
                if (va && (l.isJmp || l.isCall || l.isCond)) {
                    u64 tgt = l.target ? l.target : (l.hasMemTarget ? l.memTarget : 0);
                    if (tgt) {
                        bool tv = false;
                        for (auto& bl : g_branchLines)
                            if (bl.srcAddr == l.addr) { tv = true; break; }
                        if (!tv) {
                            ImU32 ac = l.isCall ? g_colors.Green : (l.isCond ? g_colors.Red : g_colors.Orange);
                            float ax = xx + ww - 10, ay = cy + lh / 2;
                            if (tgt > l.addr)
                                dl->AddTriangleFilled(ImVec2(ax, ay + 5), ImVec2(ax - 5, ay - 2), ImVec2(ax + 5, ay - 2), ac);
                            else
                                dl->AddTriangleFilled(ImVec2(ax, ay - 5), ImVec2(ax - 5, ay + 2), ImVec2(ax + 5, ay + 2), ac);
                        }
                    }
                }
                dl->AddLine(ImVec2(xx + ww, cy), ImVec2(xx + ww, cy + lh), g_colors.Border);
                break;
            }
            case DisasmColumn::Opcode: {
                dl->PushClipRect(ImVec2(xx, cy), ImVec2(xx + ww - 4, cy + lh), true);
                if (!va || l.mn == "??") {
                    dl->AddText(fn, fs, ImVec2(xx + 4, ty), g_colors.Gray, "??");
                }
                else {
                    float ox = xx + 4;
                    ImU32 mc = g_colors.White;
                    if (l.mn == "??" || l.mn == "db") mc = g_colors.Gray;
                    else if (l.isCall) mc = g_colors.White;
                    else if (l.isJmp && !l.isCond) mc = g_colors.Green;
                    else if (l.isCond) mc = g_colors.Red;
                    else if (l.isRet) mc = g_colors.Red;
                    else if (l.mn == "push" || l.mn == "pop") mc = g_colors.Cyan;
                    else if (l.mn == "nop") mc = g_colors.Gray;

                    dl->AddText(fb, fs, ImVec2(ox, ty), mc, l.mn.c_str());
                    ImVec2 msz = fb->CalcTextSizeA(fs, FLT_MAX, 0, l.mn.c_str());
                    float tw = 60;
                    if (l.mn.length() > 6) tw = 80;
                    float opx = ox + std::max(msz.x + 8, tw);

                    std::string ops = g_showModuleNames ?
                        FormatOperandWithModule(l.op, l.target, l.memTarget, inst) : l.op;
                    if (!ops.empty()) {
                        auto tks = ParseOperandTokens(ops, g_showModuleNames);
                        float dx = opx;
                        for (auto& tk : tks) {
                            ImVec2 tsz = fn->CalcTextSizeA(fs, FLT_MAX, 0, tk.text.c_str());
                            dl->AddText(fn, fs, ImVec2(dx, ty), tk.color, tk.text.c_str());
                            dx += tsz.x;
                        }
                    }
                }
                dl->PopClipRect();
                dl->AddLine(ImVec2(xx + ww, cy), ImVec2(xx + ww, cy + lh), g_colors.Border);
                break;
            }
            case DisasmColumn::Comments: {
                if (va && l.mn != "??") {
                    std::string cs2;

                    // Process modunda string detection farklı çalışır
                    if ((l.mn == "mov" || l.mn == "lea" || l.mn == "push") && (l.target || l.memTarget)) {
                        u64 strAddr = l.target ? l.target : l.memTarget;

                        if (inst->type == InstanceType::Process && inst->hProcess) {
                            // Process'ten string oku
                            char strBuf[128] = { 0 };
                            SIZE_T bytesRead = 0;
                            if (ReadProcessMemory(inst->hProcess, (LPCVOID)strAddr, strBuf, 127, &bytesRead) && bytesRead > 0) {
                                // ASCII string mi kontrol et
                                bool isStr = true;
                                int validLen = 0;
                                for (int si = 0; si < (int)bytesRead && strBuf[si]; si++) {
                                    if (strBuf[si] < 32 || strBuf[si] > 126) {
                                        if (strBuf[si] != '\t' && strBuf[si] != '\n' && strBuf[si] != '\r') {
                                            isStr = false;
                                            break;
                                        }
                                    }
                                    validLen++;
                                }
                                if (isStr && validLen >= 3) {
                                    std::string s = strBuf;
                                    if (s.length() > 40) s = s.substr(0, 40) + "...";
                                    cs2 = "\"" + s + "\"";
                                }
                            }
                        }
                        else {
                            std::string s = DetectStringAtAddress(inst->mem, strAddr);
                            if (!s.empty()) {
                                if (s.length() > 40) s = s.substr(0, 40) + "...";
                                cs2 = "\"" + s + "\"";
                            }
                        }
                    }

                    if (cs2.empty() && !l.sym.empty() && l.sym != l.op) cs2 = l.sym;
                    if (!cs2.empty()) {
                        dl->PushClipRect(ImVec2(xx, cy), ImVec2(wp.x + cw - 4, cy + lh), true);
                        dl->AddText(fn, fs, ImVec2(xx + 4, ty), g_colors.White, cs2.c_str());
                        dl->PopClipRect();
                    }
                }
                break;
            }
            default: break;
            }
        }

        // Mouse interaction
        ImVec2 lmi(lsx, cy), lma(wp.x + cw - 4, cy + lh);
        if (ImGui::IsMouseHoveringRect(lmi, lma) && g_resizingColumn < 0 && !dop) {
            if (ImGui::IsMouseClicked(0)) {
                if (io.KeyShift && inst->selAddr != l.addr) {
                    u64 anchor = inst->selAddr;
                    u64 st = std::min(anchor, l.addr);
                    u64 en = std::max(anchor, l.addr);
                    g_selectedAddrs.clear();

                    // Range selection - Process modunda farklı
                    if (inst->type == InstanceType::Process) {
                        auto rangeLines = DisasmFromProcess(inst, st, 100);
                        for (auto& rl2 : rangeLines) {
                            if (rl2.addr >= st && rl2.addr <= en)
                                g_selectedAddrs.insert(rl2.addr);
                            if (rl2.addr > en) break;
                        }
                    }
                    else {
                        auto rangeLines = inst->dis.DisasmRange(inst->mem, st, en + 16);
                        for (auto& rl2 : rangeLines) {
                            if (rl2.addr >= st && rl2.addr <= en)
                                g_selectedAddrs.insert(rl2.addr);
                            if (rl2.addr > en) break;
                        }
                    }
                }
                else if (io.KeyCtrl) {
                    if (g_selectedAddrs.count(l.addr))
                        g_selectedAddrs.erase(l.addr);
                    else
                        g_selectedAddrs.insert(l.addr);
                    inst->selAddr = l.addr;
                }
                else {
                    g_selectedAddrs.clear();
                    inst->selAddr = l.addr;
                }
                SetPanelFocus(FOCUS_DISASM, inst);
            }
            if (ImGui::IsMouseDoubleClicked(0)) {
                g_editAddr = l.addr;
                sprintf(g_editBuf, "%s %s", l.mn.c_str(), l.op.c_str());
                g_editOpen = true;
            }
        }

        rl++;
        cy += lh;
    }

    // Draw branch lines
    float jcx = 0;
    for (auto& col : g_columnOrder)
        if (col.type == DisasmColumn::Jump && col.visible) { jcx = cx[DisasmColumn::Jump]; break; }

    if (jcx > 0) {
        float ejw = jlw;
        for (auto& col : g_columnOrder)
            if (col.type == DisasmColumn::Jump) { ejw = std::max(col.width, jlw); break; }

        for (auto& bl : g_branchLines) {
            auto si = g_instrYPositions.find(bl.srcAddr), di = g_instrYPositions.find(bl.dstAddr);
            if (si == g_instrYPositions.end() || di == g_instrYPositions.end()) continue;
            float sy = si->second, dy = di->second;
            float ls2 = 8, as2 = 4;
            float lx = jcx + ejw - (bl.lane + 1) * ls2 - 4;
            float sx = jcx + ejw - 2;
            float th = bl.isSelected ? 2.5f : 1.5f;

            dl->AddLine(ImVec2(sx, sy), ImVec2(lx, sy), bl.color, th);
            dl->AddLine(ImVec2(lx, sy), ImVec2(lx, dy), bl.color, th);
            dl->AddLine(ImVec2(lx, dy), ImVec2(sx, dy), bl.color, th);
            dl->AddTriangleFilled(ImVec2(sx, dy), ImVec2(sx - as2 * 2, dy - as2), ImVec2(sx - as2 * 2, dy + as2), bl.color);
            dl->AddCircleFilled(ImVec2(sx, sy), bl.isSelected ? 3 : 2, bl.color);
        }
    }

    ImGui::EndChild();
    ImGui::PopAllowKeyboardFocus();

    // Scrollbar
    ImGui::SameLine();
    ImVec2 sp = ImGui::GetCursorScreenPos();
    int sd = 0;
    RenderCustomScrollbar("##ds", sp.x, sp.y, sbw, reg.y, &sd);
    if (sd != 0 && !dop) {
        if (sd < 0) {
            for (int i = 0; i < abs(sd); i++)
                inst->viewAddr = GetPreviousInstructionAddress(inst, inst->viewAddr);
        }
        else {
            int av = 4;
            if (!ls.empty()) {
                int t = 0;
                for (auto& ll : ls) t += ll.len;
                av = t / (int)ls.size();
                if (av < 1) av = 1;
            }
            inst->viewAddr += sd * av;
        }
        g_disPreBufferValid = false;
    }
    ImGui::Dummy(ImVec2(sbw, reg.y));
}


// RENDER HEXDUMP FOR INSTANCE

static void RenderHexDumpForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen() || g_hexEditDlgOpen;

    if (!inst) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "No instance bound to this slot");
        ImGui::Separator();
        ImGui::Text("Open a file to view hex dump.");
        return;
    }

    if (!inst->loaded) {
        if (inst->type == InstanceType::Process) {
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "Process memory not readable");
            ImGui::Text("PID: %lu", inst->pid);
            if (inst->hProcess) {
                ImGui::Text("Handle open - memory may be protected");
            }
        }
        else {
            ImGui::Text("Load a file to view hex dump");
        }
        return;
    }

    ImVec2 reg = ImGui::GetContentRegionAvail();
    float sbw = 18, cw = reg.x - sbw - 4;
    // FIX (null-font crash): same as the Disasm font - never dereference a
    // font that failed to load.
    ImFont* ft = GetHexFont();
    if (!ft) ft = ImGui::GetFont();
    float fs = GetHexFontSize();

    ImGui::PushAllowKeyboardFocus(false);
    ImGui::BeginChild("##hc", ImVec2(cw, 0), true,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoNav);

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
        SetPanelFocus(FOCUS_HEXDUMP, inst);
    }

    // Enhanced focus check
    bool isFoc = ShouldHandleKeyboard(FOCUS_HEXDUMP, inst) && !dop;

    int elemSize = GetHexViewSize(g_hexViewType);
    float charW = ft->CalcTextSizeA(fs, FLT_MAX, 0, "0").x;

    // Auto calculate bytes per row
    if (g_hexAutoRowBytes) {
        float addrW = charW * (inst->is64bit ? 18 : 10);
        float elemW;
        switch (g_hexViewType) {
        case HexViewType::ByteHex: elemW = charW * 3; break;
        case HexViewType::ByteDec: elemW = charW * 4; break;
        case HexViewType::Word2Hex: elemW = charW * 5.5f; break;
        case HexViewType::Word2Dec: elemW = charW * 6.5f; break;
        case HexViewType::Word4Hex: elemW = charW * 9.5f; break;
        case HexViewType::Word4Dec: elemW = charW * 11; break;
        case HexViewType::Word8Hex: elemW = charW * 17.5f; break;
        case HexViewType::Word8Dec: elemW = charW * 21; break;
        case HexViewType::Float: elemW = charW * 12; break;
        case HexViewType::Double: elemW = charW * 12; break;
        default: elemW = charW * 3; break;
        }
        float perByteWidth = (elemW / elemSize) + charW;
        float availW = cw - addrW - charW * 6;
        int calcBPR = (int)(availW / perByteWidth);
        calcBPR = (calcBPR / elemSize) * elemSize;
        calcBPR = std::clamp(calcBPR, elemSize, 64);
        g_hexBytesPerRow = calcBPR;
    }

    int effectiveBPR = g_hexBytesPerRow;
    if (g_hexViewType == HexViewType::Float || g_hexViewType == HexViewType::Double) {
        effectiveBPR = (g_hexBytesPerRow / elemSize) * elemSize;
        if (effectiveBPR < elemSize) effectiveBPR = elemSize;
    }

    // Header
    if (inst->type == InstanceType::Process) {
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "HexDump (Process) - %s%llX [%s]",
            g_showHexPrefix ? "0x" : "", inst->hexAddr, GetHexViewName(g_hexViewType));
    }
    else {
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "HexDump - %s%llX [%s]",
            g_showHexPrefix ? "0x" : "", inst->hexAddr, GetHexViewName(g_hexViewType));
    }

    ImGui::SameLine();
    ImGui::Checkbox("Auto", &g_hexAutoRowBytes);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Automatically calculate bytes per row");
    ImGui::SameLine();
    if (g_hexAutoRowBytes) ImGui::BeginDisabled();
    ImGui::Text("B/R:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(40);
    if (ImGui::InputInt("##bp", &g_hexBytesPerRow, 0, 0))
        g_hexBytesPerRow = std::clamp(g_hexBytesPerRow, 4, 64);
    if (g_hexAutoRowBytes) ImGui::EndDisabled();
    ImGui::SameLine();
    const char* sm[] = { "Step","Line" };
    ImGui::SetNextItemWidth(50);
    ImGui::Combo("##sm", &g_hexScrollMode, sm, 2);
    ImGui::Separator();

    // Context menu
    if (ImGui::BeginPopupContextWindow("HexContextMenu")) {
        ImGui::TextDisabled("View Type:");
        ImGui::Separator();
        if (ImGui::MenuItem("Byte Hex", nullptr, g_hexViewType == HexViewType::ByteHex)) g_hexViewType = HexViewType::ByteHex;
        if (ImGui::MenuItem("Byte Decimal", nullptr, g_hexViewType == HexViewType::ByteDec)) g_hexViewType = HexViewType::ByteDec;
        ImGui::Separator();
        if (ImGui::MenuItem("2 Byte Hex", nullptr, g_hexViewType == HexViewType::Word2Hex)) g_hexViewType = HexViewType::Word2Hex;
        if (ImGui::MenuItem("2 Byte Decimal", nullptr, g_hexViewType == HexViewType::Word2Dec)) g_hexViewType = HexViewType::Word2Dec;
        ImGui::Separator();
        if (ImGui::MenuItem("4 Byte Hex", nullptr, g_hexViewType == HexViewType::Word4Hex)) g_hexViewType = HexViewType::Word4Hex;
        if (ImGui::MenuItem("4 Byte Decimal", nullptr, g_hexViewType == HexViewType::Word4Dec)) g_hexViewType = HexViewType::Word4Dec;
        ImGui::Separator();
        if (ImGui::MenuItem("8 Byte Hex", nullptr, g_hexViewType == HexViewType::Word8Hex)) g_hexViewType = HexViewType::Word8Hex;
        if (ImGui::MenuItem("8 Byte Decimal", nullptr, g_hexViewType == HexViewType::Word8Dec)) g_hexViewType = HexViewType::Word8Dec;
        ImGui::Separator();
        if (ImGui::MenuItem("Float", nullptr, g_hexViewType == HexViewType::Float)) g_hexViewType = HexViewType::Float;
        if (ImGui::MenuItem("Double", nullptr, g_hexViewType == HexViewType::Double)) g_hexViewType = HexViewType::Double;
        ImGui::EndPopup();
    }

    float lh = fs + 4, ah = ImGui::GetContentRegionAvail().y;
    int vr = std::max((int)(ah / lh), 5);
    int bpr = effectiveBPR;
    int elemsPerRow = bpr / elemSize;

    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    if (ImGui::IsMouseReleased(0)) g_hexDragging = false;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));

    u64 addr = inst->hexAddr;

    float elemW;
    switch (g_hexViewType) {
    case HexViewType::ByteHex: elemW = charW * 3; break;
    case HexViewType::ByteDec: elemW = charW * 4; break;
    case HexViewType::Word2Hex: elemW = charW * 5.5f; break;
    case HexViewType::Word2Dec: elemW = charW * 6.5f; break;
    case HexViewType::Word4Hex: elemW = charW * 9.5f; break;
    case HexViewType::Word4Dec: elemW = charW * 11; break;
    case HexViewType::Word8Hex: elemW = charW * 17.5f; break;
    case HexViewType::Word8Dec: elemW = charW * 21; break;
    case HexViewType::Float: elemW = charW * 12; break;
    case HexViewType::Double: elemW = charW * 12; break;
    default: elemW = charW * 3; break;
    }

    float elemH = lh - 2;
    ImU32 selActive = (g_themeMode == ThemeMode::Dark) ? IM_COL32(60, 80, 150, 255) : IM_COL32(100, 140, 200, 255);
    ImU32 selDim = (g_themeMode == ThemeMode::Dark) ? IM_COL32(80, 60, 100, 255) : IM_COL32(140, 120, 180, 180);
    ImU32 nibbleIndicatorColor = IM_COL32(255, 200, 50, 255);
    ImU32 asciiTextColor = (g_themeMode == ThemeMode::Dark) ? IM_COL32(255, 255, 255, 255) : IM_COL32(0, 0, 0, 255);
    ImU32 asciiCursorColor = IM_COL32(255, 100, 100, 255);

    u64 selStart, selEnd;
    GetHexSelection(selStart, selEnd);

    // Adres geçerliliğini kontrol eden lambda
    auto IsAddrValid = [inst](u64 a) -> bool {
        if (inst->type == InstanceType::Process) {
            for (auto& mod : inst->processModules) {
                if (a >= mod.baseAddr && a < mod.baseAddr + mod.moduleSize)
                    return true;
            }
            return false;
        }
        return inst->mem.InRange(a);
    };

    // Byte okuma lambda'sı
    auto ReadByteAt = [inst](u64 a) -> std::pair<u8, bool> {
        if (inst->type == InstanceType::Process && inst->hProcess) {
            u8 b = 0;
            SIZE_T bytesRead = 0;
            if (ReadProcessMemory(inst->hProcess, (LPCVOID)a, &b, 1, &bytesRead) && bytesRead == 1) {
                return { b,true };
            }
            return { 0,false };
        }
        if (inst->mem.InRange(a)) {
            return { inst->mem.Read8(a),true };
        }
        return { 0,false };
    };

    // Byte yazma lambda'sı
    auto WriteByteAt = [inst](u64 a, u8 val) -> bool {
        if (inst->type == InstanceType::Process && inst->hProcess) {
            return inst->WriteToProcess(a, &val, 1);
        }
        if (inst->mem.InRange(a)) {
            inst->mem.Write8(a, val);
            return true;
        }
        return false;
    };

    for (int row = 0; row < vr; row++) {
        ImVec2 rs = ImGui::GetCursorScreenPos();

        std::string as = FormatDisplayAddress(addr, inst->is64bit, inst);
        dl->AddText(ft, fs, rs, g_colors.White, as.c_str());
        float addrW = ft->CalcTextSizeA(fs, FLT_MAX, 0, as.c_str()).x;
        float dataX = rs.x + addrW + charW * 2;

        // Row verilerini oku
        u8 rowData[64] = { 0 };
        bool rowValid[64] = { false };

        if (inst->type == InstanceType::Process && inst->hProcess) {
            // Process'ten toplu oku
            std::vector<u8> buf(bpr, 0);
            SIZE_T bytesRead = 0;
            if (ReadProcessMemory(inst->hProcess, (LPCVOID)addr, buf.data(), bpr, &bytesRead)) {
                for (int i = 0; i < (int)bytesRead && i < bpr; i++) {
                    rowData[i] = buf[i];
                    rowValid[i] = true;
                }
            }
        }
        else {
            for (int i = 0; i < bpr; i++) {
                if (inst->mem.InRange(addr + i)) {
                    rowData[i] = inst->mem.Read8(addr + i);
                    rowValid[i] = true;
                }
            }
        }

        // Data cells
        for (int e = 0; e < elemsPerRow; e++) {
            int byteOff = e * elemSize;
            u64 elemAddr = addr + byteOff;
            float xPos = dataX + e * elemW;
            ImVec2 ep(xPos, rs.y);

            bool isSelected = g_hexHasSelection && elemAddr >= selStart && elemAddr <= selEnd;
            bool isCursorHere = (elemAddr == g_hexCursor);

            if (isSelected) {
                ImU32 highlightColor = (!g_hexSelectionFromAscii) ? selActive : selDim;
                dl->AddRectFilled(ep, ImVec2(ep.x + elemW - 2, ep.y + elemH), highlightColor);
            }

            bool valid = true;
            for (int b = 0; b < elemSize; b++) {
                if (!rowValid[byteOff + b]) { valid = false; break; }
            }

            char valStr[32] = "??";
            if (valid) {
                switch (g_hexViewType) {
                case HexViewType::ByteHex: sprintf(valStr, "%02X", rowData[byteOff]); break;
                case HexViewType::ByteDec: sprintf(valStr, "%3d", rowData[byteOff]); break;
                case HexViewType::Word2Hex: sprintf(valStr, "%04X", *(u16*)&rowData[byteOff]); break;
                case HexViewType::Word2Dec: sprintf(valStr, "%5d", *(u16*)&rowData[byteOff]); break;
                case HexViewType::Word4Hex: sprintf(valStr, "%08X", *(u32*)&rowData[byteOff]); break;
                case HexViewType::Word4Dec: sprintf(valStr, "%10u", *(u32*)&rowData[byteOff]); break;
                case HexViewType::Word8Hex: sprintf(valStr, "%016llX", *(u64*)&rowData[byteOff]); break;
                case HexViewType::Word8Dec: sprintf(valStr, "%20llu", *(u64*)&rowData[byteOff]); break;
                case HexViewType::Float: {
                    float v = *(float*)&rowData[byteOff];
                    if (std::isnan(v) || std::isinf(v)) strcpy(valStr, "NaN");
                    else { sprintf(valStr, "%.6g", v); if (strlen(valStr) > 8) sprintf(valStr, "%.2e", v); }
                    break;
                }
                case HexViewType::Double: {
                    double v = *(double*)&rowData[byteOff];
                    if (std::isnan(v) || std::isinf(v)) strcpy(valStr, "NaN");
                    else { sprintf(valStr, "%.6g", v); if (strlen(valStr) > 10) sprintf(valStr, "%.2e", v); }
                    break;
                }
                }
            }
            dl->AddText(ft, fs, ImVec2(ep.x + 2, ep.y), valid ? g_colors.White : g_colors.Gray, valStr);

            // Nibble indicator
            if (isCursorHere && g_hexHasSelection && !g_hexSelectionFromAscii && g_hexViewType == HexViewType::ByteHex) {
                float indicatorX = g_hexHighNibble ? (ep.x + 1) : (ep.x + charW + 1);
                dl->AddLine(ImVec2(indicatorX, ep.y + 1), ImVec2(indicatorX, ep.y + elemH - 1), nibbleIndicatorColor, 2.0f);
            }

            // Mouse interaction
            ImVec2 elemMin = ep, elemMax(ep.x + elemW - 2, ep.y + elemH);
            if (ImGui::IsMouseHoveringRect(elemMin, elemMax) && !dop) {
                if (ImGui::IsMouseClicked(0)) {
                    g_hexSelectionFromAscii = false;
                    if (io.KeyShift && g_hexHasSelection) {
                        g_hexCursor = elemAddr;
                    }
                    else {
                        g_hexAnchor = g_hexCursor = elemAddr;
                        g_hexHasSelection = true;
                        g_hexHighNibble = true;
                    }
                    g_hexDragging = true;
                    SetPanelFocus(FOCUS_HEXDUMP, inst);
                }
                if (ImGui::IsMouseDoubleClicked(0)) {
                    OpenHexEditDialog(elemAddr, g_hexViewType, inst);
                }
                if (g_hexDragging && ImGui::IsMouseDown(0)) {
                    g_hexCursor = elemAddr;
                }
            }
        }

        // ASCII
        float asciiX = dataX + elemsPerRow * elemW + charW * 2;
        dl->AddText(ft, fs, ImVec2(asciiX, rs.y), g_colors.White, "|");
        asciiX += charW * 1.5f;

        for (int i = 0; i < bpr; i++) {
            u64 ba = addr + i;
            bool isSel = g_hexHasSelection && ba >= selStart && ba <= selEnd;
            bool isCursorHere = (ba == g_hexCursor);
            char ch = '.';
            if (rowValid[i] && rowData[i] >= 32 && rowData[i] < 127) ch = (char)rowData[i];
            ImVec2 cp(asciiX + i * charW, rs.y);

            if (isSel) {
                ImU32 highlightColor = g_hexSelectionFromAscii ? selActive : selDim;
                dl->AddRectFilled(cp, ImVec2(cp.x + charW, cp.y + elemH), highlightColor);
            }

            char cs[2] = { ch,0 };
            dl->AddText(ft, fs, cp, rowValid[i] ? asciiTextColor : g_colors.Gray, cs);

            if (isCursorHere && g_hexHasSelection && g_hexSelectionFromAscii) {
                dl->AddLine(ImVec2(cp.x, cp.y + elemH - 1), ImVec2(cp.x + charW, cp.y + elemH - 1), asciiCursorColor, 2.0f);
            }

            // ASCII mouse interaction
            ImVec2 asciiMin = cp, asciiMax(cp.x + charW, cp.y + elemH);
            if (ImGui::IsMouseHoveringRect(asciiMin, asciiMax) && !dop) {
                if (ImGui::IsMouseClicked(0)) {
                    g_hexSelectionFromAscii = true;
                    if (io.KeyShift && g_hexHasSelection) {
                        g_hexCursor = ba;
                    }
                    else {
                        g_hexAnchor = g_hexCursor = ba;
                        g_hexHasSelection = true;
                    }
                    g_hexDragging = true;
                    SetPanelFocus(FOCUS_HEXDUMP, inst);
                }
                if (g_hexDragging && ImGui::IsMouseDown(0)) {
                    g_hexCursor = ba;
                }
            }
        }
        dl->AddText(ft, fs, ImVec2(asciiX + bpr * charW, rs.y), g_colors.White, "|");

        ImGui::SetCursorScreenPos(ImVec2(rs.x, rs.y + lh));
        addr += bpr;
    }
    ImGui::PopStyleVar();

    // Keyboard handling - ONLY if this panel is focused
    if (isFoc && g_hexHasSelection) {
        bool shift = io.KeyShift;

        if (ImGui::IsKeyPressed(ImGuiKey_Enter, false)) {
            OpenHexEditDialog(g_hexCursor, g_hexViewType, inst);
        }

        // Navigation
        if (g_hexSelectionFromAscii) {
            if (IsKeyPressedManual(ImGuiKey_LeftArrow)) {
                if (g_hexCursor > 0) g_hexCursor -= 1;
                if (!shift) g_hexAnchor = g_hexCursor;
                if (g_hexCursor < inst->hexAddr) inst->hexAddr = (g_hexCursor / bpr) * bpr;
            }
            if (IsKeyPressedManual(ImGuiKey_RightArrow)) {
                g_hexCursor += 1;
                if (!shift) g_hexAnchor = g_hexCursor;
                if (g_hexCursor >= inst->hexAddr + (u64)(vr * bpr)) inst->hexAddr += bpr;
            }
        }
        else if (g_hexViewType == HexViewType::ByteHex) {
            if (IsKeyPressedManual(ImGuiKey_RightArrow)) {
                if (g_hexHighNibble) {
                    g_hexHighNibble = false;
                }
                else {
                    g_hexCursor += 1;
                    g_hexHighNibble = true;
                }
                if (!shift) g_hexAnchor = g_hexCursor;
                if (g_hexCursor >= inst->hexAddr + (u64)(vr * bpr)) inst->hexAddr += bpr;
            }
            if (IsKeyPressedManual(ImGuiKey_LeftArrow)) {
                if (!g_hexHighNibble) {
                    g_hexHighNibble = true;
                }
                else {
                    if (g_hexCursor > 0) {
                        g_hexCursor -= 1;
                        g_hexHighNibble = false;
                    }
                }
                if (!shift) g_hexAnchor = g_hexCursor;
                if (g_hexCursor < inst->hexAddr) inst->hexAddr = (g_hexCursor / bpr) * bpr;
            }
        }
        else {
            if (IsKeyPressedManual(ImGuiKey_LeftArrow)) {
                if (g_hexCursor >= (u64)elemSize) {
                    g_hexCursor -= elemSize;
                    if (!shift) g_hexAnchor = g_hexCursor;
                }
                if (g_hexCursor < inst->hexAddr) inst->hexAddr = (g_hexCursor / bpr) * bpr;
            }
            if (IsKeyPressedManual(ImGuiKey_RightArrow)) {
                g_hexCursor += elemSize;
                if (!shift) g_hexAnchor = g_hexCursor;
                if (g_hexCursor >= inst->hexAddr + (u64)(vr * bpr)) inst->hexAddr += bpr;
            }
        }

        if (IsKeyPressedManual(ImGuiKey_UpArrow)) {
            if (g_hexCursor >= (u64)bpr) {
                g_hexCursor -= bpr;
                if (!shift) g_hexAnchor = g_hexCursor;
            }
            if (g_hexCursor < inst->hexAddr) inst->hexAddr = (g_hexCursor / bpr) * bpr;
        }
        if (IsKeyPressedManual(ImGuiKey_DownArrow)) {
            g_hexCursor += bpr;
            if (!shift) g_hexAnchor = g_hexCursor;
            if (g_hexCursor >= inst->hexAddr + (u64)(vr * bpr)) inst->hexAddr += bpr;
        }

        // Hex/ASCII input
        bool canWrite = IsAddrValid(g_hexCursor);

        if (!io.KeyCtrl && canWrite) {
            if (g_hexSelectionFromAscii) {
                // ASCII input
                for (int ch = 32; ch < 127; ch++) {
                    ImGuiKey key = ImGuiKey_None;
                    if (ch >= 'a' && ch <= 'z') key = (ImGuiKey)(ImGuiKey_A + (ch - 'a'));
                    else if (ch >= 'A' && ch <= 'Z') key = (ImGuiKey)(ImGuiKey_A + (ch - 'A'));
                    else if (ch >= '0' && ch <= '9') key = (ImGuiKey)(ImGuiKey_0 + (ch - '0'));
                    else if (ch == ' ') key = ImGuiKey_Space;

                    if (key != ImGuiKey_None && IsKeyPressedManual(key)) {
                        u8 newChar = (u8)ch;
                        if (io.KeyShift && ch >= 'a' && ch <= 'z') newChar = (u8)(ch - 32);
                        else if (!io.KeyShift && ch >= 'A' && ch <= 'Z') newChar = (u8)(ch + 32);

                        auto [oldVal, wasValid] = ReadByteAt(g_hexCursor);

                        if (WriteByteAt(g_hexCursor, newChar)) {
                            if (inst->type == InstanceType::File) {
                                std::vector<u8> ov = { oldVal }, nv = { newChar };
                                inst->undo.Record(g_hexCursor, ov.data(), nv.data(), 1);
                                RecordEditHistory(g_hexCursor, ov, nv, inst);
                            }
                            else {
                                Log("Written 0x%02X to process at %llX", newChar, g_hexCursor);
                            }
                        }
                        else {
                            Log("Failed to write to %llX", g_hexCursor);
                        }

                        g_hexCursor += 1;
                        g_hexAnchor = g_hexCursor;
                        if (g_hexCursor >= inst->hexAddr + (u64)(vr * bpr)) inst->hexAddr += bpr;
                        break;
                    }
                }
            }
            else if (g_hexViewType == HexViewType::ByteHex) {
                // Hex nibble input
                for (int k = 0; k <= 15; k++) {
                    ImGuiKey key = (k < 10) ? (ImGuiKey)(ImGuiKey_0 + k) : (ImGuiKey)(ImGuiKey_A + (k - 10));
                    if (IsKeyPressedManual(key)) {
                        auto [oldVal, wasValid] = ReadByteAt(g_hexCursor);
                        u8 nv;

                        if (g_hexHighNibble) {
                            nv = (k << 4) | (oldVal & 0x0F);

                            if (WriteByteAt(g_hexCursor, nv)) {
                                if (inst->type == InstanceType::File) {
                                    std::vector<u8> ov = { oldVal }, nvv = { nv };
                                    inst->undo.Record(g_hexCursor, ov.data(), nvv.data(), 1);
                                    RecordEditHistory(g_hexCursor, ov, nvv, inst);
                                }
                            }
                            g_hexHighNibble = false;
                        }
                        else {
                            nv = (oldVal & 0xF0) | k;

                            if (WriteByteAt(g_hexCursor, nv)) {
                                if (inst->type == InstanceType::File) {
                                    std::vector<u8> ov = { oldVal }, nvv = { nv };
                                    inst->undo.Record(g_hexCursor, ov.data(), nvv.data(), 1);
                                    RecordEditHistory(g_hexCursor, ov, nvv, inst);
                                }
                            }
                            g_hexCursor += 1;
                            g_hexAnchor = g_hexCursor;
                            g_hexHighNibble = true;
                            if (g_hexCursor >= inst->hexAddr + (u64)(vr * bpr)) inst->hexAddr += bpr;
                        }
                        break;
                    }
                }
            }
        }

        // Copy
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_C, false)) {
            u64 ss, se;
            GetHexSelection(ss, se);
            std::string copyStr;

            if (g_hexSelectionFromAscii) {
                for (u64 a = ss; a <= se; a++) {
                    auto [b, valid] = ReadByteAt(a);
                    if (valid) {
                        if (b >= 32 && b < 127) copyStr += (char)b;
                        else copyStr += '.';
                    }
                }
            }
            else {
                u64 a = ss;
                while (a <= se) {
                    u8 data[8] = { 0 };
                    bool valid = true;
                    for (int i = 0; i < elemSize && a + i <= se; i++) {
                        auto [b, v] = ReadByteAt(a + i);
                        if (v) data[i] = b;
                        else valid = false;
                    }
                    if (valid) {
                        char buf[32];
                        switch (g_hexViewType) {
                        case HexViewType::ByteHex: sprintf(buf, "%02X ", data[0]); break;
                        case HexViewType::ByteDec: sprintf(buf, "%d ", data[0]); break;
                        case HexViewType::Word2Hex: sprintf(buf, "%04X ", *(u16*)data); break;
                        case HexViewType::Word2Dec: sprintf(buf, "%d ", *(u16*)data); break;
                        case HexViewType::Word4Hex: sprintf(buf, "%08X ", *(u32*)data); break;
                        case HexViewType::Word4Dec: sprintf(buf, "%u ", *(u32*)data); break;
                        case HexViewType::Word8Hex: sprintf(buf, "%016llX ", *(u64*)data); break;
                        case HexViewType::Word8Dec: sprintf(buf, "%llu ", *(u64*)data); break;
                        case HexViewType::Float: sprintf(buf, "%.6g ", *(float*)data); break;
                        case HexViewType::Double: sprintf(buf, "%.15g ", *(double*)data); break;
                        }
                        copyStr += buf;
                    }
                    a += elemSize;
                }
                if (!copyStr.empty() && copyStr.back() == ' ') copyStr.pop_back();
            }

            if (!copyStr.empty()) {
                ImGui::SetClipboardText(copyStr.c_str());
                Log("Copied: %s", copyStr.c_str());
            }
        }

        // Paste
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_V, false) && canWrite) {
            const char* clip = ImGui::GetClipboardText();
            if (clip && *clip) {
                std::string cs = clip;
                std::vector<u8> bytes;

                std::istringstream iss(cs);
                std::string tok;
                while (iss >> tok) {
                    if (tok.length() >= 2 && tok[0] == '0' && (tok[1] == 'x' || tok[1] == 'X'))
                        tok = tok.substr(2);

                    for (size_t i = 0; i + 1 < tok.length(); i += 2) {
                        try {
                            bytes.push_back((u8)std::stoul(tok.substr(i, 2), nullptr, 16));
                        }
                        catch (...) {}
                    }
                    if (tok.length() % 2 == 1) {
                        try {
                            bytes.push_back((u8)std::stoul(tok, nullptr, 16));
                        }
                        catch (...) {}
                    }
                }

                if (!bytes.empty()) {
                    u64 wa = g_hexCursor;
                    std::vector<u8> oldBytes;

                    for (size_t i = 0; i < bytes.size(); i++) {
                        auto [oldVal, valid] = ReadByteAt(wa + i);
                        oldBytes.push_back(oldVal);
                    }

                    bool success = true;
                    if (inst->type == InstanceType::Process && inst->hProcess) {
                        success = inst->WriteToProcess(wa, bytes.data(), bytes.size());
                    }
                    else {
                        for (size_t i = 0; i < bytes.size(); i++) {
                            if (!WriteByteAt(wa + i, bytes[i])) {
                                success = false;
                                break;
                            }
                        }
                        if (success) {
                            inst->undo.Record(wa, oldBytes.data(), bytes.data(), bytes.size());
                            RecordEditHistory(wa, oldBytes, bytes, inst);
                        }
                    }

                    if (success) {
                        Log("Pasted %zu bytes at %llX", bytes.size(), wa);
                    }
                    else {
                        Log("Failed to paste bytes");
                    }
                }
            }
        }
    }

    // Mouse wheel
    if (ImGui::IsWindowHovered() && !dop) {
        float w = io.MouseWheel;
        if (w != 0) {
            i64 d = (g_hexScrollMode == 0) ? (i64)(-w * 4) : (i64)(-w) * bpr;
            inst->hexAddr = (u64)std::max((i64)0, (i64)inst->hexAddr + d);
        }
    }

    ImGui::EndChild();
    ImGui::PopAllowKeyboardFocus();

    // Scrollbar
    ImGui::SameLine();
    ImVec2 sp = ImGui::GetCursorScreenPos();
    int sd = 0;
    RenderCustomScrollbar("##hs", sp.x, sp.y, sbw, reg.y, &sd);
    if (sd != 0 && !dop) {
        inst->hexAddr = (u64)std::max((i64)0, (i64)inst->hexAddr + (g_hexScrollMode == 0 ? sd : sd * bpr));
    }
    ImGui::Dummy(ImVec2(sbw, reg.y));
}


// RENDER LOG TAB

static void RenderLogTab() {
    bool dop = IsAnyDialogOpen();

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop)
        SetPanelFocus(FOCUS_LOG, nullptr);

    if (ImGui::Button("Clear", ImVec2(50, 0))) {
        std::lock_guard<std::mutex> lk(g_logMtx);
        g_log.clear();
    }
    ImGui::SameLine();
    if (ImGui::Button("Copy", ImVec2(50, 0))) {
        std::string a;
        std::lock_guard<std::mutex> lk(g_logMtx);
        for (auto& s : g_log) a += s + "\n";
        ImGui::SetClipboardText(a.c_str());
    }
    ImGui::Separator();

    ImGui::BeginChild("##ls", ImVec2(0, 0), false);
    {
        std::lock_guard<std::mutex> lk(g_logMtx);
        for (auto& s : g_log) ImGui::TextWrapped("%s", s.c_str());
    }
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1);
    ImGui::EndChild();
}


// RENDER NAV DISASM FOR INSTANCE

static void RenderNavDisasmForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen();

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
        SetPanelFocus(FOCUS_NAVHIST, inst);
    }

    if (ImGui::Button("<", ImVec2(25, 0)) && !dop) NavBackDisasm();
    ImGui::SameLine();
    if (ImGui::Button(">", ImVec2(25, 0)) && !dop) NavForwardDisasm();
    ImGui::SameLine();
    if (ImGui::Button("Clr", ImVec2(30, 0))) {
        g_navHistoryDisasm.clear();
        g_navIndexDisasm = -1;
    }
    ImGui::SameLine();
    ImGui::Text("%d/%zu", g_navIndexDisasm + 1, g_navHistoryDisasm.size());

    static bool filterCurrentInstance = false;
    ImGui::Checkbox("Filter Current", &filterCurrentInstance);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show only entries from current instance");
    }

    ImGui::BeginChild("##nd", ImVec2(0, 0), false);

    for (int i = (int)g_navHistoryDisasm.size() - 1; i >= 0; i--) {
        auto& e = g_navHistoryDisasm[i];

        if (filterCurrentInstance && inst && e.instanceId != inst->id) {
            continue;
        }

        bool ic = (i == g_navIndexDisasm);
        bool isThisInst = (inst && e.instanceId == inst->id);

        ImGui::PushID(i);

        InstanceInfo* entryInst = InstMgr.GetInstance(e.instanceId);
        std::string displayName = entryInst ? entryInst->shortName : "?";

        char b[256];
        sprintf(b, "%s[%s] %s", ic ? "> " : "  ", displayName.c_str(), e.label.c_str());

        if (ic) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 1, 0.4f, 1));
        else if (!isThisInst) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1));

        if (ImGui::Selectable(b, ic) && !dop) {
            g_navIndexDisasm = i;

            InstanceInfo* targetInst = InstMgr.GetInstance(e.instanceId);
            if (targetInst) {
                targetInst->viewAddr = e.addr;
                if (g_gotoSelectAddress) targetInst->selAddr = e.addr;
                InstMgr.SetActiveInstance(e.instanceId);
                g_disPreBufferValid = false;

                int slot = GetSlotForInstance(e.instanceId);
                if (slot > 0) {
                    GUI.SwitchToTab("disasm_" + std::to_string(slot));
                }
            }
            SetPanelFocus(FOCUS_DISASM, targetInst);
        }

        if (ic || !isThisInst) ImGui::PopStyleColor();

        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("Instance: %s", displayName.c_str());
            ImGui::Text("Address: %s%llX", g_showHexPrefix ? "0x" : "", e.addr);
            ImGui::EndTooltip();
        }

        ImGui::PopID();
    }
    ImGui::EndChild();
}


// RENDER NAV HEX FOR INSTANCE

static void RenderNavHexForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen();

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
        SetPanelFocus(FOCUS_NAVHIST, inst);
    }

    if (ImGui::Button("<", ImVec2(25, 0)) && !dop) NavBackHex();
    ImGui::SameLine();
    if (ImGui::Button(">", ImVec2(25, 0)) && !dop) NavForwardHex();
    ImGui::SameLine();
    if (ImGui::Button("Clr", ImVec2(30, 0))) {
        g_navHistoryHex.clear();
        g_navIndexHex = -1;
    }
    ImGui::SameLine();
    ImGui::Text("%d/%zu", g_navIndexHex + 1, g_navHistoryHex.size());

    static bool filterCurrentInstance = false;
    ImGui::Checkbox("Filter Current", &filterCurrentInstance);

    ImGui::BeginChild("##nh", ImVec2(0, 0), false);

    for (int i = (int)g_navHistoryHex.size() - 1; i >= 0; i--) {
        auto& e = g_navHistoryHex[i];

        if (filterCurrentInstance && inst && e.instanceId != inst->id) {
            continue;
        }

        bool ic = (i == g_navIndexHex);
        bool isThisInst = (inst && e.instanceId == inst->id);

        ImGui::PushID(i);

        InstanceInfo* entryInst = InstMgr.GetInstance(e.instanceId);
        std::string displayName = entryInst ? entryInst->shortName : "?";

        char b[256];
        sprintf(b, "%s[%s] %s", ic ? "> " : "  ", displayName.c_str(), e.label.c_str());

        if (ic) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.8f, 1, 1));
        else if (!isThisInst) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1));

        if (ImGui::Selectable(b, ic) && !dop) {
            g_navIndexHex = i;

            InstanceInfo* targetInst = InstMgr.GetInstance(e.instanceId);
            if (targetInst) {
                targetInst->hexAddr = e.addr;
                InstMgr.SetActiveInstance(e.instanceId);

                int slot = GetSlotForInstance(e.instanceId);
                if (slot > 0) {
                    GUI.SwitchToTab("hexdump_" + std::to_string(slot));
                }
            }
            SetPanelFocus(FOCUS_HEXDUMP, targetInst);
        }

        if (ic || !isThisInst) ImGui::PopStyleColor();

        ImGui::PopID();
    }
    ImGui::EndChild();
}


// RENDER NAV EDITS FOR INSTANCE

static void RenderNavEditsForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen();

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop) {
        SetPanelFocus(FOCUS_NAVHIST, inst);
    }

    if (ImGui::Button("Clear", ImVec2(50, 0))) g_editHistory.clear();
    ImGui::SameLine();
    ImGui::Text("%zu edits", g_editHistory.size());

    if (!inst) {
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "No instance - showing all edits");
    }

    ImGui::BeginChild("##ne", ImVec2(0, 0), false);
    for (int i = (int)g_editHistory.size() - 1; i >= 0; i--) {
        auto& e = g_editHistory[i];
        bool isThisInst = (inst && e.instanceId == inst->id);

        ImGui::PushID(i);

        if (!isThisInst) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1));

        if (ImGui::Selectable(e.label.c_str()) && !dop) {
            InstanceInfo* targetInst = InstMgr.GetInstance(e.instanceId);
            if (targetInst) {
                targetInst->viewAddr = e.startAddr;
                targetInst->selAddr = e.startAddr;
                g_disPreBufferValid = false;
                InstMgr.SetActiveInstance(e.instanceId);
                int slot = GetSlotForInstance(e.instanceId);
                if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
                SetPanelFocus(FOCUS_DISASM, targetInst);
            }
        }

        if (!isThisInst) ImGui::PopStyleColor();

        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("Instance: %s", InstMgr.GetDisplayName(e.instanceId).c_str());
            ImGui::Text("Addr: %s%llX-%s%llX", g_showHexPrefix ? "0x" : "", e.startAddr, g_showHexPrefix ? "0x" : "", e.endAddr);
            ImGui::EndTooltip();
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}


// RENDER NAV SEARCH FOR INSTANCE

static void RenderNavSearchForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen();

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop)
        SetPanelFocus(FOCUS_NAVSEARCH, inst);

    ImGui::Text("Search refs:");
    ImGui::SetNextItemWidth(-60);
    bool doSearch = ImGui::InputText("##ns", g_navSearchBuf, sizeof(g_navSearchBuf), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();

    if (ImGui::Button("Find", ImVec2(50, 0)) || doSearch) {
        DoNavSearch(inst);
    }

    if (inst) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "E.g: call %s%llX | jmp %s+1234",
            g_showHexPrefix ? "0x" : "", inst->selAddr, inst->shortName.c_str());
    }

    ImGui::Separator();
    ImGui::Text("%zu results", g_navSearchResults.size());

    if (!g_navSearchSelected.empty()) {
        ImGui::SameLine();
        if (ImGui::Button("Copy", ImVec2(50, 0))) {
            std::string clipText;
            for (int idx : g_navSearchSelected) {
                if (idx >= 0 && idx < (int)g_navSearchResults.size())
                    clipText += g_navSearchResults[idx].instruction + "\n";
            }
            if (!clipText.empty()) {
                ImGui::SetClipboardText(clipText.c_str());
                Log("Copied %zu items", g_navSearchSelected.size());
            }
        }
    }

    if (!inst) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "No instance bound to this slot");
    }

    ImGui::BeginChild("##nsr", ImVec2(0, 0), true);
    ImGuiIO& io = ImGui::GetIO();
    for (int i = 0; i < (int)g_navSearchResults.size(); i++) {
        auto& sr = g_navSearchResults[i];
        bool selected = g_navSearchSelected.count(i) > 0;

        ImGui::PushID(i);
        if (ImGui::Selectable(sr.instruction.c_str(), selected, ImGuiSelectableFlags_AllowDoubleClick)) {
            if (io.KeyCtrl) {
                if (selected) g_navSearchSelected.erase(i);
                else g_navSearchSelected.insert(i);
            }
            else if (io.KeyShift && g_navSearchLastClicked >= 0) {
                int from = std::min(g_navSearchLastClicked, i);
                int to = std::max(g_navSearchLastClicked, i);
                for (int j = from; j <= to; j++) g_navSearchSelected.insert(j);
            }
            else {
                g_navSearchSelected.clear();
                g_navSearchSelected.insert(i);
                if (ImGui::IsMouseDoubleClicked(0) && !dop) {
                    InstanceInfo* targetInst = InstMgr.GetInstance(sr.instanceId);
                    if (targetInst) {
                        NavGotoWithSwitch(sr.srcAddr, sr.instruction.c_str(), true, false, targetInst);
                        SetPanelFocus(FOCUS_DISASM, targetInst);
                    }
                }
            }
            g_navSearchLastClicked = i;
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}


// RENDER HWBP FOR INSTANCE

static void RenderHWBPForInstance(InstanceInfo* inst) {
    bool dop = IsAnyDialogOpen();

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !dop)
        SetPanelFocus(FOCUS_HWBP, inst);

    if (ImGui::Button("Add", ImVec2(50, 0))) {
        HWBPEntry e;
        e.addr = inst ? inst->selAddr : 0;
        e.enabled = true;
        e.instanceId = inst ? inst->id : "";
        g_hwbps.push_back(e);
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear", ImVec2(70, 0))) g_hwbps.clear();

    if (!inst) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "(no instance)");
    }

    ImGui::Separator();

    ImGui::BeginChild("##hl", ImVec2(0, 0), false);
    for (size_t i = 0; i < g_hwbps.size(); i++) {
        auto& bp = g_hwbps[i];
        bool isThisInst = (inst && bp.instanceId == inst->id);

        ImGui::PushID((int)i);
        ImGui::Checkbox("##e", &bp.enabled);
        ImGui::SameLine();

        char ab[20];
        sprintf(ab, "%llX", bp.addr);
        ImGui::SetNextItemWidth(65);
        if (ImGui::InputText("##a", ab, sizeof(ab), ImGuiInputTextFlags_CharsHexadecimal))
            bp.addr = strtoull(ab, nullptr, 16);

        ImGui::SameLine();
        const char* ts[] = { "X","W","RW" };
        ImGui::SetNextItemWidth(35);
        ImGui::Combo("##t", &bp.type, ts, 3);

        ImGui::SameLine();
        if (ImGui::SmallButton("X")) {
            g_hwbps.erase(g_hwbps.begin() + i);
            i--;
            ImGui::PopID();
            continue;
        }

        ImGui::SameLine();
        if (ImGui::SmallButton("Go") && !dop) {
            InstanceInfo* targetInst = InstMgr.GetInstance(bp.instanceId);
            if (targetInst) {
                char l[32];
                sprintf(l, "HWBP %s%llX", g_showHexPrefix ? "0x" : "", bp.addr);
                NavGotoWithSwitch(bp.addr, l, true, false, targetInst);
                SetPanelFocus(FOCUS_DISASM, targetInst);
            }
        }

        if (!isThisInst && !bp.instanceId.empty()) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "(%s)",
                InstMgr.GetShortName(bp.instanceId).c_str());
        }

        ImGui::PopID();
    }
    ImGui::EndChild();
}


// AUTO CREATE TABS FOR INSTANCE

static void AutoCreateTabsForInstance(const std::string& instanceId) {
    if (InstMgr.GetInstanceCount() != 1) {
        return;
    }

    GUIMgr.CreateDefaultTabsForSlot(1);
    FlightLog("default tabs created for slot 1\n");
    GUI.AddTabToPanel("left_bot", "log");

    Log("Created default tabs for first instance");
}


// INSTANCE MANAGER DIALOG

static void RenderInstanceManagerDialog() {
    if (!g_instanceManagerDlgOpen) return;

    ImVec2 ws = GUI.GetWindowSize();
    ImGui::SetNextWindowSize(ImVec2(550, 450), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 275, ws.y / 2 - 225), ImGuiCond_Appearing);

    if (ImGui::Begin("Instance Manager", &g_instanceManagerDlgOpen, ImGuiWindowFlags_NoCollapse)) {
        auto instances = InstMgr.GetAllInstances();

        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Loaded Instances: %zu", instances.size());
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "Slot-based system: Instance 1 = Slot 1, Instance 2 = Slot 2, etc.");
        ImGui::Separator();

        ImGui::BeginChild("##instlist", ImVec2(0, -50), true);

        if (instances.empty()) {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "No instances loaded.");
            ImGui::Text("Open a file (Ctrl+O) or attach to a process to get started.");
        }

        for (int i = 0; i < (int)instances.size(); i++) {
            auto* inst = instances[i];
            ImGui::PushID(i);

            bool isSelected = (g_instanceManagerSelected == i);
            bool isActive = (inst->id == InstMgr.GetActiveInstanceId());

            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1), "Slot %d:", i + 1);
            ImGui::SameLine();

            const char* typeIcon = (inst->type == InstanceType::File) ? "[F]" : "[P]";
            ImVec4 typeColor = (inst->type == InstanceType::File)
                ? ImVec4(0.4f, 0.8f, 1.0f, 1)
                : ImVec4(0.4f, 1.0f, 0.4f, 1);

            ImGui::TextColored(typeColor, "%s", typeIcon);
            ImGui::SameLine();

            char label[512];
            if (inst->type == InstanceType::Process) {
                sprintf(label, " %s [%s] - %s%s", inst->name.c_str(), inst->id.c_str(),
                    inst->loaded ? "Attached" : "No Access",
                    isActive ? " (Active)" : "");
            }
            else {
                sprintf(label, " %s [%s] - %s%s", inst->name.c_str(), inst->id.c_str(),
                    inst->loaded ? "Loaded" : "Failed",
                    isActive ? " (Active)" : "");
            }

            if (ImGui::Selectable(label, isSelected, ImGuiSelectableFlags_AllowDoubleClick)) {
                g_instanceManagerSelected = i;
                if (ImGui::IsMouseDoubleClicked(0)) {
                    InstMgr.SetActiveInstance(inst->id);
                }
            }

            if (ImGui::BeginPopupContextItem("##ctx")) {
                if (ImGui::MenuItem("Switch To")) {
                    InstMgr.SetActiveInstance(inst->id);
                }
                if (inst->type == InstanceType::Process && inst->hProcess) {
                    if (ImGui::MenuItem("Refresh Memory")) {
                        InstMgr.RefreshProcessMemory(inst->id);
                        Log("Refreshed memory for %s", inst->name.c_str());
                    }
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Close Instance", "Del")) {
                    // FIX (use-after-free): removing the instance here would
                    // free the object this loop iteration (and possibly the
                    // tab renderers of this frame) still use. Defer it.
                    std::string rid = inst->id;
                    RunAfterFrame([rid]() {
                        InstMgr.RemoveInstance(rid);
                        Log("Closed instance - remaining instances shifted to lower slots");
                    });
                    g_instanceManagerSelected = -1;
                }
                ImGui::EndPopup();
            }

            if (isSelected) {
                ImGui::Indent(20);
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "ID: %s | Slot: %d", inst->id.c_str(), i + 1);
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Type: %s",
                    inst->type == InstanceType::File ? "File" : "Process");
                if (inst->type == InstanceType::Process) {
                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "PID: %lu", inst->pid);
                }
                if (inst->loaded) {
                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Base: 0x%llX", inst->mem.base);
                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Size: 0x%llX", (unsigned long long)inst->mem.data.size());
                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Imports: %zu DLLs", inst->pe.imps.size());
                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "%s", inst->pe.is64 ? "64-bit" : "32-bit");
                }
                ImGui::Unindent(20);
            }

            ImGui::PopID();
        }

        ImGui::EndChild();

        ImGui::Separator();

        if (ImGui::Button("Close Selected", ImVec2(120, 0))) {
            if (g_instanceManagerSelected >= 0 && g_instanceManagerSelected < (int)instances.size()) {
                std::string id = instances[g_instanceManagerSelected]->id;
                // FIX (use-after-free): deferred, like "Close Instance" above.
                RunAfterFrame([id]() { InstMgr.RemoveInstance(id); });
                g_instanceManagerSelected = -1;
            }
        }

        ImGui::SameLine();

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.15f, 0.15f, 1));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.2f, 0.2f, 1));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1.0f, 0.3f, 0.3f, 1));
        if (ImGui::Button("Clear All", ImVec2(100, 0))) {
            static double lastClickTime = 0;
            double now = ImGui::GetTime();
            if (now - lastClickTime < 0.5) {
                InstMgr.Clear();
                NavClearAll();
                g_instanceManagerSelected = -1;
                Log("Cleared all instances");
                lastClickTime = 0;
            }
            else {
                Log("Click 'Clear All' again to confirm");
                lastClickTime = now;
            }
        }
        ImGui::PopStyleColor(3);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Close ALL instances (click twice to confirm)");

        ImGui::SameLine();
        if (ImGui::Button("Switch To", ImVec2(90, 0))) {
            if (g_instanceManagerSelected >= 0 && g_instanceManagerSelected < (int)instances.size()) {
                InstMgr.SetActiveInstance(instances[g_instanceManagerSelected]->id);
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Close Dialog", ImVec2(100, 0))) {
            g_instanceManagerDlgOpen = false;
        }
    }
    ImGui::End();
}


// ADD TABS DIALOG

static void RenderAddTabsDialog() {
    if (!g_addTabsDlgOpen) return;

    ImVec2 ws = GUI.GetWindowSize();
    ImGui::SetNextWindowSize(ImVec2(480, 580), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 240, ws.y / 2 - 290), ImGuiCond_Appearing);

    if (ImGui::Begin("Add Tabs", &g_addTabsDlgOpen, ImGuiWindowFlags_NoCollapse)) {
        struct TabOption {
            DynamicTabType type;
            const char* name;
            const char* description;
            const char* defaultPanel;
        };

        static TabOption options[] = {
            { DynamicTabType::Imports,  "Imports",   "Imported DLLs and functions",     "left_top" },
            { DynamicTabType::Sections, "Sections",  "PE section information",          "left_top" },
            { DynamicTabType::Strings,  "Strings",   "String references in binary",     "left_top" },
            { DynamicTabType::Disasm,   "Disassembly","Disassembled code view",         "center_top" },
            { DynamicTabType::HexDump,  "HexDump",   "Hexadecimal memory view",         "center_bot" },
            { DynamicTabType::NavDis,   "NavDisasm", "Disassembly navigation history",  "right_top" },
            { DynamicTabType::NavHex,   "NavHex",    "Hex navigation history",          "right_bot" },
            { DynamicTabType::NavEdit,  "NavEdits",  "Edit history navigation",         "right_top" },
            { DynamicTabType::NavSearch,"NavSearch", "Reference search results",        "right_top" },
            { DynamicTabType::HWBP,     "HWBP",      "Hardware breakpoint manager",     "right_bot" },
        };

        static bool checked[10] = { false };
        static int targetSlot = 0;

        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Add New Tabs");
        ImGui::Separator();

        int instanceCount = (int)InstMgr.GetInstanceCount();
        ImGui::Text("Loaded Instances: %d", instanceCount);

        if (instanceCount == 0) {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1),
                "No instances loaded. Tabs will show 'No instance' until you open a file.");
        }
        else {
            auto ids = InstMgr.GetInstanceIds();
            for (int i = 0; i < instanceCount && i < (int)ids.size(); i++) {
                InstanceInfo* inst = InstMgr.GetInstance(ids[i]);
                if (inst) {
                    ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1), "  Slot %d: %s",
                        i + 1, inst->name.c_str());
                }
            }
        }

        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Text("Target Slot:");
        ImGui::SameLine();
        ImGui::RadioButton("Auto", &targetSlot, 0);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Automatically use next available slot number");

        int maxSlot = std::max(instanceCount, 1) + 2;
        for (int i = 1; i <= maxSlot && i <= 5; i++) {
            ImGui::SameLine();
            char label[16];
            sprintf(label, "%d", i);
            ImGui::RadioButton(label, &targetSlot, i);

            if (ImGui::IsItemHovered()) {
                InstanceInfo* inst = GUIMgr.GetInstanceForSlot(i);
                if (inst) {
                    ImGui::SetTooltip("Slot %d: %s", i, inst->name.c_str());
                }
                else {
                    ImGui::SetTooltip("Slot %d: Empty (no instance yet)", i);
                }
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Select tabs to add:");
        ImGui::Spacing();

        ImGui::BeginChild("##tablist", ImVec2(0, -85), true);

        for (int i = 0; i < IM_ARRAYSIZE(options); i++) {
            ImGui::PushID(i);

            int checkSlot = (targetSlot == 0) ? GUIMgr.GetNextSlotForType(options[i].type) : targetSlot;
            bool alreadyExists = GUIMgr.HasTab(options[i].type, checkSlot);

            if (alreadyExists) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1));
                bool dummy = false;
                ImGui::Checkbox(options[i].name, &dummy);
                ImGui::PopStyleColor();
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.2f, 1), "(exists at slot %d)", checkSlot);
                checked[i] = false;
            }
            else {
                ImGui::Checkbox(options[i].name, &checked[i]);
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "-> %s(%d)",
                    options[i].name, checkSlot);
            }

            if (ImGui::IsItemHovered() && !alreadyExists) {
                ImGui::SetTooltip("%s\nDefault Panel: %s", options[i].description, options[i].defaultPanel);
            }

            ImGui::PopID();
        }

        ImGui::EndChild();

        if (ImGui::Button("Select All", ImVec2(85, 0))) {
            for (int i = 0; i < IM_ARRAYSIZE(options); i++) {
                int checkSlot = (targetSlot == 0) ? GUIMgr.GetNextSlotForType(options[i].type) : targetSlot;
                if (!GUIMgr.HasTab(options[i].type, checkSlot)) {
                    checked[i] = true;
                }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Select None", ImVec2(85, 0))) {
            for (auto& c : checked) c = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("Default Set", ImVec2(85, 0))) {
            for (auto& c : checked) c = false;
            checked[0] = true; // Imports
            checked[3] = true; // Disasm
            checked[4] = true; // HexDump
            checked[5] = true; // NavDis
        }

        ImGui::Separator();

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.2f, 1));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.6f, 0.3f, 1));
        if (ImGui::Button("Add Selected Tabs", ImVec2(150, 0))) {
            int addedCount = 0;
            for (int i = 0; i < IM_ARRAYSIZE(options); i++) {
                if (checked[i]) {
                    int slot = (targetSlot == 0) ? 0 : targetSlot;
                    std::string tabId = GUIMgr.CreateSlotTab(options[i].type, slot, options[i].defaultPanel);
                    checked[i] = false;
                    if (!tabId.empty()) addedCount++;
                }
            }
            if (addedCount > 0) {
                Log("Added %d tabs", addedCount);
            }
            else {
                // FIX: give feedback instead of silently closing with nothing added
                Log("No tabs added (all selected tabs already exist at that slot)");
            }
            g_addTabsDlgOpen = false;
        }
        ImGui::PopStyleColor(2);

        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(80, 0))) {
            for (auto& c : checked) c = false;
            g_addTabsDlgOpen = false;
        }
    }
    ImGui::End();
}


// NEW INSTANCE DIALOG

static void RenderNewInstanceDialog() {
    if (!g_newInstanceDlgOpen) return;

    ImVec2 ws = GUI.GetWindowSize();
    ImGui::SetNextWindowSize(ImVec2(400, 200), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 200, ws.y / 2 - 100), ImGuiCond_Appearing);

    if (ImGui::Begin("New Instance", &g_newInstanceDlgOpen, ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("Select instance type:");
        ImGui::RadioButton("File", &g_newInstanceType, 0);
        ImGui::RadioButton("Process", &g_newInstanceType, 1);

        ImGui::Separator();

        if (g_newInstanceType == 0) {
            if (ImGui::Button("Browse...", ImVec2(-1, 0))) {
                // FIX (crash after file open): same as the Open File... button
                // in the Disasm tab - the instance (and its tabs) must be
                // created after this frame, not inside it (g_afterFrame).
                // DoOpen logs success or the failing step itself.
                RunAfterFrame([] { DoOpen(); });
            }
        }
        else {
            ImGui::Text("Process ID:");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##pid", g_newInstancePidBuf, sizeof(g_newInstancePidBuf),
                ImGuiInputTextFlags_CharsDecimal);

            if (ImGui::Button("Attach", ImVec2(-1, 0))) {
                DWORD pid = (DWORD)atoi(g_newInstancePidBuf);
                if (pid > 0) {
                    // FIX (crash after attach): same reason - deferred.
                    DWORD pid_ = pid;
                    RunAfterFrame([pid_]() {
                        std::string id = InstMgr.CreateProcessInstance(pid_);
                        if (!id.empty()) {
                            Log("Created process instance %s: pid:%lu", id.c_str(), pid_);
                            g_newInstanceDlgOpen = false;
                        }
                    });
                }
            }
        }

        ImGui::Separator();
        if (ImGui::Button("Cancel", ImVec2(-1, 0))) {
            g_newInstanceDlgOpen = false;
        }
    }
    ImGui::End();
}


// SAVE SELECT DIALOG

static void RenderSaveSelectDialog() {
    if (!g_saveSelectDlgOpen) return;

    ImVec2 ws = GUI.GetWindowSize();
    ImGui::SetNextWindowSize(ImVec2(400, 300), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 200, ws.y / 2 - 150), ImGuiCond_Appearing);

    if (ImGui::Begin("Save Instance", &g_saveSelectDlgOpen, ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("Select file instance to save:");
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "(Process instances cannot be saved to disk)");
        ImGui::Separator();

        bool anyFound = false;
        for (auto& id : InstMgr.GetInstanceIds()) {
            InstanceInfo* inst = InstMgr.GetInstance(id);
            if (!inst) continue;

            if (inst->type != InstanceType::File) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1));
                ImGui::Text("  [Process] %s - Cannot save", inst->name.c_str());
                ImGui::PopStyleColor();
                continue;
            }

            if (!inst->loaded) continue;

            anyFound = true;
            char buf[128];
            sprintf(buf, "[File] %s (%s)", inst->name.c_str(), id.c_str());

            if (ImGui::Selectable(buf)) {
                auto path = SaveFileDlg();
                if (!path.empty()) {
                    if (InstMgr.SaveInstance(id, path.c_str())) {
                        Log("Saved %s", inst->name.c_str());
                    }
                    else {
                        Log("Failed to save %s", inst->name.c_str());
                    }
                }
                g_saveSelectDlgOpen = false;
            }
        }

        if (!anyFound) {
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "No file instances available to save");
        }

        ImGui::Separator();
        if (ImGui::Button("Cancel", ImVec2(-1, 0))) {
            g_saveSelectDlgOpen = false;
        }
    }
    ImGui::End();
}


// ACTIONS

static void DoOpen() {
    auto path = OpenFileDlg();
    if (!path.empty()) {
        FlightLog("open file requested\n");
        // x10-duzeltme-6: ayni exe zaten aciksa YENI kopye acma — mevcut
        // ornegine odaklan ("ayni exe icin 2 disasm" sikayetinin cozumu)
        std::string already = InstMgr.FindByPath(path);
        if (!already.empty()) {
            InstanceInfo* inst = InstMgr.GetInstance(already);
            if (inst) {
                NavPushDisasm(inst->viewAddr, "Entry Point", inst);
                NavPushHex(inst->hexAddr, "Base", inst);
                SetPanelFocus(FOCUS_DISASM, inst);
                Log("Already open: %s (existing instance focused)",
                    InstMgr.GetDisplayName(already).c_str());
            }
            return;
        }
        std::string id = InstMgr.CreateFileInstance(path);
        if (!id.empty()) {
            FlightLog("file loaded: %s (instance %s)\n",
                InstMgr.GetDisplayName(id).c_str(), id.c_str());
            InstanceInfo* inst = InstMgr.GetInstance(id);
            if (inst) {
                NavPushDisasm(inst->viewAddr, "Entry Point", inst);
                NavPushHex(inst->hexAddr, "Base", inst);
                g_stringCache.clear();
            }
            Log("Loaded: %s", InstMgr.GetDisplayName(id).c_str());
            SetPanelFocus(FOCUS_DISASM, inst);
            // x11: kabuga haber ver — recents listesi + FirstLook'dan SimRevWorld'e gec
            sys::SysNotifyProjectOpened(std::string(path.begin(), path.end()),
                InstMgr.GetDisplayName(id));
        }
        else {
            // FIX: show the exact failing step (read/parse PE, memory image,
            // or disassembler init) instead of a generic message.
            const std::string& why = InstMgr.lastLoadError;
            Log("Failed to load file%s%s",
                why.empty() ? "" : " - ", why.empty() ? "" : why.c_str());
        }
    }
}

static void DoSave() {
    if (InstMgr.GetInstanceCount() == 0) {
        Log("No instances to save");
        return;
    }

    int saveableCount = 0;
    std::string firstSaveableId;
    for (auto& id : InstMgr.GetInstanceIds()) {
        if (InstMgr.CanSaveInstance(id)) {
            saveableCount++;
            if (firstSaveableId.empty()) firstSaveableId = id;
        }
    }

    if (saveableCount == 0) {
        Log("No file instances to save (process instances cannot be saved)");
        return;
    }

    if (saveableCount == 1) {
        auto path = SaveFileDlg();
        if (!path.empty()) {
            if (InstMgr.SaveInstance(firstSaveableId, path.c_str())) {
                Log("Saved %s", InstMgr.GetDisplayName(firstSaveableId).c_str());
            }
            else {
                Log("Failed to save");
            }
        }
    }
    else {
        g_saveSelectDlgOpen = true;
    }
}

static void DoBuildRefs() {
    InstanceInfo* inst = InstMgr.GetActiveInstance();
    if (inst && inst->loaded && !g_refBuilding) {
        g_refBuilding = true;
        g_refProg = 0;
        g_refBuildingInstanceId = inst->id;
        std::string instId = inst->id;
        std::thread([instId]() {
            InstanceInfo* i = InstMgr.GetInstance(instId);
            if (i) {
                i->refs.Build(i->mem, i->dis, [](int p) { g_refProg = p; });
                i->refsBuilt = true;
            }
            g_refBuilding = false;
            Log("Refs built for %s: %zu", InstMgr.GetDisplayName(instId).c_str(),
                i ? i->refs.refs.size() : 0);
            }).detach();
    }
}

static void DoUndo() {
    InstanceInfo* inst = InstMgr.GetActiveInstance();
    if (inst && inst->undo.Undo(inst->mem)) {
        Log("Undo");
        g_disPreBufferValid = false;
    }
}

static void DoRedo() {
    InstanceInfo* inst = InstMgr.GetActiveInstance();
    if (inst && inst->undo.Redo(inst->mem)) {
        Log("Redo");
        g_disPreBufferValid = false;
    }
}

static void DoNavBack() {
    if (g_focusedPanel == FOCUS_HEXDUMP) NavBackHex();
    else NavBackDisasm();
}

static void DoNavForward() {
    if (g_focusedPanel == FOCUS_HEXDUMP) NavForwardHex();
    else NavForwardDisasm();
}

static void DoGoto() {
    g_gotoOpen = true;
    InstanceInfo* inst = InstMgr.GetActiveInstance();
    u64 a = 0;
    if (inst) {
        if (g_focusedPanel == FOCUS_HEXDUMP) a = inst->hexAddr;
        else if (inst->selAddr) a = inst->selAddr;
        else a = inst->viewAddr;
    }
    std::string f = FormatAddressForGoto(a, inst);
    strncpy(g_gotoBuf, f.c_str(), sizeof(g_gotoBuf) - 1);
    g_gotoBuf[sizeof(g_gotoBuf) - 1] = 0;
}

static void DoToggleModuleNames() {
    g_showModuleNames = !g_showModuleNames;
    Log("Module names: %s", g_showModuleNames ? "ON" : "OFF");
}


// SETUP

static void Setup() {
    // === IMPORTS.H CALLBACK SETUP ===
    ImportParser::g_ctx.showHexPrefix = &g_showHexPrefix;
    ImportParser::g_ctx.isAnyDialogOpen = IsAnyDialogOpen;
    ImportParser::g_ctx.getSlotForInstance = GetSlotForInstance;
    ImportParser::g_ctx.logFunc = [](const std::string& s) { Log("%s", s.c_str()); };
    ImportParser::g_ctx.navGotoWithSwitch = [](u64 addr, const char* lbl, bool upD, bool upH, InstanceInfo* inst) {
        NavGotoWithSwitch(addr, lbl, upD, upH, inst);
    };

    // Focus system callbacks for imports.h
    ImportParser::g_ctx.setFocusPanel = [](int panel, InstanceInfo* inst) {
        SetPanelFocus((FocusedPanel)panel, inst);
    };
    ImportParser::g_ctx.requestFocusToDisasm = [](InstanceInfo* inst) {
        RequestFocusTransfer(FOCUS_DISASM, inst ? inst->id : "");
    };
    ImportParser::g_ctx.isFocused = [](int panel, InstanceInfo* inst) -> bool {
        return IsPanelFocused((FocusedPanel)panel, inst);
    };

    GUI.Init(g_hwnd, "MVP Analyzer Pro");

    // Tab renderer'ları kaydet - IMPORTS artık ImportParser'dan geliyor
    GUIMgr.RegisterTabRenderer(DynamicTabType::Imports, ImportParser::RenderImportsForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::Sections, RenderSectionsForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::Disasm, RenderDisasmForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::HexDump, RenderHexDumpForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::NavDis, RenderNavDisasmForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::NavHex, RenderNavHexForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::NavEdit, RenderNavEditsForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::NavSearch, RenderNavSearchForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::HWBP, RenderHWBPForInstance);
    GUIMgr.RegisterTabRenderer(DynamicTabType::Strings, RenderStringsForInstance);

    // Default layout
    GUIMgr.InitDefaultLayout();

    // FIX (close-tab bug): GUIMgr bookkeeping must be cleaned when a tab is
    // closed, otherwise the DynamicTab record stayed forever and was written
    // back into Config.cfg / layout.cfg as a dead entry (and the Add Tabs
    // dialog kept saying "(exists at slot N)" for a closed tab).
    GUI.OnTabClosed = [](const std::string& tabId) {
        GUIMgr.RemoveTab(tabId);
    };

    // FIX (x1-class): keep GUIManager's DynamicTab.panelId in sync when a tab
    // is moved by drag&drop / floating. Stale panel ids made RemovePanelColumn
    // relocate tabs into removed panels and made session save/load disagree
    // with the real layout, which eventually crashed when a restored tab was
    // docked next to Disasm (dead panel id lookup).
    GUI.OnTabPanelChanged = [](const std::string& tabId, const std::string& newPanelId) {
        FlightLog("tab %s -> panel %s\n", tabId.c_str(), newPanelId.c_str());
        if (DynamicTab* dt = GUIMgr.GetTab(tabId)) {
            dt->panelId = newPanelId;
        }
    };

    // Log tab (instance-bağımsız)
    GUI.CreateTab("log", "Log", RenderLogTab);

    // Default paneller
    GUI.CreatePanel(PanelSlot::LeftTop, {});
    GUI.CreatePanel(PanelSlot::LeftBot, { "log" });
    GUI.CreatePanel(PanelSlot::CenterTop, {});
    GUI.CreatePanel(PanelSlot::CenterBot, {});
    GUI.CreatePanel(PanelSlot::RightTop, {});
    GUI.CreatePanel(PanelSlot::RightBot, {});

    LoadConfig();
    GUI.LoadLayout("layout.cfg");
    UpdateThemeColors();
    ApplyThemeToGUI();

    // AUTO-TAB CALLBACK - Sadece ilk instance için
    InstMgr.OnInstanceCreated = [](const std::string& id) {
        FlightLog("instance created: %s\n", id.c_str());
        AutoCreateTabsForInstance(id);

        // Enhanced imports için
        InstanceInfo* inst = InstMgr.GetInstance(id);
        if (inst) {
            ImportParser::EnhanceInstance(inst);
            FlightLog("imports enhanced for %s\n", id.c_str());
        }
    };

    // Instance kaldırılınca nav temizle
    InstMgr.OnInstanceRemoved = [](const std::string& id) {
        g_navHistoryDisasm.erase(
            std::remove_if(g_navHistoryDisasm.begin(), g_navHistoryDisasm.end(),
                [&id](const NavEntry& e) { return e.instanceId == id; }),
            g_navHistoryDisasm.end());
        g_navHistoryHex.erase(
            std::remove_if(g_navHistoryHex.begin(), g_navHistoryHex.end(),
                [&id](const NavEntry& e) { return e.instanceId == id; }),
            g_navHistoryHex.end());
        g_editHistory.erase(
            std::remove_if(g_editHistory.begin(), g_editHistory.end(),
                [&id](const EditHistoryEntry& e) { return e.instanceId == id; }),
            g_editHistory.end());
        g_hwbps.erase(
            std::remove_if(g_hwbps.begin(), g_hwbps.end(),
                [&id](const HWBPEntry& e) { return e.instanceId == id; }),
            g_hwbps.end());
        g_navSearchResults.erase(
            std::remove_if(g_navSearchResults.begin(), g_navSearchResults.end(),
                [&id](const SearchResult& e) { return e.instanceId == id; }),
            g_navSearchResults.end());

        g_navIndexDisasm = std::min(g_navIndexDisasm, (int)g_navHistoryDisasm.size() - 1);
        g_navIndexHex = std::min(g_navIndexHex, (int)g_navHistoryHex.size() - 1);

        if (g_disPreBufferInstanceId == id) {
            g_disPreBufferValid = false;
        }

        // Focus instance temizle
        if (g_focusedInstanceId == id) {
            g_focusedInstanceId.clear();
        }

        // Import parser data temizle
        ImportParser::ClearData(id);

        Log("Instance removed - tabs now show shifted instances");
    };

    // === FILE MENU ===
    GUI.AddMenuItem("File", "Open", DoOpen, "Ctrl+O");
    GUI.AddMenuItem("File", "Attach Process...", []() { g_newInstanceDlgOpen = true; }, "Ctrl+N");
    GUI.AddMenuItem("File", "Save", DoSave, "Ctrl+S");
    GUI.AddMenuSeparator("File");
    GUI.AddMenuItem("File", "Manage Instances...", []() { g_instanceManagerDlgOpen = true; }, "Ctrl+I");
    GUI.AddMenuSeparator("File");
    GUI.AddMenuItem("File", "Exit", []() { GUI.RequestClose(); }, "Alt+F4");

    // === EDIT MENU ===
    GUI.AddMenuItem("Edit", "Undo", DoUndo, "Ctrl+Z");
    GUI.AddMenuItem("Edit", "Redo", DoRedo, "Ctrl+Y");
    GUI.AddMenuSeparator("Edit");
    GUI.AddMenuItem("Edit", "Go to", DoGoto, "Ctrl+G");

    // === VIEW MENU ===
    GUI.AddMenuItem("View", "Add Tabs...", []() { g_addTabsDlgOpen = true; }, "Ctrl+T");
    GUI.AddMenuSeparator("View");
    GUI.AddMenuItem("View", "Fonts", OpenFontSettings);
    GUI.AddMenuItem("View", "Display", []() { g_displaySettingsOpen = true; });
    GUI.AddMenuItem("View", "Columns", []() { g_columnSettingsOpen = true; });
    GUI.AddMenuSeparator("View");
    GUI.AddMenuItem("View", "Module Names", DoToggleModuleNames, "Ctrl+M");

    // === ANALYSIS MENU ===
    GUI.AddMenuItem("Analysis", "Build Refs", DoBuildRefs, "Ctrl+Shift+R");
    GUI.AddMenuItem("Analysis", "Code Injection...", []() { g_injDlgOpen = true; }, "Ctrl+J");
    GUI.AddMenuSeparator("Analysis");
    GUI.AddMenuItem("Analysis", "Allocate Memory...", []() { g_freeMemDlgOpen = true; }, "Ctrl+Alt+A");

    // === TOOLBAR ===
    GUI.AddToolbarButton("Open", DoOpen, "Open File (Ctrl+O)");
    GUI.AddToolbarButton("Attach", []() { g_newInstanceDlgOpen = true; }, "Attach Process (Ctrl+N)");
    GUI.AddToolbarButton("Save", DoSave, "Save (Ctrl+S)");
    GUI.AddToolbarSeparator();

    GUI.AddToolbarButton("Inst", []() { g_instanceManagerDlgOpen = true; }, "Manage Instances (Ctrl+I)");
    GUI.AddToolbarButton("+Tabs", []() { g_addTabsDlgOpen = true; }, "Add Tabs (Ctrl+T)");
    GUI.AddToolbarSeparator();

    GUI.AddToolbarButton("+Col", []() {
        if (GUI.AddColumn()) Log("Added column");
        }, "Add Panel Column");

    GUI.AddToolbarButton("-Col", []() {
        if (GUI.RemoveColumn()) Log("Removed column");
        }, "Remove Panel Column");
    GUI.AddToolbarSeparator();

    GUI.AddToolbarButton("Refs", DoBuildRefs, "Build Refs (Ctrl+Shift+R)");
    GUI.AddToolbarSeparator();

    GUI.AddToolbarButton("<", DoNavBack, "Back (Alt+Left)");
    GUI.AddToolbarButton(">", DoNavForward, "Forward (Alt+Right)");
    GUI.AddToolbarSeparator();

    GUI.AddToolbarButton("Undo", DoUndo, "Undo (Ctrl+Z)");
    GUI.AddToolbarButton("Redo", DoRedo, "Redo (Ctrl+Y)");
    GUI.AddToolbarSeparator();

    // Instance selector widget
    GUI.AddToolbarWidget([]() {
        auto instances = InstMgr.GetAllInstances();
        if (instances.empty()) {
            ImGui::Text("No files");
            return;
        }

        std::string activeId = InstMgr.GetActiveInstanceId();
        InstanceInfo* active = InstMgr.GetInstance(activeId);

        ImGui::SetNextItemWidth(120);
        if (ImGui::BeginCombo("##inst", active ? active->shortName.c_str() : "Select")) {
            for (auto* inst : instances) {
                bool selected = (inst->id == activeId);
                int slot = GetSlotForInstance(inst->id);
                char label[256];
                sprintf(label, "[%d] %s", slot, inst->name.c_str());
                if (ImGui::Selectable(label, selected)) {
                    InstMgr.SetActiveInstance(inst->id);
                }
            }
            ImGui::EndCombo();
        }
        });
    GUI.AddToolbarSeparator();

    GUI.AddToolbarWidget([]() {
        ImGui::Text("Lines:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(50);
        if (ImGui::InputInt("##vl", &g_disVisibleLines, 0, 0))
            g_disVisibleLines = std::clamp(g_disVisibleLines, 10, 200);
        });
    GUI.AddToolbarSeparator();

    GUI.AddToolbarWidget([]() {
        if (ImGui::Checkbox("Mod", &g_showModuleNames)) {}
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Module names (Ctrl+M)");
        });
    GUI.AddToolbarSeparator();

    GUI.AddToolbarWidget([]() {
        ImGui::Checkbox("0x", &g_showHexPrefix);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Hex prefix");
        });
    GUI.AddToolbarSeparator();

    GUI.AddToolbarWidget([]() {
        const char* th[] = { "Dark","Light" };
        int ti = (g_themeMode == ThemeMode::Dark) ? 0 : 1;
        ImGui::SetNextItemWidth(60);
        if (ImGui::Combo("##th", &ti, th, 2)) {
            g_themeMode = (ti == 0) ? ThemeMode::Dark : ThemeMode::Light;
            UpdateThemeColors();
            ApplyThemeToGUI();
        }
        });
    GUI.AddToolbarSeparator();

    GUI.AddToolbarWidget([]() {
        if (g_refBuilding) {
            ImGui::Text("Refs: %d%%", (int)g_refProg);
        }
        else {
            ImGui::Text("Inst: %zu", InstMgr.GetInstanceCount());
        }
        });
    GUI.AddToolbarSeparator();

    GUI.AddToolbarWidget([]() {
        InstanceInfo* inst = InstMgr.GetActiveInstance();
        if (!inst || !inst->loaded) return;
        bool aslr = (inst->pe.dllCharacteristics & 0x40) != 0;
        ImGui::PushStyleColor(ImGuiCol_Text, aslr ? ImVec4(1, 0.5f, 0.5f, 1) : ImVec4(0.5f, 1, 0.5f, 1));
        if (ImGui::Button(aslr ? "ASLR:ON" : "ASLR:OFF", ImVec2(70, 0))) {
            if (aslr) {
                inst->pe.DisableASLR();
                Log("ASLR disabled for %s", inst->name.c_str());
            }
        }
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(aslr ? "Click to disable ASLR" : "ASLR disabled");
        });

    Log("MVP Analyzer Pro - Slot-Based Tab System");
    Log("Slot 1 = First instance, Slot 2 = Second instance, etc.");
    Log("Tabs auto-shift when instances are removed");
    Log("Ctrl+O: Open | Ctrl+N: Attach | Ctrl+T: Add Tabs | Ctrl+I: Instances");
    Log("Ctrl+J: Code Injection | Ctrl+Alt+A: Allocate Memory");

#ifdef MVP_NORMAL_FORM
    // === v11 (x10): AGAC TABANLI FORM MOTORU (NormalForm) =====================
    // Mevcut cekirdek (disasm/hex/imports render'lari, kisayollar, diyaloglar)
    // aynen durur; panel yerlesimi ve sekme yonetimi yeni motora gecer.
    {
        using namespace ui_form;
        int formVariant = 0;
#ifdef MVP_FORM_VARIANT
        formVariant = MVP_FORM_VARIANT;
#endif
        ui_form::g_ctx.getInstanceForSlot = [](int slot) -> InstanceInfo* {
            return GUIMgr.GetInstanceForSlot(slot);
        };
        ui_form::g_ctx.openFile = [] { RunAfterFrame([] { DoOpen(); }); };
        ui_form::g_ctx.attachProcess = [] { g_newInstanceDlgOpen = true; };
        ui_form::g_ctx.quit = [] { GUI.RequestClose(); };

        // gercek icerik cizicileri (aynı motorun gorunum kayitlari)
        FormRegisterView("imports", "Imports", ImportParser::RenderImportsForInstance);
        FormRegisterView("sections", "Sections", RenderSectionsForInstance);
        FormRegisterView("disasm", "Disasm", RenderDisasmForInstance);
        FormRegisterView("hexdump", "HexDump", RenderHexDumpForInstance);
        FormRegisterView("navdis", "NavDis", RenderNavDisasmForInstance);
        FormRegisterView("navhex", "NavHex", RenderNavHexForInstance);
        FormRegisterView("navedit", "Edits", RenderNavEditsForInstance);
        FormRegisterView("navsearch", "Search", RenderNavSearchForInstance);
        FormRegisterView("hwbp", "HWBP", RenderHWBPForInstance);
        FormRegisterView("strings", "Strings", RenderStringsForInstance);
        FormRegisterView("log", "Log", [](InstanceInfo*) { RenderLogTab(); });

        FormInit(formVariant);

        // ornek olaylari: eski kayit defteri calismaya devam eder,
        // form motoru kendi sekmelerini de olusturur/kapar
        auto legacyCreated = InstMgr.OnInstanceCreated;
        InstMgr.OnInstanceCreated = [legacyCreated](const std::string& id) {
            if (legacyCreated) legacyCreated(id);
            FormOnInstanceCreated(GetSlotForInstance(id));
        };
        auto legacyRemoved = InstMgr.OnInstanceRemoved;
        InstMgr.OnInstanceRemoved = [legacyRemoved](const std::string& id) {
            if (legacyRemoved) legacyRemoved(id);
            FormOnInstanceRemoved(GetSlotForInstance(id));
        };

        // ---- x11: YeniNesil kabugu (SystemTab: FirstLook/SimRevWorld/Resources)
        sys::SysCtx sctx;
        sctx.openFile       = [] { RunAfterFrame([] { DoOpen(); }); };
        sctx.attachProcess  = [] { g_newInstanceDlgOpen = true; };
        sctx.saveFile       = [] { RunAfterFrame([] { DoSave(); }); };
        sctx.listInstances  = [] {
            std::vector<sys::InstBrief> v;
            auto ids = InstMgr.GetIds();
            for (size_t i = 0; i < ids.size(); i++) {
                InstanceInfo* in = InstMgr.GetInstance(ids[i]);
                if (!in) continue;
                sys::InstBrief b;
                b.slot = GetSlotForInstance(ids[i]);
                b.name = in->name.empty() ? InstMgr.GetDisplayName(ids[i]) : in->name;
                b.loaded = in->loaded;
                v.push_back(b);
            }
            return v;
        };
        sctx.selectInstance = [](int slot) {
            auto ids = InstMgr.GetIds();
            for (auto& id : ids)
                if (GetSlotForInstance(id) == slot) { InstMgr.SetActiveInstance(id); break; }
        };
        sctx.removeInstance = [](int slot) {
            auto ids = InstMgr.GetIds();
            for (auto& id : ids)
                if (GetSlotForInstance(id) == slot) {
                    std::string rid = id;
                    RunAfterFrame([rid]() { InstMgr.RemoveInstance(rid); });
                    break;
                }
        };
        sctx.gotoAddress = [](const char* q) {
            // hex adres dogrudan disasm'a; degilse mevcut arama diyaloğu
            if (!q || !*q) return;
            const char* p = q;
            if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) p += 2;
            bool hex = true;
            for (const char* c = p; *c; c++)
                if (!isxdigit((unsigned char)*c)) { hex = false; break; }
            if (hex && *p) {
                unsigned long long a = strtoull(p, nullptr, 16);
                InstanceInfo* in = InstMgr.GetActiveInstance();
                if (in && in->loaded) { NavPushDisasm(a, "Arama", in); return; }
            }
            g_gotoOpen = true;        // adres/simge girisi icin mevcut Git diyaloğu
        };
        sys::SystemTabInit(sctx);
    }
#endif
}


// SHORTCUTS - Global shortcuts work regardless of focus (except when dialog is open)

static void HandleGlobalShortcuts() {
    if (IsAnyDialogOpen()) return;
    ImGuiIO& io = ImGui::GetIO();

    // Global shortcuts - work regardless of which panel is focused
    // FIX (crash after file open): Ctrl+O also ran the modal dialog and the
    // instance/tab creation inside the open frame; defer like the buttons.
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) RunAfterFrame([] { DoOpen(); });
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_N, false)) g_newInstanceDlgOpen = true;
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) DoSave();
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_G, false)) DoGoto();
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_M, false)) {
        if (io.KeyAlt) {
            g_freeMemDlgOpen = true;
        }
        else {
            DoToggleModuleNames();
        }
    }
    if (io.KeyCtrl && io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_R, false)) DoBuildRefs();
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z, false)) DoUndo();
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y, false)) DoRedo();
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_I, false)) g_instanceManagerDlgOpen = true;
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_T, false)) g_addTabsDlgOpen = true;
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_J, false)) g_injDlgOpen = true;
    if (io.KeyAlt && ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false)) DoNavBack();
    if (io.KeyAlt && ImGui::IsKeyPressed(ImGuiKey_RightArrow, false)) DoNavForward();
    if (io.KeyCtrl && io.KeyAlt && ImGui::IsKeyPressed(ImGuiKey_A, false)) g_freeMemDlgOpen = true;
}


// MAIN

// ---------------------------------------------------------------------------
// Crash diagnostics v7.
//
// What the v6 logs showed: read access violations INSIDE a system DLL (a
// string-length-scan function - the two faulting PCs were 0x28 bytes apart)
// on heap pointers: one unaligned (0x00D4F343), one exactly page-aligned
// (0x00208000, a scan that reached an unmapped page). The x86 -O1 build has
// no frame pointers, so the v6 stack walk caught one frame only and could
// not name the caller. v7 records everything needed to pinpoint it:
//   - a vectored exception handler (runs FIRST, x86 and x64 alike): the
//     module NAME of the faulting address, registers, the instruction bytes
//     at the faulting EIP, an EBP-chain walk from the exception CONTEXT, a
//     raw stack scan annotated with module names (module+offset = function
//     on the developer side), and the flight recorder (which tab/panel was
//     being rendered, what the app did last);
//   - IM_ASSERT / std::terminate / abort keep writing the same file.
#include <csignal>
static bool g_crashLogged = false;

static void ModuleOf(void* a, char* out, size_t n) {
    HMODULE m = nullptr;
    if (a && GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)a, &m) && m) {
        char p[MAX_PATH] = { 0 };
        GetModuleFileNameA(m, p, MAX_PATH);
        const char* b = strrchr(p, '\\');
        snprintf(out, n, "%s+0x%llX", b ? b + 1 : p,
            (unsigned long long)((char*)a - (char*)m));
    }
    else snprintf(out, n, "0x%p", a);
}

// VirtualQuery-probed read: the crash log must never fault itself.
static size_t SafeRead(const void* src, void* dst, size_t n) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!src || VirtualQuery(src, &mbi, sizeof(mbi)) != sizeof(mbi)) return 0;
    if (mbi.State != MEM_COMMIT) return 0;
    size_t avail = (size_t)((char*)mbi.BaseAddress + mbi.RegionSize - (const char*)src);
    if (n > avail) n = avail;
    memcpy(dst, src, n);
    return n;
}

static void WriteCrashLog(const char* kind, const char* detail, EXCEPTION_POINTERS* ep = nullptr) {
    char path[MAX_PATH] = { 0 };
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (char* s = strrchr(path, '\\')) *(s + 1) = 0;
    else *path = 0;
    strcat(path, "crash_log.txt");

    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;

    char b[8192];
    int n = 0;
    n += snprintf(b + n, sizeof(b) - (size_t)n,
        "MVPimguiForm crash log (v9)\nkind: %s\n%s\n", kind, detail ? detail : "");
    if (ep && ep->ExceptionRecord) {
        const EXCEPTION_RECORD* er = ep->ExceptionRecord;
        char mod[96];
        ModuleOf(er->ExceptionAddress, mod, sizeof(mod));
        n += snprintf(b + n, sizeof(b) - (size_t)n, "exception 0x%08lX at %s\n",
            (unsigned long)er->ExceptionCode, mod);
        if (er->ExceptionCode == 0xC0000005 && er->NumberParameters >= 2) {
            const char* kd = er->ExceptionInformation[0] == 8 ? "execute"
                : (er->ExceptionInformation[0] ? "write to" : "read from");
            n += snprintf(b + n, sizeof(b) - (size_t)n, "access violation: %s 0x%p\n",
                kd, (void*)er->ExceptionInformation[1]);
        }
    }
    if (ep && ep->ContextRecord) {
        CONTEXT* c = ep->ContextRecord;
#if defined(__x86_64__) || defined(_M_X64)
        n += snprintf(b + n, sizeof(b) - (size_t)n,
            "regs: rip=%p rsp=%p rbp=%p rax=%p rcx=%p rdx=%p r8=%p r9=%p\n",
            (void*)c->Rip, (void*)c->Rsp, (void*)c->Rbp, (void*)c->Rax,
            (void*)c->Rcx, (void*)c->Rdx, (void*)c->R8, (void*)c->R9);
        const void* ip = (const void*)c->Rip;
        const void* sp = (const void*)c->Rsp;
        const void* bp = (const void*)c->Rbp;
#else
        n += snprintf(b + n, sizeof(b) - (size_t)n,
            "regs: eip=%p esp=%p ebp=%p eax=%p ebx=%p ecx=%p edx=%p esi=%p edi=%p\n",
            (void*)c->Eip, (void*)c->Esp, (void*)c->Ebp, (void*)c->Eax,
            (void*)c->Ebx, (void*)c->Ecx, (void*)c->Edx, (void*)c->Esi, (void*)c->Edi);
        const void* ip = (const void*)c->Eip;
        const void* sp = (const void*)c->Esp;
        const void* bp = (const void*)c->Ebp;
#endif
        u8 ib[16] = {};
        size_t got = SafeRead(ip, ib, sizeof(ib));
        n += snprintf(b + n, sizeof(b) - (size_t)n, "code at faulting eip (%zu bytes):", got);
        for (size_t i = 0; i < got; i++) n += snprintf(b + n, sizeof(b) - (size_t)n, " %02X", ib[i]);
        n += snprintf(b + n, sizeof(b) - (size_t)n, "\n");

        // frame-pointer chain from the exception context; x86 -O1 builds
        // often lack frame pointers, so the stack scan below is the real net
        uintptr_t fp = (uintptr_t)bp;
        n += snprintf(b + n, sizeof(b) - (size_t)n, "ebp chain:\n");
        for (int i = 0; i < 24 && n < (int)sizeof(b) - 160; i++) {
            uintptr_t v[2] = {};
            if (SafeRead((void*)fp, v, sizeof(v)) != sizeof(v)) break;
            char mod[96];
            ModuleOf((void*)v[1], mod, sizeof(mod));
            n += snprintf(b + n, sizeof(b) - (size_t)n, "  %02d  %s\n", i, mod);
            if (v[0] <= fp || v[0] > fp + 0x200000) break;
            fp = v[0];
        }

        // raw stack words that point into a module: module+offset resolves to
        // a function name on the developer side, so this recovers the call
        // chain even without frame pointers. v8: scan 256 words (the app's
        // return address sits ~500 bytes deep, past the CRT frames) and list
        // the exe's own frames first - those name the crashing source line.
        n += snprintf(b + n, sizeof(b) - (size_t)n, "stack scan 256 words (exe frames first):\n");
        uintptr_t w[256] = {};
        size_t ws = SafeRead(sp, w, sizeof(w));
        int shown = 0;
        for (int pass = 0; pass < 2 && shown < 80; pass++) {
            for (size_t i = 0; i < ws / sizeof(uintptr_t) && shown < 80; i++) {
                if (!w[i]) continue;
                char mod[96];
                ModuleOf((void*)w[i], mod, sizeof(mod));
                if (!strstr(mod, "+0x")) continue;
                bool isExe = strstr(mod, "MVPimguiForm") != nullptr;
                if ((pass == 0) != isExe) continue;      // pass 0: exe only
                n += snprintf(b + n, sizeof(b) - (size_t)n, "  [esp+%03zu] 0x%0*llX  %s\n",
                    i * sizeof(uintptr_t), (int)(sizeof(uintptr_t) * 2),
                    (unsigned long long)w[i], mod);
                shown++;
                if (n >= (int)sizeof(b) - 200) break;
            }
        }

        // v8: any printf format strings referenced on the stack - the crashing
        // call's format is among them, which pins the source line even when
        // the return address is ambiguous
        n += snprintf(b + n, sizeof(b) - (size_t)n, "format strings found on the stack:\n");
        int fmts = 0;
        for (size_t i = 0; i < ws / sizeof(uintptr_t) && fmts < 12 && n < (int)sizeof(b) - 240; i++) {
            if (!w[i]) continue;
            char mod[96];
            ModuleOf((void*)w[i], mod, sizeof(mod));
            if (!strstr(mod, "MVPimguiForm")) continue;  // only our .rdata strings
            char cand[96] = {};
            size_t got = SafeRead((void*)w[i], cand, sizeof(cand) - 1);
            if (!got) continue;
            cand[got] = 0;
            if (!strchr(cand, '%') || !isprint((unsigned char)cand[0])) continue;
            for (char* c = cand; *c; c++) if (!isprint((unsigned char)*c)) { *c = 0; break; }
            if (strlen(cand) < 3) continue;
            n += snprintf(b + n, sizeof(b) - (size_t)n, "  [esp+%03zu] \"%s\"\n", i * sizeof(uintptr_t), cand);
            fmts++;
        }
    }

    // flight recorder: what the app did last and what was being rendered
    n += snprintf(b + n, sizeof(b) - (size_t)n, "last renderer: %s\nflight recorder:\n%s\n",
        g_flightWhere, g_flight);

    DWORD wr = 0;
    WriteFile(f, b, (DWORD)n, &wr, nullptr);
    CloseHandle(f);
}

// The IM_ASSERT sink (see ImGui/imconfig.h). Writes the log, then shows the
// exact assert so the crash can be reported without a debugger.
extern "C" void MVPImGuiAssertFail(const char* expr, const char* file, int line) {
    char detail[512];
    snprintf(detail, sizeof(detail), "ImGui assert failed:\n  %s\n  %s:%d", expr, file, line);
    g_crashLogged = true;                       // one report is enough
    WriteCrashLog("IM_ASSERT", detail);
    char msg[1024];
    snprintf(msg, sizeof(msg),
        "MVPimguiForm v9 - ImGui assert:\n\n%s\n\nDetay crash_log.txt dosyasina yazildi.\nBu mesaji ve o dosyayi gonderin.", detail);
    MessageBoxA(nullptr, msg, "MVPimguiForm assert", MB_OK | MB_ICONERROR);
    _exit(3);
}

static void MVPAbortReport(const char* kind) {
    g_crashLogged = true;
    WriteCrashLog(kind, "abort()/std::terminate: uncaught C++ exception or explicit abort");
    MessageBoxA(nullptr,
        "MVPimguiForm v9 - beklenmeyen kapanis (abort/terminate).\n\nDetay crash_log.txt dosyasina yazildi.\nBu mesaji ve o dosyayi gonderin.",
        "MVPimguiForm crash", MB_OK | MB_ICONERROR);
    _exit(4);
}

static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ep) {
    if (!g_crashLogged) { g_crashLogged = true; WriteCrashLog("unhandled exception", "", ep); }
    return EXCEPTION_CONTINUE_SEARCH;   // Windows still shows its own dialog
}

// v7: runs FIRST on every exception, on x86 and x64 alike. C++ exceptions
// (0xE06D7EF3) may still be caught by the app, so only the fatal kinds are
// logged; the normal exception flow is untouched either way.
static LONG WINAPI VehHandler(EXCEPTION_POINTERS* ep) {
    if (!g_crashLogged && ep && ep->ExceptionRecord) {
        DWORD c = ep->ExceptionRecord->ExceptionCode;
        if (c == 0xC0000005 || c == 0xC000001D || c == 0xC00000FD ||
            c == 0xC0000409 || c == 0xC0000017 || c == 0xC0000096) {
            g_crashLogged = true;
            WriteCrashLog("VEH first-chance (fatal)", "", ep);
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void CrashTerminateHandler() { MVPAbortReport("std::terminate"); }
static void CrashAbortHandler(int) { MVPAbortReport("abort/SIGABRT"); }

int WINAPI wWinMain(HINSTANCE hI, HINSTANCE, LPWSTR, int) {
    AddVectoredExceptionHandler(1, VehHandler);   // v7: first, on every exception
    SetUnhandledExceptionFilter(CrashHandler);
    FlightLog("app start (v9)\n");
    std::set_terminate(CrashTerminateHandler);
    std::signal(SIGABRT, CrashAbortHandler);
    WNDCLASSEXA wc = { sizeof(wc),CS_CLASSDC,WndProc,0,0,hI,0,LoadCursor(0,IDC_ARROW),0,0,"MVP",0 };
    RegisterClassExA(&wc);
    int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
    g_hwnd = CreateWindowExA(0, "MVP", "MVP Analyzer Pro", WS_POPUP | WS_VISIBLE,
        (sx - g_w) / 2, (sy - g_h) / 2, g_w, g_h, 0, 0, hI, 0);
    if (!InitD3D(g_hwnd)) return 1;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_dev, g_ctx);
    g_fonts.Load();
    Setup();

    while (!GUI.WantClose()) {
        MSG m;
        while (PeekMessage(&m, 0, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessage(&m);
            if (m.message == WM_QUIT) GUI.RequestClose();
        }
        if (GUI.WantClose()) break;
        if (g_fonts.NeedRebuild) g_fonts.Rebuild();

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Process focus transfer requests
        ProcessFocusRequests();

#ifdef MVP_NORMAL_FORM
        sys::SystemTabFrame();
#else
        GUI.RenderFullFrame();
#endif
        HandleGlobalShortcuts();

        // Dialoglar
        RenderGoto();
        RenderSearch();
        RenderEdit();
        RenderCopyDialog();
        RenderRefsPopup();
        RenderDisplaySettings();
        RenderFontDialog();
        RenderColumnSettings();
        RenderHexEditDialog();
        RenderInjectionDlg();
        RenderFreeMemDlg();
        RenderNewInstanceDialog();
        RenderSaveSelectDialog();
        RenderInstanceManagerDialog();
        RenderAddTabsDialog();

        ImGui::Render();
        float cl[4];
        if (g_themeMode == ThemeMode::Dark) { cl[0] = 0.03f; cl[1] = 0.03f; cl[2] = 0.05f; cl[3] = 1; }
        else { cl[0] = 0.94f; cl[1] = 0.94f; cl[2] = 0.94f; cl[3] = 1; }
        g_ctx->OMSetRenderTargets(1, &g_rtv, 0);
        g_ctx->ClearRenderTargetView(g_rtv, cl);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swap->Present(1, 0);

        // FIX (crash after file open / attach / close instance): run the
        // deferred instance and tab changes here - the frame is closed, no
        // renderer holds a pointer into them any more.
        if (!g_afterFrame.empty()) {
            std::vector<std::function<void()>> run = std::move(g_afterFrame);
            g_afterFrame.clear();
            for (auto& f : run) f();
        }
    }

    GUI.SaveLayout("layout.cfg");
    SaveConfig();
    GUI.Shutdown();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanD3D();
    DestroyWindow(g_hwnd);
    UnregisterClassA("MVP", hI);
    return 0;
}