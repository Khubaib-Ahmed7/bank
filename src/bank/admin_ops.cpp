// admin_ops.cpp
//
// what this file does:
// this is the real code of the bank administration module. every function has
// the same simple shape, first check the rules, then change the data, then save
// the file and write one line into the audit log. because the saving happens
// inside the function, the program can be closed at any moment and nothing is
// lost, which is the persistence rule from the project sheet.
//
// functions in this file:
//   adminLogin           finds the staff record and checks the password code
//   adminLogout          forgets the signed in username
//   currentAdminIndex    looks the remembered username up in the list
//   openAccount          runs all the field rules then makes the account
//   updateAccountDetails edits only the contact fields of a customer
//   loggedInIsManager    true when the signed in staff member is a manager
//   managerOnly          the one gate every manager only function goes through
//   closeAccount         manager only, refuses while money or a loan is there
//   setAccountFrozen     manager only, switches between active and frozen
//   unlockAccount        manager only, clears the wrong pin lock
//   resetCustomerPin     manager only, makes a new salt and hash for the pin
//   counterDeposit       adds cash at the counter and records the transaction
//   counterWithdraw      pays cash out, a teller is capped at the teller limit
//   createStaff          manager only, adds a new staff login
//   refillAtm            manager only, adds notes into the machine
//   searchAccounts       loops the accounts and keeps the ones that match

#include "bank/admin_ops.h"

#include "core/helpers.h"
#include "core/rules.h"
#include "storage/storage.h"

Result adminLogin(Bank& bank, std::string username, std::string password) {
    if (trim(username) == "") return bad("please enter your username");
    if (password == "") return bad("please enter your password");

    int index = findAdminIndex(bank, username);
    if (index < 0) {
        addAudit(bank, trim(username), "admin", "LOGIN_FAIL",
                 "someone tried to sign in with an unknown username", "Warning");
        return bad("no staff account found with that username");
    }

    if (!checkPin(bank.admins[index].passSalt, bank.admins[index].passHash, password)) {
        addAudit(bank, bank.admins[index].username, "admin", "LOGIN_FAIL",
                 "wrong password entered", "Warning");
        return bad("wrong password, please try again");
    }

    bank.admins[index].lastLogin = nowStamp();
    bank.loggedInAdmin = bank.admins[index].username;
    saveAdmins(bank);

    addAudit(bank, bank.admins[index].username, "admin", "LOGIN", "staff signed in", "Info");
    return good("welcome back " + bank.admins[index].fullName);
}

void adminLogout(Bank& bank) {
    if (bank.loggedInAdmin != "") {
        addAudit(bank, bank.loggedInAdmin, "admin", "LOGOUT", "staff signed out", "Info");
    }
    bank.loggedInAdmin = "";
}

int currentAdminIndex(Bank& bank) {
    if (bank.loggedInAdmin == "") return -1;
    return findAdminIndex(bank, bank.loggedInAdmin);
}

bool loggedInIsManager(Bank& bank) {
    int me = currentAdminIndex(bank);
    if (me < 0) return false;
    return bank.admins[me].role == "Manager";
}

Result managerOnly(Bank& bank, std::string action) {
    if (currentAdminIndex(bank) < 0) return bad("please sign in first");
    if (loggedInIsManager(bank)) return good("");

    // a teller reaching for a manager action is worth writing down, it is
    // exactly the kind of thing the audit log exists for
    addAudit(bank, bank.loggedInAdmin, "admin", "DENIED",
             "a teller tried to " + action, "Warning");
    return bad("only a manager can " + action + ", please ask your manager!");
}

Result openAccount(Bank& bank, NewAccountForm form, std::string& createdAccountNo) {
    if (currentAdminIndex(bank) < 0) return bad("please sign in first");

    // every rule from the project sheet is checked before we create anything
    Result check = checkName(form.name);
    if (!check.ok) return check;

    check = checkCnic(form.cnic);
    if (!check.ok) return check;

    check = checkPhone(form.phone);
    if (!check.ok) return check;

    check = checkEmail(form.email);
    if (!check.ok) return check;

    check = checkAddress(form.address);
    if (!check.ok) return check;

    check = checkAge(form.age);
    if (!check.ok) return check;

    check = checkPinFormat(form.pin);
    if (!check.ok) return check;

    if (form.pin != form.confirmPin) return bad("the two pins do not match");

    // the unique records rule, one open account for one cnic number
    if (cnicAlreadyUsed(bank, trim(form.cnic), "")) {
        return bad("an account already exists for this cnic number");
    }

    double opening = 0;
    check = checkAmount(form.openingDeposit, opening);
    if (!check.ok) return bad("opening deposit: " + check.message);

    double needed = minimumBalance(form.type);
    if (opening < needed) {
        return bad("opening deposit must be at least " + formatMoney(needed) +
                   " for a " + lower(form.type) + " account");
    }

    Account a;
    a.accountNo = newAccountNo(bank);
    a.name = trim(form.name);
    a.cnic = trim(form.cnic);
    a.phone = trim(form.phone);
    a.email = trim(form.email);
    a.address = trim(form.address);
    a.age = form.age;
    a.type = form.type;
    a.status = "Active";
    a.balance = opening;
    a.openedOn = nowStamp();
    a.pinSalt = makeSalt();
    a.pinHash = hashPin(a.pinSalt, form.pin);
    a.wrongPinCount = 0;
    a.withdrawnToday = 0;
    a.withdrawnDate = todayStamp();
    a.lastProfitDate = todayStamp();
    a.lastLogin = "";

    bank.accounts.push_back(a);
    createdAccountNo = a.accountNo;

    addTransaction(bank, (int)bank.accounts.size() - 1, "OpeningBalance", "Counter",
                   opening, "account opened at the counter");

    saveAccounts(bank);
    saveCounters(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "OPEN_ACCOUNT",
             "opened account " + a.accountNo + " for " + a.name, "Info");

    return good("account " + a.accountNo + " created for " + a.name);
}

Result updateAccountDetails(Bank& bank, std::string accountNo, std::string phone,
                            std::string email, std::string address) {
    if (currentAdminIndex(bank) < 0) return bad("please sign in first");

    int index = findAccountIndex(bank, accountNo);
    if (index < 0) return bad("that account number does not exist");
    if (bank.accounts[index].status == "Closed") return bad("this account is closed");

    Result check = checkPhone(phone);
    if (!check.ok) return check;

    check = checkEmail(email);
    if (!check.ok) return check;

    check = checkAddress(address);
    if (!check.ok) return check;

    bank.accounts[index].phone = trim(phone);
    bank.accounts[index].email = trim(email);
    bank.accounts[index].address = trim(address);

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "UPDATE_ACCOUNT",
             "updated the contact details of " + accountNo, "Info");
    return good("details updated for account " + accountNo);
}

Result closeAccount(Bank& bank, std::string accountNo) {
    Result allowed = managerOnly(bank, "close a customer account");
    if (!allowed.ok) return allowed;

    int index = findAccountIndex(bank, accountNo);
    if (index < 0) return bad("that account number does not exist");
    if (bank.accounts[index].status == "Closed") return bad("this account is already closed.");

    // a bank cannot close an account while it still holds customer money
    if (bank.accounts[index].balance > 0) {
        return bad("please pay out the remaining " + formatMoney(bank.accounts[index].balance) +
                   " before closing this account");
    }

    // an unpaid loan must be settled first
    for (int i = 0; i < (int)bank.loans.size(); i++) {
        if (bank.loans[i].accountNo == accountNo && bank.loans[i].status == "Approved" &&
            bank.loans[i].outstanding > 0) {
            return bad("this customer still has an unpaid loan, settle it first");
        }
    }

    bank.accounts[index].status = "Closed";
    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "CLOSE_ACCOUNT",
             "closed account " + accountNo, "Warning");
    return good("account " + accountNo + " is now closed");
}

Result setAccountFrozen(Bank& bank, std::string accountNo, bool freeze) {
    Result allowed = managerOnly(bank, freeze ? "freeze an account" : "unfreeze an account");
    if (!allowed.ok) return allowed;

    int index = findAccountIndex(bank, accountNo);
    if (index < 0) return bad("that account number does not exist");
    if (bank.accounts[index].status == "Closed") return bad("a closed account cannot change status");

    if (freeze) {
        bank.accounts[index].status = "Frozen";
    } else {
        bank.accounts[index].status = "Active";
        bank.accounts[index].wrongPinCount = 0;
    }

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", freeze ? "FREEZE" : "UNFREEZE",
             std::string(freeze ? "froze" : "unfroze") + " account " + accountNo, "Warning");

    if (freeze) return good("account " + accountNo + " is now frozen");
    return good("account " + accountNo + " is active again");
}

Result unlockAccount(Bank& bank, std::string accountNo) {
    Result allowed = managerOnly(bank, "unlock a locked card");
    if (!allowed.ok) return allowed;

    int index = findAccountIndex(bank, accountNo);
    if (index < 0) return bad("that account number does not exist");

    bank.accounts[index].wrongPinCount = 0;
    if (bank.accounts[index].status == "Frozen") bank.accounts[index].status = "Active";

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "UNLOCK",
             "cleared the wrong pin lock on " + accountNo, "Warning");
    return good("account " + accountNo + " is unlocked and active");
}

Result resetCustomerPin(Bank& bank, std::string accountNo, std::string newPin) {
    // a new pin is the keys to the money, so it is a manager decision
    Result allowed = managerOnly(bank, "give a customer a new pin");
    if (!allowed.ok) return allowed;

    int index = findAccountIndex(bank, accountNo);
    if (index < 0) return bad("that account number does not exist");
    if (bank.accounts[index].status == "Closed") return bad("this account is closed");

    Result check = checkPinFormat(newPin);
    if (!check.ok) return check;

    bank.accounts[index].pinSalt = makeSalt();
    bank.accounts[index].pinHash = hashPin(bank.accounts[index].pinSalt, newPin);
    bank.accounts[index].wrongPinCount = 0;
    if (bank.accounts[index].status == "Frozen") bank.accounts[index].status = "Active";

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "RESET_PIN",
             "issued a new pin for " + accountNo, "Alert");
    return good("new pin set for account " + accountNo);
}

Result counterDeposit(Bank& bank, std::string accountNo, std::string typedAmount) {
    if (currentAdminIndex(bank) < 0) return bad("please sign in first.");

    int index = findAccountIndex(bank, accountNo);
    if (index < 0) return bad("that account number does not exist!");
    if (!isAccountUsable(bank.accounts[index])) {
        return bad("this account is " + lower(bank.accounts[index].status) +
                   " so money cannot move");
    }

    double amount = 0;
    Result check = checkAmount(typedAmount, amount);
    if (!check.ok) return check;

    bank.accounts[index].balance = bank.accounts[index].balance + amount;
    addTransaction(bank, index, "Deposit", "Counter", amount,
                   "counter deposit by " + bank.loggedInAdmin);

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "DEPOSIT",
             formatMoney(amount) + " into " + accountNo, "Info");
    return good(formatMoney(amount) + " deposited, new balance is " +
                formatMoney(bank.accounts[index].balance));
}

Result counterWithdraw(Bank& bank, std::string accountNo, std::string typedAmount) {
    if (currentAdminIndex(bank) < 0) return bad("please sign in first");

    int index = findAccountIndex(bank, accountNo);
    if (index < 0) return bad("that account number does not exist");
    if (!isAccountUsable(bank.accounts[index])) {
        return bad("this account is " + lower(bank.accounts[index].status) +
                   " so money cannot move");
    }

    double amount = 0;
    Result check = checkAmount(typedAmount, amount);
    if (!check.ok) return check;

    // a teller may only hand over so much cash in one go, a bigger payout has
    // to be done by the manager
    if (!loggedInIsManager(bank) && amount > tellerCashLimit()) {
        addAudit(bank, bank.loggedInAdmin, "admin", "DENIED",
                 "a teller tried to pay out " + formatMoney(amount) + " over the counter",
                 "Warning");
        return bad("a teller can only pay out " + formatMoney(tellerCashLimit()) +
                   " at a time, please ask your manager for a bigger amount");
    }

    double keep = minimumBalance(bank.accounts[index].type);
    double spendable = bank.accounts[index].balance - keep;
    if (spendable < 0) spendable = 0;

    if (amount > spendable) {
        return bad("only " + formatMoney(spendable) + " can be taken out because " +
                   formatMoney(keep) + " must stay in the account");
    }

    bank.accounts[index].balance = bank.accounts[index].balance - amount;
    addTransaction(bank, index, "Withdraw", "Counter", amount,
                   "counter withdrawal by " + bank.loggedInAdmin);

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "WITHDRAW",
             formatMoney(amount) + " out of " + accountNo, "Info");
    return good(formatMoney(amount) + " paid out, new balance is " +
                formatMoney(bank.accounts[index].balance));
}

Result createStaff(Bank& bank, std::string username, std::string fullName,
                   std::string password, std::string role) {
    Result allowed = managerOnly(bank, "add a new staff login");
    if (!allowed.ok) return allowed;

    std::string cleanUser = lower(trim(username));
    if ((int)cleanUser.size() < 3) return bad("username must be at least 3 characters");
    if ((int)password.size() < 6) return bad("password must be at least 6 characters");

    Result check = checkName(fullName);
    if (!check.ok) return check;

    if (findAdminIndex(bank, cleanUser) >= 0) return bad("that username is already taken");

    Admin a;
    a.username = cleanUser;
    a.fullName = trim(fullName);
    a.passSalt = makeSalt();
    a.passHash = hashPin(a.passSalt, password);
    a.role = role;
    a.createdOn = nowStamp();
    a.lastLogin = "";
    bank.admins.push_back(a);

    saveAdmins(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "CREATE_STAFF",
             "added staff " + cleanUser + " as a " + lower(role), "Alert");
    return good("staff member " + cleanUser + " can now sign in");
}

Result refillAtm(Bank& bank, int noteValue, int howMany) {
    Result allowed = managerOnly(bank, "refill the atm");
    if (!allowed.ok) return allowed;
    if (howMany <= 0) return bad("please enter how many notes to add");
    if (howMany > 5000) return bad("that is too many notes for one refill");

    for (int i = 0; i < NOTE_KINDS; i++) {
        if (NOTE_VALUES[i] == noteValue) bank.cash.counts[i] = bank.cash.counts[i] + howMany;
    }

    double total = 0;
    for (int i = 0; i < NOTE_KINDS; i++) total = total + NOTE_VALUES[i] * bank.cash.counts[i];

    saveCashTray(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "REFILL_ATM",
             "added " + std::to_string(howMany) + " notes of " + std::to_string(noteValue), "Info");
    return good("atm refilled, it now holds " + formatMoney(total));
}

std::vector<Account> searchAccounts(Bank& bank, AccountFilter filter) {
    std::vector<Account> found;
    std::string needle = trim(filter.text);

    for (int i = 0; i < (int)bank.accounts.size(); i++) {
        Account a = bank.accounts[i];

        // the status tick boxes work together, if none is ticked we show all
        bool statusAsked = filter.onlyActive || filter.onlyFrozen || filter.onlyClosed;
        if (statusAsked) {
            bool statusMatch = (filter.onlyActive && a.status == "Active") ||
                               (filter.onlyFrozen && a.status == "Frozen") ||
                               (filter.onlyClosed && a.status == "Closed");
            if (!statusMatch) continue;
        }

        bool typeAsked = filter.onlySavings || filter.onlyCurrent;
        if (typeAsked) {
            bool typeMatch = (filter.onlySavings && a.type == "Savings") ||
                             (filter.onlyCurrent && a.type == "Current");
            if (!typeMatch) continue;
        }

        if (needle != "") {
            bool textMatch = hasTextNoCase(a.name, needle) || hasText(a.accountNo, needle) ||
                             hasText(a.cnic, needle) || hasText(a.phone, needle);
            if (!textMatch) continue;
        }

        found.push_back(a);
    }
    return found;
}
