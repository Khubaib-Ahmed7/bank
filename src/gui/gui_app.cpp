// gui_app.cpp
//
// what this file does:
// this file is the frame that holds the whole window together. it clears the
// form fields at the start, decides which page to show, draws the side menu and
// the top bar, and paints the toast messages on top of everything.
//
// drawApp is called once for every frame the window draws, which is about sixty
// times a second, so all it does is decide what to show right now.
//
// functions in this file:
//   clearText       fills a character array with zeros
//   copyText        copies a normal string into a character array without overflow
//   startApp        gives every field a safe first value and loads the bank data
//   sayMessage      pushes a new toast message onto the list
//   sayResult       turns a Result into a green or a red toast
//   drawToasts      draws the toasts, fades them out and removes the old ones
//   goToPage        changes the page and clears the fields we do not need
//   drawSideMenu    draws the dark menu strip on the left of the admin area
//   drawApp         draws one whole frame and picks the right page

#include "gui/gui_app.h"

#include <cstring>

#include "bank/admin_ops.h"
#include "bank/atm_ops.h"
#include "gui/gui_theme.h"
#include "gui/gui_widgets.h"
#include "core/helpers.h"
#include "imgui.h"
#include "bank/loan_ops.h"
#include "bank/reports.h"
#include "bank/support_ops.h"
#include "storage/storage.h"

void clearText(char* buffer, int size) {
    for (int i = 0; i < size; i++) buffer[i] = 0;
}

void copyText(char* buffer, int size, std::string text) {
    clearText(buffer, size);

    // we copy one character less than the size so the last slot stays a zero,
    // which is what marks the end of the text in c
    int howMany = (int)text.size();
    if (howMany > size - 1) howMany = size - 1;
    for (int i = 0; i < howMany; i++) buffer[i] = text[i];
}

void startApp(AppState& app) {
    app.bank.folder = "data";
    app.bank.nextAccountNumber = 1001;
    app.bank.nextTransactionNumber = 1;
    app.bank.nextLoanNumber = 1;
    app.bank.nextAuditNumber = 1;
    app.bank.nextRequestNumber = 1;
    app.bank.loggedInAdmin = "";
    app.bank.loggedInAccount = "";
    app.bank.otpCode = "";
    app.bank.otpToAccount = "";
    app.bank.otpNote = "";
    app.bank.otpAmount = 0;
    app.bank.otpIssuedAt = 0;
    app.bank.otpWrongTries = 0;
    app.bank.lastReceiptPath = "";
    for (int i = 0; i < NOTE_KINDS; i++) app.bank.cash.counts[i] = 0;

    app.page = PAGE_WELCOME;

    clearText(app.adminUser, 64);
    clearText(app.adminPass, 64);
    clearText(app.atmAccount, 24);
    clearText(app.atmPin, 8);

    clearText(app.helpAccount, 24);
    clearText(app.helpCnic, 20);
    clearText(app.helpPhone, 20);
    clearText(app.helpReason, 200);
    app.pickedRequest = "";
    clearText(app.requestReply, 120);
    app.requestOnlyNew = true;

    clearText(app.newName, 64);
    clearText(app.newCnic, 20);
    clearText(app.newPhone, 20);
    clearText(app.newEmail, 64);
    clearText(app.newAddress, 96);
    copyText(app.newAge, 8, "18");
    clearText(app.newDeposit, 24);
    clearText(app.newPin, 8);
    clearText(app.newPin2, 8);
    app.newType = 0;

    clearText(app.searchText, 64);
    app.filterActive = false;
    app.filterFrozen = false;
    app.filterClosed = false;
    app.filterSavings = false;
    app.filterCurrent = false;
    app.pickedAccount = "";
    clearText(app.editPhone, 20);
    clearText(app.editEmail, 64);
    clearText(app.editAddress, 96);
    clearText(app.resetPinBox, 8);

    clearText(app.counterAccount, 24);
    clearText(app.counterAmount, 24);

    clearText(app.txSearch, 64);
    app.txTypeFilter = 0;

    clearText(app.staffUser, 64);
    clearText(app.staffName, 64);
    clearText(app.staffPass, 64);
    app.staffRole = 1;

    app.refillNoteChoice = 0;
    copyText(app.refillCount, 8, "50");

    clearText(app.auditSearch, 64);

    app.pickedLoan = "";
    clearText(app.rejectReason, 80);

    clearText(app.withdrawAmount, 24);
    clearText(app.depositAmount, 24);
    clearText(app.transferTo, 24);
    clearText(app.transferAmount, 24);
    clearText(app.transferNote, 64);
    clearText(app.transferOtp, 12);
    app.waitingForOtp = false;

    clearText(app.oldPinBox, 8);
    clearText(app.newPinBox, 8);
    clearText(app.newPinBox2, 8);

    clearText(app.loanAmount, 24);
    clearText(app.loanPurpose, 96);
    app.loanMonthsChoice = 1;
    clearText(app.loanRepayAmount, 24);

    clearText(app.historySearch, 64);
    app.historyCredits = false;
    app.historyDebits = false;

    // now that every field is safe we can read the data files
    loadBank(app.bank);
}

void sayMessage(AppState& app, std::string text, bool ok) {
    Toast t;
    t.text = text;
    t.ok = ok;
    t.secondsLeft = 4.0f;
    app.toasts.push_back(t);

    // we never keep more than four messages on the screen at once
    while ((int)app.toasts.size() > 4) app.toasts.erase(app.toasts.begin());
}

void sayResult(AppState& app, Result r) {
    if (r.message == "") return;
    sayMessage(app, r.message, r.ok);
}

void drawToasts(AppState& app) {
    ImGuiIO& io = ImGui::GetIO();
    float screenWidth = io.DisplaySize.x;
    float screenHeight = io.DisplaySize.y;

    float boxWidth = 380.0f;
    float boxHeight = 56.0f;
    float gap = 12.0f;

    ImDrawList* paint = ImGui::GetForegroundDrawList();

    for (int i = 0; i < (int)app.toasts.size(); i++) {
        app.toasts[i].secondsLeft = app.toasts[i].secondsLeft - io.DeltaTime;

        // the last second is used to fade the box away smoothly
        float alpha = 1.0f;
        if (app.toasts[i].secondsLeft < 1.0f) alpha = app.toasts[i].secondsLeft;
        if (alpha < 0.0f) alpha = 0.0f;

        int fromBottom = (int)app.toasts.size() - 1 - i;
        float top = screenHeight - 30.0f - (boxHeight + gap) * (fromBottom + 1);
        float left = screenWidth - boxWidth - 30.0f;

        unsigned int stripe = COL_GOOD;
        if (!app.toasts[i].ok) stripe = COL_BAD;

        paint->AddRectFilled(ImVec2(left, top), ImVec2(left + boxWidth, top + boxHeight),
                             hexColour32(COL_PANEL_SOFT, alpha), 10.0f);
        paint->AddRect(ImVec2(left, top), ImVec2(left + boxWidth, top + boxHeight),
                       hexColour32(stripe, alpha * 0.6f), 10.0f);
        paint->AddRectFilled(ImVec2(left, top + 10.0f), ImVec2(left + 4.0f, top + boxHeight - 10.0f),
                             hexColour32(stripe, alpha), 2.0f);

        paint->AddText(ImGui::GetFont(), TEXT_SMALL, ImVec2(left + 18.0f, top + 18.0f),
                       hexColour32(COL_TEXT, alpha), app.toasts[i].text.c_str(),
                       0, boxWidth - 36.0f);
    }

    // any message whose time is up is taken off the list
    for (int i = (int)app.toasts.size() - 1; i >= 0; i--) {
        if (app.toasts[i].secondsLeft <= 0.0f) app.toasts.erase(app.toasts.begin() + i);
    }
}

void goToPage(AppState& app, int page) {
    app.page = page;

    // moving to another page should not carry old typing with it
    clearText(app.counterAmount, 24);
    clearText(app.withdrawAmount, 24);
    clearText(app.depositAmount, 24);
    clearText(app.resetPinBox, 8);
}

// the dark strip on the left with one button for every admin page
static void drawSideMenu(AppState& app) {
    // imgui gives a child window no padding unless we ask for it, and without
    // padding our menu text would sit right against the left edge
    ImGui::PushStyleColor(ImGuiCol_ChildBg, hexColour(COL_PANEL, 1.0f));
    ImGui::BeginChild("sidemenu", ImVec2(228.0f, 0.0f),
                      ImGuiChildFlags_AlwaysUseWindowPadding);

    spacerY(6.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_ACCENT, 1.0f));
    ImGui::TextUnformatted("NOVA BANK");
    ImGui::PopStyleColor();
    popTextSize();
    dimText("administration console");

    spacerY(10.0f);
    ImGui::Separator();
    spacerY(6.0f);

    // the page list, we keep the label and the page number side by side
    const char* labels[11] = {"dashboard", "accounts", "open account", "counter desk",
                              "transactions", "loans", "unlock requests", "atm cash tray",
                              "staff", "audit log", "reports"};
    int pages[11] = {PAGE_ADMIN_DASHBOARD, PAGE_ADMIN_ACCOUNTS, PAGE_ADMIN_OPEN,
                     PAGE_ADMIN_COUNTER, PAGE_ADMIN_TRANSACTIONS, PAGE_ADMIN_LOANS,
                     PAGE_ADMIN_REQUESTS, PAGE_ADMIN_ATM, PAGE_ADMIN_STAFF,
                     PAGE_ADMIN_AUDIT, PAGE_ADMIN_REPORTS};

    for (int i = 0; i < 11; i++) {
        bool isCurrent = (app.page == pages[i]);

        // a locked out customer is waiting for an answer, so that button is
        // painted amber until a staff member has dealt with every request
        bool ringing = (pages[i] == PAGE_ADMIN_REQUESTS && newRequestCount(app.bank) > 0);

        if (isCurrent) {
            ImGui::PushStyleColor(ImGuiCol_Button, hexColour(COL_ACCENT, 0.9f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hexColour(COL_ACCENT, 1.0f));
        } else if (ringing) {
            ImGui::PushStyleColor(ImGuiCol_Button, hexColour(COL_WARN, 0.85f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hexColour(COL_WARN, 1.0f));
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, hexColour(COL_PANEL, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hexColour(COL_PANEL_SOFT, 1.0f));
        }
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, hexColour(COL_ACCENT_DARK, 1.0f));

        std::string text = "  " + std::string(labels[i]);

        // a small number badge on the loans button when applications are waiting
        if (pages[i] == PAGE_ADMIN_LOANS) {
            int waiting = pendingLoanCount(app.bank);
            if (waiting > 0) text = text + "  (" + std::to_string(waiting) + ")";
        }

        // the same badge on the unlock requests button
        if (pages[i] == PAGE_ADMIN_REQUESTS) {
            int waiting = newRequestCount(app.bank);
            if (waiting > 0) text = text + "  (" + std::to_string(waiting) + ")";
        }

        if (ImGui::Button(text.c_str(), ImVec2(-1.0f, 40.0f))) goToPage(app, pages[i]);

        ImGui::PopStyleColor(3);
    }

    // the sign out button sits at the very bottom of the menu
    float leftOver = ImGui::GetContentRegionAvail().y - 54.0f;
    if (leftOver > 0.0f) spacerY(leftOver);

    if (dangerButton("sign out", -1.0f, 40.0f)) {
        adminLogout(app.bank);
        goToPage(app, PAGE_WELCOME);
        sayMessage(app, "you have been signed out", true);
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void drawApp(AppState& app) {
    ImGuiIO& io = ImGui::GetIO();

    // one full screen window that holds everything, so the app looks like a real
    // program and not like a floating imgui panel
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(io.DisplaySize);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                             ImGuiWindowFlags_NoBringToFrontOnFocus |
                             ImGuiWindowFlags_NoScrollbar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("novabank", 0, flags);
    ImGui::PopStyleVar();

    if (app.page == PAGE_WELCOME) {
        drawWelcomePage(app);
    } else if (app.page == PAGE_ADMIN_LOGIN) {
        drawAdminLoginPage(app);
    } else if (app.page == PAGE_ATM_LOGIN) {
        drawAtmLoginPage(app);
    } else if (app.page == PAGE_ATM_HELP) {
        drawAtmHelpPage(app);
    } else if (app.page >= PAGE_ADMIN_DASHBOARD && app.page <= PAGE_ADMIN_REQUESTS) {
        // if the session was lost we go back to the sign in screen
        if (currentAdminIndex(app.bank) < 0) {
            app.page = PAGE_ADMIN_LOGIN;
        } else {
            drawSideMenu(app);
            ImGui::SameLine(0.0f, 0.0f);

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(26.0f, 22.0f));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, hexColour(COL_BG, 1.0f));
            ImGui::BeginChild("adminarea", ImVec2(0.0f, 0.0f),
                              ImGuiChildFlags_AlwaysUseWindowPadding);
            drawAdminArea(app);
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();
        }
    } else {
        if (currentAccountIndex(app.bank) < 0) {
            app.page = PAGE_ATM_LOGIN;
        } else {
            drawAtmArea(app);
        }
    }

    ImGui::End();

    drawToasts(app);
}
