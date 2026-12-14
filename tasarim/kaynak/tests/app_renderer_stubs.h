#pragma once
// app_renderer_stubs.h — (yeniden kuruldu) extraction'in (.inc) main.cpp
// statiklerine ihtiyaç duyan kismi icin: tema (g_colors + g_themeMode).
// Gercek tanim Theme.h'te; ilk kullanimda renkler gercek degerlerini alir.
#include "Theme.h"

static const bool g_themeInitStub = []() { UpdateThemeColors(); return true; }();

// ---- main.cpp dosya-kapsamli yardimcilari (stub) ----
static bool g_newInstanceDlgOpen = false, g_addTabsDlgOpen = false,
            g_saveSelectDlgOpen = false;
inline bool IsAnyDialogOpen() { return false; }   // harness'te diyalog yok
#include <deque>
#include <mutex>
static std::deque<std::string> g_log;
static std::mutex g_logMtx;
inline void Log(const char* fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    std::lock_guard<std::mutex> lk(g_logMtx);
    g_log.push_back(buf);
    if (g_log.size() > 400) g_log.pop_front();
}
inline void DoOpen() { std::printf("  !! DoOpen (dosya diyalogu) cagrildi\n"); }
template <typename F> inline void RunAfterFrame(F&& f) { f(); }

// ---- diyalog bayraklari (main.cpp:168'in stub'lari) ----
static bool g_gotoOpen = false, g_editOpen = false, g_copyOpen = false,
            g_searchOpen = false, g_refsPopupOpen = false;

// ---- yazi tipi yardimcilari (gercek olanlar g_fonts kullanir; burada
// ImGui'in varsayilanlari doner — harness render'lari boyle de gercektir) ----
inline ImFont* GetDisasmFont() { return ImGui::GetFont(); }
inline ImFont* GetDisasmFontBold() { return ImGui::GetFont(); }
inline ImFont* GetHexFont() { return ImGui::GetFont(); }
inline float GetDisasmFontSize() { return ImGui::GetFontSize(); }
inline float GetHexFontSize() { return ImGui::GetFontSize(); }
