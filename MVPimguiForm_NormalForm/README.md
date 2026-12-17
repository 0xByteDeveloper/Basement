# MVPimguiForm_NormalForm — Kaynak Kod (v11.3 / x11)

Bu klasör **MVPimguiForm_NormalForm.exe (v11.3, x64)**'ün tam kaynak kodudur —
agaç tabanlı form/dök motoru + x11 YeniNesil kabuğu (SystemTab) içeren sürüm.
Senin elindeki exe ile doğrulandı:

- Orijinal **x64** exe md5: `8d12c28a379df9a6b7c7fce9e251f16d` (5.141.504 bayt)
- Orijinal **x86** exe md5: `43324f8199e16f38a4f51bb970f6d776` (5.374.976 bayt)

## v11.3 — DÜZELTME 7 ("her şey kapanıyordu")

Senin senaryon (2 disasm → sola böl → birini kapat) AddressSanitizer altında
birebir yeniden üretildi; gerçek neden **use-after-free** idi: `g_fs.nodes`
vektörü her NewNode/EraseNode'da büyüyüp küçülürken
`SplitGroup/CollapseSplits/RemoveFromStrip/MergeAllInto` elindeki `FNode*`
işaretçilerini mutasyonlardan SONRA da kullanıyordu → bölme anında vektör
büyür, eski işaretçi serbest belleğe bakar → kapatma anında yanlış parent
kalınlaştırılır → ağaç saman çöpüne döner → tüm paneller yok olur.

**Düzeltme:** motor artık ağaç mutasyonları arasında yalnızca **düğüm ID**
tutar; her adımda `N(id)` ile taze bakar.

## Testler (kaynakta mevcut: `source/tests/`)

- `form_harness.cpp` — **100 kontrol / 0 hata** (ASan+UBSan altında da);
  S12-S20 + T1-T10 senin bildirdiğin senaryoların doğrudan regresyon testleri
  (S20 = "2 disasm sola böl + birini X ile kapat").
- `systemtab_harness.cpp` — 46 kontrol / 0 hata.
- Derleme (Linux, sanitizer'lı): `zig c++ -std=c++17 -g -fsanitize=address,undefined tests/form_harness.cpp ui_form.cpp ui_form_render.cpp ImGui/imgui.cpp ImGui/imgui_demo.cpp ImGui/imgui_draw.cpp ImGui/imgui_tables.cpp ImGui/imgui_widgets.cpp -o form_harness && ./form_harness`

## İçerik

| Klasör / dosya | Açıklama |
| --- | --- |
| `source/` | Tam derleme ağacı: `main.cpp`, `ui_form*.cpp` (motor), `ui_systemtab.cpp` (kabuk), `GUI_Skills.cpp`, `ImGui/`, `tests/`, MSVC projeleri |
| `Lib/x64`, `Lib/x86` | Capstone statik kütüphaneleri (`.a` + `.lib`) — orijinal derlemedekiyle aynı md5 |
| `zig_shims/` | Zig ile çapraz derleme için Win32 başlık dolapları |
| `build_NormalForm.sh` | Tek komutla NormalForm derlemesi (x64/x86, variant seçenekli) |
| `README_v11.3.txt` | Orijinal paket README'si (tüm düzeltme geçmişi: v11.1→v11.3) |

## Derleme

### Yol 1 — Zig (test edildi)

```bash
./build_NormalForm.sh x64          # -> build-x64/MVPimguiForm_NormalForm.exe
./build_NormalForm.sh x86          # -> build-x86/MVPimguiForm_NormalForm.exe
./build_NormalForm.sh x64 6        # -> F06_Yuzen variantı da derlenebilir
```

Bağlantı capstone (`Lib/<arch>`) + d3d11/dxgi/dwmapi/psapi/comdlg32 ve
standart Win32 kütüphaneleriyle; script PE başlığını GUI subsystem'e (2)
yamar (konsol penceresi açılmaz).

### Yol 2 — Windows + Visual Studio

`source/MVPimguiForm.vcxproj`'yi VS2022'de aç, C/C++ → Preprocessor →
Preprocessor Definitions: `MVP_NORMAL_FORM`, Linker → Additional Library
Directories: `..\Lib\x64`.

## Aynı kaynaktan çıkan diğer exe'ler

`-DMVP_NORMAL_FORM -DMVP_FORM_VARIANT=N` (N=1..20) ile F01_KoparTak'dan
F20_YapiKopya'ya kadar 20 yapisal variant (Yüzen, Havuz, Izgara, SerbestMDI...)
aynı kaynaktan derlenir — hepsi v11.3 motor düzeltmesini içerir.
