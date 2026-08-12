// gui_login.cpp
//
// what this file does:
// this file draws the three screens that come before anything else, the welcome
// screen where you choose which side of the bank you want, the staff sign in
// screen and the customer card and pin screen.
//
// the pin box uses the imgui password flag so the digits show as stars, which is
// the hidden pin entry bonus feature from the project sheet.
//
// functions in this file:
//   drawBrandSide       paints the tall coloured panel with the bank name on it
//   centreBox           works out where to put a box so it sits in the middle
//   drawWelcomePage     the first screen with the two big choices
//   drawAdminLoginPage  the staff username and password screen
//   drawAtmLoginPage    the customer account number and pin screen
//   drawAtmHelpPage     the form a locked out customer sends to the bank staff

#include <string>

#include "bank/admin_ops.h"
#include "bank/atm_ops.h"
#include "bank/support_ops.h"
#include "gui/gui_app.h"
#include "gui/gui_theme.h"
#include "gui/gui_widgets.h"
#include "core/helpers.h"
#include "imgui.h"
#include "storage/storage.h"

// paints the decorated left half of the sign in screens
static void drawBrandSide(float width, float height, std::string caption) {
    ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* paint = ImGui::GetWindowDrawList();

    // a soft top to bottom colour change makes the panel look designed
    paint->AddRectFilledMultiColor(start, ImVec2(start.x + width, start.y + height),
                                   hexColour32(COL_ACCENT, 0.95f),
                                   hexColour32(COL_ACCENT, 0.95f),
                                   hexColour32(0x2A1B5E, 1.0f),
                                   hexColour32(0x2A1B5E, 1.0f));

    // a few see through circles on top, this is only decoration
    paint->AddCircleFilled(ImVec2(start.x + width * 0.75f, start.y + height * 0.22f),
                           height * 0.16f, hexColour32(0xFFFFFF, 0.07f));
    paint->AddCircleFilled(ImVec2(start.x + width * 0.25f, start.y + height * 0.78f),
                           height * 0.22f, hexColour32(0xFFFFFF, 0.05f));
    paint->AddCircle(ImVec2(start.x + width * 0.55f, start.y + height * 0.5f),
                     height * 0.30f, hexColour32(0xFFFFFF, 0.10f), 0, 2.0f);

    paint->AddText(ImGui::GetFont(), 44.0f, ImVec2(start.x + 46.0f, start.y + height * 0.36f),
                   hexColour32(0xFFFFFF, 1.0f), "NOVA BANK");
    paint->AddText(ImGui::GetFont(), TEXT_NORMAL,
                   ImVec2(start.x + 48.0f, start.y + height * 0.36f + 54.0f),
                   hexColour32(0xFFFFFF, 0.85f), caption.c_str());
    paint->AddText(ImGui::GetFont(), TEXT_SMALL,
                   ImVec2(start.x + 48.0f, start.y + height - 60.0f),
                   hexColour32(0xFFFFFF, 0.6f), "banking system and atm simulation, focp project");

    ImGui::Dummy(ImVec2(width, height));
}

// puts the cursor so that a box of this size sits in the middle of the area
static void centreBox(float boxWidth, float boxHeight) {
    ImVec2 area = ImGui::GetContentRegionAvail();

    float padX = (area.x - boxWidth) / 2.0f;
    float padY = (area.y - boxHeight) / 2.0f;
    if (padX < 0.0f) padX = 0.0f;
    if (padY < 0.0f) padY = 0.0f;

    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + padX, ImGui::GetCursorPosY() + padY));
}

void drawWelcomePage(AppState& app) {
    ImVec2 whole = ImGui::GetContentRegionAvail();

    float leftWidth = whole.x * 0.44f;
    drawBrandSide(leftWidth, whole.y, "welcome, please choose where you want to go");

    ImGui::SameLine(0.0f, 0.0f);

    ImGui::BeginChild("welcomeright", ImVec2(0.0f, 0.0f), false);
    centreBox(430.0f, 470.0f);

    ImGui::BeginGroup();
    ImGui::PushItemWidth(430.0f);

    pushTextSize(TEXT_BIG);
    ImGui::TextUnformatted("good day");
    popTextSize();
    dimText("this one program has both sides of the bank inside it");

    spacerY(24.0f);

    // the big choice buttons, one for staff and one for a customer
    ImGui::PushStyleColor(ImGuiCol_Button, hexColour(COL_ACCENT, 1.0f));
    if (bigButton("bank administration", 430.0f, 76.0f)) goToPage(app, PAGE_ADMIN_LOGIN);
    ImGui::PopStyleColor();
    dimText("open accounts, run the counter, approve loans and see reports");

    spacerY(16.0f);

    if (ghostButton("atm customer machine", 430.0f, 76.0f)) goToPage(app, PAGE_ATM_LOGIN);
    dimText("withdraw, deposit, transfer, mini statement and change pin");

    spacerY(26.0f);
    ImGui::Separator();
    spacerY(10.0f);

    // we show the demo logins so the marker can try the app straight away
    sectionLabel("demo logins for testing");
    dimText("staff manager    admin / admin123");
    dimText("staff teller     teller / teller123");
    dimText("customer card    1000001001 with pin 2468");

    ImGui::PopItemWidth();
    ImGui::EndGroup();
    ImGui::EndChild();
}

void drawAdminLoginPage(AppState& app) {
    ImVec2 whole = ImGui::GetContentRegionAvail();

    float leftWidth = whole.x * 0.44f;
    drawBrandSide(leftWidth, whole.y, "bank administration console");

    ImGui::SameLine(0.0f, 0.0f);

    ImGui::BeginChild("adminloginright", ImVec2(0.0f, 0.0f), false);
    centreBox(400.0f, 420.0f);

    ImGui::BeginGroup();
    ImGui::PushItemWidth(400.0f);

    pushTextSize(TEXT_BIG);
    ImGui::TextUnformatted("staff sign in");
    popTextSize();
    dimText("please use the username your manager gave you");

    spacerY(18.0f);

    labelledInput("username", "", app.adminUser, 64);
    spacerY(8.0f);
    labelledPassword("password", "the letters stay hidden while you type", app.adminPass, 64);

    spacerY(18.0f);

    // pressing enter should work the same as clicking the button
    bool pressedEnter = ImGui::IsKeyPressed(ImGuiKey_Enter);

    if (bigButton("sign in", 400.0f, 46.0f) || pressedEnter) {
        Result r = adminLogin(app.bank, app.adminUser, app.adminPass);
        sayResult(app, r);

        if (r.ok) {
            clearText(app.adminPass, 64);
            goToPage(app, PAGE_ADMIN_DASHBOARD);

            // the staff member is told about locked out customers the moment
            // they sign in, they should not have to go looking for them
            int waiting = newRequestCount(app.bank);
            if (waiting == 1) {
                sayMessage(app, "1 customer is locked out and waiting for help", false);
            } else if (waiting > 1) {
                sayMessage(app, std::to_string(waiting) +
                                    " customers are locked out and waiting for help", false);
            }
        }
    }

    spacerY(8.0f);
    if (ghostButton("back to the welcome screen", 400.0f, 40.0f)) goToPage(app, PAGE_WELCOME);

    ImGui::PopItemWidth();
    ImGui::EndGroup();
    ImGui::EndChild();
}

void drawAtmLoginPage(AppState& app) {
    ImVec2 whole = ImGui::GetContentRegionAvail();

    float leftWidth = whole.x * 0.44f;
    drawBrandSide(leftWidth, whole.y, "atm customer machine");

    ImGui::SameLine(0.0f, 0.0f);

    ImGui::BeginChild("atmloginright", ImVec2(0.0f, 0.0f), false);
    centreBox(400.0f, 520.0f);

    ImGui::BeginGroup();
    ImGui::PushItemWidth(400.0f);

    pushTextSize(TEXT_BIG);
    ImGui::TextUnformatted("insert your card");
    popTextSize();
    dimText("type your account number and your 4 digit pin");

    spacerY(18.0f);

    labelledInput("account number", "", app.atmAccount, 24);
    spacerY(8.0f);
    labelledPassword("pin", "3 wrong pins will lock the card", app.atmPin, 8);

    spacerY(12.0f);

    // a small number pad, it makes the app feel like a real cash machine
    sectionLabel("number pad");
    const char* keys[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "clear", "0", "back"};

    for (int i = 0; i < 12; i++) {
        if (i % 3 != 0) ImGui::SameLine();

        if (keypadButton(keys[i], 74.0f)) {
            std::string pressed = keys[i];
            std::string typed = app.atmPin;

            if (pressed == "clear") {
                typed = "";
            } else if (pressed == "back") {
                if (typed.size() > 0) typed = typed.substr(0, typed.size() - 1);
            } else if (typed.size() < 4) {
                typed = typed + pressed;
            }
            copyText(app.atmPin, 8, typed);
        }
    }

    spacerY(16.0f);

    bool pressedEnter = ImGui::IsKeyPressed(ImGuiKey_Enter);

    if (bigButton("enter", 400.0f, 46.0f) || pressedEnter) {
        Result r = atmLogin(app.bank, app.atmAccount, app.atmPin);
        sayResult(app, r);

        clearText(app.atmPin, 8);
        if (r.ok) {
            goToPage(app, PAGE_ATM_MENU);
        } else {
            // the sign in failed, so the help form is filled in with the number
            // they already typed in case the card turns out to be locked
            copyText(app.helpAccount, 24, trim(app.atmAccount));
        }
    }

    spacerY(8.0f);

    // the way out for a customer whose card has been blocked, without this the
    // three wrong pin rule leaves them with nothing they can do
    ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_WARN, 1.0f));
    if (ghostButton("my card is locked, contact the bank", 400.0f, 40.0f)) {
        goToPage(app, PAGE_ATM_HELP);
    }
    ImGui::PopStyleColor();

    spacerY(8.0f);
    if (ghostButton("back to the welcome screen", 400.0f, 40.0f)) goToPage(app, PAGE_WELCOME);

    ImGui::PopItemWidth();
    ImGui::EndGroup();
    ImGui::EndChild();
}

void drawAtmHelpPage(AppState& app) {
    ImVec2 whole = ImGui::GetContentRegionAvail();

    float leftWidth = whole.x * 0.44f;
    drawBrandSide(leftWidth, whole.y, "locked card help desk");

    ImGui::SameLine(0.0f, 0.0f);

    ImGui::BeginChild("atmhelpright", ImVec2(0.0f, 0.0f), false);
    centreBox(430.0f, 620.0f);

    ImGui::BeginGroup();
    ImGui::PushItemWidth(430.0f);

    pushTextSize(TEXT_BIG);
    ImGui::TextUnformatted("tell the bank your card is locked");
    popTextSize();
    dimText("the staff cannot unlock a card until they know about it, so this");
    dimText("message goes straight onto their screen");

    spacerY(16.0f);

    labelledInput("account number", "the number printed on your card", app.helpAccount, 24);
    labelledInput("cnic number", "13 digits, this proves the account is yours",
                  app.helpCnic, 20);
    labelledInput("phone number", "the number the bank should call you on",
                  app.helpPhone, 20);

    sectionLabel("what happened");
    ImGui::InputTextMultiline("##helpreason", app.helpReason, 200, ImVec2(430.0f, 80.0f));
    dimText("for example, i forgot my pin and the machine blocked my card");

    // a small live note about the account they typed, so the customer knows
    // whether they are even on the right screen
    int found = findAccountIndex(app.bank, trim(app.helpAccount));
    if (found >= 0) {
        Account a = app.bank.accounts[found];
        bool locked = (a.status == "Frozen") || (a.wrongPinCount > 0);

        spacerY(8.0f);
        if (accountHasNewRequest(app.bank, a.accountNo)) {
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_WARN, 1.0f));
            ImGui::TextUnformatted("the bank already has a request for this account");
            ImGui::PopStyleColor();
        } else if (locked) {
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_WARN, 1.0f));
            ImGui::TextUnformatted("this card is locked, please send the message below");
            ImGui::PopStyleColor();
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_GOOD, 1.0f));
            ImGui::TextUnformatted("this card is not locked, you can go back and sign in");
            ImGui::PopStyleColor();
        }
    }

    spacerY(14.0f);

    if (bigButton("send this to the bank", 430.0f, 46.0f)) {
        Result r = submitUnlockRequest(app.bank, app.helpAccount, app.helpCnic,
                                       app.helpPhone, app.helpReason);
        sayResult(app, r);

        if (r.ok) {
            clearText(app.helpCnic, 20);
            clearText(app.helpPhone, 20);
            clearText(app.helpReason, 200);
            goToPage(app, PAGE_ATM_LOGIN);
        }
    }

    spacerY(8.0f);
    if (ghostButton("back to the card screen", 430.0f, 40.0f)) goToPage(app, PAGE_ATM_LOGIN);

    spacerY(16.0f);
    ImGui::Separator();
    spacerY(8.0f);
    sectionLabel("what happens after you send it");
    dimText("1. the message is saved in requests.txt straight away");
    dimText("2. the staff side shows an amber count on the unlock requests page");
    dimText("3. a staff member checks your cnic, unlocks the card and calls you");

    ImGui::PopItemWidth();
    ImGui::EndGroup();
    ImGui::EndChild();
}
