#pragma once
#include "stdafx.h"
#include "GUI_Skills.h"

//=============================================================================
// THEME SYSTEM
//=============================================================================
enum class ThemeMode { Dark, Light };

struct ThemeColors {
    ImU32 White, Red, Blue, Green, Gray, Cyan, Orange, Yellow, Purple;
    ImU32 Selection, SelectionBorder, Background, BackgroundAlt, HeaderBg;
    ImU32 Text, TextDim, TextMuted, Border, Accent;
    ImVec4 TitleBg, TitleText, ButtonBg, ButtonHover, PanelBg, PanelBgAlt, MenuBg;
};

// Globals
inline ThemeMode g_themeMode = ThemeMode::Dark;
inline ThemeColors g_colors;

//=============================================================================
// API
//=============================================================================
inline void UpdateThemeColors() {
    if (g_themeMode == ThemeMode::Dark) {
        g_colors = {
            IM_COL32(255,255,255,255), IM_COL32(255,100,100,255), IM_COL32(100,160,255,255),
            IM_COL32(100,220,100,255), IM_COL32(150,150,150,255), IM_COL32(100,220,220,255),
            IM_COL32(255,180,80,255), IM_COL32(255,255,100,255), IM_COL32(200,150,255,255),
            IM_COL32(35,45,75,200), IM_COL32(70,90,140,255), IM_COL32(20,20,25,255),
            IM_COL32(25,25,30,100), IM_COL32(35,35,45,255), IM_COL32(255,255,255,255),
            IM_COL32(150,150,150,255), IM_COL32(100,100,100,255), IM_COL32(60,60,80,255),
            IM_COL32(255,150,50,255),
            {0.10f,0.08f,0.06f,1}, {0.95f,0.90f,0.82f,1}, {0.22f,0.18f,0.14f,1},
            {0.58f,0.35f,0.12f,1}, {0.08f,0.07f,0.06f,1}, {0.10f,0.09f,0.08f,1}, {0.12f,0.10f,0.08f,1}
        };
    }
    else {
        g_colors = {
            IM_COL32(0,0,0,255), IM_COL32(200,80,80,255), IM_COL32(50,100,180,255),
            IM_COL32(50,150,50,255), IM_COL32(100,100,100,255), IM_COL32(40,140,140,255),
            IM_COL32(180,120,50,255), IM_COL32(150,140,40,255), IM_COL32(130,90,180,255),
            IM_COL32(200,215,240,200), IM_COL32(120,150,200,255), IM_COL32(240,240,240,255),
            IM_COL32(235,235,235,100), IM_COL32(230,230,235,255), IM_COL32(0,0,0,255),
            IM_COL32(80,80,80,255), IM_COL32(120,120,120,255), IM_COL32(200,200,210,255),
            IM_COL32(80,140,200,255),
            {0.90f,0.90f,0.92f,1}, {0.0f,0.0f,0.0f,1}, {0.85f,0.85f,0.88f,1},
            {0.75f,0.80f,0.88f,1}, {0.94f,0.94f,0.94f,1}, {0.92f,0.92f,0.92f,1}, {0.96f,0.96f,0.96f,1}
        };
    }
}

inline void ApplyThemeToGUI() {
    Theme& t = GUI.GetTheme();
    if (g_themeMode == ThemeMode::Dark) {
        t.tabActive = ImVec4(0.90f, 0.45f, 0.10f, 1); t.tabHover = ImVec4(0.70f, 0.35f, 0.10f, 1); t.tabInactive = ImVec4(0.22f, 0.18f, 0.15f, 1);
        t.tabText = ImVec4(1, 1, 1, 1); t.tabTextDim = ImVec4(0.70f, 0.65f, 0.60f, 1);
        t.panelBg = ImVec4(0.08f, 0.07f, 0.06f, 1); t.panelBgAlt = ImVec4(0.10f, 0.09f, 0.08f, 1);
        t.border = ImVec4(0.30f, 0.25f, 0.20f, 1); t.header = ImVec4(0.14f, 0.12f, 0.10f, 1);
        t.titleBg = ImVec4(0.10f, 0.08f, 0.06f, 1); t.titleText = ImVec4(0.95f, 0.90f, 0.82f, 1);
        t.menuBg = ImVec4(0.12f, 0.10f, 0.08f, 1); t.menuHover = ImVec4(0.80f, 0.45f, 0.12f, 1);
        t.button = ImVec4(0.22f, 0.18f, 0.14f, 1); t.buttonHover = ImVec4(0.58f, 0.35f, 0.12f, 1); t.buttonActive = ImVec4(0.80f, 0.45f, 0.15f, 1);
        t.closeBtn = ImVec4(0.70f, 0.20f, 0.15f, 1); t.closeBtnHover = ImVec4(0.90f, 0.25f, 0.20f, 1); t.minmaxHover = ImVec4(0.50f, 0.42f, 0.35f, 1);
        t.accent = ImVec4(0.90f, 0.50f, 0.12f, 1); t.accentLight = ImVec4(1, 0.70f, 0.40f, 1);
        t.text = ImVec4(0.95f, 0.93f, 0.90f, 1); t.textDim = ImVec4(0.55f, 0.52f, 0.48f, 1);
    }
    else {
        t.tabActive = ImVec4(0.45f, 0.60f, 0.80f, 1); t.tabHover = ImVec4(0.55f, 0.68f, 0.85f, 1); t.tabInactive = ImVec4(0.82f, 0.82f, 0.85f, 1);
        t.tabText = ImVec4(0.0f, 0.0f, 0.0f, 1); t.tabTextDim = ImVec4(0.35f, 0.35f, 0.40f, 1);
        t.panelBg = ImVec4(0.94f, 0.94f, 0.94f, 1); t.panelBgAlt = ImVec4(0.92f, 0.92f, 0.92f, 1);
        t.border = ImVec4(0.75f, 0.75f, 0.78f, 1); t.header = ImVec4(0.88f, 0.88f, 0.90f, 1);
        t.titleBg = ImVec4(0.90f, 0.90f, 0.92f, 1); t.titleText = ImVec4(0.0f, 0.0f, 0.0f, 1);
        t.menuBg = ImVec4(0.96f, 0.96f, 0.96f, 1); t.menuHover = ImVec4(0.55f, 0.70f, 0.90f, 1);
        t.button = ImVec4(0.85f, 0.85f, 0.87f, 1); t.buttonHover = ImVec4(0.75f, 0.80f, 0.88f, 1); t.buttonActive = ImVec4(0.60f, 0.70f, 0.85f, 1);
        t.closeBtn = ImVec4(0.88f, 0.50f, 0.45f, 1); t.closeBtnHover = ImVec4(0.95f, 0.45f, 0.40f, 1); t.minmaxHover = ImVec4(0.75f, 0.78f, 0.82f, 1);
        t.accent = ImVec4(0.45f, 0.60f, 0.80f, 1); t.accentLight = ImVec4(0.60f, 0.75f, 0.95f, 1);
        t.text = ImVec4(0.0f, 0.0f, 0.0f, 1); t.textDim = ImVec4(0.40f, 0.40f, 0.45f, 1);
    }
}

inline void SetTheme(ThemeMode mode) {
    g_themeMode = mode;
    UpdateThemeColors();
    ApplyThemeToGUI();
}

inline void ToggleTheme() {
    SetTheme(g_themeMode == ThemeMode::Dark ? ThemeMode::Light : ThemeMode::Dark);
}

inline const char* GetThemeName() {
    return g_themeMode == ThemeMode::Dark ? "Dark" : "Light";
}

// Config için
inline void SaveThemeConfig(std::ofstream& f) {
    f << "[Theme]\nmode=" << (g_themeMode == ThemeMode::Dark ? "dark" : "light") << "\n";
}

inline void LoadThemeConfig(const std::map<std::string, std::string>& cfg) {
    if (cfg.count("mode")) g_themeMode = (cfg.at("mode") == "light") ? ThemeMode::Light : ThemeMode::Dark;
}