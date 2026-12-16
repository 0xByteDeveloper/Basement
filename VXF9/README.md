# MVPimguiForm_YeniNesilX_F9 — Kaynak Kod (v10 / x8)

Bu klasör **MVPimguiForm_YeniNesilX_F9**'un tam kaynak kodudur. Bu exe,
**KlasikX derlemesidir**: F9'e basınca açılan canlı tasarım seçicisinde
**"KlasikX — KLASIK + x1 sol ray + x2 ciron daralt + x3 alan modlari"**
(tasarım **61**) **seçili** gelir.

- Orijinal x64 exe md5: `89d3b62ce3145ae978dff3d2967dc516` (5.309.440 bayt)
- Orijinal x86 exe md5: `8555c821a9f1c161f2e8cce8acb869fb`

## KlasikX ne demek (3 kural)

| Kural | Açıklama |
| --- | --- |
| **x1 SOL RAY** | 64px sol ray, tek harf ikon + kısa ad (D/Disasm, H/Hex...). Ray 5 görünüm seçer: Disasm, Hex, Imports, Sections, Strings |
| **x2 CİRON DARALT** | Rayın sol kenarındaki yuvarlak çiron düğme: tıkla → ray 26px ince şeride daralır; tekrar tıkla → geri açılır |
| **x3 ALAN MODLARI** | "ALAN:" çubuğundan çalışma alanı dağılımı: ÜST-ALT 2, YAN-YANA 2, ÜÇ SÜTUN, L KÖŞE, 2x2 DÖRTLÜ, FOKUS |

## F9 tasarım seçicisi

Her exe'de **F9** ile 82 düzenin tamamı canlı seçilir (seçim anında uygulanır,
F9 kapatır):

`0 Klasik · D1-D20 · T1-T20 · U1-U20 · 61 KlasikX · Y1-Y20 (x1x2x3 kollu)`

Bu derlemede gömülü varsayılan (seçili) tasarım: **61 = KlasikX**
(`-DUI_DESIGN_BUILD=61`, `ui_designs.cpp` içinde `g_uiDesign` başlangıç değeri).

## İçerik

| Klasör / dosya | Açıklama |
| --- | --- |
| `source/` | Tam derleme ağacı: `main.cpp`, `ui_designs*.cpp` (82 tasarım), `ui_features*` (F8 Özellik Merkezi), `InstanceManager.h`, `ImGui/`, `tests/`, MSVC projeleri |
| `Lib/x64`, `Lib/x86` | Capstone statik kütüphaneleri (`.a` + `.lib`) |
| `zig_shims/` | Zig ile çapraz derleme için Win32 başlık dolapları |
| `build_KlasikX.sh` | Tek komutla KlasikX derlemesi (x64 / x86) |

## Derleme

### Yol 1 — Zig (test edildi)

```bash
./build_KlasikX.sh x64   # -> build-x64/MVPimguiForm_YeniNesilX_F9.exe
./build_KlasikX.sh x86   # -> build-x86/MVPimguiForm_YeniNesilX_F9.exe
```

Bağlantı capstone (`Lib/<arch>`), d3d11, dxgi, dwmapi, psapi, comdlg32 ve
standart Win32 kütüphaneleriyle yapılır; script PE başlığını GUI subsystem'e
(2) yamar (konsol penceresi açılmaz).

### Yol 2 — Windows + Visual Studio

`source/MVPimguiForm.vcxproj`'yi VS2022'de aç, C/C++ → Preprocessor →
Preprocessor Definitions'a ekle: `UI_DESIGN_BUILD=61`, Linker → Additional
Library Directories: `..\Lib\x64`.

## Diğer exe'ler aynı kaynaktan

Aynı kaynak `-DUI_DESIGN_BUILD=N` ile 81 farklı exe üretir
(`source/scripts/build_ui_designs.sh`): 0-60 = klasik + D + T + U serisi,
**61 = KlasikX (bu exe)**, 62-81 = Y1-Y20 temaları (hepsi x1/x2/x3 kollu).

## Testler

Gerçek renderer harness: 2.827 kare, 157 kontrol, 0 hata.
