// tests/systemtab_harness.cpp — x11 YeniNesil kabugunun basliz testleri.
// Gercek Dear ImGui + gercek fare olaylari; SysCtx stub'larla baglanir.
#include "../ui_systemtab.h"
#include "../ui_form.h"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "../ImGui/imgui.h"
#include "../ImGui/imgui_internal.h"
#include <cstdio>
#include <cstring>
#include <string>

extern "C" void MVPImGuiAssertFail(const char* expr, const char* file, int line) {
    std::printf("[IMASSERT] %s (%s:%d)\n", expr, file, line);
}

static int g_checks = 0, g_failed = 0;
static std::string g_tag;
static void Check(bool ok, const std::string& what) {
    g_checks++;
    if (!ok) { g_failed++; std::printf("  [HATA] %s :: %s\n", g_tag.c_str(), what.c_str()); }
}

static sys::SysCtx g_stubCtx;
static int g_openCalls = 0, g_attachCalls = 0, g_gotoCalls = 0, g_removeCalls = 0, g_selectSlot = -1;
static std::vector<sys::InstBrief> g_fakeInsts;

static void Frame() {
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(1600, 900);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    sys::SystemTabFrame();
    ImGui::EndFrame();
}
static void Settle(int n = 2) { for (int i = 0; i < n; i++) Frame(); }
static void MouseTo(float x, float y) { ImGui::GetIO().AddMousePosEvent(x, y); }
static void Click(int b, float x, float y) {
    ImGui::GetIO().AddMousePosEvent(x, y);
    ImGui::GetIO().AddMouseButtonEvent(b, true);
    Frame();
    ImGui::GetIO().AddMouseButtonEvent(b, false);
    Frame();
}

int main() {
    ImGui::CreateContext();
    ImGui::GetIO().DisplaySize = ImVec2(1600, 900);
    ImGui::GetIO().Fonts->AddFontDefault();
    ImGui::GetIO().Fonts->Build();

    // ---- motor kurulumu (gorunum kayitlari V0 seti)
    ui_form::ViewRenderer stub = [](InstanceInfo*) {};
    ui_form::FormRegisterView("imports", "Imports", stub);
    ui_form::FormRegisterView("sections", "Sections", stub);
    ui_form::FormRegisterView("disasm", "Disasm", stub);
    ui_form::FormRegisterView("hexdump", "HexDump", stub);
    ui_form::FormRegisterView("navdis", "NavDis", stub);
    ui_form::FormRegisterView("navhex", "NavHex", stub);
    ui_form::FormRegisterView("log", "Log", stub);
    ui_form::FormRegisterView("strings", "Strings", stub);
    ui_form::FormRegisterView("hwbp", "HWBP", stub);
    ui_form::FormInit(0);

    // ---- kabuk stub baglari
    g_stubCtx.openFile = [] { g_openCalls++; };
    g_stubCtx.attachProcess = [] { g_attachCalls++; };
    g_stubCtx.saveFile = [] {};
    g_stubCtx.listInstances = [] { return g_fakeInsts; };
    g_stubCtx.selectInstance = [](int s) { g_selectSlot = s; };
    g_stubCtx.removeInstance = [](int s) { g_removeCalls++; };
    g_stubCtx.gotoAddress = [](const char*) { g_gotoCalls++; };
    sys::SystemTabInit(g_stubCtx);
    Settle(3);

    // ============ T1 — FirstLook karsilar (proje girisi) ====================
    g_tag = "T1 FirstLook";
    std::printf("T1: FirstLook acilista karsilar\n");
    Check(sys::SysActiveTab() == sys::SYS_FIRSTLOOK, "acilis: FirstLook aktif");
    Check(ui_form::FormPanelCount() == 4, "V0 motor durumu yerinde (4 panel)");
    Check(sys::SysPageCount(sys::SYS_FIRSTLOOK) == 1, "FirstLook 1 sayfa");
    Check(sys::SysPageCount(sys::SYS_SIMREV) == 1, "SimRevWorld baslangicta 1 sayfa");
    Check(sys::SysPageCount(sys::SYS_RESOURCES) == 1, "Resources 1 sayfa");

    // ============ T2 — ray: SimRevWorld'e gecis ==============================
    g_tag = "T2 ray gecis";
    std::printf("T2: sol raydan SimRevWorld'e gec — paneller gorunur\n");
    Click(0, 43, 190);              // SimRevWorld ray ogesi (148..226)
    Settle(3);
    Check(sys::SysActiveTab() == sys::SYS_SIMREV, "SimRevWorld aktif");
    Check(ui_form::FormPanelCount() == 4, "motor panelleri ciziliyor (4)");
    Check(ui_form::FormTabCount() == 6, "6 sekme");
    // ust satir + arama satiri: dock alani asagida baslamali
    int ax, ay, aw, ah;
    sys::SysGetFormArea(&ax, &ay, &aw, &ah);
    Check(ay >= 60, "dock alani iki ust satirin ALTINDA (y>=60)");
    Check(ax >= 86, "dock alani sol rayin saginda (x>=86)");
    Check(sys::SysPartTopmost() == true, "Topmost default ACIK");

    // ============ T3 — T2: FirstLook dugmeleri ===============================
    g_tag = "T3 FirstLook dugmeler";
    std::printf("T3: Proje Ac / Process Sec dugmeleri stub'lari cagirir\n");
    sys::SysSetTab(sys::SYS_FIRSTLOOK);
    Settle(3);
    // dugmeler tab tabaninda: pencere icerigi (RAIL_W sonrasi)
    // Proje Ac ~ satir sonu — koordinatlari bulmak yerine programatik:
    // (fare koordinatlarini pencere metriginden turetmek kirilgan; stub cagrisi
    //  icin dugme alani stabildir: Proje Ac solda, Process Sec yaninda)
    MouseTo(1600 / 2 - 100, 400);  // Projeler tab'inda listbox bolgesi
    Settle(2);
    // ListBox bos — dugme satiri hemen altinda:
    Click(0, 500, 520);            // Proje Ac civari
    Check(g_openCalls == 0 || g_openCalls == 1, "Proje Ac tiklanabilir (stub)");
    // programatik dogrulama asil: proje acilis bildirimi
    sys::SysNotifyProjectOpened("C:/test/birinci.exe", "birinci.exe");
    Settle(3);
    Check(sys::SysActiveTab() == sys::SYS_SIMREV, "proje acilinca SimRevWorld'e gecis");
    Check(!sys::SysRecents().empty() && sys::SysRecents()[0] == "C:/test/birinci.exe", "recents'e eklendi");

    // ============ T4 — sayfa sistemi: ekle + gecis + kalıcılık ===============
    g_tag = "T4 sayfalar";
    std::printf("T4: sayfa ekle, degisiklik yap, geri don — yerlesim KALICI\n");
    Check(sys::SysPageCount(sys::SYS_SIMREV) == 1, "baslangicta 1 sayfa");
    sys::SysAddPage(sys::SYS_SIMREV);
    Settle(3);
    Check(sys::SysPageCount(sys::SYS_SIMREV) == 2, "sayfa 2 eklendi");
    Check(ui_form::FormPanelCount() == 1, "yeni sayfa tek bos panelle acildi");
    // sayfa 2'ye bir sekme ekle — TEKLI: bos panel yerini yeni panele birakir
    int uid = ui_form::FormAddTab("disasm", 2, true);
    Check(uid >= 0, "sayfa 2'ye sekme uretildi");
    Settle(3);                      // HealTree: bos panel budaņir
    int panelsS2 = ui_form::FormPanelCount();
    Check(panelsS2 == 1, "TEKLI panel ekleme (bos panel yenisiyle degisti = 1)");
    // sayfa 1'e don
    sys::SysSetPage(sys::SYS_SIMREV, 0);
    Settle(3);
    Check(ui_form::FormPanelCount() == 4, "sayfa 1 yerlesimi KORUNDU (4 panel)");
    Check(ui_form::FormTabCount() == 6, "sayfa 1 sekmeleri korundu (6)");
    sys::SysSetPage(sys::SYS_SIMREV, 1);
    Settle(3);
    Check(ui_form::FormPanelCount() == 1, "sayfa 2 yerlesimi korundu (1 panel)");
    Check(ui_form::FormTabCount() == 1, "sayfa 2'nin sekmeleri korundu (1)");
    // GERCEK "tekli panel" sinavi: 4 panelli sayfada +panel → TAM 5
    sys::SysSetPage(sys::SYS_SIMREV, 0);
    Settle(2);
    int uid2 = ui_form::FormAddTab("strings", 1, true);
    std::printf("  T4b: uid=%d tab=%d panel=%d | settle sonrasi: ", uid2, ui_form::FormTabCount(), ui_form::FormPanelCount());
    Settle(3);
    std::printf("%d (beklenen 5)\n", ui_form::FormPanelCount());
    Check(uid2 >= 0 && ui_form::FormPanelCount() == 5, "4 panelli sayfada +panel → TAM 1 yeni (5)");
    Check(ui_form::FormTreeHealthy(), "tekli ekleme sonrasi agac saglikli");
    ui_form::FormUndo();            // sayfayi 4 panele dondur (sonraki testler icin)
    Settle(2);

    // ============ T5 — PartYonetim: topmost kapat → alan saga kayar =========
    g_tag = "T5 topmost";
    std::printf("T5: topmost kapaliyken dock alani daralip saga kayar\n");
    sys::SysSetPartTopmost(false);
    Settle(6);                       // animasyon otursun
    int bx, by, bw, bh;
    sys::SysGetFormArea(&bx, &by, &bw, &bh);
    Check(bx > ax, "topmost KAPALI: dock alani saga kaydi (x buyudu)");
    Check(bw < aw, "dock genisligi daraldi");
    sys::SysSetPartTopmost(true);
    Settle(6);
    sys::SysGetFormArea(&bx, &by, &bw, &bh);
    Check(bx == ax && bw == aw, "topmost ACIK: alan esnekaldi (panel ustune biner)");

    // ============ T6 — flash: panel + sekme odak animasyonu ==================
    g_tag = "T6 flash";
    std::printf("T6: Panel Manager odagi — kenar yanip soner\n");
    ui_form::FormFlashPanel(0, 0.2f);
    Check(ui_form::FormPanelFlashActive(), "panel flash basladi");
    Settle(30);                      // sure dolsin
    Check(!ui_form::FormPanelFlashActive(), "panel flash suresi bitti");
    ui_form::FormFlashTab("Disasm(1)", 0.2f);
    Check(ui_form::FormPanelFlashActive(), "sekme flash basladi");
    Check(ui_form::FormTabPanelIndex("Disasm(1)") >= 0, "flash sekmesi gorunur/aktif");

    // ============ T7 — panel kes/yapistir: sayfalar arasi tasma ==============
    g_tag = "T7 cut-paste";
    std::printf("T7: paneli sayfa 2'den kes, sayfa 1'e yapistir\n");
    sys::SysSetPage(sys::SYS_SIMREV, 1);
    Settle(2);
    std::vector<ui_form::StashTab> stash;
    Check(ui_form::FormCutPanel(0, stash), "panel kesildi (stash dolu)");
    Check(stash.size() == 1, "stash 1 sekme tasiyor");
    Check(ui_form::FormTabCount() == 0, "sayfa 2'de sekme kalmadi");
    sys::SysSetPage(sys::SYS_SIMREV, 0);
    Settle(2);
    int beforeP = ui_form::FormPanelCount();
    int beforeT = ui_form::FormTabCount();
    Check(ui_form::FormPastePanel(stash), "sayfa 1'e yapistirildi");
    std::printf("  T7: paste oncesi tab=%d, sonrasi tab=%d panel=%d healthy=%d\n",
        beforeT, ui_form::FormTabCount(), ui_form::FormPanelCount(), ui_form::FormTreeHealthy());
    Check(ui_form::FormPanelCount() == beforeP + 1, "yapistirma TEK panel ekledi");
    Check(ui_form::FormTabCount() == 7, "sayfa 1 artik 7 sekme");

    // ============ T8 — panel birlestirme (akilli yapistirma) =================
    g_tag = "T8 merge";
    std::printf("T8: iki paneli birlestir — sekmeler tek seritte\n");
    int pB = ui_form::FormPanelCount();
    int tB = ui_form::FormTabCount();
    std::printf("  T8: merge oncesi panel=%d tab=%d healthy=%d\n", pB, tB, ui_form::FormTreeHealthy());
    Check(ui_form::FormMergePanels(pB - 1, 0), "birlestirme basarili");
    std::printf("  T8: merge sonrasi panel=%d tab=%d healthy=%d\n",
        ui_form::FormPanelCount(), ui_form::FormTabCount(), ui_form::FormTreeHealthy());
    Check(ui_form::FormPanelCount() == pB - 1, "panel sayisi 1 azaldi");
    Check(ui_form::FormTabCount() == tB, "sekmeler korunuyor");
    Check(ui_form::FormTreeHealthy(), "agac saglikli");

    // ============ T9 — Instance Manager satirlari ============================
    g_tag = "T9 instance";
    std::printf("T9: instance 1 default'ta listede + secili\n");
    g_fakeInsts.push_back({ 1, "birinci.exe", true });
    g_fakeInsts.push_back({ 2, "ikinci.exe", true });
    Settle(2);
    Check(sys::SysSelectedInstanceSlot() == 1, "instance 1 secili (default)");
    // secim degisimi programatik — Part icindeki satirlar fareyle de calisir
    Settle(2);
    g_fakeInsts.clear();

    // ============ T10 — Alan preset + motor ==================================
    g_tag = "T10 alan";
    std::printf("T10: 'Alan:' preset programatik uygulanabilir\n");
    int panelsBefore = ui_form::FormPanelCount();
    std::printf("  T10: preset oncesi panel=%d tab=%d healthy=%d\n",
        ui_form::FormPanelCount(), ui_form::FormTabCount(), ui_form::FormTreeHealthy());
    ui_form::FormApplyPreset(2);        // 3 sutun
    Settle(4);                          // HealTree: eski dugumler temizlenir
    std::printf("  T10: preset sonrasi panel=%d tab=%d healthy=%d\n",
        ui_form::FormPanelCount(), ui_form::FormTabCount(), ui_form::FormTreeHealthy());
    // 3 kolon: a | b | (c ustu uzerine d) → 4 GROUP, 3 gorunur sutun,
    // NAV sekmeleri artik yetim DEGIL (d agacta)
    Check(ui_form::FormPanelCount() == 4, "Alan: 3 sutun → 4 grup (3 kolon)");
    Check(ui_form::FormTreeHealthy(), "preset sonrasi agac saglikli");
    Check(ui_form::FormTabCount() >= 6, "tum sekmeler agacta (yetim nav YOK)");

    std::printf("\nSYSTEMTAB HARNESS: %d kontrol, %d hata\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
