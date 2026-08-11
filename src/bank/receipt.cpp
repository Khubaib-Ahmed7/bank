// receipt.cpp
//
// what this file does:
// this is the real code that draws a paper style receipt using only plain text.
// every line is kept the same width so the slip looks tidy when it is opened in
// notepad, and the padRight helper does all the lining up for us.
//
// functions in this file:
//   dividerLine        makes a full width line of one character
//   centredLine        puts spaces in front so the text sits in the middle
//   labelLine          prints a label on the left and a value on the right
//   typeInWords        turns a saved type word into friendly english
//   buildReceiptText   header, customer details, amount, notes and footer
//   buildStatementText header plus one short line for each transaction
//   writeReceiptFile   builds the receipt and saves it with a unique file name
//   writeStatementFile builds the statement and saves it with a file name

#include "bank/receipt.h"

#include "core/helpers.h"
#include "core/rules.h"
#include "storage/storage.h"

// our printed slip is 46 characters wide, like a real till printer
static const int SLIP_WIDTH = 46;

static std::string dividerLine(char fill) {
    std::string line = "";
    for (int i = 0; i < SLIP_WIDTH; i++) line = line + fill;
    return line + "\n";
}

static std::string centredLine(std::string text) {
    int pad = (SLIP_WIDTH - (int)text.size()) / 2;
    if (pad < 0) pad = 0;

    std::string line = "";
    for (int i = 0; i < pad; i++) line = line + " ";
    return line + text + "\n";
}

static std::string labelLine(std::string label, std::string value) {
    // the label takes the left 18 characters and the value fills the rest
    return padRight(label, 18) + value + "\n";
}

std::string typeInWords(std::string type) {
    if (type == "Deposit") return "cash deposit";
    if (type == "Withdraw") return "cash withdrawal";
    if (type == "TransferOut") return "transfer sent";
    if (type == "TransferIn") return "transfer received";
    if (type == "ProfitCredit") return "profit credit";
    if (type == "LoanDisbursed") return "loan paid out";
    if (type == "LoanRepayment") return "loan repayment";
    if (type == "OpeningBalance") return "opening balance";
    return lower(type);
}

std::string buildReceiptText(Account a, Transaction t, std::vector<NotePlan> notes) {
    std::string slip = "";

    slip = slip + dividerLine('=');
    slip = slip + centredLine("NOVA BANK LIMITED");
    slip = slip + centredLine("customer transaction receipt");
    slip = slip + dividerLine('=');

    slip = slip + labelLine("receipt no", t.id);
    slip = slip + labelLine("date and time", prettyStamp(t.stamp));
    slip = slip + labelLine("channel", t.channel);
    slip = slip + dividerLine('-');

    slip = slip + labelLine("account name", a.name);
    slip = slip + labelLine("account no", a.accountNo);
    slip = slip + labelLine("account type", a.type);
    slip = slip + dividerLine('-');

    slip = slip + labelLine("transaction", typeInWords(t.type));
    slip = slip + labelLine("amount", formatMoney(t.amount));
    slip = slip + labelLine("balance after", formatMoney(t.balanceAfter));
    if (t.note != "") slip = slip + labelLine("note", t.note);

    // when the atm handed out cash we also print which notes it gave
    if (notes.size() > 0) {
        slip = slip + dividerLine('-');
        slip = slip + centredLine("notes dispensed");
        for (int i = 0; i < (int)notes.size(); i++) {
            std::string left = "  " + std::to_string(notes[i].noteValue) + " x " +
                               std::to_string(notes[i].count);
            double value = (double)notes[i].noteValue * notes[i].count;
            slip = slip + labelLine(left, formatMoney(value));
        }
    }

    slip = slip + dividerLine('=');
    slip = slip + centredLine("thank you for banking with us");
    slip = slip + centredLine("please keep this slip safe");
    slip = slip + dividerLine('=');
    return slip;
}

std::string buildStatementText(Account a, std::vector<Transaction> rows) {
    std::string slip = "";

    slip = slip + dividerLine('=');
    slip = slip + centredLine("NOVA BANK LIMITED");
    slip = slip + centredLine("mini statement");
    slip = slip + dividerLine('=');

    slip = slip + labelLine("account name", a.name);
    slip = slip + labelLine("account no", a.accountNo);
    slip = slip + labelLine("printed on", prettyStamp(nowStamp()));
    slip = slip + labelLine("balance now", formatMoney(a.balance));
    slip = slip + dividerLine('-');

    if (rows.size() == 0) slip = slip + centredLine("no transactions to show");

    for (int i = 0; i < (int)rows.size(); i++) {
        // one short line for each transaction so the slip does not get too long
        std::string sign = "-";
        if (isCreditType(rows[i].type)) sign = "+";

        slip = slip + padRight(dateOnly(rows[i].stamp), 12);
        slip = slip + padRight(typeInWords(rows[i].type), 18);
        slip = slip + sign + formatMoney(rows[i].amount) + "\n";
    }

    slip = slip + dividerLine('=');
    slip = slip + centredLine("end of statement");
    slip = slip + dividerLine('=');
    return slip;
}

std::string writeReceiptFile(std::string folder, Account a, Transaction t,
                             std::vector<NotePlan> notes) {
    makeFolder(folder);

    std::string path = folder + "/receipt_" + t.id + "_" + fileStamp() + ".txt";
    if (!writeTextFile(path, buildReceiptText(a, t, notes))) return "";
    return path;
}

std::string writeStatementFile(std::string folder, Account a, std::vector<Transaction> rows) {
    makeFolder(folder);

    std::string path = folder + "/statement_" + a.accountNo + "_" + fileStamp() + ".txt";
    if (!writeTextFile(path, buildStatementText(a, rows))) return "";
    return path;
}
