// ui_designs_f.cpp — v9 (x6): T11..T15 + BLUEPRINT T16..T20 (tasarım 31..40).
// Deniz Feneri, Radyo Frekansı, Labirent, Kutup İstasyonu, Sinema +
// 5 düğümlü node-editör: Mavi Şablon, Devre Kartı, Modüler Sentez,
// Kuantum Grafiği, Fabrika Hattı. Düğümler gerçek renderer'ları barındırır,
// sürüklenir; kablolar gerçek düğüm konumlarını izler.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <map>

using namespace uides;

// ---------------------------------------------------------------- yerel yardımcılar
static bool FChip(const char* label, ImVec2 pos, ImU32 bg, ImU32 border, ImU32 text,
                  float padX = 10.0f, float h = 24.0f) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 ts = ImGui::CalcTextSize(label);
    float w = ts.x + padX * 2;
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, h * 0.5f);
    dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h), border, h * 0.5f);
    dl->AddText(ImVec2(pos.x + padX, pos.y + (h - ts.y) * 0.5f), text, label);
    return ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + w, pos.y + h)) && ImGui::IsMouseClicked(0);
}

// ---------------------------------------------------------------- T11 (31) Deniz Feneri
void RenderShell31(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(13, 22, 38, 255));
    // dönen fener süpürmesi: geniş yarı saydam koni (zamanla döner)
    ImVec2 lp(90, 90);
    float ang = fmodf((float)ImGui::GetTime() * 0.55f, 6.28318f);
    for (int i = 0; i < 26; i++) {
        float a = ang + (float)i * 0.014f;
        float a2 = a + 0.09f;
        dl->AddTriangleFilled(lp,
            ImVec2(lp.x + cosf(a) * 1500.0f, lp.y + sinf(a) * 1500.0f),
            ImVec2(lp.x + cosf(a2) * 1500.0f, lp.y + sinf(a2) * 1500.0f),
            IM_COL32(240, 226, 150, 10));
    }
    dl->AddCircleFilled(lp, 10, IM_COL32(255, 244, 190, 255), 16);
    dl->AddCircle(lp, 14, IM_COL32(180, 190, 210, 255), 16, 2.0f);
    // pusula gülü (sağ üst)
    ImVec2 cc(s.x - 90, 90);
    dl->AddCircle(cc, 44, IM_COL32(120, 140, 170, 200), 32, 2.0f);
    dl->AddCircle(cc, 30, IM_COL32(120, 140, 170, 140), 32, 1.0f);
    for (int i = 0; i < 8; i++) {
        float a = (float)i / 8.0f * 6.28318f;
        dl->AddLine(cc, ImVec2(cc.x + cosf(a) * 40, cc.y + sinf(a) * 40), IM_COL32(150, 170, 200, 190), i % 2 ? 1.2f : 2.4f);
    }
    dl->AddText(ImVec2(cc.x - 4, cc.y - 46), IM_COL32(220, 230, 245, 255), "K");
    dl->AddText(ImVec2(cc.x - 4, cc.y + 34), IM_COL32(220, 230, 245, 255), "G");
    // halat çerçeveli "portre pencereleri": sol büyük + sağ iki
    auto Rope = [&](ImVec2 a, ImVec2 b) {
        for (int i = 0; i < 8; i++) {
            float t = (float)i / 8.0f;
            dl->AddCircleFilled(ImVec2(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t), 2.4f, IM_COL32(150, 128, 84, 220), 8);
        }
    };
    ImVec2 a1(150, 64), b1(s.x * 0.62f, s.y - 60);
    dl->AddRectFilled(a1, b1, IM_COL32(18, 30, 50, 235), 20.0f);
    dl->AddRect(a1, b1, IM_COL32(120, 140, 170, 255), 20.0f, 0, 2.6f);
    Rope(a1, b1);
    View("#v31", UID_TAB_DISASM, inst, ImVec2(a1.x + 10, a1.y + 10), ImVec2(b1.x - a1.x - 20, b1.y - a1.y - 20),
        IM_COL32(16, 27, 46, 255), 10.0f);
    float rx = s.x * 0.62f + 12, rw = s.x - rx - 120;
    ImVec2 a2(rx, 64), b2(rx + rw, s.y * 0.5f);
    dl->AddRectFilled(a2, b2, IM_COL32(18, 30, 50, 235), 16.0f);
    dl->AddRect(a2, b2, IM_COL32(120, 140, 170, 255), 16.0f, 0, 2.2f);
    Rope(a2, b2);
    View("#v31h", UID_TAB_HEX, inst, ImVec2(a2.x + 8, a2.y + 8), ImVec2(rw - 16, s.y * 0.5f - a2.y - 16),
        IM_COL32(16, 27, 46, 255), 6.0f);
    static int t31 = 0;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    ImVec2 a3(rx, s.y * 0.5f + 10), b3(rx + rw, s.y - 60);
    dl->AddRectFilled(a3, b3, IM_COL32(18, 30, 50, 235), 16.0f);
    dl->AddRect(a3, b3, IM_COL32(120, 140, 170, 255), 16.0f, 0, 2.2f);
    t31 = TabStrip("#t31", ImVec2(a3.x + 6, a3.y + 4), ImVec2(rw - 12, 22), t31, tn, 3,
        IM_COL32(18, 30, 50, 255), IM_COL32(240, 226, 150, 255));
    View("#v31x", tb[t31], inst, ImVec2(a3.x + 6, a3.y + 30), ImVec2(rw - 12, b3.y - a3.y - 38), IM_COL32(16, 27, 46, 255), 6.0f);
    dl->AddText(ImVec2(16, 12), IM_COL32(240, 226, 150, 255), "T11 Deniz Feneri");
    dl->AddText(ImVec2(190, 16), IM_COL32(140, 160, 190, 255), "donen isik + pusula + halat cerceveler");
    inst = InstanceComboPos(inst, 430, 10, 130);
    CloseButton(s.x, 24);
    HintBar(s.y - 14, s.x, "T11 Deniz Feneri — isik supurmesi doner; paneller liman pencereleri");
}

// ---------------------------------------------------------------- T12 (32) Radyo Frekansı
void RenderShell32(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(11, 16, 20, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(120, 230, 190, 255), "T12 RADYO FREKANSI");
    dl->AddText(ImVec2(210, 14), IM_COL32(120, 150, 140, 255), "spektrum: gorunum cevresindeki gercek baytlar");
    inst = InstanceComboPos(inst, 520, 10, 130);
    CloseButton(s.x, 24);
    // spektrum şeridi: 64 cubuk = gerçek 64 bayt (viewAddr'dan)
    float gy = 120;
    dl->AddRectFilled(ImVec2(0, 36), ImVec2(s.x, gy), IM_COL32(8, 12, 15, 255));
    for (int i = 0; i < 64; i++) {
        u8 b = inst && !inst->mem.data.empty()
            ? inst->mem.data[(inst->viewAddr - inst->mem.base + i) % inst->mem.data.size()] : 0;
        float h = 8 + (b / 255.0f) * (gy - 54);
        float bx = 12 + i * ((s.x - 24) / 64.0f);
        dl->AddRectFilled(ImVec2(bx, gy - 6 - h), ImVec2(bx + (s.x - 24) / 64.0f - 2, gy - 6),
            IM_COL32(70, 220, 170, 235), 1.0f);
    }
    for (float x = 12; x < s.x - 12; x += (s.x - 24) / 8.0f) {
        char fr[16];
        int khz = (int)((x / s.x) * 8000 + 2000);
        snprintf(fr, sizeof fr, "%d", khz);
        dl->AddText(ImVec2(x, gy + 2), IM_COL32(90, 110, 105, 255), fr);
        dl->AddLine(ImVec2(x, gy), ImVec2(x, 28), IM_COL32(40, 60, 55, 200), 1.0f);
    }
    // ana alıcı: sokum
    float my = gy + 24;
    dl->AddRectFilled(ImVec2(16, my), ImVec2(s.x * 0.68f, s.y - 56), IM_COL32(14, 20, 24, 255), 8.0f);
    dl->AddRect(ImVec2(16, my), ImVec2(s.x * 0.68f, s.y - 56), IM_COL32(50, 120, 100, 255), 8.0f, 0, 1.8f);
    View("#v32", UID_TAB_DISASM, inst, ImVec2(22, my + 6), ImVec2(s.x * 0.68f - 32, s.y - my - 66), IM_COL32(14, 20, 24, 255), 8.0f);
    // sağ ayar kolonu: "tuner" dikey ray + dijital adres
    float rx = s.x * 0.68f + 12, rw = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, my), ImVec2(rx + rw, s.y - 56), IM_COL32(14, 20, 24, 255), 8.0f);
    dl->AddRect(ImVec2(rx, my), ImVec2(rx + rw, s.y - 56), IM_COL32(50, 120, 100, 255), 8.0f, 0, 1.8f);
    dl->AddText(ImVec2(rx + 10, my + 8), IM_COL32(120, 230, 190, 255), "TUNER");
    char frq[40];
    snprintf(frq, sizeof frq, "%llX.%03llX kHz",
        inst ? (unsigned long long)inst->viewAddr >> 12 : 0ULL,
        inst ? ((unsigned long long)inst->viewAddr & 0xFFFULL) : 0ULL);
    dl->AddText(ImVec2(rx + 10, my + 28), IM_COL32(190, 240, 220, 255), frq);
    // kaydırıcı ray: tıkla-sürükle yerine çizgi + şimdiki konum (görsel)
    float ry0 = my + 56, ry1 = s.y - 90;
    dl->AddLine(ImVec2(rx + 26, ry0), ImVec2(rx + 26, ry1), IM_COL32(60, 80, 75, 255), 6.0f);
    float frac = inst ? (inst->viewAddr - inst->mem.base) / (float)(inst->mem.data.size() ? inst->mem.data.size() : 1) : 0.0f;
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    dl->AddCircleFilled(ImVec2(rx + 26, ry0 + (ry1 - ry0) * frac), 8, IM_COL32(120, 230, 190, 255), 14);
    dl->AddText(ImVec2(rx + 44, ry0 + (ry1 - ry0) * frac - 7), IM_COL32(190, 240, 220, 255), "%");
    // sekmeli yan panel rayın sağına sığmazsa: alta diz (ray sağı dar)
    static int t32 = 0;
    const char* tn[] = { "IMP", "BOL", "DIZ", "HEX" };
    int tb[4] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS, UID_TAB_HEX };
    t32 = TabStrip("#t32", ImVec2(rx + 46, my + 52), ImVec2(rw - 56, 22), t32, tn, 4,
        IM_COL32(14, 20, 24, 255), IM_COL32(120, 230, 190, 255));
    View("#v32x", tb[t32], inst, ImVec2(rx + 46, my + 78), ImVec2(rw - 56, ry1 - my - 84), IM_COL32(14, 20, 24, 255), 6.0f);
    HintBar(s.y - 14, s.x, "T12 Radyo Frekansi — spektrum ve tuner gercek adres/veriden");
}

// ---------------------------------------------------------------- T13 (33) Labirent Muhafızı
void RenderShell33(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    // parşömen koyu
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(38, 30, 20, 255), IM_COL32(30, 24, 16, 255),
        IM_COL32(34, 27, 18, 255), IM_COL32(40, 32, 21, 255));
    // meşale titremesi: merkez aydınlık halka (radyal yok — 3 iç içe kutu)
    float fl = 0.85f + 0.15f * sinf((float)ImGui::GetTime() * 7.0f);
    int fa = (int)(26 * fl);
    dl->AddRectFilled(ImVec2(s.x * 0.3f, s.y * 0.2f), ImVec2(s.x * 0.7f, s.y * 0.8f), IM_COL32(255, 190, 90, fa));
    dl->AddRectFilled(ImVec2(s.x * 0.34f, s.y * 0.24f), ImVec2(s.x * 0.66f, s.y * 0.76f), IM_COL32(255, 190, 90, (int)(fa * 0.7f)));
    // merkez "büyük oda": sokum
    dl->AddRectFilled(ImVec2(s.x * 0.36f, s.y * 0.26f), ImVec2(s.x * 0.64f, s.y * 0.74f), IM_COL32(24, 19, 12, 235), 6.0f);
    dl->AddRect(ImVec2(s.x * 0.36f, s.y * 0.26f), ImVec2(s.x * 0.64f, s.y * 0.74f), IM_COL32(160, 128, 70, 255), 6.0f, 0, 2.4f);
    View("#v33", UID_TAB_DISASM, inst, ImVec2(s.x * 0.36f + 8, s.y * 0.26f + 8),
        ImVec2(s.x * 0.28f - 16, s.y * 0.48f - 16), IM_COL32(24, 19, 12, 255), 8.0f);
    // sol "bölüm odaları haritası": bölümler gerçek — tıkla = git
    dl->AddText(ImVec2(20, 12), IM_COL32(220, 190, 120, 255), "T13 Labirent Muhafizi");
    dl->AddText(ImVec2(240, 16), IM_COL32(140, 120, 80, 255), "odalar = bolumler (tikla: zipla)");
    inst = InstanceComboPos(inst, 520, 10, 130);
    CloseButton(s.x, 24);
    dl->AddRectFilled(ImVec2(16, 48), ImVec2(s.x * 0.34f - 12, s.y - 50), IM_COL32(24, 19, 12, 235), 6.0f);
    dl->AddRect(ImVec2(16, 48), ImVec2(s.x * 0.34f - 12, s.y - 50), IM_COL32(160, 128, 70, 255), 6.0f, 0, 2.0f);
    float mw = s.x * 0.34f - 28, mh = s.y - 114;
    if (inst && !inst->pe.secs.empty()) {
        int i = 0;
        for (auto& sec : inst->pe.secs) {
            float rw = mw * 0.44f, rh = mh * 0.3f;
            float ox = 12 + (i % 2) * (rw + 6), oy = 12 + (i / 2) * (rh + 6);
            if (oy + rh > mh) break;
            ImVec2 a(16 + ox, 48 + oy), b(a.x + rw, a.y + rh);
            dl->AddRectFilled(a, b, IM_COL32(44, 34, 22, 255), 3.0f);
            dl->AddRect(a, b, IM_COL32(150, 120, 70, 230), 3.0f, 0, 1.6f);
            dl->AddText(ImVec2(a.x + 8, a.y + 8), IM_COL32(220, 190, 120, 255), sec.name);
            char vs[24];
            snprintf(vs, sizeof vs, "+%X", sec.va);
            dl->AddText(ImVec2(a.x + 8, a.y + 24), IM_COL32(150, 130, 90, 255), vs);
            if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0))
                MVP_Goto(inst->mem.base + sec.va, inst);
            i++;
        }
    }
    else dl->AddText(ImVec2(30, 66), IM_COL32(150, 130, 90, 255), "harita bos — dosya ac");
    // sağ koridor: bellek + yan
    float rx = s.x * 0.64f + 10, rw = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 48), ImVec2(rx + rw, s.y * 0.52f), IM_COL32(24, 19, 12, 235), 6.0f);
    dl->AddRect(ImVec2(rx, 48), ImVec2(rx + rw, s.y * 0.52f), IM_COL32(160, 128, 70, 255), 6.0f, 0, 2.0f);
    View("#v33h", UID_TAB_HEX, inst, ImVec2(rx + 6, 56), ImVec2(rw - 12, s.y * 0.52f - 64), IM_COL32(24, 19, 12, 255), 6.0f);
    static int t33 = 0;
    const char* tn[] = { "IMP", "DIZ" };
    int tb[2] = { UID_TAB_IMPORTS, UID_TAB_STRINGS };
    t33 = TabStrip("#t33", ImVec2(rx, s.y * 0.52f + 8), ImVec2(rw, 22), t33, tn, 2,
        IM_COL32(24, 19, 12, 255), IM_COL32(220, 190, 120, 255));
    View("#v33x", tb[t33], inst, ImVec2(rx + 6, s.y * 0.52f + 34), ImVec2(rw - 12, s.y - s.y * 0.52f - 92), IM_COL32(24, 19, 12, 255), 6.0f);
    // kenar vinyeti
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    fg->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 40), IM_COL32(10, 8, 5, 120));
    fg->AddRectFilled(ImVec2(0, s.y - 40), ImVec2(s.x, s.y), IM_COL32(10, 8, 5, 120));
    fg->AddRectFilled(ImVec2(0, 0), ImVec2(46, s.y), IM_COL32(10, 8, 5, 110));
    fg->AddRectFilled(ImVec2(s.x - 46, 0), ImVec2(s.x, s.y), IM_COL32(10, 8, 5, 110));
    HintBar(s.y - 14, s.x, "T13 Labirent — mesale titrer; sol odalar gercek bolumler");
}

// ---------------------------------------------------------------- T14 (34) Kutup İstasyonu
void RenderShell34(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(14, 20, 26, 255));
    // kuzey ışıkları: 3 iç içe hareketli renk şeridi
    float t = (float)ImGui::GetTime();
    for (int i = 0; i < 3; i++) {
        ImU32 cols[3] = { IM_COL32(80, 220, 160, 46), IM_COL32(80, 160, 230, 40), IM_COL32(170, 110, 230, 34) };
        dl->PathClear();
        for (float x = 0; x <= s.x; x += 40) {
            float y = 60 + i * 26 + sinf(x * 0.006f + t * (0.7f + i * 0.2f) + (float)i) * 22.0f;
            dl->PathLineTo(ImVec2(x, y));
        }
        dl->PathStroke(cols[i], false, 26.0f);
    }
    dl->AddText(ImVec2(16, 10), IM_COL32(190, 240, 255, 255), "T14 KUTUP ISTASYONU");
    dl->AddText(ImVec2(230, 14), IM_COL32(140, 170, 185, 255), "aurora canli — paneller buz tutmus");
    inst = InstanceComboPos(inst, 520, 10, 130);
    CloseButton(s.x, 24);
    // ana buz paneli
    float my = 120;
    dl->AddRectFilled(ImVec2(16, my), ImVec2(s.x * 0.66f, s.y - 150), IM_COL32(20, 30, 38, 235), 10.0f);
    dl->AddRect(ImVec2(16, my), ImVec2(s.x * 0.66f, s.y - 150), IM_COL32(110, 180, 210, 255), 10.0f, 0, 2.2f);
    // buz kristalleri köşelerde
    dl->AddTriangleFilled(ImVec2(16, my), ImVec2(46, my), ImVec2(16, my + 30), IM_COL32(160, 210, 240, 90));
    dl->AddTriangleFilled(ImVec2(s.x * 0.66f - 30, s.y - 150), ImVec2(s.x * 0.66f, s.y - 150), ImVec2(s.x * 0.66f, s.y - 180), IM_COL32(160, 210, 240, 90));
    View("#v34", UID_TAB_DISASM, inst, ImVec2(24, my + 8), ImVec2(s.x * 0.66f - 32, s.y - my - 166), IM_COL32(18, 27, 34, 255), 8.0f);
    // sağ sütun + alt sıra: 3 panel
    float rx = s.x * 0.66f + 10, rw = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, my), ImVec2(rx + rw, s.y - 150), IM_COL32(20, 30, 38, 235), 10.0f);
    dl->AddRect(ImVec2(rx, my), ImVec2(rx + rw, s.y - 150), IM_COL32(110, 180, 210, 255), 10.0f, 0, 2.2f);
    View("#v34h", UID_TAB_HEX, inst, ImVec2(rx + 6, my + 8), ImVec2(rw - 12, s.y - my - 166), IM_COL32(18, 27, 34, 255), 6.0f);
    const char* tn3[3] = { "IMPORT", "BOLUM", "DIZGE" };
    int tb3[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    static int t34[3] = { 0, 0, 0 };
    float bw = (s.x - 32 - 16) / 3;
    for (int i = 0; i < 3; i++) {
        float bx = 16 + i * (bw + 8);
        dl->AddRectFilled(ImVec2(bx, s.y - 138), ImVec2(bx + bw, s.y - 46), IM_COL32(20, 30, 38, 235), 8.0f);
        dl->AddRect(ImVec2(bx, s.y - 138), ImVec2(bx + bw, s.y - 46), IM_COL32(110, 180, 210, 190), 8.0f, 0, 1.8f);
        char tid[16];
        snprintf(tid, sizeof tid, "#t34%d", i);
        t34[i] = TabStrip(tid, ImVec2(bx + 4, s.y - 136), ImVec2(bw - 8, 20), t34[i], &tn3[i], 1,
            IM_COL32(20, 30, 38, 255), IM_COL32(140, 220, 240, 255));
        char vid[16];
        snprintf(vid, sizeof vid, "#v34x%d", i);
        View(vid, tb3[i], inst, ImVec2(bx + 4, s.y - 114), ImVec2(bw - 8, 62), IM_COL32(18, 27, 34, 255), 4.0f);
    }
    // kar benekleri
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    for (int i = 0; i < 30; i++) {
        float ph = (float)ImGui::GetTime() * (20.0f + (i % 4) * 9.0f) + i * 53.0f;
        float x = fmodf(ph * 7.0f + (float)i * 97.0f, s.x);
        float y = fmodf(ph, s.y);
        fg->AddCircleFilled(ImVec2(x, y), 1.4f, IM_COL32(230, 245, 255, 130), 6);
    }
    HintBar(s.y - 14, s.x, "T14 Kutup Istasyonu — aurora + kar canli, paneller buzlu");
}

// ---------------------------------------------------------------- T15 (35) Sinema Perdesi
void RenderShell35(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(8, 7, 9, 255));
    // perde: iki yan dikey kırmızı pile
    for (float x = 0; x < 110; x += 22) {
        dl->AddRectFilled(ImVec2(x, 30), ImVec2(x + 22, s.y - 30), (int(x / 22) & 1) ? IM_COL32(96, 14, 18, 255) : IM_COL32(72, 10, 14, 255), 0.0f);
        dl->AddRectFilled(ImVec2(s.x - x - 22, 30), ImVec2(s.x - x, s.y - 30), (int(x / 22) & 1) ? IM_COL32(96, 14, 18, 255) : IM_COL32(72, 10, 14, 255), 0.0f);
    }
    // üst-alt letterbox + film delikleri
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 34), IM_COL32(5, 5, 6, 255));
    dl->AddRectFilled(ImVec2(0, s.y - 34), ImVec2(s.x, s.y), IM_COL32(5, 5, 6, 255));
    for (float x = 26; x < s.x - 26; x += 34) {
        dl->AddRectFilled(ImVec2(x, 8), ImVec2(x + 14, 26), IM_COL32(28, 28, 32, 255), 2.0f);
        dl->AddRectFilled(ImVec2(x, s.y - 26), ImVec2(x + 14, s.y - 8), IM_COL32(28, 28, 32, 255), 2.0f);
    }
    dl->AddText(ImVec2(140, 10), IM_COL32(235, 220, 170, 255), "T15 SINEMA PERDESI");
    inst = InstanceComboPos(inst, 470, 8, 130);
    CloseButton(s.x, 20);
    // "şimdi gösteriliyor" afişi
    char now[96];
    snprintf(now, sizeof now, "SIMDI GOSTERILIYOR: %s",
        inst ? inst->name.c_str() : "(perde bos)");
    dl->AddText(ImVec2(140, s.y - 26), IM_COL32(235, 220, 170, 255), now);
    // perde: ana ekran (sökum) + koltuk sırası (alt: hex + yanlar)
    float sx = 122, sw = s.x - 244, sy = 40, sh = (s.y - 68) * 0.66f;
    dl->AddRectFilled(ImVec2(sx, sy), ImVec2(sx + sw, sy + sh), IM_COL32(16, 15, 18, 255), 4.0f);
    dl->AddRect(ImVec2(sx, sy), ImVec2(sx + sw, sy + sh), IM_COL32(120, 110, 90, 200), 4.0f, 0, 2.0f);
    // projeksiyon konisi (sol üstten ekrana)
    dl->AddTriangleFilled(ImVec2(sx + 6, sy + 6), ImVec2(sx + sw * 0.3f, sy + sh), ImVec2(sx + sw * 0.34f, sy + sh), IM_COL32(255, 240, 200, 6));
    View("#v35", UID_TAB_DISASM, inst, ImVec2(sx + 8, sy + 6), ImVec2(sw - 16, sh - 12), IM_COL32(16, 15, 18, 255), 8.0f);
    // koltuk sırası: 3 panel
    static int t35 = 1;
    const char* tn[] = { "BELLEK", "IMP", "BOL", "DIZ" };
    int tb[4] = { UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    float cy = sy + sh + 10, ch = s.y - 68 - cy;
    float cw3 = (sw - 16) / 2;
    dl->AddRectFilled(ImVec2(sx, cy), ImVec2(sx + cw3, cy + ch), IM_COL32(16, 15, 18, 255), 4.0f);
    dl->AddRect(ImVec2(sx, cy), ImVec2(sx + cw3, cy + ch), IM_COL32(120, 110, 90, 200), 4.0f, 0, 1.6f);
    View("#v35h", UID_TAB_HEX, inst, ImVec2(sx + 6, cy + 6), ImVec2(cw3 - 12, ch - 12), IM_COL32(16, 15, 18, 255), 6.0f);
    t35 = TabStrip("#t35", ImVec2(sx + cw3 + 8, cy), ImVec2(cw3 - 8, 22), t35, tn, 4,
        IM_COL32(16, 15, 18, 255), IM_COL32(235, 220, 170, 255));
    View("#v35x", tb[t35], inst, ImVec2(sx + cw3 + 8, cy + 26), ImVec2(cw3 - 8, ch - 32), IM_COL32(16, 15, 18, 255), 6.0f);
    HintBar(s.y - 14, s.x, "T15 Sinema Perdesi — pile + letterbox + projeksiyon; film = gercek sokum");
}

// ================================================================ BLUEPRINT ÇEKİRDEK
// Node-editör kabuğu: düğümler gerçek renderer'ları taşır, sürüklenir,
// kablolar düğüm konumlarını izler. Unity/Unreal tarzı "pin'le bağlama".

struct BNodeSpec {
    const char* host;      // View pencere kimliği
    int tab;               // UID_TAB_* (-1 = bilgi düğümü, renderer yok)
    const char* title;
    ImVec2 defPos, defSize;
    ImU32 headCol;
    const char* sub;       // başlık altı bilgi satırı
};

// düğüm konumları: (designId << 8) | nodeIdx anahtarıyla kalıcı
static std::map<unsigned long long, ImVec2> g_fbpPos;
static unsigned long long g_fbpDrag = 0;
static bool g_fbpDragMoved = false;

static ImVec2 NodePos(int design, int idx) {
    unsigned long long k = ((unsigned long long)design << 8) | (unsigned long long)idx;
    auto it = g_fbpPos.find(k);
    return it != g_fbpPos.end() ? it->second : ImVec2(-1, -1);
}

// Düğüm çerçevesi + sürükleme. Dönen: pozisyon (başlık + 26 içerik üstü).
// Çizim sırası: önce bu (arka plan çizim listesi), sonra View, sonra
// BPNodeChrome (ön plan) — böylece pinler ve kenarlıklar render'ın üstünde.
static ImVec2 BPNodeFrame(int design, int idx, const BNodeSpec& n, ImU32 bodyCol,
                          ImU32 borderCol, float rounding, ImU32 titleCol, ImU32 subCol) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImVec2 pos = NodePos(design, idx);
    if (pos.x < 0) { pos = n.defPos; g_fbpPos[((unsigned long long)design << 8) | (unsigned long long)idx] = pos; }
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    // gölge + gövde + başlık şeridi (arka planda: View bunun üstüne gelir)
    dl->AddRectFilled(ImVec2(pos.x + 3, pos.y + 4), ImVec2(pos.x + n.defSize.x + 3, pos.y + n.defSize.y + 4), IM_COL32(0, 0, 0, 110), rounding);
    dl->AddRectFilled(pos, ImVec2(pos.x + n.defSize.x, pos.y + n.defSize.y), bodyCol, rounding);
    dl->AddRectFilled(pos, ImVec2(pos.x + n.defSize.x, pos.y + 24), n.headCol, rounding, 1 | 2 | 4);
    dl->AddRectFilled(ImVec2(pos.x, pos.y + 14), ImVec2(pos.x + n.defSize.x, pos.y + 24), n.headCol);
    dl->AddText(ImVec2(pos.x + 10, pos.y + 4), titleCol, n.title);
    if (n.sub) dl->AddText(ImVec2(pos.x + 10, pos.y + 28), subCol, n.sub);
    // etkileşim: başlık şeridinden sürükle
    unsigned long long key = ((unsigned long long)design << 8) | (unsigned long long)idx;
    ImVec2 hz(pos.x, pos.y), he(pos.x + n.defSize.x, pos.y + 30);
    bool hov = ImGui::IsMouseHoveringRect(hz, he);
    if (hov && ImGui::IsMouseClicked(0) && g_fbpDrag == 0) { g_fbpDrag = key; g_fbpDragMoved = false; }
    if (g_fbpDrag == key) {
        if (ImGui::IsMouseDown(0)) {
            ImVec2 d = ImGui::GetIO().MouseDelta;
            if (fabsf(d.x) + fabsf(d.y) > 0.15f) {
                pos.x += d.x; pos.y += d.y;
                if (pos.x < -n.defSize.x * 0.5f) pos.x = -n.defSize.x * 0.5f;
                if (pos.x > s.x - n.defSize.x * 0.5f) pos.x = s.x - n.defSize.x * 0.5f;
                if (pos.y < 0) pos.y = 0;
                if (pos.y > s.y - 34) pos.y = s.y - 34;
                g_fbpPos[key] = pos;
                if (fabsf(d.x) + fabsf(d.y) > 2.0f) g_fbpDragMoved = true;
            }
        }
        else g_fbpDrag = 0;
    }
    return pos;
}

// Pin + kenarlık (View çizildikten SONRA ön planda): pinler iki yanda.
static void BPNodeChrome(int design, int idx, const BNodeSpec& n, ImVec2 pos,
                         ImU32 borderCol, ImU32 pinCol, float rounding, bool glowPin = false) {
    (void)design; (void)idx;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 b(pos.x + n.defSize.x, pos.y + n.defSize.y);
    dl->AddRect(pos, b, borderCol, rounding, 0, 1.8f);
    float py = pos.y + n.defSize.y * 0.5f;
    dl->AddCircleFilled(ImVec2(pos.x, py), 4.5f, pinCol, 10);
    dl->AddCircle(ImVec2(pos.x, py), 6.0f, glowPin ? IM_COL32(255, 240, 180, 255) : pinCol, 10, 1.6f);
    dl->AddCircleFilled(ImVec2(b.x, py), 4.5f, pinCol, 10);
    dl->AddCircle(ImVec2(b.x, py), 6.0f, glowPin ? IM_COL32(255, 240, 180, 255) : pinCol, 10, 1.6f);
}

// Gerçek veriden "sub" satırı: adres/bölüm bilgisi.
static void NodeSubText(InstanceInfo* inst, char* out, size_t outSz, int what) {
    if (!inst || !inst->loaded) { snprintf(out, outSz, "ornek yok"); return; }
    if (what == 0) snprintf(out, outSz, "gorunum 0x%llX", (unsigned long long)inst->viewAddr);
    else if (what == 1) snprintf(out, outSz, "%u KB goruntu", (unsigned)(inst->mem.data.size() / 1024));
    else if (what == 2) snprintf(out, outSz, "%zu DLL", inst->pe.imps.size());
    else if (what == 3) snprintf(out, outSz, "%u bolum", (unsigned)inst->pe.numSec);
    else snprintf(out, outSz, "canli");
}

// ---------------------------------------------------------------- ortak: 5 BP kabuğu
// spec: 6 düğüm [0]=Başlık(info), [1]=Söküm, [2]=Hex, [3]=Import, [4]=Bölüm, [5]=Dizge
struct BPCStyle {
    const char* title;
    ImU32 bg, body, border, head[6], pin, wire;
    ImU32 titleCol = IM_COL32(245, 248, 255, 255), subCol = IM_COL32(160, 170, 185, 255);
    int wireStyle;         // 0 köşeli  1 45°  2 sarkık kablo  3 bezier+akis  4 kemerli hat
    float rounding;
    bool gridDots;         // false: çizgiler
};
static const char* kBPHeads[6] = { "BASLIK", "SOKUM", "BELLEK", "IMPORT", "BOLUM", "DIZGE" };
static const int kBPTabs[6] = { -1, UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
static const int kBPSubW[6] = { 1, 0, 1, 2, 3, 4 };

static void BPWorkspace(int design, const BPCStyle& st, const ImVec2* defPos, const ImVec2* defSize, InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    // zemin
    dl->AddRectFilled(ImVec2(0, 0), s, st.bg);
    if (st.gridDots) {
        for (float y = 26; y < s.y; y += 26)
            for (float x = 26; x < s.x; x += 26)
                dl->AddCircleFilled(ImVec2(x, y), 1.2f, IM_COL32(70, 78, 92, 190));
    }
    else {
        for (float x = 0; x < s.x; x += 80) dl->AddLine(ImVec2(x, 0), ImVec2(x, s.y), IM_COL32(90, 130, 180, 42), 1.6f);
        for (float y = 0; y < s.y; y += 80) dl->AddLine(ImVec2(0, y), ImVec2(s.x, y), IM_COL32(90, 130, 180, 42), 1.6f);
        for (float x = 0; x < s.x; x += 20) dl->AddLine(ImVec2(x, 0), ImVec2(x, s.y), IM_COL32(80, 120, 170, 20), 1.0f);
        for (float y = 0; y < s.y; y += 20) dl->AddLine(ImVec2(0, y), ImVec2(s.x, y), IM_COL32(80, 120, 170, 20), 1.0f);
    }
    // başlık kromu
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 30), IM_COL32(0, 0, 0, 120));
    dl->AddText(ImVec2(14, 6), st.wire, st.title);
    inst = InstanceComboPos(inst, 430, 4, 130);
    CloseButton(s.x, 15);
    char tip[96];
    snprintf(tip, sizeof tip, "dugumleri basliktan surukle — kablolar takip eder  |  F8 ozellik  |  41 duzen (F9)");
    dl->AddText(ImVec2(150, 10), IM_COL32(130, 140, 155, 255), tip);
    // düğüm çerçeveleri (arka planda)
    BNodeSpec specs[6];
    char subs[6][48];
    for (int i = 0; i < 6; i++) {
        NodeSubText(inst, subs[i], sizeof subs[i], kBPSubW[i]);
        specs[i] = { nullptr, kBPTabs[i], kBPHeads[i], defPos[i], defSize[i], st.head[i], subs[i] };
    }
    static char hosts[6][16];
    ImVec2 pos[6];
    for (int i = 0; i < 6; i++) {
        snprintf(hosts[i], 16, "#bp%d_%d", design, i);
        specs[i].host = hosts[i];
        pos[i] = BPNodeFrame(design, i, specs[i], st.body, st.border, st.rounding, st.titleCol, st.subCol);
    }
    // renderer'lar (dugum içleri; bilgi düğümü değil)
    for (int i = 1; i < 6; i++)
        View(specs[i].host, specs[i].tab, inst,
            ImVec2(pos[i].x + 6, pos[i].y + 44), ImVec2(defSize[i].x - 12, defSize[i].y - 52),
            st.body, 4.0f);
    // bilgi düğümü gövdesi (0): gerçek başlık bilgisi
    {
        ImVec2 p = pos[0];
        if (inst && inst->loaded) {
            char l1[64], l2[64];
            snprintf(l1, sizeof l1, "taban 0x%llX", (unsigned long long)inst->mem.base);
            snprintf(l2, sizeof l2, "EP 0x%llX  %u bolum  %zu DLL",
                (unsigned long long)(inst->mem.base + inst->pe.ep),
                (unsigned)inst->pe.numSec, inst->pe.imps.size());
            dl->AddText(ImVec2(p.x + 10, p.y + 44), IM_COL32(210, 220, 235, 255), l1);
            dl->AddText(ImVec2(p.x + 10, p.y + 62), IM_COL32(180, 190, 205, 255), l2);
            dl->AddText(ImVec2(p.x + 10, p.y + 80), IM_COL32(150, 160, 175, 255), inst->name.c_str());
        }
        else dl->AddText(ImVec2(p.x + 10, p.y + 44), IM_COL32(150, 160, 175, 255), "dosya acilmadi");
    }
    // kablolalar: 0 -> 1 -> 2, 1 -> 3, 1 -> 4, 3 -> 5 (kuyruk) — hepsi gerçek konumlardan
    struct Edge { int a, b; };
    Edge edges[5] = { {0, 1}, {1, 2}, {1, 3}, {1, 4}, {3, 5} };
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    for (int e = 0; e < 5; e++) {
        int A = edges[e].a, B = edges[e].b;
        ImVec2 p1(pos[A].x + defSize[A].x, pos[A].y + defSize[A].y * 0.5f);
        ImVec2 p2(pos[B].x, pos[B].y + defSize[B].y * 0.5f);
        // pinlerin ön planda çizildiği yerde kablolar da ön planda: render üstünden geçer
        if (st.wireStyle == 0) {          // köşeli (mavi baskı): H-V-H + eklem noktası + ok
            float mx = (p1.x + p2.x) * 0.5f;
            fg->AddLine(p1, ImVec2(mx, p1.y), st.wire, 2.2f);
            fg->AddLine(ImVec2(mx, p1.y), ImVec2(mx, p2.y), st.wire, 2.2f);
            fg->AddLine(ImVec2(mx, p2.y), p2, st.wire, 2.2f);
            fg->AddCircleFilled(ImVec2(mx, p1.y), 3.2f, st.wire, 8);
            fg->AddCircleFilled(ImVec2(mx, p2.y), 3.2f, st.wire, 8);
            fg->AddTriangleFilled(ImVec2(p2.x - 7, p2.y - 4), ImVec2(p2.x - 7, p2.y + 4), p2, st.wire);
        }
        else if (st.wireStyle == 1) {     // devre kartı: 45° kırılmalı iz
            float dx = p2.x - p1.x, dy = p2.y - p1.y;
            float diag = fabsf(dy) < fabsf(dx) ? fabsf(dy) : fabsf(dx);
            float sx = dy > 0 ? 1.0f : -1.0f;
            ImVec2 m(p1.x + diag, p1.y + diag * sx);
            fg->AddLine(p1, m, st.wire, 2.8f);
            fg->AddLine(m, p2, st.wire, 2.8f);
            fg->AddRectFilled(ImVec2(p1.x - 3, p1.y - 3), ImVec2(p1.x + 3, p1.y + 3), st.wire);   // yastık
            fg->AddRectFilled(ImVec2(p2.x - 3, p2.y - 3), ImVec2(p2.x + 3, p2.y + 3), st.wire);
        }
        else if (st.wireStyle == 2) {     // modüler synth: sarkık yamaç kablosu
            ImVec2 mid((p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f + 56.0f + fabsf(p2.x - p1.x) * 0.06f);
            fg->AddBezierQuadratic(p1, mid, p2, IM_COL32(0, 0, 0, 150), 5.0f);
            fg->AddBezierQuadratic(p1, mid, p2, st.wire, 3.0f);
            fg->AddCircleFilled(p1, 4.2f, st.wire, 10);   // jak
            fg->AddCircleFilled(p2, 4.2f, st.wire, 10);
        }
        else if (st.wireStyle == 3) {     // kuantum: bezier + akan noktalar
            ImVec2 m1(p1.x + (p2.x - p1.x) * 0.4f, p1.y);
            ImVec2 m2(p2.x - (p2.x - p1.x) * 0.4f, p2.y);
            fg->AddBezierCubic(p1, m1, m2, p2, IM_COL32(0, 0, 0, 160), 5.5f);
            fg->AddBezierCubic(p1, m1, m2, p2, st.wire, 3.0f);
            float t0 = fmodf((float)ImGui::GetTime() * 0.5f, 1.0f);
            for (int k = 0; k < 3; k++) {
                float t = fmodf(t0 + k / 3.0f, 1.0f);
                float u = 1.0f - t;
                // kübik bezier değerlendirmesi
                float x = u * u * u * p1.x + 3 * u * u * t * m1.x + 3 * u * t * t * m2.x + t * t * t * p2.x;
                float y = u * u * u * p1.y + 3 * u * u * t * m1.y + 3 * u * t * t * m2.y + t * t * t * p2.y;
                fg->AddCircleFilled(ImVec2(x, y), 3.4f, IM_COL32(255, 244, 200, 230), 8);
            }
        }
        else {                             // fabrika: çift hatlı kemer + akan kesikler
            fg->AddLine(p1, p2, IM_COL32(0, 0, 0, 150), 7.0f);
            fg->AddLine(p1, p2, st.wire, 4.5f);
            float t0 = fmodf((float)ImGui::GetTime() * 60.0f, 24.0f);
            for (float d = fmodf(t0, 24.0f); d < 1.0f; d += 0.09f) {
                ImVec2 q(p1.x + (p2.x - p1.x) * d, p1.y + (p2.y - p1.y) * d);
                fg->AddCircleFilled(q, 2.6f, IM_COL32(255, 200, 90, 220), 6);
            }
            fg->AddCircle(ImVec2((p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f), 6.5f, st.wire, 12, 2.0f);  // vana
        }
    }
    // pinler + kenarlıklar en üstte
    for (int i = 0; i < 6; i++)
        BPNodeChrome(design, i, specs[i], pos[i], st.border, st.pin, st.rounding, st.wireStyle == 3);
    // "REV" künyesi (sağ alt, her BP'de)
    char rev[64];
    snprintf(rev, sizeof rev, "%s — LEVHA T%d — 1:1 — GERCEK VERI", st.title, design - 15);
    ImVec2 rb(s.x - 330, s.y - 64);
    fg->AddRectFilled(rb, ImVec2(rb.x + 316, rb.y + 46), IM_COL32(0, 0, 0, 130), 4.0f);
    fg->AddRect(rb, ImVec2(rb.x + 316, rb.y + 46), st.wire, 4.0f, 0, 1.4f);
    fg->AddText(ImVec2(rb.x + 10, rb.y + 6), st.wire, rev);
    fg->AddText(ImVec2(rb.x + 10, rb.y + 26), IM_COL32(140, 150, 165, 255), "cizim: canli  |  dugumler suruklenebilir");
}

// ---------------------------------------------------------------- T16 (36) Mavi Şablon
void RenderShell36(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    BPCStyle st = {};
    st.title = "T16 MAVI SABLON (Blueprint)";
    st.bg = IM_COL32(18, 58, 99, 255);
    st.body = IM_COL32(24, 70, 116, 245);
    st.border = IM_COL32(235, 245, 255, 220);
    st.head[0] = IM_COL32(120, 170, 220, 200); st.head[1] = IM_COL32(90, 150, 215, 255);
    st.head[2] = IM_COL32(80, 140, 210, 255);  st.head[3] = IM_COL32(105, 160, 220, 255);
    st.head[4] = IM_COL32(95, 155, 218, 255);  st.head[5] = IM_COL32(115, 168, 222, 255);
    st.pin = IM_COL32(240, 248, 255, 255);
    st.wire = IM_COL32(235, 245, 255, 230);
    st.wireStyle = 0;
    st.rounding = 5.0f;
    st.gridDots = false;
    ImVec2 dp[6] = { ImVec2(24, 60), ImVec2(240, 60), ImVec2(620, 60), ImVec2(620, 380),
                     ImVec2(240, 470), ImVec2(620, 600) };
    ImVec2 ds[6] = { ImVec2(190, 100), ImVec2(360, 380), ImVec2(330, 290), ImVec2(330, 260),
                     ImVec2(360, 220), ImVec2(330, 240) };
    (void)s;
    BPWorkspace(36, st, dp, ds, inst);
    HintBar(s.y - 12, s.x, "T16 Mavi Sablon — klasik mavi baski: koseli kablolar, eklem noktalari");
}

// ---------------------------------------------------------------- T17 (37) Devre Kartı
void RenderShell37(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    BPCStyle st = {};
    st.title = "T17 DEVRE KARTI (PCB)";
    st.bg = IM_COL32(10, 35, 24, 255);
    st.body = IM_COL32(16, 22, 26, 250);
    st.border = IM_COL32(200, 210, 200, 210);
    st.head[0] = IM_COL32(60, 70, 60, 255);  st.head[1] = IM_COL32(50, 60, 55, 255);
    st.head[2] = IM_COL32(60, 65, 60, 255);  st.head[3] = IM_COL32(55, 62, 58, 255);
    st.head[4] = IM_COL32(62, 66, 60, 255);  st.head[5] = IM_COL32(58, 64, 60, 255);
    st.pin = IM_COL32(230, 200, 90, 255);    // altın pinler
    st.wire = IM_COL32(60, 200, 110, 255);   // yeşil izler
    st.wireStyle = 1;
    st.rounding = 2.0f;
    st.gridDots = true;
    // montaj delikleri köşelerde
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    (void)dl;
    ImVec2 dp[6] = { ImVec2(30, 60), ImVec2(240, 50), ImVec2(640, 50), ImVec2(640, 400),
                     ImVec2(240, 480), ImVec2(640, 640) };
    ImVec2 ds[6] = { ImVec2(180, 100), ImVec2(370, 400), ImVec2(340, 300), ImVec2(340, 270),
                     ImVec2(370, 230), ImVec2(340, 250) };
    BPWorkspace(37, st, dp, ds, inst);
    dl = ImGui::GetForegroundDrawList();
    for (ImVec2 p : { ImVec2(14, 40), ImVec2(s.x - 26, 40), ImVec2(14, s.y - 40), ImVec2(s.x - 26, s.y - 40) }) {
        dl->AddCircle(p, 6.0f, IM_COL32(230, 210, 160, 210), 12, 2.4f);
        dl->AddCircleFilled(p, 2.2f, IM_COL32(230, 210, 160, 180));
    }
    dl->AddText(ImVec2(20, s.y - 46), IM_COL32(200, 210, 200, 200), "U1=BASLIK  U2=SOKUM  U3=BELLEK  U4=IMPORT  U5=BOLUM  U6=DIZGE");
    HintBar(s.y - 12, s.x, "T17 Devre Karti — 45 derece izler, altin pinler, montaj delikleri");
}

// ---------------------------------------------------------------- T18 (38) Modüler Sentez
void RenderShell38(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    BPCStyle st = {};
    st.title = "T18 MODULER SENTEZ (patch)";
    st.bg = IM_COL32(20, 17, 13, 255);
    st.body = IM_COL32(231, 220, 195, 252);   // krem panolar (açık!)
    st.border = IM_COL32(90, 80, 60, 255);
    st.head[0] = IM_COL32(200, 186, 158, 255); st.head[1] = IM_COL32(190, 175, 145, 255);
    st.head[2] = IM_COL32(196, 182, 152, 255); st.head[3] = IM_COL32(186, 172, 142, 255);
    st.head[4] = IM_COL32(193, 179, 149, 255); st.head[5] = IM_COL32(189, 175, 146, 255);
    st.pin = IM_COL32(40, 36, 30, 255);
    st.wire = IM_COL32(190, 60, 50, 255);     // kırmızı yama kablosu
    st.wireStyle = 2;
    st.rounding = 3.0f;
    st.gridDots = false;
    ImVec2 dp[6] = { ImVec2(30, 60), ImVec2(30, 190), ImVec2(420, 60), ImVec2(420, 380),
                     ImVec2(800, 60), ImVec2(800, 380) };
    ImVec2 ds[6] = { ImVec2(190, 110), ImVec2(370, 430), ImVec2(350, 290), ImVec2(350, 280),
                     ImVec2(340, 280), ImVec2(340, 280) };
    BPWorkspace(38, st, dp, ds, inst);
    HintBar(s.y - 12, s.x, "T18 Moduler Sentez — krem moduller, sarkik yama kablolari (jak'li)");
}

// ---------------------------------------------------------------- T19 (39) Kuantum Grafiği
void RenderShell39(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    BPCStyle st = {};
    st.title = "T19 KUANTUM GRAFIGI (node editor)";
    st.bg = IM_COL32(20, 22, 28, 255);
    st.body = IM_COL32(28, 32, 40, 250);
    st.border = IM_COL32(70, 82, 104, 255);
    st.head[0] = IM_COL32(120, 110, 190, 255); st.head[1] = IM_COL32(70, 130, 200, 255);
    st.head[2] = IM_COL32(80, 160, 120, 255);  st.head[3] = IM_COL32(200, 150, 90, 255);
    st.head[4] = IM_COL32(160, 100, 200, 255); st.head[5] = IM_COL32(80, 180, 170, 255);
    st.pin = IM_COL32(255, 200, 90, 255);
    st.wire = IM_COL32(140, 190, 240, 230);
    st.wireStyle = 3;
    st.rounding = 8.0f;
    st.gridDots = true;
    ImVec2 dp[6] = { ImVec2(40, 70), ImVec2(280, 50), ImVec2(700, 60), ImVec2(700, 400),
                     ImVec2(300, 520), ImVec2(700, 700) };
    ImVec2 ds[6] = { ImVec2(200, 120), ImVec2(380, 420), ImVec2(340, 300), ImVec2(340, 270),
                     ImVec2(360, 240), ImVec2(340, 240) };
    BPWorkspace(39, st, dp, ds, inst);
    // mini harita (sağ üst): düğüm yerlerinin minyatürü
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    ImVec2 ma(s.x - 180, 40);
    fg->AddRectFilled(ma, ImVec2(ma.x + 160, ma.y + 110), IM_COL32(16, 18, 24, 220), 4.0f);
    fg->AddRect(ma, ImVec2(ma.x + 160, ma.y + 110), IM_COL32(70, 82, 104, 255), 4.0f);
    for (int i = 0; i < 6; i++) {
        ImVec2 p = NodePos(39, i);
        if (p.x < 0) continue;
        fg->AddRectFilled(ImVec2(ma.x + p.x / s.x * 150, ma.y + p.y / s.y * 100),
            ImVec2(ma.x + p.x / s.x * 150 + 8, ma.y + p.y / s.y * 100 + 6), st.head[i], 1.0f);
    }
    fg->AddText(ImVec2(ma.x + 6, ma.y + 94), IM_COL32(120, 130, 148, 255), "mini harita");
    HintBar(s.y - 12, s.x, "T19 Kuantum Grafigi — Unreal-vari: akan bezler, renkli baslar, mini harita");
}

// ---------------------------------------------------------------- T20 (40) Fabrika Hattı
void RenderShell40(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    BPCStyle st = {};
    st.title = "T20 FABRIKA HATTI (akis)";
    st.bg = IM_COL32(26, 27, 30, 255);
    st.body = IM_COL32(44, 46, 50, 250);
    st.border = IM_COL32(120, 124, 132, 255);
    st.head[0] = IM_COL32(90, 94, 100, 255);  st.head[1] = IM_COL32(216, 172, 40, 255);
    st.head[2] = IM_COL32(100, 104, 110, 255); st.head[3] = IM_COL32(110, 114, 120, 255);
    st.head[4] = IM_COL32(104, 108, 114, 255); st.head[5] = IM_COL32(96, 100, 106, 255);
    st.pin = IM_COL32(255, 200, 90, 255);
    st.wire = IM_COL32(180, 186, 194, 255);
    st.wireStyle = 4;
    st.rounding = 4.0f;
    st.gridDots = false;
    ImVec2 dp[6] = { ImVec2(24, 70), ImVec2(250, 56), ImVec2(660, 56), ImVec2(660, 400),
                     ImVec2(250, 500), ImVec2(660, 650) };
    ImVec2 ds[6] = { ImVec2(200, 120), ImVec2(380, 420), ImVec2(340, 300), ImVec2(340, 270),
                     ImVec2(380, 230), ImVec2(340, 250) };
    BPWorkspace(40, st, dp, ds, inst);
    // konveyör bandı altta: hareketli kesikli hat + ilerleyen "paket"
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    float by = s.y - 96;
    fg->AddLine(ImVec2(0, by - 8), ImVec2(s.x, by - 8), IM_COL32(70, 72, 78, 255), 3.0f);
    fg->AddLine(ImVec2(0, by + 8), ImVec2(s.x, by + 8), IM_COL32(70, 72, 78, 255), 3.0f);
    float off = fmodf((float)ImGui::GetTime() * 90.0f, 36.0f);
    for (float x = -36 + off; x < s.x; x += 36)
        fg->AddLine(ImVec2(x, by - 8), ImVec2(x + 18, by + 8), IM_COL32(220, 190, 90, 220), 2.6f);
    float px = fmodf((float)ImGui::GetTime() * 130.0f, s.x + 120) - 60;
    fg->AddRectFilled(ImVec2(px - 16, by - 26), ImVec2(px + 16, by - 8), IM_COL32(230, 170, 60, 255), 2.0f);
    char pk[20];
    snprintf(pk, sizeof pk, "0x%llX", inst ? (unsigned long long)inst->viewAddr : 0ULL);
    fg->AddText(ImVec2(px - 14, by - 26), IM_COL32(30, 20, 10, 255), pk);
    fg->AddText(ImVec2(16, by - 30), IM_COL32(200, 204, 212, 255), "KONVEYOR: paket = gorunum adresi");
    HintBar(s.y - 12, s.x, "T20 Fabrika Hatti — bant akar, paket adresi tasir, vana baglantilari");
}
