#!/usr/bin/env python3
"""Extract the app's renderer layer from main.cpp into a harness include.

The functions and globals are cut out VERBATIM (line ranges found by symbol
name, brace-matched) so the harness compiles the real rendering code, not a
copy that could drift. Output: tests/app_renderers_extracted.inc
Any symbol the extracted code still needs lives in app_renderer_stubs.h.
"""
import re
import sys

SRC = "/home/z/my-project/work/MVPimguiForm/main.cpp"
DST = "/home/z/my-project/work/MVPimguiForm/tests/app_renderers_extracted.inc"

# extraction order = declaration order needed so every use is after its decl
SYMBOLS = [
    # types
    r"^enum class DisasmColumn \{",
    r"^struct ColumnConfig \{",
    r"^enum class HexViewType \{",
    r"^enum FocusedPanel \{",
    r"^struct HWBPEntry \{",
    r"^struct NavEntry \{",
    r"^struct EditHistoryEntry \{",
    r"^struct SymbolResult \{",
    r"^struct BranchLine \{",
    r"^struct OperandToken \{",
    r"^struct SearchResult \{",
    r"^struct ParsedAddress \{",
    # globals
    r"^static std::vector<ColumnConfig> g_columnOrder",
    r"^static int g_draggingColumnIdx",
    r"^static float g_resizeStartX",
    r"^static constexpr float MIN_COL_WIDTH",
    r"^static HexViewType g_hexViewType",
    r"^static bool g_hexAutoRowBytes",
    r"^static int g_hexBytesPerRow",
    r"^static int g_hexScrollMode",
    r"^static bool g_hexEditDlgOpen",
    r"^static bool g_useCustomBase",
    r"^static u64 g_displayBase",
    r"^static int g_disVisibleLines",
    r"^static u64 g_hexAnchor",
    r"^static bool g_gotoSelectAddress",
    r"^static bool g_hexHasSelection",
    r"^static bool g_hexSelectionFromAscii",
    r"^static bool g_hexHighNibble",
    r"^static char g_navSearchBuf",
    r"^static std::vector<SearchResult> g_navSearchResults",
    r"^static std::set<int> g_navSearchSelected",
    r"^static int g_navSearchLastClicked",
    r"^static std::vector<HWBPEntry> g_hwbps",
    r"^static u64 g_hexEditDlgAddr",
    r"^static char g_hexEditDlgBuf",
    r"^static HexViewType g_hexEditDlgType",
    r"^static const char\* GetHexViewName\(",
    r"^static int GetHexViewSize\(",
    r"^static bool g_disPreBufferValid",
    r"^static u64 g_disPreBufferStart",
    r"^static std::vector<NavEntry> g_navHistoryDisasm",
    r"^static int g_navIndexDisasm",
    r"^static std::unordered_map<u64, std::string> g_stringCache",
    r"^static std::vector<DisLine> g_disLines",
    r"^static std::set<u64> g_selectedAddrs",
    r"^static const std::set<std::string> g_regs32",
    r"^static std::vector<EditHistoryEntry> g_editHistory",
    r"^static std::string g_disPreBufferInstanceId",
    r"^static bool g_disPreBufferBuilt",
    r"^static u64 g_disPreBufferBuiltForTgt",
    r"^static FocusedPanel g_focusedPanel",
    r"^static std::string g_focusedInstanceId",
    r"^static bool g_requestFocusToDisasm",
    r"^static std::string g_requestFocusInstanceId",
    r"^static std::chrono::steady_clock::time_point g_keyDownTime",
    r"^static ImGuiKey g_lastKey",
    r"^static bool g_keyRepeating",
    r"^static int g_scrollHoldDir",
    r"^static const int KEY_REPEAT_DELAY_MS",
    r"^static const std::set<std::string> g_regs64",
    r"^static const std::set<std::string> g_regsSeg",
    r"^static const std::set<std::string> g_regsXmm",
    r"^static const std::set<std::string> g_regs8",
    r"^static const std::set<std::string> g_regs16",
    r"^static char g_gotoBuf",
    r"^static u64 g_editAddr",
    r"^static int g_maxBranchLane",
    r"^static std::vector<BranchLine> g_branchLines",
    r"^static std::vector<RefInfo> g_refsPopupList",
    r"^static std::unordered_map<u64, float> g_instrYPositions",

    # helpers (before the renderers that call them)
    r"^static void SetPanelFocus\(",
    r"^static bool IsPanelFocused\(",
    r"^static int GetSlotForInstance\(",
    r"^static u64 GetDisplayBase\(",
    r"^static void GetHexSelection\(",
    r"^static bool ShouldHandleKeyboard\(",
    r"^static bool IsRegister\(",
    r"^static bool IsHexNumber\(",
    r"^static bool IsModuleOffset\(",
    r"^static std::string FormatDisplayAddress\(",
    r"^static std::string FormatModuleOffset\(",
    r"^static SymbolResult FindSymbolAtAddress\(",
    r"^static std::string FormatAddressWithModule\(",
    r"^static int FindLineIndex\(",
    r"^static void CalculateBranchLines\(",
    r"^static DisLine MakePlaceholderLine\(",
    r"^static void BuildDisasmPreBuffer\(",
    r"^static std::vector<DisLine> GetDisasmLinesWithPreBuffer\(",
    r"^static std::vector<DisLine> DisasmFromProcess\(",
    r"^static std::vector<OperandToken> ParseOperandTokens\(",
    r"^static bool IsValidStringChar\(",
    r"^static std::string TryReadString\(",
    r"^static std::string DetectStringAtAddress\(",
    r"^static void RecordEditHistory\(",
    r"^static void NavPushDisasm\(",
    r"^static void NavPushHex\(",
    r"^static void NavGoto\(",
    r"^static void NavGotoWithSwitch\(",
    r"^static void NavGotoWithSource\(",
    r"^static bool NavBackDisasm\(",
    r"^static bool NavForwardDisasm\(",
    r"^static bool NavBackHex\(",
    r"^static bool NavForwardHex\(",
    r"^static void NavClearAll\(",
    r"^static std::string FormatOperandWithModule\(",
    r"^static u64 GetPreviousInstructionAddress\(",
    r"^static bool ParseSectionsFromProcessMemory\(",
    r"^static float ComputeSectionEntropy\(",
    r"^static std::string GetSectionFlagsStr\(",
    r"^static bool RenderCustomScrollbar\(",
    r"^static void RenderColumnHeaders\(",
    r"^static bool IsKeyPressedManual\(",
    # the renderers themselves
    r"^static ParsedAddress ParseAddressInput\(",
    r"^static void DoNavSearch\(",
    r"^static void OpenHexEditDialog\(",
    r"^static void RenderSectionsForInstance\(",
    r"^static void RenderDisasmForInstance\(",
    r"^static void RenderHexDumpForInstance\(",
    r"^static void RenderNavDisasmForInstance\(",
    r"^static void RenderNavHexForInstance\(",
    r"^static void RenderNavEditsForInstance\(",
    r"^static void RenderNavSearchForInstance\(",
    r"^static void RenderHWBPForInstance\(",
    r"^static void RenderStringsForInstance\(",
    r"^static void RenderLogTab\(",
]

lines = open(SRC, encoding="utf-8", errors="replace").read().split("\n")
used_starts = set()
out = ["// AUTO-GENERATED by scripts/extract_app_renderers.py - do not edit.",
       "// Verbatim extraction of the renderer layer from main.cpp; see the",
       "// script for the symbol list. app_renderer_stubs.h fills the rest.",
       "#include <regex>",
       ""]
missing = []

for pat in SYMBOLS:
    rx = re.compile(pat)
    start = None
    for i, ln in enumerate(lines):
        if i in used_starts:
            continue
        if rx.match(ln) and not ("(" in ln and "=" not in ln and ln.rstrip().endswith(";")):
            start = i          # skip function prototypes, keep definitions
            break
    if start is None:
        missing.append(pat)
        continue
    used_starts.add(start)
    # brace-match: a definition ends when depth returns to 0 and the line ends
    # with '}' or ';'; a plain declaration ends at its ';'
    depth = 0
    end = start
    for j in range(start, min(start + 4000, len(lines))):
        ln = lines[j]
        depth += ln.count("{") - ln.count("}")
        end = j
        if (depth <= 0 and ln.rstrip().endswith(("}", ";"))) or (depth == 0 and j == start and ln.rstrip().endswith(";")):
            break
    out.append("\n".join(lines[start:end + 1]))
    out.append("")

open(DST, "w").write("\n".join(out) + "\n")

if missing:
    print("NOT FOUND (add to stubs or fix the pattern):")
    for m in missing:
        print("  " + m)
    sys.exit(1)
n = sum(1 for _ in open(DST))
print(f"extracted {len(SYMBOLS)} symbols -> {DST} ({n} lines)")
