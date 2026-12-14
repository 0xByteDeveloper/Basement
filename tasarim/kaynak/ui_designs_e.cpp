// ui_designs_e.cpp — v9 (x6): yeni seri kabuk tasarımları T1..T10
// (tasarım 21..30). Buzul Vadisi, Obsidyen Arşiv, Amber CRT, Makine Dairesi,
// Origami, Gece Sürüşü, Kayıt Stüdyosu, Metro Ağı, Gazete Baskısı, Karbon
// Yarış. Hepsi aynı gerçek renderer'ları gömer; tüm sayılar gerçek örnekten.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>

using namespace uides;

// ---------------------------------------------------------------- yerel yardımcılar
// Hap düğme (tıkla = true). D15 serisindeki Chip ile aynı fikir, yerel kopya.
static bool EChip(const char* label, ImVec2 pos, ImU32 bg, ImU32 border, ImU32 text,
                  float padX = 10.0f, float h = 24.0f) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 ts = ImGui::CalcTextSize(label);
    float w = ts.x + padX * 2;
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, h * 0.5f);
    dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h), border, h * 0.5f);
    dl->AddText(ImVec2(pos.x + padX, pos.y + (h - ts.y) * 0.5f), text, label);
    return ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + w, pos.y + h)) && ImGui::IsMouseClicked(0);
}

// CRT tarama çizgileri: her 3 pikselde ince koyu satır.
static void Scanlines(ImVec2 a, ImVec2 b, float alpha = 26) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    for (float y = a.y; y < b.y; y += 3.0f)
        dl->AddRectFilled(ImVec2(a.x, y), ImVec2(b.x, y + 1), IM_COL32(0, 0, 0, (int)alpha));
}

// Vinyet: kenarlara doğru koyulaşan çerçeve (4 yarı saydam bant).
static void Vignette(ImVec2 s, float t = 90) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    int al = (int)t;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 70), IM_COL32(0, 0, 0, al));
    dl->AddRectFilled(ImVec2(0, s.y - 70), ImVec2(s.x, s.y), IM_COL32(0, 0, 0, al));
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(90, s.y), IM_COL32(0, 0, 0, al));
    dl->AddRectFilled(ImVec2(s.x - 90, 0), ImVec2(s.x, s.y), IM_COL32(0, 0, 0, al));
}

// Kayan bant (marquee).
static void EMarquee(const char* text, float x, float y, float w, ImU32 col, float speed = 40.0f) {
    if (w <= 8) return;
    ImVec2 ts = ImGui::CalcTextSize(text);
    float total = ts.x + w;
    float off = fmodf((float)ImGui::GetTime() * speed, total);
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->PushClipRect(ImVec2(x, y - 4), ImVec2(x + w, y + ts.y + 4), true);
    dl->AddText(ImVec2(x - off, y), col, text);
    dl->AddText(ImVec2(x - off + total, y), col, text);
    dl->PopClipRect();
}

// ---------------------------------------------------------------- T1 (21) Buzul Vadisi
// Buzul Vadisi: açık "buzlu cam" teması — beyaz-mavi saydam kartlar, kar tanesi.
void RenderShell21(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(226, 238, 246, 255), IM_COL32(208, 226, 238, 255),
        IM_COL32(198, 218, 232, 255), IM_COL32(220, 234, 242, 255));
    // sol büyük buz kütlesi kartı
    float lw = s.x * 0.60f;
    dl->AddRectFilled(ImVec2(20, 66), ImVec2(20 + lw, s.y - 46), IM_COL32(250, 253, 255, 225), 14.0f);
    dl->AddRect(ImVec2(20, 66), ImVec2(20 + lw, s.y - 46), IM_COL32(150, 185, 210, 200), 14.0f, 0, 1.5f);
    View("#v21", UID_TAB_DISASM, inst, ImVec2(30, 96), ImVec2(lw - 20, s.y - 160), IM_COL32(252, 254, 255, 235), 12.0f);
    // sağ buz sütunları: hex + sekmeli yan
    float rx = 20 + lw + 12, rw = s.x - rx - 20;
    dl->AddRectFilled(ImVec2(rx, 66), ImVec2(rx + rw, s.y * 0.52f), IM_COL32(246, 250, 253, 225), 12.0f);
    dl->AddRect(ImVec2(rx, 66), ImVec2(rx + rw, s.y * 0.52f), IM_COL32(150, 185, 210, 200), 12.0f, 0, 1.5f);
    View("#v21h", UID_TAB_HEX, inst, ImVec2(rx + 6, 96), ImVec2(rw - 12, s.y * 0.52f - 104), IM_COL32(250, 252, 255, 235), 8.0f);
    dl->AddRectFilled(ImVec2(rx, s.y * 0.52f + 10), ImVec2(rx + rw, s.y - 46), IM_COL32(246, 250, 253, 225), 12.0f);
    dl->AddRect(ImVec2(rx, s.y * 0.52f + 10), ImVec2(rx + rw, s.y - 46), IM_COL32(150, 185, 210, 200), 12.0f, 0, 1.5f);
    static int t21 = 2;
    const char* tn[] = { "Imports", "Bolumler", "Dizgeler" };
    t21 = TabStrip("#t21", ImVec2(rx + 6, s.y * 0.52f + 14), ImVec2(rw - 12, 22), t21, tn, 3,
        IM_COL32(236, 243, 248, 255), IM_COL32(46, 125, 168, 255));
    View("#v21x", t21 == 0 ? UID_TAB_IMPORTS : t21 == 1 ? UID_TAB_SECTIONS : UID_TAB_STRINGS,
        inst, ImVec2(rx + 6, s.y * 0.52f + 40), ImVec2(rw - 12, s.y - s.y * 0.52f - 92), IM_COL32(250, 252, 255, 235), 6.0f);
    // üst şerit
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 52), IM_COL32(46, 125, 168, 235));
    dl->AddText(ImVec2(16, 10), IM_COL32(255, 255, 255, 255), "T1 Buzul Vadisi");
    dl->AddText(ImVec2(180, 14), IM_COL32(214, 235, 248, 255), "acik tema — buzlu cam kartlar");
    inst = InstanceComboPos(inst, 460, 12, 140);
    CloseButton(s.x, 26);
    // süzülen kar benekleri (üst katman)
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    for (int i = 0; i < 24; i++) {
        float ph = (float)ImGui::GetTime() * (12.0f + (i % 5) * 4.0f) + i * 37.0f;
        float x = fmodf(ph * 11.0f + (float)i * 61.0f, s.x);
        float y = fmodf(ph + (float)i * 23.0f, s.y);
        fg->AddCircleFilled(ImVec2(x, y), 1.6f + (i % 3) * 0.7f, IM_COL32(255, 255, 255, 150), 8);
    }
    HintBar(s.y - 14, s.x, "T1 Buzul Vadisi — acik buzlu cam; sol sokum, sag bellek + yan sekmeler");
}

// ---------------------------------------------------------------- T2 (22) Obsidyen Arşiv
// Obsidyen Arşiv: kütüphane "cilt sırtı" dikey sekme omurgası + altın çerçeve.
void RenderShell22(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(20, 16, 12, 255));
    // sol omurga: dikey "kitap sırtları"
    static int shelf22 = 0;
    const char* spines[5] = { "SOKUM", "BELLEK", "IMPORT", "BOLUM", "DIZGE" };
    int tabs22[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    for (int i = 0; i < 5; i++) {
        ImVec2 a(14, 60 + i * 96), b(66, 60 + i * 96 + 86);
        bool sel = (shelf22 == i);
        dl->AddRectFilled(a, b, sel ? IM_COL32(58, 42, 22, 255) : IM_COL32(38, 30, 20, 255), 4.0f);
        dl->AddRect(a, b, sel ? IM_COL32(212, 168, 78, 255) : IM_COL32(86, 70, 44, 255), 4.0f, 0, sel ? 2.0f : 1.0f);
        // dikey başlık (harf harf)
        ImVec2 ts = ImGui::CalcTextSize(spines[i]);
        for (int k = 0; spines[i][k]; k++) {
            char one[2] = { spines[i][k], 0 };
            dl->AddText(ImVec2(a.x + 24 - ts.x * 0.5f + 4, a.y + 10 + k * 15), 
                sel ? IM_COL32(255, 226, 150, 255) : IM_COL32(160, 138, 96, 255), one);
        }
        if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) shelf22 = i;
    }
    // çift çizgili altın sayfa çerçevesi
    ImVec2 ca(84, 58), cb(s.x - 16, s.y - 40);
    dl->AddRectFilled(ca, cb, IM_COL32(30, 24, 17, 255), 3.0f);
    dl->AddRect(ca, cb, IM_COL32(212, 168, 78, 210), 3.0f, 0, 1.6f);
    dl->AddRect(ImVec2(ca.x + 5, ca.y + 5), ImVec2(cb.x - 5, cb.y - 5), IM_COL32(140, 108, 52, 190), 3.0f, 0, 1.0f);
    // içeriğin "kütüphane kartı"
    dl->AddText(ImVec2(ca.x + 18, ca.y + 10), IM_COL32(212, 168, 78, 255), "ARSIV KARTI");
    if (inst) {
        char inf[96];
        snprintf(inf, sizeof inf, "%s  —  EP 0x%llX  (%u bolum, %zu DLL)",
            inst->name.c_str(), (unsigned long long)(inst->mem.base + inst->pe.ep),
            (unsigned)inst->pe.numSec, inst->pe.imps.size());
        dl->AddText(ImVec2(ca.x + 130, ca.y + 10), IM_COL32(170, 156, 128, 255), inf);
    }
    View("#v22", tabs22[shelf22], inst, ImVec2(ca.x + 10, ca.y + 34), ImVec2(cb.x - ca.x - 20, cb.y - ca.y - 46),
        IM_COL32(26, 21, 15, 255), 8.0f);
    // üst mermer başlık
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 44), IM_COL32(24, 19, 13, 255));
    dl->AddText(ImVec2(16, 8), IM_COL32(212, 168, 78, 255), "T2 Obsidyen Arsivi");
    dl->AddText(ImVec2(200, 12), IM_COL32(140, 130, 110, 255), "raf: ciltler = gorunumler");
    inst = InstanceComboPos(inst, 460, 8, 140);
    CloseButton(s.x, 22);
    HintBar(s.y - 14, s.x, "T2 Obsidyen Arsivi — cilt sirti sekmeler + altin cift cerceve");
}

// ---------------------------------------------------------------- T3 (23) Amber CRT
// Amber CRT 1978: tek renkli fosfor (turuncu-amber), tarama çizgileri, çerçeve.
void RenderShell23(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(28, 18, 6, 255));
    // dış bezel: yuvarlatılmış koyu çerçeve + iç ekran
    dl->AddRectFilled(ImVec2(8, 8), ImVec2(s.x - 8, s.y - 8), IM_COL32(40, 26, 12, 255), 18.0f);
    dl->AddRectFilled(ImVec2(26, 40), ImVec2(s.x - 26, s.y - 34), IM_COL32(24, 14, 4, 255), 10.0f);
    dl->AddRect(ImVec2(26, 40), ImVec2(s.x - 26, s.y - 34), IM_COL32(255, 176, 0, 120), 10.0f, 0, 1.5f);
    // amber durum satırı (yanıp sönen imleç)
    dl->AddText(ImVec2(40, 14), IM_COL32(255, 176, 0, 255), "MVP-80 AMBER UNIT");
    char line[96];
    snprintf(line, sizeof line, "GORUNUM 0x%llX",
        inst ? (unsigned long long)inst->viewAddr : 0ULL);
    dl->AddText(ImVec2(200, 14), IM_COL32(255, 176, 0, 190), line);
    bool blink = fmodf((float)ImGui::GetTime(), 1.0f) < 0.5f;
    dl->AddText(ImVec2(s.x - 90, 14), IM_COL32(255, 176, 0, blink ? 255 : 90), "_");
    inst = InstanceComboPos(inst, 430, 10, 130);
    CloseButton(s.x, 22);
    // içerik: sol geniş sokum + sağ dikey menüler (hepsi amber tonlu)
    float lw = s.x * 0.66f;
    View("#v23", UID_TAB_DISASM, inst, ImVec2(34, 48), ImVec2(lw, s.y - 116), IM_COL32(32, 19, 5, 235), 10.0f);
    // sağ menü "program listesi" tarzı panel
    float rx = 34 + lw + 8, rw = s.x - rx - 34;
    static int t23 = 1;
    const char* tn[] = { "BELLEK", "IMPORT", "BOLUM", "DIZGE" };
    int tbs[4] = { UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t23 = TabStrip("#t23", ImVec2(rx, 48), ImVec2(rw, 24), t23, tn, 4,
        IM_COL32(40, 24, 8, 255), IM_COL32(255, 176, 0, 255));
    View("#v23x", tbs[t23], inst, ImVec2(rx, 76), ImVec2(rw, s.y - 144), IM_COL32(32, 19, 5, 235), 8.0f);
    // tarama çizgileri tüm ekran
    Scanlines(ImVec2(26, 40), ImVec2(s.x - 26, s.y - 34), 30);
    EMarquee("* MVP-80 * GERCEK CAPSTONE SOKUMU * 41 DUZEN * F8 OZELLIK MERKEZI * ",
        34, s.y - 58, s.x - 80, IM_COL32(255, 176, 0, 220), 60.0f);
    HintBar(s.y - 14, s.x, "T3 Amber CRT — 1978 fosforu: tek renk, tarama cizgileri, komut satiri");
}

// ---------------------------------------------------------------- T4 (24) Makine Dairesi HMI
// Makine Dairesi: sanayi HMI — ibreli gösterge takımı, sarı-siyah uyarı bandı.
static void Gauge(ImVec2 c, float r, float v01, const char* label, ImU32 accent) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddCircleFilled(c, r, IM_COL32(34, 38, 42, 255), 40);
    dl->AddCircle(c, r, IM_COL32(90, 98, 106, 255), 40, 3.0f);
    dl->AddCircle(c, r * 0.72f, IM_COL32(28, 31, 35, 255), 40, 1.5f);
    // derece çizgileri
    for (int i = 0; i <= 10; i++) {
        float ang = -2.35619f + (float)i / 10.0f * 4.71239f;   // -135..+135 derece
        float ca = cosf(ang), sa = sinf(ang);
        dl->AddLine(ImVec2(c.x + ca * r * 0.86f, c.y + sa * r * 0.86f),
            ImVec2(c.x + ca * r * 0.96f, c.y + sa * r * 0.96f), IM_COL32(150, 156, 162, 255), i % 5 ? 1.0f : 2.5f);
    }
    // kırmızı bölge
    dl->PathArcTo(c, r * 0.98f, 1.6f, 2.35619f, 24);
    dl->PathStroke(IM_COL32(190, 60, 40, 220), false, 5.0f);
    // ibre
    float ang = -2.35619f + v01 * 4.71239f;
    dl->AddLine(c, ImVec2(c.x + cosf(ang) * r * 0.82f, c.y + sinf(ang) * r * 0.82f), accent, 3.0f);
    dl->AddCircleFilled(c, 5, IM_COL32(220, 224, 228, 255), 12);
    ImVec2 ts = ImGui::CalcTextSize(label);
    dl->AddText(ImVec2(c.x - ts.x * 0.5f, c.y + r * 0.55f), IM_COL32(178, 184, 190, 255), label);
}

void RenderShell24(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(43, 47, 51, 255));
    // perçin noktaları köşelerde
    for (ImVec2 p : { ImVec2(16, 16), ImVec2(s.x - 16, 16), ImVec2(16, s.y - 16), ImVec2(s.x - 16, s.y - 16) })
        dl->AddCircleFilled(p, 3.5f, IM_COL32(70, 76, 82, 255), 10);
    // üst: sarı-siyah tehlike şeritli başlık
    float hy = 54;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, hy), IM_COL32(26, 28, 30, 255));
    for (float x = -20; x < s.x; x += 34) {
        dl->AddQuadFilled(ImVec2(x, hy), ImVec2(x + 17, hy), ImVec2(x + 26, hy - 10), ImVec2(x + 9, hy - 10),
            IM_COL32(216, 172, 40, 255));
    }
    dl->AddText(ImVec2(16, 12), IM_COL32(240, 234, 220, 255), "T4 MAKINE DAIESI HMI");
    inst = InstanceComboPos(inst, 430, 10, 140);
    CloseButton(s.x, 27);
    // sol gösterge kolonu: gerçek veriden beslenen iki kadran
    float v1 = inst ? ((inst->viewAddr >> 6) & 0xFF) / 255.0f : 0.0f;
    float v2 = inst && !inst->mem.data.empty() ? inst->mem.data[inst->mem.data.size() / 2] / 255.0f : 0.0f;
    Gauge(ImVec2(105, 170), 66, 0.25f + v1 * 0.7f, "GORUNUM", IM_COL32(90, 190, 230, 255));
    Gauge(ImVec2(105, 360), 66, 0.2f + v2 * 0.75f, "YUK", IM_COL32(255, 176, 0, 255));
    // merkez: büyük panelli sokum
    float cx = 215, cw = s.x - cx - 265;
    dl->AddRectFilled(ImVec2(cx, 70), ImVec2(cx + cw, s.y - 46), IM_COL32(36, 40, 44, 255), 6.0f);
    dl->AddRect(ImVec2(cx, 70), ImVec2(cx + cw, s.y - 46), IM_COL32(84, 92, 100, 255), 6.0f, 0, 2.0f);
    dl->AddText(ImVec2(cx + 14, 78), IM_COL32(200, 206, 212, 255), "ANA KONSOL - SOKUM");
    View("#v24", UID_TAB_DISASM, inst, ImVec2(cx + 6, 100), ImVec2(cw - 12, s.y - 156), IM_COL32(30, 33, 36, 255), 8.0f);
    // sağ istif: bellek + yan sekmeler
    float rx = cx + cw + 10, rw = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 70), ImVec2(rx + rw, s.y * 0.5f), IM_COL32(36, 40, 44, 255), 6.0f);
    dl->AddRect(ImVec2(rx, 70), ImVec2(rx + rw, s.y * 0.5f), IM_COL32(84, 92, 100, 255), 6.0f, 0, 2.0f);
    View("#v24h", UID_TAB_HEX, inst, ImVec2(rx + 5, 92), ImVec2(rw - 10, s.y * 0.5f - 122), IM_COL32(30, 33, 36, 255), 6.0f);
    dl->AddRectFilled(ImVec2(rx, s.y * 0.5f + 10), ImVec2(rx + rw, s.y - 46), IM_COL32(36, 40, 44, 255), 6.0f);
    static int t24 = 2;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t24 = TabStrip("#t24", ImVec2(rx + 5, s.y * 0.5f + 14), ImVec2(rw - 10, 22), t24, tn, 3,
        IM_COL32(38, 42, 46, 255), IM_COL32(216, 172, 40, 255));
    View("#v24x", tb[t24], inst, ImVec2(rx + 5, s.y * 0.5f + 40), ImVec2(rw - 10, s.y - s.y * 0.5f - 92),
        IM_COL32(30, 33, 36, 255), 6.0f);
    // alt alarm bandı
    bool ok = inst && inst->loaded;
    dl->AddRectFilled(ImVec2(0, s.y - 34), ImVec2(s.x, s.y - 18),
        ok ? IM_COL32(30, 90, 50, 235) : IM_COL32(90, 60, 30, 235));
    dl->AddText(ImVec2(14, s.y - 31), IM_COL32(210, 240, 215, 255),
        ok ? "SISTEM NORMAL — ORNEK YUKLU" : "BEKLEMEDE — DOSYA ACIN");
    HintBar(s.y - 12, s.x, "T4 Makine Dairesi — kadranlar gercek gorunum/veri degerlerinden");
}

// ---------------------------------------------------------------- T5 (25) Origami Düzeni
// Origami: kağıt katlamalı açık tema — kırmızı mürekkep, kıvrım üçgenleri.
void RenderShell25(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(246, 242, 234, 255));
    // köşe katlamaları: üçgen "katlanmış kağıt" parçaları
    dl->AddTriangleFilled(ImVec2(0, 0), ImVec2(150, 0), ImVec2(0, 110), IM_COL32(200, 90, 56, 235));
    dl->AddTriangleFilled(ImVec2(s.x, s.y), ImVec2(s.x - 150, s.y), ImVec2(s.x, s.y - 110), IM_COL32(43, 43, 51, 225));
    dl->AddTriangleFilled(ImVec2(s.x, 0), ImVec2(s.x - 90, 0), ImVec2(s.x, 70), IM_COL32(242, 232, 214, 255));
    dl->AddTriangle(ImVec2(s.x, 0), ImVec2(s.x - 90, 0), ImVec2(s.x, 70), IM_COL32(150, 90, 56, 255), 2.0f);
    // üst başlık şeridi (mürekkep kırmızısı)
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 46), IM_COL32(200, 90, 56, 255));
    dl->AddText(ImVec2(150, 8), IM_COL32(255, 250, 244, 255), "T5 Origami Duzeni");
    dl->AddText(ImVec2(330, 12), IM_COL32(255, 226, 214, 255), "kagit katlamali acik tema");
    inst = InstanceComboPos(inst, 470, 10, 130);
    CloseButton(s.x, 23);
    // merkez "acilmiş sayfa": geniş sokum
    float px = 120, pw = s.x - 240, py = 60, ph = s.y - 130;
    dl->AddRectFilled(ImVec2(px, py), ImVec2(px + pw, py + ph), IM_COL32(255, 253, 249, 255), 3.0f);
    dl->AddRect(ImVec2(px, py), ImVec2(px + pw, py + ph), IM_COL32(60, 60, 70, 160), 3.0f, 0, 1.4f);
    // sayfanın "kat izi" (yatay soluk çizgi)
    for (float y = py + 26; y < py + ph - 20; y += 26)
        dl->AddLine(ImVec2(px + 14, y), ImVec2(px + pw - 14, y), IM_COL32(120, 116, 108, 40), 1.0f);
    View("#v25", UID_TAB_DISASM, inst, ImVec2(px + 8, py + 6), ImVec2(pw - 16, ph - 12), IM_COL32(255, 253, 249, 235), 10.0f);
    // sağ dar "katlanmış şerit": bellek
    float rx = px + pw + 10, rw = s.x - rx - 14;
    dl->AddRectFilled(ImVec2(rx, py), ImVec2(rx + rw, py + ph * 0.55f), IM_COL32(250, 246, 238, 255), 3.0f);
    dl->AddRect(ImVec2(rx, py), ImVec2(rx + rw, py + ph * 0.55f), IM_COL32(200, 90, 56, 190), 3.0f, 0, 1.6f);
    View("#v25h", UID_TAB_HEX, inst, ImVec2(rx + 5, py + 26), ImVec2(rw - 10, ph * 0.55f - 32), IM_COL32(250, 246, 238, 235), 6.0f);
    dl->AddText(ImVec2(rx + 6, py + 6), IM_COL32(200, 90, 56, 255), "KAT: BELLEK");
    // alt kıvrım bandı: sekmeler
    static int t25 = 2;
    const char* tn[] = { "IMPORT", "BOLUM", "DIZGE" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    float by = py + ph + 10;
    for (int i = 0; i < 3; i++) {
        ImVec2 a(px + 8 + i * ((pw - 16) / 3 + 2), by), b(px + 8 + (i + 1) * ((pw - 16) / 3) - 6 + i * 2, by + 52);
        bool sel = t25 == i;
        dl->AddRectFilled(a, b, sel ? IM_COL32(255, 253, 249, 255) : IM_COL32(238, 232, 222, 255), 3.0f);
        dl->AddRect(a, b, sel ? IM_COL32(200, 90, 56, 255) : IM_COL32(160, 156, 148, 190), 3.0f, 0, sel ? 2.0f : 1.0f);
        if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) t25 = i;
    }
    View("#v25x", tb[t25], inst, ImVec2(px + 10 + t25 * ((pw - 16) / 3 + 2), by + 4),
        ImVec2((pw - 16) / 3 - 10, 44), IM_COL32(255, 253, 249, 235), 4.0f);
    HintBar(s.y - 12, s.x, "T5 Origami — kagit katlamalari, kirmizi murekkep, acik sayfa");
}

// ---------------------------------------------------------------- T6 (26) Gece Sürüşü
// Gece Sürüşü: otomobil gösterge paneli — büyük kadran + telemetri bandı.
void RenderShell26(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(10, 14, 20, 255));
    // üst: dev hız göstergesi (gerçek adresin yüksek baytı kadar döner)
    ImVec2 c(s.x * 0.5f, 118);
    float R = 92;
    dl->AddCircleFilled(c, R + 14, IM_COL32(16, 20, 27, 255), 48);
    dl->AddCircle(c, R + 14, IM_COL32(60, 66, 76, 255), 48, 2.5f);
    for (int i = 0; i <= 14; i++) {
        float ang = 2.0944f + (float)i / 14.0f * 4.18879f;   // 120..240 derece tarama
        float ca = cosf(ang), sa = sinf(ang);
        dl->AddLine(ImVec2(c.x + ca * (R - 2), c.y + sa * (R - 2)), ImVec2(c.x + ca * R, c.y + sa * R),
            i > 10 ? IM_COL32(220, 70, 60, 255) : IM_COL32(150, 160, 172, 255), i % 2 ? 1.5f : 3.5f);
    }
    float spd = inst ? ((inst->viewAddr >> 4) & 0xFF) / 255.0f : 0.0f;
    float ang = 2.0944f + spd * 4.18879f;
    dl->AddLine(ImVec2(c.x - cosf(ang) * 14, c.y - sinf(ang) * 14),
        ImVec2(c.x + cosf(ang) * (R - 18), c.y + sinf(ang) * (R - 18)), IM_COL32(235, 80, 70, 255), 5.0f);
    dl->AddCircleFilled(c, 7, IM_COL32(210, 214, 220, 255), 16);
    char kmh[32];
    snprintf(kmh, sizeof kmh, "0x%03llX", inst ? ((unsigned long long)inst->viewAddr >> 4) & 0xFFFULL : 0ULL);
    dl->AddText(ImVec2(c.x - 34, c.y + 26), IM_COL32(210, 214, 220, 255), kmh);
    dl->AddText(ImVec2(c.x - 20, c.y + 44), IM_COL32(120, 128, 140, 255), "ADRES");
    // marka + yan menüler
    dl->AddText(ImVec2(20, 20), IM_COL32(230, 200, 120, 255), "T6 GECE SURUSU GT");
    inst = InstanceComboPos(inst, 470, 14, 130);
    CloseButton(s.x, 27);
    // sol havalandırma ızgarası: bellek
    dl->AddRectFilled(ImVec2(16, 60), ImVec2(s.x * 0.30f, s.y - 52), IM_COL32(14, 18, 24, 255), 8.0f);
    dl->AddRect(ImVec2(16, 60), ImVec2(s.x * 0.30f, s.y - 52), IM_COL32(46, 52, 62, 255), 8.0f, 0, 1.6f);
    for (float y = 66; y < 90; y += 6) dl->AddLine(ImVec2(24, y), ImVec2(s.x * 0.30f - 8, y), IM_COL32(40, 46, 55, 255), 2.0f);
    View("#v26h", UID_TAB_HEX, inst, ImVec2(22, 96), ImVec2(s.x * 0.30f - 30, s.y - 158), IM_COL32(13, 16, 22, 255), 6.0f);
    // sağ ana ekran: sokum
    float rx = s.x * 0.70f + 8, rw = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 60), ImVec2(rx + rw, s.y - 52), IM_COL32(14, 18, 24, 255), 8.0f);
    dl->AddRect(ImVec2(rx, 60), ImVec2(rx + rw, s.y - 52), IM_COL32(46, 52, 62, 255), 8.0f, 0, 1.6f);
    View("#v26", UID_TAB_DISASM, inst, ImVec2(rx + 6, 96), ImVec2(rw - 12, s.y - 158), IM_COL32(13, 16, 22, 255), 6.0f);
    // kadranın altında yan sekmeler (import/bolum/dizge)
    static int t26 = 0;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    float sy = 226, sh = s.y - 52 - sy - 8;
    t26 = TabStrip("#t26", ImVec2(s.x * 0.30f + 14, sy), ImVec2(s.x * 0.70f - s.x * 0.30f - 28, 24), t26, tn, 3,
        IM_COL32(14, 18, 24, 255), IM_COL32(230, 200, 120, 255));
    View("#v26x", tb[t26], inst, ImVec2(s.x * 0.30f + 14, sy + 28), ImVec2(s.x * 0.70f - s.x * 0.30f - 28, sh - 28),
        IM_COL32(13, 16, 22, 255), 6.0f);
    // telemetri bandı (kayan)
    char tel[160];
    snprintf(tel, sizeof tel, "EP %s  |  BOLUM %u  |  DLL %zu  |  SOKUM SATIRLARI CANLI  |  F8 OZELLIK  |  F9 41 DUZEN  |  ",
        inst ? "" : "-",
        inst ? (unsigned)inst->pe.numSec : 0u, inst ? inst->pe.imps.size() : 0ull);
    EMarquee(tel, 16, s.y - 44, s.x - 32, IM_COL32(230, 200, 120, 230), 70.0f);
    HintBar(s.y - 12, s.x, "T6 Gece Surusu — kadran gorunum adresini, telemetri gercek sayilari");
}

// ---------------------------------------------------------------- T7 (27) Kayıt Stüdyosu
// Kayıt Stüdyosu: mikser konsolu — kanal şeritleri + gerçek baytlardan VU.
void RenderShell27(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(23, 24, 28, 255));
    // rack rayları (üst/alt delikli)
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 40), IM_COL32(30, 32, 37, 255));
    dl->AddRectFilled(ImVec2(0, s.y - 44), ImVec2(s.x, s.y), IM_COL32(30, 32, 37, 255));
    for (float x = 20; x < s.x - 20; x += 44) {
        dl->AddCircleFilled(ImVec2(x, 20), 2.5f, IM_COL32(12, 13, 16, 255), 8);
        dl->AddCircleFilled(ImVec2(x, s.y - 22), 2.5f, IM_COL32(12, 13, 16, 255), 8);
    }
    dl->AddText(ImVec2(16, 8), IM_COL32(230, 226, 214, 255), "T7 KAYIT STUDYOSU — 5 KANAL");
    dl->AddText(ImVec2(260, 12), IM_COL32(150, 148, 140, 255), "kanallar = gorunumler; VU'lar gercek baytlardan");
    inst = InstanceComboPos(inst, 560, 8, 130);
    CloseButton(s.x, 20);
    // 5 kanal şeridi: [Sokum geniş] + 4 dar
    const char* names[5] = { "SOKUM", "BELLEK", "IMPORT", "BOLUM", "DIZGE" };
    int tabs[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    float top = 48, bot = s.y - 66;
    float xw[5] = { s.x * 0.42f, s.x * 0.16f, s.x * 0.14f, s.x * 0.14f, s.x * 0.14f };
    float x = 10;
    for (int i = 0; i < 5; i++) {
        float w = xw[i];
        dl->AddRectFilled(ImVec2(x, top), ImVec2(x + w, bot), IM_COL32(38, 39, 44, 255), 5.0f);
        dl->AddRect(ImVec2(x, top), ImVec2(x + w, bot), IM_COL32(20, 21, 24, 255), 5.0f, 0, 2.0f);
        // kanal üstü: "tombul" VU
        for (int k = 0; k < (i == 0 ? 14 : 7); k++) {
            float vw = (w - 24) / (i == 0 ? 14.0f : 7.0f);
            u8 byte = inst && !inst->mem.data.empty()
                ? inst->mem.data[(inst->viewAddr - inst->mem.base + k * 16) % inst->mem.data.size()] : 0;
            float lvl = (float)(byte % 100) / 100.0f;
            ImU32 vc = lvl > 0.75f ? IM_COL32(220, 70, 60, 255) : lvl > 0.4f ? IM_COL32(220, 200, 60, 255) : IM_COL32(90, 200, 110, 255);
            float vh = 10 + lvl * 12;
            dl->AddRectFilled(ImVec2(x + 10 + k * vw, top + 30 - vh), ImVec2(x + 10 + k * vw + vw - 2, top + 30), vc, 2.0f);
        }
        dl->AddText(ImVec2(x + 10, top + 36), IM_COL32(220, 216, 204, 255), names[i]);
        // içerik (benzersiz pencere kimliği: kanal indeksi)
        char vid[16];
        snprintf(vid, sizeof vid, "#v27%d", i);
        View(vid, tabs[i], inst, ImVec2(x + 6, top + 56), ImVec2(w - 12, bot - top - 66), IM_COL32(34, 35, 40, 255), 6.0f);
        x += w + 8;
    }
    // master bant: transport chip'leri
    if (EChip("KAYIT (iz ac)", ImVec2(16, s.y - 36), IM_COL32(70, 60, 30, 255), IM_COL32(180, 160, 70, 255), IM_COL32(255, 250, 220, 255))) {}
    char mt[64];
    snprintf(mt, sizeof mt, "MASTER: %s", inst ? inst->name.c_str() : "bos");
    dl->AddText(ImVec2(150, s.y - 32), IM_COL32(200, 196, 186, 255), mt);
    EMarquee("KANAL 1 SOKUM — GERCEK CAPSTONE  *  VU'LER BELLEKTEN OKUNUR  *  ",
        s.x - 420, s.y - 32, 400, IM_COL32(160, 158, 150, 255), 50.0f);
    HintBar(s.y - 12, s.x, "T7 Kayit Studyosu — kanal seritleri; VU seviyeleri gercek baytlardan");
}

// ---------------------------------------------------------------- T8 (28) Metro Ağı
// Metro Ağı: hat haritası — renkli güzergahlar, istasyon chip'leri = sekmeler.
void RenderShell28(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(16, 20, 24, 255));
    // üst harita şeridi: 5 hat (yatay poliline'ler + istasyon noktaları)
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 120), IM_COL32(20, 24, 29, 255));
    dl->AddText(ImVec2(16, 8), IM_COL32(235, 235, 230, 255), "T8 METRO AGI");
    dl->AddText(ImVec2(150, 12), IM_COL32(140, 148, 156, 255), "hatlar = gorunumler; istasyona tikla");
    inst = InstanceComboPos(inst, 470, 8, 130);
    CloseButton(s.x, 20);
    static int line28 = 0;
    const char* ln[5] = { "SOKUM HATTI", "BELLEK HATTI", "IMPORT HATTI", "BOLUM HATTI", "DIZGE HATTI" };
    int tabs[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    ImU32 lc[5] = { IM_COL32(230, 80, 70, 255), IM_COL32(80, 160, 230, 255), IM_COL32(240, 180, 60, 255),
                    IM_COL32(160, 100, 220, 255), IM_COL32(70, 200, 160, 255) };
    for (int i = 0; i < 5; i++) {
        float y = 44 + i * 15;
        dl->AddLine(ImVec2(24, y), ImVec2(s.x - 24, y), lc[i], 4.0f);
        // istasyonlar: 3 nokta + isim; tıklanınca hat seçilir
        for (int k = 0; k < 6; k++) {
            float sx = 60 + k * (s.x - 140) / 5;
            dl->AddCircleFilled(ImVec2(sx, y), line28 == i ? 6.0f : 4.0f, IM_COL32(20, 24, 29, 255), 10);
            dl->AddCircle(ImVec2(sx, y), line28 == i ? 7.0f : 5.0f, lc[i], 10, 2.5f);
            if (ImGui::IsMouseHoveringRect(ImVec2(sx - 12, y - 12), ImVec2(sx + 12, y + 12)) && ImGui::IsMouseClicked(0))
                line28 = i;
        }
        dl->AddText(ImVec2(28, y - 7), IM_COL32(220, 224, 228, 255), ln[i]);
    }
    // "vagon camı": büyük yuvarlak üstlü panel
    float vw = s.x - 60, vh = s.y - 180;
    ImVec2 va(30, 132);
    dl->AddRectFilled(va, ImVec2(va.x + vw, va.y + vh), IM_COL32(22, 26, 32, 255), 18.0f, ImDrawFlags_RoundCornersTop);
    dl->AddRect(va, ImVec2(va.x + vw, va.y + vh), lc[line28], 18.0f, ImDrawFlags_RoundCornersTop, 2.5f);
    View("#v28", tabs[line28], inst, ImVec2(va.x + 8, va.y + 8), ImVec2(vw - 16, vh - 16), IM_COL32(22, 26, 32, 255), 8.0f);
    // alt hat-durum bandı
    char st[96];
    snprintf(st, sizeof st, "%s — SEFER SURESI: %zu DLL duragi  |  KALKIS: 0x%llX",
        ln[line28], inst ? inst->pe.imps.size() : 0ull,
        inst ? (unsigned long long)inst->viewAddr : 0ULL);
    dl->AddText(ImVec2(24, s.y - 40), lc[line28], st);
    HintBar(s.y - 12, s.x, "T8 Metro Agi — hat rengi secili gorunumu belirler");
}

// ---------------------------------------------------------------- T9 (29) Gazete Baskısı
// Gazete Baskısı: açık gazete kâğıdı — manşet, üç sütun, kırmızı bülten damgası.
void RenderShell29(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(244, 239, 226, 255));
    // manşet
    dl->AddText(ImVec2(s.x * 0.5f - 210, 14), IM_COL32(28, 26, 24, 255), "MVP KRONIK");
    dl->AddLine(ImVec2(16, 54), ImVec2(s.x - 16, 54), IM_COL32(28, 26, 24, 255), 3.0f);
    dl->AddLine(ImVec2(16, 58), ImVec2(s.x - 16, 58), IM_COL32(28, 26, 24, 255), 1.2f);
    char dat[96];
    snprintf(dat, sizeof dat, "Sayi: v9-x6  |  KLASIK+40 DUZEN  |  Dosya: %s",
        inst ? inst->name.c_str() : "(yok)");
    dl->AddText(ImVec2(s.x * 0.5f - 190, 40), IM_COL32(90, 86, 80, 255), dat);
    inst = InstanceComboPos(inst, s.x - 320, 34, 150);
    CloseButton(s.x, 28);
    // damga: kırmızı mühür (döndürülmemiş, çift daire)
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    ImVec2 sc(s.x - 130, 96);
    fg->AddCircle(sc, 34, IM_COL32(180, 40, 30, 200), 24, 3.0f);
    fg->AddCircle(sc, 28, IM_COL32(180, 40, 30, 160), 24, 1.6f);
    char ep[24];
    snprintf(ep, sizeof ep, "EP 0x%llX", inst ? (unsigned long long)(inst->mem.base + inst->pe.ep) : 0ULL);
    ImVec2 et = ImGui::CalcTextSize(ep);
    fg->AddText(ImVec2(sc.x - et.x * 0.5f, sc.y - 8), IM_COL32(180, 40, 30, 220), ep);
    fg->AddText(ImVec2(sc.x - 26, sc.y + 6), IM_COL32(180, 40, 30, 180), "SON DAKIKA");
    // 3 sütun: geniş haber + belgeler + ilanlar
    float cw3[3] = { s.x * 0.46f, s.x * 0.28f, s.x * 0.20f };
    float cx = 16, cy = 66, ch = s.y - 104;
    const char* heads[3] = { "SOKUM ANALIZI", "BELGE ODASI", "ILANLAR" };
    int tbs[3] = { UID_TAB_DISASM, UID_TAB_HEX, -1 };
    for (int i = 0; i < 3; i++) {
        float w = cw3[i] - 8;
        dl->AddRectFilled(ImVec2(cx, cy), ImVec2(cx + w, cy + ch), IM_COL32(252, 248, 240, 255), 2.0f);
        dl->AddText(ImVec2(cx + 10, cy + 8), IM_COL32(28, 26, 24, 255), heads[i]);
        dl->AddLine(ImVec2(cx + 10, cy + 28), ImVec2(cx + w - 10, cy + 28), IM_COL32(120, 116, 108, 255), 1.0f);
        if (i < 2) {
            char vid[16];
            snprintf(vid, sizeof vid, "#v29%c", 'a' + i);
            View(vid, tbs[i], inst, ImVec2(cx + 6, cy + 34), ImVec2(w - 12, ch - 42), IM_COL32(252, 248, 240, 245), 8.0f);
        }
        else {
            static int t29 = 0;
            const char* tn[] = { "IMP", "BOL", "DIZ" };
            int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
            t29 = TabStrip("#t29", ImVec2(cx + 6, cy + 34), ImVec2(w - 12, 22), t29, tn, 3,
                IM_COL32(246, 242, 232, 255), IM_COL32(180, 40, 30, 255));
            View("#v29x", tb[t29], inst, ImVec2(cx + 6, cy + 60), ImVec2(w - 12, ch - 68), IM_COL32(252, 248, 240, 245), 6.0f);
        }
        // sütun ayracı: çift dikey çizgi
        if (i < 2) {
            dl->AddLine(ImVec2(cx + w + 3, cy + 4), ImVec2(cx + w + 3, cy + ch - 4), IM_COL32(28, 26, 24, 255), 1.0f);
            dl->AddLine(ImVec2(cx + w + 6, cy + 4), ImVec2(cx + w + 6, cy + ch - 4), IM_COL32(150, 146, 138, 255), 0.8f);
        }
        cx += cw3[i];
    }
    HintBar(s.y - 12, s.x, "T9 Gazete Baskisi — manset + uc sutun + kirmizi muhur");
}

// ---------------------------------------------------------------- T10 (30) Karbon Yarış
// Karbon Yarış: dokulu karbon fiber + çapraz kırmızı şerit + telemetri.
void RenderShell30(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(22, 23, 26, 255));
    // karbon dokusu: 8px damalı kareler, hafif ton farkı
    for (float y = 0; y < s.y; y += 16)
        for (float x = 0; x < s.x; x += 16) {
            bool odd = (((int)(x / 16) + (int)(y / 16)) & 1) != 0;
            dl->AddRectFilled(ImVec2(x, y), ImVec2(x + 16, y + 16), odd ? IM_COL32(28, 29, 33, 255) : IM_COL32(24, 25, 28, 255), 0.0f);
            dl->AddRect(ImVec2(x, y), ImVec2(x + 16, y + 16), IM_COL32(34, 35, 40, 255), 0.0f);
        }
    // sol üst çapraz kırmızı yarış şeritleri
    for (int i = 0; i < 3; i++)
        dl->AddQuadFilled(ImVec2(40 + i * 40, 0), ImVec2(66 + i * 40, 0),
            ImVec2(20 + i * 40, 60), ImVec2(-6 + i * 40, 60), IM_COL32(205, 40, 40, 225));
    dl->AddText(ImVec2(190, 12), IM_COL32(240, 240, 244, 255), "T10 KARBON YARIS");
    dl->AddText(ImVec2(400, 16), IM_COL32(150, 152, 158, 255), "karbon dokulu, telemetri altta");
    inst = InstanceComboPos(inst, 560, 12, 130);
    CloseButton(s.x, 24);
    // ana telemetri panosu: sokum (geniş, hız çizgileriyle)
    float mx = 20, my = 70, mw = s.x * 0.64f, mh = s.y - 150;
    dl->AddRectFilled(ImVec2(mx, my), ImVec2(mx + mw, my + mh), IM_COL32(18, 19, 22, 235), 8.0f);
    dl->AddRect(ImVec2(mx, my), ImVec2(mx + mw, my + mh), IM_COL32(90, 92, 100, 255), 8.0f, 0, 2.0f);
    for (int i = 0; i < 5; i++)
        dl->AddLine(ImVec2(mx + 6, my + 10 + i * 9), ImVec2(mx + 60 + i * 26, my + 10 + i * 9), IM_COL32(205, 40, 40, 120), 2.0f);
    View("#v30", UID_TAB_DISASM, inst, ImVec2(mx + 8, my + 8), ImVec2(mw - 16, mh - 16), IM_COL32(18, 19, 22, 255), 8.0f);
    // sağ "pit board": bellek + yan
    float px = mx + mw + 10, pw = s.x - px - 20;
    dl->AddRectFilled(ImVec2(px, my), ImVec2(px + pw, my + mh * 0.55f), IM_COL32(18, 19, 22, 235), 6.0f);
    dl->AddRect(ImVec2(px, my), ImVec2(px + pw, my + mh * 0.55f), IM_COL32(205, 40, 40, 170), 6.0f, 0, 2.0f);
    dl->AddText(ImVec2(px + 10, my + 8), IM_COL32(205, 40, 40, 255), "PIT: BELLEK");
    View("#v30h", UID_TAB_HEX, inst, ImVec2(px + 6, my + 30), ImVec2(pw - 12, mh * 0.55f - 38), IM_COL32(18, 19, 22, 255), 6.0f);
    static int t30 = 0;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t30 = TabStrip("#t30", ImVec2(px, my + mh * 0.55f + 12), ImVec2(pw, 22), t30, tn, 3,
        IM_COL32(18, 19, 22, 235), IM_COL32(205, 40, 40, 255));
    View("#v30x", tb[t30], inst, ImVec2(px, my + mh * 0.55f + 38), ImVec2(pw, mh - mh * 0.55f - 44), IM_COL32(18, 19, 22, 255), 6.0f);
    // tur süresi bandı: gerçek kare hızı
    char lap[128];
    snprintf(lap, sizeof lap, "FPS %.1f  |  GORUNUM 0x%llX  |  DLL %zu  |  F8 OZELLIK  |  ",
        (double)ImGui::GetIO().Framerate,
        inst ? (unsigned long long)inst->viewAddr : 0ULL,
        inst ? inst->pe.imps.size() : 0ull);
    EMarquee(lap, 20, s.y - 40, s.x - 40, IM_COL32(240, 240, 244, 230), 90.0f);
    HintBar(s.y - 12, s.x, "T10 Karbon Yaris — FPS ve adresler gercek; pit panosu sagda");
}
