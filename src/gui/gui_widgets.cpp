// gui_widgets.cpp
//
// what this file does:
// this is the real drawing code of our reusable screen pieces. most of them use
// the imgui draw list, which lets us paint rectangles, circles and text exactly
// where we want them, and that is how we get the card look and the bar chart.
//
// functions in this file:
//   pageTitle        draws the big heading and a quiet subtitle
//   sectionLabel     draws a small grey heading with a gap above it
//   dimText          draws text in the quiet grey colour
//   statCard         paints a rounded card, a coloured strip, a label and a value
//   badge            paints a small rounded pill with see through colour
//   moneyText        paints money in green or red with a plus or a minus
//   labelledInput    a label, a text box and an optional hint under it
//   labelledPassword the same but imgui hides the letters for us
//   labelledCombo    a label with a drop down list under it
//   bigButton        a wide accent coloured button
//   ghostButton      a see through button with a border
//   dangerButton     a red button for the actions that need care
//   barChart         paints two bars for every day plus a hover tooltip
//   progressBar      paints a rounded track, a filled part and a percent
//   noteRow          paints one note value, a small bar and the note count
//   emptyState       paints a centred grey message
//   keypadButton     paints one square key of the atm number pad
//   drawCardPanel    begins a child window that looks like a card
//   endCardPanel     ends that child window
//   spacerY          adds a vertical gap

#include "gui/gui_widgets.h"

#include <cstdio>

#include "gui/gui_theme.h"
#include "core/helpers.h"

void spacerY(float height) {
    ImGui::Dummy(ImVec2(1.0f, height));
}

void pageTitle(std::string title, std::string subtitle) {
    pushTextSize(TEXT_BIG);
    ImGui::TextUnformatted(title.c_str());
    popTextSize();

    if (subtitle != "") {
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_TEXT_DIM, 1.0f));
        pushTextSize(TEXT_SMALL);
        ImGui::TextUnformatted(subtitle.c_str());
        popTextSize();
        ImGui::PopStyleColor();
    }
    spacerY(6.0f);
}

void sectionLabel(std::string text) {
    spacerY(4.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_TEXT_DIM, 1.0f));
    pushTextSize(TEXT_SMALL);
    ImGui::TextUnformatted(lower(text).c_str());
    popTextSize();
    ImGui::PopStyleColor();
}

void dimText(std::string text) {
    ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_TEXT_DIM, 1.0f));
    pushTextSize(TEXT_SMALL);
    ImGui::TextUnformatted(text.c_str());
    popTextSize();
    ImGui::PopStyleColor();
}

void statCard(std::string label, std::string value, std::string hint,
              unsigned int colour, float width) {
    float height = 108.0f;
    ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* paint = ImGui::GetWindowDrawList();

    // the card background and its thin border
    paint->AddRectFilled(start, ImVec2(start.x + width, start.y + height),
                         hexColour32(COL_PANEL, 1.0f), 12.0f);
    paint->AddRect(start, ImVec2(start.x + width, start.y + height),
                   hexColour32(COL_LINE, 1.0f), 12.0f);

    // a coloured strip down the left side tells the eye what the card is about
    paint->AddRectFilled(ImVec2(start.x, start.y + 14.0f),
                         ImVec2(start.x + 4.0f, start.y + height - 14.0f),
                         hexColour32(colour, 1.0f), 2.0f);

    // a soft round glow in the corner, this is only for looks
    paint->AddCircleFilled(ImVec2(start.x + width - 26.0f, start.y + 26.0f), 16.0f,
                           hexColour32(colour, 0.14f));

    paint->AddText(ImGui::GetFont(), TEXT_SMALL, ImVec2(start.x + 20.0f, start.y + 16.0f),
                   hexColour32(COL_TEXT_DIM, 1.0f), label.c_str());

    // the value is drawn bigger so the eye lands on the number first
    paint->AddText(ImGui::GetFont(), 27.0f, ImVec2(start.x + 20.0f, start.y + 40.0f),
                   hexColour32(COL_TEXT, 1.0f), value.c_str());

    if (hint != "") {
        paint->AddText(ImGui::GetFont(), TEXT_SMALL,
                       ImVec2(start.x + 20.0f, start.y + height - 26.0f),
                       hexColour32(colour, 1.0f), hint.c_str());
    }

    ImGui::Dummy(ImVec2(width, height));
}

void badge(std::string text, unsigned int colour) {
    ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
    float padX = 10.0f;
    float padY = 3.0f;

    ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* paint = ImGui::GetWindowDrawList();

    ImVec2 corner = ImVec2(start.x + textSize.x + padX * 2, start.y + textSize.y + padY * 2);
    paint->AddRectFilled(start, corner, hexColour32(colour, 0.18f), 20.0f);
    paint->AddText(ImVec2(start.x + padX, start.y + padY), hexColour32(colour, 1.0f), text.c_str());

    ImGui::Dummy(ImVec2(textSize.x + padX * 2, textSize.y + padY * 2));
}

void moneyText(double amount, bool isIncoming) {
    unsigned int colour = COL_BAD;
    std::string sign = "- ";
    if (isIncoming) {
        colour = COL_GOOD;
        sign = "+ ";
    }

    ImGui::PushStyleColor(ImGuiCol_Text, hexColour(colour, 1.0f));
    ImGui::TextUnformatted((sign + formatMoney(amount)).c_str());
    ImGui::PopStyleColor();
}

bool labelledInput(std::string label, std::string hint, char* buffer, int bufferSize) {
    sectionLabel(label);
    ImGui::SetNextItemWidth(-1.0f);

    std::string id = "##" + label;
    bool changed = ImGui::InputText(id.c_str(), buffer, (size_t)bufferSize);

    if (hint != "") dimText(hint);
    return changed;
}

bool labelledPassword(std::string label, std::string hint, char* buffer, int bufferSize) {
    sectionLabel(label);
    ImGui::SetNextItemWidth(-1.0f);

    // the password flag makes imgui show stars instead of the real letters, this
    // is the hidden pin entry bonus feature
    std::string id = "##" + label;
    bool changed = ImGui::InputText(id.c_str(), buffer, (size_t)bufferSize,
                                    ImGuiInputTextFlags_Password);

    if (hint != "") dimText(hint);
    return changed;
}

bool labelledCombo(std::string label, const char* const items[], int itemCount, int* chosen) {
    sectionLabel(label);
    ImGui::SetNextItemWidth(-1.0f);

    std::string id = "##" + label;
    return ImGui::Combo(id.c_str(), chosen, items, itemCount);
}

bool bigButton(std::string text, float width, float height) {
    return ImGui::Button(text.c_str(), ImVec2(width, height));
}

bool ghostButton(std::string text, float width, float height) {
    ImGui::PushStyleColor(ImGuiCol_Button, hexColour(COL_PANEL_SOFT, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hexColour(COL_ACCENT, 0.30f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, hexColour(COL_ACCENT, 0.45f));

    bool pressed = ImGui::Button(text.c_str(), ImVec2(width, height));

    ImGui::PopStyleColor(3);
    return pressed;
}

bool dangerButton(std::string text, float width, float height) {
    ImGui::PushStyleColor(ImGuiCol_Button, hexColour(COL_BAD, 0.85f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hexColour(COL_BAD, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, hexColour(COL_BAD, 0.7f));

    bool pressed = ImGui::Button(text.c_str(), ImVec2(width, height));

    ImGui::PopStyleColor(3);
    return pressed;
}

void barChart(std::vector<std::string> labels, std::vector<double> seriesA,
              std::vector<double> seriesB, float height) {
    int count = (int)labels.size();
    if (count == 0) {
        emptyState("no activity to show yet");
        return;
    }

    float width = ImGui::GetContentRegionAvail().x;
    ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* paint = ImGui::GetWindowDrawList();

    float bottom = start.y + height - 22.0f;  // we keep 22 pixels for the labels

    // first we find the tallest value so every bar can be scaled to it
    double tallest = 1.0;
    for (int i = 0; i < count; i++) {
        if (seriesA[i] > tallest) tallest = seriesA[i];
        if (seriesB[i] > tallest) tallest = seriesB[i];
    }

    // four faint lines across the back make the heights easier to read
    for (int i = 0; i <= 4; i++) {
        float y = start.y + (bottom - start.y) * (float)i / 4.0f;
        paint->AddLine(ImVec2(start.x, y), ImVec2(start.x + width, y),
                       hexColour32(COL_LINE, 0.6f), 1.0f);
    }

    float slotWidth = width / (float)count;
    float barWidth = slotWidth * 0.28f;

    for (int i = 0; i < count; i++) {
        float slotLeft = start.x + slotWidth * i;
        float middle = slotLeft + slotWidth / 2.0f;

        float heightA = (float)(seriesA[i] / tallest) * (bottom - start.y);
        float heightB = (float)(seriesB[i] / tallest) * (bottom - start.y);

        // the money that came in is drawn on the left in green
        paint->AddRectFilled(ImVec2(middle - barWidth - 2.0f, bottom - heightA),
                             ImVec2(middle - 2.0f, bottom), hexColour32(COL_GOOD, 0.9f), 4.0f);

        // the money that went out is drawn on the right in red
        paint->AddRectFilled(ImVec2(middle + 2.0f, bottom - heightB),
                             ImVec2(middle + barWidth + 2.0f, bottom), hexColour32(COL_BAD, 0.9f), 4.0f);

        // the short day label under the bars
        std::string shortLabel = labels[i];
        if ((int)shortLabel.size() >= 10) shortLabel = shortLabel.substr(8, 2);

        ImVec2 labelSize = ImGui::CalcTextSize(shortLabel.c_str());
        paint->AddText(ImVec2(middle - labelSize.x / 2.0f, bottom + 5.0f),
                       hexColour32(COL_TEXT_DIM, 1.0f), shortLabel.c_str());
    }

    ImGui::Dummy(ImVec2(width, height));

    // when the mouse sits over the chart we show the exact numbers of that day
    if (ImGui::IsItemHovered()) {
        float mouseX = ImGui::GetIO().MousePos.x - start.x;
        int slot = (int)(mouseX / slotWidth);

        if (slot >= 0 && slot < count) {
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(labels[slot].c_str());
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_GOOD, 1.0f));
            ImGui::Text("money in   %s", formatMoney(seriesA[slot]).c_str());
            ImGui::PopStyleColor();
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_BAD, 1.0f));
            ImGui::Text("money out  %s", formatMoney(seriesB[slot]).c_str());
            ImGui::PopStyleColor();
            ImGui::EndTooltip();
        }
    }
}

void progressBar(double percent, float width, unsigned int colour) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    float height = 22.0f;
    ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* paint = ImGui::GetWindowDrawList();

    paint->AddRectFilled(start, ImVec2(start.x + width, start.y + height),
                         hexColour32(COL_PANEL_SOFT, 1.0f), height / 2.0f);

    float filled = width * (float)(percent / 100.0);
    if (filled > 4.0f) {
        paint->AddRectFilled(start, ImVec2(start.x + filled, start.y + height),
                             hexColour32(colour, 1.0f), height / 2.0f);
    }

    char text[32];
    snprintf(text, sizeof(text), "%.0f%%", percent);
    ImVec2 textSize = ImGui::CalcTextSize(text);
    paint->AddText(ImVec2(start.x + width / 2.0f - textSize.x / 2.0f, start.y + 2.0f),
                   hexColour32(COL_TEXT, 1.0f), text);

    ImGui::Dummy(ImVec2(width, height));
}

void noteRow(int noteValue, int count, int maxCount) {
    if (maxCount < 1) maxCount = 1;

    ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_TEXT, 1.0f));
    ImGui::Text("Rs. %d", noteValue);
    ImGui::PopStyleColor();

    ImGui::SameLine(110.0f);

    // a small bar that shows how full this note cassette is
    unsigned int colour = COL_GOOD;
    if (count < 20) colour = COL_WARN;
    if (count < 5) colour = COL_BAD;

    double percent = ((double)count / (double)maxCount) * 100.0;
    progressBar(percent, 200.0f, colour);

    ImGui::SameLine();
    dimText(std::to_string(count) + " notes");
}

void emptyState(std::string message) {
    spacerY(20.0f);
    float width = ImGui::GetContentRegionAvail().x;
    ImVec2 textSize = ImGui::CalcTextSize(message.c_str());

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (width - textSize.x) / 2.0f);
    dimText(message);
    spacerY(20.0f);
}

bool keypadButton(std::string text, float size) {
    ImGui::PushStyleColor(ImGuiCol_Button, hexColour(COL_PANEL_SOFT, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hexColour(COL_ACCENT, 0.4f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, hexColour(COL_ACCENT, 0.7f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, size / 2.0f);

    bool pressed = ImGui::Button(text.c_str(), ImVec2(size, size));

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    return pressed;
}

void drawCardPanel(std::string id, float width, float height) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, hexColour(COL_PANEL, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f);
    ImGui::BeginChild(id.c_str(), ImVec2(width, height), true);
}

void endCardPanel() {
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}
