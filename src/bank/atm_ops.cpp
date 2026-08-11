// atm_ops.cpp
//
// what this file does:
// this is the real code of the atm customer module. the withdrawal function is
// the most important one because it has to pass five checks in a row, the
// account must be active, the amount must be a number the machine can make, the
// minimum balance must stay in the account, the daily limit must not be crossed
// and the machine must really hold those notes.
//
// functions in this file:
//   atmLogin             checks the pin and locks the card after three tries
//   atmLogout            forgets the signed in account number
//   currentAccountIndex  finds the signed in customer in the list
//   resetDailyIfNewDay   sets the daily total back to zero on a new date
//   remainingDailyLimit  daily limit minus what has already gone out today
//   spendableBalance     balance minus the minimum balance of that account type
//   totalCashInAtm       adds note value times note count for all four notes
//   planNotes            greedy loop that picks the biggest notes first
//   canAtmPay            checks the plan really covers the whole amount
//   atmWithdraw          all five checks then the notes and the receipt
//   atmDeposit           adds the money and puts the notes into the machine
//   startTransfer        checks both accounts and makes an otp for big amounts
//   confirmTransfer      checks the otp then moves the money between accounts
//   cancelTransfer       clears the waiting transfer and the otp
//   otpSecondsLeft       compares the clock with the time the otp was made
//   otpTriesLeft         three tries minus the wrong ones so far
//   changeCustomerPin    checks the old pin then saves a new salt and hash
//   miniStatement        walks the list backwards and keeps the newest rows
//   searchHistory        keeps only the rows that pass all the filters

#include "bank/atm_ops.h"

#include <ctime>

#include "core/helpers.h"
#include "bank/receipt.h"
#include "core/rules.h"
#include "storage/storage.h"

// how many wrong pins are allowed before the card is blocked
static const int MAX_WRONG_PINS = 3;

// how long a one time password stays valid, and how many tries it allows
static const int OTP_SECONDS = 120;
static const int OTP_MAX_TRIES = 3;

Result atmLogin(Bank& bank, std::string accountNo, std::string pin) {
    std::string cleanNo = trim(accountNo);
    if (cleanNo == "") return bad("please enter your account number");
    if (pin == "") return bad("please enter your pin");

    int index = findAccountIndex(bank, cleanNo);
    if (index < 0) {
        addAudit(bank, cleanNo, "customer", "LOGIN_FAIL",
                 "someone tried an account number that does not exist", "Warning");
        return bad("no account found with that number");
    }

    if (bank.accounts[index].status == "Closed") {
        return bad("this account is closed, please visit the bank");
    }

    if (bank.accounts[index].status == "Frozen") {
        return bad("this account is frozen, please visit the bank to unlock it");
    }

    if (!checkPin(bank.accounts[index].pinSalt, bank.accounts[index].pinHash, pin)) {
        bank.accounts[index].wrongPinCount = bank.accounts[index].wrongPinCount + 1;

        // this is the automatic locking bonus feature, three wrong pins and the
        // card is blocked until a staff member unlocks it
        if (bank.accounts[index].wrongPinCount >= MAX_WRONG_PINS) {
            bank.accounts[index].status = "Frozen";
            saveAccounts(bank);
            addAudit(bank, cleanNo, "customer", "AUTO_LOCK",
                     "account frozen after 3 wrong pins", "Alert");
            return bad("wrong pin 3 times, this account is now locked");
        }

        int left = MAX_WRONG_PINS - bank.accounts[index].wrongPinCount;
        saveAccounts(bank);
        addAudit(bank, cleanNo, "customer", "PIN_FAIL",
                 "wrong pin entered at the atm", "Warning");
        return bad("wrong pin, you have " + std::to_string(left) + " tries left");
    }

    // the pin was correct so we clear the counter and start the session
    bank.accounts[index].wrongPinCount = 0;
    bank.accounts[index].lastLogin = nowStamp();
    bank.loggedInAccount = cleanNo;
    resetDailyIfNewDay(bank, index);
    saveAccounts(bank);

    addAudit(bank, cleanNo, "customer", "LOGIN", "customer signed in at the atm", "Info");
    return good("welcome " + bank.accounts[index].name);
}

void atmLogout(Bank& bank) {
    if (bank.loggedInAccount != "") {
        addAudit(bank, bank.loggedInAccount, "customer", "LOGOUT",
                 "customer signed out of the atm", "Info");
    }
    bank.loggedInAccount = "";
    cancelTransfer(bank);
    bank.lastNotes.clear();
    bank.lastReceiptPath = "";
}

int currentAccountIndex(Bank& bank) {
    if (bank.loggedInAccount == "") return -1;
    return findAccountIndex(bank, bank.loggedInAccount);
}

void resetDailyIfNewDay(Bank& bank, int accountIndex) {
    if (accountIndex < 0) return;

    // if the saved date is not today then a new day has started and the
    // customer gets a fresh daily limit
    if (bank.accounts[accountIndex].withdrawnDate != todayStamp()) {
        bank.accounts[accountIndex].withdrawnDate = todayStamp();
        bank.accounts[accountIndex].withdrawnToday = 0;
    }
}

double remainingDailyLimit(Bank& bank, int accountIndex) {
    if (accountIndex < 0) return 0;
    resetDailyIfNewDay(bank, accountIndex);

    double left = dailyLimit(bank.accounts[accountIndex].type) -
                  bank.accounts[accountIndex].withdrawnToday;
    if (left < 0) left = 0;
    return left;
}

double spendableBalance(Bank& bank, int accountIndex) {
    if (accountIndex < 0) return 0;

    double left = bank.accounts[accountIndex].balance -
                  minimumBalance(bank.accounts[accountIndex].type);
    if (left < 0) left = 0;
    return left;
}

double totalCashInAtm(Bank& bank) {
    double total = 0;
    for (int i = 0; i < NOTE_KINDS; i++) {
        total = total + (double)NOTE_VALUES[i] * bank.cash.counts[i];
    }
    return total;
}

std::vector<NotePlan> planNotes(Bank& bank, double amount) {
    std::vector<NotePlan> plan;
    long left = (long)(amount + 0.5);

    // the greedy method, always try the biggest note first and then go smaller,
    // this is how a real cash machine picks the notes
    for (int i = 0; i < NOTE_KINDS; i++) {
        long value = NOTE_VALUES[i];
        long wanted = left / value;

        // we can only use the notes the machine really holds
        if (wanted > bank.cash.counts[i]) wanted = bank.cash.counts[i];

        if (wanted > 0) {
            NotePlan row;
            row.noteValue = NOTE_VALUES[i];
            row.count = (int)wanted;
            plan.push_back(row);
            left = left - wanted * value;
        }
    }
    return plan;
}

bool canAtmPay(Bank& bank, double amount) {
    long rupees = (long)(amount + 0.5);
    // the smallest note is 100 so the amount must be a whole hundred
    if (rupees % 100 != 0) return false;

    std::vector<NotePlan> plan = planNotes(bank, amount);
    long covered = 0;
    for (int i = 0; i < (int)plan.size(); i++) {
        covered = covered + (long)plan[i].noteValue * plan[i].count;
    }
    return covered == rupees;
}

Result atmWithdraw(Bank& bank, std::string typedAmount) {
    int index = currentAccountIndex(bank);
    if (index < 0) return bad("please sign in first");
    if (!isAccountUsable(bank.accounts[index])) return bad("this account cannot be used right now");

    double amount = 0;
    Result check = checkAmount(typedAmount, amount);
    if (!check.ok) return check;

    // check one, the machine can only give notes of 100 and above
    long rupees = (long)(amount + 0.5);
    if (rupees % 100 != 0) return bad("please enter an amount in multiples of 100");

    // check two, the minimum balance must stay inside the account
    double spendable = spendableBalance(bank, index);
    if (amount > spendable) {
        return bad("only " + formatMoney(spendable) + " can be taken out because " +
                   formatMoney(minimumBalance(bank.accounts[index].type)) +
                   " must stay in the account");
    }

    // check three, the daily withdrawal limit
    double dailyLeft = remainingDailyLimit(bank, index);
    if (amount > dailyLeft) {
        return bad("your daily limit is " + formatMoney(dailyLimit(bank.accounts[index].type)) +
                   " and only " + formatMoney(dailyLeft) + " is left for today");
    }

    // check four, the machine must really hold the right notes
    if (!canAtmPay(bank, amount)) {
        return bad("the machine cannot make that exact amount, please try another one");
    }

    // every check passed so now we take the notes out of the tray
    std::vector<NotePlan> given = planNotes(bank, amount);
    for (int i = 0; i < (int)given.size(); i++) {
        for (int j = 0; j < NOTE_KINDS; j++) {
            if (NOTE_VALUES[j] == given[i].noteValue) {
                bank.cash.counts[j] = bank.cash.counts[j] - given[i].count;
            }
        }
    }

    bank.accounts[index].balance = bank.accounts[index].balance - amount;
    bank.accounts[index].withdrawnToday = bank.accounts[index].withdrawnToday + amount;
    bank.lastNotes = given;

    Transaction t = addTransaction(bank, index, "Withdraw", "Atm", amount, "cash withdrawal");
    bank.lastReceiptPath = writeReceiptFile(bank.folder + "/receipts", bank.accounts[index], t, given);

    saveAccounts(bank);
    saveCashTray(bank);
    addAudit(bank, bank.loggedInAccount, "customer", "ATM_WITHDRAW",
             formatMoney(amount) + " taken from the atm", "Info");

    return good(formatMoney(amount) + " dispensed, your balance is now " +
                formatMoney(bank.accounts[index].balance));
}

Result atmDeposit(Bank& bank, std::string typedAmount) {
    int index = currentAccountIndex(bank);
    if (index < 0) return bad("please sign in first");
    if (!isAccountUsable(bank.accounts[index])) return bad("this account cannot be used right now");

    double amount = 0;
    Result check = checkAmount(typedAmount, amount);
    if (!check.ok) return check;

    long rupees = (long)(amount + 0.5);
    if (rupees % 100 != 0) return bad("the machine only takes notes, use multiples of 100");
    if (amount > 500000) return bad("that is more than one deposit can take, please visit the bank");

    // the cash the customer puts in goes into the machine tray as notes
    long left = rupees;
    for (int i = 0; i < NOTE_KINDS; i++) {
        long many = left / NOTE_VALUES[i];
        bank.cash.counts[i] = bank.cash.counts[i] + (int)many;
        left = left - many * NOTE_VALUES[i];
    }

    bank.accounts[index].balance = bank.accounts[index].balance + amount;
    bank.lastNotes.clear();

    Transaction t = addTransaction(bank, index, "Deposit", "Atm", amount, "cash deposit at the atm");
    std::vector<NotePlan> noNotes;
    bank.lastReceiptPath = writeReceiptFile(bank.folder + "/receipts", bank.accounts[index], t, noNotes);

    saveAccounts(bank);
    saveCashTray(bank);
    addAudit(bank, bank.loggedInAccount, "customer", "ATM_DEPOSIT",
             formatMoney(amount) + " put into the atm", "Info");

    return good(formatMoney(amount) + " deposited, your balance is now " +
                formatMoney(bank.accounts[index].balance));
}

Result startTransfer(Bank& bank, std::string toAccountNo, std::string typedAmount,
                     std::string note, bool& otpNeeded) {
    otpNeeded = false;

    int fromIndex = currentAccountIndex(bank);
    if (fromIndex < 0) return bad("please sign in first");
    if (!isAccountUsable(bank.accounts[fromIndex])) return bad("this account cannot be used right now");

    std::string cleanTo = trim(toAccountNo);
    if (cleanTo == "") return bad("please enter the account number to send to");
    if (cleanTo == bank.accounts[fromIndex].accountNo) {
        return bad("you cannot transfer money to your own account");
    }

    int toIndex = findAccountIndex(bank, cleanTo);
    if (toIndex < 0) return bad("no account found with that number");
    if (!isAccountUsable(bank.accounts[toIndex])) {
        return bad("the receiving account is " + lower(bank.accounts[toIndex].status) +
                   " so it cannot take money");
    }

    double amount = 0;
    Result check = checkAmount(typedAmount, amount);
    if (!check.ok) return check;

    double spendable = spendableBalance(bank, fromIndex);
    if (amount > spendable) {
        return bad("only " + formatMoney(spendable) + " can be sent because " +
                   formatMoney(minimumBalance(bank.accounts[fromIndex].type)) +
                   " must stay in your account");
    }

    // we remember the transfer while the customer types the code
    bank.otpToAccount = cleanTo;
    bank.otpAmount = amount;
    bank.otpNote = trim(note);
    bank.otpWrongTries = 0;

    // a big transfer needs a one time password, this is a bonus feature
    if (amount > otpLimit()) {
        otpNeeded = true;
        bank.otpCode = randomDigits(6);
        bank.otpIssuedAt = (long)time(0);

        addAudit(bank, bank.loggedInAccount, "customer", "OTP_SENT",
                 "a code was made for a transfer of " + formatMoney(amount), "Warning");
        return good("this transfer is above " + formatMoney(otpLimit()) +
                    " so please enter the code shown on the screen");
    }

    // a small transfer does not need a code, so we do it straight away
    bank.otpCode = "";
    return confirmTransfer(bank, "");
}

Result confirmTransfer(Bank& bank, std::string typedOtp) {
    int fromIndex = currentAccountIndex(bank);
    if (fromIndex < 0) return bad("please sign in first");
    if (bank.otpToAccount == "") return bad("there is no transfer waiting");

    // when a code was made we must check it before the money moves
    if (bank.otpCode != "") {
        if (otpSecondsLeft(bank) <= 0) {
            cancelTransfer(bank);
            return bad("the code has expired, please start the transfer again");
        }

        if (trim(typedOtp) != bank.otpCode) {
            bank.otpWrongTries = bank.otpWrongTries + 1;

            if (bank.otpWrongTries >= OTP_MAX_TRIES) {
                addAudit(bank, bank.loggedInAccount, "customer", "OTP_BLOCKED",
                         "the transfer was cancelled after 3 wrong codes", "Alert");
                cancelTransfer(bank);
                return bad("wrong code 3 times, the transfer has been cancelled");
            }

            int left = OTP_MAX_TRIES - bank.otpWrongTries;
            return bad("wrong code, you have " + std::to_string(left) + " tries left");
        }
    }

    int toIndex = findAccountIndex(bank, bank.otpToAccount);
    if (toIndex < 0) {
        cancelTransfer(bank);
        return bad("the receiving account could not be found any more");
    }

    double amount = bank.otpAmount;
    std::string extra = bank.otpNote;

    // check the money is still there, someone may have used the account since
    if (amount > spendableBalance(bank, fromIndex)) {
        cancelTransfer(bank);
        return bad("your balance changed, please start the transfer again");
    }

    std::string toName = bank.accounts[toIndex].name;
    std::string fromName = bank.accounts[fromIndex].name;
    std::string toNo = bank.accounts[toIndex].accountNo;
    std::string fromNo = bank.accounts[fromIndex].accountNo;

    // the money leaves one account and arrives in the other, and both sides get
    // their own transaction row so each statement makes sense on its own
    bank.accounts[fromIndex].balance = bank.accounts[fromIndex].balance - amount;
    Transaction outRow = addTransaction(bank, fromIndex, "TransferOut", "Atm", amount,
                                        "sent to " + toNo + " " + toName + " " + extra);

    bank.accounts[toIndex].balance = bank.accounts[toIndex].balance + amount;
    addTransaction(bank, toIndex, "TransferIn", "System", amount,
                   "received from " + fromNo + " " + fromName + " " + extra);

    bank.lastNotes.clear();
    std::vector<NotePlan> noNotes;
    bank.lastReceiptPath = writeReceiptFile(bank.folder + "/receipts", bank.accounts[fromIndex],
                                            outRow, noNotes);

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAccount, "customer", "TRANSFER",
             formatMoney(amount) + " sent from " + fromNo + " to " + toNo, "Info");

    cancelTransfer(bank);
    return good(formatMoney(amount) + " sent to " + toName + ", your balance is now " +
                formatMoney(bank.accounts[fromIndex].balance));
}

void cancelTransfer(Bank& bank) {
    bank.otpCode = "";
    bank.otpToAccount = "";
    bank.otpNote = "";
    bank.otpAmount = 0;
    bank.otpIssuedAt = 0;
    bank.otpWrongTries = 0;
}

int otpSecondsLeft(Bank& bank) {
    if (bank.otpCode == "") return 0;

    long now = (long)time(0);
    int used = (int)(now - bank.otpIssuedAt);
    int left = OTP_SECONDS - used;
    if (left < 0) left = 0;
    return left;
}

int otpTriesLeft(Bank& bank) {
    int left = OTP_MAX_TRIES - bank.otpWrongTries;
    if (left < 0) left = 0;
    return left;
}

Result changeCustomerPin(Bank& bank, std::string oldPin, std::string newPin,
                         std::string confirmPin) {
    int index = currentAccountIndex(bank);
    if (index < 0) return bad("please sign in first");

    if (!checkPin(bank.accounts[index].pinSalt, bank.accounts[index].pinHash, oldPin)) {
        addAudit(bank, bank.loggedInAccount, "customer", "PIN_CHANGE_FAIL",
                 "wrong old pin entered while changing the pin", "Warning");
        return bad("your old pin is not correct");
    }

    Result check = checkPinFormat(newPin);
    if (!check.ok) return check;

    if (newPin != confirmPin) return bad("the two new pins do not match");
    if (newPin == oldPin) return bad("the new pin must be different from the old one");

    bank.accounts[index].pinSalt = makeSalt();
    bank.accounts[index].pinHash = hashPin(bank.accounts[index].pinSalt, newPin);

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAccount, "customer", "PIN_CHANGE",
             "the customer changed their pin", "Alert");
    return good("your pin has been changed, please remember the new one");
}

std::vector<Transaction> miniStatement(Bank& bank, std::string accountNo, int howMany) {
    std::vector<Transaction> rows;

    // we walk the list backwards because the newest rows are at the end
    for (int i = (int)bank.transactions.size() - 1; i >= 0; i--) {
        if (bank.transactions[i].accountNo != accountNo) continue;
        rows.push_back(bank.transactions[i]);
        if ((int)rows.size() >= howMany) break;
    }
    return rows;
}

std::vector<Transaction> searchHistory(Bank& bank, std::string accountNo, HistoryFilter filter) {
    std::vector<Transaction> rows;
    std::string needle = trim(filter.text);

    for (int i = (int)bank.transactions.size() - 1; i >= 0; i--) {
        Transaction t = bank.transactions[i];
        if (t.accountNo != accountNo) continue;

        // the credit and debit tick boxes, if none is ticked we show both
        bool sideAsked = filter.onlyCredits || filter.onlyDebits;
        if (sideAsked) {
            bool credit = isCreditType(t.type);
            if (filter.onlyCredits && !credit) continue;
            if (filter.onlyDebits && credit) continue;
        }

        // the date boxes, a text compare works because our dates are yyyy mm dd
        std::string day = dateOnly(t.stamp);
        if (filter.fromDate != "" && day < filter.fromDate) continue;
        if (filter.toDate != "" && day > filter.toDate) continue;

        if (needle != "") {
            bool textMatch = hasTextNoCase(t.type, needle) || hasTextNoCase(t.note, needle) ||
                             hasText(t.id, needle);
            if (!textMatch) continue;
        }

        rows.push_back(t);
    }
    return rows;
}
