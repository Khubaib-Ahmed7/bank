// gui_atm.cpp
//
// what this file does:
// this file draws the atm customer side. it is made to look like a real cash
// machine, with a wide dark screen, big touch style buttons and one job on each
// page, so a customer never has to read a lot of text.
//
// like the admin file, none of this code changes the bank by itself, it calls
// the functions in atm_ops and loan_ops and shows the message they return.
//
// functions in this file:
//   drawAtmHeader     the top strip with the bank name, the customer and the time
//   drawMenuTile      one big square button of the main atm menu
//   drawAtmMenu       the main menu with all the customer choices
//   drawBalance       the balance screen with the limits and the last activity
//   drawWithdraw      the withdrawal screen with the quick amounts and the rules
//   drawDeposit       the deposit screen
//   drawTransfer      the transfer screen with the one time password step
//   drawStatement     the customer history with a search and a print button
//   drawChangePin     the change pin screen
//   drawLoanScreen    apply for a loan and pay an instalment back
//   drawReceipt       shows the slip that was written after the last action
//   drawAtmArea       picks which of the screens above to draw right now

#include <string>
#include <vector>

#include "bank/atm_ops.h"
#include "gui/gui_app.h"
#include "gui/gui_theme.h"
#include "gui/gui_widgets.h"
#include "core/helpers.h"
#include "imgui.h"
#include "bank/loan_ops.h"
#include "bank/receipt.h"
#include "core/rules.h"
#include "storage/storage.h"

// the dark strip along the top of every atm screen
static void drawAtmHeader(AppState& app, std::string title) {
    int index = currentAccountIndex(app.bank);
    if (index < 0) return;

    Account a = app.bank.accounts[index];

    float width = ImGui::GetContentRegionAvail().x;
    ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* paint = ImGui::GetWindowDrawList();

    float height = 88.0f;
    paint->AddRectFilledMultiColor(start, ImVec2(start.x + width, start.y + height),
                                   hexColour32(COL_ACCENT, 1.0f), hexColour32(0x7B5BFA, 1.0f),
                                   hexColour32(0x2A1B5E, 1.0f), hexColour32(0x2A1B5E, 1.0f));

    paint->AddText(ImGui::GetFont(), 24.0f, ImVec2(start.x + 26.0f, start.y + 18.0f),
                   hexColour32(0xFFFFFF, 1.0f), ("NOVA BANK ATM, " + title).c_str());
    paint->AddText(ImGui::GetFont(), TEXT_SMALL, ImVec2(start.x + 26.0f, start.y + 50.0f),
                   hexColour32(0xFFFFFF, 0.8f),
                   (a.name + "  |  card " + hideMiddle(a.accountNo, 4, 4) + "  |  " +
                    prettyStamp(nowStamp())).c_str());

    ImGui::Dummy(ImVec2(width, height + 8.0f));
}

// how tall every tile of the main menu is
static const float TILE_HEIGHT = 128.0f;

// one big touch style button of the main menu
static bool drawMenuTile(std::string title, std::string hint, unsigned int colour, float width) {
    ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* paint = ImGui::GetWindowDrawList();

    std::string id = "##tile" + title;
    bool clicked = ImGui::InvisibleButton(id.c_str(), ImVec2(width, TILE_HEIGHT));
    bool hovered = ImGui::IsItemHovered();

    ImVec2 corner = ImVec2(start.x + width, start.y + TILE_HEIGHT);

    // the tile lifts up a little when the mouse is over it
    paint->AddRectFilled(start, corner,
                         hexColour32(hovered ? COL_PANEL_SOFT : COL_PANEL, 1.0f), 14.0f);
    paint->AddRect(start, corner, hexColour32(hovered ? colour : COL_LINE, 1.0f), 14.0f, 0, 2.0f);

    // a coloured dot in the corner gives each tile its own identity
    paint->AddCircleFilled(ImVec2(start.x + width - 30.0f, start.y + 30.0f), 14.0f,
                           hexColour32(colour, hovered ? 0.9f : 0.45f));

    paint->AddText(ImGui::GetFont(), 21.0f, ImVec2(start.x + 22.0f, start.y + 38.0f),
                   hexColour32(COL_TEXT, 1.0f), title.c_str());
    paint->AddText(ImGui::GetFont(), TEXT_SMALL, ImVec2(start.x + 22.0f, start.y + 74.0f),
                   hexColour32(COL_TEXT_DIM, 1.0f), hint.c_str(), 0, width - 44.0f);

    return clicked;
}

static void drawAtmMenu(AppState& app) {
    int index = currentAccountIndex(app.bank);
    Account a = app.bank.accounts[index];

    drawAtmHeader(app, "main menu");

    float full = ImGui::GetContentRegionAvail().x;
    float tileWidth = (full - 20.0f) / 3.0f;

    // the balance is shown right at the top because that is what most people
    // come to the machine for
    drawCardPanel("atmbalance", 0.0f, 162.0f);
    sectionLabel("available balance");
    pushTextSize(40.0f);
    ImGui::TextUnformatted(formatMoney(a.balance).c_str());
    popTextSize();

    dimText("you can take out " + formatMoney(spendableBalance(app.bank, index)) +
            " right now  |  " + formatMoney(remainingDailyLimit(app.bank, index)) +
            " left of your daily limit today");
    endCardPanel();

    spacerY(2.0f);

    if (drawMenuTile("withdraw cash", "take notes out of the machine", COL_ACCENT, tileWidth)) {
        goToPage(app, PAGE_ATM_WITHDRAW);
    }
    ImGui::SameLine();
    if (drawMenuTile("deposit cash", "put notes into the machine", COL_GOOD, tileWidth)) {
        goToPage(app, PAGE_ATM_DEPOSIT);
    }
    ImGui::SameLine();
    if (drawMenuTile("transfer money", "send money to another account", COL_ACCENT, tileWidth)) {
        goToPage(app, PAGE_ATM_TRANSFER);
    }

    if (drawMenuTile("balance and limits", "see your balance and today limits", COL_ACCENT,
                     tileWidth)) {
        goToPage(app, PAGE_ATM_BALANCE);
    }
    ImGui::SameLine();
    if (drawMenuTile("mini statement", "your last transactions and a printed slip", COL_ACCENT,
                     tileWidth)) {
        goToPage(app, PAGE_ATM_STATEMENT);
    }
    ImGui::SameLine();
    if (drawMenuTile("change pin", "pick a new 4 digit pin", COL_WARN, tileWidth)) {
        goToPage(app, PAGE_ATM_PIN);
    }

    if (drawMenuTile("loans", "apply for a loan or pay an instalment", COL_GOOD, tileWidth)) {
        goToPage(app, PAGE_ATM_LOAN);
    }
    ImGui::SameLine();
    if (drawMenuTile("last receipt", "see the slip from your last action", COL_ACCENT, tileWidth)) {
        goToPage(app, PAGE_ATM_RECEIPT);
    }
    ImGui::SameLine();
    if (drawMenuTile("take my card", "end the session and sign out", COL_BAD, tileWidth)) {
        atmLogout(app.bank);
        goToPage(app, PAGE_WELCOME);
        sayMessage(app, "thank you, please take your card", true);
    }
}

// the back button that every inside screen shows
static void backToMenu(AppState& app) {
    if (ghostButton("back to the main menu", 260.0f, 42.0f)) goToPage(app, PAGE_ATM_MENU);
}

static void drawBalance(AppState& app) {
    int index = currentAccountIndex(app.bank);
    Account a = app.bank.accounts[index];

    drawAtmHeader(app, "balance enquiry");

    float full = ImGui::GetContentRegionAvail().x;
    float cardWidth = (full - 30.0f) / 4.0f;

    statCard("your balance", formatMoney(a.balance), lower(a.type) + " account",
             COL_ACCENT, cardWidth);
    ImGui::SameLine();
    statCard("free to spend", formatMoney(spendableBalance(app.bank, index)),
             "after the minimum balance", COL_GOOD, cardWidth);
    ImGui::SameLine();
    statCard("left today", formatMoney(remainingDailyLimit(app.bank, index)),
             "your daily limit is " + shortMoney(dailyLimit(a.type)), COL_WARN, cardWidth);
    ImGui::SameLine();
    statCard("taken out today", formatMoney(a.withdrawnToday), "resets at midnight",
             COL_BAD, cardWidth);

    spacerY(6.0f);

    drawCardPanel("balancedetail", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("your account");
    popTextSize();
    spacerY(6.0f);

    dimText("account number      " + a.accountNo);
    dimText("account type        " + a.type);
    dimText("status              " + a.status);
    dimText("opened on           " + prettyStamp(a.openedOn));
    dimText("minimum balance     " + formatMoney(minimumBalance(a.type)));
    dimText("phone               " + a.phone);
    dimText("cnic                " + hideMiddle(a.cnic, 5, 2));

    spacerY(10.0f);
    ImGui::Separator();
    spacerY(6.0f);

    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("your last 5 transactions");
    popTextSize();
    spacerY(6.0f);

    std::vector<Transaction> rows = miniStatement(app.bank, a.accountNo, 5);
    if (rows.size() == 0) {
        emptyState("you have no transactions yet");
    } else {
        for (int i = 0; i < (int)rows.size(); i++) {
            ImGui::TextUnformatted(typeInWords(rows[i].type).c_str());
            ImGui::SameLine(220.0f);
            moneyText(rows[i].amount, isCreditType(rows[i].type));
            ImGui::SameLine(400.0f);
            dimText(prettyStamp(rows[i].stamp));
        }
    }

    spacerY(12.0f);
    backToMenu(app);
    endCardPanel();
}

static void drawWithdraw(AppState& app) {
    int index = currentAccountIndex(app.bank);

    drawAtmHeader(app, "cash withdrawal");

    float full = ImGui::GetContentRegionAvail().x;
    float leftWidth = full * 0.55f;

    drawCardPanel("withdrawform", leftWidth, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("how much would you like");
    popTextSize();
    dimText("the machine gives notes of 5000, 1000, 500 and 100");
    spacerY(10.0f);

    // the fixed amount buttons that every real atm has
    int quick[6] = {2000, 5000, 10000, 15000, 20000, 25000};
    float buttonWidth = (ImGui::GetContentRegionAvail().x - 20.0f) / 3.0f;

    for (int i = 0; i < 6; i++) {
        if (i % 3 != 0) ImGui::SameLine();
        ImGui::PushID(i);

        bool machineCan = canAtmPay(app.bank, quick[i]);
        if (!machineCan) ImGui::BeginDisabled();

        if (ghostButton(formatMoney(quick[i]), buttonWidth, 56.0f)) {
            copyText(app.withdrawAmount, 24, std::to_string(quick[i]));
        }

        if (!machineCan) ImGui::EndDisabled();
        ImGui::PopID();
    }

    spacerY(10.0f);
    labelledInput("or type your own amount", "in multiples of 100", app.withdrawAmount, 24);

    // before the customer presses the button we already show which notes would
    // come out, this makes the machine feel real
    double wanted = 0;
    if (readMoney(app.withdrawAmount, wanted) && wanted > 0) {
        std::vector<NotePlan> plan = planNotes(app.bank, wanted);

        if (canAtmPay(app.bank, wanted)) {
            sectionLabel("the machine would give you");
            for (int i = 0; i < (int)plan.size(); i++) {
                ImGui::Text("%d x Rs. %d", plan[i].count, plan[i].noteValue);
                ImGui::SameLine(160.0f);
                dimText(formatMoney((double)plan[i].noteValue * plan[i].count));
            }
        } else {
            spacerY(6.0f);
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_WARN, 1.0f));
            ImGui::TextUnformatted("the machine cannot make this exact amount");
            ImGui::PopStyleColor();
        }
    }

    spacerY(12.0f);
    if (bigButton("take the cash", -1.0f, 50.0f)) {
        Result r = atmWithdraw(app.bank, app.withdrawAmount);
        sayResult(app, r);

        if (r.ok) {
            clearText(app.withdrawAmount, 24);
            goToPage(app, PAGE_ATM_RECEIPT);
        }
    }

    spacerY(6.0f);
    backToMenu(app);
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("withdrawrules", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("your limits right now");
    popTextSize();
    spacerY(8.0f);

    Account a = app.bank.accounts[index];

    sectionLabel("free to spend");
    ImGui::TextUnformatted(formatMoney(spendableBalance(app.bank, index)).c_str());
    dimText("because " + formatMoney(minimumBalance(a.type)) + " must stay in the account");

    sectionLabel("left of your daily limit");
    ImGui::TextUnformatted(formatMoney(remainingDailyLimit(app.bank, index)).c_str());
    progressBar((a.withdrawnToday / dailyLimit(a.type)) * 100.0,
                ImGui::GetContentRegionAvail().x, COL_WARN);
    dimText("you have taken " + formatMoney(a.withdrawnToday) + " out today");

    spacerY(10.0f);
    ImGui::Separator();
    sectionLabel("cash inside this machine");
    ImGui::TextUnformatted(formatMoney(totalCashInAtm(app.bank)).c_str());

    for (int i = 0; i < NOTE_KINDS; i++) {
        dimText("Rs. " + std::to_string(NOTE_VALUES[i]) + " notes    " +
                std::to_string(app.bank.cash.counts[i]));
    }

    spacerY(10.0f);
    ImGui::Separator();
    sectionLabel("the five checks we run");
    dimText("1. your account must be active");
    dimText("2. the amount must be a multiple of 100");
    dimText("3. the minimum balance must stay in the account");
    dimText("4. your daily limit must not be crossed");
    dimText("5. the machine must really hold those notes");
    endCardPanel();
}

static void drawDeposit(AppState& app) {
    drawAtmHeader(app, "cash deposit");

    float full = ImGui::GetContentRegionAvail().x;
    float leftWidth = full * 0.55f;

    drawCardPanel("depositform", leftWidth, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("put your notes in the tray");
    popTextSize();
    dimText("the machine only takes notes, so the amount must be a multiple of 100");
    spacerY(10.0f);

    int quick[6] = {1000, 2000, 5000, 10000, 20000, 50000};
    float buttonWidth = (ImGui::GetContentRegionAvail().x - 20.0f) / 3.0f;

    for (int i = 0; i < 6; i++) {
        if (i % 3 != 0) ImGui::SameLine();
        ImGui::PushID(i);
        if (ghostButton(formatMoney(quick[i]), buttonWidth, 56.0f)) {
            copyText(app.depositAmount, 24, std::to_string(quick[i]));
        }
        ImGui::PopID();
    }

    spacerY(10.0f);
    labelledInput("or type your own amount", "in multiples of 100", app.depositAmount, 24);

    spacerY(12.0f);
    if (bigButton("deposit this cash", -1.0f, 50.0f)) {
        Result r = atmDeposit(app.bank, app.depositAmount);
        sayResult(app, r);

        if (r.ok) {
            clearText(app.depositAmount, 24);
            goToPage(app, PAGE_ATM_RECEIPT);
        }
    }

    spacerY(6.0f);
    backToMenu(app);
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("deposithelp", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("how a deposit works here");
    popTextSize();
    spacerY(8.0f);

    dimText("the notes you put in do not disappear, our machine breaks the amount");
    dimText("into notes and adds them to its own cassettes, so the cash tray on the");
    dimText("admin side really grows after every deposit you make.");

    spacerY(10.0f);
    sectionLabel("cash inside this machine");
    ImGui::TextUnformatted(formatMoney(totalCashInAtm(app.bank)).c_str());

    spacerY(10.0f);
    sectionLabel("the rules");
    dimText("the amount must be more than zero");
    dimText("the amount must be a multiple of 100");
    dimText("one deposit cannot be more than " + formatMoney(500000));
    dimText("a frozen or closed account cannot deposit");
    endCardPanel();
}

static void drawTransfer(AppState& app) {
    drawAtmHeader(app, "transfer money");

    float full = ImGui::GetContentRegionAvail().x;
    float leftWidth = full * 0.55f;

    drawCardPanel("transferform", leftWidth, 0.0f);

    if (app.waitingForOtp && app.bank.otpCode != "") {
        // the second step, the customer types the code we made for them
        pushTextSize(TEXT_TITLE);
        ImGui::TextUnformatted("please confirm with your code");
        popTextSize();
        dimText("this transfer is above " + formatMoney(otpLimit()) + " so it needs a code");

        spacerY(10.0f);

        // in a real bank this code goes by sms. we are a class project so we
        // show it on the screen the way a demo banking app does.
        drawCardPanel("otpbox", 0.0f, 96.0f);
        sectionLabel("your one time code");
        pushTextSize(36.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_ACCENT, 1.0f));
        ImGui::TextUnformatted(app.bank.otpCode.c_str());
        ImGui::PopStyleColor();
        popTextSize();
        endCardPanel();

        int left = otpSecondsLeft(app.bank);
        progressBar((left / 120.0) * 100.0, ImGui::GetContentRegionAvail().x,
                    left > 30 ? COL_GOOD : COL_BAD);
        dimText(std::to_string(left) + " seconds left  |  " +
                std::to_string(otpTriesLeft(app.bank)) + " tries left");

        spacerY(8.0f);
        labelledInput("type the code", "6 digits", app.transferOtp, 12);

        spacerY(10.0f);
        if (bigButton("confirm the transfer", -1.0f, 50.0f)) {
            Result r = confirmTransfer(app.bank, app.transferOtp);
            sayResult(app, r);

            clearText(app.transferOtp, 12);
            if (r.ok || app.bank.otpCode == "") app.waitingForOtp = false;

            if (r.ok) {
                clearText(app.transferTo, 24);
                clearText(app.transferAmount, 24);
                clearText(app.transferNote, 64);
                goToPage(app, PAGE_ATM_RECEIPT);
            }
        }

        if (dangerButton("cancel this transfer", -1.0f, 40.0f)) {
            cancelTransfer(app.bank);
            app.waitingForOtp = false;
            clearText(app.transferOtp, 12);
            sayMessage(app, "the transfer was cancelled", true);
        }
    } else {
        // the first step, the customer says where and how much
        pushTextSize(TEXT_TITLE);
        ImGui::TextUnformatted("send money to another account");
        popTextSize();
        dimText("both accounts must be active and you cannot send to yourself");
        spacerY(10.0f);

        labelledInput("send to account number", "", app.transferTo, 24);

        // as soon as the number is complete we show whose account it is
        int toIndex = findAccountIndex(app.bank, trim(app.transferTo));
        if (toIndex >= 0) {
            Account to = app.bank.accounts[toIndex];
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_GOOD, 1.0f));
            ImGui::TextUnformatted(("this account belongs to " + to.name).c_str());
            ImGui::PopStyleColor();
            badge(lower(to.status), to.status == "Active" ? COL_GOOD : COL_WARN);
        } else if (trim(app.transferTo) != "") {
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_BAD, 1.0f));
            ImGui::TextUnformatted("no account has that number");
            ImGui::PopStyleColor();
        }

        labelledInput("amount", "", app.transferAmount, 24);
        labelledInput("note", "you may leave this empty", app.transferNote, 64);

        double amount = 0;
        if (readMoney(app.transferAmount, amount) && amount > otpLimit()) {
            spacerY(4.0f);
            ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_WARN, 1.0f));
            ImGui::TextUnformatted("this is a large transfer so we will ask for a code");
            ImGui::PopStyleColor();
        }

        spacerY(12.0f);
        if (bigButton("send the money", -1.0f, 50.0f)) {
            bool needsOtp = false;
            Result r = startTransfer(app.bank, app.transferTo, app.transferAmount,
                                     app.transferNote, needsOtp);
            sayResult(app, r);

            app.waitingForOtp = needsOtp;

            if (r.ok && !needsOtp) {
                clearText(app.transferTo, 24);
                clearText(app.transferAmount, 24);
                clearText(app.transferNote, 64);
                goToPage(app, PAGE_ATM_RECEIPT);
            }
        }

        spacerY(6.0f);
        backToMenu(app);
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("transferhelp", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("about transfers");
    popTextSize();
    spacerY(8.0f);

    int index = currentAccountIndex(app.bank);
    sectionLabel("you can send up to");
    ImGui::TextUnformatted(formatMoney(spendableBalance(app.bank, index)).c_str());

    spacerY(10.0f);
    sectionLabel("the rules we check");
    dimText("the receiving account must exist and be active");
    dimText("you cannot send money to your own account");
    dimText("the minimum balance must stay in your account");
    dimText("anything above " + formatMoney(otpLimit()) + " needs a one time code");
    dimText("the code lasts 2 minutes and allows 3 tries");

    spacerY(10.0f);
    ImGui::Separator();
    sectionLabel("what gets saved");
    dimText("a transfer writes two transaction rows, one that leaves your account");
    dimText("and one that arrives in theirs, so both statements make sense on");
    dimText("their own when the marker reads transactions.txt");

    spacerY(10.0f);
    sectionLabel("other accounts you can try");
    for (int i = 0; i < (int)app.bank.accounts.size() && i < 5; i++) {
        if (app.bank.accounts[i].accountNo == app.bank.loggedInAccount) continue;
        if (app.bank.accounts[i].status != "Active") continue;
        dimText(app.bank.accounts[i].accountNo + "   " + app.bank.accounts[i].name);
    }
    endCardPanel();
}

static void drawStatement(AppState& app) {
    int index = currentAccountIndex(app.bank);
    Account a = app.bank.accounts[index];

    drawAtmHeader(app, "mini statement");

    drawCardPanel("statementfilter", 0.0f, 92.0f);
    ImGui::SetNextItemWidth(340.0f);
    ImGui::InputTextWithHint("##histsearch", "search your history", app.historySearch, 64);
    ImGui::SameLine();
    ImGui::Checkbox("money in only", &app.historyCredits);
    ImGui::SameLine();
    ImGui::Checkbox("money out only", &app.historyDebits);
    ImGui::SameLine();

    if (ghostButton("print the slip", 160.0f, 32.0f)) {
        std::vector<Transaction> rows = miniStatement(app.bank, a.accountNo, 15);
        std::string path = writeStatementFile(app.bank.folder + "/receipts", a, rows);

        if (path == "") sayMessage(app, "the slip could not be written", false);
        else sayMessage(app, "slip saved to " + path, true);
    }

    ImGui::SameLine();
    if (ghostButton("back", 120.0f, 32.0f)) goToPage(app, PAGE_ATM_MENU);
    endCardPanel();

    drawCardPanel("statementtable", 0.0f, 0.0f);

    HistoryFilter filter;
    filter.text = app.historySearch;
    filter.onlyCredits = app.historyCredits;
    filter.onlyDebits = app.historyDebits;
    filter.fromDate = "";
    filter.toDate = "";

    std::vector<Transaction> rows = searchHistory(app.bank, a.accountNo, filter);
    dimText(std::to_string((int)rows.size()) + " transactions found");
    spacerY(4.0f);

    if (rows.size() == 0) {
        emptyState("no transaction matches this search");
    } else if (ImGui::BeginTable("history", 5,
                                 ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                 ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("id", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("when", ImGuiTableColumnFlags_WidthFixed, 190.0f);
        ImGui::TableSetupColumn("what");
        ImGui::TableSetupColumn("amount", ImGuiTableColumnFlags_WidthFixed, 170.0f);
        ImGui::TableSetupColumn("balance after", ImGuiTableColumnFlags_WidthFixed, 170.0f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        for (int i = 0; i < (int)rows.size(); i++) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            dimText(rows[i].id);
            ImGui::TableSetColumnIndex(1);
            dimText(prettyStamp(rows[i].stamp));
            ImGui::TableSetColumnIndex(2);
            ImGui::TextUnformatted(typeInWords(rows[i].type).c_str());
            if (rows[i].note != "") {
                ImGui::SameLine();
                dimText(rows[i].note);
            }
            ImGui::TableSetColumnIndex(3);
            moneyText(rows[i].amount, isCreditType(rows[i].type));
            ImGui::TableSetColumnIndex(4);
            ImGui::TextUnformatted(formatMoney(rows[i].balanceAfter).c_str());
        }
        ImGui::EndTable();
    }
    endCardPanel();
}

static void drawChangePin(AppState& app) {
    drawAtmHeader(app, "change your pin");

    float full = ImGui::GetContentRegionAvail().x;
    float leftWidth = full * 0.5f;

    drawCardPanel("pinform", leftWidth, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("pick a new pin");
    popTextSize();
    dimText("all three boxes hide what you type");
    spacerY(10.0f);

    labelledPassword("your current pin", "", app.oldPinBox, 8);
    labelledPassword("new pin", "4 digits", app.newPinBox, 8);
    labelledPassword("type the new pin again", "", app.newPinBox2, 8);

    spacerY(12.0f);
    if (bigButton("save my new pin", -1.0f, 50.0f)) {
        Result r = changeCustomerPin(app.bank, app.oldPinBox, app.newPinBox, app.newPinBox2);
        sayResult(app, r);

        clearText(app.oldPinBox, 8);
        clearText(app.newPinBox, 8);
        clearText(app.newPinBox2, 8);

        if (r.ok) goToPage(app, PAGE_ATM_MENU);
    }

    spacerY(6.0f);
    backToMenu(app);
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("pinhelp", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("how we keep your pin safe");
    popTextSize();
    spacerY(8.0f);

    dimText("your real pin is never written into any file. when you set a pin we");
    dimText("make a small random text called a salt, mix the salt and the pin");
    dimText("together thousands of times, and save only that mixed code.");
    spacerY(6.0f);
    dimText("when you type your pin again we mix it the same way and compare the");
    dimText("two codes. this means even a person who opens accounts.txt cannot");
    dimText("read anybody pin.");

    spacerY(10.0f);
    ImGui::Separator();
    sectionLabel("the rules for a new pin");
    dimText("exactly 4 digits");
    dimText("not an easy one like 1234 or 4321");
    dimText("not the same digit four times like 7777");
    dimText("not the same as your old pin");
    dimText("both new pin boxes must match");
    endCardPanel();
}

static void drawLoanScreen(AppState& app) {
    int index = currentAccountIndex(app.bank);
    Account a = app.bank.accounts[index];

    drawAtmHeader(app, "loans");

    float full = ImGui::GetContentRegionAvail().x;
    float leftWidth = full * 0.5f;

    std::vector<Loan> mine = loansForAccount(app.bank, a.accountNo);

    // is there a loan the customer is still paying back
    int runningIndex = -1;
    for (int i = 0; i < (int)mine.size(); i++) {
        if (mine[i].status == "Approved" && mine[i].outstanding > 0) runningIndex = i;
    }

    drawCardPanel("loanform", leftWidth, 0.0f);

    if (runningIndex >= 0) {
        Loan l = mine[runningIndex];

        pushTextSize(TEXT_TITLE);
        ImGui::TextUnformatted("your running loan");
        popTextSize();
        spacerY(6.0f);

        sectionLabel("still to pay");
        pushTextSize(TEXT_BIG);
        ImGui::TextUnformatted(formatMoney(l.outstanding).c_str());
        popTextSize();

        progressBar(loanProgressPercent(l), ImGui::GetContentRegionAvail().x, COL_GOOD);

        dimText("loan " + l.id + "  |  " + formatMoney(l.principal) + " over " +
                std::to_string(l.months) + " months");
        dimText("each instalment is " + formatMoney(loanMonthlyPayment(l)));

        spacerY(10.0f);
        ImGui::Separator();
        sectionLabel("pay an instalment");

        if (ghostButton("fill in one instalment", -1.0f, 34.0f)) {
            char amountText[32];
            snprintf(amountText, sizeof(amountText), "%.0f", loanMonthlyPayment(l));
            copyText(app.loanRepayAmount, 24, amountText);
        }

        labelledInput("amount to pay", "", app.loanRepayAmount, 24);

        spacerY(8.0f);
        if (bigButton("pay this amount", -1.0f, 46.0f)) {
            Result r = repayLoan(app.bank, l.id, app.loanRepayAmount);
            sayResult(app, r);
            if (r.ok) clearText(app.loanRepayAmount, 24);
        }
    } else {
        pushTextSize(TEXT_TITLE);
        ImGui::TextUnformatted("apply for a loan");
        popTextSize();
        dimText("a manager will look at your application and decide");
        spacerY(10.0f);

        labelledInput("how much do you need", "between 10000 and 2000000", app.loanAmount, 24);

        const char* terms[4] = {"6 months", "12 months", "24 months", "36 months"};
        labelledCombo("over how long", terms, 4, &app.loanMonthsChoice);

        int monthList[4] = {6, 12, 24, 36};
        double rateList[4] = {10.0, 12.0, 14.0, 16.0};
        int months = monthList[app.loanMonthsChoice];
        double rate = rateList[app.loanMonthsChoice];

        char rateText[32];
        snprintf(rateText, sizeof(rateText), "%.1f", rate);
        dimText("this term costs " + std::string(rateText) + " percent a year");

        // we show the maths before the customer applies so there is no surprise
        double amount = 0;
        if (readMoney(app.loanAmount, amount) && amount > 0) {
            double years = (double)months / 12.0;
            double profit = amount * (rate / 100.0) * years;

            spacerY(6.0f);
            sectionLabel("what you would pay back");
            dimText("amount borrowed     " + formatMoney(amount));
            dimText("bank profit         " + formatMoney(profit));
            dimText("total payable       " + formatMoney(amount + profit));
            dimText("each month          " + formatMoney((amount + profit) / months));
        }

        labelledInput("why do you need it", "please write a short reason", app.loanPurpose, 96);

        spacerY(10.0f);
        if (bigButton("send my application", -1.0f, 46.0f)) {
            Result r = requestLoan(app.bank, a.accountNo, app.loanAmount, months, app.loanPurpose);
            sayResult(app, r);

            if (r.ok) {
                clearText(app.loanAmount, 24);
                clearText(app.loanPurpose, 96);
            }
        }
    }

    spacerY(6.0f);
    backToMenu(app);
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("loanhistory", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("your loan history");
    popTextSize();
    spacerY(6.0f);

    if (mine.size() == 0) {
        emptyState("you have never applied for a loan");
    } else {
        for (int i = (int)mine.size() - 1; i >= 0; i--) {
            Loan l = mine[i];

            unsigned int colour = COL_WARN;
            if (l.status == "Approved") colour = COL_ACCENT;
            if (l.status == "Rejected") colour = COL_BAD;
            if (l.status == "Closed") colour = COL_GOOD;

            ImGui::TextUnformatted((l.id + "   " + formatMoney(l.principal)).c_str());
            ImGui::SameLine();
            badge(lower(l.status), colour);
            dimText("asked on " + prettyStamp(l.requestedOn));
            ImGui::TextWrapped("%s", l.purpose.c_str());

            spacerY(4.0f);
            ImGui::Separator();
            spacerY(4.0f);
        }
    }

    spacerY(6.0f);
    sectionLabel("our loan rules");
    dimText("you can only have one loan running at a time");
    dimText("the bank lends up to five times your balance");
    dimText("the profit is simple, principal times rate times years");
    dimText("your instalment is taken from your account balance");
    endCardPanel();
}

static void drawReceipt(AppState& app) {
    int index = currentAccountIndex(app.bank);
    Account a = app.bank.accounts[index];

    drawAtmHeader(app, "your receipt");

    float full = ImGui::GetContentRegionAvail().x;
    float slipWidth = full * 0.5f;

    drawCardPanel("slippanel", slipWidth, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("printed slip");
    popTextSize();

    // the newest transaction of this customer is the one we just made
    std::vector<Transaction> rows = miniStatement(app.bank, a.accountNo, 1);

    if (rows.size() == 0) {
        emptyState("you have not made a transaction yet");
    } else {
        std::string slip = buildReceiptText(a, rows[0], app.bank.lastNotes);

        // the slip is drawn inside a dark box so it looks like a real printout.
        // we switch to the typewriter font here because the slip only lines up
        // when every letter takes the same width.
        ImGui::PushStyleColor(ImGuiCol_ChildBg, hexColour(0x0A0D18, 1.0f));
        ImGui::BeginChild("sliptext", ImVec2(0.0f, 420.0f), true);

        if (monoFont() != 0) ImGui::PushFont(monoFont(), 15.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_GOOD, 1.0f));
        ImGui::TextUnformatted(slip.c_str());
        ImGui::PopStyleColor();
        if (monoFont() != 0) ImGui::PopFont();

        ImGui::EndChild();
        ImGui::PopStyleColor();

        spacerY(8.0f);
        if (app.bank.lastReceiptPath != "") {
            dimText("this slip was saved as a file at");
            ImGui::TextWrapped("%s", app.bank.lastReceiptPath.c_str());
        }
    }

    spacerY(10.0f);
    backToMenu(app);
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("slipside", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("your balance now");
    popTextSize();
    spacerY(6.0f);

    pushTextSize(TEXT_BIG);
    ImGui::TextUnformatted(formatMoney(a.balance).c_str());
    popTextSize();
    dimText("free to spend " + formatMoney(spendableBalance(app.bank, index)));

    if (app.bank.lastNotes.size() > 0) {
        spacerY(10.0f);
        ImGui::Separator();
        sectionLabel("notes the machine gave you");

        for (int i = 0; i < (int)app.bank.lastNotes.size(); i++) {
            ImGui::Text("%d notes of Rs. %d", app.bank.lastNotes[i].count,
                        app.bank.lastNotes[i].noteValue);
            ImGui::SameLine(220.0f);
            dimText(formatMoney((double)app.bank.lastNotes[i].noteValue *
                                app.bank.lastNotes[i].count));
        }
    }

    spacerY(12.0f);
    ImGui::Separator();
    sectionLabel("what would you like to do next");

    if (bigButton("another transaction", -1.0f, 44.0f)) goToPage(app, PAGE_ATM_MENU);

    if (dangerButton("take my card and sign out", -1.0f, 44.0f)) {
        atmLogout(app.bank);
        goToPage(app, PAGE_WELCOME);
        sayMessage(app, "thank you, please take your card", true);
    }
    endCardPanel();
}

void drawAtmArea(AppState& app) {
    // the atm side has its own padding because it should feel wide and calm
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(30.0f, 24.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, hexColour(COL_BG, 1.0f));
    ImGui::BeginChild("atmarea", ImVec2(0.0f, 0.0f),
                      ImGuiChildFlags_AlwaysUseWindowPadding);

    if (app.page == PAGE_ATM_MENU) drawAtmMenu(app);
    else if (app.page == PAGE_ATM_BALANCE) drawBalance(app);
    else if (app.page == PAGE_ATM_WITHDRAW) drawWithdraw(app);
    else if (app.page == PAGE_ATM_DEPOSIT) drawDeposit(app);
    else if (app.page == PAGE_ATM_TRANSFER) drawTransfer(app);
    else if (app.page == PAGE_ATM_STATEMENT) drawStatement(app);
    else if (app.page == PAGE_ATM_PIN) drawChangePin(app);
    else if (app.page == PAGE_ATM_LOAN) drawLoanScreen(app);
    else if (app.page == PAGE_ATM_RECEIPT) drawReceipt(app);

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}
