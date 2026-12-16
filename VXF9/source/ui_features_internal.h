#pragma once

// ui_features_internal.h — üç özellik TU'su (ui_features / ui_features2 /
// ui_features_bp) arasındaki paylaşılan durum ve yardımcılar.

#include "ui_features.h"
#include "ui_designs.h"        // MVP_Goto / MVP_SetView / MVP_NavBack / MVP_MonoFont ...
#include "InstanceManager.h"   // gerçek InstanceInfo (pe/mem/dis/refs/undo/syms)
#include "ImGui/imgui.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cstddef>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <fstream>

namespace ufeat {

// ---------------------------------------------------------------- durum
// g_open[0] = hub penceresi; 1..15 = menü açık mı.
extern bool g_open[16];
// test/hata ayıklama sayaçları (son kare): çizilen menü sayısı + hub çizildi mi
extern int g_drawnThisFrame;
extern bool g_hubDrawnLastFrame;
// Örümcek (M13) merkez adresi — M2'den "Örümcekte Aç" ile ayarlanır.
extern unsigned long long g_spiderCenter;

enum {
    FEAT_SEARCH = 1,   // M1 Arama Merkezi
    FEAT_XREF,         // M2 XRef Laboratuvarı
    FEAT_PATCH,        // M3 Yama Atölyesi
    FEAT_BOOKMARK,     // M4 Yer İmleri
    FEAT_HISTORY,      // M5 Zaman Çizelgesi
    FEAT_STATS,        // M6 İstatistik Merkezi
    FEAT_SECTIONS,     // M7 Bölüm Kâşifi
    FEAT_IMPORTS,      // M8 Import Denetçisi
    FEAT_STRINGS,      // M9 Dizge Madencisi
    FEAT_SYMBOLS,      // M10 Sembol Çözümleyici
    FEAT_BP_CALL,      // M11 Çağrı Ağı (Blueprint)
    FEAT_BP_FLOW,      // M12 Akış Haritası (Blueprint)
    FEAT_BP_SPIDER,    // M13 Referans Örümceği (Blueprint)
    FEAT_BP_IMAGE,     // M14 Görüntü Mimarisi (Blueprint)
    FEAT_BP_PIPE       // M15 Analiz Hattı (Blueprint)
};

// Standart menü çerçevesi: açık değilse false. Kapanınca g_open'ı da düşürür.
bool FeatBegin(int id, const char* title, ImVec2 defPos, ImVec2 defSize);
inline void FeatEnd() { ImGui::End(); }

// ---------------------------------------------------------------- yardımcılar
unsigned long long ParseHex(const char* s);
std::vector<unsigned char> ParseHexBytes(const char* s);   // "AABB CC" → baytlar
const SecInfo* SectionOf(InstanceInfo* inst, unsigned long long addr);
// Adresin bölüm adı ("?.." yoksa) — out'a yazar, kendisini döndürür.
const char* SectionNameOf(InstanceInfo* inst, unsigned long long addr,
                          char* out, int outSz);
double Entropy(const unsigned char* p, size_t n);          // Shannon 0..8
bool WriteTextFile(const char* path, const std::string& content);
// "0x401020" biçimli adres metni (çağrı başına statik tampon, max 2 kullanım).
const char* HexS(unsigned long long v);
// Sembol varsa sembol, yoksa 0x... (statik tampon; art arda 2 çağrıya kadar).
const char* AddrSym(InstanceInfo* inst, unsigned long long a);
// Küçük harfli içerir-testi.
bool ContainsCI(const char* hay, const char* needle);
// 'A'..'F' -> 10..15 (geçersizse 0).
inline int HexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    char l = (char)tolower((unsigned char)c);
    if (l >= 'a' && l <= 'f') return l - 'a' + 10;
    return 0;
}

// ui_features2.cpp gövdeleri
void M6Stats(InstanceInfo* inst);
// test sondaları (harness R6): gerçek tarama/hesap gerçekleşti mi
size_t StrRowsCount();
u32 StrTotalCount();
double EntropyComputed();
void M7Sections(InstanceInfo* inst);
void M8Imports(InstanceInfo* inst);
void M9Strings(InstanceInfo* inst);
void M10Symbols(InstanceInfo* inst);

// ui_features_bp.cpp gövdeleri (M11..M15 Blueprint)
void M11CallGraph(InstanceInfo* inst);
void M12FlowMap(InstanceInfo* inst);
void M13Spider(InstanceInfo* inst);
void M14ImageBoard(InstanceInfo* inst);
void M15Pipeline(InstanceInfo* inst);

} // namespace ufeat
