#pragma once

// ui_design_internal.h — ui_designs.cpp ve ui_designs_b.cpp arasındaki
// paylaşılan yardımcılar (çekirdek: ui_designs.cpp).

#include "ui_designs.h"
#include "ImGui/imgui.h"
#include "InstanceManager.h"

// tab indeksleri (MVP_RenderTab ile aynı)
#define UID_TAB_DISASM   0
#define UID_TAB_HEX      1
#define UID_TAB_IMPORTS  2
#define UID_TAB_SECTIONS 3
#define UID_TAB_STRINGS  4

namespace uides {

// Bir görünümü (gerçek renderer) verilen dikdörtgene çiz: konumsuz,
// başlıksız bir ana pencere + içinde renderer. inst yoksa boş durum kartı.
void View(const char* hostId, int tab, InstanceInfo* inst, ImVec2 pos, ImVec2 size,
          ImU32 bg = IM_COL32(16, 18, 24, 255), float pad = 0.0f);

// Sekme başlığı şeridi (basit metin sekmeleri). Seçili sekmeyi döndürür.
int TabStrip(const char* hostId, ImVec2 pos, ImVec2 size, int active,
             const char* const* names, int count, ImU32 bg, ImU32 accent);

// Örnek seçici (combo). Yeni aktif örneği döndürür.
InstanceInfo* InstanceCombo(InstanceInfo* cur, float width);
// Konumlanmış örnek seçici (kendi penceresiz düzenlerde: x,y'de küçük
// kenarlıksız pencere içinde combo). Yeni aktif örneği döndürür.
InstanceInfo* InstanceComboPos(InstanceInfo* cur, float x, float y, float width);

// Örnek yokken tahta: başlık + Aç / Süreç Ekle düğmeleri.
void EmptyBoard(const char* designName, const char* hint);

// Pencere kapatma düğmesi — verilen x'in soluna çizer.
void CloseButton(float rightX, float centerY);

// Alt ipucu şeridi: F9 tasarım seçici.
void HintBar(float y, float w, const char* extra);

// Adres çubuğu: onaltılı giriş + Git. Enter'da MVP_Goto çağırır.
void AddrBar(InstanceInfo* inst, ImVec2 pos, ImVec2 size, ImU32 bg, ImU32 accent,
             const char* label);

// Durum LED'i (daire).
void Led(ImVec2 center, float r, bool on, ImU32 onCol, ImU32 offCol);

// Örnek özet satırı (isim, tür, bit, adres).
void InstSummary(InstanceInfo* inst, ImVec2 pos, float w, ImU32 textCol);

const char* TabName(int tab);

// F9 tasarim secici katmanini programatik acar (kabuklardaki TASARIM dugmeleri)
void OpenDesignMenu();

} // namespace uides

// ui_designs_b.cpp'de tanımlı kabuklar
void RenderShell6(InstanceInfo* inst);
void RenderShell7(InstanceInfo* inst);
void RenderShell8(InstanceInfo* inst);
void RenderShell9(InstanceInfo* inst);
void RenderShell10(InstanceInfo* inst);

// ui_designs_c.cpp'de tanımlı kabuklar (x4 — yeni nesil)
void RenderShell11(InstanceInfo* inst);
// v9 (x6): yeni seri T1..T20 (tasarim 21..40) — e ve f dosyalari
void RenderShell21(InstanceInfo* inst);
void RenderShell22(InstanceInfo* inst);
void RenderShell23(InstanceInfo* inst);
void RenderShell24(InstanceInfo* inst);
void RenderShell25(InstanceInfo* inst);
void RenderShell26(InstanceInfo* inst);
void RenderShell27(InstanceInfo* inst);
void RenderShell28(InstanceInfo* inst);
void RenderShell29(InstanceInfo* inst);
void RenderShell30(InstanceInfo* inst);
void RenderShell31(InstanceInfo* inst);
void RenderShell32(InstanceInfo* inst);
void RenderShell33(InstanceInfo* inst);
void RenderShell34(InstanceInfo* inst);
void RenderShell35(InstanceInfo* inst);
void RenderShell36(InstanceInfo* inst);
void RenderShell37(InstanceInfo* inst);
void RenderShell38(InstanceInfo* inst);
void RenderShell39(InstanceInfo* inst);
void RenderShell40(InstanceInfo* inst);
// v9 (x7): ozellik serisi U1..U20 (tasarim 41..60) — g ve h dosyalari
void RenderShell41(InstanceInfo* inst);
void RenderShell42(InstanceInfo* inst);
void RenderShell43(InstanceInfo* inst);
void RenderShell44(InstanceInfo* inst);
void RenderShell45(InstanceInfo* inst);
void RenderShell46(InstanceInfo* inst);
void RenderShell47(InstanceInfo* inst);
void RenderShell48(InstanceInfo* inst);
void RenderShell49(InstanceInfo* inst);
void RenderShell50(InstanceInfo* inst);
void RenderShell51(InstanceInfo* inst);
void RenderShell52(InstanceInfo* inst);
void RenderShell53(InstanceInfo* inst);
void RenderShell54(InstanceInfo* inst);
void RenderShell55(InstanceInfo* inst);
void RenderShell56(InstanceInfo* inst);
void RenderShell57(InstanceInfo* inst);
void RenderShell58(InstanceInfo* inst);
void RenderShell59(InstanceInfo* inst);
void RenderShell60(InstanceInfo* inst);

// ---- v10 (x8): X-KURALLARI motoru (YeniNesil serisi) ------------------------
struct XTheme {
    ImU32 bg, panel, border, railBg, railItem, railSel, accent, accent2, text, dim;
};
// x2: cizgiyle cizilmis ciron iceren yuvarlak genislet/daralt dugmesi
bool XChevron(ImVec2 c, float r, bool pointsRight, ImU32 bg, ImU32 border, ImU32 arrow);
// x1: sol ray (D8 boyutu + D3 ikon-alti-ad uslubu + x2 daraltma)
int XLeftRail(InstanceInfo* inst, const XTheme& th, int sel, bool& collapsed,
              float topY, float botY);
// x3: alan dagilimi mod cubugu (6 on ayar) + calisma alani yerlesimi
void XModeBar(ImVec2 pos, float w, int& mode, const XTheme& th, const char* label);
void XWorkspace(InstanceInfo* inst, ImVec2 pos, ImVec2 size, int mode, int primaryTab,
                const XTheme& th, const char* idp);
float XRailWidth(bool collapsed);
// v10 (x8): KlasikX + Y1..Y20 (tasarim 61..81) — i ve j dosyalari
void RenderShell61(InstanceInfo* inst);
void RenderShell62(InstanceInfo* inst);
void RenderShell63(InstanceInfo* inst);
void RenderShell64(InstanceInfo* inst);
void RenderShell65(InstanceInfo* inst);
void RenderShell66(InstanceInfo* inst);
void RenderShell67(InstanceInfo* inst);
void RenderShell68(InstanceInfo* inst);
void RenderShell69(InstanceInfo* inst);
void RenderShell70(InstanceInfo* inst);
void RenderShell71(InstanceInfo* inst);
void RenderShell72(InstanceInfo* inst);
void RenderShell73(InstanceInfo* inst);
void RenderShell74(InstanceInfo* inst);
void RenderShell75(InstanceInfo* inst);
void RenderShell76(InstanceInfo* inst);
void RenderShell77(InstanceInfo* inst);
void RenderShell78(InstanceInfo* inst);
void RenderShell79(InstanceInfo* inst);
void RenderShell80(InstanceInfo* inst);
void RenderShell81(InstanceInfo* inst);
void RenderShell12(InstanceInfo* inst);
void RenderShell13(InstanceInfo* inst);
void RenderShell14(InstanceInfo* inst);
void RenderShell15(InstanceInfo* inst);

// ui_designs_d.cpp'de tanımlı kabuklar (x4 — yeni nesil)
void RenderShell16(InstanceInfo* inst);
void RenderShell17(InstanceInfo* inst);
void RenderShell18(InstanceInfo* inst);
void RenderShell19(InstanceInfo* inst);
void RenderShell20(InstanceInfo* inst);
