#pragma once
// Disasm.h - Disassembly View API
// All disassembly-related functionality centralized here

#include "globals.h"
#include "GUI_Skills.h"
#include "InstanceManager.h"
#include "Theme.h"
#include "Fonts.h"
#include <set>
#include <map>
#include <unordered_map>
#include <regex>
#include <chrono>
#include <functional>
#include <sstream>

// ============================================================================
// FORWARD DECLARATIONS & TYPES
// ============================================================================

enum class DisasmColumn { Address = 0, Bytes, Jump, Opcode, Comments, COUNT };

struct ColumnConfig {
    DisasmColumn type;
    float width;
    bool visible;
    const char* name;
};

struct BranchLine {
    int srcInstrIdx, dstInstrIdx;
    u64 srcAddr, dstAddr;
    int lane;
    ImU32 color;
    bool isCall, isConditional, isForward, isSelected;
};

struct ParsedAddress {
    u64 address;
    bool valid;
    std::string originalInput;
};

struct SymbolResult {
    std::string name;
    u64 baseAddr, offset;
    bool found, isExact;
};

// ============================================================================
// DISASM VIEW CLASS - Main API
// ============================================================================

class DisasmViewAPI {
public:
    static DisasmViewAPI& I() { static DisasmViewAPI inst; return inst; }

    // === Configuration ===
    bool showModuleNames = false;
    bool showHexPrefix = false;
    bool gotoSelectAddress = true;
    bool gotoBothPanels = false;
    int visibleLines = 40;
    int preBufferLines = 100;

    // Column configuration
    std::vector<ColumnConfig> columnOrder = {
        {DisasmColumn::Address, 180, true, "Address"},
        {DisasmColumn::Bytes, 180, true, "Bytes"},
        {DisasmColumn::Jump, 80, true, "Jump"},
        {DisasmColumn::Opcode, 320, true, "Opcode"},
        {DisasmColumn::Comments, 250, true, "Comments"}
    };

    // === State ===
    std::set<u64> selectedAddrs;

    // Pre-buffer state
    std::vector<DisLine> disLines;
    std::vector<DisLine> preBuffer;
    u64 preBufferStart = 0;
    u64 preBufferEnd = 0;
    bool preBufferValid = false;
    std::string preBufferInstanceId;

    // Branch lines
    std::vector<BranchLine> branchLines;
    int maxBranchLane = 0;
    std::unordered_map<u64, float> instrYPositions;

    // Dialog state
    bool gotoOpen = false;
    bool editOpen = false;
    bool copyOpen = false;
    char gotoBuf[256] = { 0 };
    char editBuf[128] = { 0 };
    char copyFromBuf[32] = { 0 };
    char copyToBuf[32] = { 0 };
    u64 editAddr = 0;

    // String cache
    std::unordered_map<u64, std::string> stringCache;

    // Register sets for syntax highlighting
    const std::set<std::string> regs32 = { "eax","ebx","ecx","edx","esi","edi","ebp","esp","eip" };
    const std::set<std::string> regs64 = { "rax","rbx","rcx","rdx","rsi","rdi","rbp","rsp","rip","r8","r9","r10","r11","r12","r13","r14","r15" };
    const std::set<std::string> regsSeg = { "cs","ds","es","fs","gs","ss" };
    const std::set<std::string> regsXmm = { "xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","xmm8","xmm9","xmm10","xmm11","xmm12","xmm13","xmm14","xmm15" };
    const std::set<std::string> regs8 = { "al","ah","bl","bh","cl","ch","dl","dh" };
    const std::set<std::string> regs16 = { "ax","bx","cx","dx","si","di","bp","sp" };

    // Key repeat state
    std::chrono::steady_clock::time_point keyDownTime;
    ImGuiKey lastKey = ImGuiKey_None;
    bool keyRepeating = false;
    static constexpr int KEY_REPEAT_DELAY_MS = 400;
    static constexpr int KEY_REPEAT_RATE_MS = 30;

    // Column resize state
    int resizingColumn = -1;
    float resizeStartX = 0;
    float resizeStartWidth = 0;
    static constexpr float MIN_COL_WIDTH[] = { 80, 100, 40, 150, 100 };

    // ========================================================================
    // ADDRESS PARSING - Process & File aware
    // ========================================================================

    ParsedAddress ParseAddressInput(const std::string& input, InstanceInfo* inst = nullptr) {
        ParsedAddress result = { 0, false, input };
        if (!inst) inst = InstMgr.GetActiveInstance();

        std::string s = input;
        // Trim whitespace
        while (!s.empty() && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
        if (s.empty()) return result;

        // 0x prefix - direct hex
        if (s.size() >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
            result.address = strtoull(s.c_str(), nullptr, 16);
            result.valid = true;
            return result;
        }

        // === PROCESS MODE - Check module names first ===
        if (inst && inst->type == InstanceType::Process) {
            // Check for module+offset format: "kernel32.dll+1234" or "kernel32+1234"
            size_t plusPos = s.find('+');
            size_t minusPos = s.find('-');
            size_t opPos = std::string::npos;

            if (plusPos != std::string::npos && minusPos != std::string::npos)
                opPos = std::min(plusPos, minusPos);
            else if (plusPos != std::string::npos)
                opPos = plusPos;
            else if (minusPos != std::string::npos)
                opPos = minusPos;

            std::string basePart = (opPos != std::string::npos) ? s.substr(0, opPos) : s;
            while (!basePart.empty() && basePart.back() == ' ') basePart.pop_back();

            // Lowercase for comparison
            std::string basePartLower = basePart;
            for (auto& c : basePartLower) c = tolower(c);

            // Check against all loaded modules
            u64 moduleBase = 0;
            bool moduleFound = false;

            for (auto& mod : inst->processModules) {
                std::string modNameLower = mod.moduleName;
                for (auto& c : modNameLower) c = tolower(c);

                // Remove extension for comparison
                std::string modNameNoExt = modNameLower;
                size_t dotPos = modNameNoExt.find_last_of('.');
                if (dotPos != std::string::npos) {
                    modNameNoExt = modNameNoExt.substr(0, dotPos);
                }

                // Match: "kernel32", "kernel32.dll", full path
                if (basePartLower == modNameLower ||
                    basePartLower == modNameNoExt ||
                    basePartLower + ".dll" == modNameLower ||
                    basePartLower + ".exe" == modNameLower) {
                    moduleBase = mod.baseAddr;
                    moduleFound = true;
                    break;
                }
            }

            // Also check main executable short name
            std::string shortNameLower = inst->shortName;
            for (auto& c : shortNameLower) c = tolower(c);
            if (basePartLower == shortNameLower ||
                basePartLower + ".exe" == shortNameLower ||
                basePartLower + ".dll" == shortNameLower) {
                moduleBase = inst->processBaseAddr;
                moduleFound = true;
            }

            if (moduleFound) {
                if (opPos == std::string::npos) {
                    // Just module name - return base
                    result.address = moduleBase;
                    result.valid = true;
                    return result;
                }

                // Parse offset
                std::string offsetPart = s.substr(opPos);
                i64 totalOffset = 0;
                size_t pos = 0;

                while (pos < offsetPart.size()) {
                    char op = offsetPart[pos];
                    if (op != '+' && op != '-') break;
                    pos++;
                    while (pos < offsetPart.size() && offsetPart[pos] == ' ') pos++;

                    size_t numStart = pos;
                    bool isHex = false;
                    if (pos + 1 < offsetPart.size() && offsetPart[pos] == '0' &&
                        (offsetPart[pos + 1] == 'x' || offsetPart[pos + 1] == 'X')) {
                        isHex = true;
                        pos += 2;
                    }
                    while (pos < offsetPart.size() && isxdigit(offsetPart[pos])) pos++;

                    std::string numStr = offsetPart.substr(numStart, pos - numStart);
                    if (!numStr.empty()) {
                        i64 val = (i64)strtoull(numStr.c_str() + (isHex ? 2 : 0), nullptr, 16);
                        if (op == '+') totalOffset += val;
                        else totalOffset -= val;
                    }
                    while (pos < offsetPart.size() && offsetPart[pos] != '+' && offsetPart[pos] != '-') pos++;
                }

                result.address = (u64)((i64)moduleBase + totalOffset);
                result.valid = true;
                return result;
            }

            // Symbol lookup in process
            u64 symAddr = inst->syms.Lookup(s);
            if (symAddr) {
                result.address = symAddr;
                result.valid = true;
                return result;
            }
        }

        // === FILE MODE - Standard parsing ===
        if (inst && inst->loaded && inst->type == InstanceType::File) {
            // Expression with + or -
            size_t fp = s.find('+'), fm = s.find('-'), fo = std::string::npos;
            if (fp != std::string::npos && fm != std::string::npos) fo = std::min(fp, fm);
            else if (fp != std::string::npos) fo = fp;
            else if (fm != std::string::npos) fo = fm;

            if (fo != std::string::npos) {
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
                    result.address = (u64)((i64)ba + to);
                    result.valid = true;
                    return result;
                }
            }

            // Module name alone
            std::string l = s, lf = inst->shortName;
            for (auto& x : l) x = tolower(x);
            for (auto& x : lf) x = tolower(x);
            if (l == lf || l + ".exe" == lf || l + ".dll" == lf) {
                result.address = inst->mem.base;
                result.valid = true;
                return result;
            }

            // Symbol lookup
            u64 sa = inst->syms.Lookup(s);
            if (sa) {
                result.address = sa;
                result.valid = true;
                return result;
            }

            // DLL name lookup
            std::string l2 = s;
            for (auto& x : l2) x = tolower(x);
            for (auto& d : inst->pe.imps) {
                std::string dl = d.name;
                for (auto& x : dl) x = tolower(x);
                std::string dn = dl;
                if (dn.size() > 4 && dn.substr(dn.size() - 4) == ".dll")
                    dn = dn.substr(0, dn.size() - 4);
                if ((l2 == dl || l2 == dn) && !d.funcs.empty()) {
                    result.address = d.funcs[0].iatAddr;
                    result.valid = true;
                    return result;
                }
            }
        }

        // Plain hex
        bool allHex = true;
        for (char ch : s) if (!isxdigit(ch)) { allHex = false; break; }
        if (allHex && !s.empty()) {
            result.address = strtoull(s.c_str(), nullptr, 16);
            result.valid = true;
            return result;
        }

        // Generic number
        char* ep = nullptr;
        u64 nv = strtoull(s.c_str(), &ep, 0);
        if (ep != s.c_str() && (*ep == '\0' || *ep == ' ')) {
            result.address = nv;
            result.valid = true;
        }
        return result;
    }

    // ========================================================================
    // ADDRESS FORMATTING
    // ========================================================================

    u64 GetDisplayBase(InstanceInfo* inst = nullptr, bool useCustomBase = false, u64 customBase = 0) {
        if (!inst) inst = InstMgr.GetActiveInstance();
        if (!inst || !inst->loaded) return useCustomBase ? customBase : 0;

        if (inst->type == InstanceType::Process) {
            return inst->processBaseAddr;
        }
        return useCustomBase ? customBase : inst->mem.base;
    }

    std::string FormatAddress(u64 addr, bool is64, InstanceInfo* inst = nullptr) {
        char buf[20];
        sprintf(buf, is64 ? "%016llX" : "%08llX", addr);
        return buf;
    }

    std::string FormatAddressWithPrefix(u64 addr, bool is64) {
        char buf[24];
        sprintf(buf, is64 ? "%s%016llX" : "%s%08llX", showHexPrefix ? "0x" : "", addr);
        return buf;
    }

    SymbolResult FindSymbolAtAddress(u64 addr, InstanceInfo* inst = nullptr) {
        SymbolResult r = { "", 0, 0, false, false };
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
        int ps = inst->is64bit ? 8 : 4;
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

    std::string FormatAddressWithModule(u64 addr, InstanceInfo* inst = nullptr) {
        if (!inst) inst = InstMgr.GetActiveInstance();
        if (!inst || !inst->loaded) return FormatAddress(addr, false, inst);

        if (!showModuleNames) return FormatAddress(addr, inst->is64bit, inst);

        // Process mode - check which module
        if (inst->type == InstanceType::Process) {
            for (auto& mod : inst->processModules) {
                if (addr >= mod.baseAddr && addr < mod.baseAddr + mod.moduleSize) {
                    char buf[256];
                    std::string modName = mod.moduleName;
                    size_t dotPos = modName.find_last_of('.');
                    if (dotPos != std::string::npos) modName = modName.substr(0, dotPos);

                    sprintf(buf, "%s+%s%llX", modName.c_str(),
                        showHexPrefix ? "0x" : "", addr - mod.baseAddr);
                    return buf;
                }
            }
        }

        // File mode
        SymbolResult sym = FindSymbolAtAddress(addr, inst);
        if (sym.found) {
            if (sym.isExact) return sym.name;
            char buf[256];
            sprintf(buf, "%s+%s%llX", sym.name.c_str(), showHexPrefix ? "0x" : "", sym.offset);
            return buf;
        }

        u64 base = inst->type == InstanceType::Process ? inst->processBaseAddr : inst->mem.base;
        u64 size = inst->type == InstanceType::Process ? inst->processImageSize : inst->mem.data.size();

        if (addr >= base && addr < base + size) {
            char buf[256];
            sprintf(buf, "%s+%s%llX", inst->shortName.c_str(), showHexPrefix ? "0x" : "", addr - base);
            return buf;
        }

        char buf[32];
        sprintf(buf, "%s%llX", showHexPrefix ? "0x" : "", addr);
        return buf;
    }

    // ========================================================================
    // TOKEN PARSING FOR SYNTAX HIGHLIGHTING
    // ========================================================================

    bool IsRegister(const std::string& s) {
        std::string l = s;
        for (auto& c : l) c = tolower(c);
        return regs32.count(l) || regs64.count(l) || regsSeg.count(l) ||
            regsXmm.count(l) || regs8.count(l) || regs16.count(l);
    }

    bool IsHexNumber(const std::string& s) {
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

    struct OperandToken { std::string text; ImU32 color; };

    std::vector<OperandToken> ParseOperandTokens(const std::string& op) {
        std::vector<OperandToken> toks;
        if (op.empty()) return toks;
        std::string cur;

        auto flush = [&]() {
            if (cur.empty()) return;
            OperandToken t;
            t.text = cur;
            std::string l = cur;
            for (auto& c : l) c = tolower(c);

            if (IsRegister(cur)) t.color = g_colors.Red;
            else if (IsHexNumber(cur)) t.color = g_colors.Blue;
            else if (l == "ptr" || l == "dword" || l == "qword" || l == "word" ||
                l == "byte" || l == "fword" || l == "tbyte" || l == "oword" ||
                l == "xmmword") t.color = g_colors.White;
            else t.color = g_colors.White;
            toks.push_back(t);
            cur.clear();
        };

        for (size_t i = 0; i < op.size(); i++) {
            char c = op[i];
            if (c == '[' || c == ']' || c == ',' || c == ':' || c == '*' ||
                c == '+' || c == '-' || c == ' ' || c == '\t') {
                flush();
                toks.push_back({ std::string(1, c), g_colors.White });
            }
            else cur += c;
        }
        flush();
        return toks;
    }

    // ========================================================================
    // STRING DETECTION
    // ========================================================================

    bool IsValidStringChar(u8 c) {
        return (c >= 32 && c < 127) || c == '\t' || c == '\n' || c == '\r';
    }

    std::string TryReadString(InstanceInfo* inst, u64 addr, int maxLen = 64) {
        if (!inst) return "";

        std::string result;

        if (inst->type == InstanceType::Process && inst->hProcess) {
            char buf[128] = { 0 };
            SIZE_T bytesRead = 0;
            if (!ReadProcessMemory(inst->hProcess, (LPCVOID)addr, buf, maxLen, &bytesRead) || bytesRead == 0)
                return "";

            for (size_t i = 0; i < bytesRead && buf[i]; i++) {
                if (!IsValidStringChar((u8)buf[i])) return "";
                result += buf[i];
            }
        }
        else if (inst->mem.InRange(addr)) {
            for (int i = 0; i < maxLen; i++) {
                if (!inst->mem.InRange(addr + i)) break;
                u8 c = inst->mem.Read8(addr + i);
                if (c == 0) break;
                if (!IsValidStringChar(c)) return "";
                result += (char)c;
            }
        }

        return result.length() >= 4 ? result : "";
    }

    std::string DetectStringAtAddress(InstanceInfo* inst, u64 addr) {
        auto it = stringCache.find(addr);
        if (it != stringCache.end()) return it->second;
        std::string r = TryReadString(inst, addr);
        stringCache[addr] = r;
        return r;
    }

    // ========================================================================
    // PROCESS MEMORY DISASSEMBLY
    // ========================================================================

    std::vector<DisLine> DisasmFromProcess(InstanceInfo* inst, u64 startAddr, int maxLines) {
        std::vector<DisLine> result;
        if (!inst || inst->type != InstanceType::Process || !inst->hProcess) {
            return result;
        }

        size_t bufSize = maxLines * 15 + 256;
        std::vector<u8> buf(bufSize, 0);

        SIZE_T bytesRead = 0;
        if (!ReadProcessMemory(inst->hProcess, (LPCVOID)startAddr, buf.data(), bufSize, &bytesRead)) {
            return result;
        }

        u64 addr = startAddr;
        size_t offset = 0;

        while (offset < bytesRead && (int)result.size() < maxLines) {
            DisLine line;
            line.addr = addr;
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

            int len = inst->dis.DisasmOne(buf.data() + offset, bytesRead - offset, addr, line);

            if (len <= 0) {
                line.len = 1;
                line.bytes[0] = buf[offset];
                line.mn = "db";
                char hex[8];
                sprintf(hex, "%02Xh", buf[offset]);
                line.op = hex;
                len = 1;
            }

            for (int i = 0; i < len && i < 15; i++) {
                line.bytes[i] = buf[offset + i];
            }
            line.len = len;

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

    // ========================================================================
    // PRE-BUFFER MANAGEMENT
    // ========================================================================

    void BuildPreBuffer(InstanceInfo* inst, u64 target, bool force = false) {
        if (!inst || !inst->loaded) return;

        if (!force && preBufferValid && preBufferInstanceId == inst->id && !preBuffer.empty()) {
            int ti = -1;
            for (size_t i = 0; i < preBuffer.size(); i++)
                if (preBuffer[i].addr == target) { ti = (int)i; break; }
            if (ti >= 30) return;
        }

        u64 ss = (target > 300) ? target - 300 : 0;
        std::vector<DisLine> br;
        u64 bsa = ss;
        int bti = -1;

        for (u64 ts = ss; ts < target && ts < ss + 200; ts++) {
            auto ls = inst->dis.DisasmRange(inst->mem, ts, ts + (preBufferLines + 100) * 15);
            int ti = -1;
            for (size_t i = 0; i < ls.size(); i++) {
                if (ls[i].addr == target) { ti = (int)i; break; }
                if (ls[i].addr > target) break;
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

        if (!br.empty()) {
            preBuffer = br;
            preBufferStart = bsa;
            preBufferEnd = br.back().addr + br.back().len;
            preBufferValid = true;
            preBufferInstanceId = inst->id;
        }
    }

    DisLine MakePlaceholderLine(u64 addr) {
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

    std::vector<DisLine> GetDisasmLines(InstanceInfo* inst, u64 viewAddr, int lineCount) {
        if (!inst || !inst->loaded) {
            std::vector<DisLine> r;
            for (int i = 0; i < lineCount; i++) r.push_back(MakePlaceholderLine(viewAddr + i));
            return r;
        }

        // Process mode
        if (inst->type == InstanceType::Process && inst->hProcess) {
            return DisasmFromProcess(inst, viewAddr, lineCount);
        }

        // File mode with pre-buffer
        if (!inst->mem.InRange(viewAddr)) {
            std::vector<DisLine> r;
            for (int i = 0; i < lineCount; i++) r.push_back(MakePlaceholderLine(viewAddr + i));
            return r;
        }

        if (!preBufferValid || preBuffer.empty() || preBufferInstanceId != inst->id)
            BuildPreBuffer(inst, viewAddr);

        if (preBufferValid && !preBuffer.empty() && preBufferInstanceId == inst->id) {
            int vi = -1;
            for (size_t i = 0; i < preBuffer.size(); i++)
                if (preBuffer[i].addr == viewAddr) { vi = (int)i; break; }
            if (vi >= 0 && vi < 20)
                BuildPreBuffer(inst, viewAddr, true);
        }

        int vi = -1;
        for (size_t i = 0; i < preBuffer.size(); i++) {
            if (preBuffer[i].addr == viewAddr) {
                vi = (int)i;
                break;
            }
            if (preBuffer[i].addr > viewAddr) {
                BuildPreBuffer(inst, viewAddr, true);
                for (size_t j = 0; j < preBuffer.size(); j++)
                    if (preBuffer[j].addr == viewAddr) { vi = (int)j; break; }
                break;
            }
        }

        if (vi >= 0) {
            std::vector<DisLine> r;
            for (int i = vi; i < (int)preBuffer.size() && (int)r.size() < lineCount; i++)
                r.push_back(preBuffer[i]);
            if ((int)r.size() < lineCount && !r.empty()) {
                auto m = inst->dis.DisasmRange(inst->mem, r.back().addr + r.back().len,
                    r.back().addr + r.back().len + (lineCount - (int)r.size()) * 15);
                r.insert(r.end(), m.begin(), m.end());
            }
            return r;
        }

        return inst->dis.DisasmRange(inst->mem, viewAddr, viewAddr + lineCount * 15);
    }

    u64 GetPreviousInstructionAddress(InstanceInfo* inst, u64 currentAddr) {
        if (currentAddr == 0) return 0xFFFFFFFFFFFFFFFFULL;
        if (!inst || !inst->loaded) return currentAddr - 1;

        // Process mode
        if (inst->type == InstanceType::Process) {
            // Try simple backtrack
            for (int i = 1; i <= 15; i++) {
                if (currentAddr < (u64)i) break;
                auto ls = DisasmFromProcess(inst, currentAddr - i, 5);
                if (!ls.empty() && ls[0].addr + ls[0].len == currentAddr)
                    return ls[0].addr;
            }
            return currentAddr - 1;
        }

        // File mode
        if (!inst->mem.InRange(currentAddr)) return currentAddr - 1;

        if (preBufferValid && !preBuffer.empty() && preBufferInstanceId == inst->id) {
            for (size_t i = 1; i < preBuffer.size(); i++)
                if (preBuffer[i].addr == currentAddr)
                    return preBuffer[i - 1].addr;
        }

        BuildPreBuffer(inst, currentAddr);
        if (preBufferValid && !preBuffer.empty() && preBufferInstanceId == inst->id) {
            for (size_t i = 1; i < preBuffer.size(); i++)
                if (preBuffer[i].addr == currentAddr)
                    return preBuffer[i - 1].addr;
        }

        for (int i = 1; i <= 15; i++) {
            if (currentAddr < (u64)i) break;
            auto ls = inst->dis.DisasmRange(inst->mem, currentAddr - i, currentAddr - i + 16);
            if (!ls.empty() && ls[0].addr + ls[0].len == currentAddr)
                return ls[0].addr;
        }
        return currentAddr - 1;
    }

    // ========================================================================
    // BRANCH LINE CALCULATION
    // ========================================================================

    int FindLineIndex(const std::vector<DisLine>& lines, u64 addr) {
        for (size_t i = 0; i < lines.size(); i++)
            if (lines[i].addr == addr) return (int)i;
        return -1;
    }

    void CalculateBranchLines(const std::vector<DisLine>& lines, int visibleLines, u64 selAddr) {
        branchLines.clear();
        maxBranchLane = 0;
        if (lines.empty()) return;

        std::unordered_map<u64, int> addrToIndex;
        int mx = std::min((int)lines.size(), visibleLines);
        for (int i = 0; i < mx; i++) addrToIndex[lines[i].addr] = i;

        std::vector<std::vector<std::pair<int, int>>> laneOccupancy;

        auto findLane = [&](int y1, int y2) -> int {
            int mi = std::min(y1, y2), ma = std::max(y1, y2);
            for (int l = 0; l < (int)laneOccupancy.size(); l++) {
                bool occupied = false;
                for (auto& r : laneOccupancy[l])
                    if (!(ma < r.first || mi > r.second)) { occupied = true; break; }
                if (!occupied) {
                    laneOccupancy[l].push_back({ mi, ma });
                    return l;
                }
            }
            int nl = (int)laneOccupancy.size();
            laneOccupancy.push_back({ {mi, ma} });
            return nl;
        };

        for (int i = 0; i < mx; i++) {
            auto& l = lines[i];
            if (!l.isJmp && !l.isCall && !l.isCond) continue;
            u64 tgt = l.target ? l.target : (l.hasMemTarget ? l.memTarget : 0);
            if (!tgt) continue;

            auto it = addrToIndex.find(tgt);
            if (it == addrToIndex.end()) continue;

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
            bl.isSelected = (l.addr == selAddr || tgt == selAddr ||
                selectedAddrs.count(l.addr) || selectedAddrs.count(tgt));
            bl.color = bl.isSelected ? g_colors.White :
                (l.isCall ? g_colors.Green : (l.isCond ? g_colors.Red : g_colors.Orange));
            bl.lane = findLane(i, di);
            if (bl.lane > maxBranchLane) maxBranchLane = bl.lane;
            branchLines.push_back(bl);
        }
    }

    // ========================================================================
    // KEY REPEAT HANDLING
    // ========================================================================

    bool IsKeyPressedManual(ImGuiKey key, bool repeat = true) {
        auto now = std::chrono::steady_clock::now();
        if (ImGui::IsKeyPressed(key, false)) {
            lastKey = key;
            keyDownTime = now;
            keyRepeating = false;
            return true;
        }
        if (repeat && ImGui::IsKeyDown(key) && lastKey == key) {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - keyDownTime).count();
            if (!keyRepeating) {
                if (elapsed >= KEY_REPEAT_DELAY_MS) {
                    keyRepeating = true;
                    keyDownTime = now;
                    return true;
                }
            }
            else {
                if (elapsed >= KEY_REPEAT_RATE_MS) {
                    keyDownTime = now;
                    return true;
                }
            }
        }
        if (!ImGui::IsKeyDown(key) && lastKey == key) {
            lastKey = ImGuiKey_None;
            keyRepeating = false;
        }
        return false;
    }

    // ========================================================================
    // EDIT INSTRUCTION - Process & File aware
    // ========================================================================

    bool EditInstruction(InstanceInfo* inst, u64 addr, const std::string& newCode, std::string& errorOut) {
        if (!inst) {
            errorOut = "No instance";
            return false;
        }

        // Setup assembler callbacks
        inst->asmb.symbolLookup = [inst](const std::string& n) -> u64 {
            return inst->syms.Lookup(n);
        };

        inst->asmb.iatLookup = [inst](const std::string& n) -> u64 {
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

        auto bytes = inst->asmb.Asm(newCode, addr);
        if (bytes.empty()) {
            errorOut = "Assembly failed: " + newCode;
            return false;
        }

        // Write bytes
        if (inst->type == InstanceType::Process && inst->hProcess) {
            // Process mode - write to process memory
            std::vector<u8> oldBytes(bytes.size(), 0);
            SIZE_T bytesRead = 0;
            ReadProcessMemory(inst->hProcess, (LPCVOID)addr, oldBytes.data(), bytes.size(), &bytesRead);

            if (!inst->WriteToProcess(addr, bytes.data(), bytes.size())) {
                errorOut = "Failed to write to process memory";
                return false;
            }
            // Note: Undo not fully supported for process mode
        }
        else if (inst->mem.InRange(addr)) {
            // File mode
            std::vector<u8> oldBytes(bytes.size());
            for (size_t i = 0; i < bytes.size(); i++) {
                oldBytes[i] = inst->mem.Read8(addr + i);
                inst->mem.Write8(addr + i, bytes[i]);
            }
            inst->undo.Record(addr, oldBytes.data(), bytes.data(), bytes.size());
        }
        else {
            errorOut = "Address out of range";
            return false;
        }

        preBufferValid = false;
        return true;
    }

    // ========================================================================
    // ADDRESS VALIDATION
    // ========================================================================

    bool IsAddressValid(InstanceInfo* inst, u64 addr) {
        if (!inst) return false;

        if (inst->type == InstanceType::Process) {
            for (auto& mod : inst->processModules) {
                if (addr >= mod.baseAddr && addr < mod.baseAddr + mod.moduleSize)
                    return true;
            }
            return false;
        }
        return inst->mem.InRange(addr);
    }

    // ========================================================================
    // GOTO HELPERS
    // ========================================================================

    bool GoToAddress(InstanceInfo* inst, const std::string& input, std::string& errorOut) {
        ParsedAddress parsed = ParseAddressInput(input, inst);
        if (!parsed.valid) {
            errorOut = "Invalid address: " + input;
            return false;
        }

        if (!inst) {
            errorOut = "No instance";
            return false;
        }

        inst->viewAddr = parsed.address;
        if (gotoSelectAddress) {
            inst->selAddr = parsed.address;
        }
        preBufferValid = false;
        return true;
    }

    // Get slot for instance
    int GetSlotForInstance(const std::string& instanceId) {
        auto ids = InstMgr.GetInstanceIds();
        for (int i = 0; i < (int)ids.size(); i++) {
            if (ids[i] == instanceId) return i + 1;
        }
        return 0;
    }

    // ========================================================================
    // COLUMN HEADER RENDERING
    // ========================================================================

    void RenderColumnHeaders(ImDrawList* dl, ImVec2 pos, float totalWidth, float headerHeight, float jumpWidth) {
        ImGuiIO& io = ImGui::GetIO();

        ImU32 bg = (g_themeMode == ThemeMode::Dark) ? IM_COL32(35, 35, 45, 255) : IM_COL32(225, 225, 230, 255);
        ImU32 border = (g_themeMode == ThemeMode::Dark) ? IM_COL32(60, 60, 80, 255) : IM_COL32(200, 200, 210, 255);
        ImU32 hover = (g_themeMode == ThemeMode::Dark) ? IM_COL32(100, 100, 130, 255) : IM_COL32(180, 180, 200, 255);

        dl->AddRectFilled(pos, ImVec2(pos.x + totalWidth, pos.y + headerHeight), bg);
        dl->AddLine(ImVec2(pos.x, pos.y + headerHeight - 1), ImVec2(pos.x + totalWidth, pos.y + headerHeight - 1), border);

        float x = pos.x;
        for (int i = 0; i < (int)columnOrder.size(); i++) {
            auto& c = columnOrder[i];
            if (!c.visible) continue;
            float cw = c.width;
            if (c.type == DisasmColumn::Jump) cw = std::max(cw, jumpWidth);

            dl->AddText(ImVec2(x + 6, pos.y + (headerHeight - 14) / 2), g_colors.Text, c.name);

            float sx = x + cw;
            dl->AddLine(ImVec2(sx, pos.y + 2), ImVec2(sx, pos.y + headerHeight - 2), border);

            // Resize handle
            ImVec2 hmi(sx - 4, pos.y), hma(sx + 4, pos.y + headerHeight);
            bool hh = ImGui::IsMouseHoveringRect(hmi, hma);
            if (hh || resizingColumn == i) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
                dl->AddRectFilled(ImVec2(sx - 2, pos.y + 2), ImVec2(sx + 2, pos.y + headerHeight - 2), hover);
            }
            if (hh && ImGui::IsMouseClicked(0)) {
                resizingColumn = i;
                resizeStartX = io.MousePos.x;
                resizeStartWidth = c.width;
            }

            x += cw;
        }

        // Handle resize drag
        if (resizingColumn >= 0 && resizingColumn < (int)columnOrder.size()) {
            if (ImGui::IsMouseDown(0)) {
                float d = io.MousePos.x - resizeStartX;
                columnOrder[resizingColumn].width = std::max(resizeStartWidth + d,
                    MIN_COL_WIDTH[(int)columnOrder[resizingColumn].type]);
            }
            else {
                resizingColumn = -1;
            }
        }
    }

    // ========================================================================
    // RESET / CLEAR
    // ========================================================================

    void ClearCache() {
        stringCache.clear();
        preBufferValid = false;
        preBuffer.clear();
    }

    void ResetSelection() {
        selectedAddrs.clear();
    }

    void InvalidatePreBuffer() {
        preBufferValid = false;
    }

    // ========================================================================
    // CONFIG SAVE/LOAD
    // ========================================================================

    void SaveConfig(std::ofstream& f) {
        f << "\n[DisasmView]\n";
        f << "showModuleNames=" << (showModuleNames ? 1 : 0) << "\n";
        f << "showHexPrefix=" << (showHexPrefix ? 1 : 0) << "\n";
        f << "gotoSelectAddress=" << (gotoSelectAddress ? 1 : 0) << "\n";
        f << "gotoBothPanels=" << (gotoBothPanels ? 1 : 0) << "\n";
        f << "visibleLines=" << visibleLines << "\n";

        f << "\n[Columns]\n";
        f << "count=" << columnOrder.size() << "\n";
        for (size_t i = 0; i < columnOrder.size(); i++) {
            f << "col" << i << "_type=" << (int)columnOrder[i].type << "\n";
            f << "col" << i << "_width=" << columnOrder[i].width << "\n";
            f << "col" << i << "_visible=" << (columnOrder[i].visible ? 1 : 0) << "\n";
        }
    }

    void LoadConfig(std::map<std::string, std::string>& cfg) {
        try {
            if (cfg.count("showModuleNames")) showModuleNames = (cfg["showModuleNames"] == "1");
            if (cfg.count("showHexPrefix")) showHexPrefix = (cfg["showHexPrefix"] == "1");
            if (cfg.count("gotoSelectAddress")) gotoSelectAddress = (cfg["gotoSelectAddress"] == "1");
            if (cfg.count("gotoBothPanels")) gotoBothPanels = (cfg["gotoBothPanels"] == "1");
            if (cfg.count("visibleLines")) visibleLines = std::stoi(cfg["visibleLines"]);

            if (cfg.count("count")) {
                int count = std::stoi(cfg["count"]);
                if (count == (int)columnOrder.size()) {
                    for (int i = 0; i < count; i++) {
                        std::string p = "col" + std::to_string(i);
                        if (cfg.count(p + "_type")) columnOrder[i].type = (DisasmColumn)std::stoi(cfg[p + "_type"]);
                        if (cfg.count(p + "_width")) columnOrder[i].width = std::stof(cfg[p + "_width"]);
                        if (cfg.count(p + "_visible")) columnOrder[i].visible = (cfg[p + "_visible"] == "1");
                        const char* names[] = { "Address", "Bytes", "Jump", "Opcode", "Comments" };
                        columnOrder[i].name = names[(int)columnOrder[i].type];
                    }
                }
            }
        }
        catch (...) {}

        visibleLines = std::clamp(visibleLines, 10, 200);
    }

private:
    DisasmViewAPI() = default;
};

// Singleton accessor
#define DisasmAPI DisasmViewAPI::I()

// ============================================================================
// NAVIGATION SYSTEM
// ============================================================================

struct NavEntry {
    u64 addr;
    std::string label;
    std::string instanceId;
    int source; // 0=disasm, 1=hex
};

class DisasmNavigation {
public:
    static DisasmNavigation& I() { static DisasmNavigation inst; return inst; }

    std::vector<NavEntry> historyDisasm;
    std::vector<NavEntry> historyHex;
    int indexDisasm = -1;
    int indexHex = -1;

    void PushDisasm(u64 addr, const char* label = nullptr, InstanceInfo* inst = nullptr) {
        if (!inst) inst = InstMgr.GetActiveInstance();
        std::string instId = inst ? inst->id : "";

        if (indexDisasm >= 0 && indexDisasm < (int)historyDisasm.size() - 1)
            historyDisasm.erase(historyDisasm.begin() + indexDisasm + 1, historyDisasm.end());

        if (!historyDisasm.empty() && historyDisasm.back().addr == addr &&
            historyDisasm.back().instanceId == instId)
            return;

        NavEntry e;
        e.addr = addr;
        e.source = 0;
        e.instanceId = instId;
        if (label) e.label = label;
        else {
            char b[32];
            sprintf(b, DisasmAPI.showHexPrefix ? "0x%llX" : "%llX", addr);
            e.label = b;
        }

        historyDisasm.push_back(e);
        indexDisasm = (int)historyDisasm.size() - 1;
        if (historyDisasm.size() > 100) {
            historyDisasm.erase(historyDisasm.begin());
            indexDisasm--;
        }
    }

    void PushHex(u64 addr, const char* label = nullptr, InstanceInfo* inst = nullptr) {
        if (!inst) inst = InstMgr.GetActiveInstance();
        std::string instId = inst ? inst->id : "";

        if (indexHex >= 0 && indexHex < (int)historyHex.size() - 1)
            historyHex.erase(historyHex.begin() + indexHex + 1, historyHex.end());

        if (!historyHex.empty() && historyHex.back().addr == addr &&
            historyHex.back().instanceId == instId)
            return;

        NavEntry e;
        e.addr = addr;
        e.source = 1;
        e.instanceId = instId;
        if (label) e.label = label;
        else {
            char b[32];
            sprintf(b, DisasmAPI.showHexPrefix ? "0x%llX" : "%llX", addr);
            e.label = b;
        }

        historyHex.push_back(e);
        indexHex = (int)historyHex.size() - 1;
        if (historyHex.size() > 100) {
            historyHex.erase(historyHex.begin());
            indexHex--;
        }
    }

    bool BackDisasm() {
        if (indexDisasm > 0) {
            indexDisasm--;
            auto& e = historyDisasm[indexDisasm];
            InstanceInfo* inst = InstMgr.GetInstance(e.instanceId);
            if (inst) {
                inst->viewAddr = e.addr;
                if (DisasmAPI.gotoSelectAddress) inst->selAddr = e.addr;
                InstMgr.SetActiveInstance(e.instanceId);
                int slot = DisasmAPI.GetSlotForInstance(e.instanceId);
                if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
            }
            DisasmAPI.InvalidatePreBuffer();
            return true;
        }
        return false;
    }

    bool ForwardDisasm() {
        if (indexDisasm < (int)historyDisasm.size() - 1) {
            indexDisasm++;
            auto& e = historyDisasm[indexDisasm];
            InstanceInfo* inst = InstMgr.GetInstance(e.instanceId);
            if (inst) {
                inst->viewAddr = e.addr;
                if (DisasmAPI.gotoSelectAddress) inst->selAddr = e.addr;
                InstMgr.SetActiveInstance(e.instanceId);
                int slot = DisasmAPI.GetSlotForInstance(e.instanceId);
                if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
            }
            DisasmAPI.InvalidatePreBuffer();
            return true;
        }
        return false;
    }

    bool BackHex() {
        if (indexHex > 0) {
            indexHex--;
            auto& e = historyHex[indexHex];
            InstanceInfo* inst = InstMgr.GetInstance(e.instanceId);
            if (inst) {
                inst->hexAddr = e.addr;
                InstMgr.SetActiveInstance(e.instanceId);
                int slot = DisasmAPI.GetSlotForInstance(e.instanceId);
                if (slot > 0) GUI.SwitchToTab("hexdump_" + std::to_string(slot));
            }
            return true;
        }
        return false;
    }

    bool ForwardHex() {
        if (indexHex < (int)historyHex.size() - 1) {
            indexHex++;
            auto& e = historyHex[indexHex];
            InstanceInfo* inst = InstMgr.GetInstance(e.instanceId);
            if (inst) {
                inst->hexAddr = e.addr;
                InstMgr.SetActiveInstance(e.instanceId);
                int slot = DisasmAPI.GetSlotForInstance(e.instanceId);
                if (slot > 0) GUI.SwitchToTab("hexdump_" + std::to_string(slot));
            }
            return true;
        }
        return false;
    }

    void GoTo(u64 addr, const char* label = nullptr, bool updateDisasm = true,
        bool updateHex = true, InstanceInfo* inst = nullptr) {
        if (!inst) inst = InstMgr.GetActiveInstance();
        if (!inst) return;

        if (updateDisasm) {
            PushDisasm(addr, label, inst);
            inst->viewAddr = addr;
            if (DisasmAPI.gotoSelectAddress) inst->selAddr = addr;
            DisasmAPI.InvalidatePreBuffer();
        }
        if (updateHex) {
            PushHex(addr, label, inst);
            inst->hexAddr = addr;
        }
    }

    void GoToWithSwitch(u64 addr, const char* label = nullptr, bool updateDisasm = true,
        bool updateHex = true, InstanceInfo* inst = nullptr) {
        GoTo(addr, label, updateDisasm, updateHex, inst);
        if (updateDisasm && inst) {
            int slot = DisasmAPI.GetSlotForInstance(inst->id);
            if (slot > 0) GUI.SwitchToTab("disasm_" + std::to_string(slot));
        }
    }

    void ClearAll() {
        historyDisasm.clear();
        indexDisasm = -1;
        historyHex.clear();
        indexHex = -1;
    }

    void RemoveInstanceEntries(const std::string& instanceId) {
        historyDisasm.erase(
            std::remove_if(historyDisasm.begin(), historyDisasm.end(),
                [&](const NavEntry& e) { return e.instanceId == instanceId; }),
            historyDisasm.end());
        historyHex.erase(
            std::remove_if(historyHex.begin(), historyHex.end(),
                [&](const NavEntry& e) { return e.instanceId == instanceId; }),
            historyHex.end());

        indexDisasm = std::min(indexDisasm, (int)historyDisasm.size() - 1);
        indexHex = std::min(indexHex, (int)historyHex.size() - 1);
    }

private:
    DisasmNavigation() = default;
};

#define DisasmNav DisasmNavigation::I()

// ============================================================================
// EDIT HISTORY
// ============================================================================

struct EditHistoryEntry {
    u64 startAddr, endAddr;
    std::string label;
    std::vector<u8> oldBytes, newBytes;
    std::string instanceId;
};

class DisasmEditHistory {
public:
    static DisasmEditHistory& I() { static DisasmEditHistory inst; return inst; }

    std::vector<EditHistoryEntry> entries;

    void Record(u64 addr, const std::vector<u8>& oldBytes, const std::vector<u8>& newBytes,
        InstanceInfo* inst = nullptr) {
        if (!inst) inst = InstMgr.GetActiveInstance();

        EditHistoryEntry e;
        e.startAddr = addr;
        e.endAddr = addr + newBytes.size() - 1;
        e.oldBytes = oldBytes;
        e.newBytes = newBytes;
        e.instanceId = inst ? inst->id : "";

        char buf[64];
        if (newBytes.size() == 1)
            sprintf(buf, DisasmAPI.showHexPrefix ? "0x%llX: %02X->%02X" : "%llX: %02X->%02X",
                addr, oldBytes[0], newBytes[0]);
        else
            sprintf(buf, DisasmAPI.showHexPrefix ? "0x%llX-0x%llX (%zu B)" : "%llX-%llX (%zu B)",
                e.startAddr, e.endAddr, newBytes.size());
        e.label = buf;

        entries.push_back(e);
        if (entries.size() > 200) entries.erase(entries.begin());
    }

    void Clear() { entries.clear(); }

    void RemoveInstanceEntries(const std::string& instanceId) {
        entries.erase(
            std::remove_if(entries.begin(), entries.end(),
                [&](const EditHistoryEntry& e) { return e.instanceId == instanceId; }),
            entries.end());
    }

private:
    DisasmEditHistory() = default;
};

#define DisasmEdits DisasmEditHistory::I()

// ============================================================================
// DISASM DIALOGS - Goto & Edit
// ============================================================================

class DisasmDialogs {
public:
    static DisasmDialogs& I() { static DisasmDialogs inst; return inst; }

    // Goto dialog
    bool gotoOpen = false;
    char gotoBuf[256] = { 0 };

    // Edit dialog  
    bool editOpen = false;
    char editBuf[128] = { 0 };
    u64 editAddr = 0;

    // Copy dialog
    bool copyOpen = false;
    char copyFromBuf[32] = { 0 };
    char copyToBuf[32] = { 0 };
    bool copyAddr = true;
    bool copyBytes = true;
    bool copyOpcode = true;
    bool copyComment = true;

    void OpenGoto(InstanceInfo* inst = nullptr) {
        if (!inst) inst = InstMgr.GetActiveInstance();
        gotoOpen = true;

        u64 addr = 0;
        if (inst) {
            if (inst->selAddr) addr = inst->selAddr;
            else addr = inst->viewAddr;
        }

        // Format address with module name if enabled
        if (inst && DisasmAPI.showModuleNames) {
            std::string formatted = DisasmAPI.FormatAddressWithModule(addr, inst);
            strncpy(gotoBuf, formatted.c_str(), sizeof(gotoBuf) - 1);
        }
        else {
            sprintf(gotoBuf, DisasmAPI.showHexPrefix ? "0x%llX" : "%llX", addr);
        }
    }

    void OpenEdit(u64 addr, const std::string& currentInstr) {
        editAddr = addr;
        strncpy(editBuf, currentInstr.c_str(), sizeof(editBuf) - 1);
        editOpen = true;
    }

    void OpenCopy(u64 fromAddr, u64 toAddr) {
        sprintf(copyFromBuf, "%llX", fromAddr);
        sprintf(copyToBuf, "%llX", toAddr);
        copyOpen = true;
    }

    // Render Goto Dialog
    void RenderGotoDialog(std::function<void(const std::string&)> logFunc) {
        if (!gotoOpen) return;

        InstanceInfo* inst = InstMgr.GetActiveInstance();
        ImVec2 ws = GUI.GetWindowSize();

        ImGui::SetNextWindowFocus();
        ImGui::SetNextWindowSize(ImVec2(550, 280), ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 275, ws.y / 2 - 140), ImGuiCond_Appearing);
        ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ws, IM_COL32(0, 0, 0, 128));

        if (ImGui::Begin("Go To", &gotoOpen, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove)) {
            if (inst) {
                const char* typeStr = (inst->type == InstanceType::Process) ? "[Process]" : "[File]";
                ImGui::Text("Instance: %s %s", typeStr, inst->name.c_str());

                if (inst->type == InstanceType::Process) {
                    ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.6f, 1), "Base: 0x%llX | Modules: %zu",
                        inst->processBaseAddr, inst->processModules.size());
                }
            }
            else {
                ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "No instance loaded");
            }

            ImGui::Text("Enter address, symbol, or module:");
            ImGui::SetNextItemWidth(-1);
            bool go = ImGui::InputText("##addr", gotoBuf, sizeof(gotoBuf),
                ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1);

            ImGui::Checkbox("Select after goto", &DisasmAPI.gotoSelectAddress);
            ImGui::Checkbox("Both panels", &DisasmAPI.gotoBothPanels);
            ImGui::Separator();

            // Help text
            if (inst) {
                if (inst->type == InstanceType::Process) {
                    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1),
                        "Formats: 0x401000 | kernel32+1234 | kernel32.dll+5678");
                    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1),
                        "         %s+1234 | MessageBoxA", inst->shortName.c_str());
                }
                else {
                    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1),
                        "Formats: %s401000 | %s+D75D0 | USER32.MessageBoxA",
                        DisasmAPI.showHexPrefix ? "0x" : "", inst->shortName.c_str());
                }
            }

            if (ImGui::Button("Go", ImVec2(80, 0)) || go) {
                std::string errorMsg;
                if (DisasmAPI.GoToAddress(inst, gotoBuf, errorMsg)) {
                    DisasmNav.GoToWithSwitch(inst->viewAddr, gotoBuf, true,
                        DisasmAPI.gotoBothPanels, inst);
                    gotoOpen = false;
                }
                else {
                    if (logFunc) logFunc(errorMsg);
                }
                gotoBuf[0] = 0;
            }

            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(80, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                gotoOpen = false;
            }
        }
        ImGui::End();
    }

    // Render Edit Dialog
    void RenderEditDialog(std::function<void(const std::string&)> logFunc) {
        if (!editOpen) return;

        InstanceInfo* inst = InstMgr.GetActiveInstance();
        ImVec2 ws = GUI.GetWindowSize();

        ImGui::SetNextWindowFocus();
        ImGui::SetNextWindowSize(ImVec2(500, 180), ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(ws.x / 2 - 250, ws.y / 2 - 90), ImGuiCond_Appearing);
        ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ws, IM_COL32(0, 0, 0, 100));

        if (ImGui::Begin("Edit Instruction", &editOpen, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse)) {
            ImGui::Text("Address: %s%llX", DisasmAPI.showHexPrefix ? "0x" : "", editAddr);

            if (inst) {
                const char* typeStr = (inst->type == InstanceType::Process) ? "[Process]" : "[File]";
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1), "(%s)", typeStr);

                if (inst->type == InstanceType::Process) {
                    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1),
                        "Warning: Process memory edit (no undo)");
                }
            }

            ImGui::Text("Instruction (e.g. nop, ret, call USER32.MessageBoxA):");
            ImGui::SetNextItemWidth(-1);
            bool apply = ImGui::InputText("##edit", editBuf, sizeof(editBuf),
                ImGuiInputTextFlags_EnterReturnsTrue);
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1);

            ImGui::Separator();

            if (ImGui::Button("Apply", ImVec2(80, 0)) || apply) {
                if (inst) {
                    std::string errorMsg;
                    if (DisasmAPI.EditInstruction(inst, editAddr, editBuf, errorMsg)) {
                        if (logFunc) logFunc("Edited " + std::string(DisasmAPI.showHexPrefix ? "0x" : "") +
                            std::to_string(editAddr) + ": " + editBuf);
                        editOpen = false;
                    }
                    else {
                        if (logFunc) logFunc(errorMsg);
                    }
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(80, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                editOpen = false;
            }
        }
        ImGui::End();
    }

    bool IsAnyOpen() const {
        return gotoOpen || editOpen || copyOpen;
    }

private:
    DisasmDialogs() = default;
};

#define DisasmDlg DisasmDialogs::I()