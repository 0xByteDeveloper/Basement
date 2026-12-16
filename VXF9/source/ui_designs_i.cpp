// ui_designs_i.cpp — v10 (x8): KlasikX + Y1..Y10 (tasarim 61..71).
// HER kabukta x1/x2/x3 KURALLARI ayni motorla (ui_designs_x.cpp):
//   x1 sol ray (D8 boyutu + D3 "ikon + altinda ad" uslubu)
//   x2 solda cizgi-cironlu yuvarlak genislet/daralt
//   x3 mantikli ALAN DAGILIMI modlari (6 cesit yerlesim)
// Her tasarim ayrica KENDI ek ozelligini ve temasini tasir.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

using namespace uides;

// yerel cip (hafif)
static bool IChip(const char* label, ImVec2 pos, ImU32 bg, ImU32 border, ImU32 text,
                  float padX = 8.0f, float h = 20.0f) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 ts = ImGui::CalcTextSize(label);
    float w = ts.x + padX * 2;
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, h * 0.5f);
    dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h), border, h * 0.5f, 0, 1.2f);
    dl->AddText(ImVec2(pos.x + padX, pos.y + (h - ts.y) * 0.5f), text, label);
    return ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + w, pos.y + h)) && ImGui::IsMouseClicked(0);
}

// ---------------------------------------------------------------- 61 KlasikX
// Klasik yerlesimin ruhu (baslik + adres cubugu + durum) + X-KURALLARI.
void RenderShell61(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(24, 26, 33, 255), IM_COL32(30, 33, 41, 255), IM_COL32(70, 76, 90, 255),
        IM_COL32(26, 28, 36, 255), IM_COL32(33, 36, 45, 255), IM_COL32(41, 46, 58, 255),
        IM_COL32(96, 130, 190, 255), IM_COL32(150, 180, 235, 255), IM_COL32(230, 235, 243, 255),
        IM_COL32(130, 138, 152, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel61 = 0; static bool col61 = false; static int mode61 = 0;
    // klasik baslik seridi
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 34), th.railBg);
    dl->AddText(ImVec2(78, 9), IM_COL32(235, 240, 248, 255), "MVPimguiForm — KlasikX");
    dl->AddText(ImVec2(280, 12), IM_COL32(120, 130, 146, 255), "x1 sol ray + x2 daralt + x3 alan modlari");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 17);
    // klasik adres cubugu
    AddrBar(inst, ImVec2(64, 2), ImVec2(s.x - 64 - 480, 30), th.railBg, th.accent, "#ax61");
    // X-KURALLARI
    sel61 = XLeftRail(inst, th, sel61, col61, 44, s.y - 26);
    float rw = XRailWidth(col61);
    XModeBar(ImVec2(rw + 8, 40), s.x - rw - 24, mode61, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 68), ImVec2(s.x - rw - 16, s.y - 68 - 26), mode61, sel61, th, "k61");
    // klasik durum cubugu
    dl->AddRectFilled(ImVec2(0, s.y - 26), ImVec2(s.x, s.y), th.railBg);
    InstSummary(inst, ImVec2(rw + 6, s.y - 20), s.x - 340, IM_COL32(150, 158, 172, 255));
    dl->AddText(ImVec2(s.x - 250, s.y - 20), IM_COL32(110, 118, 132, 255), "KlasikX  |  F9 tasarim");
}

// ---------------------------------------------------------------- 62 Y1 Fener Istasyonu
// Ek ozellik: ust barda EP + GERCEK bolum ziplama cipleri.
void RenderShell62(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(18, 22, 34, 255), IM_COL32(26, 31, 46, 255), IM_COL32(80, 92, 120, 255),
        IM_COL32(21, 25, 38, 255), IM_COL32(30, 35, 52, 255), IM_COL32(40, 48, 70, 255),
        IM_COL32(255, 190, 80, 255), IM_COL32(255, 215, 130, 255), IM_COL32(235, 238, 245, 255),
        IM_COL32(140, 150, 175, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // fener isigi (ust sag)
    dl->AddCircleFilled(ImVec2(s.x - 90, 0), 130, IM_COL32(255, 190, 80, 22), 32);
    static int sel = 0; static bool col = false; static int mode = 3;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y1 FENER ISTASYONU");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: hizli ziplama cipleri (EP + gercek bolumler)
    float cx = 260;
    if (IChip("EP'YE GIT", ImVec2(cx, 8), IM_COL32(120, 70, 20, 255), th.accent, th.text) && inst && inst->loaded)
        MVP_Goto(inst->mem.base + inst->pe.ep, inst);
    cx += 96;
    if (inst && inst->loaded)
        for (size_t i = 0; i < inst->pe.secs.size() && i < 4; i++) {
            auto& sec = inst->pe.secs[i];
            if (IChip(sec.name, ImVec2(cx, 8), IM_COL32(40, 48, 70, 255), th.border, th.dim) && inst->loaded)
                MVP_Goto(inst->mem.base + sec.va, inst);
            cx += ImGui::CalcTextSize(sec.name).x + 26;
        }
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y62");
    HintBar(s.y - 12, s.x, "Y1 Fener Istasyonu — x1 ray + x2 ciron + x3 L-kose; ust cipler gercek bolumlere atlar");
}

// ---------------------------------------------------------------- 63 Y2 Buz Kesen
// Ek ozellik: adres cipi uzerine gel — buz karti (bolum + EP deltasi).
void RenderShell63(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(16, 24, 32, 255), IM_COL32(22, 34, 46, 255), IM_COL32(90, 160, 200, 255),
        IM_COL32(19, 28, 38, 255), IM_COL32(27, 40, 54, 255), IM_COL32(37, 55, 75, 255),
        IM_COL32(140, 220, 255, 255), IM_COL32(190, 240, 255, 255), IM_COL32(235, 246, 252, 255),
        IM_COL32(140, 175, 200, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 3;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y2 BUZ KESEN");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: adres cipi + hover buz karti
    char ad[24];
    snprintf(ad, sizeof ad, "0x%llX", inst ? (unsigned long long)inst->viewAddr : 0ULL);
    ImVec2 ac(240, 7);
    bool hovAd = ImGui::IsMouseHoveringRect(ac, ImVec2(ac.x + 110, ac.y + 22));
    dl->AddRectFilled(ac, ImVec2(ac.x + 110, ac.y + 22), hovAd ? th.railSel : th.railItem, 6.0f);
    dl->AddRect(ac, ImVec2(ac.x + 110, ac.y + 22), th.border, 6.0f, 0, 1.2f);
    dl->AddText(ImVec2(ac.x + 10, ac.y + 4), th.accent2, ad);
    if (hovAd && inst && inst->loaded) {
        char sec[16] = "-"; long long dep = 0;
        for (auto& sc : inst->pe.secs)
            if (inst->viewAddr >= inst->mem.base + sc.va && inst->viewAddr < inst->mem.base + sc.va + (sc.vSz ? sc.vSz : sc.rawSz)) {
                snprintf(sec, sizeof sec, "%s", sc.name); break;
            }
        dep = (long long)(inst->viewAddr - (inst->mem.base + inst->pe.ep));
        char l1[64], l2[64];
        snprintf(l1, sizeof l1, "bolum: %s", sec);
        snprintf(l2, sizeof l2, "EP'den %+" "lld bayt", dep);
        ImVec2 k(ac.x, ac.y + 28);
        dl->AddRectFilled(k, ImVec2(k.x + 180, k.y + 58), IM_COL32(22, 34, 46, 250), 6.0f);
        dl->AddRect(k, ImVec2(k.x + 180, k.y + 58), th.accent, 6.0f, 0, 1.4f);
        dl->AddText(ImVec2(k.x + 10, k.y + 6), th.accent2, l1);
        dl->AddText(ImVec2(k.x + 10, k.y + 26), th.dim, l2);
        dl->AddText(ImVec2(k.x + 10, k.y + 42), th.dim, "cipe tikla degil, uzerine gel");
    }
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y63");
    HintBar(s.y - 12, s.x, "Y2 Buz Kesen — adres cipinin uzerine gel: buz karti acilir");
}

// ---------------------------------------------------------------- 64 Y3 Kitap Rafi
// Ek ozellik: yer imi gecmisi — ziyaret edilen adresler cip olarak,
// tikla = geri atla (gercek history).
void RenderShell64(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(40, 32, 22, 255), IM_COL32(52, 42, 30, 255), IM_COL32(120, 96, 60, 255),
        IM_COL32(46, 36, 25, 255), IM_COL32(60, 48, 34, 255), IM_COL32(74, 58, 40, 255),
        IM_COL32(170, 110, 40, 255), IM_COL32(230, 180, 100, 255), IM_COL32(245, 238, 224, 255),
        IM_COL32(180, 158, 122, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // kitap ciltleri (arka plan raflari)
    for (int i = 0; i < 30; i++) {
        float x = fmodf((float)(i * 419), s.x);
        dl->AddRectFilled(ImVec2(x, fmodf((float)(i * 733), s.y)), ImVec2(x + 14, s.y), IM_COL32(50, 40, 28, 120), 2.0f);
    }
    static int sel = 0; static bool col = false; static int mode = 2;
    static std::vector<u64> hist;
    u64 cur = inst ? inst->viewAddr : 0;
    if (hist.empty() || hist.back() != cur) { hist.push_back(cur); if (hist.size() > 7) hist.erase(hist.begin()); }
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y3 KITAP RAFI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 70);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 46), mode, sel, th, "y64");
    // EK OZELLIK: yer imi seridi (alt)
    dl->AddRectFilled(ImVec2(rw, s.y - 46), ImVec2(s.x, s.y - 26), th.railBg);
    dl->AddText(ImVec2(rw + 8, s.y - 42), th.dim, "YER IMI:");
    float bx = rw + 80;
    for (size_t i = hist.size() > 6 ? hist.size() - 6 : 0; i < hist.size(); i++) {
        char hc[16];
        snprintf(hc, sizeof hc, "0x%llX", (unsigned long long)hist[i]);
        if (IChip(hc, ImVec2(bx, s.y - 42), IM_COL32(74, 58, 40, 255), th.border, th.text, 6, 18) && inst)
            MVP_Goto(hist[i], inst);
        bx += 84;
        if (bx > s.x - 90) break;
    }
    HintBar(s.y - 12, s.x, "Y3 Kitap Rafi — uc sutun modu; yer imleri ziyaret gecmisinden (tikla: atla)");
}

// ---------------------------------------------------------------- 65 Y4 Neon Kavsak
// Ek ozellik: adres adimlayici cipleri (-0x100 -0x10 +0x10 +0x100).
void RenderShell65(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(10, 10, 16, 255), IM_COL32(16, 16, 26, 255), IM_COL32(200, 60, 220, 255),
        IM_COL32(13, 13, 21, 255), IM_COL32(20, 20, 32, 255), IM_COL32(28, 28, 44, 255),
        IM_COL32(60, 230, 220, 255), IM_COL32(255, 90, 240, 255), IM_COL32(240, 240, 255, 255),
        IM_COL32(140, 130, 170, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // neon izgara zemin
    for (float x = 0; x < s.x; x += 64) dl->AddLine(ImVec2(x, 0), ImVec2(x, s.y), IM_COL32(40, 30, 60, 120), 1.0f);
    for (float y = 0; y < s.y; y += 64) dl->AddLine(ImVec2(0, y), ImVec2(s.x, y), IM_COL32(40, 30, 60, 120), 1.0f);
    static int sel = 0; static bool col = false; static int mode = 1;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y4 NEON KAVSAK");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: adimlayici
    float sx = 250;
    const char* stp[] = { "-0x100", "-0x10", "+0x10", "+0x100" };
    const long long sv[] = { -0x100, -0x10, 0x10, 0x100 };
    for (int i = 0; i < 4; i++) {
        if (IChip(stp[i], ImVec2(sx, 8), IM_COL32(28, 28, 44, 255), th.accent, th.accent2) && inst && inst->loaded)
            MVP_Goto((u64)((long long)inst->viewAddr + sv[i]), inst);
        sx += 78;
    }
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y65");
    HintBar(s.y - 12, s.x, "Y4 Neon Kavsak — yan-yana modu; adim cipleri adresi gercek kaydirir");
}

// ---------------------------------------------------------------- 66 Y5 Orman Gozcu
// Ek ozellik: KAYIT rozeti + tarayici cizgisi (canli gozetim hissi).
void RenderShell66(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(10, 20, 14, 255), IM_COL32(16, 30, 20, 255), IM_COL32(60, 120, 70, 255),
        IM_COL32(12, 24, 16, 255), IM_COL32(20, 38, 25, 255), IM_COL32(30, 52, 36, 255),
        IM_COL32(120, 230, 130, 255), IM_COL32(180, 255, 190, 255), IM_COL32(235, 245, 238, 255),
        IM_COL32(120, 160, 130, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 4;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y5 ORMAN GOZCUSU");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: KAYIT + tarama cizgisi
    float blink = fmodf((float)ImGui::GetTime(), 1.0f) < 0.5f ? 255 : 90;
    dl->AddCircleFilled(ImVec2(260, 18), 5, IM_COL32(220, 60, 50, (int)blink), 10);
    dl->AddText(ImVec2(272, 10), IM_COL32(220, 120, 110, 255), "KAYIT");
    float scanY = fmodf((float)ImGui::GetTime() * 34.0f, s.y);
    dl->AddLine(ImVec2(64, scanY), ImVec2(s.x, scanY), IM_COL32(120, 230, 130, 24), 2.0f);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y66");
    HintBar(s.y - 12, s.x, "Y5 Orman Gozcu — 2x2 dortlu mod; canli KAYIT/tarama gozetim hissi");
}

// ---------------------------------------------------------------- 67 Y6 Murekkep
// Ek ozellik: bolum seridi — gercek bolum cipleri (tikla = zipla).
void RenderShell67(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(246, 243, 236, 255), IM_COL32(252, 250, 246, 255), IM_COL32(60, 70, 100, 255),
        IM_COL32(240, 236, 227, 255), IM_COL32(234, 230, 220, 255), IM_COL32(226, 220, 206, 255),
        IM_COL32(40, 60, 120, 255), IM_COL32(70, 90, 160, 255), IM_COL32(40, 42, 50, 255),
        IM_COL32(130, 132, 145, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // murekkep lekesi (sol alt)
    dl->AddCircleFilled(ImVec2(120, s.y - 100), 40, IM_COL32(40, 60, 120, 18), 24);
    static int sel = 0; static bool col = false; static int mode = 0;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y6 MUREKKEP");
    dl->AddText(ImVec2(220, 12), th.dim, "kagit uzerinde mavi murekkep");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 52);
    float rw = XRailWidth(col);
    // EK OZELLIK: bolum seridi (2. cubuk)
    dl->AddRectFilled(ImVec2(rw, 40), ImVec2(s.x, 64), th.railBg);
    float bx = rw + 10;
    if (inst && inst->loaded)
        for (auto& sec : inst->pe.secs) {
            if (bx > s.x - 110) break;
            char cb[48];
            snprintf(cb, sizeof cb, "%s +%X", sec.name, sec.va);
            if (IChip(cb, ImVec2(bx, 44), IM_COL32(226, 220, 206, 255), th.border, th.text, 7, 19) && inst->loaded)
                MVP_Goto(inst->mem.base + sec.va, inst);
            bx += ImGui::CalcTextSize(cb).x + 26;
        }
    XModeBar(ImVec2(rw + 8, 68), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 96), ImVec2(s.x - rw - 16, s.y - 96 - 26), mode, sel, th, "y67");
    HintBar(s.y - 12, s.x, "Y6 Murekkep — ust-alt modu; bolum seridi gercek bolumlere atlar");
}

// ---------------------------------------------------------------- 68 Y7 Kum Saati
// Ek ozellik: buyuk haneli adres panosu (canli guncellenir).
void RenderShell68(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(36, 30, 22, 255), IM_COL32(48, 40, 28, 255), IM_COL32(140, 120, 70, 255),
        IM_COL32(42, 35, 25, 255), IM_COL32(55, 46, 32, 255), IM_COL32(66, 55, 38, 255),
        IM_COL32(230, 200, 110, 255), IM_COL32(255, 230, 160, 255), IM_COL32(245, 240, 228, 255),
        IM_COL32(175, 160, 125, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 0;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y7 KUM SAATI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: buyuk haneli adres (ust bar saginda)
    char hex[20];
    snprintf(hex, sizeof hex, "%016llX", inst ? (unsigned long long)inst->viewAddr : 0ULL);
    float dx = s.x - 470, dw = 20;
    for (int i = 8; i < 16; i++) {
        char one[2] = { hex[i], 0 };
        dl->AddRectFilled(ImVec2(dx, 7), ImVec2(dx + dw, 29), IM_COL32(28, 24, 18, 255), 3.0f);
        dl->AddRect(ImVec2(dx, 7), ImVec2(dx + dw, 29), th.border, 3.0f, 0, 1.2f);
        dl->AddText(ImVec2(dx + 6, 11), th.accent2, one);
        dx += dw + 3;
    }
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y68");
    HintBar(s.y - 12, s.x, "Y7 Kum Saati — ust-alt modu; buyuk haneli adres canli akar");
}

// ---------------------------------------------------------------- 69 Y8 Ucak Kokpiti
// Ek ozellik: gosterge sirasi — FPS, adres konumu ve mod kadrani.
void RenderShell69(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(16, 15, 12, 255), IM_COL32(24, 22, 18, 255), IM_COL32(90, 70, 30, 255),
        IM_COL32(20, 18, 14, 255), IM_COL32(28, 26, 20, 255), IM_COL32(36, 33, 24, 255),
        IM_COL32(255, 170, 40, 255), IM_COL32(255, 210, 120, 255), IM_COL32(250, 240, 220, 255),
        IM_COL32(160, 135, 90, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    static int sel = 0; static bool col = false; static int mode = 3;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent2, "Y8 UCAK KOKPITI");
    inst = InstanceComboPos(inst, 560, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: kokpit gostergeleri
    // 1) FPS ibresi
    ImVec2 g1(300, 18);
    dl->AddCircleFilled(g1, 15, IM_COL32(28, 26, 20, 255), 20);
    dl->AddCircle(g1, 15, th.border, 20, 1.6f);
    float fps = ImGui::GetIO().Framerate;
    float fa = 3.14159f - (fps > 120 ? 1.0f : fps / 120.0f) * 3.14159f;
    dl->AddLine(g1, ImVec2(g1.x + cosf(fa) * 11, g1.y - sinf(fa) * 11), th.accent, 2.0f);
    dl->AddText(ImVec2(g1.x - 10, g1.y + 16), th.dim, "FPS");
    // 2) adres konumu bar dolgusu
    float frac = 0;
    if (inst && inst->loaded && inst->mem.data.size())
        frac = (float)(inst->viewAddr - inst->mem.base) / (float)inst->mem.data.size();
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    dl->AddRectFilled(ImVec2(340, 14), ImVec2(470, 22), IM_COL32(28, 26, 20, 255), 3.0f);
    dl->AddRectFilled(ImVec2(340, 14), ImVec2(340 + 130 * frac, 22), th.accent, 3.0f);
    dl->AddRect(ImVec2(340, 14), ImVec2(470, 22), th.border, 3.0f, 0, 1.2f);
    dl->AddText(ImVec2(480, 13), th.dim, "adres konumu");
    // 3) mod kadran harfi
    dl->AddText(ImVec2(600, 9), th.accent, "L-KOSE / 6 MOD");
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y69");
    HintBar(s.y - 12, s.x, "Y8 Ucak Kokpiti — L-kose modu; FPS/adres/gosterge kadranlari");
}

// ---------------------------------------------------------------- 70 Y9 Bulut Katmani
// Ek ozellik: yumusak parlama — aktif panel cercevesi nefes alir,
// arka planda suruklenen bulutlar.
void RenderShell70(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(232, 238, 246, 255), IM_COL32(250, 252, 255, 255), IM_COL32(170, 185, 205, 255),
        IM_COL32(238, 243, 249, 255), IM_COL32(244, 247, 251, 255), IM_COL32(220, 228, 240, 255),
        IM_COL32(90, 130, 200, 255), IM_COL32(120, 160, 225, 255), IM_COL32(50, 55, 70, 255),
        IM_COL32(140, 150, 170, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // suruklenen bulutlar
    for (int i = 0; i < 6; i++) {
        float x = fmodf((float)(i * 317) + (float)ImGui::GetTime() * (8.0f + i * 2.0f), s.x + 240) - 120;
        float y = 60 + i * 52;
        dl->AddCircleFilled(ImVec2(x, y), 30 - i * 2, IM_COL32(255, 255, 255, 90), 16);
        dl->AddCircleFilled(ImVec2(x + 26, y + 6), 22 - i, IM_COL32(255, 255, 255, 70), 14);
    }
    static int sel = 0; static bool col = false; static int mode = 1;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent, "Y9 BULUT KATMANI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    // EK OZELLIK: aktif alanin nefes alan parlama cercevesi
    float pulse = 0.5f + 0.5f * sinf((float)ImGui::GetTime() * 2.0f);
    int glow = (int)(120 + pulse * 120);
    ImVec2 wa(rw + 8, 70);
    dl->AddRect(ImVec2(wa.x - 3, wa.y - 3), ImVec2(wa.x + s.x - rw - 16 + 3, wa.y + s.y - 96 + 3),
        IM_COL32(90, 130, 200, glow), 8.0f, 0, 2.6f);
    XWorkspace(inst, wa, ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y70");
    HintBar(s.y - 12, s.x, "Y9 Bulut Katmani — yan-yana modu; aktif alan nefes alir, bulutlar surekli akar");
}

// ---------------------------------------------------------------- 71 Y10 Fabrika Zili
// Ek ozellik: ALARM cipi — EP'ye atlar ve kirmizi alarm parsiltisi.
void RenderShell71(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    XTheme th = { IM_COL32(20, 20, 20, 255), IM_COL32(30, 30, 30, 255), IM_COL32(200, 170, 40, 255),
        IM_COL32(25, 25, 25, 255), IM_COL32(34, 34, 34, 255), IM_COL32(44, 44, 44, 255),
        IM_COL32(255, 210, 40, 255), IM_COL32(255, 240, 120, 255), IM_COL32(245, 242, 230, 255),
        IM_COL32(160, 155, 130, 255) };
    dl->AddRectFilled(ImVec2(0, 0), s, th.bg);
    // tehlike seridi (ust + alt)
    for (float x = 0; x < s.x; x += 28) {
        dl->AddRectFilled(ImVec2(x, 36), ImVec2(x + 14, 40), IM_COL32(255, 210, 40, 200));
        dl->AddRectFilled(ImVec2(x, s.y - 30), ImVec2(x + 14, s.y - 26), IM_COL32(255, 210, 40, 200));
    }
    static int sel = 0; static bool col = false; static int mode = 4;
    static double alarmUntil = 0.0;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 36), th.railBg);
    dl->AddText(ImVec2(78, 9), th.accent, "Y10 FABRIKA ZILI");
    inst = InstanceComboPos(inst, 620, 6, 130);
    CloseButton(s.x, 19);
    // EK OZELLIK: ALARM cipi
    if (IChip("ALARM: EP'YE GIT", ImVec2(250, 8), IM_COL32(150, 30, 25, 255), IM_COL32(255, 90, 70, 255),
        IM_COL32(255, 240, 235, 255)) && inst && inst->loaded) {
        MVP_Goto(inst->mem.base + inst->pe.ep, inst);
        alarmUntil = ImGui::GetTime() + 0.7;
    }
    if ((double)ImGui::GetTime() < alarmUntil) {
        float t = fmodf((float)ImGui::GetTime() * 6.0f, 1.0f);
        int a = (int)(t < 0.5f ? 70 : 20);
        ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(0, 0), s, IM_COL32(255, 60, 50, a));
    }
    sel = XLeftRail(inst, th, sel, col, 44, s.y - 26);
    float rw = XRailWidth(col);
    XModeBar(ImVec2(rw + 8, 42), s.x - rw - 24, mode, th, "ALAN:");
    XWorkspace(inst, ImVec2(rw + 8, 70), ImVec2(s.x - rw - 16, s.y - 70 - 26), mode, sel, th, "y71");
    HintBar(s.y - 12, s.x, "Y10 Fabrika Zili — 2x2 modu; ALARM cipi EP'ye atlar + kirmizi parsilti");
}
