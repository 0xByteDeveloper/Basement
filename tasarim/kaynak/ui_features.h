#pragma once

// ui_features.h — v9 (x5): Özellik Merkezi (F8) — 15 özellik menüsü,
// 5'i Blueprint (node-grafik) görünümünde. main.cpp kare döngüsü her
// karede RenderFeatureHub() çağırır; klasik ve 21 tasarım kabuğunun
// ÜSTÜNDE çalışır. Köprüler yalnızca main.cpp'in dosya-kapsamlı
// statikleri için gerekir; PE/bellek/söküm/refs/undo erişimi doğrudan
// InstanceInfo üzerinden (gerçek veri).

struct InstanceInfo;
#include <vector>
#include <string>

// Ana giriş: her karede çağrılır (F8 tuşunu kendisi yakalar).
void RenderFeatureHub(struct InstanceInfo* inst);

// --- main.cpp köprüleri (ui_features*.cpp çağırır; harness'te sahte) ---
// Gezinme geçmişinin kopyası (yalnız bu örneğe ait girişler).
// Dönen: doldurulan giriş sayısı; curIdx: geçerli konum (-1 olabilir).
int MVP_NavList(InstanceInfo* inst, unsigned long long* addrs,
                char (*labels)[64], int max, int* curIdx);
void MVP_NavClear();            // gezinme geçmişini sıfırla
void MVP_InvalidateDisasm();    // söküm ön-tamponunu geçersiz kıl (yama sonrası)
