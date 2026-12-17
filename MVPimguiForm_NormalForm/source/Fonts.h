#pragma once
#include "stdafx.h"
#include "ImGui/imgui_impl_dx11.h"

//=============================================================================
// FONT SYSTEM
//=============================================================================
struct FontSystem {
    // Font pointers
    ImFont* Default = nullptr;
    ImFont* Mono = nullptr;
    ImFont* MonoBold = nullptr;
    ImFont* MonoSmall = nullptr;
    ImFont* Hex = nullptr;
    ImFont* HexBold = nullptr;

    // Settings
    float DisasmSize = 15.0f;
    float HexSize = 15.0f;
    int DisasmFontIdx = 3;  // Lucida Console
    int HexFontIdx = 3;

    // State
    bool SettingsOpen = false;
    bool NeedRebuild = false;

    // Available fonts
    static constexpr const char* Names[] = {
        "Segoe UI", "Courier New", "Consolas", "Lucida Console",
        "Cascadia Mono", "Tahoma", "Arial"
    };
    static constexpr int Count = 7;

    //=========================================================================
    // API
    //=========================================================================
    std::string GetPath(const char* name, bool bold = false) {
        char wd[MAX_PATH]; GetWindowsDirectoryA(wd, MAX_PATH);
        std::string fd = std::string(wd) + "\\Fonts\\";

        struct FontFile { const char* name; const char* file; const char* bold; };
        static const FontFile files[] = {
            {"Segoe UI", "segoeui.ttf", "segoeuib.ttf"},
            {"Courier New", "cour.ttf", "courbd.ttf"},
            {"Consolas", "consola.ttf", "consolab.ttf"},
            {"Lucida Console", "lucon.ttf", "lucon.ttf"},
            {"Cascadia Mono", "CascadiaMono.ttf", "CascadiaMonoPL-Bold.ttf"},
            {"Tahoma", "tahoma.ttf", "tahomabd.ttf"},
            {"Arial", "arial.ttf", "arialbd.ttf"}
        };

        for (auto& f : files)
            if (!strcmp(name, f.name)) return fd + (bold ? f.bold : f.file);
        return fd + "segoeui.ttf";
    }

    void Load() {
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->Clear();

        ImFontConfig cfg;
        cfg.OversampleH = 2; cfg.OversampleV = 1; cfg.PixelSnapH = true;

        Default = io.Fonts->AddFontDefault();

        // Disasm fonts
        std::string dp = GetPath(Names[DisasmFontIdx]);
        std::string dbp = GetPath(Names[DisasmFontIdx], true);
        if (FILE* f = fopen(dp.c_str(), "rb")) { fclose(f); Mono = io.Fonts->AddFontFromFileTTF(dp.c_str(), DisasmSize, &cfg); }
        if (FILE* f = fopen(dbp.c_str(), "rb")) { fclose(f); MonoBold = io.Fonts->AddFontFromFileTTF(dbp.c_str(), DisasmSize, &cfg); }
        MonoSmall = io.Fonts->AddFontFromFileTTF(dp.c_str(), DisasmSize - 2, &cfg);

        // Hex fonts  
        std::string hp = GetPath(Names[HexFontIdx]);
        std::string hbp = GetPath(Names[HexFontIdx], true);
        if (FILE* f = fopen(hp.c_str(), "rb")) { fclose(f); Hex = io.Fonts->AddFontFromFileTTF(hp.c_str(), HexSize, &cfg); }
        if (FILE* f = fopen(hbp.c_str(), "rb")) { fclose(f); HexBold = io.Fonts->AddFontFromFileTTF(hbp.c_str(), HexSize, &cfg); }

        // Fallbacks
        if (!Mono) Mono = Default;
        if (!MonoBold) MonoBold = Mono;
        if (!MonoSmall) MonoSmall = Mono;
        if (!Hex) Hex = Mono;
        if (!HexBold) HexBold = Hex;

        io.Fonts->Build();
    }

    void Rebuild() {
        ImGui_ImplDX11_InvalidateDeviceObjects();
        Load();
        ImGui_ImplDX11_CreateDeviceObjects();
        NeedRebuild = false;
    }

    void OpenSettings() { SettingsOpen = true; }
    void CloseSettings() { SettingsOpen = false; }

    //=========================================================================
    // Settings Dialog - API olarak kullanılır
    //=========================================================================
    void RenderSettingsDialog() {
        if (!SettingsOpen) return;

        ImGui::SetNextWindowSize(ImVec2(450, 400), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Font Settings", &SettingsOpen, ImGuiWindowFlags_NoCollapse)) {
            // Disasm Font
            ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Disassembly Font");
            ImGui::Separator();
            ImGui::Text("Font:"); ImGui::SameLine(120); ImGui::SetNextItemWidth(200);
            if (ImGui::Combo("##df", &DisasmFontIdx, Names, Count)) NeedRebuild = true;
            ImGui::Text("Size:"); ImGui::SameLine(120); ImGui::SetNextItemWidth(150);
            if (ImGui::SliderFloat("##ds", &DisasmSize, 8, 24, "%.0f px")) NeedRebuild = true;

            ImGui::Spacing();

            // Hex Font
            ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "HexDump Font");
            ImGui::Separator();
            ImGui::Text("Font:"); ImGui::SameLine(120); ImGui::SetNextItemWidth(200);
            if (ImGui::Combo("##hf", &HexFontIdx, Names, Count)) NeedRebuild = true;
            ImGui::Text("Size:"); ImGui::SameLine(120); ImGui::SetNextItemWidth(150);
            if (ImGui::SliderFloat("##hs", &HexSize, 8, 24, "%.0f px")) NeedRebuild = true;

            // Preview
            ImGui::Spacing(); ImGui::Separator();
            ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.3f, 1), "Preview");
            if (Mono) { ImGui::PushFont(Mono); ImGui::Text("00401000  mov eax, [ebp-04]"); ImGui::PopFont(); }
            if (Hex) { ImGui::PushFont(Hex); ImGui::Text("00401000  55 8B EC 83 EC 10"); ImGui::PopFont(); }

            // Buttons
            ImGui::Spacing(); ImGui::Separator();
            if (ImGui::Button("Apply", ImVec2(80, 0))) { if (NeedRebuild) Rebuild(); }
            ImGui::SameLine();
            if (ImGui::Button("Close", ImVec2(80, 0))) { if (NeedRebuild) Rebuild(); SettingsOpen = false; }
        }
        ImGui::End();
    }

    // Config
    void SaveConfig(std::ofstream& f) {
        f << "\n[Fonts]\n";
        f << "disasmFontIdx=" << DisasmFontIdx << "\n";
        f << "disasmFontSize=" << DisasmSize << "\n";
        f << "hexFontIdx=" << HexFontIdx << "\n";
        f << "hexFontSize=" << HexSize << "\n";
    }

    void LoadConfig(const std::map<std::string, std::string>& cfg) {
        try {
            if (cfg.count("disasmFontIdx")) DisasmFontIdx = std::stoi(cfg.at("disasmFontIdx"));
            if (cfg.count("disasmFontSize")) DisasmSize = std::stof(cfg.at("disasmFontSize"));
            if (cfg.count("hexFontIdx")) HexFontIdx = std::stoi(cfg.at("hexFontIdx"));
            if (cfg.count("hexFontSize")) HexSize = std::stof(cfg.at("hexFontSize"));
        }
        catch (...) {}
        DisasmFontIdx = std::clamp(DisasmFontIdx, 0, Count - 1);
        HexFontIdx = std::clamp(HexFontIdx, 0, Count - 1);
        DisasmSize = std::clamp(DisasmSize, 8.0f, 30.0f);
        HexSize = std::clamp(HexSize, 8.0f, 30.0f);
    }
};

// Global instance
inline FontSystem g_fonts;

//=============================================================================
// SIMPLE API (main.cpp için)
//=============================================================================
inline void OpenFontSettings() { g_fonts.OpenSettings(); }
inline void CloseFontSettings() { g_fonts.CloseSettings(); }
inline bool IsFontSettingsOpen() { return g_fonts.SettingsOpen; }
inline void RenderFontDialog() { g_fonts.RenderSettingsDialog(); }
inline ImFont* GetDisasmFont() { return g_fonts.Mono; }
inline ImFont* GetDisasmFontBold() { return g_fonts.MonoBold; }
inline ImFont* GetHexFont() { return g_fonts.Hex; }
inline float GetDisasmFontSize() { return g_fonts.DisasmSize; }
inline float GetHexFontSize() { return g_fonts.HexSize; }