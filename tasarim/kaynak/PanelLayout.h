#pragma once

// PanelLayout.h — sütun genişliği matematiği (GUISkills ile testler arasında
// paylaşılır). Genişlik işaret-taşıyıcılı: w[i] < 0 = FLEKS sütun (kalan
// alanı alır), w[i] == 0 = daraltılmış, w[i] > 0 = sabit piksel.
// v9 (x1): sürükleme asla fleks sütunu sabite çevirmez.

#include <cmath>

namespace PanelLayout {

struct Params {
    float winW = 1600.0f;    // pencere genişliği
    float pad = 8.0f;        // kenar dolgusu
    float splitter = 8.0f;   // sütunlar arası ayırıcı
    float minW = 160.0f;     // sabit sütunun en küçük genişliği
};

inline bool IsFlex(float w) { return w < 0.0f; }

inline int FlexCount(const float* w, int n) {
    int c = 0;
    for (int i = 0; i < n; i++)
        if (IsFlex(w[i])) c++;
    return c;
}

// Sabit sütunların toplamı (fleks ve daraltılmışlar hariç).
inline float FixedUsed(const float* w, int n) {
    float s = 0.0f;
    for (int i = 0; i < n; i++)
        if (w[i] > 0.0f) s += w[i];
    return s;
}

inline float ContentW(const Params& p, int n) {
    return p.winW - 2.0f * p.pad - (float)(n > 1 ? n - 1 : 0) * p.splitter;
}

// Ekrandaki genişlik: fleks = kalan alanın payı, 0 = daraltılmış, sabit = kendisi.
inline float Effective(const float* w, int n, int i, const Params& p) {
    if (i < 0 || i >= n) return 0.0f;
    if (IsFlex(w[i])) {
        int fc = FlexCount(w, n);
        if (fc <= 0) return 0.0f;
        float avail = ContentW(p, n) - FixedUsed(w, n);
        float share = avail / (float)fc;
        return share > p.minW ? share : p.minW;
    }
    if (w[i] <= 0.0f) return 0.0f;      // daraltılmış
    return w[i];
}

// i sütununun SAĞINDAKİ ayırıcının sol kenarı (pencere koordinatında).
inline float SplitterX(const float* w, int n, int i, const Params& p) {
    float x = p.pad;
    for (int k = 0; k <= i && k < n; k++) x += Effective(w, n, k, p);
    x += p.splitter * (float)(i > 0 ? i : 0);
    return x;
}

// İşaretleri tek biçime sok: fleks = -1, sabit >= minW, 0 (daraltılmış) kalır.
inline void Sanitize(float* w, int n, const Params& p) {
    for (int i = 0; i < n; i++) {
        if (IsFlex(w[i])) w[i] = -1.0f;
        else if (w[i] > 0.0f && w[i] < p.minW) w[i] = p.minW;
        if (!(w[i] == 0.0f) && !(w[i] == -1.0f) && !(w[i] >= p.minW)) w[i] = p.minW;
    }
}

// Tam bir fleks sütun olsun (0 veya 2+ fleks durumunu düzelt).
inline void EnsureFlex(float* w, int n) {
    if (n <= 0) return;
    int fc = FlexCount(w, n);
    if (fc == 1) return;
    if (fc == 0) {
        // en geniş sabit sütunu fleks yap (hepsi dar/yoksa ortancayı)
        int best = -1; float bw = -1.0f;
        for (int i = 0; i < n; i++)
            if (w[i] > bw) { bw = w[i]; best = i; }
        if (best >= 0 && bw > 0.0f) w[best] = -1.0f;
        else w[n / 2] = -1.0f;
        return;
    }
    // 2+ fleks: ortaya en yakın kalsın, diğerleri makul sabite dönsün
    int keep = 0; int bestDist = n;
    for (int i = 0; i < n; i++)
        if (IsFlex(w[i])) {
            int d = i < n / 2 ? n / 2 - i : i - (n - 1) / 2;
            if (d < bestDist) { bestDist = d; keep = i; }
        }
    for (int i = 0; i < n; i++)
        if (IsFlex(w[i]) && i != keep) w[i] = 220.0f;
}

// Sabit genişlikleri pencereye sığdır (fleks dokunulmaz; esner).
inline void FitToWindow(float* w, int n, const Params& p) {
    if (n <= 0) return;
    float avail = ContentW(p, n);
    float fixed = FixedUsed(w, n);
    if (fixed <= avail) return;          // fleks/boşluk var, sorun yok
    int fc = 0;
    for (int i = 0; i < n; i++) if (w[i] > 0.0f) fc++;
    if (fc <= 0) return;
    float base = 0.0f;
    for (int i = 0; i < n; i++)
        if (w[i] > p.minW) base += w[i] - p.minW;
    float k = base > 0.0f ? (avail - p.minW * (float)fc) / base : 1.0f;
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    for (int i = 0; i < n; i++)
        if (w[i] > 0.0f) w[i] = p.minW + (w[i] > p.minW ? w[i] - p.minW : 0.0f) * k;
}

// Ayırıcı sürükleme: sınır fareyi iki yönde de izler, fleks sabite dönmez.
inline void DragSplitter(float* w, int n, int i, float dx, const Params& p) {
    if (i < 0 || i + 1 >= n || dx == 0.0f) return;
    float& L = w[i];
    float& R = w[i + 1];
    bool lf = IsFlex(L), rf = IsFlex(R);
    if (lf && rf) return;                // iki fleks: anlamlı sınır yok
    if (lf) {                            // fleks | sabit: sağdaki sabit değişir
        R -= dx;
        if (R < p.minW) R = p.minW;
        return;
    }
    if (rf) {                            // sabit | fleks: soldaki sabit değişir
        L += dx;
        if (L < p.minW) L = p.minW;
        return;
    }
    // sabit | sabit: toplamı koruyarak aktar
    float tot = L + R;
    L += dx;
    if (L < p.minW) L = p.minW;
    R = tot - L;
    if (R < p.minW) R = p.minW;
    L = tot - R;
}

} // namespace PanelLayout
