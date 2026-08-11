// gui_theme.h
//
// what this file does:
// this file holds the look of our window, that is the colours, the rounded
// corners, the spacing and the text sizes. we keep it separate from the screens
// so that changing the colour of the whole app only means editing one file.
//
// the colours are written as hex like 0xRRGGBB and a small function turns them
// into the format that dear imgui wants.
//
// functions in this file:
//   hexColour     turns a hex colour and an alpha into an imgui colour
//   hexColour32   the same colour in the packed form the drawing code wants
//   applyTheme    sets every imgui style colour and rounding value
//   loadAppFont   loads a nice system font once at the start
//   pushTextSize  makes the next pieces of text bigger or smaller
//   popTextSize   goes back to the normal text size
//   monoFont      the typewriter font we use for the printed receipt
//
// colour names in this file:
//   COL_BG           the window background
//   COL_PANEL        the card and panel background
//   COL_PANEL_SOFT   a slightly lighter panel for table rows and text boxes
//   COL_ACCENT       the main brand colour of our bank
//   COL_ACCENT_DARK  a darker shade for a pressed button
//   COL_GOOD         green, used for money coming in and for success
//   COL_BAD          red, used for money going out and for errors
//   COL_WARN         amber, used for frozen accounts and warnings
//   COL_TEXT         the normal text colour
//   COL_TEXT_DIM     the quiet text colour for hints and labels
//   COL_LINE         the colour of borders and separators

#ifndef GUI_THEME_H
#define GUI_THEME_H

#include "imgui.h"

// our colour palette, one place for the whole project
const unsigned int COL_BG = 0x0E1220;
const unsigned int COL_PANEL = 0x161B2E;
const unsigned int COL_PANEL_SOFT = 0x1E2540;
const unsigned int COL_ACCENT = 0x5B7CFA;
const unsigned int COL_ACCENT_DARK = 0x3F5CD6;
const unsigned int COL_GOOD = 0x2ED47A;
const unsigned int COL_BAD = 0xFF5C7A;
const unsigned int COL_WARN = 0xFFB020;
const unsigned int COL_TEXT = 0xEAEEF8;
const unsigned int COL_TEXT_DIM = 0x8C96B4;
const unsigned int COL_LINE = 0x2A3252;

// the three text sizes we use in the app
const float TEXT_BIG = 30.0f;
const float TEXT_TITLE = 22.0f;
const float TEXT_NORMAL = 18.0f;
const float TEXT_SMALL = 14.0f;

ImVec4 hexColour(unsigned int hex, float alpha);
ImU32 hexColour32(unsigned int hex, float alpha);

void applyTheme();
void loadAppFont();

void pushTextSize(float size);
void popTextSize();

ImFont* monoFont();

#endif
