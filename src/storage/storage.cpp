// storage.cpp
//
// what this file does:
// this is the real code of the file handling. it uses ifstream and ofstream from
// the standard library, which is the file handling topic our project sheet asked
// us to show. each record is saved as one line with the pipe character between
// the fields, and a comment line at the top of the file explains the order.
//
// functions in this file:
//   fileExists         tries to open the file and reports if it worked
//   readFileLines      loops with getline and keeps only the real record lines
//   writeFileLines     prints the header note and then every line
//   appendFileLine     opens the file in append mode and adds one line
//   writeTextFile      dumps a whole text into a file
//   accountToLine      puts the 18 account fields into one line
//   lineToAccount      splits that line and fills an account
//   transactionToLine  puts the 8 transaction fields into one line
//   lineToTransaction  splits that line and fills a transaction
//   loanToLine         puts the 11 loan fields into one line
//   lineToLoan         splits that line and fills a loan
//   adminToLine        puts the 7 staff fields into one line
//   lineToAdmin        splits that line and fills a staff member
//   auditToLine        puts the 7 audit fields into one line
//   lineToAudit        splits that line and fills an audit entry
//   requestToLine      puts the 10 help request fields into one line
//   lineToRequest      splits that line and fills a help request
//   loadBank           makes the folders then reads every data file
//   saveEverything     calls all the save functions one by one
//   saveAccounts       writes accounts.txt
//   saveTransactions   writes transactions.txt
//   saveLoans          writes loans.txt
//   saveAdmins         writes admins.txt
//   saveRequests       writes requests.txt
//   saveCashTray       writes cashtray.txt
//   saveCounters       writes counters.txt
//   findAccountIndex   simple loop that compares the account numbers
//   findAdminIndex     simple loop that compares the usernames
//   findLoanIndex      simple loop that compares the loan ids
//   findRequestIndex   simple loop that compares the request ids
//   cnicAlreadyUsed    loop that protects the one cnic one account rule
//   newAccountNo       builds the number and moves the counter forward
//   newTransactionId   builds an id like TXN000042
//   newLoanId          builds an id like LN0007
//   newAuditId         builds an id like AUD000123
//   newRequestId       builds an id like REQ0007
//   addAudit           makes an audit entry and appends it to audit.txt
//   addTransaction     makes a transaction row and saves it
//   seedDemoData       creates the first staff, the atm cash and three customers

#include "storage/storage.h"

#include <cstdlib>
#include <fstream>

#include "core/helpers.h"

// the note lines we write at the top of every data file so it stays readable
static const char* ACCOUNTS_HEADER =
    "accountNo|name|cnic|phone|email|address|age|type|status|balance|openedOn|"
    "pinSalt|pinHash|wrongPinCount|withdrawnToday|withdrawnDate|lastProfitDate|lastLogin";
static const char* TRANSACTIONS_HEADER =
    "id|accountNo|type|channel|amount|balanceAfter|stamp|note";
static const char* LOANS_HEADER =
    "id|accountNo|principal|ratePercent|months|outstanding|status|purpose|requestedOn|decidedOn|decidedBy";
static const char* ADMINS_HEADER = "username|fullName|passSalt|passHash|role|createdOn|lastLogin";
static const char* CASH_HEADER = "notes5000|notes1000|notes500|notes100";
static const char* COUNTERS_HEADER = "nextAccount|nextTransaction|nextLoan|nextAudit|nextRequest";
static const char* REQUESTS_HEADER =
    "id|accountNo|name|phone|reason|status|createdOn|handledBy|handledOn|reply";
static const char* AUDIT_HEADER = "id|stamp|actor|role|action|details|level";

bool fileExists(std::string path) {
    std::ifstream file(path.c_str());
    return file.good();
}

std::vector<std::string> readFileLines(std::string path) {
    std::vector<std::string> lines;
    std::ifstream file(path.c_str());
    if (!file.is_open()) return lines;

    std::string line;
    while (getline(file, line)) {
        // a file copied from windows ends lines with an extra character
        if (line.size() > 0 && line[line.size() - 1] == '\r') {
            line = line.substr(0, line.size() - 1);
        }
        if (line == "") continue;
        if (line[0] == '#') continue;  // this is a note line, not a record
        lines.push_back(line);
    }
    file.close();
    return lines;
}

bool writeFileLines(std::string path, std::string header, std::vector<std::string> lines) {
    std::ofstream file(path.c_str());
    if (!file.is_open()) return false;

    if (header != "") file << "# " << header << "\n";
    for (int i = 0; i < (int)lines.size(); i++) file << lines[i] << "\n";

    file.close();
    return true;
}

bool appendFileLine(std::string path, std::string line) {
    std::ofstream file(path.c_str(), std::ios::app);
    if (!file.is_open()) return false;
    file << line << "\n";
    file.close();
    return true;
}

bool writeTextFile(std::string path, std::string text) {
    std::ofstream file(path.c_str());
    if (!file.is_open()) return false;
    file << text;
    file.close();
    return true;
}

std::string accountToLine(Account a) {
    std::vector<std::string> f;
    f.push_back(safeField(a.accountNo));
    f.push_back(safeField(a.name));
    f.push_back(safeField(a.cnic));
    f.push_back(safeField(a.phone));
    f.push_back(safeField(a.email));
    f.push_back(safeField(a.address));
    f.push_back(std::to_string(a.age));
    f.push_back(safeField(a.type));
    f.push_back(safeField(a.status));
    f.push_back(std::to_string(a.balance));
    f.push_back(safeField(a.openedOn));
    f.push_back(safeField(a.pinSalt));
    f.push_back(safeField(a.pinHash));
    f.push_back(std::to_string(a.wrongPinCount));
    f.push_back(std::to_string(a.withdrawnToday));
    f.push_back(safeField(a.withdrawnDate));
    f.push_back(safeField(a.lastProfitDate));
    f.push_back(safeField(a.lastLogin));
    return joinParts(f, '|');
}

bool lineToAccount(std::string line, Account& out) {
    std::vector<std::string> f = splitLine(line, '|');
    // a short line means the file was damaged, we skip that record
    if ((int)f.size() < 18) return false;

    out.accountNo = unsafeField(f[0]);
    out.name = unsafeField(f[1]);
    out.cnic = unsafeField(f[2]);
    out.phone = unsafeField(f[3]);
    out.email = unsafeField(f[4]);
    out.address = unsafeField(f[5]);
    out.age = atoi(f[6].c_str());
    out.type = unsafeField(f[7]);
    out.status = unsafeField(f[8]);
    out.balance = atof(f[9].c_str());
    out.openedOn = unsafeField(f[10]);
    out.pinSalt = unsafeField(f[11]);
    out.pinHash = unsafeField(f[12]);
    out.wrongPinCount = atoi(f[13].c_str());
    out.withdrawnToday = atof(f[14].c_str());
    out.withdrawnDate = unsafeField(f[15]);
    out.lastProfitDate = unsafeField(f[16]);
    out.lastLogin = unsafeField(f[17]);
    return out.accountNo != "";
}

std::string transactionToLine(Transaction t) {
    std::vector<std::string> f;
    f.push_back(safeField(t.id));
    f.push_back(safeField(t.accountNo));
    f.push_back(safeField(t.type));
    f.push_back(safeField(t.channel));
    f.push_back(std::to_string(t.amount));
    f.push_back(std::to_string(t.balanceAfter));
    f.push_back(safeField(t.stamp));
    f.push_back(safeField(t.note));
    return joinParts(f, '|');
}

bool lineToTransaction(std::string line, Transaction& out) {
    std::vector<std::string> f = splitLine(line, '|');
    if ((int)f.size() < 8) return false;

    out.id = unsafeField(f[0]);
    out.accountNo = unsafeField(f[1]);
    out.type = unsafeField(f[2]);
    out.channel = unsafeField(f[3]);
    out.amount = atof(f[4].c_str());
    out.balanceAfter = atof(f[5].c_str());
    out.stamp = unsafeField(f[6]);
    out.note = unsafeField(f[7]);
    return out.id != "";
}

std::string loanToLine(Loan l) {
    std::vector<std::string> f;
    f.push_back(safeField(l.id));
    f.push_back(safeField(l.accountNo));
    f.push_back(std::to_string(l.principal));
    f.push_back(std::to_string(l.ratePercent));
    f.push_back(std::to_string(l.months));
    f.push_back(std::to_string(l.outstanding));
    f.push_back(safeField(l.status));
    f.push_back(safeField(l.purpose));
    f.push_back(safeField(l.requestedOn));
    f.push_back(safeField(l.decidedOn));
    f.push_back(safeField(l.decidedBy));
    return joinParts(f, '|');
}

bool lineToLoan(std::string line, Loan& out) {
    std::vector<std::string> f = splitLine(line, '|');
    if ((int)f.size() < 11) return false;

    out.id = unsafeField(f[0]);
    out.accountNo = unsafeField(f[1]);
    out.principal = atof(f[2].c_str());
    out.ratePercent = atof(f[3].c_str());
    out.months = atoi(f[4].c_str());
    out.outstanding = atof(f[5].c_str());
    out.status = unsafeField(f[6]);
    out.purpose = unsafeField(f[7]);
    out.requestedOn = unsafeField(f[8]);
    out.decidedOn = unsafeField(f[9]);
    out.decidedBy = unsafeField(f[10]);
    return out.id != "";
}

std::string adminToLine(Admin a) {
    std::vector<std::string> f;
    f.push_back(safeField(a.username));
    f.push_back(safeField(a.fullName));
    f.push_back(safeField(a.passSalt));
    f.push_back(safeField(a.passHash));
    f.push_back(safeField(a.role));
    f.push_back(safeField(a.createdOn));
    f.push_back(safeField(a.lastLogin));
    return joinParts(f, '|');
}

bool lineToAdmin(std::string line, Admin& out) {
    std::vector<std::string> f = splitLine(line, '|');
    if ((int)f.size() < 7) return false;

    out.username = unsafeField(f[0]);
    out.fullName = unsafeField(f[1]);
    out.passSalt = unsafeField(f[2]);
    out.passHash = unsafeField(f[3]);
    out.role = unsafeField(f[4]);
    out.createdOn = unsafeField(f[5]);
    out.lastLogin = unsafeField(f[6]);
    return out.username != "";
}

std::string auditToLine(AuditEntry e) {
    std::vector<std::string> f;
    f.push_back(safeField(e.id));
    f.push_back(safeField(e.stamp));
    f.push_back(safeField(e.actor));
    f.push_back(safeField(e.role));
    f.push_back(safeField(e.action));
    f.push_back(safeField(e.details));
    f.push_back(safeField(e.level));
    return joinParts(f, '|');
}

bool lineToAudit(std::string line, AuditEntry& out) {
    std::vector<std::string> f = splitLine(line, '|');
    if ((int)f.size() < 7) return false;

    out.id = unsafeField(f[0]);
    out.stamp = unsafeField(f[1]);
    out.actor = unsafeField(f[2]);
    out.role = unsafeField(f[3]);
    out.action = unsafeField(f[4]);
    out.details = unsafeField(f[5]);
    out.level = unsafeField(f[6]);
    return out.id != "";
}

std::string requestToLine(SupportRequest r) {
    std::vector<std::string> f;
    f.push_back(safeField(r.id));
    f.push_back(safeField(r.accountNo));
    f.push_back(safeField(r.name));
    f.push_back(safeField(r.phone));
    f.push_back(safeField(r.reason));
    f.push_back(safeField(r.status));
    f.push_back(safeField(r.createdOn));
    f.push_back(safeField(r.handledBy));
    f.push_back(safeField(r.handledOn));
    f.push_back(safeField(r.reply));
    return joinParts(f, '|');
}

bool lineToRequest(std::string line, SupportRequest& out) {
    std::vector<std::string> f = splitLine(line, '|');
    if ((int)f.size() < 10) return false;

    out.id = unsafeField(f[0]);
    out.accountNo = unsafeField(f[1]);
    out.name = unsafeField(f[2]);
    out.phone = unsafeField(f[3]);
    out.reason = unsafeField(f[4]);
    out.status = unsafeField(f[5]);
    out.createdOn = unsafeField(f[6]);
    out.handledBy = unsafeField(f[7]);
    out.handledOn = unsafeField(f[8]);
    out.reply = unsafeField(f[9]);
    return out.id != "";
}

void loadBank(Bank& bank) {
    makeFolder(bank.folder);
    makeFolder(bank.folder + "/receipts");
    makeFolder(bank.folder + "/reports");

    bank.accounts.clear();
    bank.transactions.clear();
    bank.loans.clear();
    bank.admins.clear();
    bank.auditLog.clear();
    bank.requests.clear();

    // if there is no staff file then this computer has never run the program,
    // so later on we will build a small demo bank instead of an empty screen
    bool firstRun = !fileExists(bank.folder + "/admins.txt");

    std::vector<std::string> lines = readFileLines(bank.folder + "/accounts.txt");
    for (int i = 0; i < (int)lines.size(); i++) {
        Account a;
        if (lineToAccount(lines[i], a)) bank.accounts.push_back(a);
    }

    lines = readFileLines(bank.folder + "/transactions.txt");
    for (int i = 0; i < (int)lines.size(); i++) {
        Transaction t;
        if (lineToTransaction(lines[i], t)) bank.transactions.push_back(t);
    }

    lines = readFileLines(bank.folder + "/loans.txt");
    for (int i = 0; i < (int)lines.size(); i++) {
        Loan l;
        if (lineToLoan(lines[i], l)) bank.loans.push_back(l);
    }

    lines = readFileLines(bank.folder + "/admins.txt");
    for (int i = 0; i < (int)lines.size(); i++) {
        Admin a;
        if (lineToAdmin(lines[i], a)) bank.admins.push_back(a);
    }

    lines = readFileLines(bank.folder + "/audit.txt");
    for (int i = 0; i < (int)lines.size(); i++) {
        AuditEntry e;
        if (lineToAudit(lines[i], e)) bank.auditLog.push_back(e);
    }

    lines = readFileLines(bank.folder + "/requests.txt");
    for (int i = 0; i < (int)lines.size(); i++) {
        SupportRequest r;
        if (lineToRequest(lines[i], r)) bank.requests.push_back(r);
    }

    lines = readFileLines(bank.folder + "/cashtray.txt");
    if (lines.size() > 0) {
        std::vector<std::string> f = splitLine(lines[0], '|');
        for (int i = 0; i < NOTE_KINDS && i < (int)f.size(); i++) {
            bank.cash.counts[i] = atoi(f[i].c_str());
            if (bank.cash.counts[i] < 0) bank.cash.counts[i] = 0;
        }
    }

    lines = readFileLines(bank.folder + "/counters.txt");
    if (lines.size() > 0) {
        std::vector<std::string> f = splitLine(lines[0], '|');
        if ((int)f.size() >= 4) {
            bank.nextAccountNumber = atol(f[0].c_str());
            bank.nextTransactionNumber = atol(f[1].c_str());
            bank.nextLoanNumber = atol(f[2].c_str());
            bank.nextAuditNumber = atol(f[3].c_str());
        }
        // the request counter was added later, so an older counters file has
        // only four numbers and we simply keep the starting value for this one
        if ((int)f.size() >= 5) bank.nextRequestNumber = atol(f[4].c_str());
    }

    // a damaged counters file could make us repeat ids, so we guard the values
    if (bank.nextAccountNumber < 1001) bank.nextAccountNumber = 1001;
    if (bank.nextTransactionNumber < 1) bank.nextTransactionNumber = 1;
    if (bank.nextLoanNumber < 1) bank.nextLoanNumber = 1;
    if (bank.nextAuditNumber < 1) bank.nextAuditNumber = 1;
    if (bank.nextRequestNumber < 1) bank.nextRequestNumber = 1;

    // if an old counters file was written before this feature existed then the
    // counter can be behind the requests we just read, so we push it past them
    if (bank.nextRequestNumber <= (long)bank.requests.size()) {
        bank.nextRequestNumber = (long)bank.requests.size() + 1;
    }

    if (firstRun || bank.admins.size() == 0) {
        seedDemoData(bank);
        saveEverything(bank);
    }
}

void saveAccounts(Bank& bank) {
    std::vector<std::string> lines;
    for (int i = 0; i < (int)bank.accounts.size(); i++) {
        lines.push_back(accountToLine(bank.accounts[i]));
    }
    writeFileLines(bank.folder + "/accounts.txt", ACCOUNTS_HEADER, lines);
}

void saveTransactions(Bank& bank) {
    std::vector<std::string> lines;
    for (int i = 0; i < (int)bank.transactions.size(); i++) {
        lines.push_back(transactionToLine(bank.transactions[i]));
    }
    writeFileLines(bank.folder + "/transactions.txt", TRANSACTIONS_HEADER, lines);
}

void saveLoans(Bank& bank) {
    std::vector<std::string> lines;
    for (int i = 0; i < (int)bank.loans.size(); i++) {
        lines.push_back(loanToLine(bank.loans[i]));
    }
    writeFileLines(bank.folder + "/loans.txt", LOANS_HEADER, lines);
}

void saveAdmins(Bank& bank) {
    std::vector<std::string> lines;
    for (int i = 0; i < (int)bank.admins.size(); i++) {
        lines.push_back(adminToLine(bank.admins[i]));
    }
    writeFileLines(bank.folder + "/admins.txt", ADMINS_HEADER, lines);
}

void saveRequests(Bank& bank) {
    std::vector<std::string> lines;
    for (int i = 0; i < (int)bank.requests.size(); i++) {
        lines.push_back(requestToLine(bank.requests[i]));
    }
    writeFileLines(bank.folder + "/requests.txt", REQUESTS_HEADER, lines);
}

void saveCashTray(Bank& bank) {
    std::vector<std::string> parts;
    for (int i = 0; i < NOTE_KINDS; i++) parts.push_back(std::to_string(bank.cash.counts[i]));

    std::vector<std::string> lines;
    lines.push_back(joinParts(parts, '|'));
    writeFileLines(bank.folder + "/cashtray.txt", CASH_HEADER, lines);
}

void saveCounters(Bank& bank) {
    std::vector<std::string> parts;
    parts.push_back(std::to_string(bank.nextAccountNumber));
    parts.push_back(std::to_string(bank.nextTransactionNumber));
    parts.push_back(std::to_string(bank.nextLoanNumber));
    parts.push_back(std::to_string(bank.nextAuditNumber));
    parts.push_back(std::to_string(bank.nextRequestNumber));

    std::vector<std::string> lines;
    lines.push_back(joinParts(parts, '|'));
    writeFileLines(bank.folder + "/counters.txt", COUNTERS_HEADER, lines);
}

void saveEverything(Bank& bank) {
    saveAccounts(bank);
    saveTransactions(bank);
    saveLoans(bank);
    saveAdmins(bank);
    saveRequests(bank);
    saveCashTray(bank);
    saveCounters(bank);

    std::vector<std::string> lines;
    for (int i = 0; i < (int)bank.auditLog.size(); i++) {
        lines.push_back(auditToLine(bank.auditLog[i]));
    }
    writeFileLines(bank.folder + "/audit.txt", AUDIT_HEADER, lines);
}

int findAccountIndex(Bank& bank, std::string accountNo) {
    for (int i = 0; i < (int)bank.accounts.size(); i++) {
        if (bank.accounts[i].accountNo == accountNo) return i;
    }
    return -1;
}

int findAdminIndex(Bank& bank, std::string username) {
    std::string wanted = lower(trim(username));
    for (int i = 0; i < (int)bank.admins.size(); i++) {
        if (lower(bank.admins[i].username) == wanted) return i;
    }
    return -1;
}

int findLoanIndex(Bank& bank, std::string loanId) {
    for (int i = 0; i < (int)bank.loans.size(); i++) {
        if (bank.loans[i].id == loanId) return i;
    }
    return -1;
}

int findRequestIndex(Bank& bank, std::string requestId) {
    for (int i = 0; i < (int)bank.requests.size(); i++) {
        if (bank.requests[i].id == requestId) return i;
    }
    return -1;
}

bool cnicAlreadyUsed(Bank& bank, std::string cnic, std::string exceptAccountNo) {
    for (int i = 0; i < (int)bank.accounts.size(); i++) {
        if (bank.accounts[i].status == "Closed") continue;
        if (bank.accounts[i].accountNo == exceptAccountNo) continue;
        if (bank.accounts[i].cnic == cnic) return true;
    }
    return false;
}

std::string newAccountNo(Bank& bank) {
    // our account numbers look like 1000001001, the 10 in front is our branch
    // code and the rest is the running number filled with zeros
    std::string number = makeId("10", 8, bank.nextAccountNumber);
    bank.nextAccountNumber++;
    return number;
}

std::string newTransactionId(Bank& bank) {
    std::string id = makeId("TXN", 6, bank.nextTransactionNumber);
    bank.nextTransactionNumber++;
    return id;
}

std::string newLoanId(Bank& bank) {
    std::string id = makeId("LN", 4, bank.nextLoanNumber);
    bank.nextLoanNumber++;
    return id;
}

std::string newAuditId(Bank& bank) {
    std::string id = makeId("AUD", 6, bank.nextAuditNumber);
    bank.nextAuditNumber++;
    return id;
}

std::string newRequestId(Bank& bank) {
    std::string id = makeId("REQ", 4, bank.nextRequestNumber);
    bank.nextRequestNumber++;
    return id;
}

void addAudit(Bank& bank, std::string actor, std::string role,
              std::string action, std::string details, std::string level) {
    AuditEntry e;
    e.id = newAuditId(bank);
    e.stamp = nowStamp();
    e.actor = actor;
    e.role = role;
    e.action = action;
    e.details = details;
    e.level = level;

    bank.auditLog.push_back(e);
    // the audit file only grows so adding one line is faster than rewriting it
    appendFileLine(bank.folder + "/audit.txt", auditToLine(e));
    saveCounters(bank);
}

Transaction addTransaction(Bank& bank, int accountIndex, std::string type,
                           std::string channel, double amount, std::string note) {
    Transaction t;
    t.id = newTransactionId(bank);
    t.accountNo = bank.accounts[accountIndex].accountNo;
    t.type = type;
    t.channel = channel;
    t.amount = amount;
    t.balanceAfter = bank.accounts[accountIndex].balance;
    t.stamp = nowStamp();
    t.note = note;

    bank.transactions.push_back(t);
    saveTransactions(bank);
    saveCounters(bank);
    return t;
}

void seedDemoData(Bank& bank) {
    // one manager and one teller so both staff roles can be shown in viva
    Admin manager;
    manager.username = "admin";
    manager.fullName = "Bank Manager";
    manager.passSalt = makeSalt();
    manager.passHash = hashPin(manager.passSalt, "admin123");
    manager.role = "Manager";
    manager.createdOn = nowStamp();
    manager.lastLogin = "";
    bank.admins.push_back(manager);

    Admin teller;
    teller.username = "teller";
    teller.fullName = "Counter Teller";
    teller.passSalt = makeSalt();
    teller.passHash = hashPin(teller.passSalt, "teller123");
    teller.role = "Teller";
    teller.createdOn = nowStamp();
    teller.lastLogin = "";
    bank.admins.push_back(teller);

    // fill the atm with a sensible amount of cash
    bank.cash.counts[0] = 40;   // notes of 5000
    bank.cash.counts[1] = 120;  // notes of 1000
    bank.cash.counts[2] = 150;  // notes of 500
    bank.cash.counts[3] = 200;  // notes of 100

    // three demo customers so the tables and the charts are not empty
    std::string names[3] = {"Ayesha Khan", "Bilal Ahmed", "Sana Malik"};
    std::string cnics[3] = {"3520112345671", "4210198765432", "6110155544433"};
    std::string phones[3] = {"03001234567", "03217654321", "03339876543"};
    std::string emails[3] = {"ayesha@mail.com", "bilal@mail.com", "sana@mail.com"};
    std::string addresses[3] = {"12 Gulberg, Lahore", "9 Clifton, Karachi", "44 F8, Islamabad"};
    int ages[3] = {27, 34, 22};
    std::string types[3] = {"Savings", "Current", "Savings"};
    double openings[3] = {85000.0, 240000.0, 15500.0};
    std::string pins[3] = {"2468", "1357", "9753"};

    for (int i = 0; i < 3; i++) {
        Account a;
        a.accountNo = newAccountNo(bank);
        a.name = names[i];
        a.cnic = cnics[i];
        a.phone = phones[i];
        a.email = emails[i];
        a.address = addresses[i];
        a.age = ages[i];
        a.type = types[i];
        a.status = "Active";
        a.balance = openings[i];
        a.openedOn = nowStamp();
        a.pinSalt = makeSalt();
        a.pinHash = hashPin(a.pinSalt, pins[i]);
        a.wrongPinCount = 0;
        a.withdrawnToday = 0;
        a.withdrawnDate = todayStamp();
        // we leave the profit date empty for the demo customers, an empty date
        // means profit has never been paid, so the marker can try the profit
        // run straight away instead of waiting 30 days
        a.lastProfitDate = "";
        a.lastLogin = "";
        bank.accounts.push_back(a);

        // every account starts with an opening balance row so the statement
        // always explains where the first money came from
        addTransaction(bank, (int)bank.accounts.size() - 1, "OpeningBalance", "Counter",
                       a.balance, "account opened with starting deposit");
    }

    addAudit(bank, "system", "system", "SEED",
             "demo bank created on first run with 2 staff and 3 customers", "Info");
}
