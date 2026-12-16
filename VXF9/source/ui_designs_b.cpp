// ui_designs_b.cpp — x3: kabuk tasarımları D6..D10.
// D6 Bölge Kokpiti (2x2), D7 Sekme Tarayıcı, D8 İstif Çalışma Alanları,
// D9 Kart Atölyesi, D10 Analist Izgarası. Hepsi gerçek renderer'ları gömer.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>

using namespace uides;

// ---------------------------------------------------------------- D6
// Bölge Kokpiti: sabit 2x2 ızgara + üst kokpit şeridi + LED'ler.
void RenderShell6(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(13, 15, 20, 255));

    // kokpit üst şeridi
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 46), IM_COL32(22, 26, 34, 255));
    dl->AddRect(ImVec2(0, 46), ImVec2(s.x, 47), IM_COL32(46, 54, 68, 255));
    dl->AddText(ImVec2(12, 6), IM_COL32(240, 244, 250, 255), "MVP KOKPIT — BOLGE");
    dl->AddText(ImVec2(12, 24), IM_COL32(120, 130, 146, 255), "2x2 sabit bolge: gezinme | sokum / bellek | denetci");
    // LED'ler
    bool refOk = inst && inst->refsBuilt, editOk = inst && inst->loaded;
    Led(ImVec2(s.x - 250, 23), 5, refOk, IM_COL32(80, 200, 120, 255), IM_COL32(50, 60, 50, 255));
    dl->AddText(ImVec2(s.x - 238, 16), IM_COL32(130, 140, 156, 255), "REFS");
    Led(ImVec2(s.x - 180, 23), 5, editOk, IM_COL32(220, 160, 60, 255), IM_COL32(50, 60, 50, 255));
    dl->AddText(ImVec2(s.x - 168, 16), IM_COL32(130, 140, 156, 255), "LOADED");
    ImGui::SetNextWindowPos(ImVec2(s.x - 350, 8));
    ImGui::SetNextWindowSize(ImVec2(90, 30));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(22, 26, 34, 0));
    ImGui::Begin("#i6c", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleColor();
    inst = uides::InstanceCombo(inst, 84);
    ImGui::End();
    uides::CloseButton(s.x, 23);

    // 2x2 ızgara
    float gap = 6, top = 53, bot = s.y - 24;
    float w = (s.x - gap * 3) * 0.5f, h = (bot - top - gap) * 0.5f;
    float x1 = gap, x2 = gap * 2 + w, y1 = top, y2 = top + h + gap;

    // TL: gezinme (sekmeli)
    static int q6 = 0;
    const char* qn[] = { "Imports", "Sections", "Strings" };
    q6 = uides::TabStrip("#q6", ImVec2(x1, y1), ImVec2(w, 22), q6, qn, 3,
        IM_COL32(20, 24, 31, 255), IM_COL32(120, 90, 40, 255));
    uides::View("#v6tl", UID_TAB_IMPORTS + q6, inst, ImVec2(x1, y1 + 22), ImVec2(w, h - 22));
    // TR: sökücü
    uides::View("#v6tr", UID_TAB_DISASM, inst, ImVec2(x2, y1), ImVec2(w, h), IM_COL32(16, 18, 24, 255));
    // BL: hex
    uides::View("#v6bl", UID_TAB_HEX, inst, ImVec2(x1, y2), ImVec2(w, h), IM_COL32(16, 18, 24, 255));
    // BR: denetçi
    ImGui::SetNextWindowPos(ImVec2(x2, y2));
    ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(20, 24, 31, 255));
    ImGui::Begin("#q6br", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::TextUnformatted("DENETCI");
    ImGui::Separator();
    if (inst && inst->loaded) {
        ImGui::Text("Ornek : %s", inst->name.c_str());
        ImGui::Text("Adres : 0x%llX", (unsigned long long)inst->viewAddr);
        ImGui::Text("Taban : 0x%llX  Boyut: %u KB", (unsigned long long)inst->mem.base,
            (unsigned)(inst->mem.data.size() / 1024));
        ImGui::Separator();
        ImGui::TextUnformatted("Hizli ziplama:");
        if (ImGui::Selectable("  Giris noktasi")) MVP_Goto(inst->mem.base + inst->pe.ep, inst);
        for (auto& sec : inst->pe.secs) {
            ImGui::PushID((int)(sec.va & 0xFFFFFF));
            char lb[64];
            snprintf(lb, sizeof lb, "  %s", sec.name);
            if (ImGui::Selectable(lb)) MVP_Goto(inst->mem.base + sec.va, inst);
            ImGui::PopID();
        }
        ImGui::Separator();
        if (ImGui::Button("Geri")) MVP_NavBack(inst);
        ImGui::SameLine();
        if (ImGui::Button("Ileri")) MVP_NavForward(inst);
    }
    else ImGui::TextUnformatted("Ornek yok — ust seritten ac");
    ImGui::End();

    dl->AddRectFilled(ImVec2(0, s.y - 24), ImVec2(s.x, s.y), IM_COL32(22, 26, 34, 255));
    uides::InstSummary(inst, ImVec2(10, s.y - 19), s.x - 300, IM_COL32(150, 158, 172, 255));
    dl->AddText(ImVec2(s.x - 280, s.y - 19), IM_COL32(110, 118, 132, 255), "D6 Bolge Kokpiti  |  F9 tasarim");
}

// ---------------------------------------------------------------- D7
// Sekme Tarayıcı: her nesne bir tarayıcı sekmesi + omnibox + yer imleri.
struct BTab { int tab; u64 addr; char title[96]; };

void RenderShell7(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(19, 21, 28, 255));

    static std::vector<BTab> tabs;   // açık "sayfalar"
    static int cur = 0;
    if (tabs.empty()) {
        BTab t{ UID_TAB_DISASM, inst ? inst->viewAddr : 0, "Sokum" };
        tabs.push_back(t);
    }

    // üst şerit + sekme bandı
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 40), IM_COL32(28, 32, 42, 255));
    dl->AddText(ImVec2(10, 10), IM_COL32(240, 244, 250, 255), "MVP:// tarayici");
    uides::CloseButton(s.x, 20);
    float tbY = 40;
    dl->AddRectFilled(ImVec2(0, tbY), ImVec2(s.x, tbY + 30), IM_COL32(34, 38, 50, 255));

    // sekme başlıkları
    float tx = 8;
    for (size_t i = 0; i < tabs.size(); i++) {
        char t[128];
        snprintf(t, sizeof t, "%s  %s", tabs[i].tab == UID_TAB_DISASM ? "D" :
            tabs[i].tab == UID_TAB_HEX ? "H" : tabs[i].tab == UID_TAB_IMPORTS ? "I" :
            tabs[i].tab == UID_TAB_SECTIONS ? "S" : "T", tabs[i].title);
        ImVec2 tsz = ImGui::CalcTextSize(t);
        float w = tsz.x + 34;
        bool sel = (cur == (int)i);
        dl->AddRectFilled(ImVec2(tx, tbY + 3), ImVec2(tx + w, tbY + 30), sel ? IM_COL32(19, 21, 28, 255) : IM_COL32(44, 49, 62, 255), 5.0f, ImDrawFlags_RoundCornersTop);
        dl->AddText(ImVec2(tx + 8, tbY + 8), sel ? IM_COL32(235, 240, 248, 255) : IM_COL32(160, 168, 182, 255), t);
        // kapatma X
        ImVec2 x1(tx + w - 16, tbY + 10), x2(tx + w - 6, tbY + 20);
        dl->AddLine(ImVec2(x1.x, x1.y), ImVec2(x2.x, x2.y), IM_COL32(180, 188, 200, 200), 1.5f);
        dl->AddLine(ImVec2(x1.x, x2.y), ImVec2(x2.x, x1.y), IM_COL32(180, 188, 200, 200), 1.5f);
        if (ImGui::IsMouseHoveringRect(ImVec2(tx, tbY), ImVec2(tx + w - 22, tbY + 30)) && ImGui::IsMouseClicked(0)) cur = (int)i;
        if (ImGui::IsMouseHoveringRect(ImVec2(tx + w - 22, tbY), ImVec2(tx + w, tbY + 30)) && ImGui::IsMouseClicked(0)) {
            if (tabs.size() > 1) { tabs.erase(tabs.begin() + i); if (cur >= (int)tabs.size()) cur = (int)tabs.size() - 1; }
            else { tabs.clear(); cur = 0; }
            break;   // indeksler kaydi — bu karede sekme seridi yeter
        }
        tx += w + 2;
    }
    // yeni sekme +
    dl->AddRectFilled(ImVec2(tx + 4, tbY + 8), ImVec2(tx + 22, tbY + 26), IM_COL32(52, 58, 74, 255), 4);
    dl->AddText(ImVec2(tx + 10, tbY + 10), IM_COL32(180, 188, 200, 255), "+");
    if (ImGui::IsMouseHoveringRect(ImVec2(tx + 4, tbY + 8), ImVec2(tx + 22, tbY + 26)) && ImGui::IsMouseClicked(0)) {
        BTab t{ UID_TAB_IMPORTS, 0, "Imports" };
        tabs.push_back(t); cur = (int)tabs.size() - 1;
    }

    // omnibox + geri/ileri
    ImGui::SetNextWindowPos(ImVec2(0, tbY + 30));
    ImGui::SetNextWindowSize(ImVec2(s.x, 36));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(28, 32, 42, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(20, 23, 30, 255));
    ImGui::Begin("#om7", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor(2);
    if (ImGui::Button("<")) MVP_NavBack(inst);
    ImGui::SameLine();
    if (ImGui::Button(">")) MVP_NavForward(inst);
    ImGui::SameLine();
    static char ab[48] = "";
    if (inst && !ab[0]) snprintf(ab, sizeof ab, "0x%llX", (unsigned long long)inst->viewAddr);
    ImGui::PushFont(MVP_MonoFont());
    ImGui::SetNextItemWidth(s.x - 330);
    if (ImGui::InputText("##ab7", ab, sizeof ab, ImGuiInputTextFlags_EnterReturnsTrue)) {
        u64 a = strtoull(ab, nullptr, 16);
        if (inst && a) MVP_Goto(a, inst);
    }
    ImGui::PopFont();
    ImGui::SameLine();
    inst = uides::InstanceCombo(inst, 130);
    ImGui::End();

    // yer imleri şeridi
    float bmY = tbY + 66;
    dl->AddRectFilled(ImVec2(0, bmY), ImVec2(s.x, bmY + 24), IM_COL32(24, 27, 36, 255));
    dl->AddText(ImVec2(10, bmY + 4), IM_COL32(160, 168, 182, 255), "YER IMleri:");
    struct BM { const char* t; int tab; };
    BM bms[] = { {"Sokum", UID_TAB_DISASM}, {"Hex", UID_TAB_HEX}, {"Imports", UID_TAB_IMPORTS},
                 {"Bolumler", UID_TAB_SECTIONS}, {"Dizgeler", UID_TAB_STRINGS} };
    float bx = 80;
    for (auto& bm : bms) {
        ImVec2 tsz = ImGui::CalcTextSize(bm.t);
        dl->AddRectFilled(ImVec2(bx, bmY + 3), ImVec2(bx + tsz.x + 16, bmY + 21), IM_COL32(36, 41, 53, 255), 3);
        dl->AddText(ImVec2(bx + 8, bmY + 4), IM_COL32(190, 196, 208, 255), bm.t);
        if (ImGui::IsMouseHoveringRect(ImVec2(bx, bmY + 3), ImVec2(bx + tsz.x + 16, bmY + 21)) && ImGui::IsMouseClicked(0)) {
            BTab t{ bm.tab, 0, "" };
            snprintf(t.title, sizeof t.title, "%s", bm.t);
            tabs.push_back(t); cur = (int)tabs.size() - 1;
        }
        bx += tsz.x + 22;
    }

    // sayfa içeriği
    if (!tabs.empty() && cur >= 0 && cur < (int)tabs.size())
        uides::View("#pg7", tabs[cur].tab, inst, ImVec2(0, bmY + 24), ImVec2(s.x, s.y - bmY - 48),
            IM_COL32(19, 21, 28, 255));
    dl->AddRectFilled(ImVec2(0, s.y - 24), ImVec2(s.x, s.y), IM_COL32(28, 32, 42, 255));
    uides::InstSummary(inst, ImVec2(10, s.y - 19), s.x - 300, IM_COL32(150, 158, 172, 255));
    dl->AddText(ImVec2(s.x - 300, s.y - 19), IM_COL32(110, 118, 132, 255), "D7 Sekme Tarayici  |  F9 tasarim");
}

// ---------------------------------------------------------------- D8
// İstif Çalışma Alanları: dikey iş güverte + katlanır yatay seritler + sabit denetçi.
void RenderShell8(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(16, 18, 24, 255));

    // dikey sol güverte
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(64, s.y), IM_COL32(22, 25, 33, 255));
    struct WS { const char* t; };
    static int ws = 0;
    WS wsl[] = { "SOKUM", "VERI", "ICE", "SUREC" };
    for (int i = 0; i < 4; i++) {
        ImVec2 a(4, 50 + i * 70), b(60, 50 + i * 70 + 62);
        bool sel = (ws == i);
        dl->AddRectFilled(a, b, sel ? IM_COL32(40, 48, 64, 255) : IM_COL32(27, 31, 40, 255), 8);
        if (sel) dl->AddRectFilled(ImVec2(a.x, a.y + 6), ImVec2(a.x + 3, b.y - 6), IM_COL32(110, 160, 230, 255));
        ImVec2 tsz = ImGui::CalcTextSize(wsl[i].t);
        dl->AddText(ImVec2(a.x + (56 - tsz.x) * 0.5f, a.y + 12), sel ? IM_COL32(200, 216, 240, 255) : IM_COL32(130, 138, 152, 255), wsl[i].t);
        if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) ws = i;
    }
    dl->AddText(ImVec2(12, 12), IM_COL32(120, 130, 146, 255), "ISTIF");
    uides::CloseButton(28, 34);

    // üst başlık + adres çubuğu
    dl->AddRectFilled(ImVec2(64, 0), ImVec2(s.x, 34), IM_COL32(22, 25, 33, 255));
    dl->AddText(ImVec2(76, 8), IM_COL32(235, 240, 248, 255), "MVP Istif Calisma Alanlari");
    uides::AddrBar(inst, ImVec2(320, 2), ImVec2(s.x - 320 - 200, 30), IM_COL32(22, 25, 33, 255),
        IM_COL32(70, 96, 140, 255), "#ab8");
    ImGui::SetNextWindowPos(ImVec2(s.x - 195, 2));
    ImGui::SetNextWindowSize(ImVec2(185, 30));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(22, 25, 33, 0));
    ImGui::Begin("#i8", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleColor();
    inst = uides::InstanceCombo(inst, 180);
    ImGui::End();

    // sağ sabit denetçi sütunu
    float insp = 240, left = 64, top = 38, bot = s.y - 24;
    ImGui::SetNextWindowPos(ImVec2(s.x - insp, top));
    ImGui::SetNextWindowSize(ImVec2(insp, bot - top));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(22, 25, 33, 255));
    ImGui::Begin("#insp8", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::TextUnformatted("DENETCI (sabit)");
    ImGui::Separator();
    if (inst && inst->loaded) {
        ImGui::Text("0x%llX", (unsigned long long)inst->viewAddr);
        ImGui::Separator();
        if (ImGui::Selectable("Giris noktasi")) MVP_Goto(inst->mem.base + inst->pe.ep, inst);
        for (auto& sec : inst->pe.secs) {
            ImGui::PushID((int)(sec.va & 0xFFFFFF));
            if (ImGui::Selectable(sec.name)) MVP_Goto(inst->mem.base + sec.va, inst);
            ImGui::PopID();
        }
    }
    ImGui::End();

    // katlanır seritler (alan başına)
    struct Strip { const char* t; int tab; float hFrac; };
    static bool col8[6] = { false, false, false, false, false, false };
    Strip st[4];
    int nst = 0;
    if (ws == 0) { st[nst++] = { "SOKUM", UID_TAB_DISASM, 0.66f }; st[nst++] = { "BELLEK", UID_TAB_HEX, 0.34f }; }
    else if (ws == 1) { st[nst++] = { "BELLEK", UID_TAB_HEX, 0.55f }; st[nst++] = { "DIZGELER", UID_TAB_STRINGS, 0.45f }; }
    else if (ws == 2) { st[nst++] = { "IMPORTS", UID_TAB_IMPORTS, 0.5f }; st[nst++] = { "BOLUMLER", UID_TAB_SECTIONS, 0.5f }; }
    else { st[nst++] = { "IMPORTS", UID_TAB_IMPORTS, 1.0f }; }

    float y = top, avail = bot - top;
    for (int i = 0; i < nst; i++) {
        bool open = !col8[i];
        float hh = open ? avail * st[i].hFrac - 4 : 30;
        // serit başlığı
        dl->AddRectFilled(ImVec2(left, y), ImVec2(s.x - insp, y + 26), IM_COL32(30, 34, 45, 255), 4.0f, ImDrawFlags_RoundCornersTop);
        dl->AddText(ImVec2(left + 10, y + 6), IM_COL32(200, 210, 224, 255), st[i].t);
        dl->AddText(ImVec2(s.x - insp - 60, y + 6), IM_COL32(120, 130, 146, 255), open ? "[-] katla" : "[+] ac");
        if (ImGui::IsMouseHoveringRect(ImVec2(left, y), ImVec2(s.x - insp, y + 26)) && ImGui::IsMouseClicked(0)) col8[i] = !col8[i];
        if (open) uides::View("#st8", st[i].tab, inst, ImVec2(left, y + 26), ImVec2(s.x - insp - left, hh - 26));
        y += hh + 4;
    }
    dl->AddRectFilled(ImVec2(0, s.y - 24), ImVec2(s.x, s.y), IM_COL32(22, 25, 33, 255));
    uides::InstSummary(inst, ImVec2(74, s.y - 19), s.x - 320, IM_COL32(150, 158, 172, 255));
    dl->AddText(ImVec2(s.x - 290, s.y - 19), IM_COL32(110, 118, 132, 255), "D8 Istif  |  F9 tasarim");
}

// ---------------------------------------------------------------- D9
// Kart Atölyesi: sürüklenebilir kart pencereleri + alt komut iskelesi.
void RenderShell9(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(15, 17, 23, 255));
    // tahta dokusu (nokta ızgara)
    for (float x = 12; x < s.x; x += 28)
        for (float y = 12; y < s.y - 70; y += 28)
            dl->AddCircleFilled(ImVec2(x, y), 1.4f, IM_COL32(38, 44, 56, 200), 6);

    // kart pencereleri: gerçek ImGui pencereleri (sürükle + kenardan boyutla)
    struct Card { const char* id; const char* t; int tab; ImVec2 pos; ImVec2 size; };
    static Card cards[] = {
        { "#c9a", "KART Sokum",  UID_TAB_DISASM,   { 70, 40 },  { 0.52f, 0.56f } },
        { "#c9b", "KART Bellek", UID_TAB_HEX,      { 0.55f, 0.42f }, { 0.43f, 0.34f } },
        { "#c9c", "KART Imports",UID_TAB_IMPORTS,  { 70, 0.62f }, { 0.30f, 0.34f } },
        { "#c9d", "KART Bolum",  UID_TAB_SECTIONS, { 0.33f, 0.66f }, { 0.30f, 0.30f } },
        { "#c9e", "KART Dizgeler", UID_TAB_STRINGS, { 0.66f, 0.66f }, { 0.30f, 0.30f } },
    };
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(24, 28, 37, 255));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, IM_COL32(64, 86, 128, 255));
    ImGui::PushStyleColor(ImGuiCol_TitleBg, IM_COL32(38, 43, 56, 255));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    for (auto& c : cards) {
        ImVec2 pos(c.pos.x < 1 ? s.x * c.pos.x : c.pos.x, c.pos.y < 1 ? s.y * c.pos.y : c.pos.y);
        ImVec2 sz(c.size.x < 1 ? s.x * c.size.x : c.size.x, c.size.y < 1 ? s.y * c.size.y : c.size.y);
        ImGui::SetNextWindowPos(pos, ImGuiCond_Once);
        ImGui::SetNextWindowSize(sz, ImGuiCond_Once);
        if (ImGui::Begin(c.id, nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings)) {
            if (inst && inst->loaded) MVP_RenderTab(c.tab, inst);
            else ImGui::TextDisabled("Ornek yok");
        }
        ImGui::End();
    }
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);

    // alt komut iskelesi (büyük dokunma hedefleri)
    float dkY = s.y - 64;
    dl->AddRectFilled(ImVec2(0, dkY), ImVec2(s.x, s.y), IM_COL32(20, 23, 31, 255));
    struct DK { const char* t; void (*fn)(); };
    DK dks[] = { { "AC", MVP_DoOpen }, { "SUREC", MVP_DoAttach }, { "TASARIM", nullptr } };
    float dx = 16;
    for (auto& d : dks) {
        ImVec2 a(dx, dkY + 8), b(dx + 130, s.y - 8);
        dl->AddRectFilled(a, b, IM_COL32(40, 46, 60, 255), 8);
        dl->AddRect(a, b, IM_COL32(60, 68, 86, 255), 8);
        ImVec2 tsz = ImGui::CalcTextSize(d.t);
        dl->AddText(ImVec2(a.x + (130 - tsz.x) * 0.5f, a.y + (48 - tsz.y) * 0.5f), IM_COL32(228, 234, 242, 255), d.t);
        if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) {
            if (d.fn) d.fn();
            else uides::OpenDesignMenu();
        }
        dx += 138;
    }
    uides::InstSummary(inst, ImVec2(dx + 8, dkY + 24), 420, IM_COL32(150, 158, 172, 255));
    uides::CloseButton(s.x - 20, dkY + 32);
    dl->AddText(ImVec2(s.x - 260, dkY + 24), IM_COL32(110, 118, 132, 255), "D9 Kart Atolyesi | F9 tasarim");
}

// ---------------------------------------------------------------- D10
// Analist Izgarası: yoğun veri terminali — formül çubuğu + sıkı hücre ızgarası.
void RenderShell10(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImU32 navy = IM_COL32(10, 14, 22, 255), panel = IM_COL32(14, 18, 27, 255),
        grid = IM_COL32(40, 48, 64, 255), amber = IM_COL32(212, 160, 60, 255),
        txt = IM_COL32(190, 200, 214, 255), grn = IM_COL32(120, 200, 140, 255);
    dl->AddRectFilled(ImVec2(0, 0), s, navy);
    ImFont* mono = MVP_MonoFont();
    float ms = MVP_MonoSize();

    // komut şeridi (küçük yoğun düğmeler)
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 24), panel);
    const char* cmds[] = { "AC", "EKR", "KAY", "GR", "IR", "YEN", "TSRM", "F9" };
    void (*fns[])(void) = { MVP_DoOpen, MVP_DoAttach, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };
    float cx = 6;
    for (int i = 0; i < 8; i++) {
        ImVec2 tsz = ImGui::CalcTextSize(cmds[i]);
        dl->AddRectFilled(ImVec2(cx, 3), ImVec2(cx + tsz.x + 10, 21), IM_COL32(26, 32, 44, 255), 2);
        dl->AddText(ImVec2(cx + 5, 5), i < 2 ? amber : txt, cmds[i]);
        if (ImGui::IsMouseHoveringRect(ImVec2(cx, 3), ImVec2(cx + tsz.x + 10, 21)) && ImGui::IsMouseClicked(0)) {
            if (fns[i]) fns[i]();
            else if (i == 3) MVP_NavBack(inst);
            else if (i == 4) MVP_NavForward(inst);
            else if (i == 6 || i == 7) uides::OpenDesignMenu();
        }
        cx += tsz.x + 16;
        if (i == 1 || i == 4) { dl->AddLine(ImVec2(cx - 5, 4), ImVec2(cx - 5, 20), grid); cx += 6; }
    }
    uides::CloseButton(s.x, 12);

    // formül çubuğu (adres + etiket)
    ImGui::SetNextWindowPos(ImVec2(0, 24));
    ImGui::SetNextWindowSize(ImVec2(s.x, 30));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, panel);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(8, 11, 17, 255));
    ImGui::Begin("#fx10", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor(2);
    static char fx[40] = "";
    if (inst && !fx[0]) snprintf(fx, sizeof fx, "%llX", (unsigned long long)inst->viewAddr);
    ImGui::PushFont(mono);
    ImGui::SetNextItemWidth(200);
    if (ImGui::InputText("##fx", fx, sizeof fx, ImGuiInputTextFlags_EnterReturnsTrue)) {
        u64 a = strtoull(fx, nullptr, 16);
        if (inst && a) MVP_Goto(a, inst);
    }
    ImGui::PopFont();
    ImGui::SameLine();
    if (inst) {
        char lbl[160];
        std::string sym = inst->syms.Resolve(inst->viewAddr);
        snprintf(lbl, sizeof lbl, "  %s  %s  0x%llX  %s", inst->name.c_str(),
            inst->type == InstanceType::Process ? "PRC" : "FIL", (unsigned long long)inst->viewAddr,
            sym.c_str());
        ImGui::TextUnformatted(lbl);
    }
    ImGui::SameLine();
    inst = uides::InstanceCombo(inst, 150);
    ImGui::End();

    // yoğun ızgara: sol iki mini tablo + orta sökücü + sağ hex
    float top = 54, bot = s.y - 22;
    float lw = s.x * 0.22f, rw = s.x * 0.30f, mw = s.x - lw - rw - 8;

    // sol üst: bolum özet tablosu (elle çizilen hücreler)
    float rowH = 18;
    dl->AddRectFilled(ImVec2(0, top), ImVec2(lw, top + 18), IM_COL32(24, 30, 42, 255));
    dl->AddText(ImVec2(6, top + 3), amber, "BOLUM        VA        BOY");
    float yy = top + 18;
    if (inst && inst->loaded) {
        for (auto& sec : inst->pe.secs) {
            char ln[80];
            snprintf(ln, sizeof ln, "%-9s %08X  %06X", sec.name, sec.va, sec.vSz);
            dl->AddText(mono, ms, ImVec2(6, yy + 2), txt, ln);
            if (ImGui::IsMouseHoveringRect(ImVec2(0, yy), ImVec2(lw, yy + rowH)) && ImGui::IsMouseClicked(0))
                MVP_Goto(inst->mem.base + sec.va, inst);
            yy += rowH;
            if (yy > top + 300) break;
        }
    }
    dl->AddLine(ImVec2(0, yy + 2), ImVec2(lw, yy + 2), grid);
    // sol alt: import özeti
    yy += 8;
    dl->AddText(ImVec2(6, yy), amber, "IMPORT DLL");
    yy += rowH;
    if (inst && inst->loaded) {
        for (auto& d : inst->pe.imps) {
            char ln[80];
            snprintf(ln, sizeof ln, "%-22s %3zu", d.name.c_str(), d.funcs.size());
            dl->AddText(mono, ms, ImVec2(6, yy + 2), txt, ln);
            yy += rowH;
            if (yy > bot - 20) break;
        }
    }
    uides::View("#v10m", UID_TAB_DISASM, inst, ImVec2(lw + 4, top), ImVec2(mw, bot - top), panel);

    // sağ: hex + alt durum
    uides::View("#v10r", UID_TAB_HEX, inst, ImVec2(lw + mw + 8, top), ImVec2(rw, (bot - top) * 0.6f), panel);
    ImGui::SetNextWindowPos(ImVec2(lw + mw + 8, top + (bot - top) * 0.6f + 4));
    ImGui::SetNextWindowSize(ImVec2(rw, (bot - top) * 0.4f - 4));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, panel);
    ImGui::Begin("#st10", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::PushFont(mono);
    ImGui::TextColored(ImVec4(0.83f, 0.63f, 0.24f, 1), "DURUM");
    ImGui::PopFont();
    if (inst && inst->loaded) {
        ImGui::Text("GORUNUM  %llX", (unsigned long long)inst->viewAddr);
        ImGui::Text("TABAN    %llX", (unsigned long long)inst->mem.base);
        ImGui::Text("BOLUM    %u", (unsigned)inst->pe.numSec);
        ImGui::Text("IMPORT   %zu dll", inst->pe.imps.size());
        ImGui::Text("REFS     %s", inst->refsBuilt ? "HAZIR" : "YOK (Ctrl+Shift+R)");
    }
    else ImGui::TextDisabled("ornek yok");
    ImGui::End();

    dl->AddRectFilled(ImVec2(0, s.y - 22), ImVec2(s.x, s.y), panel);
    dl->AddText(ImVec2(6, s.y - 18), grn, "D10 ANALIST IZGARASI");
    dl->AddText(ImVec2(s.x - 200, s.y - 18), IM_COL32(110, 118, 132, 255), "F9 tasarim  |  formül: adres gir");
}
