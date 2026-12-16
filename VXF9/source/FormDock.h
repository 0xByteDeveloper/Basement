// FormDock.h — v10 (x9): "Cikar-Tak-Sok" yapisal form sistemi (20 ozellik).
//
// Amaç: sekmeleri panelden KOPAR, istenen panele TAK, sekme sirasinda
// basa/sona/ARAYA yerlestir, bol (sol/sag/ust/alt), birlestir, tasi,
// dengele, aynala, sabitle, katla, buyut, cogul, kaydet/yukle, sifirla.
// Tema/renk DEGIL, tamami YAPISAL yerlesim islemleri.
//
// Motor: projenin ImGui 1.88 WIP (docking dali) — yerlesik surukle-birak
// (koparma/birakma bolgesi/eklemecaret/ayirici) + DockBuilder ile
// programatik islemler. Tek dosyadir, main.cpp'ten bagimsizdir:
// icerik fonksiyonlari FormTab::render ile disaridan verilir.

#pragma once
#include <string>
#include <vector>
#include <functional>

namespace dockform {

struct FormTab {
    std::string title;              // "Disasm(1)" — pencere/sekmeyi bu ad belirler
    std::string kind;               // bilgi: "Disasm" (HUD listesinde)
    std::function<void()> render;   // icerik
};

struct MenuActions {
    std::function<void()> open;     // Dosya > Ac
    std::function<void()> attach;   // Dosya > Ekle
    std::function<void()> exit;     // Dosya > Cikis
};

// docking'i acar + yerlesim dosyasi (17. ozellik: kalicilik)
void Init();

// bir kare cizer: menu + dock alani + sekmeli pencereler + ozellik HUD
void Render(std::vector<FormTab>& tabs, const MenuActions& acts);

// ---- programatik yapisal islemler (menu + test erisimi) ----
void ApplyPreset(int preset);       // 16: 0 fabrika 1 2sutun 2 3satir 3 L 4 2x2 5 odak
void SplitActive(int dir);          // 3-6: 0 sol 1 sag 2 ust 3 alt
void MergeAll();                    // 8 : tum sekmeler tek grupta
void MoveAllToActive();             // 9 : digerlerini aktif gruba tasi
void Balance();                     // 11: bolmeleri 50/50 yap
void Mirror();                      // 18: sol <-> sag (kopyasini kur)
void ResetLayout();                 // 20: fabrika duzenine don
void TogglePin(int tabIndex);       // 12: pencereyi sabitle (tasinamaz)
void ReopenAll();                   // 13: kapali sekmeleri geri ac
void ToggleCollapseActive();        // 14: aktif sekmenin icerigini katla
void ToggleMaximizeActive();        // 15: aktif gruba odak / geri al
void DuplicateActive(std::vector<FormTab>& tabs);   // 19: ayni icerikten 2. kopya
void SaveLayoutSlot(int slot);      // 17: docklayout_user<N>.ini
void LoadLayoutSlot(int slot);      // 17

// programatik aktif sekme secimi (menu/test icin)
void SetActive(const char* title);

// ---- durum (HUD + harness) ----
int  PresetId();
int  CountWindowsDocked();          // yuvada olan pencere sayisi
int  CountWindowsFloating();        // yuzen pencere sayisi
int  CountNodes();                  // dock dugumu (bolme) sayisi
const char* ActiveWindowTitle();    // odaktaki sekme adi
bool IsTabCollapsed(int idx);       // 14: katlanmis mi
bool IsWindowDocked(const char* title);

} // namespace dockform
