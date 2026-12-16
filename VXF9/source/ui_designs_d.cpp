// ui_designs_d.cpp — x4: yeni nesil kabuk tasarımları D16..D20.
// Komuta Izgarasi (taktik + emir + ops gunlugu), Dalga Kokpiti (adres
// kaydirici + izler), Radyal Katmanlar (yay menu + sahne), Senkron Lensler
// (ayni adres 4 mercek), Nebula HUD (animasyonlu yildiz alani).
// Hepsi ayni gercek renderer'lar; butun sayilar/adresler gercek.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <cmath>

using namespace uides;

// ---------------------------------------------------------------- yerel yardımcılar
// Köşe braketleri (HUD çerçevesi): dört köşede L çizgileri.
static void Brackets(ImVec2 a, ImVec2 b, float len, ImU32 col, float th = 2.0f) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddLine(ImVec2(a.x, a.y), ImVec2(a.x + len, a.y), col, th);
    dl->AddLine(ImVec2(a.x, a.y), ImVec2(a.x, a.y + len), col, th);
    dl->AddLine(ImVec2(b.x - len, a.y), ImVec2(b.x, a.y), col, th);
    dl->AddLine(ImVec2(b.x, a.y), ImVec2(b.x, a.y + len), col, th);
    dl->AddLine(ImVec2(a.x, b.y), ImVec2(a.x + len, b.y), col, th);
    dl->AddLine(ImVec2(a.x, b.y - len), ImVec2(a.x, b.y), col, th);
    dl->AddLine(ImVec2(b.x - len, b.y), ImVec2(b.x, b.y), col, th);
    dl->AddLine(ImVec2(b.x, b.y - len), ImVec2(b.x, b.y), col, th);
}

// Açıltılmış üst bar (paralelkenar uçlu HUD şeridi).
static void AngledBar(ImVec2 a, ImVec2 b, float slant, ImU32 col) {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddQuadFilled(a, ImVec2(b.x, a.y), ImVec2(b.x - slant, b.y), ImVec2(a.x + slant, b.y), col);
}

// Kayar bant (D13'teki Marquee'nin bu dosyadaki kopyası).
static void MarqueeD(const char* text, float x, float y, float w, ImU32 col, float speed = 40.0f) {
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

// Yıldız alanı (D20): zamandan türetilen, durum tutmayan akış.
static void Starfield(ImVec2 s, int n) {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    float t = (float)ImGui::GetTime();
    for (int i = 0; i < n; i++) {
        // deterministik yarı rastgele (i'den)
        float sx = fmodf((float)(i * 7309) / 997.0f + t * (6.0f + (float)(i % 7) * 3.0f), s.x);
        float sy = fmodf((float)(i * 1913) / 313.0f, s.y);
        float alpha = 60 + (i % 5) * 35;
        float r = 0.8f + (i % 3) * 0.7f;
        dl->AddCircleFilled(ImVec2(sx, sy), r, IM_COL32(150, 190, 255, (int)alpha), 4);
    }
}

// Altıgen çerçeve (D20 kartları).
static void HexFrame(ImVec2 c, float rx, float ry, ImU32 col, float th = 1.5f) {
    ImVec2 pts[6];
    for (int i = 0; i < 6; i++) {
        float a = (float)i / 6.0f * 6.28318f + 0.5236f;
        pts[i] = ImVec2(c.x + cosf(a) * rx, c.y + sinf(a) * ry);
    }
    ImGui::GetForegroundDrawList()->AddPolyline(pts, 6, col, true, th);
}

// ---------------------------------------------------------------- ops gunlugu (D16)
// Son 9 satir: gezinme/emir olaylari, kare zamaniyla damgalanir.
static char g_opsLog[9][128];
static int g_opsLogN = 0;
static void OpsLogPush(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char body[110];
    vsnprintf(body, sizeof body, fmt, ap);
    va_end(ap);
    if (g_opsLogN < 9) g_opsLogN++;
    memmove(g_opsLog[0], g_opsLog[1], sizeof g_opsLog[0] * 8);
    snprintf(g_opsLog[8], sizeof g_opsLog[8], "[%7.1fs] %s", (double)ImGui::GetTime(), body);
}
static void OpsLogDraw() {
    for (int i = 9 - g_opsLogN; i < 9; i++)
        ImGui::TextUnformatted(g_opsLog[i]);
}

// ---------------------------------------------------------------- D16
// Komuta Izgarasi: emir satiri + varlik listesi + merkez taktik gorunum +
// ops gunlugu (gercek gezinme olaylari, zaman damgali).
void RenderShell16(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(18, 20, 14, 255));

    // üst komuta şeridi
    AngledBar(ImVec2(0, 0), ImVec2(s.x, 40), 26, IM_COL32(30, 34, 22, 255));
    dl->AddText(ImVec2(14, 10), IM_COL32(220, 190, 110, 255), "MVP KOMUTA IZGARASI");
    CloseButton(s.x, 20);

    // otomatik gezinme gunlugu (gercek olaylar)
    static u64 lastNav16 = 0;
    if (inst && inst->loaded && inst->viewAddr != lastNav16) {
        lastNav16 = inst->viewAddr;
        OpsLogPush("NAV  0x%llX", (unsigned long long)inst->viewAddr);
    }

    // emir satiri (adres = emir)
    ImGui::SetNextWindowPos(ImVec2(240, 4));
    ImGui::SetNextWindowSize(ImVec2(s.x - 580, 32));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(24, 28, 18, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(14, 16, 10, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(40, 46, 28, 255));
    ImGui::Begin("#cmd16", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleColor(3);
    static char order[64] = "";
    ImGui::PushFont(MVP_MonoFont());
    ImGui::SetNextItemWidth(s.x - 600);
    if (ImGui::InputTextWithHint("##ord", "EMIR: adres yaz (0x...)", order, sizeof order,
        ImGuiInputTextFlags_EnterReturnsTrue)) {
        u64 a = strtoull(order, nullptr, 16);
        if (inst && a) { MVP_Goto(a, inst); OpsLogPush("EMIR 0x%llX yerine getirildi", (unsigned long long)a); }
        order[0] = 0;
    }
    ImGui::PopFont();
    ImGui::End();
    inst = InstanceComboPos(inst, s.x - 330, 4, 110);

    // SOL: varlık listesi (önekler + hızlı hedefler)
    float lw = 260, top = 46, bot = s.y - 24;
    ImGui::SetNextWindowPos(ImVec2(0, top));
    ImGui::SetNextWindowSize(ImVec2(lw, bot - top));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(24, 28, 18, 255));
    ImGui::Begin("#as16", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::TextColored(ImVec4(0.86f, 0.75f, 0.43f, 1), "VARLIKLAR");
    ImGui::Separator();
    auto ids = InstMgr.GetInstanceIds();
    for (auto& id : ids) {
        InstanceInfo* i = InstMgr.GetInstance(id);
        if (!i) continue;
        ImGui::PushID(id.c_str());
        bool cur = (inst && inst->id == id);
        if (ImGui::Selectable(i->name.c_str(), cur)) { InstMgr.SetActiveInstance(id); inst = InstMgr.GetActiveInstance(); }
        ImGui::PopID();
    }
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.86f, 0.75f, 0.43f, 1), "HIZLI HEDEFLER");
    if (inst && inst->loaded) {
        if (ImGui::Selectable("  Giris noktasi")) { MVP_Goto(inst->mem.base + inst->pe.ep, inst); }
        for (auto& sec : inst->pe.secs) {
            ImGui::PushID((int)(sec.va & 0xFFFFFF));
            char lb[64];
            snprintf(lb, sizeof lb, "  BOLGE %s", sec.name);
            if (ImGui::Selectable(lb)) MVP_Goto(inst->mem.base + sec.va, inst);
            ImGui::PopID();
        }
    }
    else ImGui::TextDisabled("ornek yok");
    ImGui::End();

    // MERKEZ: taktik görünüm (disasm) + altta hex
    float cw = s.x - lw - 300 - 8;
    View("#v16d", UID_TAB_DISASM, inst, ImVec2(lw + 4, top), ImVec2(cw, (bot - top) * 0.6f));
    View("#v16h", UID_TAB_HEX, inst, ImVec2(lw + 4, top + (bot - top) * 0.6f + 4),
        ImVec2(cw, (bot - top) * 0.4f - 4));

    // SAĞ: ops günlüğü
    ImGui::SetNextWindowPos(ImVec2(lw + cw + 8, top));
    ImGui::SetNextWindowSize(ImVec2(s.x - lw - cw - 8, bot - top));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(24, 28, 18, 255));
    ImGui::Begin("#ops16", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::TextColored(ImVec4(0.86f, 0.75f, 0.43f, 1), "OPS GUNLUGU");
    ImGui::Separator();
    OpsLogDraw();
    ImGui::End();

    dl->AddRectFilled(ImVec2(0, s.y - 24), ImVec2(s.x, s.y), IM_COL32(30, 34, 22, 255));
    InstSummary(inst, ImVec2(10, s.y - 19), s.x - 300, IM_COL32(180, 180, 140, 255));
    dl->AddText(ImVec2(s.x - 290, s.y - 19), IM_COL32(120, 126, 96, 255), "D16 Komuta Izgarasi  |  F9 tasarim");
}

// ---------------------------------------------------------------- D17
// Dalga Kokpiti: tum goruntu tek adres kaydiricisinda (DAW tasiyicisi).
// Surukle = akici gezinme (gecmis yazmadan), birak = tek kayit.
void RenderShell17(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(14, 13, 18, 255));

    // tasiyici (transport) + kaydirici
    float trY = 6, trH = 30, scY = 40, scH = 44;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, trY + trH), IM_COL32(22, 20, 28, 255));
    dl->AddText(ImVec2(10, trY + 7), IM_COL32(240, 200, 140, 255), "MVP DALGA KOKPITI");
    // geri / ileri / EP
    float tx = 180;
    const char* trs[] = { "|< Geri", "Ileri >|", "EP" };
    for (int i = 0; i < 3; i++) {
        ImVec2 tsz = ImGui::CalcTextSize(trs[i]);
        dl->AddRectFilled(ImVec2(tx, trY + 4), ImVec2(tx + tsz.x + 20, trY + 26), IM_COL32(40, 36, 52, 255), 4);
        dl->AddText(ImVec2(tx + 10, trY + 7), IM_COL32(230, 225, 240, 255), trs[i]);
        if (ImGui::IsMouseHoveringRect(ImVec2(tx, trY + 4), ImVec2(tx + tsz.x + 20, trY + 26)) && ImGui::IsMouseClicked(0) && inst) {
            if (i == 0) MVP_NavBack(inst);
            else if (i == 1) MVP_NavForward(inst);
            else MVP_Goto(inst->mem.base + inst->pe.ep, inst);
        }
        tx += tsz.x + 28;
    }
    inst = InstanceComboPos(inst, s.x - 330, 8, 110);
    CloseButton(s.x, 20);

    // adres kaydırıcısı: tüm görüntü
    float x0 = 14, x1 = s.x - 14;
    dl->AddRectFilled(ImVec2(x0, scY), ImVec2(x1, scY + scH), IM_COL32(20, 18, 26, 255), 4);
    if (inst && inst->loaded && inst->mem.data.size() > 0) {
        u64 base = inst->mem.base, sz = inst->mem.data.size();
        // bölümler: orantılı bloklar
        for (auto& sec : inst->pe.secs) {
            float rx = x0 + (float)((double)sec.va / (double)sz) * (x1 - x0);
            float rw = (float)((double)sec.vSz / (double)sz) * (x1 - x0);
            if (rw < 1) rw = 1;
            bool code = (sec.chars & 0x20) && !(sec.chars & 0x80000000);
            dl->AddRectFilled(ImVec2(rx, scY + 22), ImVec2(rx + rw, scY + scH - 4),
                code ? IM_COL32(235, 170, 80, 230) : IM_COL32(120, 110, 160, 180));
            if (rw > 44) dl->AddText(ImVec2(rx + 3, scY + 28), IM_COL32(30, 24, 16, 255), sec.name);
        }
        // zaman çizgisi (tık işaretleri)
        for (int i = 0; i <= 20; i++) {
            float gx = x0 + (x1 - x0) * i / 20.0f;
            dl->AddLine(ImVec2(gx, scY + 4), ImVec2(gx, scY + 12), IM_COL32(90, 88, 110, 255));
            if (i % 4 == 0) {
                char lb[24];
                snprintf(lb, sizeof lb, "%X", (unsigned)((sz / 20ULL) * (u64)i));
                dl->AddText(ImVec2(gx - 10, scY - 12), IM_COL32(110, 108, 130, 255), lb);
            }
        }
        // imleç + sürükleme (akıcı gezinme)
        float px = x0 + (float)((double)(inst->viewAddr - base) / (double)sz) * (x1 - x0);
        static bool dragging17 = false;
        dl->AddRectFilled(ImVec2(px - 1.5f, scY), ImVec2(px + 1.5f, scY + scH), IM_COL32(255, 235, 170, 255));
        dl->AddTriangleFilled(ImVec2(px - 6, scY + scH), ImVec2(px + 6, scY + scH), ImVec2(px, scY + scH - 7), IM_COL32(255, 235, 170, 255));
        char pl[48];
        snprintf(pl, sizeof pl, "0x%llX", (unsigned long long)inst->viewAddr);
        ImVec2 ptsz = ImGui::CalcTextSize(pl);
        dl->AddText(ImVec2(px - ptsz.x * 0.5f, scY + scH + 2), IM_COL32(240, 220, 170, 255), pl);
        bool over = ImGui::IsMouseHoveringRect(ImVec2(x0, scY), ImVec2(x1, scY + scH));
        if (over && ImGui::IsMouseClicked(0)) dragging17 = true;
        if (dragging17) {
            if (ImGui::IsMouseDown(0)) {
                double f = (ImGui::GetMousePos().x - x0) / (double)(x1 - x0);
                f = f < 0 ? 0 : (f > 1 ? 1 : f);
                MVP_SetView(base + (u64)(f * (double)sz), inst);   // gecmissiz akis
            }
            else {
                dragging17 = false;
                MVP_Goto(inst->viewAddr, inst);                    // tek kayit
            }
        }
    }
    else dl->AddText(ImVec2(x0 + 10, scY + 12), IM_COL32(110, 108, 130, 255), "ornek yok — kaydirici dosya acilinca canlanir");

    // izler (track'ler): solda iz basligi, sagda icerik
    float tY = scY + scH + 24, tB = s.y - 24;
    float thW = 120;
    struct Track { const char* t; const char* st; int tab; };
    Track trks[2] = {
        { "SOKUM", "iz 1 — ana kod izi", UID_TAB_DISASM },
        { "BELLEK", "iz 2 — ham bayt izi", UID_TAB_HEX },
    };
    float hs[2] = { (tB - tY) * 0.62f, (tB - tY) * 0.38f - 4 };
    float yy = tY;
    for (int i = 0; i < 2; i++) {
        // iz başlığı sütunu (mikser kanalı gibi)
        dl->AddRectFilled(ImVec2(4, yy), ImVec2(4 + thW, yy + hs[i]), IM_COL32(26, 24, 36, 255), 4);
        dl->AddRect(ImVec2(4, yy), ImVec2(4 + thW, yy + hs[i]), IM_COL32(60, 56, 80, 255), 4);
        dl->AddText(ImVec2(12, yy + 10), IM_COL32(240, 210, 160, 255), trks[i].t);
        dl->AddText(ImVec2(12, yy + 28), IM_COL32(120, 116, 140, 255), trks[i].st);
        // seviye göstergesi (süs + gerçek adres konumu)
        if (inst && inst->loaded && inst->mem.data.size() > 0) {
            float f = (float)((double)(inst->viewAddr - inst->mem.base) / (double)inst->mem.data.size());
            dl->AddRectFilled(ImVec2(12, yy + 48), ImVec2(20, yy + hs[i] - 12), IM_COL32(38, 36, 52, 255), 2);
            float vh = (hs[i] - 60) * f;
            if (vh < 2) vh = 2;
            dl->AddRectFilled(ImVec2(12.5f, yy + hs[i] - 12 - vh), ImVec2(19.5f, yy + hs[i] - 12.5f), IM_COL32(235, 170, 80, 255), 2);
        }
        // içerik
        View("#v17t", trks[i].tab, inst, ImVec2(thW + 8, yy), ImVec2(s.x - thW - 12, hs[i]));
        yy += hs[i] + 4;
    }
    dl->AddRectFilled(ImVec2(0, s.y - 24), ImVec2(s.x, s.y), IM_COL32(22, 20, 28, 255));
    dl->AddText(ImVec2(10, s.y - 19), IM_COL32(140, 136, 160, 255),
        "D17 Dalga Kokpiti  |  kaydiriciyi surukle: tum goruntu uzerinde akici gezinme  |  F9 tasarim");
}

// ---------------------------------------------------------------- D18
// Radyal Katmanlar: sahne + yay (arc) menu + alt hex dokmesi.
void RenderShell18(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    // yumuşak radyal parlama
    for (int i = 6; i > 0; i--) {
        float r = (float)i / 6.0f;
        dl->AddCircleFilled(ImVec2(s.x * 0.5f, s.y * 0.42f), r * s.y * 0.55f + 60,
            IM_COL32(38 + i * 4, 22, 52 + i * 5, 26), 48);
    }
    dl->AddText(ImVec2(16, 10), IM_COL32(235, 200, 245, 255), "MVP RADYAL KATMANLAR");
    inst = InstanceComboPos(inst, s.x - 320, 6, 110);
    CloseButton(s.x, 20);

    static int layer = 0;
    const char* ln[5] = { "Sokum", "Hex", "Imports", "Bolumler", "Dizgeler" };
    int layerTabs[5] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_SECTIONS, UID_TAB_STRINGS };

    // merkez sahne
    float stY = 40, stB = s.y - 150;
    float cw = s.x * 0.62f;
    ImVec2 c((s.x - cw) * 0.5f, stY);
    dl->AddRectFilled(ImVec2(c.x - 8, c.y - 8), ImVec2(c.x + cw + 8, c.y + (stB - stY) + 8), IM_COL32(20, 14, 30, 120), 18.0f);
    View("#v18", layerTabs[layer], inst, c, ImVec2(cw, stB - stY), IM_COL32(24, 18, 34, 240), 8.0f);

    // yay menü: alt merkezde 5 düğme bir çember yayı üzerinde
    ImVec2 arcC(s.x * 0.5f, s.y - 34);
    float baseA = 3.14159f * 0.75f, span = 3.14159f * 0.5f;
    for (int i = 0; i < 5; i++) {
        float a = baseA - span * (float)i / 4.0f;
        float R = 118;
        ImVec2 p(arcC.x + cosf(a) * R, arcC.y + sinf(a) * R * 0.68f);
        bool sel = (i == layer);
        float rr = sel ? 30 : 24;
        dl->AddCircleFilled(p, rr, sel ? IM_COL32(190, 120, 235, 235) : IM_COL32(60, 44, 84, 235), 24);
        dl->AddCircle(p, rr + 2, IM_COL32(235, 200, 250, sel ? 220 : 120), 24, 1.5f);
        const char* two = ln[i];
        ImVec2 tsz = ImGui::CalcTextSize(two);
        dl->AddText(ImVec2(p.x - tsz.x * 0.5f, p.y - tsz.y * 0.5f), IM_COL32(255, 250, 255, 255), two);
        if (ImGui::IsMouseHoveringRect(ImVec2(p.x - rr, p.y - rr), ImVec2(p.x + rr, p.y + rr)) && ImGui::IsMouseClicked(0))
            layer = i;
    }
    dl->AddText(ImVec2(arcC.x - 70, arcC.y - 8), IM_COL32(180, 160, 195, 255), "katman:");

    // alt hex dokmesi (her zaman açık — katmandan bağımsız)
    float dY = s.y - 100;
    View("#v18h", UID_TAB_HEX, inst, ImVec2(s.x * 0.5f - cw * 0.5f, dY), ImVec2(cw, 88), IM_COL32(24, 18, 34, 240));

    HintBar(s.y - 14, s.x, "D18 Radyal Katmanlar — yaydan katman sec, sahne degisir");
}

// ---------------------------------------------------------------- D19
// Senkron Lensler: ayni adresin dort mercegi + adres kurdelesi + mini harita.
void RenderShell19(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(16, 15, 13, 255));

    // adres kurdelesi: büyük mono adres + sembol + bölüm + adım düğmeleri
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 54), IM_COL32(24, 22, 18, 255));
    char addr[32];
    snprintf(addr, sizeof addr, "0x%llX", inst ? (unsigned long long)inst->viewAddr : 0ULL);
    ImGui::PushFont(MVP_MonoFont());
    dl->AddText(MVP_MonoFont(), MVP_MonoSize() * 1.35f, ImVec2(14, 12), IM_COL32(235, 200, 120, 255), addr);
    ImGui::PopFont();
    const char* secName = nullptr;
    std::string sym;
    if (inst && inst->loaded) {
        u64 rva = inst->viewAddr - inst->mem.base;
        for (auto& sec : inst->pe.secs)
            if (rva >= sec.va && rva < (u64)sec.va + sec.vSz) { secName = sec.name; break; }
        sym = inst->syms.Resolve(inst->viewAddr);
    }
    char ctx[128];
    snprintf(ctx, sizeof ctx, "%s  %s  %s", secName ? secName : "-bolumdisi-",
        sym.empty() ? "(sembol yok)" : sym.c_str(), inst ? inst->name.c_str() : "-");
    dl->AddText(ImVec2(190, 24), IM_COL32(190, 185, 170, 255), ctx);
    // adım düğmeleri: -16 / -1 / +1 / +16 (satır değil bayt — mercekler birlikte kayar)
    const char* steps[] = { "-16", "-1", "+1", "+16" };
    long deltas[] = { -16, -1, 1, 16 };
    float sx = s.x - 380;
    for (int i = 0; i < 4; i++) {
        dl->AddRectFilled(ImVec2(sx, 14), ImVec2(sx + 54, 40), IM_COL32(48, 44, 34, 255), 4);
        dl->AddText(ImVec2(sx + 14, 20), IM_COL32(235, 225, 195, 255), steps[i]);
        if (inst && ImGui::IsMouseHoveringRect(ImVec2(sx, 14), ImVec2(sx + 54, 40)) && ImGui::IsMouseClicked(0))
            MVP_SetView((inst->viewAddr + deltas[i] > 0 ? inst->viewAddr + deltas[i] : 0), inst);
        sx += 60;
    }
    inst = InstanceComboPos(inst, s.x - 700, 10, 110);
    CloseButton(s.x, 27);

    // 2x2 mercekler (senkron)
    float top = 58, bot = s.y - 54;
    float gap = 6;
    float w = (s.x - gap - 8) * 0.5f, h = (bot - top - gap) * 0.5f;
    const char* lensNames[4] = { "MERCEK A — Sokum", "MERCEK B — Bellek", "MERCEK C — Imports", "MERCEK D — Dizgeler" };
    int tabs[4] = { UID_TAB_DISASM, UID_TAB_HEX, UID_TAB_IMPORTS, UID_TAB_STRINGS };
    for (int i = 0; i < 4; i++) {
        ImVec2 a(4 + (i % 2) * (w + gap), top + (i / 2) * (h + gap));
        dl->AddText(ImVec2(a.x + 6, a.y + 2), IM_COL32(120, 112, 92, 255), lensNames[i]);
        dl->AddRect(ImVec2(a.x, a.y), ImVec2(a.x + w, a.y + h), IM_COL32(70, 64, 50, 255), 4, 0, 1.0f);
        View("#v19l", tabs[i], inst, ImVec2(a.x, a.y + 18), ImVec2(w, h - 18));
    }

    // alt: mini harita (tıkla git) + senkron göstergesi
    float mY = s.y - 48;
    dl->AddRectFilled(ImVec2(4, mY), ImVec2(s.x - 200, mY + 36), IM_COL32(24, 22, 18, 255), 3);
    if (inst && inst->loaded && inst->mem.data.size() > 0) {
        u64 base = inst->mem.base, sz = inst->mem.data.size();
        float mx0 = 10, mx1 = s.x - 210;
        for (auto& sec : inst->pe.secs) {
            float rx = mx0 + (float)((double)sec.va / (double)sz) * (mx1 - mx0);
            float rw = (float)((double)sec.vSz / (double)sz) * (mx1 - mx0);
            if (rw < 1) rw = 1;
            dl->AddRectFilled(ImVec2(rx, mY + 6), ImVec2(rx + rw, mY + 30), IM_COL32(110, 100, 70, 220));
        }
        float px = mx0 + (float)((double)(inst->viewAddr - base) / (double)sz) * (mx1 - mx0);
        dl->AddRectFilled(ImVec2(px - 1, mY + 4), ImVec2(px + 1, mY + 32), IM_COL32(255, 230, 150, 255));
        if (ImGui::IsMouseHoveringRect(ImVec2(mx0, mY), ImVec2(mx1, mY + 36)) && ImGui::IsMouseClicked(0)) {
            double f = (ImGui::GetMousePos().x - mx0) / (double)(mx1 - mx0);
            MVP_Goto(base + (u64)(f * (double)sz), inst);
        }
    }
    // senkron rozeti (adres değişince nabız)
    static u64 lastAddr = 0;
    static float pulse = 0;
    if (inst && inst->viewAddr != lastAddr) { lastAddr = inst->viewAddr; pulse = 1.0f; }
    pulse = pulse > 0 ? pulse - 0.03f : 0;
    dl->AddRectFilled(ImVec2(s.x - 190, mY + 6), ImVec2(s.x - 90, mY + 30),
        IM_COL32(40 + (int)(60 * pulse), 36, 20, 255), 4);
    dl->AddText(ImVec2(s.x - 174, mY + 11), IM_COL32(235, 225, 195, 255), "SENIKRON");
    dl->AddCircleFilled(ImVec2(s.x - 70, mY + 18), 5, IM_COL32(140, 220, 120, 255), 12);
    dl->AddText(ImVec2(s.x - 58, mY + 11), IM_COL32(140, 190, 130, 255), pulse > 0 ? "AKTIF" : "hazir");
    dl->AddText(ImVec2(10, s.y - 12), IM_COL32(110, 105, 90, 255),
        "D19 Senkron Lensler  |  ayni adres dort mercekte  |  F9 tasarim");
}

// ---------------------------------------------------------------- D20
// Nebula HUD: animasyonlu yildiz alani + altigen cerceveler + kayar durum.
void RenderShell20(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(5, 8, 16, 255));
    Starfield(s, 70);
    // altgen izgara zemini
    for (float x = -40; x < s.x + 40; x += 56) {
        for (float y = -20; y < s.y + 20; y += 36) {
            HexFrame(ImVec2(x, y), 26, 15, IM_COL32(40, 70, 110, 40), 1.0f);
        }
    }

    // ust HUD (acili)
    AngledBar(ImVec2(0, 0), ImVec2(s.x, 40), 36, IM_COL32(14, 24, 42, 235));
    dl->AddText(ImVec2(16, 11), IM_COL32(150, 230, 255, 255), "MVP NEBULA HUD");
    dl->AddText(ImVec2(180, 13), IM_COL32(80, 140, 190, 255), "god mode — ayni motor, gercek veri");
    CloseButton(s.x, 20);
    inst = InstanceComboPos(inst, s.x - 330, 5, 110);

    // LED'ler
    bool refOk = inst && inst->refsBuilt, loadOk = inst && inst->loaded;
    Led(ImVec2(s.x - 420, 20), 5, refOk, IM_COL32(80, 220, 255, 255), IM_COL32(30, 50, 70, 255));
    dl->AddText(ImVec2(s.x - 408, 14), IM_COL32(110, 160, 200, 255), "REFS");
    Led(ImVec2(s.x - 350, 20), 5, loadOk, IM_COL32(255, 200, 90, 255), IM_COL32(50, 50, 30, 255));
    dl->AddText(ImVec2(s.x - 338, 14), IM_COL32(110, 160, 200, 255), "LOAD");

    // merkez: DISASM (braket cerceveli buyuk sahne)
    float top = 46, bot = s.y - 60;
    float lw = s.x * 0.24f, rw = s.x * 0.24f;
    float cx = lw + 6, cw = s.x - lw - rw - 18;
    ImVec2 fa(cx, top), fb(cx + cw, top + (bot - top) * 0.66f);
    dl->AddRectFilled(ImVec2(fa.x - 6, fa.y - 6), ImVec2(fb.x + 6, fb.y + 6), IM_COL32(10, 18, 34, 200), 8);
    Brackets(ImVec2(fa.x - 6, fa.y - 6), ImVec2(fb.x + 6, fb.y + 6), 26, IM_COL32(120, 220, 255, 230));
    View("#v20d", UID_TAB_DISASM, inst, fa, ImVec2(cw, (bot - top) * 0.66f), IM_COL32(8, 14, 26, 235), 6.0f);
    // alt: HEX (genis)
    ImVec2 ha(cx, top + (bot - top) * 0.66f + 10), hb(cx + cw, bot);
    Brackets(ImVec2(ha.x - 6, ha.y - 6), ImVec2(hb.x + 6, hb.y + 6), 22, IM_COL32(120, 220, 255, 180));
    View("#v20h", UID_TAB_HEX, inst, ha, ImVec2(cw, (bot - top) * 0.34f - 10), IM_COL32(8, 14, 26, 235), 6.0f);

    // sol: altigen baslikli inspector
    dl->AddText(ImVec2(14, top + 8), IM_COL32(150, 230, 255, 255), "NAVIGASYON");
    ImGui::SetNextWindowPos(ImVec2(6, top + 26));
    ImGui::SetNextWindowSize(ImVec2(lw, bot - top - 26));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(10, 18, 34, 200));
    ImGui::Begin("#nav20", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    if (inst && inst->loaded) {
        if (ImGui::Selectable(">> Giris noktasi")) MVP_Goto(inst->mem.base + inst->pe.ep, inst);
        for (auto& sec : inst->pe.secs) {
            ImGui::PushID((int)(sec.va & 0xFFFFFF));
            char lb[80];
            snprintf(lb, sizeof lb, ">> %s  +%X", sec.name, sec.vSz);
            if (ImGui::Selectable(lb)) MVP_Goto(inst->mem.base + sec.va, inst);
            ImGui::PopID();
        }
        ImGui::Separator();
        ImGui::TextDisabled("hedefler gercek; secince merkez sahne atlar");
    }
    else ImGui::TextDisabled("ornek yok");
    ImGui::End();

    // sag: imports
    dl->AddText(ImVec2(s.x - rw - 2, top + 8), IM_COL32(150, 230, 255, 255), "ICE AKTIMA");
    View("#v20i", UID_TAB_IMPORTS, inst, ImVec2(s.x - rw - 8, top + 26), ImVec2(rw, (bot - top) * 0.66f - 20),
        IM_COL32(8, 14, 26, 235));
    // sag alt: durum karti
    ImGui::SetNextWindowPos(ImVec2(s.x - rw - 8, top + (bot - top) * 0.66f + 10));
    ImGui::SetNextWindowSize(ImVec2(rw, (bot - top) * 0.34f - 10));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(10, 18, 34, 200));
    ImGui::Begin("#st20", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    if (inst && inst->loaded) {
        ImGui::Text("GORUNUM  0x%llX", (unsigned long long)inst->viewAddr);
        ImGui::Text("TABAN    0x%llX", (unsigned long long)inst->mem.base);
        ImGui::Text("BOYUT    %u KB", (unsigned)(inst->mem.data.size() / 1024));
        ImGui::Text("BOLUM    %u  DLL %zu", (unsigned)inst->pe.numSec, inst->pe.imps.size());
    }
    else ImGui::TextDisabled("ornek yok");
    ImGui::End();

    // alt: kayar durum bandi (gercek veri)
    char tick[420] = "";
    if (inst && inst->loaded) {
        int off = 0;
        for (auto& d : inst->pe.imps) {
            if (off > 380) break;
            off += snprintf(tick + off, sizeof tick - off, "  DLL %s (%zu)  |", d.name.c_str(), d.funcs.size());
        }
    }
    else snprintf(tick, sizeof tick, "  ornek yok  |  F9 tasarim secici  |  ");
    dl->AddRectFilled(ImVec2(0, s.y - 52), ImVec2(s.x, s.y - 28), IM_COL32(10, 18, 34, 235));
    MarqueeD(tick, 8, s.y - 47, s.x - 16, IM_COL32(120, 200, 255, 255));
    dl->AddText(ImVec2(10, s.y - 22), IM_COL32(70, 110, 150, 255),
        "D20 Nebula HUD  |  F9 tasarim  |  yildizlar ve izgara dekor; veriler gercek");
}
