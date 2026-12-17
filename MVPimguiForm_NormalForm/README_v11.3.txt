MVPimguiForm — NORMAL FORM + 20 YAPISAL VARIANT + YENI NESIL KABUK (v12 / x11)
======================================================================

Bu paket, zip'ten gelen projeye eklenen AGAC TABANLI yerlesim motorunun
duzeltilmis surumudur. Motor: ui_form.h / ui_form.cpp / ui_form_render.cpp
(ui_form_internal.h motorun ic durumu). Cekirdek (disasm, hex, imports,
nav, log, diyaloglar, kisayollar) ayni motor uzerinde calisir.

----------------------------------------------------------------------------
v12 / x11 — YENI NESIL KABUK (SystemTab) — istedigin yeniden duzen
----------------------------------------------------------------------------
SOL DIKEY RAY (SystemTab) — hic kaybolmaz, uc oge:
  * FirstLook   : projeye giris kapisi. TabBar (Projeler | PackerViewer).
                  Projeler: son acilan exe/dll ListBox + "Proje Ac" +
                  "Process Sec" dugmeleri. Bir proje secince PackerViewer'a
                  gecer: bolum tablosu (sanal/ham boyut, entropi, R/W/X) +
                  packer karari (UPX/ASPack/VMProtect/Themida/... + yuksek
                  entropi sezgisi). PE-lite okuyucu kabugun icinde.
  * SimRevWorld : mevcut MVP Analyzer (Disasm/Hex/Imports/Sections/Strings...).
                  Ustte Open/Attach/Save + "Inst: N" satiri; ALTINDA arama
                  kutusu (Enter = adrese git) + "Alan:" yerlesim secici
                  (Classic 6 panel / 2 sutun / 3 sutun / L kose / 2x2 /
                  odak / yigin). En solda PartYonetimPanel.
  * Resources   : motor/sistem/kisayol sayfasi.

SAYFALAR: her system tab'in sayfalari var (pencere boyutunda). SimRevWorld'de
  sagdaki yuvarlak "+" ile yeni sayfa eklenir, ">" / "< ile gezilir (kaydirma
  animasyonlu). Sayfa 1'de birinci.exe'yi, sayfa 2'de ikinci.exe'yi ayri
  yerlesimle analiz edebilirsin — her sayfanin panel agaci kendi basina
  kaydedilip geri yuklenir. Panelleri sayfalar arasinda tasiyabilirsin:
  Panel Manager'dan paneli surukle, sayfa dugmesine ya da sayfa satirina birak.

PART YONETIM PANELI (SimRevWorld'e ozgu, sayfalar arasi kaybolmaz):
  * ustte Topmost kutusu (default ACIK): acikken diger panellerin USTUNE
    biner; kapatinca paneller daralip saga kayar. Panel kapanip acilabilir.
  * Instance Manager (en ustte): instance listesi — instance 1 acilista
    listede ve isaretli; her satirda checkbox + isim. Ekle: Dosya / Ekle:
    Process / Seciliyi Sil.
      - Tab Manager (Instance Manager'in icinde en altta): secili instance'a
        istenen sekmeyi ekler; "+panel" dugmeleri TEK yeni panel acar.
  * Panel Manager (en altta): imgod_editor kod gezgini tarzi panel agaci.
      - panele tikla → o panel odaklanir, kenarlari YANIP SONER; baska
        sayfadaysa once o sayfaya gecilir.
      - bastaki ok isaretine tikla → panelin tablari gizlenir/gosterilir
        (odaklanMAZ).
      - taba tikla → tabin kenarlari yanip soner, tabin oldugu yere gidilir.
      - serbest (yuzen) sekmeler ayri listede.
      - paneller hangi sayfada oldugunu gosterir; surukleyerek sayfaya tas.

SHIFT + PANEL KOLU: Shift basiliyken her panelin ustunde tasma kolu belirir;
  paneli tutup surukle — merkeze birak = iki paneli BIRLESTIR (sekmeler tek
  seritte), kenara birak = paneli o tarafa AYIR. ESC = iptal.

MOTOR DUZELTMELERI (x11):
  * FormAddTab'in undo anlik goruntusu yeni sekme olusturulmadan ONCE
    alinir (eskiden geri al yetim sekme birakiyordu).
  * "3 sutun" on ayari d grubunu (Nav sekmeleri) agaca bagliyor — eskiden
    yetim kaliyorlardi.
  * FormSetArea/FormLayoutSave-Load/FormFlash*/FormMergePanels/FormCut-Paste
    motor hizmetleri kabugun alt yapisini olusturur.

TESTLER: form_harness 100 kontrol + systemtab_harness 46 kontrol — ikisi de
  0 hata (Adressanitizer+UBSAN altinda da). S20 + T1-T10 senin senaryolarinin
  dogrudan regresyon testleridir.

----------------------------------------------------------------------------
v11.3 — DUZELTILEN 1 EK HATA (ucuncu tur bildirimin)
----------------------------------------------------------------------------
DUZELTME 7 — "2 disasm'i sola bol ile yan yana koyup birini kapatinca tum
  her sey kapaniyordu":
  Gercek neden AGAC MOTORUNDA bir bellegi kullanilmis-sonrasi-serbest
  (use-after-free) hatasiydi: g_fs.nodes vektoru her NewNode/EraseNode'da
  buyuyup kuculur; SplitGroup/CollapseSplits/RemoveFromStrip/MergeAllInto
  once aldigi FNode* isaretcilerini bu mutasyonlardan SONRA da kullaniyordu.
  Bölme aninda vektor buyur → eski isaretci serbest bellege bakar → kapatma
  aninda yanlis parent kalinlastirilir → agac samandirik → tum paneller yok
  olur (uygulama bazen dogrudan coker = pencere ani kaybolur).
  Adressanitizer (ASAN+UBSAN) altinde birebir yeniden uretildi ve duzeltildi:
  motor artik mutasyonlar arasinda YALNIZCA dugum ID tutar, her adimda N(id)
  ile taze bakar. Harness 100 kontrol / 0 hata (ASAN altinda da).

v11.2 — DUZELTILEN 2 EK HATA (ikinci tur bildirilerin)
----------------------------------------------------------------------------
DUZELTME 5 — "disasm'i kendi icine suruklersem tam ekran oluyor, cikardigimda
  her sey kapanmis, ortada bos panel kaliyordu":
  Sekmesini kendi panelinin merkezine/seridine birakinca motor sirasiyla:
  sekmesini seritten cikar → panel budaņir → "hedef yok" → KOKU TEK BOS
  GRUBA DEGISITIRIYORDU — diger TUM paneller ve sekmeler agactan siliniyordu.
  Artik: (a) ayni-grup-tek-sekme birakma = NO-OP ("sekme zaten bu panelde"),
  (b) hedef herhangi bir sebeple yok olsa bile agac ASLA silinmez — kokteki
  ilk gruba guvenle eklenir. Testler S17-S19.

DUZELTME 6 — "exe sectim, ayni exe icin 2 disasm olustu":
  Dosya > Ac ile zaten acik olan bir exe'yi tekrar sectiginde YENI bir
  ornek olusturuluyordu (Disasm(1) + Disasm(2) yan yana ayni dosya icin).
  Artik yol karsilastirmasi yapilir (harf/\/ farki onemsiz): dosya aciksa
  mevcut ornegine ODAKLANIR, log'a "Already open: ... (existing instance
  focused)" yazar. Yeni kopye istersen Gorunum menusunden bilerek acabilirsin.

v11.1 — DUZELTILEN 4 HATA (ilk tur bildirilerin)
----------------------------------------------------------------------------
DUZELTME 1 — "tabi panelden cikarinca her sey kayboluyordu / takamadim":
  X ile kapatma, orta tik, yuzen kapatma gibi mutasyonlar RENDER DONGUSUNUN
  ICINDE uygulaniyordu. Dugum vektoru silinirken cizim donguleri bos
  gostericiyle devam ediyordu: agac bozuluyor, paneller kayboluyor, budama
  yarim kaliyordu. Artik tum mutasyonlar Post() kuyruguna atilip render +
  surukleme bitince RunPending() ile uygulanir.

DUZELTME 2 — "tekrar yerine takamadim":
  Yuzen pencerenin basligi panel seritleriyle CAKISIYORDU: basligi tutmaya
  calistiginda alttaki sekme de ayni anda basiliyor, IKI surukleme birden
  basliyordu — karmaşa, geri takamama. Artik: (a) yuzenler seritlerin
  ALTINDA dogar (ust sinir kaydirildi), (b) yuzenin uzerine dusen tiklar
  agac tarafindan ISLENMEZ (PointOnFloat korumasi), (c) sekmeyi yuzenin
  ustune birakmak gizli takma yapmaz — yeni yuzen olur (dogru davranis),
  (d) yuzenin basliginda "TAK" dugmesi: tek tikla odakli panele geri eklenir
  (garantili geri donus yolu).

DUZELTME 3 — "kapanan tabin bosluguna buyuyemiyordum":
  Kapanan sekmenin paneli budanirken yarim kaliyordu; hortlak bolme 90px
  minimum yer tutuyordu. Artik her karenin basinda HealTree() kendini
  onarim gecisi: bos grup silinir, tek cocuklu bolme cocuga indirilir,
  yetim dugumler atilir, oranlar klamplanir. Kapanan sekmenin alani
  ANINDA kardes panele gecer — elle buyutmeye gerek kalmaz (ayiriciyi
  suruklemek de serbest, min 90px serit korunur).

DUZELTME 4 — "tek tab olunca ortaya suruklersen her seyi silip
  tamamini kapliyordu":
  Surukleme yapip hemen yine basladiginda imgui bunu "cift tiklama" sayiy
  ve panellere yanlislikla BUYUTME uygulanıyordu — diger paneller
  kaybolmus gorunuyordu. Artik cift tiklama buyutmesi yalniz GERCEK
  cift tiklamada calisir (onceki basin suruklemeyle bitmemisse).
  Ayrica tek sekmesini baska panelin merkezine birakmak artik o panelin
  seridine KATILMA yapar — hicbir sey silinmez (test S14).

BONUS — bolge oranlari: "sola/saga/uste/alta bol" simdi onizlemede
  gosterdigi gibi hedefin TAM YARISINI verir (onceki 34/66 uyumsuzlugu
  kaldirildi). Odakli panel cercevesi ve aktif sekmenin alt cizgisi
  vurgulandi: hangi taba tiklarsan o panel yanar.

TESTLER: form_harness — gercek Dear ImGui + GERCEK fare olaylari.
  100 kontrol, 0 hata (Adressanitizer+UBSAN ile de 0). S12-S16 ilk turun,
  S17-S19 ikinci turun, S20 (2 disasm sola bol + birini kapat) ucuncu turun
  dogrudan regresyon testleridir.

----------------------------------------------------------------------------
MOTOR: NE YAPABILIRSIN
----------------------------------------------------------------------------
SURUKLE-BIRAK:
  * Sekmeyi bas-tut-suruk: ayni seritte SIRALA (basina/sona/ARASINA —
    caret gosterir) / baska seride istedigin ARAYA gir / panelin icine
    birak: 5 BOLGE (merkez = SEKME OLARAK EKLE, sol/sag/ust/alt kenar =
    O PANELI IKIYE BOL) / hicbir panele degmedigin birak: KOPAR → yuzen.
  * Yuzen pencereyi basligindan hedefe surukle: geri TAK (seride araya
    veya bolge olarak); "TAK" dugmesi tek tikla geri koyar; cift tik =
    kok panele takar; koseden cek = boyutlandir.
AYIRICILAR: her bolme suruklenir (min 90px korunur), cift tik = 50/50.
TIKLAR: cift tik sekme = paneli BUYUT (sag ust cip veya tekrar cift tikla
  geri); orta tik = kapat; sag tik = menu (Yuzdur/Kapat/Digerlerini
  kapat/Sabitle/Hepsini buraya birlestir); serit tastiginda ">>" +
  tekerlek; "+" ile panele yeni gorunum (coklu kopya mumkun).
MENU: Dosya (Ac/Ekle/Cikis — gercek diyaloglar), Yerlesim (Fabrika/2
  Sutun/3 Sutun/L Kose/2x2/Odak/Yigin, Dengele, AYNALA, Birlestir, Geri
  Al, Kaydet/Yukle Yuva 1-3, Sifirla), Gorunum (yeni sekmeler, tumunu
  yuzdur, izgara, bagli secim), Yardim (kisayol karti).
KLAVYE: Ctrl+Alt+Z yerlesim geri al (50 adim; Ctrl+Z metin duzeltmede
  ayni), Ctrl+W aktif sekme kapat, F5 kayitli yerlesim, F7 (V13) preset
  dongusu, F8/F9 (V19) basamakla/dose, F8 (V20) yapiyi cogalt.
KALICILIK: kapanista dock.ini otomatik yazilir; V14 acilista otomatik
  geri yukler; yuvalar dock1/2/3.ini.

----------------------------------------------------------------------------
ICINDEKI EXELER (44 exe: 22 x x64/x86, DLL gerektirmez)
----------------------------------------------------------------------------
MVPimguiForm_NormalForm.exe   Motorun kendisi: fabrika yerlesimi,
                              tum ozellikler acik + duzeltmeler.
MVPimguiForm_Klasik_Orijinal.exe  Zip'teki EL DEGMEMIS orijinal exe
                              (karsilastirma icin).
F01_KoparTak  F02_Bolge  F03_ArayaEkle  F04_Sirala  F05_Ayirici
F06_Yuzen  F07_Havuz  F08_Yigin  F09_Izgara  F10_Aynala  F11_Katlanir
F12_Buyut  F13_OnAyar (F7 dongu)  F14_Kalici (dock.ini otomatik)
F15_Sabit  F16_Coklu  F17_Zincir  F18_TekTik  F19_SerbestMDI (F8/F9)
F20_YapiKopya (F8)  — hepsi ayni motoru tasir; fark acilis yapisi ve
imza davranisidir. Kaynak: source/ klasoru (derleme: scripts dizinindeki
build_forms_x10.sh — zig cc ile Windows x64/x86 uretir).
