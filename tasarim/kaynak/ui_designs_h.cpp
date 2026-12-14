// ui_designs_h.cpp — v9 (x7): ÖZELLİK odaklı seri U11..U20 (tasarım 51..60).
// Mouse parallax, otomatik tur, döner kanal kadranı, karartma kaydırıcısı,
// gerçek veri kanbanı, radar atlayıcı, sürüklenebilir pencere yöneticisi +
// görev çubuğu, panoramik kamera + mini harita, ayna değiştirme, eylem rayı.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <map>

using namespace uides;

static bool HChip(const char* label, ImVec2 pos, ImU32 bg, ImU32 border, ImU32 text,
                  float padX = 10.0f, float h = 24.0f) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 ts = ImGui::CalcTextSize(label);
    float w = ts.x + padX * 2;
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, h * 0.5f);
    dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h), border, h * 0.5f);
    dl->AddText(ImVec2(pos.x + padX, pos.y + (h - ts.y) * 0.5f), text, label);
    return ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + w, pos.y + h)) && ImGui::IsMouseClicked(0);
}

// ---------------------------------------------------------------- U11 (51) Gökyüzü Terası
// ÖZELLİK: fare paralaksı — yıldız/dağ/bulut katmanları fare konumuna göre
// farklı oranlarda kayar (derinlik hissi); paneller sabit kalır.
void RenderShell51(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImGuiIO& io = ImGui::GetIO();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(14, 17, 34, 255), IM_COL32(16, 20, 38, 255),
        IM_COL32(24, 27, 44, 255), IM_COL32(18, 21, 38, 255));
    // fare paralaksı: merkezden sapma
    float mx = (io.MousePos.x - s.x * 0.5f) / s.x;    // -0.5..0.5
    float my = (io.MousePos.y - s.y * 0.5f) / s.y;
    // uzak yıldızlar (k=6)
    for (int i = 0; i < 60; i++) {
        float b = ((i * 7919) % 100) / 100.0f;
        float x = fmodf((float)(i * 173), s.x) - mx * 8.0f;
        float y = fmodf((float)(i * 97), s.y * 0.7f) - my * 4.0f;
        dl->AddCircleFilled(ImVec2(x, y), 0.8f + b, IM_COL32(230, 235, 255, 90 + (int)(b * 90)), 6);
    }
    // ay (k=10)
    dl->AddCircleFilled(ImVec2(s.x * 0.78f - mx * 10.0f, 110 - my * 6.0f), 30, IM_COL32(240, 240, 230, 235), 24);
    dl->AddCircleFilled(ImVec2(s.x * 0.78f - mx * 10.0f - 9, 102 - my * 6.0f), 5, IM_COL32(210, 210, 200, 130), 10);
    // bulut katmanı (k=22)
    for (int i = 0; i < 5; i++) {
        float x = fmodf((float)(i * 331) + (float)ImGui::GetTime() * 6.0f, s.x + 200) - 100 - mx * 22.0f;
        float y = 90 + i * 38 - my * 12.0f;
        dl->AddCircleFilled(ImVec2(x, y), 34 - i * 3, IM_COL32(70, 80, 110, 60), 16);
        dl->AddCircleFilled(ImVec2(x + 30, y + 6), 26 - i * 2, IM_COL32(70, 80, 110, 50), 16);
    }
    // dağ silüeti (k=40) — çift kat
    dl->PathClear();
    dl->PathLineTo(ImVec2(-mx * 40.0f, s.y));
    for (int i = 0; i <= 12; i++) {
        float x = i * s.x / 12.0f - mx * 40.0f;
        float y = s.y * 0.62f + sinf((float)i * 1.7f) * 60.0f - my * 18.0f;
        dl->PathLineTo(ImVec2(x, y));
    }
    dl->PathLineTo(ImVec2(s.x - mx * 40.0f, s.y));
    dl->PathFillConvex(IM_COL32(30, 34, 56, 255));
    dl->PathClear();
    dl->PathLineTo(ImVec2(-mx * 70.0f, s.y));
    for (int i = 0; i <= 8; i++) {
        float x = i * s.x / 8.0f - mx * 70.0f;
        float y = s.y * 0.78f + cosf((float)i * 2.3f) * 48.0f - my * 30.0f;
        dl->PathLineTo(ImVec2(x, y));
    }
    dl->PathLineTo(ImVec2(s.x - mx * 70.0f, s.y));
    dl->PathFillConvex(IM_COL32(20, 23, 38, 255));
    // teras korkuluğu (sabit) + paneller
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 34), IM_COL32(12, 13, 22, 220));
    dl->AddText(ImVec2(16, 8), IM_COL32(190, 200, 230, 255), "U11 GOKYUZU TERASI");
    dl->AddText(ImVec2(200, 12), IM_COL32(120, 128, 160, 255), "fareyi gezdir: arka katmanlar paralaks kayar");
    inst = InstanceComboPos(inst, 520, 8, 130);
    CloseButton(s.x, 24);
    float ptop = s.y * 0.20f, ph = s.y - ptop - 40;
    dl->AddRectFilled(ImVec2(20, ptop), ImVec2(s.x * 0.58f, ptop + ph), IM_COL32(16, 18, 30, 240), 10.0f);
    dl->AddRect(ImVec2(20, ptop), ImVec2(s.x * 0.58f, ptop + ph), IM_COL32(110, 120, 170, 255), 10.0f, 0, 2.0f);
    View("#v51", UID_TAB_DISASM, inst, ImVec2(26, ptop + 6), ImVec2(s.x * 0.58f - 38, ph - 12), IM_COL32(15, 17, 28, 255), 8.0f);
    float rx = s.x * 0.58f + 10, rw = s.x - rx - 20;
    dl->AddRectFilled(ImVec2(rx, ptop), ImVec2(rx + rw, s.y * 0.56f), IM_COL32(16, 18, 30, 240), 8.0f);
    dl->AddRect(ImVec2(rx, ptop), ImVec2(rx + rw, s.y * 0.56f), IM_COL32(110, 120, 170, 255), 8.0f, 0, 1.8f);
    View("#v51h", UID_TAB_HEX, inst, ImVec2(rx + 6, ptop + 6), ImVec2(rw - 12, s.y * 0.56f - ptop - 12), IM_COL32(15, 17, 28, 255), 6.0f);
    static int t51 = 2;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t51 = TabStrip("#t51", ImVec2(rx, s.y * 0.56f + 10), ImVec2(rw, 22), t51, tn, 3,
        IM_COL32(16, 18, 30, 240), IM_COL32(190, 200, 230, 255));
    View("#v51x", tb[t51], inst, ImVec2(rx + 6, s.y * 0.56f + 36), ImVec2(rw - 12, s.y - s.y * 0.56f - 82), IM_COL32(15, 17, 28, 255), 6.0f);
    HintBar(s.y - 12, s.x, "U11 Gokyuzu Terasi — 4 paralaks katman fareyi izler");
}

// ---------------------------------------------------------------- U12 (52) Sunum Sahnesi
// ÖZELLİK: otomatik tur — her 2.5 saniyede bir sonraki görünüme geçer,
// sahte bir spot ışığı vurgular; HERHANGİ bir tıklama/klavye turu durdurur.
void RenderShell52(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(14, 12, 18, 255));
    // sahne zemin ışığı (spot)
    dl->AddTriangleFilled(ImVec2(s.x * 0.5f - 60, -20), ImVec2(s.x * 0.5f + 60, -20),
        ImVec2(s.x * 0.5f, s.y), IM_COL32(255, 240, 200, 12));
    static bool tour52 = true;
    static double next52 = 0.0;
    static int step52 = 0;
    const int tabs[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    const char* names[5] = { "SOKUM", "BELLEK", "IMPORT", "BOLUM", "DIZGE" };
    // tur mantığı: her 2.5 sn ilerle; girdi gelirse durdur
    if (ImGui::IsMouseClicked(0) || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) tour52 = false;
    if (tour52 && ImGui::GetTime() >= next52) {
        step52 = (step52 + 1) % 5;
        next52 = ImGui::GetTime() + 2.5;
    }
    dl->AddText(ImVec2(16, 10), IM_COL32(240, 220, 170, 255), "U12 SUNUM SAHNESI");
    dl->AddText(ImVec2(200, 14), IM_COL32(160, 150, 130, 255),
        tour52 ? "OTOMATIK TUR calisiyor — tikla: durur" : "TUR DURDURULDU — dugmeyle tekrar baslat");
    inst = InstanceComboPos(inst, 560, 10, 130);
    CloseButton(s.x, 24);
    if (!tour52 && HChip("TURU BASLAT", ImVec2(200, 34), IM_COL32(90, 70, 30, 255),
        IM_COL32(240, 200, 90, 255), IM_COL32(255, 246, 210, 255))) {
        tour52 = true; next52 = ImGui::GetTime() + 2.5;
    }
    // sahne: büyük perde (aktif görünüm) + alt "sunum sırası" göstergeleri
    dl->AddRectFilled(ImVec2(60, 60), ImVec2(s.x - 60, s.y - 110), IM_COL32(24, 20, 28, 245), 12.0f);
    dl->AddRect(ImVec2(60, 60), ImVec2(s.x - 60, s.y - 110), IM_COL32(200, 180, 130, 220), 12.0f, 0, 2.4f);
    View("#v52", tabs[step52], inst, ImVec2(66, 66), ImVec2(s.x - 132, s.y - 184), IM_COL32(22, 19, 26, 255), 8.0f);
    dl->AddText(ImVec2(74, 44), IM_COL32(240, 220, 170, 255), names[step52]);
    // ilerleme noktaları (5 slayt)
    float dx = s.x * 0.5f - 60;
    for (int i = 0; i < 5; i++) {
        bool on = (i == step52);
        dl->AddCircleFilled(ImVec2(dx + i * 30, s.y - 80), on ? 6.5f : 4.0f, on ? IM_COL32(240, 200, 90, 255) : IM_COL32(90, 82, 70, 255), 12);
        dl->AddText(ImVec2(dx + i * 30 - 16, s.y - 68), IM_COL32(150, 140, 120, 255), names[i]);
    }
    // tur sayacı çubuğu (dolma animasyonu)
    if (tour52) {
        float t01 = (float)(next52 - ImGui::GetTime()) / 2.5f;
        if (t01 < 0) t01 = 0;
        dl->AddRectFilled(ImVec2(60, s.y - 52), ImVec2(s.x - 60, s.y - 46), IM_COL32(60, 55, 45, 255), 3.0f);
        dl->AddRectFilled(ImVec2(60, s.y - 52), ImVec2(60 + (s.x - 120) * (1.0f - t01), s.y - 46), IM_COL32(240, 200, 90, 255), 3.0f);
    }
    HintBar(s.y - 12, s.x, "U12 Sunum Sahnesi — otomatik tur: 5 gorunum, 2.5 sn'de bir degisir");
}

// ---------------------------------------------------------------- U13 (53) Vintage Radyo
// ÖZELLİK: döner kanal kadranı — büyük düğmeyi sürükle: 6 kilit noktasına
// (5 görünümler + EP) oturur; seçim anında "yayın" göstergesi değişir.
void RenderShell53(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(66, 44, 26, 255), IM_COL32(58, 38, 22, 255),
        IM_COL32(52, 34, 20, 255), IM_COL32(62, 41, 24, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(240, 214, 160, 255), "U13 VINTAGE RADYO");
    dl->AddText(ImVec2(190, 14), IM_COL32(170, 140, 100, 255), "buyuk kadran tut ve cevir: kanal kilitlenir");
    inst = InstanceComboPos(inst, 470, 10, 130);
    CloseButton(s.x, 24);
    // kasa: yatay ahşap radyo + kumaş ızgara
    dl->AddRectFilled(ImVec2(14, 44), ImVec2(s.x * 0.60f, s.y - 44), IM_COL32(80, 54, 30, 255), 12.0f);
    dl->AddRect(ImVec2(14, 44), ImVec2(s.x * 0.60f, s.y - 44), IM_COL32(130, 90, 50, 255), 12.0f, 0, 2.5f);
    // kumaş hoparlör bölümü (üst)
    dl->AddRectFilled(ImVec2(24, 54), ImVec2(s.x * 0.60f - 10, 140), IM_COL32(56, 40, 26, 255), 6.0f);
    for (float x = 30; x < s.x * 0.60f - 16; x += 10)
        dl->AddLine(ImVec2(x, 60), ImVec2(x, 134), IM_COL32(90, 66, 40, 255), 2.0f);
    View("#v53", UID_TAB_DISASM, inst, ImVec2(24, 148), ImVec2(s.x * 0.60f - 48, s.y - 200), IM_COL32(60, 42, 24, 255), 8.0f);
    // SAĞ: dev kadran düğmesi + yayın penceresi
    ImVec2 c(s.x - 190, 220);
    float R = 110;
    static int chan53 = 1;
    const int tabs[6] = { UID_TAB_IMPORTS, UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_SECTIONS, UID_TAB_STRINGS, -1 };
    const char* ch[6] = { "IMP", "SOKUM", "BELLEK", "BOLUM", "DIZGE", "EP GIT" };
    // kadran sürükleme: açı = fare konumundan
    bool hov = ImGui::IsMouseHoveringRect(ImVec2(c.x - R, c.y - R), ImVec2(c.x + R, c.y + R));
    static bool drag53 = false;
    if (hov && ImGui::IsMouseClicked(0)) drag53 = true;
    if (drag53 && !ImGui::IsMouseDown(0)) drag53 = false;
    if (drag53) {
        float ang = atan2f((float)ImGui::GetIO().MousePos.y - c.y, (float)ImGui::GetIO().MousePos.x - c.x) + 1.5708f;
        if (ang < 0) ang += 6.28318f;
        chan53 = (int)(ang / 6.28318f * 6.0f + 0.5f) % 6;
    }
    // kadran çizimi
    dl->AddCircleFilled(c, R, IM_COL32(96, 66, 36, 255), 48);
    dl->AddCircle(c, R, IM_COL32(150, 108, 60, 255), 48, 4.0f);
    dl->AddCircle(c, R * 0.35f, IM_COL32(70, 48, 26, 255), 32, 3.0f);
    for (int i = 0; i < 6; i++) {
        float a = (float)i / 6.0f * 6.28318f - 1.5708f;
        bool on = (i == chan53);
        ImVec2 lp(c.x + cosf(a) * R * 0.8f, c.y + sinf(a) * R * 0.8f);
        dl->AddCircleFilled(lp, on ? 5.0f : 3.0f, on ? IM_COL32(255, 200, 90, 255) : IM_COL32(140, 100, 56, 255), 10);
        dl->AddText(ImVec2(lp.x - 18, lp.y + 8), IM_COL32(220, 190, 140, 255), ch[i]);
    }
    // ibre (yumuşak dönüş)
    static float needle53 = 0.0f;
    float target = (float)chan53 / 6.0f * 6.28318f - 1.5708f;
    float d = target - needle53;
    while (d > 3.14159f) d -= 6.28318f;
    while (d < -3.14159f) d += 6.28318f;
    needle53 += d * 0.25f;
    dl->AddLine(c, ImVec2(c.x + cosf(needle53) * R * 0.7f, c.y + sinf(needle53) * R * 0.7f), IM_COL32(255, 220, 140, 255), 5.0f);
    // EP kanalı: tıklayınca gerçek zıplama
    if (chan53 == 5 && inst && inst->loaded && ImGui::IsMouseClicked(0) && hov)
        MVP_Goto(inst->mem.base + inst->pe.ep, inst);
    // yayın penceresi: seçili kanalın görünümleri
    dl->AddRectFilled(ImVec2(s.x * 0.60f + 8, 44), ImVec2(s.x - 330, s.y - 44), IM_COL32(58, 40, 24, 255), 10.0f);
    dl->AddRect(ImVec2(s.x * 0.60f + 8, 44), ImVec2(s.x - 330, s.y - 44), IM_COL32(140, 100, 56, 255), 10.0f, 0, 2.2f);
    if (chan53 != 5)
        View("#v53x", tabs[chan53], inst, ImVec2(s.x * 0.60f + 14, 50), ImVec2(296, s.y - 104), IM_COL32(58, 40, 24, 255), 6.0f);
    else {
        char ep[64];
        snprintf(ep, sizeof ep, "GIRIS NOKTASI: 0x%llX", inst ? (unsigned long long)(inst->mem.base + inst->pe.ep) : 0ULL);
        dl->AddText(ImVec2(s.x * 0.60f + 20, 70), IM_COL32(255, 200, 90, 255), ep);
        dl->AddText(ImVec2(s.x * 0.60f + 20, 92), IM_COL32(180, 150, 110, 255), "kadran uzerindeki 6. kilide tikla = zipla");
    }
    HintBar(s.y - 12, s.x, "U13 Vintage Radyo — kadran 6 kanala kilitlenir (5 gorunum + EP)");
}

// ---------------------------------------------------------------- U14 (54) Gece Lambası
// ÖZELLİK: karartma kaydırıcısı — soldaki dikey ışık düğmesini sürükle:
// tüm arayüz 0..%70 arasında kararır (sıcak gece tonuyla).
void RenderShell54(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(44, 40, 34, 255), IM_COL32(40, 36, 31, 255),
        IM_COL32(36, 33, 28, 255), IM_COL32(42, 38, 32, 255));
    static float dim54 = 0.0f;
    dl->AddText(ImVec2(60, 10), IM_COL32(255, 214, 150, 255), "U14 GECE LAMBASI");
    dl->AddText(ImVec2(230, 14), IM_COL32(150, 130, 105, 255), "soldaki diyal tokani: ekran kararir (isik seviyesi)");
    inst = InstanceComboPos(inst, 560, 10, 130);
    CloseButton(s.x, 24);
    // ana alan: geniş sokum + sağ bellek/sekmeler
    dl->AddRectFilled(ImVec2(64, 46), ImVec2(s.x * 0.64f, s.y - 44), IM_COL32(54, 48, 40, 245), 8.0f);
    dl->AddRect(ImVec2(64, 46), ImVec2(s.x * 0.64f, s.y - 44), IM_COL32(140, 120, 90, 255), 8.0f, 0, 2.0f);
    View("#v54", UID_TAB_DISASM, inst, ImVec2(70, 52), ImVec2(s.x * 0.64f - 82, s.y - 104), IM_COL32(52, 46, 38, 255), 8.0f);
    float rx = s.x * 0.64f + 8, rw = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 46), ImVec2(rx + rw, s.y * 0.52f), IM_COL32(54, 48, 40, 245), 8.0f);
    dl->AddRect(ImVec2(rx, 46), ImVec2(rx + rw, s.y * 0.52f), IM_COL32(140, 120, 90, 255), 8.0f, 0, 2.0f);
    View("#v54h", UID_TAB_HEX, inst, ImVec2(rx + 6, 52), ImVec2(rw - 12, s.y * 0.52f - 58), IM_COL32(52, 46, 38, 255), 6.0f);
    static int t54 = 2;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t54 = TabStrip("#t54", ImVec2(rx, s.y * 0.52f + 8), ImVec2(rw, 22), t54, tn, 3,
        IM_COL32(54, 48, 40, 245), IM_COL32(255, 214, 150, 255));
    View("#v54x", tb[t54], inst, ImVec2(rx + 6, s.y * 0.52f + 34), ImVec2(rw - 12, s.y - s.y * 0.52f - 84), IM_COL32(52, 46, 38, 255), 6.0f);
    // DİKEY TOKA: karartma rayı (sol)
    float lx = 20, ly0 = 60, ly1 = s.y - 90;
    dl->AddRectFilled(ImVec2(lx - 6, ly0 - 8), ImVec2(lx + 26, ly1 + 8), IM_COL32(60, 54, 46, 255), 14.0f);
    dl->AddLine(ImVec2(lx + 10, ly0), ImVec2(lx + 10, ly1), IM_COL32(90, 80, 65, 255), 4.0f);
    static bool drag54 = false;
    bool hovK = ImGui::IsMouseHoveringRect(ImVec2(lx - 6, ly0 - 8), ImVec2(lx + 26, ly1 + 8));
    if (hovK && ImGui::IsMouseClicked(0)) drag54 = true;
    if (drag54 && !ImGui::IsMouseDown(0)) drag54 = false;
    if (drag54) {
        dim54 = (ImGui::GetIO().MousePos.y - ly0) / (ly1 - ly0);
        if (dim54 < 0) dim54 = 0;
        if (dim54 > 1) dim54 = 1;
    }
    float ky = ly0 + dim54 * (ly1 - ly0);
    dl->AddCircleFilled(ImVec2(lx + 10, ky), 14, IM_COL32(255, 214, 150, 255), 20);
    dl->AddCircle(ImVec2(lx + 10, ky), 17, IM_COL32(120, 100, 70, 255), 20, 2.0f);
    // lamba başı (üst köşe) + ışık halosu karartmayla azalır
    int halo = (int)((1.0f - dim54) * 50);
    dl->AddCircleFilled(ImVec2(lx + 10, 40), 26, IM_COL32(255, 214, 150, 30 + halo), 24);
    dl->AddCircleFilled(ImVec2(lx + 10, 40), 9, IM_COL32(255, 230, 180, 255), 12);
    char pct[24];
    snprintf(pct, sizeof pct, "%%%d", (int)(dim54 * 70));
    dl->AddText(ImVec2(lx - 6, ly1 + 16), IM_COL32(200, 180, 150, 255), pct);
    // karartma katmanı (ön plan, sıcak ton)
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    int a = (int)(dim54 * 178);
    if (a > 0) {
        fg->AddRectFilled(ImVec2(0, 0), s, IM_COL32(18, 10, 4, a));
        if (dim54 < 0.5f)
            fg->AddRectFilled(ImVec2(0, 0), s, IM_COL32(255, 170, 90, (int)(dim54 * 40)));
    }
    HintBar(s.y - 12, s.x, "U14 Gece Lambasi — tokayi indir: tum arayuz kararir");
}

// ---------------------------------------------------------------- U15 (55) Buluntu Panosu
// ÖZELLİK: gerçek veri kanbanı — 3 sütunlu panoda DLL kartları ve bölüm
// kartları GERÇEK isim/boyutlarla; tıkla = ilgili görünüme geç.
void RenderShell55(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(120, 88, 58, 255));
    // mantar pano dokusu (benekler)
    for (int i = 0; i < 120; i++) {
        float x = fmodf((float)(i * 631), s.x), y = fmodf((float)(i * 211), s.y);
        dl->AddCircleFilled(ImVec2(x, y), 1.6f, IM_COL32(100, 72, 46, 255), 6);
    }
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 40), IM_COL32(88, 62, 40, 255));
    dl->AddText(ImVec2(16, 8), IM_COL32(255, 240, 210, 255), "U15 BULUNTU PANOSU");
    dl->AddText(ImVec2(220, 12), IM_COL32(210, 180, 140, 255), "kartlar gercek DLL/bolum isimleri — tikla: gorunume gec");
    inst = InstanceComboPos(inst, 560, 8, 130);
    CloseButton(s.x, 20);
    static int view55 = 1;
    // 3 sütun: DLL'ler | Bölümler | Dizgeler(görünüm)
    const char* cols[3] = { "DLL'LER (import)", "BOLUM YAPISI", "ANLIK GORUNUM" };
    float cw3 = (s.x - 40) / 3;
    for (int c = 0; c < 3; c++) {
        float cx = 16 + c * (cw3 + 4);
        dl->AddRectFilled(ImVec2(cx, 46), ImVec2(cx + cw3, s.y - 130), IM_COL32(168, 130, 88, 235), 4.0f);
        dl->AddRect(ImVec2(cx, 46), ImVec2(cx + cw3, s.y - 130), IM_COL32(90, 64, 40, 255), 4.0f, 0, 2.0f);
        dl->AddText(ImVec2(cx + 10, 52), IM_COL32(70, 46, 26, 255), cols[c]);
        // raptiye
        dl->AddCircleFilled(ImVec2(cx + cw3 - 14, 58), 5, IM_COL32(180, 50, 40, 255), 10);
        if (c == 0 && inst && inst->loaded) {
            // DLL kartları (gerçek)
            float y = 76;
            for (size_t i = 0; i < inst->pe.imps.size() && y < s.y - 170; i++) {
                char card[64];
                snprintf(card, sizeof card, "%s  (%zu fonk)", inst->pe.imps[i].name.c_str(), inst->pe.imps[i].funcs.size());
                dl->AddRectFilled(ImVec2(cx + 8, y), ImVec2(cx + cw3 - 8, y + 30), IM_COL32(248, 240, 220, 245), 3.0f);
                dl->AddRect(ImVec2(cx + 8, y), ImVec2(cx + cw3 - 8, y + 30), IM_COL32(120, 96, 66, 255), 3.0f, 0, 1.2f);
                dl->AddText(ImVec2(cx + 16, y + 7), IM_COL32(60, 44, 26, 255), card);
                if (ImGui::IsMouseHoveringRect(ImVec2(cx + 8, y), ImVec2(cx + cw3 - 8, y + 30)) && ImGui::IsMouseClicked(0))
                    view55 = 2;
                y += 36;
            }
        }
        else if (c == 1 && inst && inst->loaded) {
            // bölüm kartları (gerçek: isim + boyut)
            float y = 76;
            for (auto& sec : inst->pe.secs) {
                if (y > s.y - 170) break;
                char card[64];
                snprintf(card, sizeof card, "%s  +%X  %u KB", sec.name, sec.va, (unsigned)((sec.vSz ? sec.vSz : sec.rawSz) / 1024));
                dl->AddRectFilled(ImVec2(cx + 8, y), ImVec2(cx + cw3 - 8, y + 30), IM_COL32(248, 240, 220, 245), 3.0f);
                dl->AddRect(ImVec2(cx + 8, y), ImVec2(cx + cw3 - 8, y + 30), IM_COL32(120, 96, 66, 255), 3.0f, 0, 1.2f);
                dl->AddText(ImVec2(cx + 16, y + 7), IM_COL32(60, 44, 26, 255), card);
                if (ImGui::IsMouseHoveringRect(ImVec2(cx + 8, y), ImVec2(cx + cw3 - 8, y + 30)) && ImGui::IsMouseClicked(0))
                    MVP_Goto(inst->mem.base + sec.va, inst);
                y += 36;
            }
        }
        else if (c == 2) {
            // anlık görünüm penceresi (kart içinde canlı render)
            View("#v55m", view55 == 0 ? UID_TAB_IMPORTS : view55 == 1 ? UID_TAB_DISASM : UID_TAB_HEX,
                inst, ImVec2(cx + 8, 76), ImVec2(cw3 - 16, s.y - 216), IM_COL32(248, 240, 220, 235), 4.0f);
        }
    }
    // alt bant: dizge + "sekmeler" (tıkla = orta kart)
    dl->AddRectFilled(ImVec2(16, s.y - 122), ImVec2(s.x - 16, s.y - 20), IM_COL32(168, 130, 88, 235), 4.0f);
    dl->AddRect(ImVec2(16, s.y - 122), ImVec2(s.x - 16, s.y - 20), IM_COL32(90, 64, 40, 255), 4.0f, 0, 2.0f);
    if (HChip("KART: IMPORT", ImVec2(26, s.y - 116), IM_COL32(200, 90, 60, 255), IM_COL32(120, 60, 40, 255), IM_COL32(255, 245, 230, 255))) view55 = 0;
    if (HChip("KART: SOKUM", ImVec2(160, s.y - 116), IM_COL32(90, 130, 200, 255), IM_COL32(60, 90, 140, 255), IM_COL32(240, 248, 255, 255))) view55 = 1;
    if (HChip("KART: BELLEK", ImVec2(290, s.y - 116), IM_COL32(90, 160, 120, 255), IM_COL32(50, 110, 80, 255), IM_COL32(240, 255, 245, 255))) view55 = 2;
    View("#v55b", UID_TAB_STRINGS, inst, ImVec2(24, s.y - 88), ImVec2(s.x - 48, 60), IM_COL32(248, 240, 220, 235), 4.0f);
    HintBar(s.y - 12, s.x, "U15 Buluntu Panosu — kanban kartlari gercek DLL/bolum verisi");
}

// ---------------------------------------------------------------- U16 (56) Radar Gezgini
// ÖZELLİK: radar atlayıcı — dairesel tarama; her blip GERÇEK bir bölüm
// (açı = konum, yarıçap = boyut); blip'e tıkla = bölüm başına atla.
void RenderShell56(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(6, 12, 8, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(120, 255, 140, 255), "U16 RADAR GEZGINI");
    dl->AddText(ImVec2(190, 14), IM_COL32(90, 160, 100, 255), "blip'ler gercek bolumler — tikla: zipla");
    inst = InstanceComboPos(inst, 470, 10, 130);
    CloseButton(s.x, 24);
    // radar (sol geniş alan ortası)
    ImVec2 c(s.x * 0.30f, s.y * 0.5f + 20);
    float R = s.y * 0.36f;
    // halkalar + artı hatları
    for (int i = 1; i <= 4; i++)
        dl->AddCircle(c, R * i / 4.0f, IM_COL32(40, 90, 50, 220), 48, 1.4f);
    dl->AddLine(ImVec2(c.x - R, c.y), ImVec2(c.x + R, c.y), IM_COL32(40, 90, 50, 220), 1.4f);
    dl->AddLine(ImVec2(c.x, c.y - R), ImVec2(c.x, c.y + R), IM_COL32(40, 90, 50, 220), 1.4f);
    // dönen süpürme konisi
    float ang = fmodf((float)ImGui::GetTime() * 1.1f, 6.28318f);
    for (int i = 0; i < 14; i++) {
        float a0 = ang - (float)i * 0.05f;
        dl->AddTriangleFilled(c,
            ImVec2(c.x + cosf(a0) * R, c.y + sinf(a0) * R),
            ImVec2(c.x + cosf(a0 - 0.05f) * R, c.y + sinf(a0 - 0.05f) * R),
            IM_COL32(120, 255, 140, 26 - i * 2));
    }
    // blip'ler: gerçek bölümler
    if (inst && inst->loaded) {
        u64 total = inst->mem.data.size() ? inst->mem.data.size() : 1;
        size_t n = inst->pe.secs.size();
        for (size_t i = 0; i < n; i++) {
            auto& sec = inst->pe.secs[i];
            float fa = (float)((double)sec.va / (double)(total ? total : 1)) * 6.28318f;
            float fr = 0.25f + (float)((double)(sec.vSz ? sec.vSz : sec.rawSz) / (double)(total ? total : 1)) * 2.0f;
            if (fr > 0.9f) fr = 0.9f;
            ImVec2 bp(c.x + cosf(fa) * R * fr, c.y + sinf(fa) * R * fr);
            // blip + iz
            dl->AddCircleFilled(bp, 7, IM_COL32(120, 255, 140, 200), 12);
            dl->AddCircle(bp, 7 + fmodf((float)ImGui::GetTime() * 2.0f, 4.0f), IM_COL32(120, 255, 140, 120), 12, 1.4f);
            dl->AddText(ImVec2(bp.x + 10, bp.y - 7), IM_COL32(180, 255, 190, 255), sec.name);
            if (ImGui::IsMouseHoveringRect(ImVec2(bp.x - 10, bp.y - 10), ImVec2(bp.x + 10, bp.y + 10)) && ImGui::IsMouseClicked(0))
                MVP_Goto(inst->mem.base + sec.va, inst);
        }
        // merkez: EP nabzı
        float pulse = 5 + fmodf((float)ImGui::GetTime() * 3.0f, 6.0f);
        dl->AddCircle(c, pulse, IM_COL32(255, 120, 110, 180), 16, 1.8f);
        dl->AddCircleFilled(c, 4, IM_COL32(255, 160, 140, 255), 10);
        dl->AddText(ImVec2(c.x + 8, c.y + 8), IM_COL32(200, 160, 150, 255), "EP");
    }
    // sağ: sokum + bellek
    float rx = s.x * 0.60f + 8, rw = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 46), ImVec2(rx + rw, s.y - 44), IM_COL32(10, 22, 14, 235), 8.0f);
    dl->AddRect(ImVec2(rx, 46), ImVec2(rx + rw, s.y - 44), IM_COL32(60, 140, 75, 255), 8.0f, 0, 1.8f);
    View("#v56", UID_TAB_DISASM, inst, ImVec2(rx + 6, 52), ImVec2(rw - 12, (s.y - 104) * 0.62f), IM_COL32(8, 18, 12, 255), 8.0f);
    static int t56 = 0;
    const char* tn[] = { "BELLEK", "IMP", "BOL", "DIZ" };
    int tb[4] = { UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t56 = TabStrip("#t56", ImVec2(rx + 6, 52 + (s.y - 104) * 0.62f + 6), ImVec2(rw - 12, 22), t56, tn, 4,
        IM_COL32(10, 22, 14, 235), IM_COL32(120, 255, 140, 255));
    View("#v56x", tb[t56], inst, ImVec2(rx + 6, 52 + (s.y - 104) * 0.62f + 32), ImVec2(rw - 12, (s.y - 104) * 0.38f - 40),
        IM_COL32(8, 18, 12, 255), 6.0f);
    HintBar(s.y - 12, s.x, "U16 Radar Gezgini — blip = gercek bolum (aaci=konum, cap=boyut)");
}

// ---------------------------------------------------------------- U17 (57) Masaüstü
// ÖZELLİK: pencere yöneticisi — 5 sürüklenebilir mini pencere (başlık
// çubuğundan), her biri gerçek görünümler; [_] simge durumuna küçült →
// alt görev çubuğuna iner, tıkla = geri gelir.
static std::map<unsigned long long, ImVec2> g_w57Pos;
static bool g_w57Drag = false;
static unsigned long long g_w57DragKey = 0;
static bool g_w57Min[5] = { false, false, false, false, false };

void RenderShell57(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    // masaüstü: teal degrade + desen
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(10, 78, 90, 255), IM_COL32(8, 66, 78, 255),
        IM_COL32(6, 56, 68, 255), IM_COL32(9, 72, 84, 255));
    for (int i = 0; i < 28; i++) {
        float x = fmodf((float)(i * 557), s.x), y = fmodf((float)(i * 311), s.y);
        dl->AddCircleFilled(ImVec2(x, y), 1.3f, IM_COL32(150, 220, 230, 26), 6);
    }
    dl->AddText(ImVec2(16, 10), IM_COL32(200, 245, 250, 255), "U17 MASAUSTU");
    dl->AddText(ImVec2(150, 14), IM_COL32(150, 200, 210, 255), "pencereleri basliktan surukle; [_] gizle, cubuktan geri getir");
    inst = InstanceComboPos(inst, 560, 10, 130);
    CloseButton(s.x, 24);
    const char* titles[5] = { "Sokum", "Bellek", "Importlar", "Bolumler", "Dizgeler" };
    const int tabs[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    ImVec2 defs[5] = { ImVec2(40, 60), ImVec2(560, 60), ImVec2(40, 380), ImVec2(560, 380), ImVec2(300, 220) };
    ImVec2 szs[5] = { ImVec2(460, 300), ImVec2(400, 290), ImVec2(400, 240), ImVec2(400, 240), ImVec2(420, 300) };
    char ids[5][12] = { "#w57a", "#w57b", "#w57c", "#w57d", "#w57e" };
    for (int i = 0; i < 5; i++) {
        if (g_w57Min[i]) continue;
        unsigned long long key = 570000 + i;
        ImVec2 pos = defs[i];
        auto it = g_w57Pos.find(key);
        if (it != g_w57Pos.end()) pos = it->second;
        // pencere gövdesi (arka planda)
        dl->AddRectFilled(ImVec2(pos.x + 2, pos.y + 3), ImVec2(pos.x + szs[i].x + 2, pos.y + szs[i].y + 3), IM_COL32(0, 0, 0, 90), 6.0f);
        dl->AddRectFilled(pos, ImVec2(pos.x + szs[i].x, pos.y + szs[i].y), IM_COL32(200, 216, 220, 250), 6.0f);
        dl->AddRectFilled(pos, ImVec2(pos.x + szs[i].x, pos.y + 24), IM_COL32(16, 120, 140, 255), 6.0f, 1 | 2 | 4);
        // başlık + sürükleme
        dl->AddText(ImVec2(pos.x + 8, pos.y + 4), IM_COL32(240, 250, 252, 255), titles[i]);
        bool hovH = ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + szs[i].x, pos.y + 26));
        if (hovH && ImGui::IsMouseClicked(0) && !g_w57Drag) { g_w57Drag = true; g_w57DragKey = key; }
        if (g_w57Drag && g_w57DragKey == key) {
            if (ImGui::IsMouseDown(0)) {
                pos.x += ImGui::GetIO().MouseDelta.x;
                pos.y += ImGui::GetIO().MouseDelta.y;
                if (pos.x < 0) pos.x = 0;
                if (pos.y < 0) pos.y = 0;
                if (pos.x > s.x - 80) pos.x = s.x - 80;
                if (pos.y > s.y - 60) pos.y = s.y - 60;
                g_w57Pos[key] = pos;
            }
            else g_w57Drag = false;
        }
        // içerik: gerçek görünüm
        View(ids[i], tabs[i], inst, ImVec2(pos.x + 5, pos.y + 27), ImVec2(szs[i].x - 10, szs[i].y - 34), IM_COL32(196, 210, 214, 255), 4.0f);
        // [_] küçültme düğmesi (ön planda)
        if (HChip("[_]", ImVec2(pos.x + szs[i].x - 36, pos.y + 2), IM_COL32(120, 60, 60, 255), IM_COL32(200, 120, 110, 255), IM_COL32(255, 240, 235, 255)))
            g_w57Min[i] = true;
    }
    // görev çubuğu
    dl->AddRectFilled(ImVec2(0, s.y - 34), ImVec2(s.x, s.y), IM_COL32(12, 40, 48, 255));
    float bx = 10;
    for (int i = 0; i < 5; i++) {
        ImU32 bbg = g_w57Min[i] ? IM_COL32(30, 90, 105, 255) : IM_COL32(70, 140, 160, 255);
        if (HChip(titles[i], ImVec2(bx, s.y - 29), bbg, IM_COL32(150, 220, 230, 255), IM_COL32(240, 250, 252, 255)))
            g_w57Min[i] = !g_w57Min[i];
        bx += 110;
    }
    // saat (kare hızı)
    char clk[32];
    snprintf(clk, sizeof clk, "FPS %.0f", (double)ImGui::GetIO().Framerate);
    dl->AddText(ImVec2(s.x - 90, s.y - 23), IM_COL32(180, 230, 240, 255), clk);
    HintBar(s.y - 12, s.x, "U17 Masaustu — 5 suruklenebilir pencere + gorev cubugu");
}

// ---------------------------------------------------------------- U18 (58) Panorama Vadisi
// ÖZELLİK: panoramik kamera — dünya 3x ekran genişliğinde; kenara götür
// fareyi: kamera kayar; mini haritadan tıkla = kamerayı oraya taşı.
void RenderShell58(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    static float cam58 = 0.0f;
    float W = s.x * 3.0f;
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(30, 34, 48, 255), IM_COL32(26, 30, 44, 255),
        IM_COL32(24, 27, 40, 255), IM_COL32(28, 32, 46, 255));
    // dünya (kamera-göreli çizim): tepeler
    for (int layer = 0; layer < 2; layer++) {
        float off = cam58 * (layer ? 0.7f : 1.0f);
        dl->PathClear();
        dl->PathLineTo(ImVec2(0, s.y));
        for (int i = 0; i <= 40; i++) {
            float wx = i * W / 40.0f - off;
            float sxp = wx; // kamera zaten ofsetli: ekran koordinatına çevir
            float y = s.y * (layer ? 0.55f : 0.72f) + sinf((float)i * 1.1f + layer) * 70.0f;
            if (sxp > -60 && sxp < s.x + 60) dl->PathLineTo(ImVec2(sxp, y));
        }
        dl->PathLineTo(ImVec2(s.x, s.y));
        dl->PathFillConvex(layer ? IM_COL32(36, 42, 64, 255) : IM_COL32(22, 26, 40, 255));
    }
    // kamera kenar kaydırma
    ImGuiIO& io = ImGui::GetIO();
    if (io.MousePos.x > s.x - 70) cam58 += 340.0f * io.DeltaTime;
    if (io.MousePos.x < 70) cam58 -= 340.0f * io.DeltaTime;
    if (cam58 < 0) cam58 = 0;
    if (cam58 > W - s.x) cam58 = W - s.x;
    // başlık
    dl->AddText(ImVec2(16, 10), IM_COL32(190, 210, 255, 255), "U18 PANORAMA VADISI");
    dl->AddText(ImVec2(220, 14), IM_COL32(130, 145, 190, 255), "kenara gotur fareyi: kamera kayar; mini haritaya tikla");
    inst = InstanceComboPos(inst, 560, 10, 130);
    CloseButton(s.x, 24);
    // dünya-uzayında görünümler: ekran = dunyaX - cam58
    const int tabs[4] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_STRINGS };
    const char* nm[4] = { "SOKUM ODASI", "BELLEK KOYU", "IMPORT LIMANI", "DIZGE BAHCESI" };
    float wxs[4] = { 60, 800, 1540, 2100 };
    ImVec2 wsz(560, s.y * 0.5f);
    for (int i = 0; i < 4; i++) {
        float sx = wxs[i] - cam58;
        if (sx > s.x || sx + wsz.x < 0) continue;   // ekran dışı
        float sy = 90 + (i % 2) * 60;
        dl->AddRectFilled(ImVec2(sx, sy), ImVec2(sx + wsz.x, sy + wsz.y), IM_COL32(24, 28, 44, 245), 10.0f);
        dl->AddRect(ImVec2(sx, sy), ImVec2(sx + wsz.x, sy + wsz.y), IM_COL32(110, 130, 200, 255), 10.0f, 0, 2.2f);
        dl->AddText(ImVec2(sx + 12, sy + 8), IM_COL32(190, 210, 255, 255), nm[i]);
        char vid[12];
        snprintf(vid, sizeof vid, "#v58%d", i);
        View(vid, tabs[i], inst, ImVec2(sx + 6, sy + 30), ImVec2(wsz.x - 12, wsz.y - 40), IM_COL32(22, 26, 40, 255), 6.0f);
    }
    // dünya kilometre taşları (zeminde işaretler)
    for (int i = 0; i < 12; i++) {
        float wx = i * W / 12.0f;
        float sx = wx - cam58;
        if (sx < 0 || sx > s.x) continue;
        dl->AddLine(ImVec2(sx, s.y - 60), ImVec2(sx, s.y - 40), IM_COL32(90, 100, 150, 255), 2.0f);
        char km[16];
        snprintf(km, sizeof km, "km%d", i);
        dl->AddText(ImVec2(sx - 12, s.y - 38), IM_COL32(120, 130, 170, 255), km);
    }
    // MİNİ HARİTA: alt sağ — kamerayı tıkla taşı
    ImVec2 ma(s.x - 220, s.y - 80);
    ImVec2 mb(ma.x + 200, ma.y + 44);
    dl->AddRectFilled(ma, mb, IM_COL32(14, 16, 28, 235), 4.0f);
    dl->AddRect(ma, mb, IM_COL32(90, 100, 150, 255), 4.0f, 0, 1.4f);
    for (int i = 0; i < 4; i++) {
        float mx = ma.x + wxs[i] / W * 200.0f;
        dl->AddRectFilled(ImVec2(mx, ma.y + 16), ImVec2(mx + 18, ma.y + 28), IM_COL32(110, 130, 200, 255), 2.0f);
    }
    // kamera çerçevesi
    float cx = ma.x + cam58 / (W - s.x) * (200.0f - 200.0f * s.x / W);
    float fw = 200.0f * s.x / W;
    dl->AddRect(ImVec2(cx, ma.y + 6), ImVec2(cx + fw, ma.y + 38), IM_COL32(255, 230, 140, 255), 3.0f, 0, 1.6f);
    if (ImGui::IsMouseHoveringRect(ma, mb) && ImGui::IsMouseClicked(0)) {
        float t = (ImGui::GetIO().MousePos.x - ma.x - fw * 0.5f) / (200.0f - fw);
        cam58 = t * (W - s.x);
        if (cam58 < 0) cam58 = 0;
        if (cam58 > W - s.x) cam58 = W - s.x;
    }
    dl->AddText(ImVec2(ma.x + 6, ma.y + 2), IM_COL32(150, 160, 200, 255), "mini harita");
    HintBar(s.y - 12, s.x, "U18 Panorama Vadisi — kenar kaydirma + tiklanabilir mini harita");
}

// ---------------------------------------------------------------- U19 (59) Ayna Salonu
// ÖZELLİK: ayna değiştirme — üstte gerçek görünüm, altta "yansıması"
// (ikinci gerçek görünüm); TAKAS düğmesi ikisini anında yer değiştirir;
// yansıma bandında titreşim efekti var.
void RenderShell59(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(20, 22, 30, 255), IM_COL32(17, 19, 26, 255),
        IM_COL32(15, 16, 22, 255), IM_COL32(19, 21, 28, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(200, 220, 255, 255), "U19 AYNA SALONU");
    dl->AddText(ImVec2(200, 14), IM_COL32(120, 135, 180, 255), "takas: ust ve alt gorunum yer degistirir");
    inst = InstanceComboPos(inst, 520, 10, 130);
    CloseButton(s.x, 24);
    static int a59 = 0, b59 = 1;   // üst: DISASM, alt: HEX
    const int tabs[4] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_STRINGS };
    const char* nm[4] = { "SOKUM", "BELLEK", "IMPORT", "DIZGE" };
    // çerçeve seçicileri (üst için 4 hap)
    float hx = 16;
    for (int i = 0; i < 4; i++) {
        bool on = (a59 == i);
        if (HChip(nm[i], ImVec2(hx, 38), on ? IM_COL32(70, 90, 160, 255) : IM_COL32(40, 45, 62, 255),
            IM_COL32(120, 140, 220, 255), IM_COL32(230, 236, 252, 255), 8, 20)) a59 = i;
        hx += 86;
    }
    // AYNA: üst (gerçek)
    float mw = s.x * 0.66f, mx = (s.x - mw) * 0.5f;
    float mtop = 68, mh = (s.y - mtop - 46) * 0.5f - 6;
    dl->AddRectFilled(ImVec2(mx, mtop), ImVec2(mx + mw, mtop + mh), IM_COL32(28, 31, 42, 245), 10.0f, ImDrawFlags_RoundCornersTop);
    dl->AddRect(ImVec2(mx, mtop), ImVec2(mx + mw, mtop + mh), IM_COL32(140, 160, 230, 255), 10.0f, ImDrawFlags_RoundCornersTop, 2.4f);
    View("#v59a", tabs[a59], inst, ImVec2(mx + 8, mtop + 8), ImVec2(mw - 16, mh - 16), IM_COL32(28, 31, 42, 255), 8.0f);
    // ayna çizgisi + yansıma (ikinci gerçek görünüm, hafif kırpılmış)
    float ry = mtop + mh + 4;
    dl->AddRectFilled(ImVec2(mx, ry), ImVec2(mx + mw, ry + mh), IM_COL32(22, 24, 34, 245), 10.0f, ImDrawFlags_RoundCornersBottom);
    dl->AddRect(ImVec2(mx, ry), ImVec2(mx + mw, ry + mh), IM_COL32(90, 105, 170, 255), 10.0f, ImDrawFlags_RoundCornersBottom, 2.0f);
    // yansıma shimmer: yatay kayan soluk çizgiler
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    float sh = fmodf((float)ImGui::GetTime() * 50.0f, 120.0f);
    for (int i = 0; i < 4; i++) {
        float yy = ry + 10 + i * (mh - 20) / 3.0f;
        fg->AddLine(ImVec2(mx + sh + i * 40, yy), ImVec2(mx + sh + i * 40 + 60, yy), IM_COL32(180, 200, 255, 26), 2.0f);
    }
    View("#v59b", tabs[b59], inst, ImVec2(mx + 8, ry + 8), ImVec2(mw - 16, mh - 16), IM_COL32(22, 24, 34, 255), 8.0f);
    // TAKAS düğmesi + alt etiket seçici
    if (HChip("TAKAS ET (yer degistir)", ImVec2(mx + 8, s.y - 44), IM_COL32(70, 90, 160, 255),
        IM_COL32(180, 200, 255, 255), IM_COL32(255, 255, 255, 255))) {
        int t = a59; a59 = b59; b59 = t;
    }
    hx = mx + 240;
    for (int i = 0; i < 4; i++) {
        bool on = (b59 == i);
        if (HChip(nm[i], ImVec2(hx, s.y - 44), on ? IM_COL32(60, 76, 130, 255) : IM_COL32(36, 40, 55, 255),
            IM_COL32(100, 118, 190, 255), IM_COL32(200, 210, 240, 255), 8, 20)) b59 = i;
        hx += 86;
    }
    // sağ sütun: sabit bölüm listesi
    float rx = mx + mw + 10, rw = s.x - rx - 14;
    dl->AddRectFilled(ImVec2(rx, mtop), ImVec2(rx + rw, s.y - 46), IM_COL32(28, 31, 42, 245), 8.0f);
    dl->AddRect(ImVec2(rx, mtop), ImVec2(rx + rw, s.y - 46), IM_COL32(140, 160, 230, 200), 8.0f, 0, 1.8f);
    dl->AddText(ImVec2(rx + 8, mtop + 8), IM_COL32(200, 220, 255, 255), "BOLUM YANSIMASI");
    if (inst && inst->loaded) {
        float y = mtop + 30;
        for (auto& sec : inst->pe.secs) {
            if (y > s.y - 80) break;
            char li[48];
            snprintf(li, sizeof li, "%s  +%X", sec.name, sec.va);
            dl->AddText(ImVec2(rx + 10, y), IM_COL32(160, 175, 220, 255), li);
            if (ImGui::IsMouseHoveringRect(ImVec2(rx + 8, y - 3), ImVec2(rx + rw - 8, y + 16)) && ImGui::IsMouseClicked(0))
                MVP_Goto(inst->mem.base + sec.va, inst);
            y += 20;
        }
    }
    HintBar(s.y - 12, s.x, "U19 Ayna Salonu — iki canli gorunum + tek dugumle takas");
}

// ---------------------------------------------------------------- U20 (60) Komuta Kürsüsü
// ÖZELLİK: eylem rayı — soldaki 8 hızlı eylem düğmesi GERÇEK iş yapar
// (EP'ye git, .text'e git, son bölüm, ±0x100, görünüm sekmeleri);
// basınca "basıldı" flaşı yanar.
void RenderShell60(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(26, 28, 32, 255), IM_COL32(23, 25, 28, 255),
        IM_COL32(20, 22, 25, 255), IM_COL32(25, 27, 30, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(255, 200, 90, 255), "U20 KOMUTA KURSUSU");
    dl->AddText(ImVec2(200, 14), IM_COL32(160, 150, 120, 255), "soldaki eylem rayi: hepsi gercek islem yapar");
    inst = InstanceComboPos(inst, 540, 10, 130);
    CloseButton(s.x, 24);
    static double flashUntil = 0.0;
    static char flashLbl[48] = "";
    // eylem rayı: 8 düğme
    struct Act { const char* lbl; int kind; };  // kind: 0 ep 1 text 2 sonbolum 3 +100 4 -100 5 imp 6 diz 7 bellek
    Act acts[8] = { { "EP'YE GIT", 0 }, { ".TEXT'E GIT", 1 }, { "SON BOLUM", 2 }, { "+0x100", 3 },
                    { "-0x100", 4 }, { "IMPORT AC", 5 }, { "DIZGELER", 6 }, { "BELLEK", 7 } };
    float ay = 56;
    for (int i = 0; i < 8; i++) {
        ImU32 bg = IM_COL32(56, 48, 28, 255);
        bool flash = (double)ImGui::GetTime() < flashUntil && strcmp(flashLbl, acts[i].lbl) == 0;
        if (flash) bg = IM_COL32(160, 120, 40, 255);
        if (HChip(acts[i].lbl, ImVec2(14, ay), bg, IM_COL32(255, 200, 90, 200), IM_COL32(255, 240, 200, 255)) && inst && inst->loaded) {
            strncpy(flashLbl, acts[i].lbl, 47);
            flashUntil = ImGui::GetTime() + 0.6;
            switch (acts[i].kind) {
            case 0: MVP_Goto(inst->mem.base + inst->pe.ep, inst); break;
            case 1: {
                u64 a = inst->mem.base;
                for (auto& sec : inst->pe.secs) if (strstr(sec.name, "text")) { a = inst->mem.base + sec.va; break; }
                MVP_Goto(a, inst);
                break; }
            case 2: if (!inst->pe.secs.empty()) MVP_Goto(inst->mem.base + inst->pe.secs.back().va, inst); break;
            case 3: MVP_Goto(inst->viewAddr + 0x100, inst); break;
            case 4: MVP_Goto(inst->viewAddr - 0x100, inst); break;
            default: break;   // 5-7: alt panel sekmesi (asagida)
            }
        }
        ay += 40;
    }
    static int tab60 = 0;
    const char* tn[] = { "IMPORT", "DIZGE", "BELLEK", "BOLUM" };
    const int tb[4] = { UID_TAB_IMPORTS, UID_TAB_STRINGS, UID_TAB_HEX, UID_TAB_SECTIONS };
    // "IMPORT AC"/"DIZGELER"/"BELLEK" eylemleri alt panel sekmesini degistirsin:
    if (flashUntil > ImGui::GetTime()) {
        if (strcmp(flashLbl, "IMPORT AC") == 0) tab60 = 0;
        else if (strcmp(flashLbl, "DIZGELER") == 0) tab60 = 1;
        else if (strcmp(flashLbl, "BELLEK") == 0) tab60 = 2;
    }
    // ana sahne: sokum (geniş) + alt panel
    dl->AddRectFilled(ImVec2(160, 46), ImVec2(s.x - 16, s.y * 0.60f), IM_COL32(34, 30, 24, 245), 10.0f);
    dl->AddRect(ImVec2(160, 46), ImVec2(s.x - 16, s.y * 0.60f), IM_COL32(200, 160, 70, 220), 10.0f, 0, 2.2f);
    // kürsü ahşap damarları
    for (float x = 170; x < s.x - 26; x += 90)
        dl->AddLine(ImVec2(x, 52), ImVec2(x + 60, s.y * 0.60f - 8), IM_COL32(60, 50, 34, 160), 3.0f);
    View("#v60", UID_TAB_DISASM, inst, ImVec2(166, 52), ImVec2(s.x - 182, s.y * 0.60f - 60), IM_COL32(32, 28, 22, 255), 8.0f);
    dl->AddRectFilled(ImVec2(160, s.y * 0.60f + 8), ImVec2(s.x - 16, s.y - 44), IM_COL32(34, 30, 24, 245), 8.0f);
    dl->AddRect(ImVec2(160, s.y * 0.60f + 8), ImVec2(s.x - 16, s.y - 44), IM_COL32(200, 160, 70, 200), 8.0f, 0, 2.0f);
    tab60 = TabStrip("#t60", ImVec2(166, s.y * 0.60f + 12), ImVec2(s.x - 182, 24), tab60, tn, 4,
        IM_COL32(34, 30, 24, 245), IM_COL32(255, 200, 90, 255));
    View("#v60x", tb[tab60], inst, ImVec2(166, s.y * 0.60f + 40), ImVec2(s.x - 182, s.y - s.y * 0.60f - 88),
        IM_COL32(32, 28, 22, 255), 6.0f);
    // son eylem göstergesi (kürsü lambası)
    if (flashUntil > (double)ImGui::GetTime()) {
        dl->AddCircleFilled(ImVec2(130, 50), 6, IM_COL32(255, 200, 90, 255), 12);
        dl->AddText(ImVec2(14, s.y - 60), IM_COL32(255, 220, 140, 255), flashLbl);
    }
    else dl->AddCircle(ImVec2(130, 50), 6, IM_COL32(120, 100, 50, 255), 12, 1.6f);
    HintBar(s.y - 12, s.x, "U60 Komuta Kursesu — 8 hizli eylem: EP/bolum/adim/sekme (gercek)");
}
