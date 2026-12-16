// app_renderer_stubs.h - the UI-state symbols the extracted renderer layer of
// main.cpp references but that live outside it (dialog flags, the log buffer).
// The harness never opens a dialog, so these stay at their defaults; the
// rendering code itself is the verbatim extraction.
#pragma once
#include <cstdarg>
#include <functional>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

static bool g_gotoOpen = false, g_editOpen = false, g_copyOpen = false,
            g_searchOpen = false, g_refsPopupOpen = false, g_displaySettingsOpen = false,
            g_columnSettingsOpen = false, g_injDlgOpen = false, g_freeMemDlgOpen = false,
            g_newInstanceDlgOpen = false, g_saveSelectDlgOpen = false,
            g_instanceManagerDlgOpen = false, g_addTabsDlgOpen = false;

static bool IsFontSettingsOpen() { return false; }
static bool IsAnyDialogOpen() { return false; }   // no dialog opens in the harness

// Theme.h needs stdafx.h (d3d11); only these are needed here
enum class ThemeMode { Dark, Light };
static ThemeMode g_themeMode = ThemeMode::Dark;
struct ThemeColorsStub {
    ImU32 White = 0xFFFFFFFF, Red = 0xFF4040FF, Blue = 0xFFCC6633, Green = 0xFF40CC40,
         Gray = 0xFF808080, Cyan = 0xFFC0C000, Orange = 0xFF4080FF, Yellow = 0xFF40FFFF,
         Purple = 0xFFC040FF, Selection = 0xFF4060A0, SelectionBorder = 0xFF5090C0,
         Background = 0xFF1C1C22, BackgroundAlt = 0xFF242430, Border = 0xFF505060,
         Text = 0xFFE0E0E0, TextMuted = 0xFF808080;
};
static ThemeColorsStub g_colors;

// font helpers of Fonts.h (no real fonts in the harness; callers null-check)
static ImFont* GetDisasmFont() { return nullptr; }
static ImFont* GetDisasmFontBold() { return nullptr; }
static float GetDisasmFontSize() { return 13.0f; }
static ImFont* GetHexFont() { return ImGui::GetFont(); }   // the app has its Mono font; the harness the default
static float GetHexFontSize() { return 13.0f; }
// deferred work of the fixed main loop; the harness has no main loop
static void DoOpen() {}
static void RunAfterFrame(std::function<void()> f) { (void)f; }

static std::mutex g_logMtx;
static std::vector<std::string> g_log;
static void Log(const char* fmt, ...) {
    char buf[512];
    va_list a;
    va_start(a, fmt);
    vsnprintf(buf, sizeof(buf), fmt, a);
    va_end(a);
    std::lock_guard<std::mutex> lk(g_logMtx);
    g_log.push_back(buf);
    if (g_log.size() > 500) g_log.erase(g_log.begin());
}
