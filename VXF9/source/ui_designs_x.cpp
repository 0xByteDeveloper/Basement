// ui_designs_x.cpp — v10 (x8): X-KURALLARI motoru (YeniNesil serisi).
// x1: sol ray — D8'in boyut/hissi (64px, secme cubugu) + D3'un ikon uslubi:
//     ustte harf ikonu, ALTINDA kisa aciklama ("D" + "Disasm").
// x2: genislet/daralt — yazi oku ("->") YERINE cizgiyle cizilmis estetik
//     ciron (chevron) iceren yuvarlak dugme; rayin SOL kenarinda, solda.
// x3: calisma alani — mantikli ALAN DAGILIMI on ayarlari (ikili ust-alt,
//     ikili yan-yana, uc sutun, L kose, 2x2 dortlu, fokus+alt serit).

#include "ui_design_internal.h"
#include <cstdio>

using namespace uides;

// ---------------------------------------------------------------- x2: ciron dugme
// Yuvarlak dugme + icinde iki cizgiyle cizilmis ciron (metin oku degil).
// pointsRight=true ise ">" gorunumu (ac), degilse "<" (daralt).
bool XChevron(ImVec2 c, float r, bool pointsRight, ImU32 bg, ImU32 border, ImU32 arrow) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImGuiIO& io = ImGui::GetIO();
    bool hov = ImGui::IsMouseHoveringRect(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r));
    dl->AddCircleFilled(c, r, hov ? border : bg, 20);
    dl->AddCircle(c, r, border, 20, 1.8f);
    // ciron: iki cizgi — kalin ve yumusak
    float w = r * 0.42f, h = r * 0.5f;
    float dir = pointsRight ? 1.0f : -1.0f;
    ImVec2 p1(c.x - dir * w * 0.5f, c.y - h * 0.5f);
    ImVec2 p2(c.x + dir * w * 0.5f, c.y);
    ImVec2 p3(c.x - dir * w * 0.5f, c.y + h * 0.5f);
    dl->PathLineTo(p1); dl->PathLineTo(p2); dl->PathLineTo(p3);
    dl->PathStroke(arrow, 0, 3.4f);
    // ikinci ince ciron (derinlik hissi)
    ImVec2 q1(p1.x - dir * 4, p1.y), q2(p2.x - dir * 4, p2.y), q3(p3.x - dir * 4, p3.y);
    dl->PathLineTo(q1); dl->PathLineTo(q2); dl->PathLineTo(q3);
    dl->PathStroke(border, 0, 1.4f);
    return hov && ImGui::IsMouseClicked(0);
}

// ---------------------------------------------------------------- x1: sol ray
// D8 boyutu (64px genislik, 56px dugmeler, sol secme cubugu) + D3 uslubu
// (ustte tek harf ikon, altinda kisa ad). 5 gorunum + x2 daraltma.
// collapsed=true: 26px ince serit (noktalar + ac dugmesi).
// Donus: secili gorunum indeksi (0..4). collapsed referansla degisir.
int XLeftRail(InstanceInfo* inst, const XTheme& th, int sel, bool& collapsed,
              float topY, float botY) {
    (void)inst;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 s = ImGui::GetIO().DisplaySize;
    const int tabs[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    const char* ic[5] = { "D", "H", "I", "S", "T" };
    if (collapsed) {
        // ince serit: arka plan + 5 nokta + AC dugmesi (yuvarda, sola yakin)
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(26, s.y), th.railBg, 0.0f);
        dl->AddLine(ImVec2(26, 0), ImVec2(26, s.y), th.border, 1.0f);
        for (int i = 0; i < 5; i++) {
            ImVec2 a(8, topY + 12 + i * 22), b(18, topY + 22 + i * 22);
            dl->AddRectFilled(a, b, (i == sel) ? th.accent : th.railSel, 3.0f);
            if (ImGui::IsMouseHoveringRect(ImVec2(6, topY + 10 + i * 22), ImVec2(20, topY + 24 + i * 22))
                && ImGui::IsMouseClicked(0)) sel = i;
        }
        // AC (saga bakan ciron) — seridin ust kisminda
        if (XChevron(ImVec2(13, topY - 26 > 14 ? topY - 26 : 46), 11, true,
            th.railBg, th.border, th.accent2))
            collapsed = false;
        return sel;
    }
    // acik ray: D8 olculeri
    float railW = 64;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(railW, s.y), th.railBg, 0.0f);
    dl->AddLine(ImVec2(railW, 0), ImVec2(railW, s.y), th.border, 1.0f);
    for (int i = 0; i < 5; i++) {
        ImVec2 a(4, topY + 6 + i * 68), b(railW - 4, topY + 6 + i * 68 + 62);
        bool on = (i == sel);
        dl->AddRectFilled(a, b, on ? th.railSel : th.railItem, 8.0f);
        if (on) dl->AddRectFilled(ImVec2(a.x, a.y + 8), ImVec2(a.x + 3, b.y - 8), th.accent);
        // D3 uslubu: ikon ustte, altinda kisa ad
        dl->AddText(ImVec2(a.x + 20, a.y + 8), on ? th.accent2 : th.dim, ic[i]);
        const char* cap = TabName(tabs[i]);
        ImVec2 cs = ImGui::CalcTextSize(cap);
        dl->AddText(ImVec2(a.x + (56 - cs.x) * 0.5f, a.y + 34), on ? th.text : th.dim, cap);
        if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) sel = i;
    }
    // x2: DARALT (sola bakan ciron) — rayin sag kenarinda, altta
    if (XChevron(ImVec2(railW - 1, botY - 30), 11, false, th.railBg, th.border, th.accent2))
        collapsed = true;
    return sel;
}

// ---------------------------------------------------------------- x3: alan modlari
// 6 dagilim — D2'nin "mantiksiz" modlari yerine ALAN DAGILIMI on ayarlari.
// Adlari yerlesimi anlatir; her mod panelleri farkli dizer.
void XModeBar(ImVec2 pos, float w, int& mode, const XTheme& th, const char* label) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const char* mn[6] = { "UST-ALT 2", "YAN-YANA 2", "UC SUTUN", "L KOSE", "2x2 DORTLU", "FOKUS" };
    dl->AddText(ImVec2(pos.x + 4, pos.y + 5), th.dim, label);
    float x = pos.x + 78;
    for (int i = 0; i < 6; i++) {
        ImVec2 ts = ImGui::CalcTextSize(mn[i]);
        ImVec2 a(x, pos.y + 2), b(x + ts.x + 16, pos.y + 24);
        bool on = (i == mode);
        dl->AddRectFilled(a, b, on ? th.accent : th.railItem, 5.0f);
        dl->AddRect(a, b, on ? th.accent2 : th.border, 5.0f, 0, 1.2f);
        dl->AddText(ImVec2(a.x + 8, a.y + (22 - ts.y) * 0.5f), on ? th.text : th.dim, mn[i]);
        if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) mode = i;
        x = b.x + 6;
        if (x > pos.x + w - 120 && i < 5) break;   // sigmayan modlari cizme
    }
}

// ---------------------------------------------------------------- x3: calisma alani
// mode: 0 ust-alt 2, 1 yan-yana 2, 2 uc sutun, 3 L kose, 4 2x2, 5 fokus.
// primaryTab: raydan secilen ana gorunum (buyuk alan). Kalan alanlar
// diger gorunumlerle (hex/import/bolum/dizge) doldurulur.
void XWorkspace(InstanceInfo* inst, ImVec2 pos, ImVec2 size, int mode, int primaryTab,
                const XTheme& th, const char* idp) {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const int all[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    // dolgu sirasi: primary olmayanlar (hex, import, bolum, dizge onceligi)
    int fill[4]; int nf = 0;
    const int pref[4] = { UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    for (int i = 0; i < 4; i++) if (pref[i] != all[primaryTab]) fill[nf++] = pref[i];
    // slot cizen mini yardimci
    auto Slot = [&](const char* sid, int tab, ImVec2 a, ImVec2 sz, bool primary) {
        if (sz.x < 40 || sz.y < 30) return;
        ImVec2 b(a.x + sz.x, a.y + sz.y);
        dl->AddRectFilled(a, b, th.panel, 6.0f);
        dl->AddRect(a, b, primary ? th.accent2 : th.border, 6.0f, 0, primary ? 2.2f : 1.4f);
        dl->AddText(ImVec2(a.x + 8, a.y + 6), primary ? th.accent2 : th.dim, TabName(tab));
        if (primary) dl->AddText(ImVec2(b.x - 44, a.y + 6), th.accent, "AKTIF");
        View(sid, tab, inst, ImVec2(a.x + 5, a.y + 24), ImVec2(sz.x - 10, sz.y - 30), th.panel, 5.0f);
    };
    float W = size.x, H = size.y, g = 6;
    char id[16];
    if (mode == 0) {
        snprintf(id, sizeof id, "%sp", idp);
        Slot(id, all[primaryTab], pos, ImVec2(W, H * 0.62f - g), true);
        snprintf(id, sizeof id, "%sf1", idp);
        Slot(id, fill[0], ImVec2(pos.x, pos.y + H * 0.62f), ImVec2(W, H * 0.38f - g), false);
    }
    else if (mode == 1) {
        snprintf(id, sizeof id, "%sp", idp);
        Slot(id, all[primaryTab], pos, ImVec2(W * 0.63f - g, H), true);
        snprintf(id, sizeof id, "%sf1", idp);
        Slot(id, fill[0], ImVec2(pos.x + W * 0.63f, pos.y), ImVec2(W * 0.37f - g, H), false);
    }
    else if (mode == 2) {
        float c = W / 3.0f;
        snprintf(id, sizeof id, "%sf1", idp);
        Slot(id, fill[0], pos, ImVec2(c - g, H), false);
        snprintf(id, sizeof id, "%sp", idp);
        Slot(id, all[primaryTab], ImVec2(pos.x + c, pos.y), ImVec2(c - g, H), true);
        snprintf(id, sizeof id, "%sf2", idp);
        Slot(id, fill[1 % nf], ImVec2(pos.x + 2 * c, pos.y), ImVec2(c - g, H), false);
    }
    else if (mode == 3) {
        snprintf(id, sizeof id, "%sp", idp);
        Slot(id, all[primaryTab], pos, ImVec2(W * 0.62f - g, H), true);
        snprintf(id, sizeof id, "%sf1", idp);
        Slot(id, fill[0], ImVec2(pos.x + W * 0.62f, pos.y), ImVec2(W * 0.38f - g, H * 0.55f - g), false);
        snprintf(id, sizeof id, "%sf2", idp);
        Slot(id, fill[1 % nf], ImVec2(pos.x + W * 0.62f, pos.y + H * 0.55f), ImVec2(W * 0.38f - g, H * 0.45f - g), false);
    }
    else if (mode == 4) {
        float cw2 = (W - g) / 2, ch2 = (H - g) / 2;
        snprintf(id, sizeof id, "%sp", idp);
        Slot(id, all[primaryTab], pos, ImVec2(cw2, ch2), true);
        snprintf(id, sizeof id, "%sf1", idp);
        Slot(id, fill[0], ImVec2(pos.x + cw2 + g, pos.y), ImVec2(cw2, ch2), false);
        snprintf(id, sizeof id, "%sf2", idp);
        Slot(id, fill[1 % nf], ImVec2(pos.x, pos.y + ch2 + g), ImVec2(cw2, ch2), false);
        snprintf(id, sizeof id, "%sf3", idp);
        Slot(id, fill[2 % nf], ImVec2(pos.x + cw2 + g, pos.y + ch2 + g), ImVec2(cw2, ch2), false);
    }
    else {
        snprintf(id, sizeof id, "%sp", idp);
        Slot(id, all[primaryTab], pos, ImVec2(W, H * 0.70f - g), true);
        snprintf(id, sizeof id, "%sf1", idp);
        Slot(id, UID_TAB_STRINGS == all[primaryTab] ? fill[0] : UID_TAB_STRINGS,
            ImVec2(pos.x, pos.y + H * 0.70f), ImVec2(W, H * 0.30f - g), false);
    }
}

// ---------------------------------------------------------------- ray genisligi yardimcisi
// Acik ray 64px, daraltilmis serit 26px — yerlesim hesabi icin.
float XRailWidth(bool collapsed) { return collapsed ? 26.0f : 64.0f; }
