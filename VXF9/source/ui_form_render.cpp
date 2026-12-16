// ui_form_render.cpp — v11 (x10): motorun cizim + etkilesim katmani.
// FormFrame: menu (Dosya/Yerlesim/Gorunum/Yardim) + dock alani (agac) +
// yuzen pencereler + surukleme onizlemeleri + baglam menuleri + durum cubugu.
#include "ui_form_internal.h"
#include <algorithm>

namespace ui_form {

// ---------------------------------------------------------------- tema
static const ImU32 C_BG      = IM_COL32(18, 20, 25, 255);
static const ImU32 C_PANEL   = IM_COL32(26, 29, 36, 255);
static const ImU32 C_BORDER  = IM_COL32(58, 63, 76, 255);
static const ImU32 C_STRIP   = IM_COL32(22, 25, 31, 255);
static const ImU32 C_TAB     = IM_COL32(31, 35, 44, 255);
static const ImU32 C_TAB_HOV = IM_COL32(41, 47, 59, 255);
static const ImU32 C_TAB_ACT = IM_COL32(50, 57, 72, 255);
static const ImU32 C_ACC     = IM_COL32(255, 150, 60, 255);
static const ImU32 C_ACC2    = IM_COL32(255, 205, 130, 255);
static const ImU32 C_TEXT    = IM_COL32(235, 238, 245, 255);
static const ImU32 C_DIM     = IM_COL32(140, 148, 162, 255);
static const ImU32 C_ZONE    = IM_COL32(255, 150, 60, 60);
static const ImU32 C_ZONE_LN = IM_COL32(255, 175, 95, 220);
static const ImU32 C_GHOST   = IM_COL32(70, 77, 94, 215);
static const ImU32 C_FLOAT   = IM_COL32(30, 34, 43, 255);

static const float STRIP_H = 26.0f;
static const float DIV_W = 6.0f;
static const float MIN_PANEL = 90.0f;

int TabTitleWidth(const FTab& t) {
    return (int)(ImGui::CalcTextSize(t.title.c_str()).x) + 26 + (t.pinned ? 10 : 0);
}

// x10-duzeltme-2: nokta bir yuzen pencerenin (baslik VE icerik) ustunde mi?
// Ustunde ise agac panellerine ait tiklama/hedef hesabi YAPILMAZ — yuzenin
// basligi panel seridiyle cakistiginda cift-surukleme/sahte tiklama
// tetiklenmesin ("koparilan tabi geri takamama" hatasinin koku).
bool PointOnFloat(ImVec2 m) {
    for (auto& f : g_fs.floats) {
        if (!f.open) continue;
        if (m.x >= f.pos.x && m.x <= f.pos.x + f.size.x &&
            m.y >= f.pos.y && m.y <= f.pos.y + f.size.y)
            return true;
    }
    return false;
}

const char* VariantName(int v) {
    switch (v) {
    case 0:  return "NormalForm — agac tabanli sekme/panel motoru";
    case 1:  return "V1 KOPAR-TAK — sekme kopar/yuzdur/geri tak odakli";
    case 2:  return "V2 BOLGE — dort yonlu bolme bolgeleri odakli";
    case 3:  return "V3 ARAYA — seritte araya ekleme (caret) odakli";
    case 4:  return "V4 SIRALA — iki panel arasi siralama odakli";
    case 5:  return "V5 AYIRICI — uc sutun, canli oran surukleme";
    case 6:  return "V6 YUZEN — yuzen pencerelerle baslar";
    case 7:  return "V7 HAVUZ — sol havuzdan panele surukle";
    case 8:  return "V8 YIGIN — uc yatay sira";
    case 9:  return "V9 IZGARA — yuzenler 32px izgaraya yapisir";
    case 10: return "V10 AYNALA — ters L, Aynala tek tus";
    case 11: return "V11 KATLANIR — daraltilmis baslangic";
    case 12: return "V12 BUYUT — buyutulmus merkez";
    case 13: return "V13 ONAYAR — F7 preset dongusu";
    case 14: return "V14 KALICI — dock.ini otomatik kayit/yukle";
    case 15: return "V15 SABIT — sabitlenmis (pinned) sekmeler";
    case 16: return "V16 COKLU — ayni gorunumden coklu kopya";
    case 17: return "V17 ZINCIR — bagli paneller, secim senkron";
    case 18: return "V18 TEKTIK — tek tik dort yonlu ayirma";
    case 19: return "V19 SERBEST — MDI: hepsi yuzen + basamak";
    case 20: return "V20 TERSKOPYA — yapiyi yuzen kopya olarak cogalt";
    default: return "NormalForm";
    }
}

// ---------------------------------------------------------------- isabet yardimcilari
// fare bir GROUP'un seridine mi dustu? → panel + araya ekleme indeksi
static bool HitStrip(ImVec2 m, int& outPanel, int& outIdx) {
    outPanel = -1; outIdx = -1;
    for (auto& n : g_fs.nodes) {
        if (n.kind != FK_GROUP || n.collapsed) continue;
        if (n.stripMax.x <= n.stripMin.x) continue;
        if (m.x >= n.stripMin.x && m.x <= n.stripMax.x && m.y >= n.stripMin.y && m.y <= n.stripMax.y) {
            outPanel = n.id;
            // araya ekleme indeksi: cizilen kutularin orta noktalariyla karsilastir
            int idx = 0;
            for (auto& h : g_fs.hitTabs) {
                if (h.panel != n.id) continue;
                if (m.x > h.a.x + (h.b.x - h.a.x) * 0.5f) idx++;
            }
            outIdx = idx;
            return true;
        }
    }
    return false;
}

// bolge: 0 merkez(sekme), 1 sol, 2 sag, 3 ust, 4 alt
static int ZoneOf(ImVec2 m, ImVec2 a, ImVec2 b) {
    float u = (m.x - a.x) / (b.x - a.x);
    float v = (m.y - a.y) / (b.y - a.y);
    if (u > 0.32f && u < 0.68f && v > 0.36f && v < 0.64f) return 0;
    float dl = u, dr = 1 - u, dt = v, db = 1 - v;
    float m2 = std::min(std::min(dl, dr), std::min(dt, db));
    if (m2 == dl) return 1;
    if (m2 == dr) return 2;
    if (m2 == dt) return 3;
    return 4;
}

// fare bir GROUP'un icerigine mi dustu? → panel + bolge
static bool HitContent(ImVec2 m, int& outPanel, int& outZone) {
    outPanel = -1; outZone = -1;
    // ustteki (en son cizilen) panel kazansin diye ters tarama
    for (int i = (int)g_fs.nodes.size() - 1; i >= 0; i--) {
        FNode& n = g_fs.nodes[i];
        if (n.kind != FK_GROUP || n.collapsed) continue;
        if (n.contMax.x <= n.contMin.x) continue;
        if (m.x >= n.contMin.x && m.x <= n.contMax.x && m.y >= n.contMin.y && m.y <= n.contMax.y) {
            outPanel = n.id;
            outZone = ZoneOf(m, n.contMin, n.contMax);
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------- GROUP cizimi
static void DrawGlyphPin(ImDrawList* dl, ImVec2 c) {
    dl->AddCircleFilled(c, 3.0f, C_ACC, 8);
}
static void DrawGlyphX(ImDrawList* dl, ImVec2 c, bool hov) {
    ImU32 col = hov ? IM_COL32(255, 90, 70, 255) : C_DIM;
    dl->AddLine(c + ImVec2(-3.5f, -3.5f), c + ImVec2(3.5f, 3.5f), col, 1.8f);
    dl->AddLine(c + ImVec2(-3.5f, 3.5f), c + ImVec2(3.5f, -3.5f), col, 1.8f);
}
static void DrawGlyphCaret(ImDrawList* dl, ImVec2 a, ImVec2 b) {
    // genislet/daralt ucgeni
    float cx = (a.x + b.x) / 2;
    dl->AddTriangleFilled(ImVec2(cx - 4, a.y + 3), ImVec2(cx + 4, a.y + 3), ImVec2(cx, a.y + 9), C_DIM);
}

static void RenderGroup(int id, ImVec2 pos, ImVec2 size) {
    FNode* n = N(id);
    if (!n || size.x < 24 || size.y < 14) return;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImGuiIO& io = ImGui::GetIO();

    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), C_PANEL, 6.0f);
    dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
        (g_fs.focusPanel == id) ? C_ACC2 : C_BORDER, 6.0f, 0, (g_fs.focusPanel == id) ? 1.8f : 1.0f);
    // x11: Panel Manager odagi — kenar yanip soner (amber, sin dalgasi)
    if (g_flash.group == id && ImGui::GetTime() < g_flash.until) {
        float a = 0.55f + 0.45f * (float)sin(ImGui::GetTime() * 11.0);
        dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
            IM_COL32(255, 176, 46, (int)(215 * a)), 6.0f, 0, 3.2f);
    }

    // aktif sekme basligi
    FTab* act = n->active >= 0 ? T(n->active) : nullptr;
    if (!act && !n->tabs.empty()) { n->active = n->tabs.back(); act = T(n->active); }
    const char* hdr = act ? act->title.c_str() : "panel";

    if (n->collapsed) {
        n->stripMin = ImVec2(pos.x + 1, pos.y + 1);
        n->stripMax = ImVec2(pos.x + size.x - 1, pos.y + 25);
        n->contMin = n->contMax = ImVec2(0, 0);
        DrawGlyphCaret(dl, ImVec2(pos.x + 6, pos.y + 4), ImVec2(pos.x + 18, pos.y + 16));
        dl->AddText(ImVec2(pos.x + 20, pos.y + 6), C_TEXT, hdr);
        dl->AddText(ImVec2(pos.x + size.x - 84, pos.y + 6), C_DIM, "[+] ac");
        if (ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + size.x, pos.y + 26), false) && ImGui::IsMouseClicked(0)) {
            n->collapsed = false;
            g_fs.focusPanel = id;
        }
        return;
    }

    // ---- serit
    n->stripMin = ImVec2(pos.x + 1, pos.y + 1);
    n->stripMax = ImVec2(pos.x + size.x - 1, pos.y + STRIP_H);
    dl->AddRectFilled(n->stripMin, n->stripMax, C_STRIP, 6.0f, ImDrawFlags_RoundCornersTop);
    float plusX = n->stripMax.x - 24;
    float avail = (plusX - 8) - (n->stripMin.x + 6);

    // toplam genislik → kaydirma
    float total = 0;
    for (int uid : n->tabs) { FTab* t = T(uid); if (t) total += TabTitleWidth(*t) + 2; }
    float maxScroll = total > avail ? total - avail : 0;
    if (n->scroll > maxScroll) n->scroll = maxScroll;
    if (n->scroll < 0) n->scroll = 0;
    if (ImGui::IsMouseHoveringRect(n->stripMin, n->stripMax, false))
        n->scroll += io.MouseWheel * 14.0f;

    float x = n->stripMin.x + 6 - n->scroll;
    int drawn = 0;
    for (int uid : n->tabs) {
        FTab* t = T(uid);
        if (!t) continue;
        float w = (float)TabTitleWidth(*t);
        if (x + w > plusX - 4) break;    // tasma: kalanlar ">>" menusunde
        drawn++;
        ImVec2 a(x, n->stripMin.y + 3), b(x + w, n->stripMax.y - 2);
        bool active = (n->active == uid);
        bool hov = ImGui::IsMouseHoveringRect(a, b, false);
        dl->AddRectFilled(a, b, active ? C_TAB_ACT : (hov ? C_TAB_HOV : C_TAB), 4.0f, ImDrawFlags_RoundCornersTop);
        if (active) dl->AddRectFilled(ImVec2(a.x, b.y - 3), ImVec2(b.x, b.y), C_ACC, 1.0f);
        // x11: sekme odak animasyonu (Panel Manager'dan tiklaninca)
        if (g_flash.tab == uid && ImGui::GetTime() < g_flash.until) {
            float a2 = 0.5f + 0.5f * (float)sin(ImGui::GetTime() * 11.0);
            dl->AddRect(a, b, IM_COL32(255, 176, 46, (int)(235 * a2)), 4.0f, ImDrawFlags_RoundCornersTop, 2.4f);
        }
        float tx = a.x + 8;
        if (t->pinned) { DrawGlyphPin(dl, ImVec2(a.x + 6, (a.y + b.y) / 2)); tx += 10; }
        dl->AddText(ImVec2(tx, a.y + 5), active ? C_TEXT : C_DIM, t->title.c_str());
        DrawGlyphX(dl, ImVec2(b.x - 9, (a.y + b.y) / 2), hov && io.MousePos.x > b.x - 16);
        g_fs.hitTabs.push_back({ uid, id, a, b });
        // tiklama — yuzenin ustune dusen tiklar seride islenmez (duzeltme-2);
        // mutasyonlar render SONRASINA ertelenir (duzeltme-1)
        bool onFloat = PointOnFloat(io.MousePos);
        if (hov && !onFloat && ImGui::IsMouseClicked(0)) {
            if (io.MousePos.x > b.x - 16 && !t->pinned) Post([uid] { CloseTab(uid); });
            else {
                n->active = uid;
                g_fs.focusPanel = id;
                // basinci kaydet (surukleme adayi)
                g_fs.pressTab = uid;
                g_fs.pressPanel = id;
                g_fs.pressed = true;
                g_fs.pressPos = io.MousePos;
                // bagli secim (V17): ayni gorunumu tasiyan diger paneller izler
                if (g_fs.linked) {
                    for (auto& o : g_fs.nodes) {
                        if (o.kind != FK_GROUP || o.id == id) continue;
                        for (int oid : o.tabs) {
                            FTab* ot = T(oid);
                            if (ot && ot->viewKey == t->viewKey) { o.active = oid; break; }
                        }
                    }
                }
            }
        }
        if (hov && !onFloat && ImGui::IsMouseClicked(2) && !t->pinned) Post([uid] { CloseTab(uid); });
        if (hov && !onFloat && ImGui::IsMouseClicked(1)) {
            g_fs.ctxOpen = true;
            g_fs.ctxTab = uid;
            g_fs.ctxPos = io.MousePos;
            g_fs.plusOpen = false;
        }
        if (hov && !onFloat && ImGui::IsMouseDoubleClicked(0) && uid == g_fs.lastClickTab) {
            // paneli buyut / geri al — yalniz GERCEK cift tiklama (onceki basin
            // suruklemeyle bitmemisse; x10-duzeltme-4)
            if (g_fs.maxNode == id) g_fs.maxNode = -1;
            else { g_fs.maxNode = id; g_fs.dragging = false; g_fs.pressed = false; }
        }
        x += w + 2;
    }

    // "+" dugmesi
    {
        ImVec2 a(plusX, n->stripMin.y + 3), b(plusX + 20, n->stripMax.y - 2);
        bool hov = ImGui::IsMouseHoveringRect(a, b, false);
        dl->AddRectFilled(a, b, hov ? C_TAB_HOV : C_TAB, 4.0f);
        dl->AddText(ImVec2(a.x + 6, a.y + 4), C_ACC2, "+");
        if (hov && ImGui::IsMouseClicked(0)) {
            g_fs.plusOpen = true;
            g_fs.plusPanel = id;
            g_fs.ctxOpen = false;
            g_fs.plusOver = false;
            g_fs.ctxPos = ImVec2(a.x, b.y + 2);
        }
    }
    // x11: Shift basiliyken PANEL TASIMA KOLU (panelin ust kisminda, "+" yaninda)
    if (io.KeyShift && g_panelDragSrc < 0 && !g_fs.pressed && g_fs.dragFloat < 0) {
        float hx = plusX - 46;
        ImVec2 ha(hx, n->stripMin.y + 3), hb(hx + 20, n->stripMax.y - 2);
        bool hov = ImGui::IsMouseHoveringRect(ha, hb, false);
        dl->AddRectFilled(ha, hb, hov ? C_TAB_HOV : C_TAB, 4.0f);
        dl->AddRect(ha, hb, hov ? C_ACC2 : C_BORDER, 4.0f, 0, 1.0f);
        for (int gy = 0; gy < 3; gy++)
            for (int gx = 0; gx < 2; gx++)
                dl->AddCircleFilled(ImVec2(ha.x + 6 + gx * 7, ha.y + 5 + gy * 5), 1.2f, hov ? C_ACC2 : C_DIM);
        if (hov && ImGui::IsMouseClicked(0)) {
            g_panelDragSrc = id;    // butun paneli surukle (birak: akilli yapistirma)
            g_fs.pressTab = -1; g_fs.pressPanel = -1; g_fs.pressed = false;
            snprintf(g_fs.hint, sizeof g_fs.hint, "panel surukleniyor — merkez: birlestir, kenar: ayir");
        }
    }

    // ">>" tasma dugmesi
    if (drawn < (int)n->tabs.size()) {
        ImVec2 a(plusX - 22, n->stripMin.y + 3), b(plusX - 4, n->stripMax.y - 2);
        bool hov = ImGui::IsMouseHoveringRect(a, b, false);
        dl->AddRectFilled(a, b, hov ? C_TAB_HOV : C_TAB, 4.0f);
        dl->AddText(ImVec2(a.x + 4, a.y + 4), C_ACC2, ">>");
        if (hov && ImGui::IsMouseClicked(0)) {
            g_fs.plusOpen = true;     // ayni menu: gorunumler yerine kalan sekmeler listelenir
            g_fs.plusPanel = id;
            g_fs.ctxOpen = false;
            g_fs.ctxPos = ImVec2(a.x, b.y + 2);
            g_fs.plusOver = true;     // kalan sekmeleri goster
        }
    } else g_fs.plusOver = false;

    // ---- icerik
    ImVec2 cA(pos.x + 1, pos.y + STRIP_H);
    ImVec2 cB(pos.x + size.x - 1, pos.y + size.y - 1);
    n->contMin = cA;
    n->contMax = cB;
    if (ImGui::IsMouseHoveringRect(cA, cB, false) && ImGui::IsMouseClicked(0)) g_fs.focusPanel = id;

    if (!act) {
        dl->AddText(ImVec2(cA.x + 10, cA.y + 8), C_DIM, "bos panel —  +  ile gorunum ekle veya sekme surukle");
    } else {
        const FView* v = nullptr;
        for (auto& vv : g_fs.views) if (vv.key == act->viewKey) { v = &vv; break; }
        if (v && cB.x - cA.x > 30 && cB.y - cA.y > 20) {
            char wid[32];
            snprintf(wid, sizeof wid, "##fc_%d", n->id);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::ColorConvertU32ToFloat4(C_PANEL));
            ImGui::SetNextWindowPos(cA);
            ImGui::SetNextWindowSize(ImVec2(cB.x - cA.x, cB.y - cA.y));
            ImGui::Begin(wid, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoBringToFrontOnFocus);
            ImGui::PopStyleColor();
            InstanceInfo* inst = (act->slot > 0 && g_ctx.getInstanceForSlot)
                ? g_ctx.getInstanceForSlot(act->slot) : nullptr;
            v->render(inst);
            ImGui::End();
        }
    }
}

// ---------------------------------------------------------------- SPLIT cizimi
static void RenderNode(int id, ImVec2 pos, ImVec2 size) {
    FNode* n = N(id);
    if (!n) return;
    if (n->kind == FK_GROUP) { RenderGroup(id, pos, size); return; }
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    bool h = (n->kind == FK_SPLIT_H);
    float total = h ? size.x : size.y;
    float avail = total - DIV_W;
    float aSz = avail * n->ratio;
    // min boyut korumasi (render sirasinda da)
    float minR = MIN_PANEL / avail;
    if (minR > 0 && minR < 0.5f) {
        if (n->ratio < minR) n->ratio = minR;
        if (n->ratio > 1 - minR) n->ratio = 1 - minR;
    }
    aSz = avail * n->ratio;
    if (h) {
        RenderNode(n->a, pos, ImVec2(aSz, size.y));
        RenderNode(n->b, ImVec2(pos.x + aSz + DIV_W, pos.y), ImVec2(avail - aSz, size.y));
        ImVec2 dA(pos.x + aSz, pos.y), dB(pos.x + aSz + DIV_W, pos.y + size.y);
        bool hov = ImGui::IsMouseHoveringRect(dA, dB, false) || g_fs.dragSplit == n->id;
        dl->AddRectFilled(dA, dB, hov ? C_ACC : C_BORDER, 2.0f);
        dl->AddRectFilled(ImVec2(dA.x + 2, dA.y + size.y * 0.5f - 12), ImVec2(dB.x - 2, dA.y + size.y * 0.5f + 12),
            hov ? C_ACC2 : C_DIM, 2.0f);
        if (ImGui::IsMouseHoveringRect(dA, dB, false) && ImGui::IsMouseClicked(0)) {
            g_fs.dragSplit = n->id;
            g_fs.splitGrab = io.MousePos;
            g_fs.splitGrabRatio = n->ratio;
        }
        if (g_fs.dragSplit == n->id) {
            if (io.MouseDown[0]) {
                n->ratio = g_fs.splitGrabRatio + (io.MousePos.x - g_fs.splitGrab.x) / avail;
            } else g_fs.dragSplit = -1;
        }
        if (ImGui::IsMouseHoveringRect(dA, dB, false) && ImGui::IsMouseDoubleClicked(0)) n->ratio = 0.5f;
    } else {
        RenderNode(n->a, pos, ImVec2(size.x, aSz));
        RenderNode(n->b, ImVec2(pos.x, pos.y + aSz + DIV_W), ImVec2(size.x, avail - aSz));
        ImVec2 dA(pos.x, pos.y + aSz), dB(pos.x + size.x, pos.y + aSz + DIV_W);
        bool hov = ImGui::IsMouseHoveringRect(dA, dB, false) || g_fs.dragSplit == n->id;
        dl->AddRectFilled(dA, dB, hov ? C_ACC : C_BORDER, 2.0f);
        dl->AddRectFilled(ImVec2(dA.x + size.x * 0.5f - 12, dA.y + 2), ImVec2(dA.x + size.x * 0.5f + 12, dB.y - 2),
            hov ? C_ACC2 : C_DIM, 2.0f);
        if (ImGui::IsMouseHoveringRect(dA, dB, false) && ImGui::IsMouseClicked(0)) {
            g_fs.dragSplit = n->id;
            g_fs.splitGrab = io.MousePos;
            g_fs.splitGrabRatio = n->ratio;
        }
        if (g_fs.dragSplit == n->id) {
            if (io.MouseDown[0]) {
                n->ratio = g_fs.splitGrabRatio + (io.MousePos.y - g_fs.splitGrab.y) / avail;
            } else g_fs.dragSplit = -1;
        }
        if (ImGui::IsMouseHoveringRect(dA, dB, false) && ImGui::IsMouseDoubleClicked(0)) n->ratio = 0.5f;
    }
}

// ==== ui_form_render.cpp BOLUM 2: surukleme, yuzenler, menuler, durum =======

// ---------------------------------------------------------------- onizleme cizimi
static void DrawZonePreview(int panel, int zone) {
    FNode* n = N(panel);
    if (!n) return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 a = n->contMin, b = n->contMax;
    if (b.x <= a.x) return;
    ImVec2 za = a, zb = b;
    const char* lbl = "";
    switch (zone) {
    case 0: za = a; zb = b; lbl = "SEKME OLARAK EKLE"; break;
    case 1: za = a; zb = ImVec2(a.x + (b.x - a.x) * 0.5f, b.y); lbl = "SOLA BOL"; break;
    case 2: za = ImVec2(a.x + (b.x - a.x) * 0.5f, a.y); zb = b; lbl = "SAGA BOL"; break;
    case 3: za = a; zb = ImVec2(b.x, a.y + (b.y - a.y) * 0.5f); lbl = "USTE BOL"; break;
    case 4: za = ImVec2(a.x, a.y + (b.y - a.y) * 0.5f); zb = b; lbl = "ALTA BOL"; break;
    }
    dl->AddRectFilled(za, zb, C_ZONE, 4.0f);
    dl->AddRect(za, zb, C_ZONE_LN, 4.0f, 0, 2.2f);
    ImVec2 ts = ImGui::CalcTextSize(lbl);
    dl->AddRectFilled(ImVec2((za.x + zb.x) / 2 - ts.x / 2 - 8, (za.y + zb.y) / 2 - 10),
        ImVec2((za.x + zb.x) / 2 + ts.x / 2 + 8, (za.y + zb.y) / 2 + 10), IM_COL32(20, 22, 28, 220), 5.0f);
    dl->AddText(ImVec2((za.x + zb.x) / 2 - ts.x / 2, (za.y + zb.y) / 2 - 7), C_ACC2, lbl);
}

static void DrawCaretPreview(int panel, int idx) {
    FNode* n = N(panel);
    if (!n) return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    // idx'inci sekmeden onceki x konumu
    float x = n->stripMin.x + 6 - n->scroll;
    int seen = 0;
    for (int uid : n->tabs) {
        FTab* t = T(uid);
        if (!t) continue;
        if (seen == idx) break;
        x += TabTitleWidth(*t) + 2;
        seen++;
    }
    if (x < n->stripMin.x + 2) x = n->stripMin.x + 2;
    if (x > n->stripMax.x - 2) x = n->stripMax.x - 2;
    dl->AddRectFilled(ImVec2(x - 1.5f, n->stripMin.y + 2), ImVec2(x + 1.5f, n->stripMax.y - 2), C_ACC2, 1.0f);
    dl->AddTriangleFilled(ImVec2(x - 5, n->stripMin.y + 2), ImVec2(x + 5, n->stripMin.y + 2), ImVec2(x, n->stripMin.y + 9), C_ACC2);
    dl->AddTriangleFilled(ImVec2(x - 5, n->stripMax.y - 2), ImVec2(x + 5, n->stripMax.y - 2), ImVec2(x, n->stripMax.y - 9), C_ACC2);
}

static void DrawGhost(FTab* t, ImVec2 m) {
    if (!t) return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 ts = ImGui::CalcTextSize(t->title.c_str());
    ImVec2 a(m.x + 10, m.y + 8), b(a.x + ts.x + 18, a.y + 24);
    dl->AddRectFilled(a, b, C_GHOST, 5.0f);
    dl->AddRect(a, b, C_ACC, 5.0f, 0, 1.6f);
    dl->AddText(ImVec2(a.x + 8, a.y + 4), C_TEXT, t->title.c_str());
}

// ---- x11: panel surukleme onizlemesi ve isleyicisi -------------------------
static void DrawPanelZonePreview(int panel, int zone) {
    FNode* n = N(panel);
    if (!n) return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec2 a = n->contMin, b = n->contMax;
    if (b.x <= a.x) return;
    ImVec2 za = a, zb = b;
    const char* lbl = "PANEL BIRLESTIR";
    switch (zone) {
    case 0: za = a; zb = b; lbl = "PANEL BIRLESTIR"; break;
    case 1: za = a; zb = ImVec2(a.x + (b.x - a.x) * 0.5f, b.y); lbl = "PANELI SOLA TASI"; break;
    case 2: za = ImVec2(a.x + (b.x - a.x) * 0.5f, a.y); zb = b; lbl = "PANELI SAGA TASI"; break;
    case 3: za = a; zb = ImVec2(b.x, a.y + (b.y - a.y) * 0.5f); lbl = "PANELI USTE TASI"; break;
    case 4: za = ImVec2(a.x, a.y + (b.y - a.y) * 0.5f); zb = b; lbl = "PANELI ALTA TASI"; break;
    }
    dl->AddRectFilled(za, zb, IM_COL32(120, 90, 20, 60), 4.0f);
    dl->AddRect(za, zb, IM_COL32(255, 176, 46, 180), 4.0f, 0, 2.4f);
    ImVec2 ts = ImGui::CalcTextSize(lbl);
    dl->AddRectFilled(ImVec2((za.x + zb.x) / 2 - ts.x / 2 - 8, (za.y + zb.y) / 2 - 10),
        ImVec2((za.x + zb.x) / 2 + ts.x / 2 + 8, (za.y + zb.y) / 2 + 10), IM_COL32(26, 22, 12, 230), 5.0f);
    dl->AddText(ImVec2((za.x + zb.x) / 2 - ts.x / 2, (za.y + zb.y) / 2 - 7), IM_COL32(255, 200, 90, 255), lbl);
}

static void DrawPanelGhost(int gid, ImVec2 m) {
    FNode* n = N(gid);
    if (!n) return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    char lbl[64];
    snprintf(lbl, sizeof lbl, "Panel (%d sekme)", (int)n->tabs.size());
    ImVec2 ts = ImGui::CalcTextSize(lbl);
    ImVec2 a(m.x + 12, m.y + 10), b(a.x + ts.x + 18, a.y + 24);
    dl->AddRectFilled(a, b, IM_COL32(26, 22, 12, 225), 5.0f);
    dl->AddRect(a, b, IM_COL32(255, 176, 46, 220), 5.0f, 0, 1.6f);
    dl->AddText(ImVec2(a.x + 8, a.y + 4), IM_COL32(255, 200, 90, 255), lbl);
}

// x11: Shift+kolu ile panel surukleme — akilli yapistirma:
// merkez = iki paneli BIRLESTIR (sekmeler tek seritte), kenar = paneli o
// tarafa AYR (tum sekmeler yeni yanal panelde). ESC = iptal.
static void ProcessPanelDrag() {
    ImGuiIO& io = ImGui::GetIO();
    if (g_panelDragSrc < 0) return;
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        g_panelDragSrc = -1;
        snprintf(g_fs.hint, sizeof g_fs.hint, "panel suruklemesi iptal");
        return;
    }
    if (!io.MouseDown[0]) {           // birakma
        int p = -1, zone = -1;
        bool hit = HitContent(io.MousePos, p, zone) && p != g_panelDragSrc;
        int src = g_panelDragSrc;
        g_panelDragSrc = -1;
        if (hit) {
            if (zone == 0) {
                int srcOrd = PanelIndexOf(src), dstOrd = PanelIndexOf(p);
                Post([srcOrd, dstOrd] { FormMergePanels(srcOrd, dstOrd); });
            } else {
                Post([src, p, zone] {
                    FNode* s = N(src);
                    if (!s || s->kind != FK_GROUP || s->tabs.empty()) return;
                    std::vector<int> tabs(s->tabs);
                    int first = tabs[0];
                    SplitGroup(p, first, zone);        // ilk sekme yeni panele
                    int newGid = NodeOfTab(first);
                    for (size_t i = 1; i < tabs.size(); i++)
                        if (newGid >= 0) InsertTab(tabs[i], newGid, -1);
                });
            }
        }
        return;
    }
    // surerken onizleme
    int p = -1, zone = -1;
    if (HitContent(io.MousePos, p, zone) && p != g_panelDragSrc)
        DrawPanelZonePreview(p, zone);
    DrawPanelGhost(g_panelDragSrc, io.MousePos);
}

// ---------------------------------------------------------------- surukleme isleme
static void ProcessDrag() {
    ImGuiIO& io = ImGui::GetIO();
    if (g_panelDragSrc >= 0) return;   // x11: panel suruklemesi oncelikli
    // yuzen pencere suruklemesi aktifken hedef durumu RenderFloats'a aittir:
    // burada sifirlanmaz (birakma karesi onceki hedefi okur)
    if (g_fs.dragFloat >= 0) return;
    g_fs.hoverPanel = -1;
    g_fs.insertIdx = -1;
    g_fs.zone = -1;

    // basinci suruklemeye cevir (5px esik — tiklama ile karismasin)
    if (g_fs.pressed && !g_fs.dragging) {
        ImVec2 d(io.MousePos.x - g_fs.pressPos.x, io.MousePos.y - g_fs.pressPos.y);
        if (fabsf(d.x) + fabsf(d.y) > 5.0f) {
            FTab* t = T(g_fs.pressTab);
            if (t && !t->pinned) g_fs.dragging = true;
            else { g_fs.pressed = false; g_fs.pressTab = -1; }
        }
    }
    if (!g_fs.dragging) {
        if (!io.MouseDown[0]) {
            // duz tiklama tamamlandi (surukleme esigi asilmadi): cift tiklama
            // buyutmesi bundan SONRA ayni sekmede tetiklenebilir
            g_fs.lastClickTab = g_fs.pressTab;
            g_fs.lastClickTime = ImGui::GetTime();
            g_fs.pressed = false; g_fs.pressTab = -1; g_fs.pressPanel = -1;
        }
        return;
    }

    FTab* dragTab = T(g_fs.pressTab);
    if (!dragTab) { g_fs.dragging = false; g_fs.pressed = false; return; }
    int srcPanel = g_fs.pressPanel;      // -1: yuzenden surukleniyor
    bool fromFloat = TabInFloat(dragTab->uid);

    // hedef bul — yuzen pencerenin ustunde birakilan sekme hedef almaz:
    // yeni yuzen olur, alttaki panele sessizce girmez (duzeltme-2)
    int p = -1, idx = -1, zone = -1;
    if (PointOnFloat(io.MousePos)) {
        // hedef yok
    } else if (HitStrip(io.MousePos, p, idx)) {
        if (p != srcPanel || idx != -2) { g_fs.hoverPanel = p; g_fs.insertIdx = idx; }
    } else if (HitContent(io.MousePos, p, zone)) {
        // kaynagi hedefle ayni ve tek sekme: kendini bolmesi anlamsiz → merkez yap
        if (p == srcPanel && srcPanel >= 0) {
            FNode* src = N(srcPanel);
            if (src && src->tabs.size() <= 1) zone = 0;
        }
        g_fs.hoverPanel = p;
        g_fs.zone = zone;
    }

    // onizleme
    if (g_fs.insertIdx >= 0) DrawCaretPreview(g_fs.hoverPanel, g_fs.insertIdx);
    else if (g_fs.zone >= 0) DrawZonePreview(g_fs.hoverPanel, g_fs.zone);
    DrawGhost(dragTab, io.MousePos);
    if (g_fs.hoverPanel < 0) {
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        const char* lbl = fromFloat ? "serbest birak: yuzen kalir" : "serbest birak: KOPAR (yuzen pencere)";
        dl->AddText(ImVec2(io.MousePos.x + 12, io.MousePos.y + 36), C_ACC2, lbl);
    }

    // birak
    if (!io.MouseDown[0]) {
        int uid = dragTab->uid;
        if (g_fs.insertIdx >= 0 && g_fs.hoverPanel >= 0)
            InsertTab(uid, g_fs.hoverPanel, g_fs.insertIdx);
        else if (g_fs.zone >= 0 && g_fs.hoverPanel >= 0) {
            if (g_fs.zone == 0) InsertTab(uid, g_fs.hoverPanel, -1);
            else SplitGroup(g_fs.hoverPanel, uid, g_fs.zone);
        }
        else if (!fromFloat)
            DetachTab(uid, ImVec2(io.MousePos.x - 60, io.MousePos.y - 12));
        g_fs.dragging = false;
        g_fs.pressed = false;
        g_fs.pressTab = -1;
        g_fs.pressPanel = -1;
        g_fs.lastClickTab = -1;      // surukleme: cift tiklama hakkini tuketmez ama kazanmaz
    }
}

// ---------------------------------------------------------------- yuzen pencereler
static void RenderFloats(ImVec2 areaMin, ImVec2 areaMax) {
    (void)areaMin;
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    for (auto& f : g_fs.floats) {
        if (!f.open) continue;
        FTab* t = T(f.uid);
        if (!t) { f.open = false; continue; }
        // ekran icinde tut — ust sinir panel seritlerinin ALTINDA baslar ki
        // yuzen basligi seritlerle cakisip cift-surukleme tetiklemesin
        ImVec2 s = io.DisplaySize;
        float minY = ImGui::GetFrameHeightWithSpacing() + 28.0f;
        if (f.pos.x > s.x - 60) f.pos.x = s.x - 60;
        if (f.pos.y > s.y - 60) f.pos.y = s.y - 60;
        if (f.pos.x < 0) f.pos.x = 0;
        if (f.pos.y < minY) f.pos.y = minY;
        float titleH = 26.0f;

        // ---- baslik: surukle (hedefe gotur = geri tak)
        bool dragThis = (g_fs.dragFloat == f.uid);
        if (!dragThis && ImGui::IsMouseHoveringRect(f.pos, ImVec2(f.pos.x + f.size.x, f.pos.y + titleH), false)
            && ImGui::IsMouseClicked(0) && io.MousePos.x < f.pos.x + f.size.x - 90) {
            g_fs.dragFloat = f.uid;
            g_fs.floatGrab = ImVec2(io.MousePos.x - f.pos.x, io.MousePos.y - f.pos.y);
        }
        if (g_fs.dragFloat == f.uid) {
            if (io.MouseDown[0]) {
                f.pos = ImVec2(io.MousePos.x - g_fs.floatGrab.x, io.MousePos.y - g_fs.floatGrab.y);
                if (g_fs.gridSnap) { f.pos.x = roundf(f.pos.x / 32.0f) * 32.0f; f.pos.y = roundf(f.pos.y / 32.0f) * 32.0f; }
                // hedef onizlemesi: baska hedef panel uzerindeyse tak secenegi
                int p = -1, idx = -1, zone = -1;
                if (HitStrip(io.MousePos, p, idx)) { g_fs.hoverPanel = p; g_fs.insertIdx = idx; DrawCaretPreview(p, idx); }
                else if (HitContent(io.MousePos, p, zone)) {
                    g_fs.hoverPanel = p; g_fs.zone = zone; DrawZonePreview(p, zone);
                }
            } else {
                // birakma: hedef panel uzerindeyse geri TAK
                if (g_fs.hoverPanel >= 0) {
                    int uid = f.uid;
                    if (g_fs.insertIdx >= 0) InsertTab(uid, g_fs.hoverPanel, g_fs.insertIdx);
                    else if (g_fs.zone == 0) InsertTab(uid, g_fs.hoverPanel, -1);
                    else if (g_fs.zone > 0) SplitGroup(g_fs.hoverPanel, uid, g_fs.zone);
                }
                g_fs.dragFloat = -1;
                continue;
            }
        }

        // ---- pencere govdesi
        dl->AddRectFilled(f.pos, ImVec2(f.pos.x + f.size.x, f.pos.y + f.size.y), C_FLOAT, 6.0f);
        dl->AddRect(f.pos, ImVec2(f.pos.x + f.size.x, f.pos.y + f.size.y), dragThis ? C_ACC2 : C_BORDER, 6.0f, 0, 1.8f);
        // x11: yuzen sekme odak animasyonu
        if (g_flash.tab == f.uid && ImGui::GetTime() < g_flash.until) {
            float fa = 0.55f + 0.45f * (float)sin(ImGui::GetTime() * 11.0);
            dl->AddRect(f.pos, ImVec2(f.pos.x + f.size.x, f.pos.y + f.size.y),
                IM_COL32(255, 176, 46, (int)(225 * fa)), 6.0f, 0, 3.2f);
        }
        dl->AddRectFilled(f.pos, ImVec2(f.pos.x + f.size.x, f.pos.y + titleH), C_STRIP, 6.0f, ImDrawFlags_RoundCornersTop);
        dl->AddText(ImVec2(f.pos.x + 10, f.pos.y + 6), C_ACC2, t->title.c_str());
        // TAK dugmesi: tek tikla geri panele eklenir — koparilan sekmenin
        // "garantili geri donus yolu" (odakli panel, yoksa kok panel)
        {
            ImVec2 ba(f.pos.x + f.size.x - 86, f.pos.y + 4), bb(f.pos.x + f.size.x - 34, f.pos.y + 22);
            bool dhov = ImGui::IsMouseHoveringRect(ba, bb, false);
            dl->AddRectFilled(ba, bb, dhov ? C_TAB_HOV : C_TAB, 4.0f);
            dl->AddRect(ba, bb, dhov ? C_ACC : C_BORDER, 4.0f, 0, 1.2f);
            dl->AddText(ImVec2(ba.x + 9, ba.y + 4), dhov ? C_ACC2 : C_TEXT, "TAK");
            if (dhov && ImGui::IsMouseHoveringRect(ba, bb, false) && ImGui::IsMouseClicked(0)) {
                int uidx = f.uid;
                Post([uidx] { InsertTab(uidx, g_fs.focusPanel >= 0 ? g_fs.focusPanel : g_fs.root, -1); });
                snprintf(g_fs.hint, sizeof g_fs.hint, "yuzen pencere panele geri takildi (TAK)");
            }
        }
        // kapat (ertelenmis: render dongusu icinde mutasyon yasak)
        {
            ImVec2 c(f.pos.x + f.size.x - 14, f.pos.y + 13);
            bool hov = ImGui::IsMouseHoveringRect(ImVec2(c.x - 7, c.y - 7), ImVec2(c.x + 7, c.y + 7), false);
            DrawGlyphX(dl, c, hov);
            if (hov && ImGui::IsMouseClicked(0)) Post([uidf = f.uid] { CloseTab(uidf); });
        }
        // baslikta cift tik: kok panele geri tak (ertelenmis)
        if (ImGui::IsMouseHoveringRect(f.pos, ImVec2(f.pos.x + f.size.x - 90, f.pos.y + titleH), false)
            && ImGui::IsMouseDoubleClicked(0) && !t->pinned) {
            Post([uidf = f.uid] { InsertTab(uidf, g_fs.root, -1); });
        }

        // ---- boyutlandirma (sag alt kose)
        {
            ImVec2 g(f.pos.x + f.size.x - 14, f.pos.y + f.size.y - 14);
            bool hov = ImGui::IsMouseHoveringRect(ImVec2(g.x - 8, g.y - 8), ImVec2(g.x + 8, g.y + 8), false);
            dl->AddLine(g + ImVec2(-5, 1), g + ImVec2(1, -5), hov ? C_ACC2 : C_DIM, 2.0f);
            dl->AddLine(g + ImVec2(-9, 1), g + ImVec2(1, -9), hov ? C_ACC2 : C_DIM, 1.4f);
            if (hov && ImGui::IsMouseClicked(0)) { g_fs.sizeFloat = f.uid; g_fs.sizeStart = io.MousePos; g_fs.sizeStartSz = f.size; }
            if (g_fs.sizeFloat == f.uid) {
                if (io.MouseDown[0]) {
                    f.size = ImVec2(std::max(180.0f, g_fs.sizeStartSz.x + io.MousePos.x - g_fs.sizeStart.x),
                                    std::max(120.0f, g_fs.sizeStartSz.y + io.MousePos.y - g_fs.sizeStart.y));
                } else g_fs.sizeFloat = -1;
            }
        }
        (void)fg;

        // ---- icerik
        const FView* v = nullptr;
        for (auto& vv : g_fs.views) if (vv.key == t->viewKey) { v = &vv; break; }
        if (v) {
            char wid[32];
            snprintf(wid, sizeof wid, "##ff_%d", f.uid);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::ColorConvertU32ToFloat4(C_FLOAT));
            ImGui::SetNextWindowPos(ImVec2(f.pos.x + 1, f.pos.y + titleH));
            ImGui::SetNextWindowSize(ImVec2(f.size.x - 2, f.size.y - titleH - 1));
            ImGui::Begin(wid, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoBringToFrontOnFocus);
            ImGui::PopStyleColor();
            InstanceInfo* inst = (t->slot > 0 && g_ctx.getInstanceForSlot)
                ? g_ctx.getInstanceForSlot(t->slot) : nullptr;
            v->render(inst);
            ImGui::End();
        }
    }
}

// ---------------------------------------------------------------- presetler
void SetPreset(int idx) {
    // mevcut tum sekmeleri topla (yuzenler dahil)
    std::vector<int> all;
    for (auto& n : g_fs.nodes)
        if (n.kind == FK_GROUP)
            for (int uid : n.tabs) all.push_back(uid);
    for (auto& f : g_fs.floats) if (f.open) all.push_back(f.uid);
    if (all.empty()) return;
    PushUndo();
    auto fam = [](const std::string& k) -> int {
        if (k == "imports" || k == "sections" || k == "strings") return 0;
        if (k == "disasm") return 1;
        if (k == "hexdump") return 2;
        return 3;   // nav/log/diger
    };
    // familyalara ayir
    std::vector<int> g[4];
    for (int uid : all) {
        FTab* t = T(uid);
        if (t) g[fam(t->viewKey)].push_back(uid);
    }
    auto mk = [&](std::vector<int>& uids) -> int {
        int id = NewNode(FK_GROUP);
        FNode* n = N(id);
        for (int uid : uids) {
            if (TabInFloat(uid)) EraseFloat(uid);
            n->tabs.push_back(uid);
        }
        if (!n->tabs.empty()) n->active = n->tabs.back();
        return id;
    };
    // mevcut yuzen kayitlarini temizle (sekmeler gruba tasinacak)
    g_fs.nodes.clear();
    g_fs.floats.clear();
    int a = mk(g[0]), b = mk(g[1]), c = mk(g[2]), d = mk(g[3]);
    switch (idx) {
    case 0:  // fabrika: sol 24% | merkez (dis/ust + hex/alt) | sag 22%
        g_fs.root = WrapNodes(a, WrapNodes(WrapNodes(b, c, FK_SPLIT_V, 0.62f), d, FK_SPLIT_H, 0.78f),
            FK_SPLIT_H, 0.24f);
        break;
    case 1:  // 2 sutun
        g_fs.root = WrapNodes(WrapNodes(a, c, FK_SPLIT_V, 0.5f), WrapNodes(b, d, FK_SPLIT_V, 0.5f),
            FK_SPLIT_H, 0.5f);
        break;
    case 2:  // 3 sutun: a | b | (c uzerine d) — d grubu da agacta (x11 fix:
        // eski kod d'yi baglamiyordu → nav sekmeleri yetim kaliyordu)
        g_fs.root = WrapNodes(WrapNodes(a, b, FK_SPLIT_H, 0.30f),
            WrapNodes(c, d, FK_SPLIT_V, 0.5f), FK_SPLIT_H, 0.70f);
        break;
    case 3:  // L kose: ust dis buyuk, altta sol veri + sag nav
        g_fs.root = WrapNodes(b, WrapNodes(a, WrapNodes(c, d, FK_SPLIT_V, 0.5f), FK_SPLIT_H, 0.62f),
            FK_SPLIT_H, 0.30f);
        break;
    case 4:  // 2x2
        g_fs.root = WrapNodes(WrapNodes(a, b, FK_SPLIT_H, 0.5f), WrapNodes(c, d, FK_SPLIT_H, 0.5f),
            FK_SPLIT_V, 0.5f);
        break;
    case 5:  // odak: buyuk merkez + sag sutun
        g_fs.root = WrapNodes(WrapNodes(b, c, FK_SPLIT_V, 0.62f), d, FK_SPLIT_H, 0.68f);
        break;
    default: // 6 yigin: 3 satir
        g_fs.root = WrapNodes(WrapNodes(b, WrapNodes(c, d, FK_SPLIT_H, 0.5f), FK_SPLIT_V, 0.4f), a,
            FK_SPLIT_V, 0.3f);
        break;
    }
    g_fs.maxNode = -1;
    snprintf(g_fs.hint, sizeof g_fs.hint, "on ayar uygulandi: agac yeniden kuruldu (%d sekme)", (int)all.size());
}

// ==== ui_form_render.cpp BOLUM 3: menuler, popuplar, durum, RenderFrame ====

// ---------------------------------------------------------------- kucuk popup pencere
static void RenderPopups() {
    ImGuiIO& io = ImGui::GetIO();
    // --- baglam menusu (sekme sag-tik)
    if (g_fs.ctxOpen) {
        FTab* t = g_fs.ctxTab >= 0 ? T(g_fs.ctxTab) : nullptr;
        if (!t) g_fs.ctxOpen = false;
        else {
            ImGui::SetNextWindowPos(g_fs.ctxPos);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 4));
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::ColorConvertU32ToFloat4(IM_COL32(24, 27, 34, 255)));
            ImGui::Begin("##formctx", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoBringToFrontOnFocus);
            if (ImGui::Selectable(t->pinned ? "Sabitlemeyi kaldir" : "Sabitle (sokulmez)")) {
                PushUndo();
                t->pinned = !t->pinned;
                g_fs.ctxOpen = false;
            }
            if (!t->pinned && ImGui::Selectable("Yuzdur (kopar)")) {
                DetachTab(t->uid, ImVec2(io.MousePos.x + 40, io.MousePos.y + 30));
                g_fs.ctxOpen = false;
            }
            if (!t->pinned && ImGui::Selectable("Kapat")) { CloseTab(t->uid); g_fs.ctxOpen = false; }
            if (!t->pinned && ImGui::Selectable("Diger sekmeleri kapat")) { CloseOthers(t->uid); g_fs.ctxOpen = false; }
            ImGui::Separator();
            if (ImGui::Selectable("Tum sekmeleri bu panele birlestir")) {
                int gid = NodeOfTab(t->uid);
                if (gid >= 0) MergeAllInto(gid);
                g_fs.ctxOpen = false;
            }
            g_fs.ctxRectMin = ImGui::GetWindowPos();
            g_fs.ctxRectMax = ImGui::GetWindowPos() + ImGui::GetWindowSize();
            ImGui::End();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar(2);
            if (ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1)) {
                ImVec2 m = io.MousePos;
                if (m.x < g_fs.ctxRectMin.x || m.x > g_fs.ctxRectMax.x || m.y < g_fs.ctxRectMin.y || m.y > g_fs.ctxRectMax.y)
                    g_fs.ctxOpen = false;
            }
        }
    }
    // --- "+" gorunum secici / ">>" kalan sekmeler
    if (g_fs.plusOpen) {
        ImGui::SetNextWindowPos(g_fs.ctxPos);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 4));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::ColorConvertU32ToFloat4(IM_COL32(24, 27, 34, 255)));
        ImGui::Begin("##formplus", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus);
        if (g_fs.plusOver) {
            // tasan sekmeler: dogrudan sec
            FNode* pn = N(g_fs.plusPanel);
            if (pn) {
                float plusX = pn->stripMax.x - 24;
                for (int uid : pn->tabs) {
                    FTab* t = T(uid);
                    if (!t) continue;
                    if (ImGui::Selectable(t->title.c_str())) {
                        pn->active = uid;
                        g_fs.plusOpen = false;
                    }
                }
                (void)plusX;
            }
        } else {
            ImGui::TextDisabled("panele eklenecek gorunum");
            ImGui::Separator();
            int maxSlot = 0;
            for (auto& t : g_fs.tabs) maxSlot = std::max(maxSlot, t.slot);
            if (maxSlot < 1) maxSlot = 1;
            for (auto& v : g_fs.views) {
                if (ImGui::Selectable(v.title.c_str())) {
                    int uid = MakeTabPublic(v.key.c_str(), v.key == "log" ? 0 : maxSlot);
                    if (uid >= 0) InsertTab(uid, g_fs.plusPanel, -1);
                    g_fs.plusOpen = false;
                }
            }
        }
        g_fs.ctxRectMin = ImGui::GetWindowPos();
        g_fs.ctxRectMax = ImGui::GetWindowPos() + ImGui::GetWindowSize();
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
        if (ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1)) {
            ImVec2 m = io.MousePos;
            if (m.x < g_fs.ctxRectMin.x || m.x > g_fs.ctxRectMax.x || m.y < g_fs.ctxRectMin.y || m.y > g_fs.ctxRectMax.y)
                g_fs.plusOpen = false;
        }
    }
}

// ---------------------------------------------------------------- menu cubugu
static void RenderMenu() {
    if (!ImGui::BeginMainMenuBar()) return;
    if (ImGui::BeginMenu("Dosya")) {
        if (ImGui::MenuItem("Ac...", "Ctrl+O")) { if (g_ctx.openFile) g_ctx.openFile(); }
        if (ImGui::MenuItem("Ornek Ekle...", "Ctrl+N")) { if (g_ctx.attachProcess) g_ctx.attachProcess(); }
        ImGui::Separator();
        if (ImGui::MenuItem("Cikis")) g_fs.wantClose = true;
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Yerlesim")) {
        const char* names[] = { "Fabrika", "2 Sutun", "3 Sutun", "L Kose", "2x2", "Odak", "Yigin" };
        for (int i = 0; i < 7; i++)
            if (ImGui::MenuItem(names[i])) SetPreset(i);
        ImGui::Separator();
        if (ImGui::MenuItem("Dengele (50/50)")) BalanceAll();
        if (ImGui::MenuItem("Aynala")) MirrorTree();
        if (ImGui::MenuItem("Hepsini Bu Panele Birlestir")) {
            if (g_fs.focusPanel >= 0) MergeAllInto(g_fs.focusPanel);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Geri Al", "Ctrl+Alt+Z")) FormUndo();
        ImGui::Separator();
        for (int i = 1; i <= 3; i++) {
            char l[32], lp[32];
            snprintf(l, sizeof l, "Kaydet Yuva %d", i);
            snprintf(lp, sizeof lp, "dock%d.ini", i);
            if (ImGui::MenuItem(l)) { SaveLayoutFile(lp); snprintf(g_fs.hint, sizeof g_fs.hint, "kaydedildi: %s", lp); }
        }
        for (int i = 1; i <= 3; i++) {
            char l[32], lp[32];
            snprintf(l, sizeof l, "Yukle Yuva %d", i);
            snprintf(lp, sizeof lp, "dock%d.ini", i);
            if (ImGui::MenuItem(l)) LoadLayoutFile(lp);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Fabrikaya Sifirla")) FormInit(g_fs.variant);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Gorunum")) {
        int maxSlot = 0;
        for (auto& t : g_fs.tabs) maxSlot = std::max(maxSlot, t.slot);
        if (maxSlot < 1) maxSlot = 1;
        for (auto& v : g_fs.views) {
            char lb[64];
            snprintf(lb, sizeof lb, "Yeni sekme: %s", v.title.c_str());
            if (ImGui::MenuItem(lb)) {
                int uid = MakeTabPublic(v.key.c_str(), v.key == "log" ? 0 : maxSlot);
                if (uid >= 0) InsertTab(uid, g_fs.focusPanel >= 0 ? g_fs.focusPanel : g_fs.root, -1);
            }
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Buyutuyu Geri Al", "cift-tik")) g_fs.maxNode = -1;
        if (ImGui::MenuItem("Tum Serbestleri Yuzdur")) {
            PushUndo();
            for (auto& n : g_fs.nodes)
                if (n.kind == FK_GROUP) {
                    std::vector<int> ids = n.tabs;
                    for (int uid : ids) {
                        FTab* t = T(uid);
                        if (t && !t->pinned)
                            DetachTab(uid, ImVec2(80.0f + (float)(uid % 5) * 40.0f, 90.0f + (float)(uid % 5) * 34.0f));
                    }
                }
        }
        ImGui::MenuItem(g_fs.gridSnap ? "Izgara Yapistirma: ACIK" : "Izgara Yapistirma: KAPALI", nullptr, &g_fs.gridSnap);
        ImGui::MenuItem(g_fs.linked ? "Bagli Secim: ACIK" : "Bagli Secim: KAPALI", nullptr, &g_fs.linked);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Yardim")) {
        ImGui::TextUnformatted("SURUKLE-BIRAK:");
        ImGui::BulletText("sekme basligini tut: ayni seritte sirala / diger seride ARAYA gir");
        ImGui::BulletText("serit disina birak: KOPAR (yuzen pencere)");
        ImGui::BulletText("panel uzerine surukle: merkez=SEKME, kenarlar=BOLME");
        ImGui::BulletText("yuzen basligini hedefe surukle: geri TAK");
        ImGui::BulletText("ayiriciyi surukle: boyutlandir (cift-tik: 50/50)");
        ImGui::Separator();
        ImGui::TextUnformatted("TIKLAR:");
        ImGui::BulletText("cift-tik sekme: paneli BUYUT / geri al");
        ImGui::BulletText("orta-tik: kapat  |  sag-tik: menu (yuzdur/sabitle/birlestir)");
        ImGui::BulletText("serit tasinca >> menusu + tekerlek kaydirma");
        ImGui::Separator();
        ImGui::BulletText("Ctrl+Alt+Z yerlesim geri al (Ctrl+Z = metin duzeltme), F5 kayitli yerlesim, Ctrl+W aktif sekme");
        if (g_fs.presetCycle) ImGui::BulletText("F7: preset dongusu");
        ImGui::EndMenu();
    }
    // sagda varyant rozeti
    {
        float w = ImGui::GetWindowWidth();
        const char* nm = VariantName(g_fs.variant);
        ImVec2 ts = ImGui::CalcTextSize(nm);
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(w - ts.x - 16, ImGui::GetCursorScreenPos().y - 18), C_ACC2, nm);
    }
    ImGui::EndMainMenuBar();
}

// ---------------------------------------------------------------- V18: tek-tik ayirma cubugu
static void RenderToolbar() {
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::ColorConvertU32ToFloat4(C_STRIP));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::SetNextWindowPos(ImVec2(0, ImGui::GetFrameHeightWithSpacing()));
    ImGui::SetNextWindowSize(ImVec2(ImGui::GetIO().DisplaySize.x, 30));
    ImGui::Begin("##formtool", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    int fp = g_fs.focusPanel;
    if (fp < 0) { ImGui::TextDisabled("  once bir panele tikla, sonra tek tusla bol"); ImGui::End(); return; }
    ImGui::TextDisabled(" AKTIF PANELI TEK TIKLA BOL:");
    ImGui::SameLine();
    FNode* n = N(fp);
    int uid = n ? n->active : -1;
    if (uid < 0) { ImGui::End(); return; }
    if (ImGui::Button("SOLA")) SplitGroup(fp, uid, 1);
    ImGui::SameLine();
    if (ImGui::Button("SAGA")) SplitGroup(fp, uid, 2);
    ImGui::SameLine();
    if (ImGui::Button("USTE")) SplitGroup(fp, uid, 3);
    ImGui::SameLine();
    if (ImGui::Button("ALTA")) SplitGroup(fp, uid, 4);
    ImGui::SameLine();
    if (ImGui::Button("SEKME YAP")) SplitGroup(fp, uid, 0);
    ImGui::SameLine();
    ImGui::TextDisabled("(aktif sekme yeni alana gecer)");
    ImGui::End();
}

// ---------------------------------------------------------------- V19: basamak/dose, V20: kopya
static void CascadeFloats() {
    PushUndo();
    int i = 0;
    for (auto& f : g_fs.floats) {
        if (!f.open) continue;
        f.pos = ImVec2(40.0f + i * 34.0f, 60.0f + i * 28.0f);
        i++;
    }
    snprintf(g_fs.hint, sizeof g_fs.hint, "yuzenler basamaklandi");
}
static void TileFloats() {
    PushUndo();
    int n = 0;
    for (auto& f : g_fs.floats) if (f.open) n++;
    if (!n) return;
    ImVec2 s = ImGui::GetIO().DisplaySize;
    int cols = (int)ceilf(sqrtf((float)n));
    int rows = (n + cols - 1) / cols;
    int i = 0;
    for (auto& f : g_fs.floats) {
        if (!f.open) continue;
        int cx = i % cols, cy = i / cols;
        f.pos = ImVec2(6 + cx * (s.x - 12) / cols, 34 + cy * (s.y - 40) / rows);
        f.size = ImVec2((s.x - 12) / cols - 8, (s.y - 40) / rows - 8);
        i++;
    }
    snprintf(g_fs.hint, sizeof g_fs.hint, "yuzenler doseldi (%dx%d)", cols, rows);
}
static void CloneLayoutToFloats() {
    PushUndo();
    // agactaki her panelin aktif sekmesinden bir yuzen kopya uret
    int k = 0;
    for (auto& n : g_fs.nodes) {
        if (n.kind != FK_GROUP || n.active < 0) continue;
        FTab* t = T(n.active);
        if (!t) continue;
        int uid = MakeTabPublic(t->viewKey.c_str(), t->slot);
        if (uid < 0) continue;
        FFloat f;
        f.uid = uid;
        f.pos = ImVec2(60.0f + k * 30.0f, 80.0f + k * 26.0f);
        f.size = ImVec2(380, 260);
        f.open = true;
        g_fs.floats.push_back(f);
        k++;
    }
    snprintf(g_fs.hint, sizeof g_fs.hint, "yapinin kopyasi %d yuzen pencere olarak cogaldi", k);
}

// ---------------------------------------------------------------- ana kare
void RenderFrame() {
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 s = io.DisplaySize;

    dl->AddRectFilled(ImVec2(0, 0), s, C_BG);
    g_fs.hitTabs.clear();
    // kendini onarim: bos grup/tek cocuklu bolme/yetim temizligi — kapanan
    // sekmenin alani aninda kardese gecer, hortlak bolme kalmaz (duzeltme-3)
    HealTree();

    // menu (x11: kabuk modunda gizli — sol ray + kabuk satirlari yeter)
    float top = 0.0f;
    if (g_menuEnabled) {
        RenderMenu();
        top = ImGui::GetFrameHeightWithSpacing();
    }
    if (g_fs.variant == 18) {
        RenderToolbar();
        top += 30.0f;
    }
    // x11: Panel Manager yanip sommesi suresi bitti mi?
    if (ImGui::GetTime() > g_flash.until) { g_flash.group = -1; g_flash.tab = -1; }
    // V19/V20 ekstra dugmeler: menu saginda zaten rozet var → durumda tut
    float bottom = 26.0f;

    // dock alani — x11: kabuk (sol ray / Part panel / sayfa kaydirma) override
    ImVec2 dPos(0, top), dSize(s.x, s.y - top - bottom);
    if (g_areaSet && g_area.z > 50.0f && g_area.w > 50.0f) {
        dPos = ImVec2(g_area.x, g_area.y);
        dSize = ImVec2(g_area.z, g_area.w);
    }
    if (g_fs.maxNode >= 0) {
        FNode* mn = N(g_fs.maxNode);
        if (!mn) g_fs.maxNode = -1;
        else {
            RenderNode(g_fs.maxNode, dPos, dSize);
            ImDrawList* fg = ImGui::GetForegroundDrawList();
            ImVec2 b(dPos.x + dSize.x - 150, dPos.y - 2);
            fg->AddRectFilled(ImVec2(b.x, b.y), ImVec2(b.x + 146, b.y + 22), IM_COL32(24, 27, 34, 230), 5.0f);
            fg->AddRect(ImVec2(b.x, b.y), ImVec2(b.x + 146, b.y + 22), C_BORDER, 5.0f, 0, 1.2f);
            fg->AddText(ImVec2(b.x + 8, b.y + 4), C_ACC2, "buyumus (cift-tik: geri al)");
            if (ImGui::IsMouseHoveringRect(ImVec2(b.x, b.y), ImVec2(b.x + 146, b.y + 22), false) && ImGui::IsMouseClicked(0))
                g_fs.maxNode = -1;
        }
    }
    if (g_fs.maxNode < 0)
        RenderNode(g_fs.root, dPos, dSize);

    // yuzenler
    RenderFloats(dPos, ImVec2(dPos.x + dSize.x, dPos.y + dSize.y));

    // surukleme/birakma (agac cizildikten sonra: isabet kutulari hazir)
    ProcessDrag();
    // x11: Shift+kolu panel suruklemesi (akilli yapistirma)
    ProcessPanelDrag();
    // render sirasinda istenen mutasyonlar (X kapat / TAK / cift-tik tak ...)
    // butun donguler kapandiktan sonra uygulanir (duzeltme-1)
    RunPending();

    // V19/V20: durumda degil — menuye ek dugme yerine klavye + durum ipucu
    if (g_fs.variant == 19) {
        if (ImGui::IsKeyPressed(ImGuiKey_F8, false)) CascadeFloats();
        if (ImGui::IsKeyPressed(ImGuiKey_F9, false)) TileFloats();
    }
    if (g_fs.variant == 20 && ImGui::IsKeyPressed(ImGuiKey_F8, false)) CloneLayoutToFloats();

    // popuplar en ustte
    RenderPopups();

    // ---- durum cubugu
    dl->AddRectFilled(ImVec2(0, s.y - bottom), ImVec2(s.x, s.y), C_STRIP);
    dl->AddLine(ImVec2(0, s.y - bottom), ImVec2(s.x, s.y - bottom), C_BORDER, 1.0f);
    dl->AddText(ImVec2(8, s.y - 19), C_ACC2, g_fs.hint);
    char right[160];
    snprintf(right, sizeof right, "panel %d | yuzen %d | sekme %d | geri-al %d%s%s",
        GroupCount(), FormFloatCount(), FormTabCount(), (int)g_fs.undo.size(),
        g_fs.gridSnap ? " | IZGARA" : "", g_fs.linked ? " | ZINCIR" : "");
    ImVec2 rs = ImGui::CalcTextSize(right);
    dl->AddText(ImVec2(s.x - rs.x - 10, s.y - 19), C_DIM, right);
    if (g_fs.variant == 19) {
        const char* t = "F8: basamakla   F9: dose";
        ImVec2 ts = ImGui::CalcTextSize(t);
        dl->AddText(ImVec2(s.x - rs.x - 10 - ts.x - 20, s.y - 19), C_DIM, t);
    }
    if (g_fs.variant == 20) {
        const char* t = "F8: yapiyi cogalt";
        ImVec2 ts = ImGui::CalcTextSize(t);
        dl->AddText(ImVec2(s.x - rs.x - 10 - ts.x - 20, s.y - 19), C_DIM, t);
    }

    // ---- klavye kisayollari
    if (ImGui::IsKeyPressed(ImGuiKey_Z, false) && io.KeyCtrl && io.KeyAlt) FormUndo();
    if (ImGui::IsKeyPressed(ImGuiKey_F5, false)) LoadLayoutFile("dock.ini");
    if (ImGui::IsKeyPressed(ImGuiKey_W, false) && io.KeyCtrl && g_fs.focusPanel >= 0) {
        FNode* n = N(g_fs.focusPanel);
        if (n && n->active >= 0) CloseTab(n->active);
    }
    if (g_fs.presetCycle && ImGui::IsKeyPressed(ImGuiKey_F7, false)) {
        static int cyc = 0;
        cyc = (cyc + 1) % 7;
        SetPreset(cyc);
    }
}

// public API sarmalayicisi (ui_form.h sozu)
void FormFrame() { RenderFrame(); }

} // namespace ui_form
