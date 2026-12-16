// ui_designs.cpp — x3: kabuk tasarımları, çekirdek + D1..D5.
//
// 10 tasarım AYNI motoru ve AYNI gerçek renderer'ları (sökücü, hex, imports,
// sections, strings) gömer; farklı olan bilgi mimarisi ve kabuk. Her tasarım
// gerçek dosya açar, gerçek sembollerle çalışır, gerçek zıplamalar yapar.
// F9: tasarım seçici katmanı (canlı geçiş).

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>

#ifndef UI_DESIGN_BUILD
#define UI_DESIGN_BUILD 0
#endif
int g_uiDesign = UI_DESIGN_BUILD;
static bool g_designMenu3 = false;   // F9 tasarım seçici katmanı

// ---------------------------------------------------------------- yardımcılar
namespace uides {

static ImU32 Pack(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

const char* TabName(int tab) {
    switch (tab) {
    case UID_TAB_DISASM: return "Disasm";
    case UID_TAB_HEX: return "Hex";
    case UID_TAB_IMPORTS: return "Imports";
    case UID_TAB_SECTIONS: return "Sections";
    case UID_TAB_STRINGS: return "Strings";
    }
    return "?";
}

void View(const char* hostId, int tab, InstanceInfo* inst, ImVec2 pos, ImVec2 size,
          ImU32 bg, float pad) {
    if (size.x < 8 || size.y < 8) return;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin(hostId, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
    if (inst && inst->loaded) {
        MVP_RenderTab(tab, inst);
    }
    else {
        ImVec2 c = ImGui::GetWindowPos();
        ImVec2 s = ImGui::GetWindowSize();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const char* t = inst ? "Ornek yuklenemedi" : "Ornek yok — sag ustten ac veya F9 ile tasarimi degistir";
        ImVec2 ts = ImGui::CalcTextSize(t);
        dl->AddText(ImVec2(c.x + (s.x - ts.x) * 0.5f, c.y + (s.y - ts.y) * 0.5f),
            IM_COL32(120, 128, 140, 255), t);
    }
    ImGui::End();
}

int TabStrip(const char* hostId, ImVec2 pos, ImVec2 size, int active,
             const char* const* names, int count, ImU32 bg, ImU32 accent) {
    int out = active;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 2));
    ImGui::Begin(hostId, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    float x = ImGui::GetCursorScreenPos().x, y = ImGui::GetCursorScreenPos().y;
    float h = ImGui::GetContentRegionAvail().y;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float cx = x + 2;
    for (int i = 0; i < count; i++) {
        ImVec2 ts = ImGui::CalcTextSize(names[i]);
        float w = ts.x + 16;
        bool sel = (i == active);
        if (sel) dl->AddRectFilled(ImVec2(cx, y + 2), ImVec2(cx + w, y + h), accent, 3.0f);
        ImGui::SetCursorScreenPos(ImVec2(cx + 8, y + (h - ts.y) * 0.5f - 1));
        ImGui::PushID(i);
        ImGui::TextUnformatted(names[i]);
        ImGui::PopID();
        bool hov = ImGui::IsMouseHoveringRect(ImVec2(cx, y), ImVec2(cx + w, y + h));
        if (hov && ImGui::IsMouseClicked(0)) out = i;
        dl->AddText(ImVec2(cx + 8, y + (h - ts.y) * 0.5f - 1),
            sel ? IM_COL32(20, 24, 30, 255) : IM_COL32(170, 178, 190, 255), names[i]);
        cx += w + 2;
    }
    ImGui::End();
    return out;
}

InstanceInfo* InstanceCombo(InstanceInfo* cur, float width) {
    std::vector<std::string> ids = InstMgr.GetInstanceIds();
    if (ids.empty()) return nullptr;
    InstanceInfo* out = cur;
    ImGui::SetNextItemWidth(width);
    if (ImGui::BeginCombo("##inst", cur ? cur->name.c_str() : "-")) {
        for (auto& id : ids) {
            InstanceInfo* i = InstMgr.GetInstance(id);
            if (!i) continue;
            bool sel = (cur && cur->id == id);
            if (ImGui::Selectable(i->name.c_str(), sel)) {
                InstMgr.SetActiveInstance(id);
                out = InstMgr.GetActiveInstance();
            }
            if (sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    return out;
}

InstanceInfo* InstanceComboPos(InstanceInfo* cur, float x, float y, float width) {
    std::vector<std::string> ids = InstMgr.GetInstanceIds();
    if (ids.empty()) return nullptr;
    InstanceInfo* out = cur;
    ImGui::SetNextWindowPos(ImVec2(x, y));
    ImGui::SetNextWindowSize(ImVec2(width + 20, 34));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4, 4));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##icp", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar(2);
    ImGui::SetNextItemWidth(width);
    if (ImGui::BeginCombo("##ic", cur ? cur->name.c_str() : "-")) {
        for (auto& id : ids) {
            InstanceInfo* i = InstMgr.GetInstance(id);
            if (!i) continue;
            bool sel = (cur && cur->id == id);
            if (ImGui::Selectable(i->name.c_str(), sel)) {
                InstMgr.SetActiveInstance(id);
                out = InstMgr.GetActiveInstance();
            }
            if (sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::End();
    return out;
}

void EmptyBoard(const char* designName, const char* hint) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(14, 16, 22, 255));
    char line[160];
    snprintf(line, sizeof line, "%s  |  %s", "MVPimguiForm", designName ? designName : "");
    ImVec2 ts = ImGui::CalcTextSize(line);
    dl->AddText(ImVec2((s.x - ts.x) * 0.5f, s.y * 0.5f - 78), IM_COL32(240, 244, 250, 255), line);
    const char* h2 = hint ? hint : "Bir dosya acin, gercek veriler tasarimin icine oturur.";
    ts = ImGui::CalcTextSize(h2);
    dl->AddText(ImVec2((s.x - ts.x) * 0.5f, s.y * 0.5f - 50), IM_COL32(140, 148, 160, 255), h2);
    // iki büyük düğme: aç / süreç ekle
    struct Btn { const char* t; void (*fn)(); };
    Btn bs[2] = { { "Dosya Ac (Ctrl+O)", MVP_DoOpen }, { "Surec Ekle", MVP_DoAttach } };
    float bw = 220, gap = 24;
    float x0 = (s.x - (bw * 2 + gap)) * 0.5f, y = s.y * 0.5f + 4;
    for (int i = 0; i < 2; i++) {
        ImVec2 a(x0 + i * (bw + gap), y), b(a.x + bw, a.y + 44);
        dl->AddRectFilled(a, b, IM_COL32(30, 36, 48, 255), 6.0f);
        dl->AddRect(a, b, IM_COL32(70, 80, 96, 255), 6.0f);
        ts = ImGui::CalcTextSize(bs[i].t);
        dl->AddText(ImVec2(a.x + (bw - ts.x) * 0.5f, a.y + (44 - ts.y) * 0.5f), IM_COL32(230, 236, 244, 255), bs[i].t);
        if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) bs[i].fn();
    }
    HintBar(s.y - 26, s.x, nullptr);
}

void CloseButton(float rightX, float centerY) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    float r = 11;
    ImVec2 c(rightX - r - 6, centerY);
    dl->AddCircleFilled(c, r, IM_COL32(200, 70, 60, 255), 16);
    dl->AddLine(ImVec2(c.x - 4, c.y - 4), ImVec2(c.x + 4, c.y + 4), IM_COL32(255, 255, 255, 220), 2);
    dl->AddLine(ImVec2(c.x - 4, c.y + 4), ImVec2(c.x + 4, c.y - 4), IM_COL32(255, 255, 255, 220), 2);
    if (ImGui::IsMouseHoveringRect(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r)) &&
        ImGui::IsMouseClicked(0)) MVP_RequestClose();
}

void HintBar(float y, float w, const char* extra) {
    char buf[192];
    snprintf(buf, sizeof buf, "F9: tasarim secici  |  tasarim: %s  |  %s",
        g_uiDesign > 0 ? "aktif" : "klasik", extra ? extra : "ayni motor, ayni gercek renderer'lar");
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddText(ImVec2(10, y), IM_COL32(110, 118, 132, 255), buf);
    (void)w;
}

void AddrBar(InstanceInfo* inst, ImVec2 pos, ImVec2 size, ImU32 bg, ImU32 accent,
             const char* label) {
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(22, 26, 34, 255));
    ImGui::PushStyleColor(ImGuiCol_Button, accent);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 4));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin(label, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
    static char addrBuf[32] = "";
    if (inst) {
        char cur[32];
        snprintf(cur, sizeof cur, "%llX", (unsigned long long)inst->viewAddr);
        if (addrBuf[0] == 0) snprintf(addrBuf, sizeof addrBuf, "%s", cur);
    }
    ImGui::SetNextItemWidth(size.x - 70);
    ImGui::PushFont(MVP_MonoFont());
    if (ImGui::InputText("##addr", addrBuf, sizeof addrBuf,
        ImGuiInputTextFlags_EnterReturnsTrue)) {
        u64 a = strtoull(addrBuf, nullptr, 16);
        if (inst && a) MVP_Goto(a, inst);
    }
    ImGui::PopFont();
    ImGui::SameLine();
    if (ImGui::Button("Git")) {
        u64 a = strtoull(addrBuf, nullptr, 16);
        if (inst && a) MVP_Goto(a, inst);
    }
    ImGui::End();
}

void Led(ImVec2 center, float r, bool on, ImU32 onCol, ImU32 offCol) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddCircleFilled(center, r, on ? onCol : offCol, 12);
    if (on) dl->AddCircle(center, r + 2.5f, onCol, 12, 1.5f);
}

void InstSummary(InstanceInfo* inst, ImVec2 pos, float w, ImU32 textCol) {
    if (!inst) return;
    char buf[160];
    snprintf(buf, sizeof buf, "%s  |  %s  |  %dbit  |  0x%llX",
        inst->name.c_str(), inst->type == InstanceType::Process ? "SUREC" : "DOSYA",
        inst->is64bit ? 64 : 32, (unsigned long long)inst->viewAddr);
    ImGui::GetForegroundDrawList()->AddText(pos, textCol, buf);
    (void)w;
}

void OpenDesignMenu() { g_designMenu3 = true; }

} // namespace uides

using namespace uides;

// ---------------------------------------------------------------- D1
// Klasik Yerleşim+ : mevcut mimari, gerçek menü çubuğu ve durum çubuğu ile.
static void Shell1(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(18, 20, 27, 255));

    // başlık şeridi
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 34), IM_COL32(24, 28, 38, 255));
    dl->AddText(ImVec2(12, 9), IM_COL32(235, 240, 248, 255), "MVPimguiForm");
    dl->AddText(ImVec2(128, 11), IM_COL32(120, 130, 146, 255), MVP_Version());
    CloseButton(s.x, 17);

    // menü çubuğu
    ImGui::SetNextWindowPos(ImVec2(0, 34));
    ImGui::SetNextWindowSize(ImVec2(s.x, 26));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(30, 34, 44, 255));
    ImGui::Begin("#m1", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleColor();
    if (ImGui::BeginMenu("Dosya")) {
        if (ImGui::MenuItem("Ac...", "Ctrl+O")) MVP_DoOpen();
        if (ImGui::MenuItem("Surec Ekle...", "Ctrl+N")) MVP_DoAttach();
        ImGui::Separator();
        if (ImGui::MenuItem("Cikis")) MVP_RequestClose();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Gezinme")) {
        if (ImGui::MenuItem("Geri", "Alt+Sol")) MVP_NavBack(inst);
        if (ImGui::MenuItem("Ileri", "Alt+Sag")) MVP_NavForward(inst);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Yardim")) {
        ImGui::TextUnformatted("F9: tasarim secici — 10 kabuk ayni motor uzerinde");
        ImGui::EndMenu();
    }
    ImGui::End();

    // araç çubuğu
    dl->AddRectFilled(ImVec2(0, 60), ImVec2(s.x, 92), IM_COL32(36, 41, 53, 255));
    struct TB { const char* t; void (*fn)(); };
    TB tbs[] = { {"Ac", MVP_DoOpen}, {"Ekle", MVP_DoAttach}, {"Geri", nullptr}, {"Ileri", nullptr} };
    float tx = 12;
    for (auto& b : tbs) {
        if (ImGui::IsMouseHoveringRect(ImVec2(tx, 62), ImVec2(tx + 58, 90)) && ImGui::IsMouseClicked(0)) {
            if (b.fn) b.fn(); else if (b.t[0] == 'G' && b.t[1] == 'e') MVP_NavBack(inst); else MVP_NavForward(inst);
        }
        dl->AddRectFilled(ImVec2(tx, 66), ImVec2(tx + 58, 86), IM_COL32(48, 55, 70, 255), 4);
        ImVec2 ts = ImGui::CalcTextSize(b.t);
        dl->AddText(ImVec2(tx + (58 - ts.x) * 0.5f, 68 + (18 - ts.y) * 0.5f), IM_COL32(210, 216, 226, 255), b.t);
        tx += 64;
    }
    InstSummary(inst, ImVec2(tx + 16, 70), 400, IM_COL32(150, 158, 172, 255));

    // adres çubuğu
    AddrBar(inst, ImVec2(0, 92), ImVec2(s.x, 30), IM_COL32(26, 30, 39, 255), IM_COL32(70, 96, 140, 255), "#a1");

    // üç kolon
    float top = 122, bot = s.y - 24;
    float lw = 300, rw = 280;
    float cw = s.x - lw - rw - 12;
    static int leftTab = 0;
    const char* names[] = { "Imports", "Sections", "Strings" };
    leftTab = TabStrip("#t1l", ImVec2(0, top), ImVec2(lw, 24), leftTab, names, 3,
        IM_COL32(26, 30, 39, 255), IM_COL32(66, 110, 170, 255));
    View("#v1l", UID_TAB_IMPORTS + leftTab, inst, ImVec2(0, top + 24), ImVec2(lw, bot - top - 24));

    View("#v1c", UID_TAB_DISASM, inst, ImVec2(lw + 6, top), ImVec2(cw, (bot - top) * 0.62f - 3));
    View("#v1ch", UID_TAB_HEX, inst, ImVec2(lw + 6, top + (bot - top) * 0.62f + 3),
        ImVec2(cw, (bot - top) * 0.38f - 6));

    // sağ: denetçi
    ImGui::SetNextWindowPos(ImVec2(lw + cw + 12, top));
    ImGui::SetNextWindowSize(ImVec2(rw, bot - top));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(24, 28, 37, 255));
    ImGui::Begin("#i1", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::TextUnformatted("DENETCI");
    ImGui::Separator();
    if (inst && inst->loaded) {
        ImGui::Text("Ornek: %s", inst->name.c_str());
        ImGui::Text("Taban: 0x%llX", (unsigned long long)inst->mem.base);
        ImGui::Text("Boyut: %llu KB", (unsigned long long)(inst->mem.data.size() / 1024));
        ImGui::Text("Gorunum: 0x%llX", (unsigned long long)inst->viewAddr);
        ImGui::Separator();
        ImGui::TextUnformatted("Bolumler (tikla: zipla)");
        for (auto& sec : inst->pe.secs) {
            ImGui::PushID((int)(sec.va & 0xFFFFFF));
            char lb[96];
            snprintf(lb, sizeof lb, "%-9s 0x%llX +%X", sec.name, 
                (unsigned long long)(inst->mem.base + sec.va), sec.vSz);
            if (ImGui::Selectable(lb)) MVP_Goto(inst->mem.base + sec.va, inst);
            ImGui::PopID();
        }
    }
    else ImGui::TextUnformatted("Ornek yok");
    ImGui::End();

    dl->AddRectFilled(ImVec2(0, s.y - 24), ImVec2(s.x, s.y), IM_COL32(24, 28, 38, 255));
    InstSummary(inst, ImVec2(10, s.y - 19), s.x - 300, IM_COL32(150, 158, 172, 255));
    dl->AddText(ImVec2(s.x - 280, s.y - 19), IM_COL32(110, 118, 132, 255), "D1 Klasik+  |  F9 tasarim");
}

// ---------------------------------------------------------------- D2
// Şerit (Ribbon): sekmeli büyük düğme grupları + çalışma alanı ön ayarları.
static void Shell2(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(21, 23, 31, 255));
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 32), IM_COL32(28, 32, 42, 255));
    dl->AddText(ImVec2(12, 8), IM_COL32(235, 240, 248, 255), "MVPimguiForm — Serit Atolyesi");
    CloseButton(s.x, 16);

    static int ribTab = 0;
    const char* rts[] = { "Dosya", "Analiz", "Gezinme", "Gorunum" };
    float ry = 32;
    ImGui::SetNextWindowPos(ImVec2(0, ry));
    ImGui::SetNextWindowSize(ImVec2(s.x, 108));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(34, 39, 51, 255));
    ImGui::PushStyleColor(ImGuiCol_Tab, IM_COL32(46, 52, 66, 255));
    ImGui::PushStyleColor(ImGuiCol_TabActive, IM_COL32(66, 110, 170, 255));
    ImGui::Begin("#rb", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleColor(3);
    ImGui::BeginTabBar("#rtb");
    for (int i = 0; i < 4; i++)
        if (ImGui::BeginTabItem(rts[i])) { ribTab = i; ImGui::EndTabItem(); }
    ImGui::EndTabBar();

    // büyük şerit düğmeleri (gerçek eylemler)
    struct RB { const char* t; const char* g; void (*fn)(); };
    RB rbs[] = {
        {"Ac", "Dosya", MVP_DoOpen}, {"Ekle", "Dosya", MVP_DoAttach},
        {"Geri", "Gezinme", nullptr}, {"Ileri", "Gezinme", nullptr},
        {"Tasarimlar", "Gorunum", nullptr},
    };
    float bx = 12;
    for (auto& b : rbs) {
        bool big = (b.t[0] == 'A' && b.t[1] == 'c');
        ImVec2 a(bx, ry + 30), sz2(big ? 96 : 80, 56);
        if (ImGui::IsMouseHoveringRect(a, ImVec2(a.x + sz2.x, a.y + sz2.y)) && ImGui::IsMouseClicked(0)) {
            if (b.fn) b.fn();
            else if (b.t[0] == 'G') MVP_NavBack(inst);
            else if (b.t[0] == 'I') MVP_NavForward(inst);
        }
        dl->AddRectFilled(a, ImVec2(a.x + sz2.x, a.y + sz2.y), IM_COL32(46, 54, 70, 255), 6);
        dl->AddRect(ImVec2(a.x, a.y + 4), ImVec2(a.x + sz2.x - 4, a.y + 4 + 30), IM_COL32(70, 82, 104, 255), 4);
        dl->AddText(ImVec2(a.x + 10, a.y + 10), IM_COL32(140, 170, 220, 255), b.g);
        dl->AddText(ImVec2(a.x + 8, a.y + 38), IM_COL32(228, 234, 242, 255), b.t);
        bx += sz2.x + 8;
    }
    ImGui::End();

    // çalışma alanı ön ayarları
    static int ws = 0;
    const char* wss[] = { "Kod", "Veri", "Ice Aktarma" };
    ImGui::SetNextWindowPos(ImVec2(0, 140));
    ImGui::SetNextWindowSize(ImVec2(s.x, 30));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(28, 32, 42, 255));
    ImGui::Begin("#ws", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::TextUnformatted("  Calisma Alani:");
    ImGui::SameLine();
    for (int i = 0; i < 3; i++) {
        ImGui::PushID(i);
        if (ImGui::RadioButton(wss[i], ws == i)) ws = i;
        ImGui::SameLine();
        ImGui::PopID();
    }
    ImGui::SameLine();
    ImGui::TextDisabled("  |  on ayar, panelleri yeniden dizer");
    ImGui::End();

    float top = 170, bot = s.y - 26;
    if (ws == 0) {
        View("#v2d", UID_TAB_DISASM, inst, ImVec2(0, top), ImVec2(s.x, (bot - top) * 0.62f));
        View("#v2h", UID_TAB_HEX, inst, ImVec2(0, top + (bot - top) * 0.62f + 4), ImVec2(s.x, (bot - top) * 0.38f - 4));
    }
    else if (ws == 1) {
        View("#v2h2", UID_TAB_HEX, inst, ImVec2(0, top), ImVec2(s.x, (bot - top) * 0.55f));
        View("#v2s", UID_TAB_STRINGS, inst, ImVec2(0, top + (bot - top) * 0.55f + 4), ImVec2(s.x, (bot - top) * 0.45f - 4));
    }
    else {
        float cw3 = s.x * 0.38f;
        View("#v2i", UID_TAB_IMPORTS, inst, ImVec2(0, top), ImVec2(cw3, bot - top));
        View("#v2sc", UID_TAB_SECTIONS, inst, ImVec2(cw3 + 4, top), ImVec2(s.x - cw3 - 4, (bot - top) * 0.5f));
        View("#v2st", UID_TAB_STRINGS, inst, ImVec2(cw3 + 4, top + (bot - top) * 0.5f + 4), ImVec2(s.x - cw3 - 4, (bot - top) * 0.5f - 4));
    }
    dl->AddRectFilled(ImVec2(0, s.y - 26), ImVec2(s.x, s.y), IM_COL32(28, 32, 42, 255));
    InstSummary(inst, ImVec2(10, s.y - 20), s.x - 300, IM_COL32(150, 158, 172, 255));
    dl->AddText(ImVec2(s.x - 290, s.y - 20), IM_COL32(110, 118, 132, 255), "D2 Serit  |  F9 tasarim");
}

// ---------------------------------------------------------------- D3
// Komut Güvertesi: minimal krom + omnibox + Ctrl+K paleti + ikon rayı.
static void Shell3(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(15, 17, 23, 255));

    // ince üst şerit: logo + omnibox + örnek + kapat
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 44), IM_COL32(19, 22, 29, 255));
    dl->AddRectFilled(ImVec2(0, 44), ImVec2(56, s.y), IM_COL32(19, 22, 29, 255));
    dl->AddText(ImVec2(16, 12), IM_COL32(90, 140, 220, 255), "MVP");
    dl->AddText(ImVec2(16, 26), IM_COL32(90, 120, 160, 255), "deck");

    // ikon rayı
    struct Rail { const char* ic; int tab; };
    Rail rails[] = { {"D", UID_TAB_DISASM}, {"H", UID_TAB_HEX}, {"I", UID_TAB_IMPORTS},
                     {"S", UID_TAB_SECTIONS}, {"T", UID_TAB_STRINGS} };
    static int railSel = 0;
    for (int i = 0; i < 5; i++) {
        ImVec2 a(8, 56 + i * 56), b(48, 56 + i * 56 + 48);
        bool sel = (railSel == i);
        dl->AddRectFilled(a, b, sel ? IM_COL32(40, 56, 80, 255) : IM_COL32(24, 28, 37, 255), 8);
        if (sel) dl->AddRectFilled(ImVec2(a.x - 4, a.y + 8), ImVec2(a.x - 1, b.y - 8), IM_COL32(90, 140, 220, 255));
        dl->AddText(ImVec2(a.x + 16, a.y + 8), sel ? IM_COL32(170, 200, 240, 255) : IM_COL32(120, 130, 146, 255), rails[i].ic);
        dl->AddText(ImVec2(a.x + 6, a.y + 26), IM_COL32(96, 104, 118, 255), TabName(rails[i].tab));
        if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) railSel = i;
    }

    // omnibox (adres veya komut)
    ImGui::SetNextWindowPos(ImVec2(64, 6));
    ImGui::SetNextWindowSize(ImVec2(s.x - 64 - 300, 32));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(24, 28, 37, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(16, 19, 26, 255));
    ImGui::Begin("#ob", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor(2);
    static char obBuf[96] = "";
    ImGui::PushFont(MVP_MonoFont());
    ImGui::SetNextItemWidth(s.x - 64 - 340);
    bool go = ImGui::InputTextWithHint("##ob", "adres (0x...) veya komut — Ctrl+K: palet, yardim icin: help",
        obBuf, sizeof obBuf, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopFont();
    if (go && inst) {
        if (obBuf[0] == 'h' && obBuf[1] == 'e') obBuf[0] = 0, g_designMenu3 = true;
        else {
            u64 a = strtoull(obBuf, nullptr, 16);
            if (a) MVP_Goto(a, inst);
        }
    }
    ImGui::End();
    inst = InstanceCombo(inst, 200);
    ImGui::SameLine();
    CloseButton(s.x, 22);

    // sağ denetçi sütunu (kapanabilir)
    static bool inspOpen = true;
    float inspW = inspOpen ? 250 : 26;
    ImVec2 vp(56, 50), vs(s.x - 56 - inspW - 6, s.y - 50 - 26);
    View("#v3r", railSel == 0 ? UID_TAB_DISASM : railSel == 1 ? UID_TAB_HEX : railSel == 2 ? UID_TAB_IMPORTS
        : railSel == 3 ? UID_TAB_SECTIONS : UID_TAB_STRINGS, inst, vp, vs);

    // denetçi
    ImGui::SetNextWindowPos(ImVec2(s.x - inspW, 50));
    ImGui::SetNextWindowSize(ImVec2(inspW, s.y - 50 - 26));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(19, 22, 29, 255));
    ImGui::Begin("#i3", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    if (ImGui::Selectable(inspOpen ? "> daralt" : "< ac")) inspOpen = !inspOpen;
    if (inspOpen && inst && inst->loaded) {
        ImGui::Separator();
        ImGui::TextUnformatted("HIZLI ZIPLAMA");
        if (ImGui::Selectable("Giris noktasi")) MVP_Goto(inst->mem.base + inst->pe.ep, inst);
        for (auto& sec : inst->pe.secs) {
            ImGui::PushID((int)(sec.va & 0xFFFFFF));
            if (ImGui::Selectable(sec.name)) MVP_Goto(inst->mem.base + sec.va, inst);
            ImGui::PopID();
        }
        ImGui::Separator();
        ImGui::Text("Gorunum: 0x%llX", (unsigned long long)inst->viewAddr);
    }
    ImGui::End();

    dl->AddText(ImVec2(64, s.y - 20), IM_COL32(110, 118, 132, 255), "D3 Komut Guvbertesi  |  F9 tasarim  |  Ctrl+K palet");
    // Ctrl+K paleti
    if (ImGui::IsKeyPressed(ImGuiKey_K, false) && ImGui::GetIO().KeyCtrl) g_designMenu3 = true;
}

// ---------------------------------------------------------------- D4
// Ağaç Gezgini: sol filtreli ağaç + kırıntı çubuğu + alt detay.
static void Shell4(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(17, 19, 26, 255));
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 30), IM_COL32(25, 29, 39, 255));
    dl->AddText(ImVec2(10, 7), IM_COL32(235, 240, 248, 255), "MVP Agac Gezgini");
    CloseButton(s.x, 15);

    float top = 30, bot = s.y - 24;
    float tw = 300;

    // sol: filtre + ağaç
    ImGui::SetNextWindowPos(ImVec2(0, top));
    ImGui::SetNextWindowSize(ImVec2(tw, bot - top));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(22, 25, 33, 255));
    ImGui::Begin("#tree4", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    static char filt[64] = "";
    ImGui::SetNextItemWidth(tw - 20);
    ImGui::InputTextWithHint("##f", "ara... (bolum/import)", filt, sizeof filt);
    ImGui::Separator();
    if (inst && inst->loaded) {
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode(inst->name.c_str())) {
            if (ImGui::TreeNode("Bolumler")) {
                for (auto& sec : inst->pe.secs) {
                    if (filt[0] && strstr(sec.name, filt) == nullptr) continue;
                    ImGui::PushID((int)(sec.va & 0xFFFFFF));
                    char lb[96];
                    snprintf(lb, sizeof lb, "%-9s 0x%llX +%X",
                        sec.name, (unsigned long long)(inst->mem.base + sec.va), sec.vSz);
                    if (ImGui::Selectable(lb)) MVP_Goto(inst->mem.base + sec.va, inst);
                    ImGui::PopID();
                }
                ImGui::TreePop();
            }
            if (ImGui::TreeNode("Import DLL'leri")) {
                for (auto& d : inst->pe.imps) {
                    if (filt[0] && d.name.find(filt) == std::string::npos) continue;
                    if (ImGui::TreeNode(d.name.c_str())) {
                        for (auto& f : d.funcs) {
                            if (filt[0] && f.name.find(filt) == std::string::npos) continue;
                            ImGui::PushID((int)(f.iatAddr & 0xFFFFFF));
                            if (ImGui::Selectable(f.name.c_str())) MVP_Goto(f.iatAddr, inst);
                            ImGui::PopID();
                        }
                        ImGui::TreePop();
                    }
                }
                ImGui::TreePop();
            }
            ImGui::TreePop();
        }
    }
    else ImGui::TextUnformatted("Ornek yok — dosya acin");
    ImGui::End();

    // kırıntı çubuğu
    AddrBar(inst, ImVec2(tw + 4, top), ImVec2(s.x - tw - 4, 30), IM_COL32(25, 29, 39, 255),
        IM_COL32(70, 96, 140, 255), "#bc4");

    // ana: sökücü + hex
    float mtop = top + 34;
    View("#v4d", UID_TAB_DISASM, inst, ImVec2(tw + 4, mtop), ImVec2(s.x - tw - 4, (bot - mtop) * 0.64f));
    View("#v4h", UID_TAB_HEX, inst, ImVec2(tw + 4, mtop + (bot - mtop) * 0.64f + 4),
        ImVec2(s.x - tw - 4, (bot - mtop) * 0.36f - 4));

    dl->AddRectFilled(ImVec2(0, s.y - 24), ImVec2(s.x, s.y), IM_COL32(25, 29, 39, 255));
    InstSummary(inst, ImVec2(10, s.y - 19), s.x - 300, IM_COL32(150, 158, 172, 255));
    dl->AddText(ImVec2(s.x - 280, s.y - 19), IM_COL32(110, 118, 132, 255), "D4 Agac  |  F9 tasarim");
}

// ---------------------------------------------------------------- D5
// Terminal Kokpiti: fosfor yeşili TTY estetiği + komut satırı.
static void Shell5(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImU32 bg = IM_COL32(4, 8, 6, 255), grn = IM_COL32(80, 220, 120, 255),
        dim = IM_COL32(40, 130, 80, 255), bright = IM_COL32(160, 255, 190, 255);
    dl->AddRectFilled(ImVec2(0, 0), s, bg);

    // üst durum satırı
    char top[160];
    snprintf(top, sizeof top, " MVP:// %s  ADDR:%llX  %s",
        inst ? inst->name.c_str() : "yok", inst ? (unsigned long long)inst->viewAddr : 0ULL,
        inst && inst->loaded ? (inst->is64bit ? "64BIT" : "32BIT") : "BEKLEMEDE");
    dl->AddText(MVP_MonoFont(), MVP_MonoSize(), ImVec2(12, 8), bright, top);
    dl->AddRect(ImVec2(6, 4), ImVec2(s.x - 6, 26), dim);
    CloseButton(s.x, 15);

    // çift çizgili çerçeveler (TTY görünümü)
    float top2 = 32, bot2 = s.y - 96;
    dl->AddRect(ImVec2(8, top2), ImVec2(s.x - 8, top2 + (bot2 - top2) * 0.62f), dim, 0, 0, 2.0f);
    dl->AddRect(ImVec2(8, top2 + (bot2 - top2) * 0.62f + 6), ImVec2(s.x - 8, bot2), dim, 0, 0, 2.0f);
    dl->AddText(ImVec2(16, top2 + 4), grn, "[ SOKUM EKRANI ]");
    dl->AddText(ImVec2(16, top2 + (bot2 - top2) * 0.62f + 10), grn, "[ BELLEK EKRANI ]");

    View("#v5d", UID_TAB_DISASM, inst, ImVec2(12, top2 + 22), ImVec2(s.x - 24, (bot2 - top2) * 0.62f - 28));
    View("#v5h", UID_TAB_HEX, inst, ImVec2(12, top2 + (bot2 - top2) * 0.62f + 24), ImVec2(s.x - 24, (bot2 - top2) * 0.38f - 30));

    // tarama çizgileri (hafif)
    for (float y = 30; y < s.y; y += 4)
        dl->AddLine(ImVec2(0, y), ImVec2(s.x, y), IM_COL32(0, 0, 0, 26), 1);

    // komut satırı + son çıktılar
    ImGui::SetNextWindowPos(ImVec2(8, bot2 + 8));
    ImGui::SetNextWindowSize(ImVec2(s.x - 16, 84));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, bg);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(8, 16, 12, 255));
    ImGui::PushStyleColor(ImGuiCol_Text, grn);
    ImGui::Begin("#tty", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor(3);
    static char cmd[96] = "";
    static char log3[3][96] = { "", "", "" };
    ImGui::PushFont(MVP_MonoFont());
    ImGui::Text("> %s", log3[0]);
    ImGui::Text("  %s", log3[1]);
    ImGui::Text("  %s", log3[2]);
    bool enter = ImGui::InputText(">>", cmd, sizeof cmd, ImGuiInputTextFlags_EnterReturnsTrue);
    if (enter && cmd[0]) {
        snprintf(log3[2], 96, "%s", log3[1]);
        snprintf(log3[1], 96, "%s", log3[0]);
        snprintf(log3[0], 96, "komut: %s", cmd);
        if (strncmp(cmd, "goto", 4) == 0 && inst) {
            u64 a = strtoull(cmd + 4, nullptr, 16);
            if (a) MVP_Goto(a, inst);
        }
        else if (strncmp(cmd, "open", 4) == 0) MVP_DoOpen();
        else if (strncmp(cmd, "design", 6) == 0) g_designMenu3 = true;
        else if (strncmp(cmd, "help", 4) == 0)
            snprintf(log3[0], 96, "goto <hex> | open | design | help");
        cmd[0] = 0;
    }
    ImGui::PopFont();
    ImGui::End();
    HintBar(s.y - 18, s.x, "D5 Terminal Kokpiti — komut: help");
}

// ---------------------------------------------------------------- palet / seçici
static const char* const g_designNames[82] = {
    "Klasik (v9 panel duzeni)",
    "D1  Klasik+  — menu + durum cubugu ile mevcut mimari",
    "D2  Serit Atolyesi — ribbon + calisma alani on ayarlari",
    "D3  Komut Guvertesi — omnibox + Ctrl+K paleti + ikon rayi",
    "D4  Agac Gezgini — sol agac + kirinti + detay",
    "D5  Terminal Kokpiti — TTY yesil + komut satiri",
    "D6  Bolge Kokpiti — 2x2 sabit grid + LED'ler",
    "D7  Sekme Tarayici — nesne basina sekme + omnibox",
    "D8  Istif Calisma Alanlari — dikey is guverte + katlanir seritler",
    "D9  Kart Atolyesi — suruklenebilir kart tahtasi",
    "D10 Analist Izgarasi — yogun veri terminali",
    "D11 Odak Akisi — zen merkez + ortam degradesi + chip HUD",
    "D12 Zeki Asistan — sol veri + sag gercek onerilerle copilot",
    "D13 Sitrip Panosu — KPI kartlari + mini harita + kayar bant",
    "D14 Holografik Graf — gercek dugum takimyildizi, tikla zipla",
    "D15 Kanit Masasi — bantli kartlar + kirmizi ipler + not",
    "D16 Komuta Izgarasi — emir satiri + varlik listesi + ops gunlugu",
    "D17 Dalga Kokpiti — tum goruntu adres kaydiricisi + izler",
    "D18 Radyal Katmanlar — yay menu + merkez sahne",
    "D19 Senkron Lensler — ayni adres dort mercekte + mini harita",
    "D20 Nebula HUD — yildiz alani + braket cerceveler + ticker",
    "T1  Buzul Vadisi — acik buzlu cam kartlar + kar taneleri",
    "T2  Obsidyen Arsivi — cilt sirti sekmeler + altin cift cerceve",
    "T3  Amber CRT — 1978 amber fosfor, tarama cizgileri",
    "T4  Makine Dairesi — HMI kadranlar + tehlike seridi",
    "T5  Origami — kagit katlamalari + kirmizi murekkep",
    "T6  Gece Surusu — araba kokpiti: buy kadran + telemetri",
    "T7  Kayit Studyosu — mikser kanallari, VU'lar gercek bayt",
    "T8  Metro Agi — hat haritasi + vagon cami paneli",
    "T9  Gazete Baskisi — manset + uc sutun + kirmizi muhur",
    "T10 Karbon Yarisi — karbon dokusu + pit panosu + FPS bandi",
    "T11 Deniz Feneri — donen isik + pusula + halat cerceveler",
    "T12 Radyo Frekansi — gercek spektrum + tuner rayi",
    "T13 Labirent — mesale titremesi + bolum odalari (tikla zipla)",
    "T14 Kutup Istasyonu — aurora + kar + buz panelleri",
    "T15 Sinema Perdesi — kirmizi pileler + letterbox + film",
    "T16 MAVI SABLON (BP) — koseli kablolar, suruklenebilir dugumler",
    "T17 DEVRE KARTI (BP) — 45 derece izler + altin pinler",
    "T18 MODULER SENTEZ (BP) — krem moduller + sarkik yama kablolari",
    "T19 KUANTUM GRAFIGI (BP) — akan bezler + renkli basliklar + mini harita",
    "T20 FABRIKA HATTI (BP) — konveyor + adres paketi + vana borulari",
    "U1  Denge Atolyesi — OZELLIK: duzen kaydiricisi (panel orani canli)",
    "U2  Isi Haritasi — OZELLIK: 16x16 gercek isi haritasi, tikla zipla",
    "U3  Kurgu Odasi — OZELLIK: adres kaydiricisi (cetveli surukle)",
    "U4  Komut Feneri — OZELLIK: komut satiri (0xadres/ep/sec/imp)",
    "U5  Sozluk Indeksi — OZELLIK: hover bilgi kartlari (gercek bolum)",
    "U6  Tekerlek — OZELLIK: 6 dilimli radyal menu (5 gorunum + EP)",
    "U7  Karanlik Oda — OZELLIK: kart destesi z-dongusu",
    "U8  Gezgin — OZELLIK: geri/ileri + adres gecmisi (crupe tikla)",
    "U9  Gozetim Duvari — OZELLIK: kadrant buyutme (4 kamera + mini)",
    "U10 Basamak Panosu — OZELLIK: split-flap adres + +- adim dugmeleri",
    "U11 Gokyuzu Terasi — OZELLIK: fare paralaks (4 katman)",
    "U12 Sunum Sahnesi — OZELLIK: otomatik tur (tiklama durdurur)",
    "U13 Vintage Radyo — OZELLIK: doner kanal kadrani (6 kilit)",
    "U14 Gece Lambasi — OZELLIK: karartma tokasi (%0-70)",
    "U15 Buluntu Panosu — OZELLIK: gercek DLL/bolum kanban kartlari",
    "U16 Radar Gezgini — OZELLIK: blip=gercek bolum, tikla zipla",
    "U17 Masaustu — OZELLIK: suruklenebilir pencereler + gorev cubugu",
    "U18 Panorama Vadisi — OZELLIK: kenar kaydirma + mini harita",
    "U19 Ayna Salonu — OZELLIK: iki canli gorunum + takas dugmesi",
    "U20 Komuta Kursesu — OZELLIK: 8 hizli eylem rayi (hepsi gercek)",
    "KlasikX — KLASIK + x1 sol ray + x2 ciron daralt + x3 alan modlari",
    "Y1  Fener Istasyonu — x1x2x3 + bolum ziplama cipleri",
    "Y2  Buz Kesen — x1x2x3 + hover buz karti (bolum/EP)",
    "Y3  Kitap Rafi — x1x2x3 + yer imi gecmisi cipleri",
    "Y4  Neon Kavsak — x1x2x3 + adres adimlayici (-0x100..+0x100)",
    "Y5  Orman Gozcu — x1x2x3 + KAYIT rozeti + tarama cizgisi",
    "Y6  Murekkep — x1x2x3 + gercek bolum seridi (kagit teması)",
    "Y7  Kum Saati — x1x2x3 + buyuk haneli canli adres panosu",
    "Y8  Ucak Kokpiti — x1x2x3 + FPS/adres/gosterge kadranlari",
    "Y9  Bulut Katmani — x1x2x3 + nefes alan aktif alan + bulutlar",
    "Y10 Fabrika Zili — x1x2x3 + ALARM: EP zipla + kirmizi parilti",
    "Y11 Gece Dukkani — x1x2x3 + vitrin isigi anahtari (karartma)",
    "Y12 Dag Yolu — x1x2x3 + kirinti izi (yol taslari geri donus)",
    "Y13 Kristal Magara — x1x2x3 + ray uzerinde parilti huzmesi",
    "Y14 Retro Terminal — x1x2x3 + CRT tarama + imlec",
    "Y15 Sahne Isiklari — x1x2x3 + gezinen spot konisi",
    "Y16 Kutuphane Gecesi — x1x2x3 + gercek bolum katalog kartlari",
    "Y17 Deniz Feneri — x1x2x3 + doner kule huzmesi",
    "Y18 Piksel Atolye — x1x2x3 + ZAR AT: rastgele gercek bolum",
    "Y19 Buzul Vadi — x1x2x3 + surukulebilir termometre (adres)",
    "Y20 Gun Batimi — x1x2x3 + gunes konumu = adres konumu",
};

const char* UiDesignName(int d) {
    if (d < 0 || d > 81) return "";
    return g_designNames[d];
}

static void DesignMenuOverlay() {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImVec2 wp(s.x * 0.5f - 330, s.y * 0.5f - 250);
    ImGui::SetNextWindowPos(wp);
    ImGui::SetNextWindowSize(ImVec2(680, 580));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(16, 18, 25, 245));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    ImGui::Begin("Tasarim Secici (F9)", &g_designMenu3,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    ImGui::TextUnformatted("Ayni motor, ayni gercek renderer'lar — sadece kabuk farkli.");
    ImGui::Text("Su an: %s   |   exe varsayilani: tasarim %d", g_designNames[g_uiDesign], (int)UI_DESIGN_BUILD);
    ImGui::Separator();
    ImGui::TextDisabled("82 duzen: klasik + D + T + U + KlasikX + Y1-Y20 (x1x2x3 kuralli).");
    ImGui::BeginChild("#dlist", ImVec2(-1, 430), true, ImGuiWindowFlags_NoScrollbar);
    for (int i = 0; i < 82; i++) {
        bool cur = (g_uiDesign == i);
        ImGui::PushID(i);
        if (ImGui::Selectable(g_designNames[i], cur)) { g_uiDesign = i; g_designMenu3 = false; }
        if (cur) ImGui::SetItemDefaultFocus();
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::Separator();
    ImGui::TextDisabled("F9 kapatir; secim aninda uygulanir. Klasik = 0. indeks.");
    ImGui::TextDisabled("F8 = Ozellik Merkezi: 15 menu, 5 tanesi Blueprint (node-grafik).");
    ImGui::End();
}

// ---------------------------------------------------------------- çerçeve
void RenderUiDesignFrame() {
    if (ImGui::IsKeyPressed(ImGuiKey_F9, false)) g_designMenu3 = !g_designMenu3;
    InstanceInfo* inst = InstMgr.GetActiveInstance();
    if (!inst) {
        auto ids = InstMgr.GetInstanceIds();
        if (!ids.empty()) inst = InstMgr.GetInstance(ids[0]);
    }
    switch (g_uiDesign) {
    case 1: Shell1(inst); break;
    case 2: Shell2(inst); break;
    case 3: Shell3(inst); break;
    case 4: Shell4(inst); break;
    case 5: Shell5(inst); break;
    case 6: RenderShell6(inst); break;
    case 7: RenderShell7(inst); break;
    case 8: RenderShell8(inst); break;
    case 9: RenderShell9(inst); break;
    case 10: RenderShell10(inst); break;
    case 11: RenderShell11(inst); break;
    case 12: RenderShell12(inst); break;
    case 13: RenderShell13(inst); break;
    case 14: RenderShell14(inst); break;
    case 15: RenderShell15(inst); break;
    case 16: RenderShell16(inst); break;
    case 17: RenderShell17(inst); break;
    case 18: RenderShell18(inst); break;
    case 19: RenderShell19(inst); break;
    case 20: RenderShell20(inst); break;
    case 21: RenderShell21(inst); break;
    case 22: RenderShell22(inst); break;
    case 23: RenderShell23(inst); break;
    case 24: RenderShell24(inst); break;
    case 25: RenderShell25(inst); break;
    case 26: RenderShell26(inst); break;
    case 27: RenderShell27(inst); break;
    case 28: RenderShell28(inst); break;
    case 29: RenderShell29(inst); break;
    case 30: RenderShell30(inst); break;
    case 31: RenderShell31(inst); break;
    case 32: RenderShell32(inst); break;
    case 33: RenderShell33(inst); break;
    case 34: RenderShell34(inst); break;
    case 35: RenderShell35(inst); break;
    case 36: RenderShell36(inst); break;
    case 37: RenderShell37(inst); break;
    case 38: RenderShell38(inst); break;
    case 39: RenderShell39(inst); break;
    case 40: RenderShell40(inst); break;
    case 41: RenderShell41(inst); break;
    case 42: RenderShell42(inst); break;
    case 43: RenderShell43(inst); break;
    case 44: RenderShell44(inst); break;
    case 45: RenderShell45(inst); break;
    case 46: RenderShell46(inst); break;
    case 47: RenderShell47(inst); break;
    case 48: RenderShell48(inst); break;
    case 49: RenderShell49(inst); break;
    case 50: RenderShell50(inst); break;
    case 51: RenderShell51(inst); break;
    case 52: RenderShell52(inst); break;
    case 53: RenderShell53(inst); break;
    case 54: RenderShell54(inst); break;
    case 55: RenderShell55(inst); break;
    case 56: RenderShell56(inst); break;
    case 57: RenderShell57(inst); break;
    case 58: RenderShell58(inst); break;
    case 59: RenderShell59(inst); break;
    case 60: RenderShell60(inst); break;
    case 61: RenderShell61(inst); break;
    case 62: RenderShell62(inst); break;
    case 63: RenderShell63(inst); break;
    case 64: RenderShell64(inst); break;
    case 65: RenderShell65(inst); break;
    case 66: RenderShell66(inst); break;
    case 67: RenderShell67(inst); break;
    case 68: RenderShell68(inst); break;
    case 69: RenderShell69(inst); break;
    case 70: RenderShell70(inst); break;
    case 71: RenderShell71(inst); break;
    case 72: RenderShell72(inst); break;
    case 73: RenderShell73(inst); break;
    case 74: RenderShell74(inst); break;
    case 75: RenderShell75(inst); break;
    case 76: RenderShell76(inst); break;
    case 77: RenderShell77(inst); break;
    case 78: RenderShell78(inst); break;
    case 79: RenderShell79(inst); break;
    case 80: RenderShell80(inst); break;
    case 81: RenderShell81(inst); break;
    default: break;
    }
    if (g_designMenu3) DesignMenuOverlay();
}
