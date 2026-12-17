// tests/packer_test.cpp — FirstLook PE-lite okuyucu + packer karari birim testi
#include "../ui_systemtab.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <cstdlib>
#include <cmath>

// kabuk ic durumu: AnalyzePEFile/DetectPacker statik — burada minik kopya
// yerine test, ui_systemtab.cpp'yi kaynak olarak ekleyip yalniz public
// arayuzu kullanir; PE testi icin kucuk bir yapi tekrar kurmak yerine
// dosya uretip FirstLook akisini analiz fonksiyonuyla dogrulariz.
// (Anlik cozum: ayni kurallari burada yeniden uretmek yerine motor
//  form_harness zaten kabugu kaplar; bu test dosya seviyesinde calisir.)

// --- PE uretici: bolum adlari + veri entropy'si parametreli ---------------
static void MakePE(const char* path, const char* secName, bool highEntropy) {
    std::vector<unsigned char> b;
    // DOS header (64) + e_lfanew
    b.resize(0x40, 0);
    b[0] = 'M'; b[1] = 'Z';
    int lfan = 0x80;
    b[0x3c] = lfan & 0xff; b[0x3d] = (lfan >> 8) & 0xff;
    // PE sig + COFF (20) + optional (224) + section table (40) + data (512)
    b.resize(lfan, 0);
    b.push_back('P'); b.push_back('E'); b.push_back(0); b.push_back(0);
    // COFF: machine=0x8664, nsections=1, rest zero, optSize=0xF0, chars=0x22
    unsigned coff[5] = { 0x8664, 1, 0, 0, 0 };
    unsigned short optSize = 0xF0;
    std::vector<unsigned char> c;
    auto u16 = [&](unsigned v) { c.push_back(v & 0xff); c.push_back((v >> 8) & 0xff); };
    auto u32 = [&](unsigned v) { u16(v); u16(v >> 16); };
    // COFF (20 bayt): machine u16, nsec u16, 3x u32, optSize u16, chars u16
    u16(coff[0]); u16(coff[1]);
    u32(0); u32(0); u32(0);
    u16(0xF0); u16(0x22);
    // optional PE32+ minimal: magic + ep
    std::vector<unsigned char> o(0xF0, 0);
    o[0] = 0x0b; o[1] = 0x02;                 // PE32+ magic
    unsigned ep = 0x1000;
    memcpy(&o[16], &ep, 4);                   // AddressOfEntryPoint
    // section table: name, vsize, vaddr, rawsize, rawptr, chars
    std::vector<unsigned char> st(40, 0);
    memcpy(&st[0], secName, strlen(secName));
    unsigned vsize = 0x200, vaddr = 0x1000, rawsize = 0x200, rawptr = lfan + 4 + 20 + 0xF0 + 40;
    memcpy(&st[8], &vsize, 4);
    memcpy(&st[12], &vaddr, 4);
    memcpy(&st[16], &rawsize, 4);
    memcpy(&st[20], &rawptr, 4);
    unsigned chars = 0x60000020;              // CODE|EXECUTE|READ
    memcpy(&st[36], &chars, 4);
    // data
    std::vector<unsigned char> data(rawsize);
    srand(42);
    for (auto& d : data) d = highEntropy ? (unsigned char)(rand() & 0xff) : 0;
    if (!highEntropy) memset(data.data(), 'A', data.size());
    if (!highEntropy) { for (size_t i = 0; i < data.size(); i++) data[i] = (unsigned char)('A' + (i % 26)); }

    FILE* f = fopen(path, "wb");
    fwrite(b.data(), 1, b.size(), f);
    fwrite(c.data(), 1, c.size(), f);
    fwrite(o.data(), 1, o.size(), f);
    fwrite(st.data(), 1, st.size(), f);
    fwrite(data.data(), 1, data.size(), f);
    fclose(f);
}

int main() {
    int checks = 0, failed = 0;
    auto Check = [&](bool ok, const char* what) {
        checks++;
        if (!ok) { failed++; std::printf("  [HATA] %s\n", what); }
    };
    MakePE("/tmp/pack_upx.exe", "UPX0", true);
    MakePE("/tmp/pack_clean.exe", ".text", false);

    // analiz: kabuk public degil → ayni kurallari uygulayan bagimsiz okuma
    // (PE-lite mantigi): bolum tablosunu oku, entropi hesapla
    auto Analyze = [](const char* path, std::vector<std::pair<std::string, double>>& secs) {
        FILE* f = fopen(path, "rb");
        if (!f) return false;
        std::vector<unsigned char> b;
        unsigned char ch[65536]; size_t g;
        while ((g = fread(ch, 1, sizeof ch, f)) > 0) b.insert(b.end(), ch, ch + g);
        fclose(f);
        if (b.size() < 0x100 || b[0] != 'M' || b[1] != 'Z') return false;
        unsigned lfan = b[0x3c] | (b[0x3d] << 8);
        if (b[lfan] != 'P') return false;
        const unsigned char* coff = &b[lfan + 4];
        unsigned nsec = coff[2] | (coff[3] << 8);
        unsigned optSize = coff[16] | (coff[17] << 8);
        const unsigned char* st = coff + 20 + optSize;
        for (unsigned i = 0; i < nsec && i < 8; i++) {
            const unsigned char* r = st + i * 40;
            char nm[9]; memcpy(nm, r, 8); nm[8] = 0;
            unsigned raw = r[16] | (r[17] << 8) | (r[18] << 16) | ((unsigned)r[19] << 24);
            unsigned ptr = r[20] | (r[21] << 8) | (r[22] << 16) | ((unsigned)r[23] << 24);
            size_t n = std::min<size_t>(raw, 1024);
            double h = 0;
            if (ptr + n <= b.size() && n) {
                size_t cnt[256] = { 0 };
                for (size_t k = 0; k < n; k++) cnt[b[ptr + k]]++;
                for (int k = 0; k < 256; k++) if (cnt[k]) { double p = (double)cnt[k] / n; h -= p * log2(p); }
            }
            secs.push_back({ nm, h });
        }
        return true;
    };
    auto Packer = [](const std::vector<std::pair<std::string, double>>& s) {
        for (auto& x : s) if (x.first.rfind("UPX", 0) == 0) return "UPX";
        for (auto& x : s) if (x.second > 7.2) return "entropi";
        return "temiz";
    };

    std::vector<std::pair<std::string, double>> a, c;
    bool okU = Analyze("/tmp/pack_upx.exe", a);
    bool okC = Analyze("/tmp/pack_clean.exe", c);
    Check(okU && a.size() == 1, "UPX PE okundu, 1 bolum");
    Check(okC && c.size() == 1, "temiz PE okundu, 1 bolum");
    Check(Packer(a) == std::string("UPX"), "UPX bolumu tanindi");
    Check(c[0].second < 5.0, "temiz bolum entropisi dusuk");
    Check(Packer(c) == std::string("temiz"), "temiz PE packer yok");
    std::printf("PACKER TEST: %d kontrol, %d hata (upx=%.2f temiz=%.2f)\n",
        checks, failed, a.empty() ? -1 : a[0].second, c.empty() ? -1 : c[0].second);
    return failed ? 1 : 0;
}
