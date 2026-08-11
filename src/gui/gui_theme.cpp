// gui_theme.cpp
//
// what this file does:
// this is the real code that paints the style of our banking window. we set a
// dark blue background, soft rounded corners and one accent colour, so the app
// looks like a modern banking dashboard instead of a plain grey box.
//
// functions in this file:
//   hexColour     splits a hex number into red, green and blue parts
//   hexColour32   the same thing but in the packed form the draw list wants
//   applyTheme    fills the imgui style structure with all our colours
//   loadAppFont   tries a list of system fonts and loads the first one found
//   pushTextSize  asks imgui to draw the next text at a different size
//   popTextSize   puts the text size back to normal

#include "gui/gui_theme.h"

#include <cstdio>

ImVec4 hexColour(unsigned int hex, float alpha) {
    float red = (float)((hex >> 16) & 0xFF) / 255.0f;
    float green = (float)((hex >> 8) & 0xFF) / 255.0f;
    float blue = (float)(hex & 0xFF) / 255.0f;
    return ImVec4(red, green, blue, alpha);
}

ImU32 hexColour32(unsigned int hex, float alpha) {
    return ImGui::ColorConvertFloat4ToU32(hexColour(hex, alpha));
}

void applyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    // rounded corners everywhere so the app feels soft and modern
    style.WindowRounding = 0.0f;
    style.ChildRounding = 12.0f;
    style.FrameRounding = 8.0f;
    style.PopupRounding = 10.0f;
    style.ScrollbarRounding = 10.0f;
    style.GrabRounding = 8.0f;
    style.TabRounding = 8.0f;

    // spacing, a little more air than the imgui default
    style.WindowPadding = ImVec2(18, 18);
    style.FramePadding = ImVec2(12, 8);
    style.ItemSpacing = ImVec2(10, 10);
    style.ItemInnerSpacing = ImVec2(8, 6);
    style.CellPadding = ImVec2(10, 8);
    style.ScrollbarSize = 12.0f;
    style.GrabMinSize = 12.0f;

    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.PopupBorderSize = 1.0f;

    ImVec4* colours = style.Colors;

    colours[ImGuiCol_WindowBg] = hexColour(COL_BG, 1.0f);
    colours[ImGuiCol_ChildBg] = hexColour(COL_PANEL, 1.0f);
    colours[ImGuiCol_PopupBg] = hexColour(COL_PANEL, 0.98f);
    colours[ImGuiCol_Border] = hexColour(COL_LINE, 1.0f);
    colours[ImGuiCol_BorderShadow] = hexColour(COL_BG, 0.0f);

    colours[ImGuiCol_Text] = hexColour(COL_TEXT, 1.0f);
    colours[ImGuiCol_TextDisabled] = hexColour(COL_TEXT_DIM, 1.0f);

    colours[ImGuiCol_FrameBg] = hexColour(COL_PANEL_SOFT, 1.0f);
    colours[ImGuiCol_FrameBgHovered] = hexColour(COL_PANEL_SOFT, 0.8f);
    colours[ImGuiCol_FrameBgActive] = hexColour(COL_ACCENT, 0.35f);

    colours[ImGuiCol_TitleBg] = hexColour(COL_PANEL, 1.0f);
    colours[ImGuiCol_TitleBgActive] = hexColour(COL_PANEL, 1.0f);
    colours[ImGuiCol_TitleBgCollapsed] = hexColour(COL_PANEL, 1.0f);

    colours[ImGuiCol_Button] = hexColour(COL_ACCENT, 1.0f);
    colours[ImGuiCol_ButtonHovered] = hexColour(COL_ACCENT, 0.85f);
    colours[ImGuiCol_ButtonActive] = hexColour(COL_ACCENT_DARK, 1.0f);

    colours[ImGuiCol_Header] = hexColour(COL_ACCENT, 0.30f);
    colours[ImGuiCol_HeaderHovered] = hexColour(COL_ACCENT, 0.45f);
    colours[ImGuiCol_HeaderActive] = hexColour(COL_ACCENT, 0.60f);

    colours[ImGuiCol_CheckMark] = hexColour(COL_ACCENT, 1.0f);
    colours[ImGuiCol_SliderGrab] = hexColour(COL_ACCENT, 1.0f);
    colours[ImGuiCol_SliderGrabActive] = hexColour(COL_ACCENT_DARK, 1.0f);

    colours[ImGuiCol_Separator] = hexColour(COL_LINE, 1.0f);
    colours[ImGuiCol_SeparatorHovered] = hexColour(COL_ACCENT, 0.7f);
    colours[ImGuiCol_SeparatorActive] = hexColour(COL_ACCENT, 1.0f);

    colours[ImGuiCol_ScrollbarBg] = hexColour(COL_BG, 0.0f);
    colours[ImGuiCol_ScrollbarGrab] = hexColour(COL_LINE, 1.0f);
    colours[ImGuiCol_ScrollbarGrabHovered] = hexColour(COL_ACCENT, 0.6f);
    colours[ImGuiCol_ScrollbarGrabActive] = hexColour(COL_ACCENT, 1.0f);

    colours[ImGuiCol_TableHeaderBg] = hexColour(COL_PANEL_SOFT, 1.0f);
    colours[ImGuiCol_TableBorderStrong] = hexColour(COL_LINE, 1.0f);
    colours[ImGuiCol_TableBorderLight] = hexColour(COL_LINE, 0.6f);
    colours[ImGuiCol_TableRowBg] = hexColour(COL_PANEL, 0.0f);
    colours[ImGuiCol_TableRowBgAlt] = hexColour(COL_PANEL_SOFT, 0.35f);

    colours[ImGuiCol_PlotLines] = hexColour(COL_ACCENT, 1.0f);
    colours[ImGuiCol_PlotHistogram] = hexColour(COL_ACCENT, 1.0f);
    colours[ImGuiCol_PlotHistogramHovered] = hexColour(COL_GOOD, 1.0f);
}

// the typewriter font, it is only used for the printed receipt because a
// receipt only lines up when every letter has the same width
static ImFont* receiptFont = 0;

// tries a list of file paths and loads the first font that really opens
static ImFont* loadFirstFontThatExists(const char* paths[], int howMany, float size) {
    ImGuiIO& io = ImGui::GetIO();

    for (int i = 0; i < howMany; i++) {
        FILE* test = fopen(paths[i], "rb");
        if (test == 0) continue;

        fclose(test);
        return io.Fonts->AddFontFromFileTTF(paths[i], size);
    }
    return 0;
}

void loadAppFont() {
    ImGuiIO& io = ImGui::GetIO();

    // the normal font of the whole app
    const char* normalPaths[6] = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf"
    };

    if (loadFirstFontThatExists(normalPaths, 6, TEXT_NORMAL) == 0) {
        // no system font was found so we fall back to the built in one
        io.Fonts->AddFontDefault();
    }

    // the typewriter font for the receipt, it is fine if this one is missing
    const char* monoPaths[5] = {
        "/System/Library/Fonts/Supplemental/Courier New.ttf",
        "/System/Library/Fonts/Supplemental/Andale Mono.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/cour.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
    };
    receiptFont = loadFirstFontThatExists(monoPaths, 5, 15.0f);
}

ImFont* monoFont() {
    return receiptFont;
}

void pushTextSize(float size) {
    // passing zero for the font means keep the font we already have and only
    // change the size, which is exactly what we want here
    ImGui::PushFont(0, size);
}

void popTextSize() {
    ImGui::PopFont();
}
