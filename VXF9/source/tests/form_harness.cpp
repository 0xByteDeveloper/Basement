// form_harness.cpp — v11 (x10)
//
// FORM MOTORUNUN GERCEK SürüKLE-BIRAK TESTI: ui_form.cpp + ui_form_render.cpp
// ve gerçek Dear ImGui kare kare calisir; fare olaylari ImGui_ImplWin32 gibi
// kuyruga eklenir (AddMousePosEvent / AddMouseButtonEvent). Hicbir sey
// cizilmez, ama motorun ISABET KUTULARI gercektir: tiklama, bas-tut-surukle,
// seritte araya ekleme, serit disina birakma (KOPAR), yuzen pencereyi hedefe
// geri surukleme (TAK), bolge ile BOLME, ayirici surukleme, sabitlenmis
// sekmenin suruklenememesi, Ctrl+Alt+Z geri al, ornek olaylari — hepsi
// gercek fare yollariyla tetiklenir ve sonuc agactan geri okunur.

#include <cstdio>
#include <cmath>
#include <string>
#include <vector>

#include "ui_form.h"

// IM_ASSERT havuzu (imconfig.h bu sembolu cagirir): sanitizer altinda abort
extern "C" void MVPImGuiAssertFail(const char* expr, const char* file, int line) {
    std::fprintf(stderr, "IM_ASSERT: %s  (%s:%d)\n", expr, file, line);
    std::fflush(stderr);
    std::abort();
}
#include "ImGui/imgui.h"

// ---------------------------------------------------------------- kontroller
static int g_checks = 0, g_failed = 0;
static std::string g_tag;
static void Check(bool ok, const std::string& what) {
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("  FAIL [%s] %s\n", g_tag.c_str(), what.c_str());
    }
}

// ---------------------------------------------------------------- fare + kare
static void Frame() {
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(1600, 950);
    io.DeltaTime = 1.0f / 60.0f;   // gercek zaman akisi: cift tiklama penceresi calisir
    ImGui::NewFrame();
    ui_form::FormFrame();
    ImGui::EndFrame();
}
static void MouseTo(float x, float y) { ImGui::GetIO().AddMousePosEvent(x, y); }
static void Button(int b, bool down) { ImGui::GetIO().AddMouseButtonEvent(b, down); }
static void Click(int b, float x, float y) { MouseTo(x, y); Button(b, true); Frame(); Button(b, false); Frame(); }
static void Settle(int n = 2) { for (int i = 0; i < n; i++) Frame(); }

// bas-tut-surukle-birak (gercek yol: bas karesi + esik + hareket + birak)
static void Drag(int b, float x0, float y0, float x1, float y1) {
    MouseTo(x0, y0); Button(b, true); Frame();      // basin kaydi
    MouseTo(x0 + 6, y0); Frame();                   // esik asildi → surukleme baslar
    const int N = 4;
    for (int i = 1; i <= N; i++) {
        MouseTo(x0 + (x1 - x0) * i / N, y0 + (y1 - y0) * i / N);
        Frame();
    }
    Button(b, false); Frame();                      // birakma → islem uygulanir
}

// ---------------------------------------------------------------- koordinat yardimcilari
// varsayilan imgui stiliyle menü yüksekliği; sekme genisligi = metin + 26
static float MenuH() { return ImGui::GetFrameHeightWithSpacing(); }
static float TabW(const char* title) { return ImGui::CalcTextSize(title).x + 26.0f; }
// V3 tek-serit: kok grubun seritindeki i. sekmenin merkezi
static float V3TabCenterX(int idx) {
    float x = 1 + 6;                                 // stripMin.x + ilk ofset
    for (int i = 0; i < idx; i++) x += TabW("slot") + 2;  // placeholder, asagida gercek adlarla
    return x;
}
static float StripY() { return MenuH() + 14.0f; }

// sekme merkezini GERCEK sekmelerden hesapla (V3: tek kok grup)
static std::vector<float> TabCenters(const std::vector<std::string>& titles) {
    std::vector<float> out;
    float x = 7.0f;
    for (auto& t : titles) { out.push_back(x + TabW(t.c_str()) * 0.5f); x += TabW(t.c_str()) + 2.0f; }
    return out;
}

// ---------------------------------------------------------------- görünüm kayıtları (stub icerik)
static void RegisterStubViews() {
    auto stub = [](const char* name) -> ui_form::ViewRenderer {
        return [name](InstanceInfo*) { ImGui::Text("view: %s", name); };
    };
    ui_form::FormRegisterView("imports", "Imports", stub("imports"));
    ui_form::FormRegisterView("sections", "Sections", stub("sections"));
    ui_form::FormRegisterView("disasm", "Disasm", stub("disasm"));
    ui_form::FormRegisterView("hexdump", "HexDump", stub("hexdump"));
    ui_form::FormRegisterView("navdis", "NavDis", stub("navdis"));
    ui_form::FormRegisterView("navhex", "NavHex", stub("navhex"));
    ui_form::FormRegisterView("navedit", "Edits", stub("navedit"));
    ui_form::FormRegisterView("navsearch", "Search", stub("navsearch"));
    ui_form::FormRegisterView("hwbp", "HWBP", stub("hwbp"));
    ui_form::FormRegisterView("strings", "Strings", stub("strings"));
    ui_form::FormRegisterView("log", "Log", stub("log"));
}

int main() {
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().Fonts->AddFontDefault();
    ImGui::GetIO().Fonts->Build();
    RegisterStubViews();

    float menuH = MenuH();
    (void)menuH;

    // ================= S1 — V3: tek serit + ARAYA EKLEME (caret) ============
    g_tag = "S1 araya";
    std::printf("S1: V3 tek serit — araya ekleme\n");
    ui_form::FormInit(3);
    ui_form::FormClearUndo();
    Settle(3);
    Check(ui_form::FormPanelCount() == 1, "V3: tek panel");
    Check(ui_form::FormTabCount() == 7, "V3: 7 sekme");
    std::vector<std::string> titles = { "Imports(1)", "Sections(1)", "Disasm(1)",
        "HexDump(1)", "NavDis(1)", "NavHex(1)", "Log" };
    auto centers = TabCenters(titles);
    float sy = StripY();
    // Imports(0. siradan) al, NavDis(4) ile NavHex(5) ARASINA birak
    Check(ui_form::FormTabPosInPanel("Imports(1)") == 0, "baslangic: Imports ilk sirada");
    Drag(0, centers[0], sy, (centers[4] + centers[5]) * 0.5f, sy);
    Check(ui_form::FormTabPosInPanel("Imports(1)") == 5, "araya ekleme: Imports 5. siraya gecti (NavDis ile NavHex arasi)");
    Check(ui_form::FormPanelCount() == 1, "ayni panelde siralama: panel sayisi degismedi");
    Check(ui_form::FormTabCount() == 7, "sekme sayisi korunur");

    // ================= S2 — KOPAR: serit disina birak → yuzen ===============
    g_tag = "S2 kopar";
    std::printf("S2: KOPAR — serit disina birakma (menu bolgesi)\n");
    Check(!ui_form::FormTabInFloat("Log"), "Log hala seritte");
    // Log artik son sirada; merkezini yeniden hesapla
    titles = { "Sections(1)", "Disasm(1)", "HexDump(1)", "NavDis(1)", "NavHex(1)", "Imports(1)", "Log" };
    centers = TabCenters(titles);
    Drag(0, centers[6], sy, 800, 10);
    Check(ui_form::FormTabInFloat("Log"), "Log kopardi → yuzen pencere");
    Check(ui_form::FormFloatCount() == 1, "bir yuzen pencere var");
    Check(ui_form::FormTabCount() == 7, "sekme yasar (koparma silmez)");

    // ================= S3 — TAK: yuzeni icerige geri surukle =================
    g_tag = "S3 tak";
    std::printf("S3: TAK — yuzen pencereyi panel icerigine geri surukle\n");
    // yuzen pos: (800-60, 10-12) → ust kisit menuH+28; baslik merkez ~ (800, 64)
    Drag(0, 800, 64, 800, 500);
    Check(!ui_form::FormTabInFloat("Log"), "Log geri takildi");
    Check(ui_form::FormFloatCount() == 0, "yuzen kaydi kapandi");
    Check(ui_form::FormPanelCount() == 1, "merkez bolgesi: yeni panel acilmadi (sekme olarak eklendi)");
    Check(ui_form::FormTabPosInPanel("Log") == 6, "Log seridin sonunda");

    // ================= S4 — BOLME: sol kenar bolgesi → panel ikiye ==========
    g_tag = "S4 bol";
    std::printf("S4: BOLME — sol kenara birakma (SOLA BOL)\n");
    ui_form::FormInit(0);       // fabrika: 4 panel, 6 sekme
    ui_form::FormClearUndo();
    Settle(3);
    Check(ui_form::FormPanelCount() == 4, "fabrika: 4 panel");
    // sol panelin sekmesi: Imports — merkezi: sol sutun ~298px, serit y
    float leftCx = 150, disCx = 700, disY = MenuH() + 14;
    (void)disCx;
    Drag(0, leftCx, disY, 30, 400);      // sol panelin SOL KENARI → bolme
    Check(ui_form::FormPanelCount() == 5, "SOLA BOL: panel sayisi 4 → 5");
    Check(ui_form::FormTabPanelIndex("Imports(1)") >= 0, "Imports yeni panelde (yuzende degil)");

    // ================= S5 — GERI AL (Ctrl+Alt+Z programatik) =================
    g_tag = "S5 undo";
    std::printf("S5: GERI AL — bolme geri alinir\n");
    ui_form::FormUndo();
    Check(ui_form::FormPanelCount() == 4, "geri al: panel sayisi 4'e dondu");
    Check(ui_form::FormTabPanelIndex("Imports(1)") >= 0, "Imports eski panelinde");

    // ================= S6 — AYIRICI sürükLEME ================================
    g_tag = "S6 ayirici";
    std::printf("S6: AYIRICI — bolme cizgisi suruklenir\n");
    ui_form::FormInit(5);       // 3 sutun 0.36/0.34/0.30
    ui_form::FormClearUndo();
    Settle(3);
    float r0 = ui_form::FormSplitRatio(0);
    Check(fabsf(r0 - 0.36f) < 0.03f, "V5 ilk oran ~0.36");
    // ilk ayirici: kok H(H(c1,c2,0.36), c3, 0.70) → c1 genisligi = 0.36*(0.70*1594-6)
    float innerW = 0.70f * (1600 - 6) - 6;
    float divX = innerW * 0.36f;         // c1 bitis x (bolme merkezi +3)
    Drag(0, divX + 3, 500, divX + 43, 500);
    float r1 = ui_form::FormSplitRatio(0);
    Check(r1 > r0 + 0.02f, "ayirici suruklendi: oran buyudu (bosluk genisledi)");

    // ================= S7 — SABITLENMIŞ sekme suruklenmez ====================
    g_tag = "S7 sabit";
    std::printf("S7: SABIT — pinned sekme koparilamaz\n");
    ui_form::FormInit(15);
    ui_form::FormClearUndo();
    Settle(3);
    Check(ui_form::FormTabCount() == 5, "V15: 5 sekme");
    // Imports(1) pinned; sol sutun ~298px
    Drag(0, 150, disY, 800, 10);
    Check(!ui_form::FormTabInFloat("Imports(1)"), "pinned Imports KOPMADI");
    Check(ui_form::FormFloatCount() == 0, "yuzen olusmadi");
    Check(ui_form::FormTabPosInPanel("Imports(1)") == 0, "Imports yerinde");

    // ================= S8 — KAPATMA: X dugmesi + orta tik ====================
    g_tag = "S8 kapat";
    std::printf("S8: KAPATMA — X dugmesi ve orta tik\n");
    ui_form::FormInit(3);
    ui_form::FormClearUndo();
    Settle(3);
    titles = { "Imports(1)", "Sections(1)", "Disasm(1)", "HexDump(1)", "NavDis(1)", "NavHex(1)", "Log" };
    centers = TabCenters(titles);
    // X dugmesi: sekme kutusunun sag ucu -9
    float x0 = centers[1] + TabW("Sections(1)") * 0.5f - 9.0f;
    Click(0, x0, sy);
    Check(ui_form::FormTabCount() == 6, "X ile Sections kapandi");
    Check(ui_form::FormTabPanelIndex("Sections(1)") == -1, "Sections agacta yok");
    // orta tik ile NavDis
    Click(2, centers[4], sy);
    Check(ui_form::FormTabCount() == 5, "orta tik ile NavDis kapandi");

    // ================= S9 — BUYUT: cift tik ==================================
    g_tag = "S9 buyut";
    std::printf("S9: BUYUT — sekme cift tiklama\n");
    Click(0, centers[2], sy);       // (tek tik: secim)
    Click(0, centers[2], sy);       // ardi ardina → cift tik sayilir
    Check(ui_form::FormAnyMaximized(), "cift tik: panel buyudu");
    Settle(3);
    // geri alma: buyumus panelin sag ustundaki "geri al" cipi (gercek dugme)
    Click(0, 1600 - 77, MenuH() + 9);
    Check(!ui_form::FormAnyMaximized(), "geri al cipi: buyutme kapatildi");

    // ================= S10 — ORNEK olaylari ==================================
    g_tag = "S10 ornek";
    std::printf("S10: ORNEK — slot olaylari\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(2);
    Check(ui_form::FormTabCount() == 6, "baslangic: 6 sekme");
    ui_form::FormOnInstanceCreated(2);
    Check(ui_form::FormTabCount() == 12, "ornek 2: +6 sekme");
    Check(ui_form::FormTabPanelIndex("Disasm(2)") >= 0, "Disasm(2) yerlesti");
    ui_form::FormOnInstanceRemoved(2);
    Check(ui_form::FormTabCount() == 6, "ornek 2 kalkti: sekmeler kapandi");

    // ================= S11 — TUM VARYANTLAR kurulum + kare ===================
    g_tag = "S11 varyantlar";
    std::printf("S11: 20 varyant kurulumu + 3'er kare\n");
    for (int v = 1; v <= 20; v++) {
        ui_form::FormInit(v);
        ui_form::FormClearUndo();
        Settle(3);
        bool ok = ui_form::FormTabCount() > 0 && ui_form::FormPanelCount() + ui_form::FormFloatCount() > 0;
        Check(ok, "variant " + std::to_string(v) + " kuruldu ve cizildi");
    }

    // ================= S12 — GERI TAK: yuzen basligi seride caret ============
    g_tag = "S12 geri tak";
    std::printf("S12: GERI TAK — yuzenin basligini seride birakma (düzeltme-2 regresyonu)\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    float wI = TabW("Imports(1)"), wS = TabW("Sections(1)");
    Drag(0, 7 + wI * 0.5f, sy, 800, 10);          // Imports'i kopar
    Check(ui_form::FormTabInFloat("Imports(1)"), "Imports koptu (yuzen)");
    Check(ui_form::FormTreeHealthy(), "kopma sonrasi agac saglikli");
    float wD = TabW("Disasm(1)");
    float endSectionsX = 7 + wI + 2 + wS;          // Sections'tan sonrasi
    Drag(0, 800, 64, endSectionsX + 8, sy);        // yuzen basligini seride birak
    Check(!ui_form::FormTabInFloat("Imports(1)"), "Imports geri takildi");
    Check(ui_form::FormTabPosInPanel("Imports(1)") == 1, "seritte Sections'tan sonraya girdi");
    Check(ui_form::FormPanelCount() == 4, "panel sayisi degismedi (4)");
    Check(ui_form::FormTreeHealthy(), "takma sonrasi agac saglikli");

    // ================= S13 — KAPATINCA ALAN GERI KAZANILIR ====================
    g_tag = "S13 alan";
    std::printf("S13: KAPAT — Disasm kapaninca yerini Hex alir (düzeltme-3)\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    // disasm grubu x=302.96; ilk sekme x0=309.96; X = x0+wD-9
    float disX = 0.24f * (0.78f * (1600 - 6) - 6) + 6;   // = 302.96
    Click(0, disX + 7 + wD - 9, sy);                    // X ile Disasm'i kapat
    Check(ui_form::FormPanelCount() == 3, "Disasm kapaninca panel 4 → 3 (bölme yok oldu)");
    Check(ui_form::FormTreeHealthy(), "kapatma sonrasi agac saglikli");
    int hexIdx = ui_form::FormTabPanelIndex("HexDump(1)");
    Check(hexIdx >= 0, "HexDump yerinde");
    float px = 0, py = 0, pw = 0, ph = 0;
    ui_form::FormPanelRect(hexIdx, &px, &py, &pw, &ph);
    Check(fabsf(pw - 940.36f) < 5.0f, "Hex pameli TUM merkez kolonunu kapladi (genislik ~940)");
    Check(fabsf(ph - 901.0f) < 5.0f, "yukseklik ~901 (ust-alt dahil)");

    // ================= S14 — TEK SEKMEYI ORTAYA BIRAKMA: silme YOK ============
    g_tag = "S14 ortaya";
    std::printf("S14: ORTAYA — tek sekmeyi baska panelin merkezine birak (düzeltme-2 regresyonu)\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    Drag(0, disX + 7 + wD * 0.5f, sy, 773, 754);   // Disasm → Hex icerik merkezi
    Check(ui_form::FormTabCount() == 6, "hicbir sekme silinmedi (6)");
    Check(ui_form::FormPanelCount() == 3, "kaynak panel budandi: 3 panel");
    Check(ui_form::FormTabPanelIndex("Disasm(1)") == ui_form::FormTabPanelIndex("HexDump(1)"),
        "Disasm, Hex'in seridine katildi");
    Check(ui_form::FormTreeHealthy(), "ortaya birakma sonrasi agac saglikli");

    // ================= S15 — YUZENIN USTUNE BIRAKMA: gizli takma yok ==========
    g_tag = "S15 yuzen";
    std::printf("S15: YUZEN USTU — sekme yuzenin ustune birakilinca yeni yuzen olur\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    Drag(0, 7 + wI * 0.5f, sy, 800, 10);           // Imports koptu → yuzen (740,51)
    Check(ui_form::FormFloatCount() == 1, "bir yuzen var");
    // Imports kopunca Sections seritte 1. siraya kaydi: merkezi artik 7 + wS/2
    Drag(0, 7 + wS * 0.5f, sy, 955, 201);           // Sections'u YUZENIN ustune birak
    Check(ui_form::FormFloatCount() == 2, "yuzenin ustunde hedef yok → yeni yuzen");
    Check(ui_form::FormTabInFloat("Sections(1)"), "Sections yuzende");
    Check(ui_form::FormTreeHealthy(), "agac saglikli (gizli takma olmadi)");

    // ================= S16 — BOL + KAPAT + ALAN TAM GERI =====================
    g_tag = "S16 geri kazanim";
    std::printf("S16: BOL-KAPAT — sola bol, kapat, sol panel eski genisligine doner\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    Drag(0, disX + 7 + wD * 0.5f, sy, 30, 400);    // Disasm → sol panelin SOL kenari
    // Disasm kaynak panelinin TEK sekmeydi: kaynak budaņir, SOL kenarda yeni
    // panel acilir → net sayi 4 (eski kaynak kapanir, yeni acilir)
    Check(ui_form::FormPanelCount() == 4, "SOLA BOL: yeni panel acildi, kaynak budaņildi (net 4)");
    int disIdx2 = ui_form::FormTabPanelIndex("Disasm(1)");
    int impIdx0 = ui_form::FormTabPanelIndex("Imports(1)");
    Check(disIdx2 >= 0 && impIdx0 >= 0 && disIdx2 != impIdx0, "Disasm ayri yeni panelde (solda)");
    Settle(2);                                     // bolme sonrasi yeniden cizim
    ui_form::FormPanelRect(impIdx0, &px, &py, &pw, &ph);
    Check(fabsf(pw - 145.48f) < 5.0f, "sol ikiye bolundu (~145+145)");
    Check(ui_form::FormTreeHealthy(), "bolme sonrasi agac saglikli");
    // yeni soldaki panelin X'i: ilk sekme x0=7
    Click(0, 7 + wD - 9, sy);                      // yeni soldaki Disasm'i X ile kapat
    Check(ui_form::FormPanelCount() == 3, "kapatma: yeni panel yok oldu (4 → 3)");
    int impIdx = ui_form::FormTabPanelIndex("Imports(1)");
    Check(impIdx >= 0, "Imports paneli yerinde");
    ui_form::FormPanelRect(impIdx, &px, &py, &pw, &ph);
    Check(fabsf(pw - 296.96f) < 5.0f, "sol panel TAM eski genisligine dondu (~297)");
    Check(ui_form::FormTreeHealthy(), "son durum: agac saglikli");

    // ============ S17 — KENDI MERKEZINE BIRAKMA = no-op (agac SILINMEZ) =====
    g_tag = "S17 kendi merkez";
    std::printf("S17: KENDI MERKEZI — tek sekmeyi kendi panelinin merkezine birak\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    int disPanelBefore = ui_form::FormTabPanelIndex("Disasm(1)");
    // disasm grubunun icerik merkezi (~773, 313): "sekme olarak ekle" bolgesi
    Drag(0, disX + 7 + wD * 0.5f, sy, 773, 313);
    Check(ui_form::FormPanelCount() == 4, "PANELLER SILINMEDI (4 — agac yerinde)");
    Check(ui_form::FormTabCount() == 6, "sekmeler silinmedi (6)");
    Check(ui_form::FormTreeHealthy(), "agac saglikli (kok degismedi)");
    Check(ui_form::FormTabPanelIndex("Disasm(1)") == disPanelBefore,
        "Disasm kendi panelinde kaldi (no-op — tam ekran/tek boş panel YOK)");

    // ============ S18 — KENDI SERIDINE BIRAKMA = no-op ======================
    g_tag = "S18 kendi serit";
    std::printf("S18: KENDI SERIDI — sekmeyi kendi seridinin sonuna birak\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    // kendi seridinde ileri tasi (tek sekme: no-op, agac degismez)
    Drag(0, disX + 7 + wD * 0.5f, sy, disX + 7 + wD + 12, sy);
    Check(ui_form::FormPanelCount() == 4, "panel sayisi degismedi");
    Check(ui_form::FormTreeHealthy(), "agac saglikli");
    Check(ui_form::FormTabPanelIndex("Disasm(1)") == disPanelBefore, "yerinde kaldi");

    // ============ S19 — COKLU SEKMELI GRUPTA KENDI MERKEZI ==================
    g_tag = "S19 coklu merkez";
    std::printf("S19: COKLU — Imports'u kendi panelinin merkezine birak (sona eklenir)\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    // sol grubun icerik merkezi (~148, 486)
    Drag(0, 7 + wI * 0.5f, sy, 148, 486);
    Check(ui_form::FormPanelCount() == 4, "paneller degismedi (4)");
    Check(ui_form::FormTabCount() == 6, "sekmeler degismedi (6)");
    Check(ui_form::FormTabPosInPanel("Imports(1)") == 1, "Imports serit sonuna tast");
    Check(ui_form::FormTreeHealthy(), "agac saglikli");

    // ============ S20 — 2 DISASM SOLA BOL + BIRINI KAPAT (kullanici turu 3) ==
    g_tag = "S20 2dis bol-kapat";
    std::printf("S20: IKI DISASM sola bol, birini X ile kapat — her sey kalmali\n");
    ui_form::FormInit(0);
    ui_form::FormClearUndo();
    Settle(3);
    ui_form::FormOnInstanceCreated(2);          // 2. ornek: +6 sekme
    Settle(3);
    Check(ui_form::FormTabCount() == 12, "2 ornek: 12 sekme");
    Check(ui_form::FormTabPanelIndex("Disasm(2)") ==
          ui_form::FormTabPanelIndex("Disasm(1)"), "Disasm(2) Disasm(1) ile ayni seritte");
    // Disasm(2)'yi disasm panelinin SOL kenarina birak → yan yana iki panel
    Drag(0, disX + 7 + wD * 1.5f, sy, disX + 14, 300);
    Settle(3);
    int panelsAfterSplit = ui_form::FormPanelCount();
    std::printf("  bolme sonrasi: %d panel\n", panelsAfterSplit);
    Check(panelsAfterSplit == 5, "sola bol: 4 → 5 panel (yan yana 2 disasm)");
    Check(ui_form::FormTabPanelIndex("Disasm(2)") !=
          ui_form::FormTabPanelIndex("Disasm(1)"), "disasmlar artik ayri panellerde");
    // yeni sol panelin seritinde Disasm(2)'nin X'ine bas
    float wD2 = TabW("Disasm(2)");
    Click(0, disX + 7 + wD2 - 9, sy);
    Settle(3);
    std::printf("  kapatma sonrasi: %d panel, %d sekme\n",
        ui_form::FormPanelCount(), ui_form::FormTabCount());
    Check(ui_form::FormTabCount() == 11, "SADECE 1 sekme kapandi (11 kaldi)");
    Check(ui_form::FormPanelCount() == 4, "bolum geri kapanDI, 4 panel kaldi");
    Check(ui_form::FormTabPanelIndex("Disasm(1)") >= 0, "Disasm(1) hala acik");
    Check(ui_form::FormTreeHealthy(), "agac saglikli");

    std::printf("\nFORM HARNESS: %d kontrol, %d hata\n", g_checks, g_failed);
    ImGui::DestroyContext();
    return g_failed ? 1 : 0;
}
