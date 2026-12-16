#pragma once

// ui_designs.h — x3: 10 farklı UI kabuk tasarımı (aynı motor, aynı gerçek
// renderer'lar). main.cpp kare döngüsü g_uiDesign > 0 iken klasik panel
// yerleşimi yerine RenderUiDesignFrame() çağırır. Tasarım, derleme anındaki
// UI_DESIGN_BUILD makrosuyla (0 = klasik) exe'ye gömülür; F9 ile canlı
// değiştirilebilir.
//
// Bu başlık bilinçli olarak bağımsızdır: yalnızca ileri bildirimler, böylece
// hem main.cpp hem test düzeneği (kendi köprü uygulamalarıyla) içerir.

struct ImFont;
struct InstanceInfo;

extern int g_uiDesign;          // 0 = klasik arayüz, 1..10 = tasarım N

void RenderUiDesignFrame();     // her karede klasik yerleşim yerine çağrılır
const char* UiDesignName(int d);  // tasarımın kısa adı (pencere başlığı için)

// --- main.cpp köprüleri (ui_designs*.cpp bunları çağırır) ---
void MVP_RenderTab(int tab, InstanceInfo* inst);      // 0 Disasm 1 Hex 2 Imports 3 Sections 4 Strings
void MVP_DoOpen();                                    // dosya aç (uygulamanın diyalog akışı)
void MVP_DoAttach();                                  // süreç ekle diyalogu
void MVP_Goto(unsigned long long addr, InstanceInfo* inst);          // geçmişe kaydeder
void MVP_SetView(unsigned long long addr, InstanceInfo* inst);       // kaydırmada: geçmiş YOK
void MVP_NavBack(InstanceInfo* inst);
void MVP_NavForward(InstanceInfo* inst);
void MVP_RequestClose();                              // pencereyi kapat
ImFont* MVP_MonoFont();                               // sabit genişlikli yazı tipi (boş olabilir)
float MVP_MonoSize();
const char* MVP_Version();
