// ui_form.h — v11 (x10): AGAC TABANLI FORM/DOK MOTORU ("NormalForm" kalbi).
//
// Yerlesim IKILI AGACTIR: her dugum ya bir SEKME GRUBU (GROUP) ya da bir
// BOLME (SPLIT_H / SPLIT_V: iki cocuk + oran). Bu sayede sinirsiz ic ice
// bolme mumkun: 2 sutun, 3 sutun, L kose, 2x2, yigin, odak... hepsi ayni
// veri modeliyle ifade edilir (eski sutun-izgarasi sisteminin temel siniri
// buydu). Yuzen pencereler tek sekmeli kopmus panellerdir.
//
// ETKILESIM SETI (hepsi fare + klavye):
//   * sekmeyi bas-tut-suruk: ayni seritte sirala / diger seride index'e TAK /
//     serit disina birak -> KOPAR (yuzen pencere)
//   * surukleme sirasinda: caret (araya ekleme cizgisi), 5 bolge overlay'i
//     (merkez=sekme, sol/sag/ust/alt=bolme) ve yuzen onizlemesi cizilir
//   * yuzen pencereyi basligindan hedefin ustune surukle -> geri TAK
//   * bolme ayiricisini surukle (min boyut korur), cift tik = 50/50
//   * sekmede cift tik = paneli BUYUT / geri al; orta tik = kapat
//   * sag tik = baglam menusu (Yuzdur / Kapat / Digerlerini kapat /
//     Sabitle / Buraya birlestir)
//   * Ctrl+Z = geri al (yerlesim anlik goruntulari)
//   * F5 = kayitli yerlesimi yeniden yukle; "+" = panele yeni gorunum
//   * serit tasinca ">>" tasma menusu + tekerlek kaydirma
//
// public API, motoru kuran katman (main.cpp) icin:
#pragma once
#include <string>
#include <vector>
#include <functional>

struct InstanceInfo;

namespace ui_form {

// gorunum tanimi: key ("disasm") + baslik + icerik cizici
using ViewRenderer = std::function<void(InstanceInfo*)>;

// main.cpp'in sagladigi baglam (motorun GUI katmanina bagimliligini keser)
struct FormCtx {
    std::function<InstanceInfo*(int slot)> getInstanceForSlot;  // slot -> ornek
    std::function<void()> openFile;        // Dosya > Ac
    std::function<void()> attachProcess;   // Dosya > Ekle
    std::function<void()> quit;            // Cikis
};
extern FormCtx g_ctx;

// ---- omur dongusu -----------------------------------------------------------
void FormInit(int variant);            // 0 = NormalForm (fabrika), 1..20 = variant
void FormFrame();                      // tum formu cizer (menu + agac + yuzenler + durum)
void FormShutdown();                   // dock.ini otomatik kaydi

// ---- kayit ------------------------------------------------------------------
void FormRegisterView(const char* key, const char* title, ViewRenderer render);

// ---- ornek olaylari ---------------------------------------------------------
void FormOnInstanceCreated(int slot);  // slot'un sekmelerini olustur/havuza ekle
void FormOnInstanceRemoved(int slot);  // o slota ait sekmeleri kapat

// ---- test/hata ayiklama erisimi (harness bunlari kullanir) -----------------
int  FormPanelCount();                 // agactaki GROUP dugum sayisi
bool FormTreeHealthy();                // agac tutarli mi? (bos grup / tek cocuklu
                                       // bolme / yetim / parent zinciri kontrolu)
void FormPanelRect(int panelIdx, float* x, float* y, float* w, float* h); // son cizilen alan
int  FormFloatCount();                 // acik yuzen pencere sayisi
int  FormTabCount();                   // toplam canli sekme
bool FormTabInFloat(const char* title);          // sekme suan yuzen mi
int  FormTabPanelIndex(const char* title);       // kaçıncı panelde (-1 = yuzen)
int  FormTabPosInPanel(const char* title);       // seritteki sirasi (0..)
float FormSplitRatio(int panelIdx);              // ilk SPLIT orani (test)
bool FormAnyMaximized();
void FormUndo();                       // programatik geri al (test)
void FormClearUndo();                  // testler arasi temizlik

// ---- YeniNesil kabugu (ui_systemtab) icin motor hizmetleri (x11) ----------
// Kabuk formu kendi belirledigi alanda cizer (sol ray + Part panel + sayfa
// kaydirma hesabi). (0,0,0,0) = otomatik tam ekran.
void FormSetArea(int x, int y, int w, int h);
void FormGetArea(int* x, int* y, int* w, int* h);
void FormSetMenuEnabled(bool on);      // kabuk modunda form menusu gizlenir

// sayfa sistemi: yerlesimi dizgiye serilestir / geri yukle (undo temizlenir)
bool FormLayoutSave(std::string& out);
bool FormLayoutLoad(const std::string& in);

// "Alan:" secici: 0..6 yerlesim onayari (Classic 6 panel, 2 sutun, ...)
void FormApplyPreset(int idx);

// Panel Manager odak animasyonu: kenarlar yanip soner
void FormFlashPanel(int panelIdx, float secs);
void FormFlashTabUid(int uid, float secs);
bool FormFlashTab(const char* title, float secs);
bool FormPanelFlashActive();           // test

// sekme ekle: newPanel=false → odaktaki serite; true → TEK yeni yan panel
int  FormAddTab(const char* viewKey, int slot, bool newPanel);

// panel birlestir (src sekmeleri dst seritine tasinir, src kapanir)
bool FormMergePanels(int srcIdx, int dstIdx);

// paneli kes / baska sayfaya yapistir (saga yeni panel olarak)
struct StashTab { std::string viewKey, title; int slot; bool pinned; };
bool FormCutPanel(int panelIdx, std::vector<StashTab>& out);
bool FormPastePanel(const std::vector<StashTab>& in);

// ordinal erisim (Panel Manager listesi)
int  FormPanelIdByOrdinal(int ord);
std::vector<int> FormTabsOfPanel(int ord);
std::vector<int> FormTabsOfSlot(int slot);
std::vector<int> FormFloatTabs();
bool FormCloseTabUid(int uid);
const char* FormTabTitle(int uid);
int  FormSlotOfTab(int uid);
int  FormPanelOfTab(int uid);          // ordinal (-1 = yuzen)

} // namespace ui_form
