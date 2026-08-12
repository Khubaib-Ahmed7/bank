// gui_admin.cpp
//
// what this file does:
// this file draws every page of the bank administration side, that is the
// dashboard, the accounts table, the open account form, the counter desk, the
// transactions list, the loans page, the atm cash tray, the staff page, the
// audit log and the reports page.
//
// the drawing code never changes any bank data by itself. when a button is
// clicked it calls a function from admin_ops or loan_ops and shows whatever
// message comes back, so the rules always live in one place.
//
// functions in this file:
//   statusColour       picks the colour of the active, frozen or closed badge
//   drawDashboard      the cards, the daily chart and the quick lists
//   drawAccounts       the search box, the accounts table and the side panel
//   drawOpenAccount    the new customer form with all the field rules
//   drawCounterDesk    deposit and withdraw money over the counter
//   drawTransactions   every transaction in the bank with a search and a filter
//   drawLoans          the waiting applications and the running loans
//   drawRequests       the help messages sent by customers with a locked card
//   drawAtmTray        how many notes the machine holds and the refill form
//   drawStaff          the staff list and the add staff form for a manager
//   drawAuditLog       every action anyone did, newest first
//   drawReports        the whole bank in numbers plus the export button
//   drawAdminArea      picks which of the pages above to draw right now

#include <string>
#include <vector>

#include "bank/admin_ops.h"
#include "bank/atm_ops.h"
#include "gui/gui_app.h"
#include "gui/gui_theme.h"
#include "gui/gui_widgets.h"
#include "core/helpers.h"
#include "imgui.h"
#include "bank/loan_ops.h"
#include "bank/receipt.h"
#include "bank/reports.h"
#include "core/rules.h"
#include "bank/support_ops.h"
#include "storage/storage.h"

// the badge colour that goes with an account status word
static unsigned int statusColour(std::string status) {
    if (status == "Active") return COL_GOOD;
    if (status == "Frozen") return COL_WARN;
    return COL_BAD;
}

static void drawDashboard(AppState& app) {
    BankSummary s = makeSummary(app.bank);

    int me = currentAdminIndex(app.bank);
    std::string who = "";
    if (me >= 0) who = app.bank.admins[me].fullName + ", " + lower(app.bank.admins[me].role);

    pageTitle("dashboard", "signed in as " + who + "  |  " + prettyStamp(nowStamp()));

    // the four cards along the top, they use the space evenly
    float full = ImGui::GetContentRegionAvail().x;
    float cardWidth = (full - 30.0f) / 4.0f;

    statCard("total customer money", shortMoney(s.totalDeposits),
             std::to_string(s.activeAccounts) + " active accounts", COL_ACCENT, cardWidth);
    ImGui::SameLine();
    statCard("money in today", shortMoney(s.todayDeposited),
             std::to_string(s.todayTransactions) + " transactions today", COL_GOOD, cardWidth);
    ImGui::SameLine();
    statCard("money out today", shortMoney(s.todayWithdrawn),
             "counter and atm together", COL_BAD, cardWidth);
    ImGui::SameLine();
    statCard("cash inside the atm", shortMoney(s.atmCash),
             s.atmIsLow ? "please refill the machine" : "the machine is healthy",
             s.atmIsLow ? COL_WARN : COL_ACCENT, cardWidth);

    spacerY(6.0f);

    // the chart on the left and the small lists on the right
    float chartWidth = full * 0.62f;

    drawCardPanel("chartpanel", chartWidth, 320.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("money in and out, last 7 days");
    popTextSize();
    dimText("green is money coming in, red is money going out");
    spacerY(6.0f);

    std::vector<DayTotals> days = lastDaysTotals(app.bank, 7);
    std::vector<std::string> labels;
    std::vector<double> inSide;
    std::vector<double> outSide;
    for (int i = 0; i < (int)days.size(); i++) {
        labels.push_back(days[i].date);
        inSide.push_back(days[i].deposits);
        outSide.push_back(days[i].withdrawals);
    }
    barChart(labels, inSide, outSide, 190.0f);
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("healthpanel", 0.0f, 320.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("bank at a glance");
    popTextSize();
    spacerY(4.0f);

    ImGui::Text("%d accounts", s.totalAccounts);
    ImGui::SameLine();
    badge("active " + std::to_string(s.activeAccounts), COL_GOOD);
    ImGui::SameLine();
    badge("frozen " + std::to_string(s.frozenAccounts), COL_WARN);
    ImGui::SameLine();
    badge("closed " + std::to_string(s.closedAccounts), COL_BAD);

    spacerY(2.0f);
    ImGui::Separator();

    sectionLabel("savings money");
    ImGui::TextUnformatted(formatMoney(s.savingsMoney).c_str());
    sectionLabel("current money");
    ImGui::TextUnformatted(formatMoney(s.currentMoney).c_str());

    spacerY(2.0f);
    ImGui::Separator();
    spacerY(2.0f);

    // the locked out customers come first, they are stuck until someone acts
    int lockedOut = newRequestCount(app.bank);
    if (lockedOut > 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_BAD, 1.0f));
        ImGui::Text("%d customers are locked out and asking for help", lockedOut);
        ImGui::PopStyleColor();
        if (ghostButton("go to the unlock requests", -1.0f, 34.0f)) {
            goToPage(app, PAGE_ADMIN_REQUESTS);
        }
        spacerY(2.0f);
    }

    if (s.pendingLoans > 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_WARN, 1.0f));
        ImGui::Text("%d loan applications are waiting", s.pendingLoans);
        ImGui::PopStyleColor();
        if (ghostButton("go to the loans page", -1.0f, 34.0f)) goToPage(app, PAGE_ADMIN_LOANS);
    } else {
        dimText("no loan applications are waiting");
    }
    endCardPanel();

    spacerY(6.0f);

    // the richest customers on the left and the newest activity on the right
    drawCardPanel("toppanel", chartWidth, 280.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("biggest balances");
    popTextSize();
    spacerY(6.0f);

    std::vector<TopAccount> best = topAccounts(app.bank, 6);
    if (best.size() == 0) {
        emptyState("no accounts have been opened yet");
    } else if (ImGui::BeginTable("toptable", 4,
                                 ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn("account", ImGuiTableColumnFlags_WidthFixed, 130.0f);
        ImGui::TableSetupColumn("name");
        ImGui::TableSetupColumn("type", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("balance", ImGuiTableColumnFlags_WidthFixed, 160.0f);
        ImGui::TableHeadersRow();

        for (int i = 0; i < (int)best.size(); i++) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(best[i].accountNo.c_str());
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(best[i].name.c_str());
            ImGui::TableSetColumnIndex(2);
            dimText(lower(best[i].type));
            ImGui::TableSetColumnIndex(3);
            ImGui::TextUnformatted(formatMoney(best[i].balance).c_str());
        }
        ImGui::EndTable();
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("recentpanel", 0.0f, 280.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("newest activity");
    popTextSize();
    spacerY(6.0f);

    int shown = 0;
    for (int i = (int)app.bank.transactions.size() - 1; i >= 0 && shown < 7; i--) {
        Transaction t = app.bank.transactions[i];

        ImGui::TextUnformatted(typeInWords(t.type).c_str());
        ImGui::SameLine(150.0f);
        moneyText(t.amount, isCreditType(t.type));
        dimText(t.accountNo + "  " + prettyStamp(t.stamp));
        shown++;
    }
    if (shown == 0) emptyState("nothing has happened yet today");
    endCardPanel();
}

static void drawAccounts(AppState& app) {
    pageTitle("accounts", "search, open the details and manage any customer account");

    // the search row with the text box and the tick boxes
    drawCardPanel("searchbar", 0.0f, 92.0f);
    ImGui::SetNextItemWidth(430.0f);
    ImGui::InputTextWithHint("##search", "search by name, account number, cnic or phone",
                             app.searchText, 64);

    ImGui::SameLine();
    ImGui::Checkbox("active", &app.filterActive);
    ImGui::SameLine();
    ImGui::Checkbox("frozen", &app.filterFrozen);
    ImGui::SameLine();
    ImGui::Checkbox("closed", &app.filterClosed);
    ImGui::SameLine();
    ImGui::Checkbox("savings", &app.filterSavings);
    ImGui::SameLine();
    ImGui::Checkbox("current", &app.filterCurrent);

    ImGui::SameLine();
    if (ghostButton("clear", 90.0f, 32.0f)) {
        clearText(app.searchText, 64);
        app.filterActive = false;
        app.filterFrozen = false;
        app.filterClosed = false;
        app.filterSavings = false;
        app.filterCurrent = false;
    }
    endCardPanel();

    AccountFilter filter;
    filter.text = app.searchText;
    filter.onlyActive = app.filterActive;
    filter.onlyFrozen = app.filterFrozen;
    filter.onlyClosed = app.filterClosed;
    filter.onlySavings = app.filterSavings;
    filter.onlyCurrent = app.filterCurrent;

    std::vector<Account> rows = searchAccounts(app.bank, filter);

    float full = ImGui::GetContentRegionAvail().x;
    float tableWidth = full * 0.60f;

    drawCardPanel("accounttable", tableWidth, 0.0f);
    dimText(std::to_string((int)rows.size()) + " accounts found");
    spacerY(4.0f);

    if (rows.size() == 0) {
        emptyState("no account matches this search");
    } else if (ImGui::BeginTable("accounts", 5,
                                 ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                 ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("account", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("name");
        ImGui::TableSetupColumn("type", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("balance", ImGuiTableColumnFlags_WidthFixed, 140.0f);
        ImGui::TableSetupColumn("status", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        for (int i = 0; i < (int)rows.size(); i++) {
            ImGui::TableNextRow();
            ImGui::PushID(i);

            ImGui::TableSetColumnIndex(0);
            bool picked = (app.pickedAccount == rows[i].accountNo);
            if (ImGui::Selectable(rows[i].accountNo.c_str(), picked,
                                  ImGuiSelectableFlags_SpanAllColumns)) {
                app.pickedAccount = rows[i].accountNo;
                copyText(app.editPhone, 20, rows[i].phone);
                copyText(app.editEmail, 64, rows[i].email);
                copyText(app.editAddress, 96, rows[i].address);
            }

            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(rows[i].name.c_str());
            ImGui::TableSetColumnIndex(2);
            dimText(lower(rows[i].type));
            ImGui::TableSetColumnIndex(3);
            ImGui::TextUnformatted(formatMoney(rows[i].balance).c_str());
            ImGui::TableSetColumnIndex(4);
            badge(lower(rows[i].status), statusColour(rows[i].status));

            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("accountdetail", 0.0f, 0.0f);

    int picked = findAccountIndex(app.bank, app.pickedAccount);
    if (picked < 0) {
        emptyState("click any row on the left to open that customer");
    } else {
        Account a = app.bank.accounts[picked];

        pushTextSize(TEXT_TITLE);
        ImGui::TextUnformatted(a.name.c_str());
        popTextSize();

        badge(lower(a.status), statusColour(a.status));
        ImGui::SameLine();
        badge(lower(a.type), COL_ACCENT);
        if (a.wrongPinCount > 0) {
            ImGui::SameLine();
            badge(std::to_string(a.wrongPinCount) + " wrong pins", COL_WARN);
        }

        spacerY(8.0f);
        sectionLabel("balance");
        pushTextSize(TEXT_BIG);
        ImGui::TextUnformatted(formatMoney(a.balance).c_str());
        popTextSize();

        dimText("account " + a.accountNo + "  |  opened " + prettyStamp(a.openedOn));
        dimText("cnic " + hideMiddle(a.cnic, 5, 2) + "  |  age " + std::to_string(a.age));
        dimText("minimum balance " + formatMoney(minimumBalance(a.type)) +
                "  |  daily limit " + formatMoney(dailyLimit(a.type)));

        spacerY(6.0f);
        ImGui::Separator();

        sectionLabel("edit contact details");
        labelledInput("phone", "", app.editPhone, 20);
        labelledInput("email", "", app.editEmail, 64);
        labelledInput("address", "", app.editAddress, 96);

        spacerY(6.0f);
        if (bigButton("save the changes", -1.0f, 36.0f)) {
            sayResult(app, updateAccountDetails(app.bank, a.accountNo, app.editPhone,
                                                app.editEmail, app.editAddress));
        }

        spacerY(6.0f);
        ImGui::Separator();
        sectionLabel("account actions");

        float half = (ImGui::GetContentRegionAvail().x - 10.0f) / 2.0f;

        // freezing, unlocking, closing and new pins are manager work, a teller
        // sees the buttons greyed out so they know who to ask
        bool isManager = loggedInIsManager(app.bank);
        if (!isManager) ImGui::BeginDisabled();

        if (a.status == "Active") {
            if (dangerButton("freeze account", half, 36.0f)) {
                sayResult(app, setAccountFrozen(app.bank, a.accountNo, true));
            }
        } else if (a.status == "Frozen") {
            if (bigButton("unfreeze account", half, 36.0f)) {
                sayResult(app, setAccountFrozen(app.bank, a.accountNo, false));
            }
        } else {
            ImGui::BeginDisabled();
            ghostButton("account is closed", half, 36.0f);
            ImGui::EndDisabled();
        }

        ImGui::SameLine();
        if (ghostButton("clear the pin lock", half, 36.0f)) {
            sayResult(app, unlockAccount(app.bank, a.accountNo));
        }

        if (dangerButton("close this account", half, 36.0f)) {
            sayResult(app, closeAccount(app.bank, a.accountNo));
        }

        if (!isManager) ImGui::EndDisabled();

        ImGui::SameLine();
        if (ghostButton("print a statement", half, 36.0f)) {
            std::vector<Transaction> rowsForSlip = miniStatement(app.bank, a.accountNo, 15);
            std::string path = writeStatementFile(app.bank.folder + "/receipts", a, rowsForSlip);

            if (path == "") sayMessage(app, "the statement file could not be written", false);
            else sayMessage(app, "statement saved to " + path, true);
        }

        spacerY(6.0f);
        ImGui::Separator();
        sectionLabel("give this customer a new pin");

        if (!isManager) {
            dimText("freezing, unlocking, closing an account and issuing a new pin");
            dimText("are manager actions, please ask your manager to do them");
        } else {
            labelledPassword("new pin", "4 digits, not an easy one", app.resetPinBox, 8);

            if (bigButton("set the new pin", -1.0f, 36.0f)) {
                Result r = resetCustomerPin(app.bank, a.accountNo, app.resetPinBox);
                sayResult(app, r);
                if (r.ok) clearText(app.resetPinBox, 8);
            }
        }
    }
    endCardPanel();
}

static void drawOpenAccount(AppState& app) {
    pageTitle("open a new account", "every field is checked before the account is created");

    float full = ImGui::GetContentRegionAvail().x;
    float formWidth = full * 0.60f;

    drawCardPanel("openform", formWidth, 0.0f);

    sectionLabel("customer details");
    labelledInput("full name", "letters and spaces only", app.newName, 64);
    labelledInput("cnic number", "exactly 13 digits with no dashes", app.newCnic, 20);
    labelledInput("phone number", "11 digits starting with 03", app.newPhone, 20);
    labelledInput("email address", "you may leave this empty", app.newEmail, 64);
    labelledInput("home address", "at least 5 characters", app.newAddress, 96);
    labelledInput("age", "the customer must be 18 or older", app.newAge, 8);

    spacerY(6.0f);
    ImGui::Separator();
    sectionLabel("account details");

    const char* types[2] = {"Savings", "Current"};
    labelledCombo("account type", types, 2, &app.newType);

    std::string typeWord = types[app.newType];
    dimText("this type keeps " + formatMoney(minimumBalance(typeWord)) +
            " as the minimum balance and allows " + formatMoney(dailyLimit(typeWord)) + " a day");

    labelledInput("opening deposit", "must be at least the minimum balance", app.newDeposit, 24);

    spacerY(6.0f);
    ImGui::Separator();
    sectionLabel("card pin");
    labelledPassword("pin", "4 digits, not 1234 and not all the same", app.newPin, 8);
    labelledPassword("type the pin again", "", app.newPin2, 8);

    spacerY(10.0f);

    if (bigButton("create the account", -1.0f, 44.0f)) {
        NewAccountForm form;
        form.name = app.newName;
        form.cnic = app.newCnic;
        form.phone = app.newPhone;
        form.email = app.newEmail;
        form.address = app.newAddress;
        form.age = atoi(app.newAge);
        form.type = types[app.newType];
        form.openingDeposit = app.newDeposit;
        form.pin = app.newPin;
        form.confirmPin = app.newPin2;

        std::string madeAccountNo = "";
        Result r = openAccount(app.bank, form, madeAccountNo);
        sayResult(app, r);

        if (r.ok) {
            // the form is emptied so the next customer can be typed in
            clearText(app.newName, 64);
            clearText(app.newCnic, 20);
            clearText(app.newPhone, 20);
            clearText(app.newEmail, 64);
            clearText(app.newAddress, 96);
            copyText(app.newAge, 8, "18");
            clearText(app.newDeposit, 24);
            clearText(app.newPin, 8);
            clearText(app.newPin2, 8);

            app.pickedAccount = madeAccountNo;
            goToPage(app, PAGE_ADMIN_ACCOUNTS);
        }
    }

    if (ghostButton("empty the form", -1.0f, 34.0f)) {
        clearText(app.newName, 64);
        clearText(app.newCnic, 20);
        clearText(app.newPhone, 20);
        clearText(app.newEmail, 64);
        clearText(app.newAddress, 96);
        copyText(app.newAge, 8, "18");
        clearText(app.newDeposit, 24);
        clearText(app.newPin, 8);
        clearText(app.newPin2, 8);
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("openhelp", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("the rules we check");
    popTextSize();
    spacerY(6.0f);

    dimText("1. the name must be 3 to 40 letters and spaces only");
    dimText("2. the cnic must be exactly 13 digits");
    dimText("3. one cnic can only have one open account");
    dimText("4. the phone must be 11 digits and start with 03");
    dimText("5. the email needs an at sign and a dot after it");
    dimText("6. the customer must be at least 18 years old");
    dimText("7. the opening deposit must reach the minimum balance");
    dimText("8. the pin must be 4 digits and not an easy guess");
    dimText("9. both pin boxes must match each other");

    spacerY(10.0f);
    ImGui::Separator();
    spacerY(6.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("what happens next");
    popTextSize();
    spacerY(6.0f);
    dimText("the account number is made by the bank, the pin is turned into a");
    dimText("protected code, an opening balance transaction is written and every");
    dimText("file is saved straight away, so nothing is lost if the power goes.");
    endCardPanel();
}

static void drawCounterDesk(AppState& app) {
    pageTitle("counter desk", "take a deposit or pay out cash for a customer at the counter");

    float full = ImGui::GetContentRegionAvail().x;
    float formWidth = full * 0.45f;

    drawCardPanel("counterform", formWidth, 0.0f);

    labelledInput("account number", "type the customer account number",
                  app.counterAccount, 24);

    int found = findAccountIndex(app.bank, trim(app.counterAccount));
    if (found >= 0) {
        Account a = app.bank.accounts[found];

        spacerY(6.0f);
        ImGui::Separator();
        spacerY(6.0f);

        pushTextSize(TEXT_TITLE);
        ImGui::TextUnformatted(a.name.c_str());
        popTextSize();
        badge(lower(a.status), statusColour(a.status));
        ImGui::SameLine();
        badge(lower(a.type), COL_ACCENT);

        sectionLabel("current balance");
        pushTextSize(TEXT_BIG);
        ImGui::TextUnformatted(formatMoney(a.balance).c_str());
        popTextSize();
        dimText("the counter can pay out up to " +
                formatMoney(a.balance - minimumBalance(a.type) > 0
                                ? a.balance - minimumBalance(a.type) : 0));
    } else if (trim(app.counterAccount) != "") {
        spacerY(6.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_BAD, 1.0f));
        ImGui::TextUnformatted("no account has that number");
        ImGui::PopStyleColor();
    }

    spacerY(6.0f);
    ImGui::Separator();
    labelledInput("amount", "for example 5000 or 5000.50", app.counterAmount, 24);

    // the teller cash limit is shown before they type, not only after a refusal
    if (!loggedInIsManager(app.bank)) {
        dimText("as a teller you may pay out up to " + formatMoney(tellerCashLimit()) +
                " in one go, a bigger payout needs your manager");
    }

    spacerY(8.0f);
    float half = (ImGui::GetContentRegionAvail().x - 10.0f) / 2.0f;

    if (bigButton("take a deposit", half, 44.0f)) {
        Result r = counterDeposit(app.bank, trim(app.counterAccount), app.counterAmount);
        sayResult(app, r);
        if (r.ok) clearText(app.counterAmount, 24);
    }

    ImGui::SameLine();
    if (dangerButton("pay out cash", half, 44.0f)) {
        Result r = counterWithdraw(app.bank, trim(app.counterAccount), app.counterAmount);
        sayResult(app, r);
        if (r.ok) clearText(app.counterAmount, 24);
    }

    spacerY(6.0f);
    sectionLabel("quick amounts");
    int quick[6] = {1000, 5000, 10000, 25000, 50000, 100000};
    for (int i = 0; i < 6; i++) {
        if (i % 3 != 0) ImGui::SameLine();
        ImGui::PushID(i);
        if (ghostButton(shortMoney(quick[i]), (ImGui::GetContentRegionAvail().x - 20.0f) / 3.0f,
                        34.0f)) {
            copyText(app.counterAmount, 24, std::to_string(quick[i]));
        }
        ImGui::PopID();
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("counterhistory", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("this customer history");
    popTextSize();
    spacerY(6.0f);

    if (found < 0) {
        emptyState("type an account number on the left to see its history");
    } else {
        std::vector<Transaction> rows = miniStatement(app.bank,
                                                      app.bank.accounts[found].accountNo, 20);
        if (rows.size() == 0) {
            emptyState("this account has no transactions yet");
        } else if (ImGui::BeginTable("counterhist", 5,
                                     ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                     ImGuiTableFlags_ScrollY)) {
            ImGui::TableSetupColumn("id", ImGuiTableColumnFlags_WidthFixed, 100.0f);
            ImGui::TableSetupColumn("when", ImGuiTableColumnFlags_WidthFixed, 170.0f);
            ImGui::TableSetupColumn("what");
            ImGui::TableSetupColumn("amount", ImGuiTableColumnFlags_WidthFixed, 150.0f);
            ImGui::TableSetupColumn("balance after", ImGuiTableColumnFlags_WidthFixed, 150.0f);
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
                ImGui::TableSetColumnIndex(3);
                moneyText(rows[i].amount, isCreditType(rows[i].type));
                ImGui::TableSetColumnIndex(4);
                ImGui::TextUnformatted(formatMoney(rows[i].balanceAfter).c_str());
            }
            ImGui::EndTable();
        }
    }
    endCardPanel();
}

static void drawTransactions(AppState& app) {
    pageTitle("all transactions", "every money movement in the bank, newest first");

    drawCardPanel("txfilter", 0.0f, 92.0f);
    ImGui::SetNextItemWidth(430.0f);
    ImGui::InputTextWithHint("##txsearch", "search by account, transaction id or note",
                             app.txSearch, 64);

    ImGui::SameLine();
    const char* kinds[6] = {"all kinds", "deposits", "withdrawals", "transfers", "loans", "profit"};
    ImGui::SetNextItemWidth(180.0f);
    ImGui::Combo("##txkind", &app.txTypeFilter, kinds, 6);

    ImGui::SameLine();
    if (ghostButton("clear", 90.0f, 32.0f)) {
        clearText(app.txSearch, 64);
        app.txTypeFilter = 0;
    }

    ImGui::SameLine();
    dimText(std::to_string((int)app.bank.transactions.size()) + " rows saved in total");
    endCardPanel();

    drawCardPanel("txtable", 0.0f, 0.0f);

    std::string needle = trim(app.txSearch);
    int shown = 0;

    if (ImGui::BeginTable("alltx", 6,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                          ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("id", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("account", ImGuiTableColumnFlags_WidthFixed, 130.0f);
        ImGui::TableSetupColumn("when", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableSetupColumn("what");
        ImGui::TableSetupColumn("amount", ImGuiTableColumnFlags_WidthFixed, 160.0f);
        ImGui::TableSetupColumn("balance after", ImGuiTableColumnFlags_WidthFixed, 160.0f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        for (int i = (int)app.bank.transactions.size() - 1; i >= 0; i--) {
            Transaction t = app.bank.transactions[i];

            // the kind drop down, each choice keeps a different set of types
            if (app.txTypeFilter == 1 && t.type != "Deposit" && t.type != "OpeningBalance") continue;
            if (app.txTypeFilter == 2 && t.type != "Withdraw") continue;
            if (app.txTypeFilter == 3 && t.type != "TransferIn" && t.type != "TransferOut") continue;
            if (app.txTypeFilter == 4 && t.type != "LoanDisbursed" && t.type != "LoanRepayment") continue;
            if (app.txTypeFilter == 5 && t.type != "ProfitCredit") continue;

            if (needle != "") {
                bool match = hasText(t.accountNo, needle) || hasText(t.id, needle) ||
                             hasTextNoCase(t.note, needle) || hasTextNoCase(t.type, needle);
                if (!match) continue;
            }

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            dimText(t.id);
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(t.accountNo.c_str());
            ImGui::TableSetColumnIndex(2);
            dimText(prettyStamp(t.stamp));
            ImGui::TableSetColumnIndex(3);
            ImGui::TextUnformatted(typeInWords(t.type).c_str());
            ImGui::SameLine();
            badge(lower(t.channel), COL_ACCENT);
            ImGui::TableSetColumnIndex(4);
            moneyText(t.amount, isCreditType(t.type));
            ImGui::TableSetColumnIndex(5);
            ImGui::TextUnformatted(formatMoney(t.balanceAfter).c_str());

            shown++;
        }
        ImGui::EndTable();
    }

    if (shown == 0) emptyState("no transaction matches this search");
    endCardPanel();
}

static void drawLoans(AppState& app) {
    pageTitle("loans", "look at the applications and the loans that are running");

    bool isManager = loggedInIsManager(app.bank);

    float full = ImGui::GetContentRegionAvail().x;
    float tableWidth = full * 0.62f;

    drawCardPanel("loantable", tableWidth, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("all applications");
    popTextSize();
    dimText(std::to_string(pendingLoanCount(app.bank)) + " are still waiting for a decision");
    spacerY(6.0f);

    if (app.bank.loans.size() == 0) {
        emptyState("no customer has applied for a loan yet");
    } else if (ImGui::BeginTable("loans", 6,
                                 ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                 ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("loan", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("account", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("amount", ImGuiTableColumnFlags_WidthFixed, 140.0f);
        ImGui::TableSetupColumn("term", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("status", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("still owed");
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        for (int i = (int)app.bank.loans.size() - 1; i >= 0; i--) {
            Loan l = app.bank.loans[i];

            ImGui::TableNextRow();
            ImGui::PushID(i);

            ImGui::TableSetColumnIndex(0);
            bool picked = (app.pickedLoan == l.id);
            if (ImGui::Selectable(l.id.c_str(), picked, ImGuiSelectableFlags_SpanAllColumns)) {
                app.pickedLoan = l.id;
            }

            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(l.accountNo.c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::TextUnformatted(formatMoney(l.principal).c_str());
            ImGui::TableSetColumnIndex(3);
            dimText(std::to_string(l.months) + " months");

            ImGui::TableSetColumnIndex(4);
            unsigned int colour = COL_WARN;
            if (l.status == "Approved") colour = COL_ACCENT;
            if (l.status == "Rejected") colour = COL_BAD;
            if (l.status == "Closed") colour = COL_GOOD;
            badge(lower(l.status), colour);

            ImGui::TableSetColumnIndex(5);
            if (l.status == "Approved") ImGui::TextUnformatted(formatMoney(l.outstanding).c_str());
            else dimText("nothing");

            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("loandetail", 0.0f, 0.0f);

    int pickedIndex = findLoanIndex(app.bank, app.pickedLoan);
    if (pickedIndex < 0) {
        emptyState("click any loan on the left to open it");
    } else {
        Loan l = app.bank.loans[pickedIndex];
        int accountIndex = findAccountIndex(app.bank, l.accountNo);

        pushTextSize(TEXT_TITLE);
        ImGui::TextUnformatted(("loan " + l.id).c_str());
        popTextSize();

        if (accountIndex >= 0) {
            dimText(app.bank.accounts[accountIndex].name + "  |  " + l.accountNo);
            dimText("their balance is " + formatMoney(app.bank.accounts[accountIndex].balance));
        }

        spacerY(6.0f);
        sectionLabel("amount asked for");
        pushTextSize(TEXT_BIG);
        ImGui::TextUnformatted(formatMoney(l.principal).c_str());
        popTextSize();

        char rateText[32];
        snprintf(rateText, sizeof(rateText), "%.1f", l.ratePercent);

        dimText("term " + std::to_string(l.months) + " months at " + rateText + " percent a year");
        dimText("total payable " + formatMoney(loanTotalPayable(l)));
        dimText("each month " + formatMoney(loanMonthlyPayment(l)));
        dimText("asked on " + prettyStamp(l.requestedOn));

        sectionLabel("reason the customer gave");
        ImGui::TextWrapped("%s", l.purpose.c_str());

        if (l.status == "Approved") {
            spacerY(6.0f);
            sectionLabel("how much is paid back");
            progressBar(loanProgressPercent(l), ImGui::GetContentRegionAvail().x, COL_GOOD);
            dimText("still owed " + formatMoney(l.outstanding));
        }

        if (l.decidedOn != "") {
            dimText("decided by " + l.decidedBy + " on " + prettyStamp(l.decidedOn));
        }

        spacerY(8.0f);
        ImGui::Separator();

        if (l.status != "Pending") {
            dimText("this application has already been decided");
        } else if (!isManager) {
            dimText("only a manager can approve or reject an application");
        } else {
            sectionLabel("decision");
            if (bigButton("approve and pay the money in", -1.0f, 40.0f)) {
                sayResult(app, approveLoan(app.bank, l.id));
            }

            labelledInput("reason for rejecting", "", app.rejectReason, 80);
            if (dangerButton("reject this application", -1.0f, 38.0f)) {
                Result r = rejectLoan(app.bank, l.id, app.rejectReason);
                sayResult(app, r);
                if (r.ok) clearText(app.rejectReason, 80);
            }
        }
    }
    endCardPanel();
}

static void drawRequests(AppState& app) {
    pageTitle("unlock requests", "messages from customers whose card was locked at the atm");

    int waiting = newRequestCount(app.bank);

    drawCardPanel("requestbar", 0.0f, 92.0f);
    if (waiting > 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_WARN, 1.0f));
        ImGui::Text("%d customers are waiting for someone to unlock their card", waiting);
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_GOOD, 1.0f));
        ImGui::TextUnformatted("every request has been dealt with");
        ImGui::PopStyleColor();
    }

    ImGui::Checkbox("show only the ones still waiting", &app.requestOnlyNew);
    ImGui::SameLine();
    dimText(std::to_string((int)app.bank.requests.size()) + " requests saved in requests.txt");
    endCardPanel();

    std::vector<SupportRequest> rows = listRequests(app.bank, app.requestOnlyNew);

    float full = ImGui::GetContentRegionAvail().x;
    float tableWidth = full * 0.60f;

    drawCardPanel("requesttable", tableWidth, 0.0f);

    if (rows.size() == 0) {
        emptyState("no customer has asked for help");
    } else if (ImGui::BeginTable("requests", 5,
                                 ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                                 ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("request", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("account", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("name");
        ImGui::TableSetupColumn("when", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableSetupColumn("status", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        for (int i = 0; i < (int)rows.size(); i++) {
            ImGui::TableNextRow();
            ImGui::PushID(i);

            ImGui::TableSetColumnIndex(0);
            bool picked = (app.pickedRequest == rows[i].id);
            if (ImGui::Selectable(rows[i].id.c_str(), picked,
                                  ImGuiSelectableFlags_SpanAllColumns)) {
                app.pickedRequest = rows[i].id;
                clearText(app.requestReply, 120);
            }

            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(rows[i].accountNo.c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::TextUnformatted(rows[i].name.c_str());
            ImGui::TableSetColumnIndex(3);
            dimText(prettyStamp(rows[i].createdOn));
            ImGui::TableSetColumnIndex(4);
            badge(lower(rows[i].status), rows[i].status == "New" ? COL_WARN : COL_GOOD);

            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("requestdetail", 0.0f, 0.0f);

    int pickedIndex = findRequestIndex(app.bank, app.pickedRequest);
    if (pickedIndex < 0) {
        emptyState("click any request on the left to open it");
    } else {
        SupportRequest r = app.bank.requests[pickedIndex];
        int accountIndex = findAccountIndex(app.bank, r.accountNo);

        pushTextSize(TEXT_TITLE);
        ImGui::TextUnformatted(("request " + r.id).c_str());
        popTextSize();

        badge(lower(r.status), r.status == "New" ? COL_WARN : COL_GOOD);
        ImGui::SameLine();
        dimText("sent " + prettyStamp(r.createdOn));

        spacerY(8.0f);
        sectionLabel("who sent it");
        ImGui::TextUnformatted(r.name.c_str());
        dimText("account " + r.accountNo);
        dimText("call back on " + r.phone);

        if (accountIndex >= 0) {
            Account a = app.bank.accounts[accountIndex];
            dimText("cnic on file " + hideMiddle(a.cnic, 5, 2));

            spacerY(4.0f);
            badge(lower(a.status), statusColour(a.status));
            if (a.wrongPinCount > 0) {
                ImGui::SameLine();
                badge(std::to_string(a.wrongPinCount) + " wrong pins", COL_WARN);
            }
        } else {
            dimText("this account is no longer in the list");
        }

        spacerY(6.0f);
        sectionLabel("what the customer wrote");
        ImGui::TextWrapped("%s", r.reason.c_str());

        spacerY(8.0f);
        ImGui::Separator();

        if (r.status != "New") {
            sectionLabel("already dealt with");
            dimText("closed by " + r.handledBy + " on " + prettyStamp(r.handledOn));
            if (r.reply != "") ImGui::TextWrapped("%s", r.reply.c_str());
        } else if (!loggedInIsManager(app.bank)) {
            // a teller answers the phone and can read the message, but saying
            // yes to it hands the card back, and that is a manager decision
            sectionLabel("what happens next");
            dimText("only a manager can answer an unlock request, please pass this");
            dimText("one to your manager once you have spoken to the customer");
        } else {
            sectionLabel("what you did about it");
            labelledInput("note for the record", "for example, checked the cnic and called back",
                          app.requestReply, 120);

            spacerY(6.0f);
            if (bigButton("unlock the card and close this request", -1.0f, 42.0f)) {
                Result done = resolveRequest(app.bank, r.id, true, app.requestReply);
                sayResult(app, done);
                if (done.ok) clearText(app.requestReply, 120);
            }

            if (ghostButton("close it without unlocking", -1.0f, 38.0f)) {
                Result done = resolveRequest(app.bank, r.id, false, app.requestReply);
                sayResult(app, done);
                if (done.ok) clearText(app.requestReply, 120);
            }

            spacerY(6.0f);
            if (ghostButton("open this customer in the accounts page", -1.0f, 34.0f)) {
                app.pickedAccount = r.accountNo;
                if (accountIndex >= 0) {
                    copyText(app.editPhone, 20, app.bank.accounts[accountIndex].phone);
                    copyText(app.editEmail, 64, app.bank.accounts[accountIndex].email);
                    copyText(app.editAddress, 96, app.bank.accounts[accountIndex].address);
                }
                goToPage(app, PAGE_ADMIN_ACCOUNTS);
            }

            spacerY(6.0f);
            dimText("please check the cnic and the phone number with the customer before");
            dimText("you unlock a card, the request alone is not proof of who they are");
        }
    }
    endCardPanel();
}

static void drawAtmTray(AppState& app) {
    pageTitle("atm cash tray", "the machine holds real notes, so a withdrawal can only happen "
                               "when the right notes are inside");

    bool isManager = loggedInIsManager(app.bank);

    double total = totalCashInAtm(app.bank);

    float full = ImGui::GetContentRegionAvail().x;
    float cardWidth = (full - 20.0f) / 3.0f;

    statCard("cash inside the machine", formatMoney(total), "all four note kinds together",
             total < 50000.0 ? COL_WARN : COL_ACCENT, cardWidth);
    ImGui::SameLine();

    int noteCount = 0;
    for (int i = 0; i < NOTE_KINDS; i++) noteCount = noteCount + app.bank.cash.counts[i];
    statCard("notes in the machine", std::to_string(noteCount), "counted across all cassettes",
             COL_ACCENT, cardWidth);
    ImGui::SameLine();

    int atmWithdrawals = countByType(app.bank, "Withdraw");
    statCard("withdrawals so far", std::to_string(atmWithdrawals), "counter and atm together",
             COL_GOOD, cardWidth);

    spacerY(6.0f);

    float leftWidth = full * 0.58f;

    drawCardPanel("traypanel", leftWidth, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("the four cassettes");
    popTextSize();
    dimText("green means healthy, amber means getting low, red means almost empty");
    spacerY(10.0f);

    // we scale every bar against the fullest cassette so they compare fairly
    int mostNotes = 1;
    for (int i = 0; i < NOTE_KINDS; i++) {
        if (app.bank.cash.counts[i] > mostNotes) mostNotes = app.bank.cash.counts[i];
    }

    for (int i = 0; i < NOTE_KINDS; i++) {
        ImGui::PushID(i);
        noteRow(NOTE_VALUES[i], app.bank.cash.counts[i], mostNotes);
        double value = (double)NOTE_VALUES[i] * app.bank.cash.counts[i];
        dimText("   worth " + formatMoney(value));
        spacerY(4.0f);
        ImGui::PopID();
    }

    if (total < 50000.0) {
        spacerY(6.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_WARN, 1.0f));
        ImGui::TextUnformatted("warning, this machine should be refilled soon");
        ImGui::PopStyleColor();
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("refillpanel", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("refill the machine");
    popTextSize();

    if (!isManager) {
        spacerY(10.0f);
        dimText("only a manager is allowed to refill the atm, please ask your manager");
    } else {
        spacerY(6.0f);

        const char* noteNames[NOTE_KINDS] = {"Rs. 5000 notes", "Rs. 1000 notes",
                                             "Rs. 500 notes", "Rs. 100 notes"};
        labelledCombo("which note", noteNames, NOTE_KINDS, &app.refillNoteChoice);
        labelledInput("how many notes", "for example 50", app.refillCount, 8);

        int howMany = atoi(app.refillCount);
        double adds = (double)NOTE_VALUES[app.refillNoteChoice] * howMany;
        dimText("this refill adds " + formatMoney(adds) + " to the machine");

        spacerY(8.0f);
        if (bigButton("load the notes", -1.0f, 42.0f)) {
            sayResult(app, refillAtm(app.bank, NOTE_VALUES[app.refillNoteChoice], howMany));
        }

        spacerY(6.0f);
        sectionLabel("quick refill packs");
        if (ghostButton("add 20 notes of every kind", -1.0f, 34.0f)) {
            for (int i = 0; i < NOTE_KINDS; i++) refillAtm(app.bank, NOTE_VALUES[i], 20);
            sayMessage(app, "20 notes of every kind were loaded into the machine", true);
        }
    }
    endCardPanel();
}

static void drawStaff(AppState& app) {
    pageTitle("staff", "the people who can sign into the administration side");

    bool isManager = loggedInIsManager(app.bank);

    float full = ImGui::GetContentRegionAvail().x;
    float tableWidth = full * 0.60f;

    drawCardPanel("stafftable", tableWidth, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("staff list");
    popTextSize();
    spacerY(6.0f);

    if (ImGui::BeginTable("staff", 4,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn("username", ImGuiTableColumnFlags_WidthFixed, 140.0f);
        ImGui::TableSetupColumn("full name");
        ImGui::TableSetupColumn("role", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("last sign in", ImGuiTableColumnFlags_WidthFixed, 200.0f);
        ImGui::TableHeadersRow();

        for (int i = 0; i < (int)app.bank.admins.size(); i++) {
            Admin a = app.bank.admins[i];

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(a.username.c_str());
            if (a.username == app.bank.loggedInAdmin) {
                ImGui::SameLine();
                badge("you", COL_ACCENT);
            }
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(a.fullName.c_str());
            ImGui::TableSetColumnIndex(2);
            badge(lower(a.role), a.role == "Manager" ? COL_GOOD : COL_ACCENT);
            ImGui::TableSetColumnIndex(3);
            if (a.lastLogin == "") dimText("never");
            else dimText(prettyStamp(a.lastLogin));
        }
        ImGui::EndTable();
    }

    spacerY(10.0f);
    ImGui::Separator();
    sectionLabel("what each role can do");
    dimText("manager, everything, and only a manager may freeze or close an account,");
    dimText("unlock a card, issue a new pin, answer an unlock request, add staff,");
    dimText("approve loans, refill the atm, run the profit, export the report or");
    dimText("read this audit log");
    dimText("teller, the everyday counter work, opening accounts, editing contact");
    dimText("details, deposits and withdrawals up to " + formatMoney(tellerCashLimit()) + " at a time");
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("staffform", 0.0f, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("add a staff member");
    popTextSize();

    if (!isManager) {
        spacerY(10.0f);
        dimText("only a manager can create a new staff login");
    } else {
        spacerY(6.0f);
        labelledInput("username", "at least 3 characters, all lower case", app.staffUser, 64);
        labelledInput("full name", "letters and spaces only", app.staffName, 64);
        labelledPassword("password", "at least 6 characters", app.staffPass, 64);

        const char* roles[2] = {"Manager", "Teller"};
        labelledCombo("role", roles, 2, &app.staffRole);

        spacerY(8.0f);
        if (bigButton("create the staff login", -1.0f, 42.0f)) {
            Result r = createStaff(app.bank, app.staffUser, app.staffName, app.staffPass,
                                   roles[app.staffRole]);
            sayResult(app, r);

            if (r.ok) {
                clearText(app.staffUser, 64);
                clearText(app.staffName, 64);
                clearText(app.staffPass, 64);
            }
        }

        spacerY(8.0f);
        dimText("the password is never saved as plain text. we make a random salt,");
        dimText("mix it with the password many times and only save that code.");
    }
    endCardPanel();
}

static void drawAuditLog(AppState& app) {
    pageTitle("audit log", "every login, every change and every decision, newest first");

    // the audit log is how the bank watches its own staff, so a teller must not
    // be able to read who was watched for what
    if (!loggedInIsManager(app.bank)) {
        drawCardPanel("auditlocked", 0.0f, 0.0f);
        emptyState("only a manager can read the audit log");
        endCardPanel();
        return;
    }

    drawCardPanel("auditfilter", 0.0f, 92.0f);
    ImGui::SetNextItemWidth(470.0f);
    ImGui::InputTextWithHint("##auditsearch", "search by who did it, what they did or the details",
                             app.auditSearch, 64);
    ImGui::SameLine();
    if (ghostButton("clear", 90.0f, 32.0f)) clearText(app.auditSearch, 64);
    ImGui::SameLine();
    dimText(std::to_string((int)app.bank.auditLog.size()) + " entries saved in audit.txt");
    endCardPanel();

    drawCardPanel("audittable", 0.0f, 0.0f);

    std::string needle = trim(app.auditSearch);
    int shown = 0;

    if (ImGui::BeginTable("audit", 5,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                          ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("id", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("when", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableSetupColumn("who", ImGuiTableColumnFlags_WidthFixed, 150.0f);
        ImGui::TableSetupColumn("action", ImGuiTableColumnFlags_WidthFixed, 160.0f);
        ImGui::TableSetupColumn("details");
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        for (int i = (int)app.bank.auditLog.size() - 1; i >= 0; i--) {
            AuditEntry e = app.bank.auditLog[i];

            if (needle != "") {
                bool match = hasTextNoCase(e.actor, needle) || hasTextNoCase(e.action, needle) ||
                             hasTextNoCase(e.details, needle);
                if (!match) continue;
            }

            unsigned int colour = COL_ACCENT;
            if (e.level == "Warning") colour = COL_WARN;
            if (e.level == "Alert") colour = COL_BAD;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            dimText(e.id);
            ImGui::TableSetColumnIndex(1);
            dimText(prettyStamp(e.stamp));
            ImGui::TableSetColumnIndex(2);
            ImGui::TextUnformatted(e.actor.c_str());
            ImGui::SameLine();
            dimText(e.role);
            ImGui::TableSetColumnIndex(3);
            badge(lower(e.action), colour);
            ImGui::TableSetColumnIndex(4);
            ImGui::TextUnformatted(e.details.c_str());

            shown++;
        }
        ImGui::EndTable();
    }

    if (shown == 0) emptyState("no audit entry matches this search");
    endCardPanel();
}

static void drawReports(AppState& app) {
    BankSummary s = makeSummary(app.bank);

    bool isManager = loggedInIsManager(app.bank);

    pageTitle("reports", "the whole bank in numbers, and the monthly savings profit run");

    float full = ImGui::GetContentRegionAvail().x;
    float leftWidth = full * 0.55f;

    drawCardPanel("reportnumbers", leftWidth, 0.0f);
    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("bank report");
    popTextSize();
    dimText("printed " + prettyStamp(nowStamp()));
    spacerY(8.0f);

    if (ImGui::BeginTable("reportrows", 2, ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("what", ImGuiTableColumnFlags_WidthFixed, 260.0f);
        ImGui::TableSetupColumn("value");

        // one small helper block, we repeat the same three lines for each row
        std::string names[14] = {"total accounts", "active accounts", "frozen accounts",
                                 "closed accounts", "savings accounts", "current accounts",
                                 "total customer money", "savings money", "current money",
                                 "average balance", "all transactions", "transactions today",
                                 "loans waiting", "money still owed on loans"};
        std::string values[14] = {std::to_string(s.totalAccounts), std::to_string(s.activeAccounts),
                                  std::to_string(s.frozenAccounts), std::to_string(s.closedAccounts),
                                  std::to_string(s.savingsAccounts), std::to_string(s.currentAccounts),
                                  formatMoney(s.totalDeposits), formatMoney(s.savingsMoney),
                                  formatMoney(s.currentMoney), formatMoney(s.averageBalance),
                                  std::to_string(s.totalTransactions),
                                  std::to_string(s.todayTransactions),
                                  std::to_string(s.pendingLoans), formatMoney(s.loanMoneyOut)};

        for (int i = 0; i < 14; i++) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            dimText(names[i]);
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(values[i].c_str());
        }
        ImGui::EndTable();
    }

    spacerY(10.0f);

    // a teller may look at the numbers on the screen, but carrying the whole
    // bank out of the building as a file is a manager decision
    if (!isManager) {
        dimText("only a manager can export the bank report to a file");
    } else if (bigButton("save this report as a text file", -1.0f, 42.0f)) {
        std::string path = exportReportFile(app.bank);
        if (path == "") sayMessage(app, "the report file could not be written", false);
        else sayMessage(app, "report saved to " + path, true);
    }
    endCardPanel();

    ImGui::SameLine();

    drawCardPanel("reportright", 0.0f, 0.0f);

    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("savings profit run");
    popTextSize();
    dimText("our bank pays 4.5 percent a year on savings, paid once every 30 days");
    spacerY(6.0f);

    int waitDays = nextProfitInDays(app.bank);
    if (waitDays <= 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, hexColour(COL_GOOD, 1.0f));
        ImGui::TextUnformatted("at least one savings account is due for profit today");
        ImGui::PopStyleColor();
    } else {
        dimText("the next account becomes due in " + std::to_string(waitDays) + " days");
    }

    spacerY(6.0f);
    if (!isManager) {
        dimText("only a manager can run the profit payment");
    } else if (bigButton("pay the monthly profit now", -1.0f, 42.0f)) {
        sayResult(app, runProfitForAll(app.bank));
    }

    spacerY(10.0f);
    ImGui::Separator();
    spacerY(6.0f);

    pushTextSize(TEXT_TITLE);
    ImGui::TextUnformatted("last 7 days");
    popTextSize();
    spacerY(6.0f);

    std::vector<DayTotals> days = lastDaysTotals(app.bank, 7);
    std::vector<std::string> labels;
    std::vector<double> inSide;
    std::vector<double> outSide;
    for (int i = 0; i < (int)days.size(); i++) {
        labels.push_back(days[i].date);
        inSide.push_back(days[i].deposits);
        outSide.push_back(days[i].withdrawals);
    }
    barChart(labels, inSide, outSide, 170.0f);

    spacerY(10.0f);
    sectionLabel("where the files are kept");
    dimText("accounts.txt, transactions.txt, loans.txt, admins.txt, requests.txt,");
    dimText("cashtray.txt, counters.txt and audit.txt all live inside the data folder,");
    dimText("and the receipts and reports folders hold the printed slips.");
    endCardPanel();
}

void drawAdminArea(AppState& app) {
    if (app.page == PAGE_ADMIN_DASHBOARD) drawDashboard(app);
    else if (app.page == PAGE_ADMIN_ACCOUNTS) drawAccounts(app);
    else if (app.page == PAGE_ADMIN_OPEN) drawOpenAccount(app);
    else if (app.page == PAGE_ADMIN_COUNTER) drawCounterDesk(app);
    else if (app.page == PAGE_ADMIN_TRANSACTIONS) drawTransactions(app);
    else if (app.page == PAGE_ADMIN_LOANS) drawLoans(app);
    else if (app.page == PAGE_ADMIN_REQUESTS) drawRequests(app);
    else if (app.page == PAGE_ADMIN_ATM) drawAtmTray(app);
    else if (app.page == PAGE_ADMIN_STAFF) drawStaff(app);
    else if (app.page == PAGE_ADMIN_AUDIT) drawAuditLog(app);
    else if (app.page == PAGE_ADMIN_REPORTS) drawReports(app);
}
