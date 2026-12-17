// tests/dbg_paste.cpp — FormPastePanel/Merge agac ayiklama
#include "../ui_form.h"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "../ImGui/imgui.h"
#include "../ImGui/imgui_internal.h"
#include <cstdio>

extern "C" void MVPImGuiAssertFail(const char*, const char*, int) {}

static void Frame() {
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(1600, 900);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    ui_form::FormFrame();
    ImGui::EndFrame();
}
static void Settle(int n = 2) { for (int i = 0; i < n; i++) Frame(); }

int main() {
    ImGui::CreateContext();
    ImGui::GetIO().Fonts->AddFontDefault();
    ImGui::GetIO().Fonts->Build();
    ui_form::ViewRenderer stub = [](InstanceInfo*) {};
    ui_form::FormRegisterView("imports", "Imports", stub);
    ui_form::FormRegisterView("sections", "Sections", stub);
    ui_form::FormRegisterView("disasm", "Disasm", stub);
    ui_form::FormRegisterView("hexdump", "HexDump", stub);
    ui_form::FormRegisterView("navdis", "NavDis", stub);
    ui_form::FormRegisterView("navhex", "NavHex", stub);
    ui_form::FormInit(0);
    Settle(3);

    std::printf("V0: panel=%d tab=%d healthy=%d\n",
        ui_form::FormPanelCount(), ui_form::FormTabCount(), ui_form::FormTreeHealthy());
    std::string l0;
    ui_form::FormLayoutSave(l0);
    std::printf("--- LAYOUT V0 ---\n%s----------------\n", l0.c_str());

    // cut: 2. panel (disG) — 1 sekmeli degil (Disasm(1) tek!) — ord 1 = disG
    std::vector<ui_form::StashTab> stash;
    bool ok = ui_form::FormCutPanel(1, stash);
    Settle(2);
    std::printf("cut(%d): stash=%zu panel=%d tab=%d healthy=%d\n",
        ok, stash.size(), ui_form::FormPanelCount(), ui_form::FormTabCount(), ui_form::FormTreeHealthy());
    std::string l1;
    ui_form::FormLayoutSave(l1);
    std::printf("--- LAYOUT CUT ---\n%s----------------\n", l1.c_str());

    ok = ui_form::FormPastePanel(stash);
    Settle(2);
    std::printf("paste(%d): panel=%d tab=%d healthy=%d\n",
        ok, ui_form::FormPanelCount(), ui_form::FormTabCount(), ui_form::FormTreeHealthy());
    std::string l2;
    ui_form::FormLayoutSave(l2);
    std::printf("--- LAYOUT PASTE ---\n%s----------------\n", l2.c_str());

    // merge: son panel (yapistirilan) → panel 0'a
    ok = ui_form::FormMergePanels(ui_form::FormPanelCount() - 1, 0);
    Settle(2);
    std::printf("merge(%d): panel=%d tab=%d healthy=%d\n",
        ok, ui_form::FormPanelCount(), ui_form::FormTabCount(), ui_form::FormTreeHealthy());
    std::string l3;
    ui_form::FormLayoutSave(l3);
    std::printf("--- LAYOUT MERGE ---\n%s----------------\n", l3.c_str());
    return 0;
}
