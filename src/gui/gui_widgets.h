// gui_widgets.h
//
// what this file does:
// dear imgui gives us buttons and text boxes but it does not give us bank
// looking pieces like a stat card or a coloured status badge. this file builds
// those pieces once so every screen can reuse them and the whole app stays
// looking the same.
//
// functions in this file:
//   pageTitle        the big heading and the small grey line under it
//   sectionLabel     a small quiet heading above a group of fields
//   dimText          normal text painted in the quiet grey colour
//   statCard         a rounded card showing one number with a label and an icon
//   badge            a small rounded coloured label like active or frozen
//   moneyText        money text painted green for in and red for out
//   labelledInput    a label with a text box under it, returns true when edited
//   labelledPassword the same but the letters are hidden with stars
//   labelledCombo    a label with a drop down list under it
//   bigButton        a wide button that is easy to click during a demo
//   ghostButton      a see through button used for less important actions
//   dangerButton     a red button used for freeze, close and reject
//   barChart         our own bar chart with two colours and a hover tooltip
//   progressBar      a rounded progress bar with a percent written inside
//   noteRow          one row of the atm cash tray showing a note and its count
//   emptyState       a friendly message shown when a table has no rows
//   keypadButton     one big key of the atm number pad
//   drawCardPanel    starts a rounded panel, call endCardPanel when finished
//   endCardPanel     closes the panel that drawCardPanel opened
//   spacerY          leaves an empty gap of the given height

#ifndef GUI_WIDGETS_H
#define GUI_WIDGETS_H

#include <string>
#include <vector>

#include "imgui.h"

void pageTitle(std::string title, std::string subtitle);
void sectionLabel(std::string text);
void dimText(std::string text);

void statCard(std::string label, std::string value, std::string hint,
              unsigned int colour, float width);
void badge(std::string text, unsigned int colour);
void moneyText(double amount, bool isIncoming);

bool labelledInput(std::string label, std::string hint, char* buffer, int bufferSize);
bool labelledPassword(std::string label, std::string hint, char* buffer, int bufferSize);
bool labelledCombo(std::string label, const char* const items[], int itemCount, int* chosen);

bool bigButton(std::string text, float width, float height);
bool ghostButton(std::string text, float width, float height);
bool dangerButton(std::string text, float width, float height);

void barChart(std::vector<std::string> labels, std::vector<double> seriesA,
              std::vector<double> seriesB, float height);
void progressBar(double percent, float width, unsigned int colour);
void noteRow(int noteValue, int count, int maxCount);
void emptyState(std::string message);
bool keypadButton(std::string text, float size);

void drawCardPanel(std::string id, float width, float height);
void endCardPanel();
void spacerY(float height);

#endif
