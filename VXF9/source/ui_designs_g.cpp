// ui_designs_g.cpp — v9 (x7): ÖZELLİK odaklı yeni seri U1..U10 (tasarım 41..50).
// Her kabuk YENİ BİR ETKİLEŞİM getirir: düzen kaydırıcısı, tıklanabilir ısı
// haritası, adres kaydırıcısı, komut satırı, hover bilgi kartları, radyal
// tekerlek, z-döngülü kart yığını, geri/ileri geçmiş, kadrant büyütme,
// basamaklı adres panosu. Hepsi gerçek örnek verisinden beslenir.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

using namespace uides;

// ---------------------------------------------------------------- yerel yardımcılar
static bool GChip(const char* label, ImVec2 pos, ImU32 bg, ImU32 border, ImU32 text,
                  float padX = 10.0f, float h = 24.0f) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 ts = ImGui::CalcTextSize(label);
    float w = ts.x + padX * 2;
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, h * 0.5f);
    dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h), border, h * 0.5f);
    dl->AddText(ImVec2(pos.x + padX, pos.y + (h - ts.y) * 0.5f), text, label);
    return ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + w, pos.y + h)) && ImGui::IsMouseClicked(0);
}

// Yatay sürükleme rayı: parmaklık (track) + tutamak. Sürükleme sırasında
// 0..1 arası kesir döner. Aynı anda tek aktif sürükleme (global static).
static bool g_gDragActive = false;
static float DragFrac(ImVec2 pos, ImVec2 size, float frac, ImU32 trackCol, ImU32 knobCol) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 e(pos.x + size.x, pos.y + size.y);
    dl->AddRectFilled(pos, e, trackCol, size.y * 0.5f);
    float hx = pos.x + frac * (size.x - size.y);
    dl->AddCircleFilled(ImVec2(hx + size.y * 0.5f, pos.y + size.y * 0.5f), size.y * 0.72f, knobCol, 16);
    dl->AddCircle(ImVec2(hx + size.y * 0.5f, pos.y + size.y * 0.5f), size.y * 0.85f, IM_COL32(255, 255, 255, 90), 16, 1.6f);
    bool hov = ImGui::IsMouseHoveringRect(ImVec2(hx, pos.y - 6), ImVec2(hx + size.y, e.y + 6));
    if (hov && ImGui::IsMouseClicked(0)) g_gDragActive = true;
    if (g_gDragActive && !ImGui::IsMouseDown(0)) g_gDragActive = false;
    if (g_gDragActive) {
        frac = (io.MousePos.x - pos.x - size.y * 0.5f) / (size.x - size.y);
        if (frac < 0) frac = 0;
        if (frac > 1) frac = 1;
    }
    return frac;
}

// Uçuşan kart (hover bilgisi): kutu + başlık + 2 satır gerçek veri.
static void HoverCard(ImVec2 at, const char* title, const char* l1, const char* l2) {
    ImVec2 t1 = ImGui::CalcTextSize(title), s1 = ImGui::CalcTextSize(l1), s2 = ImGui::CalcTextSize(l2);
    float w = t1.x; if (s1.x > w) w = s1.x; if (s2.x > w) w = s2.x;
    w += 20;
    if (at.x + w > ImGui::GetIO().DisplaySize.x - 8) at.x = ImGui::GetIO().DisplaySize.x - w - 8;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(at, ImVec2(at.x + w, at.y + 62), IM_COL32(250, 248, 242, 250), 6.0f);
    dl->AddRect(at, ImVec2(at.x + w, at.y + 62), IM_COL32(150, 90, 56, 255), 6.0f, 0, 1.8f);
    dl->AddRectFilled(at, ImVec2(at.x + w, at.y + 22), IM_COL32(200, 90, 56, 255), 6.0f, 1 | 2);
    dl->AddText(ImVec2(at.x + 10, at.y + 4), IM_COL32(255, 250, 244, 255), title);
    dl->AddText(ImVec2(at.x + 10, at.y + 28), IM_COL32(60, 55, 48, 255), l1);
    dl->AddText(ImVec2(at.x + 10, at.y + 44), IM_COL32(60, 55, 48, 255), l2);
}

// Bölüm bulma: adresi içeren gerçek bölüm adı.
static void SecOf(InstanceInfo* inst, u64 addr, char* out, size_t outSz) {
    snprintf(out, outSz, "-");
    if (!inst || !inst->loaded) return;
    for (auto& s : inst->pe.secs)
        if (addr >= inst->mem.base + s.va && addr < inst->mem.base + s.va + (s.vSz ? s.vSz : s.rawSz)) {
            snprintf(out, outSz, "%s", s.name);
            return;
        }
}

// ---------------------------------------------------------------- U1 (41) Denge Atölyesi
// ÖZELLİK: düzen kaydırıcısı — alttaki ışığı sürükle, sol/sağ panel oranı
// 0.25..0.75 arasında canlı değişir (yerleşim anında yeniden hesaplanır).
void RenderShell41(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(44, 32, 22, 255), IM_COL32(38, 28, 19, 255),
        IM_COL32(34, 25, 17, 255), IM_COL32(41, 30, 21, 255));
    static float frac41 = 0.5f;
    float lw = s.x * (0.25f + frac41 * 0.5f);
    dl->AddText(ImVec2(16, 10), IM_COL32(232, 206, 160, 255), "U1 Denge Atolyesi");
    dl->AddText(ImVec2(200, 14), IM_COL32(160, 140, 110, 255), "alttaki denge cubugunu surukle — panel orani canli degisir");
    inst = InstanceComboPos(inst, 560, 10, 130);
    CloseButton(s.x, 24);
    // sol: sokum (ahşap masa)
    dl->AddRectFilled(ImVec2(14, 48), ImVec2(14 + lw, s.y - 92), IM_COL32(52, 38, 26, 235), 8.0f);
    dl->AddRect(ImVec2(14, 48), ImVec2(14 + lw, s.y - 92), IM_COL32(120, 92, 60, 255), 8.0f, 0, 2.2f);
    View("#v41", UID_TAB_DISASM, inst, ImVec2(20, 54), ImVec2(lw - 12, s.y - 152), IM_COL32(48, 35, 24, 255), 8.0f);
    // sağ: bellek + yan sekmeler
    float rx = 14 + lw + 8, rw = s.x - rx - 14;
    dl->AddRectFilled(ImVec2(rx, 48), ImVec2(rx + rw, s.y * 0.5f), IM_COL32(52, 38, 26, 235), 8.0f);
    dl->AddRect(ImVec2(rx, 48), ImVec2(rx + rw, s.y * 0.5f), IM_COL32(120, 92, 60, 255), 8.0f, 0, 2.0f);
    View("#v41h", UID_TAB_HEX, inst, ImVec2(rx + 6, 54), ImVec2(rw - 12, s.y * 0.5f - 60), IM_COL32(48, 35, 24, 255), 6.0f);
    static int t41 = 2;
    const char* tn[] = { "IMPORT", "BOLUM", "DIZGE" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t41 = TabStrip("#t41", ImVec2(rx, s.y * 0.5f + 8), ImVec2(rw, 24), t41, tn, 3,
        IM_COL32(52, 38, 26, 235), IM_COL32(232, 206, 160, 255));
    View("#v41x", tb[t41], inst, ImVec2(rx + 6, s.y * 0.5f + 36), ImVec2(rw - 12, s.y - s.y * 0.5f - 132),
        IM_COL32(48, 35, 24, 255), 6.0f);
    // DENGECİK: alttaki sürükleme rayı
    float tw = s.x * 0.5f;
    ImVec2 tp((s.x - tw) * 0.5f, s.y - 66);
    frac41 = DragFrac(tp, ImVec2(tw, 22), frac41, IM_COL32(70, 52, 34, 255), IM_COL32(232, 206, 160, 255));
    char pct[32];
    snprintf(pct, sizeof pct, "sol panel: %%%d", (int)(25 + frac41 * 50));
    dl->AddText(ImVec2(tp.x, s.y - 86), IM_COL32(180, 160, 130, 255), "DUZEN DENGE CUBUGU");
    dl->AddText(ImVec2(tp.x + tw - 110, s.y - 86), IM_COL32(180, 160, 130, 255), pct);
    HintBar(s.y - 12, s.x, "U1 Denge Atolyesi — cubugu surukle: yerlesim canli morph");
}

// ---------------------------------------------------------------- U2 (42) Isı Haritası
// ÖZELLİK: tıklanabilir ısı haritası — 16x16 hücre, her biri gerçek
// bellekten örneklenen ortalama bayt değerine göre renk alır; tıkla = o
// adrese atla. Hover = hücre adresi gösterilir.
void RenderShell42(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(12, 8, 8, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(255, 160, 70, 255), "U2 ISI HARITASI");
    dl->AddText(ImVec2(180, 14), IM_COL32(170, 110, 90, 255), "her hucre gercek bayt ortalamasi — tikla: zipla");
    inst = InstanceComboPos(inst, 520, 10, 130);
    CloseButton(s.x, 24);
    // sol: sokum + alt bellek
    dl->AddRectFilled(ImVec2(14, 48), ImVec2(s.x * 0.58f, s.y - 44), IM_COL32(26, 16, 14, 235), 6.0f);
    dl->AddRect(ImVec2(14, 48), ImVec2(s.x * 0.58f, s.y - 44), IM_COL32(120, 60, 40, 255), 6.0f, 0, 2.0f);
    View("#v42", UID_TAB_DISASM, inst, ImVec2(20, 54), ImVec2(s.x * 0.58f - 32, (s.y - 44 - 54) * 0.62f), IM_COL32(24, 14, 12, 255), 8.0f);
    View("#v42h", UID_TAB_HEX, inst, ImVec2(20, 54 + (s.y - 98) * 0.62f + 8), ImVec2(s.x * 0.58f - 32, (s.y - 98) * 0.38f - 16),
        IM_COL32(24, 14, 12, 255), 6.0f);
    // sağ: ısı haritası ızgarası
    float gx = s.x * 0.58f + 12, gw = s.x - gx - 16, gh = gw;   // kare
    if (54 + gh > s.y - 44) gh = s.y - 44 - 54;
    dl->AddRectFilled(ImVec2(gx - 4, 44), ImVec2(gx + gw + 4, 54 + gh + 4), IM_COL32(26, 16, 14, 235), 4.0f);
    float cw = gw / 16.0f, chh = gh / 16.0f;
    u64 total = inst && !inst->mem.data.empty() ? inst->mem.data.size() : 0;
    char hoverTxt[80] = "";
    for (int r = 0; r < 16; r++)
        for (int c = 0; c < 16; c++) {
            int idx = r * 16 + c;
            float v = 0;
            if (total) {
                u64 cellAddr = (u64)((float)idx / 256.0f * (float)total);
                int n = 0;
                for (int k = 0; k < 32 && cellAddr + k < total; k++) { v += inst->mem.data[cellAddr + k]; n++; }
                if (n) v /= n * 255.0f;
            }
            // termal renk: siyah -> kirmizi -> sari -> beyaz
            ImU32 col;
            if (v < 0.35f) col = IM_COL32(20 + (int)(v / 0.35f * 120), 10, 10, 255);
            else if (v < 0.7f) { float t = (v - 0.35f) / 0.35f; col = IM_COL32(140, (int)(t * 110), 10, 255); }
            else { float t = (v - 0.7f) / 0.3f; col = IM_COL32(255, 160 + (int)(t * 95), 60 + (int)(t * 195), 255); }
            ImVec2 a(gx + c * cw, 54 + r * chh), b(a.x + cw - 1, a.y + chh - 1);
            dl->AddRectFilled(a, b, col, 1.0f);
            if (ImGui::IsMouseHoveringRect(a, b)) {
                u64 cellAddr = total ? inst->mem.base + (u64)((float)idx / 256.0f * (float)total) : 0;
                snprintf(hoverTxt, sizeof hoverTxt, "hucre %d  ->  0x%llX", idx, (unsigned long long)cellAddr);
                if (ImGui::IsMouseClicked(0) && total)
                    MVP_Goto(inst->mem.base + (u64)((float)idx / 256.0f * (float)total), inst);
            }
        }
    if (hoverTxt[0]) dl->AddText(ImVec2(gx, s.y - 74), IM_COL32(255, 210, 140, 255), hoverTxt);
    dl->AddText(ImVec2(gx, s.y - 56), IM_COL32(150, 100, 80, 255), "sicak = yuksek ortalama bayt degeri");
    static int t42 = 0;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t42 = TabStrip("#t42", ImVec2(gx, 54 + gh + 10), ImVec2(gw, 22), t42, tn, 3,
        IM_COL32(26, 16, 14, 235), IM_COL32(255, 160, 70, 255));
    View("#v42x", tb[t42], inst, ImVec2(gx + 4, 54 + gh + 36), ImVec2(gw - 8, s.y - 54 - gh - 44),
        IM_COL32(24, 14, 12, 255), 5.0f);
    HintBar(s.y - 12, s.x, "U2 Isi Haritasi — 256 hucre gercek bellek ortalamasi; tikla = atla");
}

// ---------------------------------------------------------------- U3 (43) Kaydırıcı Kurgu
// ÖZELLİK: adres kaydırıcısı — tüm dosyayı gösteren cetvel; tutamağı
// sürükle, görünüm adresi CANLI kayar (bırakınca geçmişe yazılır).
void RenderShell43(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(16, 17, 20, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(120, 200, 255, 255), "U3 KAYDIRICI KURGU ODASI");
    dl->AddText(ImVec2(280, 14), IM_COL32(110, 125, 145, 255), "cetveli surukle: tum gorunumler canli kayar");
    inst = InstanceComboPos(inst, 560, 10, 130);
    CloseButton(s.x, 24);
    // CETVEL: tüm görüntü = genişlik; bölüm başları gerçek konumlarında
    float ry = 40, rh = 64, rx0 = 16, rw = s.x - 32;
    dl->AddRectFilled(ImVec2(rx0, ry), ImVec2(rx0 + rw, ry + rh), IM_COL32(24, 26, 30, 255), 4.0f);
    u64 total = inst && !inst->mem.data.empty() ? inst->mem.data.size() : 0;
    if (inst && total)
        for (auto& sec : inst->pe.secs) {
            float x = rx0 + ((float)sec.va / (float)total) * rw;
            if (x > rx0 + 4 && x < rx0 + rw - 4) {
                dl->AddLine(ImVec2(x, ry + 4), ImVec2(x, ry + rh - 18), IM_COL32(80, 160, 220, 200), 2.0f);
                dl->AddText(ImVec2(x + 3, ry + rh - 16), IM_COL32(140, 180, 220, 255), sec.name);
            }
        }
    // 0.25 aralıklı işaretler
    for (int i = 0; i <= 8; i++) {
        float x = rx0 + rw * i / 8.0f;
        dl->AddLine(ImVec2(x, ry + rh - 26), ImVec2(x, ry + rh - 20), IM_COL32(90, 96, 110, 255), 1.2f);
    }
    // tutamak: görünüm adresi konumu
    float frac = inst && total ? (float)(inst->viewAddr - inst->mem.base) / (float)total : 0.0f;
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    frac = DragFrac(ImVec2(rx0 + 8, ry + rh * 0.5f - 11), ImVec2(rw - 16, 22), frac,
        IM_COL32(34, 38, 44, 255), IM_COL32(120, 200, 255, 255));
    // sürüklerken canlı adres (geçmiş yazmadan), bırakınca MVP_Goto
    static bool wasDragging43 = false;
    bool dragging = g_gDragActive;
    if (dragging && inst && total) {
        inst->viewAddr = inst->mem.base + (u64)(frac * (float)total);
        inst->selAddr = inst->viewAddr;
    }
    if (wasDragging43 && !dragging && inst && total)
        MVP_Goto(inst->viewAddr, inst);
    wasDragging43 = dragging;
    char ad[40];
    snprintf(ad, sizeof ad, "0x%llX", inst ? (unsigned long long)inst->viewAddr : 0ULL);
    dl->AddText(ImVec2(rx0 + rw * frac - 24, ry + 6), IM_COL32(160, 220, 255, 255), ad);
    // alt: geniş sokum + sağ sütun
    dl->AddRectFilled(ImVec2(16, 116), ImVec2(s.x * 0.64f, s.y - 44), IM_COL32(22, 24, 28, 235), 6.0f);
    dl->AddRect(ImVec2(16, 116), ImVec2(s.x * 0.64f, s.y - 44), IM_COL32(70, 120, 170, 255), 6.0f, 0, 1.8f);
    View("#v43", UID_TAB_DISASM, inst, ImVec2(22, 122), ImVec2(s.x * 0.64f - 34, s.y - 172), IM_COL32(20, 22, 26, 255), 8.0f);
    float rx = s.x * 0.64f + 8, rw2 = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 116), ImVec2(rx + rw2, s.y * 0.52f), IM_COL32(22, 24, 28, 235), 6.0f);
    dl->AddRect(ImVec2(rx, 116), ImVec2(rx + rw2, s.y * 0.52f), IM_COL32(70, 120, 170, 255), 6.0f, 0, 1.8f);
    View("#v43h", UID_TAB_HEX, inst, ImVec2(rx + 6, 122), ImVec2(rw2 - 12, s.y * 0.52f - 130), IM_COL32(20, 22, 26, 255), 6.0f);
    static int t43 = 0;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t43 = TabStrip("#t43", ImVec2(rx, s.y * 0.52f + 8), ImVec2(rw2, 22), t43, tn, 3,
        IM_COL32(22, 24, 28, 235), IM_COL32(120, 200, 255, 255));
    View("#v43x", tb[t43], inst, ImVec2(rx + 6, s.y * 0.52f + 34), ImVec2(rw2 - 12, s.y - s.y * 0.52f - 84),
        IM_COL32(20, 22, 26, 255), 6.0f);
    HintBar(s.y - 12, s.x, "U3 Kurgu Odasi — cetvel tutamagi: canli adres kaydirma (surukle/birak)");
}

// ---------------------------------------------------------------- U4 (44) Komut Feneri
// ÖZELLİK: komut satırı — "0x401000", "ep", "sec .text", "imp", "diz",
// "help" yaz Enter'a bas: gerçek eylem gerçekleşir. Cevap günlüğü altında.
void RenderShell44(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(24, 26, 34, 255), IM_COL32(20, 22, 29, 255),
        IM_COL32(18, 20, 26, 255), IM_COL32(23, 25, 32, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(130, 220, 180, 255), "U4 KOMUT FENERI");
    dl->AddText(ImVec2(200, 14), IM_COL32(120, 130, 150, 255), "kutuya yaz + Enter: 0xadres | ep | sec .ad | imp | diz | help");
    inst = InstanceComboPos(inst, 640, 10, 130);
    CloseButton(s.x, 24);
    // komut penceresi (üstte, fener tarzı yuvarlak kutu)
    static char buf44[72] = "";
    static char log44[3][96] = { "komut bekleniyor — help", "", "" };
    ImGui::SetNextWindowPos(ImVec2(s.x * 0.5f - 260, 42));
    ImGui::SetNextWindowSize(ImVec2(520, 92));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(30, 33, 42, 245));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f);
    ImGui::Begin("#u4cmd", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    ImGui::TextColored(ImVec4(0.51f, 0.86f, 0.71f, 1), ">");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(440);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(38, 42, 52, 255));
    if (ImGui::InputText("##u4in", buf44, sizeof buf44, ImGuiInputTextFlags_EnterReturnsTrue)) {
        std::string cmd = buf44;
        if (!cmd.empty()) {
            char resp[96] = "?";
            if (cmd.rfind("0x", 0) == 0 || (cmd[0] >= '0' && cmd[0] <= '9')) {
                u64 a = strtoull(cmd.c_str(), nullptr, 0);
                if (inst && inst->loaded) { MVP_Goto(a, inst); snprintf(resp, sizeof resp, "ziplandi: 0x%llX", (unsigned long long)a); }
                else snprintf(resp, sizeof resp, "ornek yok");
            }
            else if (cmd == "ep") {
                if (inst && inst->loaded) { MVP_Goto(inst->mem.base + inst->pe.ep, inst); snprintf(resp, sizeof resp, "giris noktasi: 0x%llX", (unsigned long long)(inst->mem.base + inst->pe.ep)); }
                else snprintf(resp, sizeof resp, "ornek yok");
            }
            else if (cmd.rfind("sec ", 0) == 0) {
                std::string want = cmd.substr(4);
                bool found = false;
                if (inst && inst->loaded)
                    for (auto& sec : inst->pe.secs)
                        if (want == sec.name) { MVP_Goto(inst->mem.base + sec.va, inst); snprintf(resp, sizeof resp, "%s basi: 0x%llX", sec.name, (unsigned long long)(inst->mem.base + sec.va)); found = true; break; }
                if (!found) snprintf(resp, sizeof resp, "bolum yok: %s", want.c_str());
            }
            else if (cmd == "imp" || cmd == "import") snprintf(resp, sizeof resp, "import listesi alt panelde");
            else if (cmd == "diz" || cmd == "str") snprintf(resp, sizeof resp, "dizgeler alt panelde");
            else if (cmd == "help") snprintf(resp, sizeof resp, "0xADRES | ep | sec .ad | imp | diz");
            else snprintf(resp, sizeof resp, "bilinmeyen: %s", cmd.c_str());
            log44[2][0] = 0; strncpy(log44[2], log44[1], 95);
            log44[1][0] = 0; strncpy(log44[1], log44[0], 95);
            strncpy(log44[0], resp, 95);
            buf44[0] = 0;
        }
    }
    ImGui::PopStyleColor();
    for (int i = 0; i < 3; i++)
        if (log44[i][0]) ImGui::TextDisabled("  %s", log44[i]);
    ImGui::End();
    // ana alan: sokum + alt yan panel
    dl->AddRectFilled(ImVec2(14, 146), ImVec2(s.x * 0.66f, s.y - 44), IM_COL32(26, 28, 36, 235), 8.0f);
    dl->AddRect(ImVec2(14, 146), ImVec2(s.x * 0.66f, s.y - 44), IM_COL32(80, 170, 140, 255), 8.0f, 0, 1.8f);
    View("#v44", UID_TAB_DISASM, inst, ImVec2(20, 152), ImVec2(s.x * 0.66f - 32, s.y - 202), IM_COL32(24, 26, 33, 255), 8.0f);
    float rx = s.x * 0.66f + 8, rw2 = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 146), ImVec2(rx + rw2, s.y - 44), IM_COL32(26, 28, 36, 235), 8.0f);
    dl->AddRect(ImVec2(rx, 146), ImVec2(rx + rw2, s.y - 44), IM_COL32(80, 170, 140, 255), 8.0f, 0, 1.8f);
    static int t44 = 0;
    const char* tn[] = { "BELLEK", "IMP", "BOL", "DIZ" };
    int tb[4] = { UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t44 = TabStrip("#t44", ImVec2(rx + 6, 150), ImVec2(rw2 - 12, 24), t44, tn, 4,
        IM_COL32(26, 28, 36, 235), IM_COL32(130, 220, 180, 255));
    View("#v44x", tb[t44], inst, ImVec2(rx + 6, 180), ImVec2(rw2 - 12, s.y - 234), IM_COL32(24, 26, 33, 255), 6.0f);
    HintBar(s.y - 12, s.x, "U4 Komut Feneri — gercek komut isleyici: adres/ep/bolum/sekme");
}

// ---------------------------------------------------------------- U5 (45) Sözlük İndeksi
// ÖZELLİK: hover bilgi kartları — etiket çiplerinin üzerine gel: o adresin
// gerçek bölümü, tabana uzaklığı ve EP'ye göre deltası kart olarak açılır.
void RenderShell45(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(242, 236, 222, 255));
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 44), IM_COL32(60, 90, 120, 255));
    dl->AddText(ImVec2(16, 8), IM_COL32(255, 252, 245, 255), "U5 SOZLUK INDEKSI");
    dl->AddText(ImVec2(200, 12), IM_COL32(214, 226, 238, 255), "c iplerin ustune gel: bilgi karti acilir");
    inst = InstanceComboPos(inst, 520, 8, 130);
    CloseButton(s.x, 22);
    // merkez: sokum (kitap sayfası)
    dl->AddRectFilled(ImVec2(16, 56), ImVec2(s.x * 0.62f, s.y - 44), IM_COL32(255, 253, 248, 255), 3.0f);
    dl->AddRect(ImVec2(16, 56), ImVec2(s.x * 0.62f, s.y - 44), IM_COL32(60, 90, 120, 200), 3.0f, 0, 1.6f);
    View("#v45", UID_TAB_DISASM, inst, ImVec2(22, 62), ImVec2(s.x * 0.62f - 34, s.y - 110), IM_COL32(255, 253, 248, 235), 8.0f);
    // sağ: bellek (indeks kartı) + altında çip bulutu
    float rx = s.x * 0.62f + 8, rw2 = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 56), ImVec2(rx + rw2, s.y * 0.5f), IM_COL32(255, 253, 248, 255), 3.0f);
    dl->AddRect(ImVec2(rx, 56), ImVec2(rx + rw2, s.y * 0.5f), IM_COL32(60, 90, 120, 200), 3.0f, 0, 1.6f);
    View("#v45h", UID_TAB_HEX, inst, ImVec2(rx + 6, 62), ImVec2(rw2 - 12, s.y * 0.5f - 68), IM_COL32(255, 253, 248, 235), 6.0f);
    dl->AddRectFilled(ImVec2(rx, s.y * 0.5f + 8), ImVec2(rx + rw2, s.y - 44), IM_COL32(248, 244, 234, 255), 3.0f);
    dl->AddRect(ImVec2(rx, s.y * 0.5f + 8), ImVec2(rx + rw2, s.y - 44), IM_COL32(160, 150, 120, 200), 3.0f, 0, 1.4f);
    dl->AddText(ImVec2(rx + 8, s.y * 0.5f + 14), IM_COL32(60, 90, 120, 255), "ETIKETLER (gercek adresler — uzerine gel)");
    // çipler: bölüm başları + EP + görünüm adresi (gerçek)
    struct Chip { u64 addr; char label[20]; };
    static Chip chips[10];
    int nCh = 0;
    if (inst && inst->loaded) {
        snprintf(chips[nCh].label, 20, "GIRIS 0x%llX", (unsigned long long)(inst->mem.base + inst->pe.ep));
        chips[nCh++].addr = inst->mem.base + inst->pe.ep;
        for (size_t i = 0; i < inst->pe.secs.size() && nCh < 9; i++) {
            snprintf(chips[nCh].label, 20, "%s", inst->pe.secs[i].name);
            chips[nCh++].addr = inst->mem.base + inst->pe.secs[i].va;
        }
        snprintf(chips[nCh].label, 20, "GORUNUM"); chips[nCh++].addr = inst->viewAddr;
    }
    bool anyHover = false;
    float cy = s.y * 0.5f + 38, cx = rx + 10;
    for (int i = 0; i < nCh; i++) {
        ImVec2 ts = ImGui::CalcTextSize(chips[i].label);
        if (cx + ts.x + 20 > rx + rw2 - 8) { cx = rx + 10; cy += 32; }
        ImVec2 a(cx, cy), b(cx + ts.x + 20, cy + 26);
        dl->AddRectFilled(a, b, IM_COL32(60, 90, 120, 235), 4.0f);
        dl->AddText(ImVec2(a.x + 10, a.y + 5), IM_COL32(255, 252, 245, 255), chips[i].label);
        if (ImGui::IsMouseHoveringRect(a, b)) {
            anyHover = true;
            char t1[48], sec[16], l1[64], l2[64];
            snprintf(t1, sizeof t1, "0x%llX", (unsigned long long)chips[i].addr);
            SecOf(inst, chips[i].addr, sec, sizeof sec);
            snprintf(l1, sizeof l1, "bolum: %s   |   taban +%llX", sec, (unsigned long long)(chips[i].addr - (inst ? inst->mem.base : 0)));
            snprintf(l2, sizeof l2, "giris noktasina %+" "lld bayt", (long long)(chips[i].addr - (inst ? inst->mem.base + inst->pe.ep : 0)));
            HoverCard(ImVec2(ImGui::GetIO().MousePos.x + 14, cy - 70), t1, l1, l2);
        }
        cx = b.x + 8;
    }
    (void)anyHover;
    // yan sekmeler alta (sol geniş alan içinde alt şerit)
    static int t45 = 2;
    const char* tn[] = { "IMP", "BOL", "DIZ" };
    int tb[3] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t45 = TabStrip("#t45", ImVec2(22, s.y - 100), ImVec2(s.x * 0.62f - 34, 22), t45, tn, 3,
        IM_COL32(248, 244, 234, 255), IM_COL32(200, 90, 56, 255));
    View("#v45x", tb[t45], inst, ImVec2(22, s.y - 74), ImVec2(s.x * 0.62f - 34, 50), IM_COL32(255, 253, 248, 235), 4.0f);
    HintBar(s.y - 12, s.x, "U5 Sozluk Indeksi — hover kartlari gercek bolum/EP verisiyle");
}

// ---------------------------------------------------------------- U6 (46) Tekerlek
// ÖZELLİK: radyal menü — sağdaki direksiyonun 6 dilimine tıkla: sekme
// değişir veya EP'ye atlar. Hover'da dilim parlar.
void RenderShell46(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(20, 21, 24, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(255, 150, 60, 255), "U6 TEKERLEK");
    dl->AddText(ImVec2(140, 14), IM_COL32(130, 135, 145, 255), "dilimlere tikla: 5 gorunum + EP'ye git");
    inst = InstanceComboPos(inst, 430, 10, 130);
    CloseButton(s.x, 24);
    static int act46 = 1;   // aktif görünüm: 0 imp 1 sokum 2 bellek 3 bolum 4 dizge
    // tekerlek: sağda büyük daire
    ImVec2 c(s.x - 200, s.y * 0.5f + 20);
    float R = 150;
    const char* lbl[6] = { "IMPORT", "SOKUM", "BELLEK", "BOLUM", "DIZGE", "EP'YE GIT" };
    int act[6] = { UID_TAB_IMPORTS, UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_SECTIONS, UID_TAB_STRINGS, -1 };
    for (int i = 0; i < 6; i++) {
        float a0 = (float)i / 6.0f * 6.28318f - 1.5708f;
        float a1 = (float)(i + 1) / 6.0f * 6.28318f - 1.5708f;
        // hit-test için orta açı noktası
        float am = (a0 + a1) * 0.5f;
        ImVec2 hp(c.x + cosf(am) * R * 0.6f, c.y + sinf(am) * R * 0.6f);
        bool hov = ImGui::IsMouseHoveringRect(ImVec2(c.x - R, c.y - R), ImVec2(c.x + R, c.y + R)) &&
                   (ImGui::GetIO().MousePos.x - c.x) * (ImGui::GetIO().MousePos.x - c.x) +
                   (ImGui::GetIO().MousePos.y - c.y) * (ImGui::GetIO().MousePos.y - c.y) < R * R;
        ImU32 col = (i < 5 && act46 == i) ? IM_COL32(255, 150, 60, 235)
            : (hov ? IM_COL32(90, 95, 105, 235) : IM_COL32(46, 49, 55, 235));
        dl->PathArcTo(c, R, a0 + 0.03f, a1 - 0.03f, 24);
        dl->PathLineTo(c);
        dl->PathFillConvex(col);
        // etiket: dilim ortasında
        ImVec2 lp(c.x + cosf(am) * R * 0.7f, c.y + sinf(am) * R * 0.7f);
        ImVec2 ts = ImGui::CalcTextSize(lbl[i]);
        dl->AddText(ImVec2(lp.x - ts.x * 0.5f, lp.y - ts.y * 0.5f), IM_COL32(245, 240, 232, 255), lbl[i]);
        // tıklama: dilime en yakın açıyı bul
        if (hov && ImGui::IsMouseClicked(0)) {
            float mx = (float)ImGui::GetIO().MousePos.x - c.x, my = (float)ImGui::GetIO().MousePos.y - c.y;
            float ang = atan2f(my, mx) + 1.5708f; if (ang < 0) ang += 6.28318f;
            int sel = (int)(ang / 6.28318f * 6.0f) % 6;
            if (act[sel] >= 0) { act46 = sel; }
            else if (inst && inst->loaded) MVP_Goto(inst->mem.base + inst->pe.ep, inst);
        }
    }
    dl->AddCircleFilled(c, 26, IM_COL32(24, 25, 28, 255), 24);
    dl->AddCircle(c, 26, IM_COL32(255, 150, 60, 255), 24, 3.0f);
    dl->AddCircle(c, R, IM_COL32(70, 74, 82, 255), 48, 2.0f);
    // sol: aktif görünüm (büyük)
    const char* hn[6] = { "#v46i", "#v46", "#v46h", "#v46s", "#v46g", "#v46" };
    dl->AddRectFilled(ImVec2(14, 46), ImVec2(s.x - 430, s.y - 44), IM_COL32(28, 29, 33, 235), 8.0f);
    dl->AddRect(ImVec2(14, 46), ImVec2(s.x - 430, s.y - 44), IM_COL32(255, 150, 60, 170), 8.0f, 0, 2.0f);
    View(hn[act46], act[act46], inst, ImVec2(20, 52), ImVec2(s.x - 444, s.y - 104), IM_COL32(26, 27, 30, 255), 8.0f);
    HintBar(s.y - 12, s.x, "U6 Tekerlek — 6 dilimli radyal secici (5 gorunum + EP)");
}

// ---------------------------------------------------------------- U7 (47) Karanlık Oda
// ÖZELLİK: z-döngülü kart yığını — destedeki en öndeki kart canlı görünüm;
// "degistir" düğmesine bas: arka kart öne döner (5 kart rotasyonu).
void RenderShell47(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(30, 8, 8, 255), IM_COL32(24, 6, 6, 255),
        IM_COL32(20, 5, 5, 255), IM_COL32(27, 7, 7, 255));
    // karanlık oda kırmızı şeridi
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 34), IM_COL32(120, 20, 20, 120));
    dl->AddText(ImVec2(16, 8), IM_COL32(255, 120, 110, 255), "U7 KARANLIK ODA");
    dl->AddText(ImVec2(200, 12), IM_COL32(180, 90, 85, 255), "kart destesi — degistir: ardaki one gelir");
    inst = InstanceComboPos(inst, 470, 8, 130);
    CloseButton(s.x, 17);
    static int order47[5] = { 1, 0, 2, 3, 4 };   // önden arkaya: UID_TAB_* sırası
    const char* names[5] = { "SOKUM", "BELLEK", "IMPORT", "BOLUM", "DIZGE" };
    const int tabs[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    // merkez: yığın (5 kart, her biri 16px kaydırılmış)
    float cw = s.x * 0.56f, chh = s.y * 0.62f;
    float cx = (s.x - cw) * 0.5f, cy = 78;
    // arkadan öne çiz (arka kartlar koyu + başlık seridi)
    for (int k = 4; k >= 1; k--) {
        int t = order47[k];
        ImVec2 a(cx + k * 16, cy + k * 12), b(a.x + cw, a.y + chh);
        dl->AddRectFilled(a, b, IM_COL32(36, 14, 14, 235), 4.0f);
        dl->AddRect(a, b, IM_COL32(90, 40, 38, 255), 4.0f, 0, 1.4f);
        dl->AddRectFilled(a, ImVec2(b.x, a.y + 22), IM_COL32(70, 26, 24, 255), 4.0f, 1 | 2);
        dl->AddText(ImVec2(a.x + 10, a.y + 4), IM_COL32(200, 120, 110, 255), names[t]);
        // karta tıkla = öne getir
        if (k <= 2 && ImGui::IsMouseHoveringRect(a, ImVec2(b.x, a.y + 30)) && ImGui::IsMouseClicked(0)) {
            int v = order47[k];
            for (int m = k; m > 0; m--) order47[m] = order47[m - 1];
            order47[0] = v;
        }
    }
    // en öndeki kart: canlı görünüm
    {
        int t = order47[0];
        ImVec2 a(cx, cy), b(a.x + cw, a.y + chh);
        dl->AddRectFilled(a, b, IM_COL32(50, 20, 18, 245), 4.0f);
        dl->AddRect(a, b, IM_COL32(255, 110, 100, 200), 4.0f, 0, 2.0f);
        dl->AddRectFilled(a, ImVec2(b.x, a.y + 22), IM_COL32(140, 40, 34, 255), 4.0f, 1 | 2);
        dl->AddText(ImVec2(a.x + 10, a.y + 4), IM_COL32(255, 210, 200, 255), names[t]);
        View("#v47", tabs[t], inst, ImVec2(a.x + 6, a.y + 26), ImVec2(cw - 12, chh - 32), IM_COL32(50, 20, 18, 255), 6.0f);
    }
    // desteyi değiştir düğmesi
    if (GChip("DEGISTIR (kart degistir)", ImVec2(cx, cy + chh + 14), IM_COL32(140, 40, 34, 255),
        IM_COL32(255, 110, 100, 255), IM_COL32(255, 230, 220, 255))) {
        int v = order47[4];
        for (int m = 4; m > 0; m--) order47[m] = order47[m - 1];
        order47[0] = v;
    }
    char info[64];
    snprintf(info, sizeof info, "ondeki kart: %s  |  destede 5 kart (gercek gorunumler)", names[order47[0]]);
    dl->AddText(ImVec2(cx + 240, cy + chh + 20), IM_COL32(200, 120, 110, 255), info);
    HintBar(s.y - 12, s.x, "U7 Karanlik Oda — kart destesi z-dongusu (karta tikla / degistir)");
}

// ---------------------------------------------------------------- U8 (48) Gezgin
// ÖZELLİK: geri/ileri geçmişi — görünümler arası tüm adres değişimleri
// gerçek geçmişe yazılır; ‹ › düğmeleri arasında gezin, çiplerle atla.
void RenderShell48(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(38, 42, 50, 255));
    // tarayıcı kromu
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 70), IM_COL32(52, 58, 68, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(200, 215, 240, 255), "U8 GEZGIN");
    inst = InstanceComboPos(inst, 560, 8, 130);
    CloseButton(s.x, 24);
    // geçmiş: statik vektör — her adres değişiminde push
    static std::vector<u64> hist48;
    static int hpos48 = -1;
    u64 cur = inst ? inst->viewAddr : 0;
    if (hpos48 < 0) { hist48.clear(); hist48.push_back(cur); hpos48 = 0; }
    else if ((size_t)hpos48 >= hist48.size() || hist48[hpos48] != cur) {
        if ((size_t)(hpos48 + 1) < hist48.size()) hist48.resize(hpos48 + 1);
        hist48.push_back(cur);
        if (hist48.size() > 64) hist48.erase(hist48.begin());
        hpos48 = (int)hist48.size() - 1;
    }
    // ‹ › düğmeleri
    bool canBack = hpos48 > 0, canFwd = (size_t)(hpos48 + 1) < hist48.size();
    if (GChip("<  geri", ImVec2(16, 40), canBack ? IM_COL32(70, 120, 200, 255) : IM_COL32(60, 64, 72, 255),
        IM_COL32(150, 170, 220, 255), IM_COL32(240, 244, 252, 255)) && canBack) {
        hpos48--;
        MVP_Goto(hist48[hpos48], inst);
    }
    if (GChip("ileri  >", ImVec2(110, 40), canFwd ? IM_COL32(70, 120, 200, 255) : IM_COL32(60, 64, 72, 255),
        IM_COL32(150, 170, 220, 255), IM_COL32(240, 244, 252, 255)) && canFwd) {
        hpos48++;
        MVP_Goto(hist48[hpos48], inst);
    }
    // adres çubuğu (salt okunur görünümlü) + geçmiş çipleri
    char ab[40];
    snprintf(ab, sizeof ab, "  0x%llX", (unsigned long long)cur);
    dl->AddRectFilled(ImVec2(200, 38), ImVec2(s.x - 180, 64), IM_COL32(38, 42, 50, 255), 13.0f);
    dl->AddRect(ImVec2(200, 38), ImVec2(s.x - 180, 64), IM_COL32(80, 86, 98, 255), 13.0f, 0, 1.4f);
    dl->AddText(ImVec2(210, 44), IM_COL32(210, 220, 240, 255), ab);
    int n = (int)hist48.size();
    int st = n > 8 ? n - 8 : 0;
    float hx = 16;
    for (int i = st; i < n; i++) {
        char hc[18];
        snprintf(hc, sizeof hc, "0x%llX", (unsigned long long)hist48[i]);
        ImVec2 a(hx, s.y - 40), e(hx + 86, s.y - 16);
        bool curH = (i == hpos48);
        dl->AddRectFilled(a, e, curH ? IM_COL32(70, 120, 200, 255) : IM_COL32(52, 58, 68, 255), 4.0f);
        dl->AddText(ImVec2(a.x + 6, a.y + 4), curH ? IM_COL32(255, 255, 255, 255) : IM_COL32(170, 180, 200, 255), hc);
        if (ImGui::IsMouseHoveringRect(a, e) && ImGui::IsMouseClicked(0) && i != hpos48) {
            hpos48 = i;
            MVP_Goto(hist48[i], inst);
        }
        hx += 94;
    }
    // içerik: sokum + sağ sekmeler
    dl->AddRectFilled(ImVec2(14, 82), ImVec2(s.x * 0.64f, s.y - 52), IM_COL32(44, 48, 56, 255), 6.0f);
    dl->AddRect(ImVec2(14, 82), ImVec2(s.x * 0.64f, s.y - 52), IM_COL32(90, 100, 120, 255), 6.0f, 0, 1.8f);
    View("#v48", UID_TAB_DISASM, inst, ImVec2(20, 88), ImVec2(s.x * 0.64f - 32, s.y - 146), IM_COL32(44, 48, 56, 255), 8.0f);
    float rx = s.x * 0.64f + 8, rw2 = s.x - rx - 16;
    static int t48 = 1;
    const char* tn[] = { "IMP", "BOL", "DIZ", "BELLEK" };
    int tb[4] = { UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS, UID_TAB_HEX };
    t48 = TabStrip("#t48", ImVec2(rx, 82), ImVec2(rw2, 24), t48, tn, 4,
        IM_COL32(44, 48, 56, 255), IM_COL32(120, 170, 240, 255));
    View("#v48x", tb[t48], inst, ImVec2(rx, 112), ImVec2(rw2, s.y - 174), IM_COL32(44, 48, 56, 255), 6.0f);
    HintBar(s.y - 12, s.x, "U8 Gezgin — gercek geri/ileri: her adres degisimi gecmise yazilir");
}

// ---------------------------------------------------------------- U9 (49) Gözetim Duvarı
// ÖZELLİK: kadrant büyütme — 4 kamera karesinden birinin köşe düğmesine
// bas: tam ekran olur, diğerleri ince şeride iner; tekrar bas: geri.
void RenderShell49(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(10, 12, 10, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(120, 230, 120, 255), "U9 GOZETIM DUVARI");
    dl->AddText(ImVec2(210, 14), IM_COL32(90, 130, 90, 255), "kadrant koselerindeki [+] dugmesi: tam ekran");
    inst = InstanceComboPos(inst, 540, 10, 130);
    CloseButton(s.x, 24);
    static int exp49 = -1;   // büyütülmüş kadrant (-1 = hepsini göster)
    const char* names[4] = { "KAM-1 SOKUM", "KAM-2 BELLEK", "KAM-3 IMPORT", "KAM-4 PANEL" };
    const int tabs[4] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS };
    // tarama çizgisi animasyonu (güvenlik duvarı hissi)
    float scanY = fmodf((float)ImGui::GetTime() * 40.0f, s.y);
    dl->AddLine(ImVec2(0, scanY), ImVec2(s.x, scanY), IM_COL32(120, 230, 120, 28), 2.0f);
    float top = 46, bot = s.y - 40, left = 14, right = s.x - 14;
    float gw = (right - left - 6) / 2, gh = (bot - top - 6) / 2;
    char ids[4][12] = { "#v49a", "#v49b", "#v49c", "#v49d" };
    for (int q = 0; q < 4; q++) {
        ImVec2 a, sz;
        if (exp49 == q) { a = ImVec2(left, top); sz = ImVec2(right - left, bot - top); }
        else if (exp49 == -1) { a = ImVec2(left + (q % 2) * (gw + 6), top + (q / 2) * (gh + 6)); sz = ImVec2(gw, gh); }
        else { a = ImVec2(left + (q % 2) * (gw + 6), exp49 == 0 || exp49 == 1 ? bot - 26 : top); sz = ImVec2(gw, 26); }
        if (exp49 != -1 && q != exp49) {
            // şerit modu: başlık + tıkla = büyüt
            ImVec2 b(a.x + sz.x, a.y + 26);
            dl->AddRectFilled(a, b, IM_COL32(22, 28, 22, 255), 3.0f);
            dl->AddRect(a, b, IM_COL32(60, 110, 60, 255), 3.0f, 0, 1.4f);
            dl->AddText(ImVec2(a.x + 10, a.y + 5), IM_COL32(120, 230, 120, 255), names[q]);
            if (ImGui::IsMouseHoveringRect(a, b) && ImGui::IsMouseClicked(0)) exp49 = q;
            continue;
        }
        ImVec2 b(a.x + sz.x, a.y + sz.y);
        dl->AddRectFilled(a, b, IM_COL32(16, 22, 16, 245), 4.0f);
        dl->AddRect(a, b, IM_COL32(70, 130, 70, 255), 4.0f, 0, 1.8f);
        dl->AddText(ImVec2(a.x + 10, a.y + 6), IM_COL32(140, 240, 140, 255), names[q]);
        // REC noktası
        dl->AddCircleFilled(ImVec2(b.x - 60, a.y + 14), 4, IM_COL32(220, 60, 50, 255), 10);
        dl->AddText(ImVec2(b.x - 50, a.y + 7), IM_COL32(180, 200, 180, 255), "KAYIT");
        View(ids[q], tabs[q], inst, ImVec2(a.x + 6, a.y + 26), ImVec2(sz.x - 12, sz.y - 32), IM_COL32(14, 18, 14, 255), 5.0f);
        // [+] / [geri] köşe düğmesi
        const char* btn = (exp49 == q) ? "[ geri ]" : "[+]";
        if (GChip(btn, ImVec2(b.x - 84, b.y - 32), IM_COL32(40, 60, 40, 255), IM_COL32(120, 230, 120, 255),
            IM_COL32(200, 255, 200, 255)))
            exp49 = (exp49 == q) ? -1 : q;
    }
    // 4. kadrant içinde alt sekmeler yerine sabit bolum; dizge de olsun:
    // (KAM-4) bolum gorunumu; dizge, kucuk floating kare olarak sağ altta
    dl->AddRectFilled(ImVec2(s.x - 190, s.y - 108), ImVec2(s.x - 14, s.y - 42), IM_COL32(16, 22, 16, 245), 4.0f);
    dl->AddRect(ImVec2(s.x - 190, s.y - 108), ImVec2(s.x - 14, s.y - 42), IM_COL32(70, 130, 70, 200), 4.0f, 0, 1.4f);
    dl->AddText(ImVec2(s.x - 182, s.y - 104), IM_COL32(140, 240, 140, 255), "KAM-5 DIZGE");
    View("#v49e", UID_TAB_STRINGS, inst, ImVec2(s.x - 186, s.y - 82), ImVec2(168, 36), IM_COL32(14, 18, 14, 255), 3.0f);
    HintBar(s.y - 12, s.x, "U9 Gozetim Duvari — kadrant buyutme (4 kamera + dizge mini)");
}

// ---------------------------------------------------------------- U10 (50) Basamak Panosu
// ÖZELLİK: basamaklı adres panosu — split-flap havalimanı panosu tarzı
// büyük haneler; ±0x10 / ±0x100 düğmeleri gerçek atlama yapar.
void RenderShell50(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(42, 38, 32, 255));
    dl->AddText(ImVec2(16, 10), IM_COL32(255, 210, 120, 255), "U10 BASAMAK PANOSU");
    dl->AddText(ImVec2(210, 14), IM_COL32(160, 140, 110, 255), "havalimani panosu — butonlar gercek adim atar");
    inst = InstanceComboPos(inst, 520, 10, 130);
    CloseButton(s.x, 24);
    // pano: adresi 8 haneli göster
    char hex[20];
    u64 addr = inst ? inst->viewAddr : 0;
    snprintf(hex, sizeof hex, "%016llX", (unsigned long long)addr);
    float dw = 52, gap = 6, total8 = 8 * dw + 7 * gap;
    float px = (s.x - total8) * 0.5f, py = 48;
    for (int i = 0; i < 16; i++) (void)i;
    for (int i = 0; i < 8; i++) {
        float dx = px + i * (dw + gap);
        // dikey orta çizgi (split-flap izi)
        dl->AddRectFilled(ImVec2(dx, py), ImVec2(dx + dw, py + 76), IM_COL32(28, 25, 21, 255), 3.0f);
        dl->AddRect(ImVec2(dx, py), ImVec2(dx + dw, py + 76), IM_COL32(80, 72, 58, 255), 3.0f, 0, 1.6f);
        char one[2] = { hex[i + 8], 0 };   // son 8 hane
        // hafif "flip" animasyonu: üst yarı her saniye kısa kararır
        float ph = fmodf((float)ImGui::GetTime(), 1.0f);
        int sh = ph < 0.12f ? 40 : 0;
        dl->AddRectFilled(ImVec2(dx + 1, py + 1), ImVec2(dx + dw - 1, py + 37), IM_COL32(0, 0, 0, sh), 2.0f);
        dl->AddLine(ImVec2(dx, py + 38), ImVec2(dx + dw, py + 38), IM_COL32(10, 9, 8, 255), 2.0f);
        ImVec2 ts = ImGui::CalcTextSize(one);
        dl->AddText(ImVec2(dx + (dw - ts.x) * 0.5f, py + (76 - ts.y) * 0.5f), IM_COL32(255, 210, 120, 255), one);
    }
    // adım düğmeleri (gerçek MVP_Goto)
    struct Btn { const char* lbl; long long step; } btns[4] = { { "-0x100", -0x100 }, { "-0x10", -0x10 }, { "+0x10", 0x10 }, { "+0x100", 0x100 } };
    float bx = px;
    for (int i = 0; i < 4; i++) {
        if (GChip(btns[i].lbl, ImVec2(bx, py + 92), IM_COL32(80, 72, 58, 255), IM_COL32(255, 210, 120, 255),
            IM_COL32(255, 240, 200, 255)) && inst && inst->loaded) {
            u64 na = (u64)((long long)addr + btns[i].step);
            MVP_Goto(na, inst);
        }
        bx += 110;
    }
    // sol alt: gösterge (gerçek bölüm)
    char sec[16];
    SecOf(inst, addr, sec, sizeof sec);
    char info[64];
    snprintf(info, sizeof info, "bolum: %s", sec);
    dl->AddText(ImVec2(px + 2, py + 130), IM_COL32(200, 170, 120, 255), info);
    // ana görünümler
    dl->AddRectFilled(ImVec2(14, 190), ImVec2(s.x * 0.62f, s.y - 44), IM_COL32(48, 43, 36, 235), 6.0f);
    dl->AddRect(ImVec2(14, 190), ImVec2(s.x * 0.62f, s.y - 44), IM_COL32(130, 110, 70, 255), 6.0f, 0, 2.0f);
    View("#v50", UID_TAB_DISASM, inst, ImVec2(20, 196), ImVec2(s.x * 0.62f - 34, s.y - 246), IM_COL32(46, 41, 34, 255), 8.0f);
    float rx = s.x * 0.62f + 8, rw2 = s.x - rx - 16;
    dl->AddRectFilled(ImVec2(rx, 190), ImVec2(rx + rw2, s.y - 44), IM_COL32(48, 43, 36, 235), 6.0f);
    dl->AddRect(ImVec2(rx, 190), ImVec2(rx + rw2, s.y - 44), IM_COL32(130, 110, 70, 255), 6.0f, 0, 2.0f);
    static int t50 = 0;
    const char* tn[] = { "BELLEK", "IMP", "BOL", "DIZ" };
    int tb[4] = { UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };
    t50 = TabStrip("#t50", ImVec2(rx + 6, 194), ImVec2(rw2 - 12, 22), t50, tn, 4,
        IM_COL32(48, 43, 36, 235), IM_COL32(255, 210, 120, 255));
    View("#v50x", tb[t50], inst, ImVec2(rx + 6, 220), ImVec2(rw2 - 12, s.y - 272), IM_COL32(46, 41, 34, 255), 6.0f);
    HintBar(s.y - 12, s.x, "U10 Basamak Panosu — split-flap adres; +- dugmeleri gercek atlar");
}
