# MVPimguiForm_YeniNesilX_F9 — Kaynak Kod (v12, 2026-12-16)

Bu klasör **MVPimguiForm_YeniNesilX_F9**'un tam kaynak kodudur:
x11 **YeniNesil kabuğu** (sol ray + sayfa sistemi) + **F09 "Izgara"** form preset'i
(`MVP_FORM_VARIANT=9`) ile derlenmiş tek exe üretir.

## İçerik

| Klasör / dosya | Açıklama |
| --- | --- |
| `source/` | Tam derleme ağacı: `main.cpp`, `ui_form.*`, `ui_systemtab.*`, `InstanceManager.h`, `GUI_Skills.*`, `ImGui/`, `tests/`, MSVC projesi (`.vcxproj`) |
| `Lib/x64`, `Lib/x86` | Capstone statik kütüphaneleri (`.a` + `.lib`) |
| `zig_shims/` | Zig ile çapraz derleme için gerekli Win32 başlık dolapları |
| `build_F9.sh` | F9 derleme scripti (x64 / x86) |

## Derleme

### Yol 1 — Zig ile çapraz derleme (test edildi)

Zig 0.11+ kurulu olmalı (`zig` PATH'te):

```bash
./build_F9.sh x64   # -> MVPimguiForm_YeniNesilX_F9.exe (x64)
./build_F9.sh x86   # -> MVPimguiForm_YeniNesilX_F9.exe (x86)
```

Bağlantı capstone (`Lib/<arch>`), d3d11, dxgi, dwmapi, psapi, comdlg32 ve
standart Win32 kütüphaneleriyle yapılır; script PE başlığını GUI subsystem'e
(2) yamar, böylece konsol penceresi açılmaz.

### Yol 2 — Windows + Visual Studio

`source/MVPimguiForm.vcxproj`'yi VS2022'de aç:

1. C/C++ → Preprocessor → Preprocessor Definitions'a ekle:
   `MVP_NORMAL_FORM;MVP_FORM_VARIANT=9`
2. Linker → Additional Library Directories: `..\Lib\x64`
3. Platform: x64 / Win32

## Variant sistemi

Aynı kaynak ağacı `-DMVP_FORM_VARIANT=N` (1–20) ile 20 farklı yerleşim
preseti üretir; 0 = NormalForm. **F9 = Izgara** preseti (ızgara yerleşim,
`-DMVP_NORMAL_FORM -DMVP_FORM_VARIANT=9`).

## YeniNesil kabuğu (x11) özellikleri

- Sol ray: FirstLook / SimRevWorld / Resources sayfaları
- PackerViewer: PE-lite entropi analizi + packer kararı
- PartYönetimPanel: Instance / Tab / Panel Manager, topmost
- Arama kutusu + "Alan:" seçici, daire/ satır öğeleri
- Shift ile panel kolu (birleştir / ayır), tekli panel ekleme

## Testler

- `form_harness`: 100 test / 0 hata
- `systemtab_harness`: 46 test / 0 hata
- `packer_test`: 5 test / 0 hata
- ASAN: temiz
