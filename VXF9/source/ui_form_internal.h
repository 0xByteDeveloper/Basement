// ui_form_internal.h — v11 (x10): motorun ic durumu (ui_form.cpp +
// ui_form_render.cpp arasinda paylasilir). Harici kullanım yok.
#pragma once
#include "ui_form.h"
#include <cstring>
#include <cstdio>
#include <cmath>
#include "ImGui/imgui.h"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "ImGui/imgui_internal.h"

namespace ui_form {

// ---- x11: kabuk (ui_systemtab) ile paylasilan durum -----------------------
// yanip sonme (Panel Manager odak animasyonu) — simdiki zamana gore gecerli
struct FlashState { int group = -1; int tab = -1; double until = 0.0; };
extern FlashState g_flash;
extern int  g_panelDragSrc;    // Shift+kolu ile suruklenen panel NODE id (-1=yok)
extern bool g_areaSet;         // kabuk alan override aktif mi
extern ImVec4 g_area;          // x, y, w, h
extern bool g_menuEnabled;     // form menusu cizilsin mi (kabuk kapatir)

void SetPreset(int idx);       // ui_form_render.cpp

// ---- gorunum kaydı ----------------------------------------------------------
struct FView {
    std::string key, title;
    ViewRenderer render;
};

// ---- sekme ------------------------------------------------------------------
struct FTab {
    int uid = 0;             // benzersiz
    std::string viewKey;     // "disasm"
    std::string title;       // "Disasm(1)"
    int slot = 0;            // 0 = ornekten bagimsiz (Log)
    bool pinned = false;     // sabitlenmis: seriden sokulmez, kapanmaz
};

// ---- agac dugumu ------------------------------------------------------------
enum FKind { FK_GROUP, FK_SPLIT_H, FK_SPLIT_V };
struct FNode {
    int id = 0;
    FKind kind = FK_GROUP;
    int parent = -1;
    // GROUP:
    std::vector<int> tabs;       // FTab uid'leri (seri sirasi)
    int active = -1;             // uid
    float scroll = 0.0f;         // serit tasmasi icin yatay kaydirma
    bool collapsed = false;      // katlanmis: sadece baslik
    // SPLIT:
    int a = -1, b = -1;
    float ratio = 0.5f;          // 0..1 (a'nin payi)
    // render tarafinda doldurulan isabet kutulari (ayni karede kullanilir):
    ImVec2 stripMin, stripMax;   // sekme seridi
    ImVec2 contMin, contMax;     // icerik alani
};

// ---- yuzen pencere (tek sekme) ---------------------------------------------
struct FFloat {
    int uid = 0;                 // tasidigi sekmenin uid'i
    ImVec2 pos{ 120,120 }, size{ 420,300 };
    bool open = true;
};

// ---- surukleme/birakma isabet kaydı ----------------------------------------
struct HitTab { int uid; int panel; ImVec2 a, b; };

// ---- motor durumu -----------------------------------------------------------
struct FormState {
    // kayitlar
    std::vector<FView> views;
    std::vector<FTab> tabs;
    std::vector<FNode> nodes;
    std::vector<FFloat> floats;
    int root = -1;
    int uidSeq = 1, nidSeq = 1;

    // varyant (0 = NormalForm, 1..20)
    int variant = 0;
    // varyant davranis bayraklari
    bool gridSnap = false;       // 9: yuzenler 32px izgaraya yapisir
    bool linked = false;         // 17: bagli paneller secimi izler
    bool presetCycle = false;    // 13: F7 preset dongusu
    bool autoLoad = false;       // 14: dock.ini'den otomatik yukle

    // surukleme durumu (sekme)
    int pressTab = -1;           // basili sekme uid
    // x10-duzeltme-4: "düz tıklama" kaydi — cift tiklama (buyutme) yalnizca
    // onceki tiklama SURUKLEME ILE bitmemISse gecerlidir. Surukleme yapip
    // hemen yine basmak imgui'de cift tiklama sayilir; bu, surekli yanlis
    // buyutme + basi oldurme (sürükleyememe) uretiyordu.
    int lastClickTab = -1;
    float lastClickTime = -1.0f;
    int pressPanel = -1;         // kaynak panel id
    bool pressed = false, dragging = false;
    ImVec2 pressPos{ 0,0 };
    // yuzen surukleme
    int dragFloat = -1;          // suruklenen yuzen uid
    ImVec2 floatGrab{ 0,0 };
    // yuzen boyutlandirma
    int sizeFloat = -1;
    ImVec2 sizeStart{ 0,0 }, sizeStartSz{ 0,0 };

    // hedef gosterimi (render tarafinda hesaplanir, birakmada kullanilir)
    int hoverPanel = -1;         // birakma hedefi GROUP id
    int insertIdx = -1;          // seride araya ekleme (-1 = serit degil)
    int zone = -1;               // 0 merkez,1 sol,2 sag,3 ust,4 alt, -1 yuzen

    // odak/maximize
    int focusPanel = -1;         // son tiklanan GROUP (Ctrl+W hedefi)
    int maxNode = -1;            // buyutulmus dugum (-1 = yok)

    // ayirici surukleme
    int dragSplit = -1;          // suruklenen SPLIT id
    ImVec2 splitGrab{ 0,0 };
    float splitGrabRatio = 0.5f;

    // cizim sirasinda doldurulan isabet listesi (ayni karede kullanilir)
    std::vector<HitTab> hitTabs;
    // render dongusunun ICINDE istenen agac mutasyonlari (X kapat, orta tik,
    // yuzen kapat/TIK...) — dugum vektoru render sirasinda degistirmeden once
    // buraya atilir, render bitince uygulanir. Dongu icinde mutasyon =
    // dangling pointer + bozuk agac (x10-duzeltme-1'in koku).
    std::vector<std::function<void()>> pending;
    // baglam menu + gorunum secici
    bool ctxOpen = false, plusOpen = false, plusOver = false;
    ImVec2 ctxPos{ 0,0 };
    int ctxTab = -1, plusPanel = -1;
    ImVec2 ctxRectMin{ 0,0 }, ctxRectMax{ 0,0 };

    // geri al
    std::vector<std::string> undo;   // mutasyon oncesi anlik goruntuler
    bool undoEnabled = true;

    // durum cubugu ipucu metni
    char hint[180] = "";

    // kapanma istegi (Dosya > Cikis)
    bool wantClose = false;
};
extern FormState g_fs;

// ---- yardimcilar (ui_form.cpp) ---------------------------------------------
FNode*  N(int id);
int     NewNode(FKind kind);
void    EraseNode(int id);
FTab*   T(int uid);
int     TabSlot(int uid);
int     NodeOfTab(int uid);                       // sekmenin panel id'si (-1 yuzen)
bool    TabInFloat(int uid);
int     GroupCount();
int     PanelIndexOf(int nodeId);                 // GROUP'lar arasinda sira
// agac islemleri (her biri gerekirse undo kaydi atar)
void    PushUndo();
void    DetachTab(int uid, ImVec2 pos);           // seriden kopar -> yuzen
void    InsertTab(int uid, int groupId, int idx); // gruba araya yerlestir
void    SplitGroup(int groupId, int uid, int zone);
void    CloseTab(int uid);                        // tamamen kapat
void    CloseOthers(int uid);                     // ayni seridekileri kapat
void    MergeAllInto(int groupId);                // tum sekmeleri tek gruba
void    MirrorTree();
void    BalanceAll();
void    SetPreset(int idx);                       // 0..6 fabrika/2sut/3sut/L/2x2/odak/yigin
int     WrapNodes(int a, int b, FKind k, float ratio); // a+b'yi SPLIT'e sarar
int     MakeTabPublic(const char* viewKey, int slot);   // yeni sekme uret (havuza)
void    EraseFloat(int uid);                           // yuzen kaydini sil
// serilestirme (undo + kalici kayit)
std::string SerializeLayout();
bool    ApplyLayout(const std::string& text);
void    SaveLayoutFile(const char* path);
bool    LoadLayoutFile(const char* path);
// varyant kurulumu (ilk agaci kurar)
void    BuildVariantLayout(int variant);
void    FormOnInstanceCreatedImpl(int slot);
void    FormOnInstanceRemovedImpl(int slot);
// x10-duzeltmeler: ertelenmis mutasyon kuyrugu + agac kendini onarimi
void    Post(std::function<void()> fn);              // mutasyonu kuyruga at
void    RunPending();                                 // kuyrugu uygula (render SONRASI)
void    HealTree();                                   // bos grup / tek cocuklu bolme / yetim temizligi
bool    PointOnFloat(ImVec2 m);                       // nokta bir yuzen pencerenin ustunde mi

// ---- cizim tarafı (ui_form_render.cpp) --------------------------------------
void    RenderFrame();                            // FormFrame govdesi
int     TabTitleWidth(const FTab& t);
const char* VariantName(int v);

} // namespace ui_form
