// ui_designs_c.cpp — x4: yeni nesil kabuk tasarımları D11..D15.
// Odak Akışı (zen), Zeki Asistan (copilot split), Sitrip Panosu (dashboard),
// Holografik Graf (constellation), Kanıt Masası (pinboard).
// Hepsi aynı gerçek renderer'ları gömer, gerçek veriden beslenir.

#include "ui_design_internal.h"
#include <cstdio>
#include <cstring>
#include <cmath>

using namespace uides;

// ---------------------------------------------------------------- yerel yardımcılar
// Yumuşak "chip" (hap) düğmesi: metin + tıklama. Dönen değer: tıklandı mı.
static bool Chip(const char* label, ImVec2 pos, ImU32 bg, ImU32 border, ImU32 text,
                 float padX = 10.0f, float h = 24.0f) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 ts = ImGui::CalcTextSize(label);
    float w = ts.x + padX * 2;
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, h * 0.5f);
    dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h), border, h * 0.5f);
    dl->AddText(ImVec2(pos.x + padX, pos.y + (h - ts.y) * 0.5f), text, label);
    return ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + w, pos.y + h)) && ImGui::IsMouseClicked(0);
}

// Kayan yazı (marquee): metni genişlik içinde zamanla kaydırır.
static void Marquee(const char* text, float x, float y, float w, ImU32 col, float speed = 40.0f) {
    if (w <= 8) return;
    ImVec2 ts = ImGui::CalcTextSize(text);
    float total = ts.x + w;
    float off = fmodf((float)ImGui::GetTime() * speed, total);
    float sx = x - off;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    // pencere kenarında kırpma: iki kopya çiz (sarmalama)
    dl->PushClipRect(ImVec2(x, y - 4), ImVec2(x + w, y + ts.y + 4), true);
    dl->AddText(ImVec2(sx, y), col, text);
    dl->AddText(ImVec2(sx + total, y), col, text);
    dl->PopClipRect();
}

// Polaroid kart çerçevesi: bantlı köşe + raptiye. İç alan (a,b) döner.
static void Polaroid(ImVec2 pos, ImVec2 size, const char* title, ImU32 bodyCol,
                     ImVec2& a, ImVec2& b) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    a = ImVec2(pos.x + 8, pos.y + 26);
    b = ImVec2(pos.x + size.x - 8, pos.y + size.y - 8);
    // gövde
    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), bodyCol, 4.0f);
    dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), IM_COL32(70, 60, 44, 255), 4.0f, 0, 1.5f);
    // bant (üst iki köşede çapraz)
    dl->AddQuadFilled(ImVec2(pos.x + 6, pos.y + 14), ImVec2(pos.x + 30, pos.y - 4),
        ImVec2(pos.x + 40, pos.y + 6), ImVec2(pos.x + 16, pos.y + 24), IM_COL32(220, 210, 180, 130));
    dl->AddQuadFilled(ImVec2(pos.x + size.x - 30, pos.y - 4), ImVec2(pos.x + size.x - 6, pos.y + 14),
        ImVec2(pos.x + size.x - 16, pos.y + 24), ImVec2(pos.x + size.x - 40, pos.y + 6), IM_COL32(220, 210, 180, 130));
    // raptiye
    dl->AddCircleFilled(ImVec2(pos.x + size.x * 0.5f, pos.y + 6), 5, IM_COL32(190, 60, 50, 255), 12);
    dl->AddCircle(ImVec2(pos.x + size.x * 0.5f, pos.y + 6), 6.5f, IM_COL32(120, 30, 24, 255), 12, 1.5f);
    ImVec2 ts = ImGui::CalcTextSize(title);
    dl->AddText(ImVec2(pos.x + 12, pos.y + 9), IM_COL32(60, 50, 38, 255), title);
    (void)ts;
}

// ---------------------------------------------------------------- D11
// Odak Akışı: dikkat dağıtmayan tek merkez + ortam degrade + yüzen chip'ler.
void RenderShell11(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    // ortam degrade (mor-lacivert gece)
    dl->AddRectFilledMultiColor(ImVec2(0, 0), s,
        IM_COL32(26, 22, 44, 255), IM_COL32(16, 16, 28, 255),
        IM_COL32(12, 14, 24, 255), IM_COL32(22, 20, 38, 255));

    // merkez görünüm: geniş kenar boşluklu
    static bool hexOpen = false;
    float cw = s.x * 0.62f, ch = s.y * (hexOpen ? 0.44f : 0.68f);
    ImVec2 c((s.x - cw) * 0.5f, 64.0f);
    // yumuşak hale (gölge + ince kenar)
    dl->AddRectFilled(ImVec2(c.x - 10, c.y - 10), ImVec2(c.x + cw + 10, c.y + ch + 10), IM_COL32(0, 0, 0, 90), 14.0f);
    View("#v11", UID_TAB_DISASM, inst, c, ImVec2(cw, ch), IM_COL32(20, 20, 33, 235), 10.0f);

    // alt çekmece: hex
    if (hexOpen) {
        float dh = s.y * 0.30f;
        ImVec2 d(c.x, c.y + ch + 16);
        dl->AddRectFilled(ImVec2(d.x - 10, d.y - 6), ImVec2(d.x + cw + 10, d.y + dh + 10), IM_COL32(0, 0, 0, 90), 14.0f);
        View("#v11h", UID_TAB_HEX, inst, d, ImVec2(cw, dh), IM_COL32(20, 20, 33, 235), 10.0f);
    }

    // yüzen chip'ler + konumlanmış örnek seçici
    inst = InstanceComboPos(inst, 16, 10, 130);
    char addr[48];
    snprintf(addr, sizeof addr, "0x%llX", inst ? (unsigned long long)inst->viewAddr : 0ULL);
    if (Chip(addr, ImVec2(s.x - 150, 12), IM_COL32(36, 33, 58, 235),
        IM_COL32(90, 84, 140, 255), IM_COL32(215, 205, 250, 255))) { /* sadece gösterge */ }
    if (Chip(hexOpen ? "Bellek: kapat" : "Bellek: ac", ImVec2(16, s.y - 38),
        IM_COL32(46, 42, 74, 235), IM_COL32(110, 102, 170, 255), IM_COL32(235, 232, 255, 255)))
        hexOpen = !hexOpen;
    if (Chip("Ctrl+K  palet", ImVec2(200, s.y - 38), IM_COL32(30, 28, 50, 235),
        IM_COL32(70, 66, 110, 255), IM_COL32(150, 146, 190, 255)))
        OpenDesignMenu();
    CloseButton(s.x, 24);

    // Ctrl+K (uygulamanın kendi kısayoluyla çakışmasın: yalnız bu tasarımda)
    if (ImGui::IsKeyPressed(ImGuiKey_K, false) && ImGui::GetIO().KeyCtrl) OpenDesignMenu();
    HintBar(s.y - 14, s.x, "D11 Odak Akisi — dikkat dagitmayan tek merkez");
}

// ---------------------------------------------------------------- D12
// Zeki Asistan: solda veri, sağda kalıcı "copilot" sütunu (gerçek veri kartları).
void RenderShell12(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(16, 19, 24, 255));

    // üst ince şerit
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 34), IM_COL32(21, 26, 33, 255));
    dl->AddText(ImVec2(12, 8), IM_COL32(90, 200, 160, 255), "MVP Zeki Asistan");
    dl->AddText(ImVec2(150, 10), IM_COL32(120, 130, 146, 255), "sol: veri  |  sag: analist copilot'u");
    inst = InstanceCombo(inst, 180);
    ImGui::SameLine();
    CloseButton(s.x, 17);

    // SOL: sekmeli veri
    float lw = s.x - 390;
    static int tab12 = 0;
    const char* tn[] = { "Sokum", "Hex", "Imports", "Bolumler", "Dizgeler" };
    tab12 = TabStrip("#t12", ImVec2(0, 38), ImVec2(lw, 26), tab12, tn, 5,
        IM_COL32(22, 27, 34, 255), IM_COL32(70, 150, 120, 255));
    View("#v12", tab12, inst, ImVec2(0, 64), ImVec2(lw, s.y - 64 - 26),
        IM_COL32(18, 22, 28, 255));

    // SAĞ: copilot sütunu
    ImGui::SetNextWindowPos(ImVec2(lw + 6, 38));
    ImGui::SetNextWindowSize(ImVec2(s.x - lw - 6, s.y - 38));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(22, 28, 34, 255));
    ImGui::Begin("#cop12", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::TextColored(ImVec4(0.35f, 0.78f, 0.63f, 1), "COPILOT");
    ImGui::SameLine();
    ImGui::TextDisabled("oneriler gercek veriden uretilir");
    ImGui::Separator();

    // bağlam başlığı
    if (inst && inst->loaded) {
        ImGui::BulletText("Ornek: %s (%dbit, %s)", inst->name.c_str(), inst->is64bit ? 64 : 32,
            inst->type == InstanceType::Process ? "surec" : "dosya");
        ImGui::BulletText("Gorunum: 0x%llX", (unsigned long long)inst->viewAddr);
        std::string sym = inst->syms.Resolve(inst->viewAddr);
        if (!sym.empty()) ImGui::BulletText("Sembol: %s", sym.c_str());
        ImGui::Separator();
        ImGui::TextUnformatted("ONERILER");

        // gerçek öneri kartları
        struct Sug { char msg[160]; u64 addr; bool valid; };
        Sug sugs[6];
        int ns = 0;
        if (inst->pe.ep) {
            snprintf(sugs[ns].msg, sizeof sugs[ns].msg,
                "Giris noktasi 0x%llX (%s). Ilk calisma akisini oradan izleyin.",
                (unsigned long long)(inst->mem.base + inst->pe.ep), "EP");
            sugs[ns].addr = inst->mem.base + inst->pe.ep; sugs[ns].valid = true; ns++;
        }
        const char* biggest = nullptr; u32 biggestSz = 0; u64 biggestVa = 0;
        for (auto& sec : inst->pe.secs)
            if (sec.vSz > biggestSz) { biggestSz = sec.vSz; biggest = sec.name; biggestVa = inst->mem.base + sec.va; }
        if (biggest) {
            snprintf(sugs[ns].msg, sizeof sugs[ns].msg,
                "En buyuk bolum %s (%u bayt) — kod olasiligila yuksek, oradan baslayin.", biggest, biggestSz);
            sugs[ns].addr = biggestVa; sugs[ns].valid = true; ns++;
        }
        if (!inst->pe.imps.empty()) {
            const ImpDll& big = inst->pe.imps[0];
            snprintf(sugs[ns].msg, sizeof sugs[ns].msg,
                "%zu DLL ice aktarilmis; ilk DLL %s (%zu fonksiyon). IAT bolgesini inceleyin.",
                inst->pe.imps.size(), big.name.c_str(), big.funcs.size());
            sugs[ns].addr = big.funcs.empty() ? 0 : big.funcs[0].iatAddr;
            sugs[ns].valid = !big.funcs.empty(); ns++;
        }
        for (int i = 0; i < ns; i++) {
            ImGui::PushID(i);
            ImGui::BeginChild("card", ImVec2(ImGui::GetContentRegionAvail().x, 64), true,
                ImGuiWindowFlags_NoScrollbar);
            ImGui::TextWrapped("%s", sugs[i].msg);
            if (sugs[i].valid) {
                if (ImGui::SmallButton("Git")) MVP_Goto(sugs[i].addr, inst);
                ImGui::SameLine();
                ImGui::TextDisabled("0x%llX", (unsigned long long)sugs[i].addr);
            }
            ImGui::EndChild();
            ImGui::PopID();
        }
        ImGui::Separator();
        ImGui::TextUnformatted("SORU / KOMUT");
        static char q[96] = "";
        ImGui::SetNextItemWidth(-70);
        if (ImGui::InputTextWithHint("##q", "adres yazin: 0x...", q, sizeof q,
            ImGuiInputTextFlags_EnterReturnsTrue)) {
            u64 a = strtoull(q, nullptr, 16);
            if (a) MVP_Goto(a, inst);
            q[0] = 0;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Sor")) {
            u64 a = strtoull(q, nullptr, 16);
            if (a) MVP_Goto(a, inst);
        }
    }
    else ImGui::TextDisabled("Ornek yok — dosya acinca gercek oneriler burada gorunur.");
    ImGui::End();

    dl->AddRectFilled(ImVec2(0, s.y - 26), ImVec2(lw, s.y), IM_COL32(21, 26, 33, 255));
    InstSummary(inst, ImVec2(10, s.y - 20), lw - 300, IM_COL32(150, 158, 172, 255));
    dl->AddText(ImVec2(lw - 260, s.y - 20), IM_COL32(110, 118, 132, 255), "D12 Zeki Asistan  |  F9");
}

// ---------------------------------------------------------------- D13
// Sitrip Panosu: KPI kartları + mini-harita + kayar bant (gece görüşü cam).
void RenderShell13(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(8, 12, 10, 255));

    // KPI şeridi (gerçek sayılar)
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 38), IM_COL32(12, 18, 15, 255));
    dl->AddText(ImVec2(10, 4), IM_COL32(150, 255, 180, 255), "MVP SITREP");
    dl->AddText(ImVec2(110, 12), IM_COL32(90, 140, 110, 255), "guncel durum kartlari — tumu gercek veri");
    CloseButton(s.x, 19);
    struct Kpi { char v[40]; char l[24]; };
    Kpi kpis[6];
    int nk = 0;
    if (inst && inst->loaded) {
        snprintf(kpis[nk].v, 40, "%u", (unsigned)inst->pe.numSec); snprintf(kpis[nk++].l, 24, "BOLUM");
        snprintf(kpis[nk].v, 40, "%zu", inst->pe.imps.size()); snprintf(kpis[nk++].l, 24, "DLL");
        snprintf(kpis[nk].v, 40, "%s", inst->refsBuilt ? "HAZIR" : "YOK"); snprintf(kpis[nk++].l, 24, "REFS");
        snprintf(kpis[nk].v, 40, "%d", inst->is64bit ? 64 : 32); snprintf(kpis[nk++].l, 24, "BIT");
        snprintf(kpis[nk].v, 40, "%llX", (unsigned long long)inst->mem.base); snprintf(kpis[nk++].l, 24, "TABAN");
        snprintf(kpis[nk].v, 40, "%u KB", (unsigned)(inst->mem.data.size() / 1024)); snprintf(kpis[nk++].l, 24, "GORUNTU");
    }
    else {
        snprintf(kpis[nk].v, 40, "—"); snprintf(kpis[nk++].l, 24, "ORNEK YOK");
    }
    float kx = 220;
    for (int i = 0; i < nk; i++) {
        ImVec2 ts = ImGui::CalcTextSize(kpis[i].v);
        ImVec2 a(kx, 5), b(kx + ts.x + 28, 33);
        dl->AddRectFilled(a, b, IM_COL32(16, 26, 21, 255), 4);
        dl->AddRect(a, b, IM_COL32(40, 70, 52, 255), 4);
        dl->AddText(ImVec2(a.x + 10, a.y + 3), IM_COL32(170, 255, 200, 255), kpis[i].v);
        dl->AddText(ImVec2(a.x + 10, a.y + 18), IM_COL32(90, 150, 118, 255), kpis[i].l);
        kx += ts.x + 40;
    }
    inst = InstanceComboPos(inst, s.x - 330, 4, 90);

    // mini-harita: tüm görüntü tek çubukta, bölümler orantılı
    float mmY = 44, mmH = 30, mmX = 10, mmW = s.x - 20;
    dl->AddRectFilled(ImVec2(mmX, mmY), ImVec2(mmX + mmW, mmY + mmH), IM_COL32(14, 20, 16, 255), 3);
    dl->AddRect(ImVec2(mmX, mmY), ImVec2(mmX + mmW, mmY + mmH), IM_COL32(46, 74, 56, 255), 3);
    if (inst && inst->loaded && inst->mem.data.size() > 0) {
        u64 base = inst->mem.base, sz = inst->mem.data.size();
        for (auto& sec : inst->pe.secs) {
            float rx = mmX + (float)((double)sec.va / (double)sz) * mmW;
            float rw = (float)((double)sec.vSz / (double)sz) * mmW;
            if (rw < 1) rw = 1;
            bool isCode = (sec.chars & 0x20) && !(sec.chars & 0x80000000);
            dl->AddRectFilled(ImVec2(rx, mmY + 4), ImVec2(rx + rw, mmY + mmH - 4),
                isCode ? IM_COL32(70, 190, 120, 200) : IM_COL32(120, 150, 90, 140));
            dl->AddText(ImVec2(rx + 2, mmY + 8), IM_COL32(10, 16, 12, 255), sec.name);
        }
        // imleç (playhead) + tıkla-zıpla
        float px = mmX + (float)((double)(inst->viewAddr - base) / (double)sz) * mmW;
        dl->AddRectFilled(ImVec2(px - 1, mmY), ImVec2(px + 1, mmY + mmH), IM_COL32(255, 240, 120, 255));
        if (ImGui::IsMouseHoveringRect(ImVec2(mmX, mmY), ImVec2(mmX + mmW, mmY + mmH)) &&
            ImGui::IsMouseClicked(0)) {
            double f = (ImGui::GetMousePos().x - mmX) / (double)mmW;
            u64 a = base + (u64)(f * (double)sz);
            MVP_Goto(a, inst);
        }
    }

    // iki büyük karo + sağ dar panel
    float top = mmY + mmH + 6, bot = s.y - 64;
    float cw = (s.x - 24) * 0.66f;
    // cam efekti: yarı saydam gövde + parlak kenar
    dl->AddRectFilled(ImVec2(10, top), ImVec2(10 + cw, top + (bot - top) * 0.62f), IM_COL32(13, 22, 17, 235), 6);
    View("#v13d", UID_TAB_DISASM, inst, ImVec2(10, top + 4), ImVec2(cw - 8, (bot - top) * 0.62f - 8),
        IM_COL32(13, 22, 17, 235));
    dl->AddRectFilled(ImVec2(10, top + (bot - top) * 0.62f + 4), ImVec2(10 + cw, bot), IM_COL32(13, 22, 17, 235), 6);
    View("#v13h", UID_TAB_HEX, inst, ImVec2(10, top + (bot - top) * 0.62f + 8),
        ImVec2(cw - 8, (bot - top) * 0.38f - 12), IM_COL32(13, 22, 17, 235));

    // sağ: imports karo (tam yükseklik)
    View("#v13i", UID_TAB_IMPORTS, inst, ImVec2(cw + 16, top), ImVec2(s.x - cw - 26, bot - top),
        IM_COL32(13, 22, 17, 235));

    // alt kayar bant (ticker): gerçek adlar
    char tick[512] = "";
    if (inst && inst->loaded) {
        int off = 0;
        for (auto& sec : inst->pe.secs) {
            if (off > 400) break;
            off += snprintf(tick + off, sizeof tick - off, "  BOLUM %s 0x%X +%X  |", sec.name, sec.va, sec.vSz);
        }
        for (auto& d : inst->pe.imps) {
            if (off > 480) break;
            off += snprintf(tick + off, sizeof tick - off, "  DLL %s (%zu fonksiyon)  |", d.name.c_str(), d.funcs.size());
        }
    }
    else snprintf(tick, sizeof tick, "  ornek yok — dosya acin  |  F9 tasarim secici  |");
    dl->AddRectFilled(ImVec2(0, s.y - 56), ImVec2(s.x, s.y - 32), IM_COL32(10, 16, 13, 255));
    Marquee(tick, 8, s.y - 51, s.x - 16, IM_COL32(130, 220, 165, 255));
    dl->AddText(ImVec2(10, s.y - 26), IM_COL32(80, 130, 100, 255),
        "D13 Sitrip Panosu  |  mini-haritaya tikla: zipla  |  F9 tasarim  |  imlec = gorunum adresi");
}

// ---------------------------------------------------------------- D14
// Holografik Graf: gerçek düğümler (bölümler/importlar) + bezier kenarler.
void RenderShell14(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(6, 10, 14, 255));
    // ızgara zemin
    for (float x = 0; x < s.x; x += 48)
        dl->AddLine(ImVec2(x, 0), ImVec2(x, s.y), IM_COL32(22, 40, 52, 90), 1);
    for (float y = 0; y < s.y; y += 48)
        dl->AddLine(ImVec2(0, y), ImVec2(s.x, y), IM_COL32(22, 40, 52, 90), 1);

    // üst HUD
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 34), IM_COL32(10, 18, 24, 235));
    dl->AddText(ImVec2(12, 9), IM_COL32(140, 230, 255, 255), "MVP HOLOGRAFIK GRAF");
    dl->AddText(ImVec2(220, 10), IM_COL32(80, 130, 160, 255), "dugumler gercek: bolumler + import DLL'leri");
    CloseButton(s.x, 17);
    inst = InstanceComboPos(inst, s.x - 320, 4, 110);

    // sol: graf tuvali; sağ: veri
    float gw = s.x * 0.58f, top = 40, bot = s.y - 24;
    ImVec2 C(gw * 0.5f, (top + bot) * 0.5f);

    // merkez düğüm: mevcut adres
    struct Node { ImVec2 p; float r; const char* label; u64 addr; bool valid; };
    Node nodes[24];
    int nn = 0;
    if (inst && inst->loaded) {
        for (auto& sec : inst->pe.secs) {
            if (nn >= 24) break;
            float ang = (float)nn / 8.0f * 6.2832f + (float)ImGui::GetTime() * 0.05f; // çok yavaş dönüş
            float rr = 150 + (nn % 2) * 46;
            nodes[nn] = { ImVec2(C.x + cosf(ang) * rr, C.y + sinf(ang) * rr * 0.72f), 16,
                sec.name, inst->mem.base + sec.va, true };
            nn++;
        }
        for (auto& d : inst->pe.imps) {
            if (nn >= 24) break;
            float ang = (float)nn / 8.0f * 6.2832f + (float)ImGui::GetTime() * 0.05f;
            float rr = 150 + (nn % 2) * 46;
            nodes[nn] = { ImVec2(C.x + cosf(ang) * rr, C.y + sinf(ang) * rr * 0.72f), 11,
                d.name.c_str(), d.funcs.empty() ? 0 : d.funcs[0].iatAddr, !d.funcs.empty() };
            nn++;
        }
    }
    // kenarler (kalın yarı saydam + ince parlak = parıltı)
    for (int i = 0; i < nn; i++) {
        dl->AddBezierQuadratic(C, ImVec2((C.x + nodes[i].p.x) * 0.5f, (C.y + nodes[i].p.y) * 0.5f - 30),
            nodes[i].p, IM_COL32(40, 120, 160, 90), 3.0f);
        dl->AddBezierQuadratic(C, ImVec2((C.x + nodes[i].p.x) * 0.5f, (C.y + nodes[i].p.y) * 0.5f - 30),
            nodes[i].p, IM_COL32(120, 220, 255, 200), 1.0f);
    }
    // merkez düğüm (parıltılı halkalar)
    char cLabel[64];
    std::string cSym = (inst && inst->loaded) ? inst->syms.Resolve(inst->viewAddr) : std::string();
    if (!cSym.empty()) snprintf(cLabel, sizeof cLabel, "%s", cSym.c_str());
    else snprintf(cLabel, sizeof cLabel, "0x%llX", inst ? (unsigned long long)inst->viewAddr : 0ULL);
    float pulse = 26 + sinf((float)ImGui::GetTime() * 2.0f) * 2.5f;
    dl->AddCircleFilled(C, pulse, IM_COL32(190, 240, 255, 235), 24);
    dl->AddCircle(C, pulse + 8, IM_COL32(120, 220, 255, 160), 24, 2.0f);
    dl->AddCircle(C, pulse + 16, IM_COL32(80, 180, 230, 90), 24, 1.0f);
    ImVec2 cl = ImGui::CalcTextSize(cLabel);
    dl->AddText(ImVec2(C.x - cl.x * 0.5f, C.y + pulse + 12), IM_COL32(200, 245, 255, 255), cLabel);

    // halka düğümleri
    for (int i = 0; i < nn; i++) {
        Node& n = nodes[i];
        bool hov = ImGui::IsMouseHoveringRect(ImVec2(n.p.x - n.r - 4, n.p.y - n.r - 4),
            ImVec2(n.p.x + n.r + 4, n.p.y + n.r + 4));
        dl->AddCircleFilled(n.p, n.r, hov ? IM_COL32(150, 240, 255, 245) : IM_COL32(40, 90, 130, 235), 16);
        dl->AddCircle(n.p, n.r, IM_COL32(120, 220, 255, 220), 16, 1.5f);
        ImVec2 ts = ImGui::CalcTextSize(n.label);
        char short_[16];
        snprintf(short_, sizeof short_, "%.11s", n.label);
        ts = ImGui::CalcTextSize(short_);
        dl->AddText(ImVec2(n.p.x - ts.x * 0.5f, n.p.y + n.r + 4), IM_COL32(170, 215, 240, 255), short_);
        if (hov && ImGui::IsMouseClicked(0) && n.valid && inst) MVP_Goto(n.addr, inst);
    }
    if (Chip("Grafi dondur", ImVec2(gw - 130, top + 6), IM_COL32(16, 30, 40, 235),
        IM_COL32(60, 110, 150, 255), IM_COL32(190, 235, 255, 255))) { /* görsel eylem: sessiz */ }
    if (Chip("Tasarim", ImVec2(gw - 130, top + 38), IM_COL32(16, 30, 40, 235),
        IM_COL32(60, 110, 150, 255), IM_COL32(190, 235, 255, 255))) OpenDesignMenu();

    // sağ: disasm üst + hex alt
    View("#v14d", UID_TAB_DISASM, inst, ImVec2(gw + 6, top), ImVec2(s.x - gw - 12, (bot - top) * 0.62f));
    View("#v14h", UID_TAB_HEX, inst, ImVec2(gw + 6, top + (bot - top) * 0.62f + 4),
        ImVec2(s.x - gw - 12, (bot - top) * 0.38f - 4));

    dl->AddRectFilled(ImVec2(0, s.y - 24), ImVec2(s.x, s.y), IM_COL32(10, 18, 24, 235));
    dl->AddText(ImVec2(10, s.y - 19), IM_COL32(110, 160, 190, 255),
        "D14 Holografik Graf  |  dugume tikla: gercek ziplama  |  F9 tasarim");
}

// ---------------------------------------------------------------- D15
// Kanıt Masası: mantar pano + bantlı kartlar + kırmızı iplik + yapışkan not.
void RenderShell15(InstanceInfo* inst) {
    ImVec2 s = ImGui::GetIO().DisplaySize;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), s, IM_COL32(46, 35, 27, 255));
    // mantar pano dokusu
    for (float x = 9; x < s.x; x += 18)
        for (float y = 9; y < s.y; y += 18)
            dl->AddCircleFilled(ImVec2(x, y), 1.1f, IM_COL32(56, 44, 34, 255), 4);

    dl->AddRectFilled(ImVec2(0, 0), ImVec2(s.x, 30), IM_COL32(38, 30, 24, 255));
    dl->AddText(ImVec2(10, 7), IM_COL32(240, 225, 195, 255), "MVP KANIT MASASI");
    dl->AddText(ImVec2(190, 9), IM_COL32(150, 130, 105, 255), "kartlar gercek veri — ipler iliskiyi gosterir");
    CloseButton(s.x, 15);
    inst = InstanceComboPos(inst, s.x - 320, 3, 100);

    // kart düzeni: merkez "şüpheli" (söküm) + çevre kartlar
    struct BCard { const char* id; const char* t; int tab; ImVec2 pos; ImVec2 sz; };
    BCard cs[5] = {
        { "#ev15a", "KANIT: Sokum",   UID_TAB_DISASM,   { s.x * 0.30f, 60 },  { s.x * 0.40f, s.y * 0.42f } },
        { "#ev15b", "KANIT: Bellek",  UID_TAB_HEX,      { s.x * 0.02f, 50 },  { s.x * 0.26f, s.y * 0.30f } },
        { "#ev15c", "KANIT: Imports", UID_TAB_IMPORTS,  { s.x * 0.02f, s.y * 0.34f }, { s.x * 0.26f, s.y * 0.36f } },
        { "#ev15d", "KANIT: Bolumler",UID_TAB_SECTIONS, { s.x * 0.74f, 50 },  { s.x * 0.24f, s.y * 0.34f } },
        { "#ev15e", "KANIT: Dizgeler",UID_TAB_STRINGS,  { s.x * 0.74f, s.y * 0.38f }, { s.x * 0.24f, s.y * 0.34f } },
    };
    ImVec2 A = { cs[0].pos.x + cs[0].sz.x * 0.5f, cs[0].pos.y + cs[0].sz.y * 0.5f };
    // kırmızı ipler: merkez karttan diğerlerine
    for (int i = 1; i < 5; i++) {
        ImVec2 B = { cs[i].pos.x + cs[i].sz.x * 0.5f, cs[i].pos.y + cs[i].sz.y * 0.5f };
        dl->AddBezierQuadratic(A, ImVec2((A.x + B.x) * 0.5f, (A.y + B.y) * 0.5f + 40), B,
            IM_COL32(200, 60, 50, 200), 2.0f);
        // iğne uçları
        dl->AddCircleFilled(B, 3, IM_COL32(200, 60, 50, 255), 8);
    }
    dl->AddCircleFilled(A, 4, IM_COL32(230, 90, 70, 255), 10);

    // kartları çiz (polaroid çerçeve + içinde gerçek görünüm)
    for (auto& c : cs) {
        ImVec2 a, b;
        Polaroid(c.pos, c.sz, c.t, IM_COL32(238, 232, 218, 235), a, b);
        View(c.id, c.tab, inst, a, ImVec2(b.x - a.x, b.y - a.y), IM_COL32(244, 240, 230, 255));
    }

    // yapışkan not (gerçek veri)
    float nx = s.x * 0.30f, ny = s.y * 0.42f + 40;
    dl->AddQuadFilled(ImVec2(nx, ny), ImVec2(nx + 210, ny - 6), ImVec2(nx + 216, ny + 120),
        ImVec2(nx - 4, ny + 126), IM_COL32(240, 220, 120, 235));
    char note[192];
    if (inst && inst->loaded) {
        const char* big = nullptr; u32 bs = 0;
        for (auto& sec : inst->pe.secs) if (sec.vSz > bs) { bs = sec.vSz; big = sec.name; }
        snprintf(note, sizeof note,
            "NOT:\n- imlec 0x%llX\n- en buyuk bolum: %s\n- %zu DLL\n- ip: merkeze tiklayip\n  adresi izle",
            (unsigned long long)inst->viewAddr, big ? big : "?", inst->pe.imps.size());
    }
    else snprintf(note, sizeof note, "NOT:\n- ornek yok\n- dosya acin\n- kartlar dolacak");
    const char* p = note;
    float ty = ny + 8;
    while (*p) {
        const char* nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        char line[64];
        snprintf(line, sizeof line, "%.*s", (int)len, p);
        dl->AddText(ImVec2(nx + 12, ty), IM_COL32(70, 60, 30, 255), line);
        ty += 16;
        if (!nl) break;
        p = nl + 1;
    }
    HintBar(s.y - 18, s.x, "D15 Kanit Masasi  |  F9 tasarim");
}
