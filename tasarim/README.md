# MVPimguiForm — tasarim (U serisi: 20 YENI OZELLIK TASARIMI)

Bu klasor, MVPimguiForm v9 (x7) surumunun **U1..U20** tasarim exe'lerini ve
tam kaynak kodunu icerir. U serisinin farki: her kabuk sadece "gorsel tema"
degil, **gercek bir ETKILESIM OZELLLIGI** getirir ve iclerinde ayni gercek
renderer'lar (Capstone sokum, bellek, import, bolum, dizge) calisir.

## Klasorler

- `exeler/x64/` — 64-bit Windows exe'leri (U1..U20 + Klasik)
- `exeler/x86/` — 32-bit Windows exe'leri (U1..U20 + Klasik)
- `kaynak/`     — tam uygulama kaynagi (C++17 + Dear ImGui + Capstone)

## U1..U20 — her biri bir OZELLIK

| # | Ad | Ozellik (hepsi calisir) |
|---|----|--------------------------|
| U1 | Denge Atolyesi | Duzen kaydiricisi: alttaki cubugu surukle, sol/sag panel orani canli degisir |
| U2 | Isi Haritasi | 16x16 isi haritasi: her hucre GERCEK bellek ortalamasi; tikla = o adrese atla |
| U3 | Kurgu Odasi | Adres kaydiricisi: cetveli surukle, gorunum adresi canli kayar (bolumler isaretli) |
| U4 | Komut Feneri | Komut satiri: `0x401000` / `ep` / `sec .text` / `imp` / `diz` yaz, Enter |
| U5 | Sozluk Indeksi | Hover bilgi kartlari: cip uzerine gel -> gercek bolum/EP karti acilir |
| U6 | Tekerlek | 6 dilimli radyal menu: 5 gorunum + EP'ye git (dilime tikla) |
| U7 | Karanlik Oda | Kart destesi z-dongusu: karta tikla / DEGISTIR ile ardaki kart one gelir |
| U8 | Gezgin | Geri/ileri: her adres degisimi gecmise yazilir; ciplerden atla |
| U9 | Gozetim Duvari | Kadrant buyutme: 4 kamera, [+] ile tam ekran, tekrar bas = geri |
| U10 | Basamak Panosu | Split-flap adres panosu: -0x100/-0x10/+0x10/+0x100 gercek adim atar |
| U11 | Gokyuzu Terasi | Fare paralaks: yildiz/bulut/dag katmanlari fareyi farkli oranlarda izler |
| U12 | Sunum Sahnesi | Otomatik tur: 2.5 sn'de bir gorunum degisir; tiklama durdurur |
| U13 | Vintage Radyo | Doner kanal kadranini cevir: 6 kilit noktasi (5 gorunum + EP) |
| U14 | Gece Lambasi | Karartma tokasi: dikey tokayi indir, tum arayuz %0-70 kararir |
| U15 | Buluntu Panosu | Gercek veri kanban: DLL ve bolum kartlari gercek isim/boyutlarla |
| U16 | Radar Gezgini | Radar: blip'ler GERCEK bolumler (aci=konum, cap=boyut); tikla = atla |
| U17 | Masaustu | Pencere yoneticisi: 5 suruklenebilir pencere + [_] minimize + gorev cubugu |
| U18 | Panorama Vadisi | Panoramik kamera: kenara gotur fareyi kamera kayar; mini haritaya tikla |
| U19 | Ayna Salonu | Iki canli gorunum + TAKAS dugmesi (yer degistirme) |
| U20 | Komuta Kursesu | 8 hizli eylem rayi: EP/.text/son bolum/+-0x100/sekme (hepsi gercek islem) |

## Klavye

- `F9` — tasarim secici: **61 duzen** (Klasik + D1-D20 + T1-T20 + U1-U20).
  Her exe varsayilan olarak kendi tasarimini acar ama iclerinde 61'in TAMAMI vardir.
- `F8` — Ozellik Merkezi: 15 menu (5'i Blueprint node-grafik).
- Dosya ac / Ctrl+K paleti klasikte calistigi gibi U serisinde de calisir.

## Kaynaktan derleme

Gereksinim: `zig cc` (clang uyumlu) veya MinGW-w64, x86/x86_64-windows-gnu hedefi.

1. Capstone (X86) kutuphanesini her mimari icin insa et:
   `bash kaynak/scripts/build_capstone.sh` (deps/capstone kaynagi gerekir —
   capstone-engine.org v5 surumu; betik libcapstone.a uretir)
2. Temel exe: `bash kaynak/scripts/build_project_win.sh x64` (veya x86)
3. 60 tasarim exe'si: `bash kaynak/scripts/build_ui_designs.sh x64` (veya x86)
4. Linux testi (gercek renderer harness): `bash kaynak/scripts/test_real_renderers.sh`

## Dogrulama

Gercek renderer harness (ASan + USan, gercek PE dosyasi ile):
**2.449 kare, 136 kontrol, 0 hata.** R5 testi 60 tasarimin her birini 8 kare
hover+tiklama yollariyla cizer; R6, F8 Ozellik Merkezi'nin 15 menusunu dogrular.

## Uyarı

Sadece egitim/arastirma amaclidir; analiz edilen dosyalarin sahibi olun.
