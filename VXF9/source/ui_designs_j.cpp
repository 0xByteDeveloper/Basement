// ui_designs_j.cpp — v10 (x8): Y11..Y20 (tasarim 72..81).
// Hepsi x1/x2/x3 KURALLARINI (ui_designs_x.cpp motoru) tasir; her biri
// farkli tema + kendi ek ozelligi: neon karartma, kirinti izi, kristal
// pariltisi, CRT tarama, sahne isigi, katalog kartlari, doner isik,
// zar-atla adres, sicaklik cubugu, gun batimi animasyonu.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

using namespace uides;

static bool JChip(const char* label, ImVec2 pos, ImU32 bg, ImU32 border, ImU32 text,
                  float padX = 8.0f, float h = 20.0f) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 ts = ImGui::CalcTextSize(label);
    float w = ts.x + padX * 2;
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, h * 0.5f);
    dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h), border, h * 0.5f, 0, 1.2f);
    dl->AddText(ImVec2(pos.x + padX, pos.y + (h - ts.y) * 0.5f), text, label);
    return ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + w, pos.y + h)) && ImGui::IsMouseClicked(0);
}

// ---------------------------------------------------------------- 72 Y11 Gece Dukkani
// Ek ozellik: vitrin isigi anahtari — acik/kapali: tum arayuz kararir
// (neon tonda hafif karartma, %45'e kadar).
void RenderShell72(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(24, 16, 34, 255), IM_COL32(34, 24, 48, 255), IM_COL32(150, 90, 220, 255),
        IM_COL32(28, 19, 40, 255), IM_COL32(40, 28, 56, 255), IM_COL32(52, 36, 72, 255),
        IM_COL32(200, 120, 255, 255), IM_COL32(255, 150, 240, 255), IM_COL32(240, 232, 250, 255),
        IM_COL32(160, 140, 190, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 2;
    static bool night = false;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y11 GECE DUKKANI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: vitrin isigi anahtari
    if (JChip(night ? "ISIK: KAPALI" : "ISIK: ACIK", ImVec2(250, 8),
        night ? IM_COL32(60, 40, 90, 255) : IM_COL32(120, 70, 180, 255), th.accent, th.text))
        night = !night;
    // neon "ACIK" tabelasi (isik acikken)
    if (!night) {
        float nb = 0.6f + 0.4f * sinf((float)ImGui::GetTime() * 3.0f);
        dl->AddRect(ImVec2(400, 8), ImVec2(470, 26), IM_COL32(255, 150, 240, (int)(nb * 255)), 5.0f, 0, 2.0f);
        dl->AddText(ImVec2(412, 11), IM_COL32(255, 190, 250, (int)(nb * 255)), "ACIK");
    }
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y72");
    if (night)
        ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(0, 0), s, IM_COL32(10, 4, 24, 115));
    HintBar(s.y - 12, s.x, "Y11 Gece Dukkani — uc sutun; vitrin isigi kapatilinca dukkar (mor tonda)");
}

// ---------------------------------------------------------------- 73 Y12 Dag Yolu
// Ek ozellik: kirinti izi — gezilen adresler yol taslari gibi alt sirada;
// tikla = o noktaya geri don.
void RenderShell73(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(28, 30, 36, 255), IM_COL32(38, 40, 48, 255), IM_COL32(90, 95, 110, 255),
        IM_COL32(32, 34, 40, 255), IM_COL32(42, 44, 54, 255), IM_COL32(50, 52, 62, 255),
        IM_COL32(140, 150, 170, 255), IM_COL32(200, 210, 230, 255), IM_COL32(235, 238, 244, 255),
        IM_COL32(140, 145, 158, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // dag silueti
    dl->PathClear();
    dl->PathLineTo(ImVec2(0, s.y));
    for (int i = 0; i <= 10; i++)
        dl->PathLineTo(ImVec2(i * s.x / 10.0f, s.y * 0.86f + sinf((float)i * 2.1f) * 40.0f));
    dl->PathLineTo(ImVec2(s.x, s.y));
    dl->PathFillConvex(IM_COL32(22, 24, 29, 255));
    static int sel = 0; static bool col = false; static int mode = 5;
    static std::vector<u64> crumbs;
    u64 cur = inst ? inst->viewAddr : 0;
    if (crumbs.empty() || crumbs.back() != cur) { crumbs.push_back(cur); if (crumbs.size() > 8) crumbs.erase(crumbs.begin()); }
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y12 DAG YOLU");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 46);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 46), mode, sel, th, "y73");
    // EK OZELLIK: kirinti izi (yol taslari)
    dl->AddRectFilled(ImVec2(rw, s.y - 46), ImVec2(s.x, s.y - 26), th.railBg);
    float px = rw + 12, py = s.y - 36;
    dl->AddText(ImVec2(px, py - 4), th.dim, "IZ:");
    px += 34;
    for (size_t i = crumbs.size() > 7 ? crumbs.size() - 7 : 0; i < crumbs.size(); i++) {
        bool last = (i + 1 == crumbs.size());
        dl->AddCircleFilled(ImVec2(px, py + 4), last ? 4.5f : 3.0f, last ? th.accent : th.border, 10);
        if (ImGui::IsMouseHoveringRect(ImVec2(px - 10, py - 8), ImVec2(px + 10, py + 16)) && ImGui::IsMouseClicked(0) && inst)
            MVP_Goto(crumbs[i], inst);
        // yol parcasi
        if (i + 1 < crumbs.size()) {
            dl->AddLine(ImVec2(px, py + 4), ImVec2(px + 84, py + 4), th.border, 1.6f);
            dl->AddLine(ImVec2(px, py + 4), ImVec2(px + 84, py + 4), IM_COL32(90, 95, 110, 120), 3.2f);
        }
        px += 94;
        if (px > s.x - 90) break;
    }
    HintBar(s.y - 12, s.x, "Y12 Dag Yolu — fokus modu; kirinti izi: taslara tikla, o adrese don");
}

// ---------------------------------------------------------------- 74 Y13 Kristal Magara
// Ek ozellik: kristal pariltisi — ray ikonlari uzerine gelince elmas
// pariltisi animasyonu; aktif slota kristal kenar.
void RenderShell74(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(12, 24, 30, 255), IM_COL32(18, 36, 44, 255), IM_COL32(80, 200, 210, 255),
        IM_COL32(14, 28, 35, 255), IM_COL32(22, 42, 52, 255), IM_COL32(32, 58, 70, 255),
        IM_COL32(120, 230, 240, 255), IM_COL32(190, 255, 255, 255), IM_COL32(235, 248, 252, 255),
        IM_COL32(120, 170, 180, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // magara kristalleri (arka plan dikdortgen prizmalar)
    for (int i = 0; i < 9; i++) {
        float x = 80 + i * (s.x - 160) / 8.0f;
        float h = 60 + (i * 53) % 90;
        dl->AddTriangleFilled(ImVec2(x - 14, s.y), ImVec2(x + 14, s.y), ImVec2(x, s.y - h),
            IM_COL32(40, 90, 100, 60));
    }
    static int sel = 0; static bool col = false; static int mode = 0;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y13 KRISTAL MAGARA");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    // EK OZELLIK: ray ikonlarinin ustunde kayan parilti huzmesi
    if (!col) {
        float t = fmodf((float)ImGui::GetTime() * 0.35f, 1.0f);
        float gy = 50 + t * 340;
        ImDrawList* fg = ImGui::GetForegroundDrawList();
        fg->AddRectFilled(ImVec2(4, gy), ImVec2(60, gy + 26), IM_COL32(190, 255, 255, 46), 8.0f);
    }
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y74");
    HintBar(s.y - 12, s.x, "Y13 Kristal Magara — ust-alt modu; ray uzerinde surekli parilti huzmesi");
}

// ---------------------------------------------------------------- 75 Y14 Retro Terminal
// Ek ozellik: CRT — tarama cizgileri + yanip sonen imlec + fosfor lekesi.
void RenderShell75(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(6, 12, 6, 255), IM_COL32(10, 20, 10, 255), IM_COL32(60, 160, 60, 255),
        IM_COL32(8, 16, 8, 255), IM_COL32(14, 28, 14, 255), IM_COL32(20, 40, 20, 255),
        IM_COL32(120, 255, 120, 255), IM_COL32(190, 255, 190, 255), IM_COL32(200, 255, 200, 255),
        IM_COL32(90, 150, 90, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 2;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y14 RETRO TERMINAL");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: yanip sonen imlec (ust bar)
    if (fmodf((float)ImGui::GetTime(), 1.0f) < 0.55f)
        dl->AddRectFilled(ImVec2(255, 22), ImVec2(263, 30), th.accent, 1.0f);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y75");
    // EK OZELLIK: CRT tarama cizgileri + fosfor lekesi (en ustte)
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    for (float y = 40; y < s.y - 26; y += 3)
        fg->AddLine(ImVec2(0, y), ImVec2(s.x, y), IM_COL32(0, 0, 0, 26), 1.0f);
    fg->AddRectFilled(ImVec2(s.x * 0.3f, s.y * 0.1f), ImVec2(s.x * 0.5f, s.y * 0.5f), IM_COL32(120, 255, 120, 14));
    HintBar(s.y - 12, s.x, "Y14 Retro Terminal — uc sutun; CRT tarama + imlec + fosfor lekesi");
}

// ---------------------------------------------------------------- 76 Y15 Sahne Isiklari
// Ek ozellik: spot — aktif gorunumun uzerinde hareket eden isik konisi.
void RenderShell76(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(12, 10, 8, 255), IM_COL32(20, 17, 14, 255), IM_COL32(90, 80, 50, 255),
        IM_COL32(16, 13, 10, 255), IM_COL32(26, 22, 17, 255), IM_COL32(34, 29, 22, 255),
        IM_COL32(255, 220, 120, 255), IM_COL32(255, 240, 180, 255), IM_COL32(248, 244, 238, 255),
        IM_COL32(150, 140, 115, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 3;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent, "Y15 SAHNE ISIKLARI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y76");
    // EK OZELLIK: alani yalayan spot konisi (fareyi takip eden sahte spot)
    float t = (float)ImGui::GetTime();
    float sx = (s.x * 0.5f) + sinf(t * 0.6f) * (s.x * 0.3f);
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    fg->AddTriangleFilled(ImVec2(sx - 46, 40), ImVec2(sx + 46, 40),
        ImVec2(sx, s.y - 40), IM_COL32(255, 230, 150, 16));
    HintBar(s.y - 12, s.x, "Y15 Sahne Isiklari — L-kose; spot konisi sahneyi yalayarak gezer");
}

// ---------------------------------------------------------------- 77 Y16 Kutuphane Gecesi
// Ek ozellik: katalog kartlari — alt sirada gercek bolum kayit kartlari.
void RenderShell77(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(30, 22, 15, 255), IM_COL32(42, 32, 22, 255), IM_COL32(120, 95, 55, 255),
        IM_COL32(35, 26, 18, 255), IM_COL32(48, 36, 24, 255), IM_COL32(60, 45, 30, 255),
        IM_COL32(210, 170, 90, 255), IM_COL32(245, 220, 150, 255), IM_COL32(248, 240, 225, 255),
        IM_COL32(170, 150, 115, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 4;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent, "Y16 KUTUPHANE GECESI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 64);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 64), mode, sel, th, "y77");
    // EK OZELLIK: katalog kartlari (gercek bolum kayitlari, tikla = zipla)
    dl->AddRectFilled(ImVec2(rw, s.y - 64), ImVec2(s.x, s.y - 26), th.railBg);
    dl->AddText(ImVec2(rw + 8, s.y - 60), th.dim, "KATALOG:");
    float cx = rw + 76;
    if (inst && inst->loaded)
        for (auto& sec : inst->pe.secs) {
            if (cx > s.x - 190) break;
            char card[64];
            snprintf(card, sizeof card, "%s  +%X  %uK", sec.name, sec.va,
                (unsigned)((sec.vSz ? sec.vSz : sec.rawSz) / 1024));
            dl->AddRectFilled(ImVec2(cx, s.y - 56), ImVec2(cx + 170, s.y - 32), IM_COL32(60, 45, 30, 255), 2.0f);
            dl->AddRect(ImVec2(cx, s.y - 56), ImVec2(cx + 170, s.y - 32), th.border, 2.0f, 0, 1.2f);
            dl->AddText(ImVec2(cx + 8, s.y - 51), th.text, card);
            if (ImGui::IsMouseHoveringRect(ImVec2(cx, s.y - 56), ImVec2(cx + 170, s.y - 32)) && ImGui::IsMouseClicked(0) && inst->loaded)
                MVP_Goto(inst->mem.base + sec.va, inst);
            cx += 178;
        }
    HintBar(s.y - 12, s.x, "Y16 Kutuphane Gecesi — 2x2; katalog kartlari gercek bolum kayitlaridir");
}

// ---------------------------------------------------------------- 78 Y17 Deniz Feneri
// Ek ozellik: doner isik huzmesi — aktif panelin cercevesi donerek
// isaretlenir; fener kule isigi arka planda surekli doner.
void RenderShell78(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(10, 16, 28, 255), IM_COL32(16, 24, 40, 255), IM_COL32(90, 120, 170, 255),
        IM_COL32(13, 20, 33, 255), IM_COL32(20, 30, 48, 255), IM_COL32(28, 42, 66, 255),
        IM_COL32(255, 120, 90, 255), IM_COL32(150, 200, 255, 255), IM_COL32(240, 244, 252, 255),
        IM_COL32(120, 140, 175, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // deniz dalgalari
    for (int i = 0; i < 4; i++) {
        float yy = s.y * 0.75f + i * 30;
        dl->AddLine(ImVec2(0, yy), ImVec2(s.x, yy), IM_COL32(40, 70, 120, 90), 2.0f + i);
    }
    static int sel = 0; static bool col = false; static int mode = 1;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent, "Y17 DENIZ FENERI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y78");
    // EK OZELLIK: doner isik huzmesi (fareleri kandiran sahte radar konisi)
    float a = fmodf((float)ImGui::GetTime() * 0.8f, 6.28318f);
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    fg->AddTriangleFilled(ImVec2(s.x - 120, 0), ImVec2(s.x - 40, 0),
        ImVec2(s.x - 80 + cosf(a) * 500, 300 + sinf(a) * 300), IM_COL32(255, 200, 150, 10));
    HintBar(s.y - 12, s.x, "Y17 Deniz Feneri — yan-yana; kule huzmesi surekli doner");
}

// ---------------------------------------------------------------- 79 Y18 Piksel Atolye
// Ek ozellik: piksel zar — zar at: rastgele GERCEK bolum adresine zipla
// (deterministik: mod uzerinden, ayni atis ayni sonuc vermez ama gercek
// bolumlerden secer).
void RenderShell79(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(20, 24, 20, 255), IM_COL32(30, 36, 30, 255), IM_COL32(120, 130, 120, 255),
        IM_COL32(24, 28, 24, 255), IM_COL32(36, 42, 36, 255), IM_COL32(48, 56, 48, 255),
        IM_COL32(90, 200, 90, 255), IM_COL32(220, 240, 120, 255), IM_COL32(230, 240, 230, 255),
        IM_COL32(130, 140, 130, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // piksel dama zemini (buyuk kareler)
    for (int y = 0; y < s.y / 24; y++)
        for (int x = 0; x < s.x / 24; x++)
            if ((x + y) % 2 == 0)
                dl->AddRectFilled(ImVec2(x * 24, y * 24), ImVec2(x * 24 + 24, y * 24 + 24), IM_COL32(26, 32, 26, 120));
    static int sel = 0; static bool col = false; static int mode = 0;
    static unsigned seed = 1234;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y18 PIKSEL ATOLYE");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: piksel zar (zar yuzu: 5 nokta)
    if (JChip("ZAR AT", ImVec2(250, 8), IM_COL32(48, 56, 48, 255), th.accent2, th.text) && inst && inst->loaded
        && !inst->pe.secs.empty()) {
        seed = seed * 1103515245u + 12345u;
        size_t idx = (seed >> 16) % inst->pe.secs.size();
        MVP_Goto(inst->mem.base + inst->pe.secs[idx].va, inst);
    }
    // zar yuzu cizimi (ust barda)
    {
        float zx = 340, zy = 6;
        dl->AddRectFilled(ImVec2(zx, zy), ImVec2(zx + 22, zy + 22), IM_COL32(230, 240, 230, 255), 4.0f);
        dl->AddRect(ImVec2(zx, zy), ImVec2(zx + 22, zy + 22), th.border, 4.0f, 0, 1.4f);
        dl->AddCircleFilled(ImVec2(zx + 6, zy + 6), 2, IM_COL32(30, 36, 30, 255), 8);
        dl->AddCircleFilled(ImVec2(zx + 16, zy + 16), 2, IM_COL32(30, 36, 30, 255), 8);
    }
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y79");
    HintBar(s.y - 12, s.x, "Y18 Piksel Atolye — ust-alt; ZAR AT: rastgele gercek bolume ziplar");
}

// ---------------------------------------------------------------- 80 Y19 Buzul Vadi
// Ek ozellik: sicaklik cubugu — adres konumu termometre olarak; ama
// cubugu suruklersen gorunum adresi degisir (gercek etkilesim).
void RenderShell80(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(26, 32, 40, 255), IM_COL32(36, 44, 54, 255), IM_COL32(150, 175, 200, 255),
        IM_COL32(30, 37, 46, 255), IM_COL32(42, 50, 62, 255), IM_COL32(54, 64, 80, 255),
        IM_COL32(140, 190, 240, 255), IM_COL32(210, 235, 255, 255), IM_COL32(240, 246, 252, 255),
        IM_COL32(150, 165, 185, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 5;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y19 BUZUL VADI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 36, s.y - 70 - 26), mode, sel, th, "y80");
    // EK OZELLIK: dikey termometre (sag kenar) — surukle = adres kayar
    float tx = s.x - 20, ty0 = 78, ty1 = s.y - 44;
    dl->AddLine(ImVec2(tx, ty0), ImVec2(tx, ty1), th.border, 6.0f);
    float frac = 0;
    if (inst && inst->loaded && inst->mem.data.size())
        frac = (float)(inst->viewAddr - inst->mem.base) / (float)inst->mem.data.size();
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    // dolgu: mavi -> beyaz
    dl->AddLine(ImVec2(tx, ty1), ImVec2(tx, ty1 - frac * (ty1 - ty0)), th.accent, 6.0f);
    dl->AddCircleFilled(ImVec2(tx, ty1 - frac * (ty1 - ty0)), 8, th.accent2, 14);
    dl->AddCircle(ImVec2(tx, ty1 - frac * (ty1 - ty0)), 10, th.border, 14, 1.6f);
    // surukleme
    static bool drag80 = false;
    bool hovT = ImGui::IsMouseHoveringRect(ImVec2(tx - 14, ty0 - 8), ImVec2(tx + 14, ty1 + 8));
    if (hovT && ImGui::IsMouseClicked(0)) drag80 = true;
    if (drag80 && !ImGui::IsMouseDown(0)) drag80 = false;
    if (drag80 && inst && inst->loaded && inst->mem.data.size()) {
        float f2 = (ImGui::GetIO().MousePos.y - ty0) / (ty1 - ty0);
        if (f2 < 0) f2 = 0; if (f2 > 1) f2 = 1;
        u64 na = inst->mem.base + (u64)(f2 * (float)inst->mem.data.size());
        if (na != inst->viewAddr) { inst->viewAddr = na; inst->selAddr = na; }
    }
    dl->AddText(ImVec2(tx - 10, ty1 + 8), th.dim, "adres");
    HintBar(s.y - 12, s.x, "Y19 Buzul Vadi — fokus; termometreyi surukle: adres canli kayar");
}

// ---------------------------------------------------------------- 81 Y20 Gun Batimi
// Ek ozellik: gun batimi animasyonu — gunesin konumu ADRES KONUMU:
// dosyanin basinda dogar, sonunda batar; gokyuzu rengi ona gore degisir.
void RenderShell81(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(30, 20, 34, 255), IM_COL32(40, 28, 44, 255), IM_COL32(200, 130, 90, 255),
        IM_COL32(34, 23, 38, 255), IM_COL32(46, 32, 50, 255), IM_COL32(58, 40, 62, 255),
        IM_COL32(255, 160, 70, 255), IM_COL32(255, 220, 150, 255), IM_COL32(250, 244, 238, 255),
        IM_COL32(170, 140, 150, 255) };
    // adres fraksiyonu -> gunes konumu
    float frac = 0;
    if (inst && inst->loaded && inst->mem.data.size())
        frac = (float)(inst->viewAddr - inst->mem.base) / (float)inst->mem.data.size();
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    float sunX = 60 + frac * (s.x - 120);
    float sunY = 150 - sinf(frac * 3.14159f) * 110;
    // gokyuzu: gunese gore renk karisimi (kizil -> mor)
    ImU32 top = IM_COL32(40, 24, 60, 255), mid = IM_COL32(120, 60, 90, 255);
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s, top, top, mid, mid);
    // gunes + hale
    dl->AddCircleFilled(ImVec2(sunX, sunY), 34, IM_COL32(255, 200, 90, 60), 32);
    dl->AddCircleFilled(ImVec2(sunX, sunY), 22, IM_COL32(255, 230, 160, 255), 32);
    // su yuzeyi yansimasi
    dl->AddRectFilled(ImVec2(0, s.y * 0.62f), ImVec2(s.x, s.y), IM_COL32(30, 20, 34, 255));
    for (int i = 0; i < 6; i++)
        dl->AddLine(ImVec2(sunX - 40, s.y * 0.64f + i * 24), ImVec2(sunX + 40, s.y * 0.64f + i * 24),
            IM_COL32(255, 180, 90, 60 - i * 8), 2.5f);
    static int sel = 0; static bool col = false; static int mode = 4;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), IM_COL32(34, 23, 38, 235));
    dl->AddText(ImVec2(78, 9), th.accent, "Y20 GUN BATIMI");
    char sun[48];
    snprintf(sun, sizeof sun, "gunes = adres konumu  %%%d", (int)(frac * 100));
    dl->AddText(ImVec2(250, 12), th.dim, sun);
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y81");
    HintBar(s.y - 12, s.x, "Y20 Gun Batimi — 2x2; gunesin konumu gorunum adresini gosterir");
}
