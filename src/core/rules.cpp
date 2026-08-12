// rules.cpp
//
// what this file does:
// this is the real code of every business rule. each function is kept very short
// on purpose, so in viva we can point at one function and read out exactly which
// rule of the bank it is protecting.
//
// functions in this file:
//   good             fills the answer structure with true
//   bad              fills the answer structure with false and the reason
//   checkName        length check plus a loop that allows letters and spaces
//   checkCnic        length 13 and every character a digit
//   checkPhone       length 11, all digits, and the first two digits are 03
//   checkEmail       must have one at sign with text before and a dot after
//   checkAddress     must be between 5 and 80 characters
//   checkAge         must be between 18 and 120
//   checkPinFormat   length 4, all digits, and blocks the easy pins
//   checkAmount      reads the typed text and checks it is above zero
//   minimumBalance   savings keeps 500 rupees, current keeps 1000
//   dailyLimit       savings can take 25000 a day, current can take 50000
//   isAccountUsable  compares the status text with the word Active
//   otpLimit         returns fifty thousand rupees
//   isCreditType     lists the transaction types that add money

#include "core/rules.h"

#include <cctype>

#include "core/helpers.h"

Result good(std::string message) {
    Result r;
    r.ok = true;
    r.message = message;
    return r;
}

Result bad(std::string message) {
    Result r;
    r.ok = false;
    r.message = message;
    return r;
}

Result checkName(std::string value) {
    std::string clean = trim(value);
    if ((int)clean.size() < 3) return bad("name must be at least 3 letters long");
    if ((int)clean.size() > 40) return bad("name is too long, keep it under 40 letters");

    for (int i = 0; i < (int)clean.size(); i++) {
        char c = clean[i];
        bool letter = isalpha((unsigned char)c) != 0;
        bool spacer = (c == ' ' || c == '.');
        if (!letter && !spacer) return bad("name can only contain letters and spaces");
    }
    return good("");
}

Result checkCnic(std::string value) {
    std::string clean = trim(value);
    if (!isAllDigits(clean)) return bad("cnic must contain digits only, no dashes");
    if ((int)clean.size() != 13) return bad("cnic must be exactly 13 digits");
    return good("");
}

Result checkPhone(std::string value) {
    std::string clean = trim(value);
    if (!isAllDigits(clean)) return bad("phone number must contain digits only");
    if ((int)clean.size() != 11) return bad("phone number must be exactly 11 digits");
    if (clean.substr(0, 2) != "03") return bad("phone number should start with 03");
    return good("");
}

Result checkEmail(std::string value) {
    std::string clean = trim(value);
    if (clean == "") return good("");  // email is optional in our bank

    int at = (int)clean.find('@');
    if (at < 0) return bad("email must contain an at sign");
    if (at == 0) return bad("email needs a name before the at sign");

    int dot = (int)clean.find('.', at);
    if (dot < 0) return bad("email needs a dot after the at sign");
    if (dot + 1 >= (int)clean.size()) return bad("email is missing the part after the dot");
    return good("");
}

Result checkAddress(std::string value) {
    std::string clean = trim(value);
    if ((int)clean.size() < 5) return bad("address looks too short, please write more");
    if ((int)clean.size() > 80) return bad("address is too long, keep it under 80 characters");
    return good("");
}

Result checkAge(int value) {
    if (value < 18) return bad("customer must be at least 18 years old");
    if (value > 120) return bad("that age does not look real");
    return good("");
}

Result checkPinFormat(std::string value) {
    if (!isAllDigits(value)) return bad("pin must contain digits only");
    if ((int)value.size() != 4) return bad("pin must be exactly 4 digits");

    // these are the pins that everybody guesses first so we do not allow them
    if (value == "1234" || value == "4321" || value == "1122" || value == "1212") {
        return bad("that pin is too easy, please choose another one");
    }

    // a pin where all four digits are the same, like 7777, is also weak
    bool allSame = true;
    for (int i = 1; i < (int)value.size(); i++) {
        if (value[i] != value[0]) allSame = false;
    }
    if (allSame) return bad("pin cannot be the same digit four times");

    return good("");
}

Result checkAmount(std::string typed, double& out) {
    std::string clean = trim(typed);
    if (clean == "") return bad("please enter an amount");
    if (!readMoney(clean, out)) return bad("amount must be a plain number like 1500 or 1500.50");
    if (out <= 0) return bad("amount must be greater than zero");
    return good("");
}

double minimumBalance(std::string accountType) {
    // a current account is used for business so the bank asks for more float
    if (accountType == "Current") return 1000.0;
    return 500.0;
}

double dailyLimit(std::string accountType) {
    if (accountType == "Current") return 50000.0;
    return 25000.0;
}

bool isAccountUsable(Account a) {
    return a.status == "Active";
}

double otpLimit() {
    return 50000.0;
}

double tellerCashLimit() {
    // a real bank does not let a junior counter clerk hand over any amount they
    // like, anything bigger has to be signed off by the manager
    return 50000.0;
}

bool isCreditType(std::string transactionType) {
    return transactionType == "Deposit" || transactionType == "TransferIn" ||
           transactionType == "ProfitCredit" || transactionType == "LoanDisbursed" ||
           transactionType == "OpeningBalance";
}
