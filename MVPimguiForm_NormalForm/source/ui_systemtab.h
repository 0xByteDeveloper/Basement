// ui_systemtab.h — x11 "YeniNesil" kabugu.
//
// Sol dikey ray (SystemTab): FirstLook / SimRevWorld / Resources — HIC
// kaybolmaz. Her system tab'in sayfalari vardir (FirstLook 1, Resources 1;
// SimRevWorld kullanicinin istedigi kadar — yuvarlak gecis dugmeleri ile
// sayfa eklenir/gecilir, sayfa gecisinde panel agaci kaydedilip geri yuklenir
// → her sayfa baska bir exe'yi ayri yerlesimle analiz edebilir).
//
// FirstLook : TabBar (Projeler | PackerViewer) + son acilan exe/dll ListBox
//             + "Proje Ac" / "Process Sec" dugmeleri.
// SimRevWorld: mevcut MVP Analyzer motoru (Disasm/Hex/Imports...) + ustte
//             Open/Attach/Save/Inst satiri, ALTINDA arama kutusu + "Alan:"
//             yerlesim secici + en solda PartYonetimPanel (Topmost acikken
//             panellerin ustune biner, kapaliyken paneller daralip saga
//             kayar — SimRevWorld'e ozgu, sayfalar arasi hic kaybolmaz):
//               * Instance Manager (liste + checkbox + ekle/sil)
//                   - icinde en altta Tab Manager (secili instance'a sekme)
//               * Panel Manager (en altta): panel listesi + tablar, tikla →
//                 odak → kenar yanip soner; bastaki isaret tablari gizler;
//                 paneller hangi sayfada gorunur; sayfaya surukle-birak.
// Resources : sistem kaynaklari sayfasi (motor/surum/kisayollar).
#pragma once
#include <string>
#include <vector>
#include <functional>

namespace sys {

struct InstBrief { int slot; std::string name; bool loaded; };

// main.cpp'in sagladigi baglam (Win32/dialog bagimlilikleri kabuktan ayrilir)
struct SysCtx {
    std::function<void()> openFile;                       // Dosya > Ac
    std::function<void()> attachProcess;                  // Process Sec
    std::function<void()> saveFile;                       // Save
    std::function<std::vector<InstBrief>()> listInstances;
    std::function<void(int slot)> selectInstance;
    std::function<void(int slot)> removeInstance;
    std::function<void(const char* query)> gotoAddress;   // arama kutusu Enter
};

enum { SYS_FIRSTLOOK = 0, SYS_SIMREV = 1, SYS_RESOURCES = 2, SYS_COUNT = 3 };

void SystemTabInit(SysCtx ctx);
void SystemTabFrame();                    // her kare (main.cpp yerine FormFrame)

// ---- programatik erisim (main + testler) -----------------------------------
int  SysActiveTab();
void SysSetTab(int idx);
int  SysPageCount(int tabIdx);
void SysAddPage(int tabIdx);              // yuvarlak "+" davranisi
void SysSetPage(int tabIdx, int pageIdx);
void SysNotifyProjectOpened(const std::string& path, const std::string& name);
std::vector<std::string> SysRecents();
bool SysPartVisible();                    // PartYonetimPanel acik mi
bool SysPartTopmost();
void SysSetPartTopmost(bool on);
void SysGetFormArea(int* x, int* y, int* w, int* h);     // test
int  SysSelectedInstanceSlot();           // Instance Manager secimi

} // namespace sys
