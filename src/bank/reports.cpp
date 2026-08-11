// reports.cpp
//
// what this file does:
// this is the real code that adds up all the bank numbers for the dashboard and
// the reports screen. it also has the savings profit run, where every savings
// account is paid a small monthly profit, which is one of the bonus features on
// the project sheet.
//
// functions in this file:
//   dateToDays        turns a date text into a plain day number so we can subtract
//   dayBefore         gives the date text of a number of days ago
//   makeSummary       one pass over every list that fills the dashboard numbers
//   lastDaysTotals    builds one bar of deposits and withdrawals for each day
//   topAccounts       simple selection sort that finds the biggest balances
//   countByType       counts the transactions of one type
//   runProfitForAll   pays monthly profit into every savings account that is due
//   nextProfitInDays  how many days until the first account becomes due again
//   exportReportFile  writes the whole report as a text file in data reports

#include "bank/reports.h"

#include <cstdlib>
#include <ctime>

#include "bank/admin_ops.h"
#include "core/helpers.h"
#include "core/rules.h"
#include "storage/storage.h"

// the yearly profit rate our bank pays on a savings account
static const double SAVINGS_RATE = 4.5;

// profit is paid once every 30 days
static const int PROFIT_GAP_DAYS = 30;

// turns "2026-08-11" into a plain day count so two dates can be subtracted
static long dateToDays(std::string date) {
    if ((int)date.size() < 10) return 0;

    struct tm parts;
    parts.tm_year = atoi(date.substr(0, 4).c_str()) - 1900;
    parts.tm_mon = atoi(date.substr(5, 2).c_str()) - 1;
    parts.tm_mday = atoi(date.substr(8, 2).c_str());
    parts.tm_hour = 12;  // midday keeps us safe from daylight saving jumps
    parts.tm_min = 0;
    parts.tm_sec = 0;
    parts.tm_isdst = -1;

    time_t seconds = mktime(&parts);
    if (seconds < 0) return 0;
    return (long)(seconds / 86400);
}

// gives the date text of a number of days before today
static std::string dayBefore(int howManyDays) {
    time_t raw = time(0) - (time_t)howManyDays * 86400;
    struct tm parts;
#ifdef _WIN32
    localtime_s(&parts, &raw);
#else
    localtime_r(&raw, &parts);
#endif

    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d",
             parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday);
    return std::string(buffer);
}

BankSummary makeSummary(Bank& bank) {
    BankSummary s;

    s.totalAccounts = 0;
    s.activeAccounts = 0;
    s.frozenAccounts = 0;
    s.closedAccounts = 0;
    s.savingsAccounts = 0;
    s.currentAccounts = 0;
    s.totalDeposits = 0;
    s.savingsMoney = 0;
    s.currentMoney = 0;
    s.averageBalance = 0;
    s.totalTransactions = 0;
    s.todayTransactions = 0;
    s.todayDeposited = 0;
    s.todayWithdrawn = 0;
    s.pendingLoans = 0;
    s.runningLoans = 0;
    s.loanMoneyOut = 0;
    s.atmCash = 0;
    s.atmIsLow = false;

    for (int i = 0; i < (int)bank.accounts.size(); i++) {
        Account a = bank.accounts[i];
        s.totalAccounts++;

        if (a.status == "Active") s.activeAccounts++;
        if (a.status == "Frozen") s.frozenAccounts++;
        if (a.status == "Closed") s.closedAccounts++;

        // closed accounts hold no money so we leave them out of the totals
        if (a.status == "Closed") continue;

        s.totalDeposits = s.totalDeposits + a.balance;
        if (a.type == "Savings") {
            s.savingsAccounts++;
            s.savingsMoney = s.savingsMoney + a.balance;
        } else {
            s.currentAccounts++;
            s.currentMoney = s.currentMoney + a.balance;
        }
    }

    int openAccounts = s.savingsAccounts + s.currentAccounts;
    if (openAccounts > 0) s.averageBalance = s.totalDeposits / openAccounts;

    std::string today = todayStamp();
    for (int i = 0; i < (int)bank.transactions.size(); i++) {
        Transaction t = bank.transactions[i];
        s.totalTransactions++;

        if (dateOnly(t.stamp) != today) continue;
        s.todayTransactions++;

        if (isCreditType(t.type)) s.todayDeposited = s.todayDeposited + t.amount;
        else s.todayWithdrawn = s.todayWithdrawn + t.amount;
    }

    for (int i = 0; i < (int)bank.loans.size(); i++) {
        if (bank.loans[i].status == "Pending") s.pendingLoans++;
        if (bank.loans[i].status == "Approved" && bank.loans[i].outstanding > 0) {
            s.runningLoans++;
            s.loanMoneyOut = s.loanMoneyOut + bank.loans[i].outstanding;
        }
    }

    for (int i = 0; i < NOTE_KINDS; i++) {
        s.atmNotes[i] = bank.cash.counts[i];
        s.atmCash = s.atmCash + (double)NOTE_VALUES[i] * bank.cash.counts[i];
    }
    // the machine should be refilled before it runs completely dry
    if (s.atmCash < 50000.0) s.atmIsLow = true;

    return s;
}

std::vector<DayTotals> lastDaysTotals(Bank& bank, int howManyDays) {
    std::vector<DayTotals> days;

    // we build the days oldest first so the chart reads from left to right
    for (int i = howManyDays - 1; i >= 0; i--) {
        DayTotals d;
        d.date = dayBefore(i);
        d.deposits = 0;
        d.withdrawals = 0;
        days.push_back(d);
    }

    for (int i = 0; i < (int)bank.transactions.size(); i++) {
        std::string day = dateOnly(bank.transactions[i].stamp);

        for (int j = 0; j < (int)days.size(); j++) {
            if (days[j].date != day) continue;

            if (isCreditType(bank.transactions[i].type)) {
                days[j].deposits = days[j].deposits + bank.transactions[i].amount;
            } else {
                days[j].withdrawals = days[j].withdrawals + bank.transactions[i].amount;
            }
            break;
        }
    }
    return days;
}

std::vector<TopAccount> topAccounts(Bank& bank, int howMany) {
    std::vector<TopAccount> all;

    for (int i = 0; i < (int)bank.accounts.size(); i++) {
        if (bank.accounts[i].status == "Closed") continue;

        TopAccount row;
        row.accountNo = bank.accounts[i].accountNo;
        row.name = bank.accounts[i].name;
        row.type = bank.accounts[i].type;
        row.balance = bank.accounts[i].balance;
        all.push_back(row);
    }

    // selection sort, we only need the first few rows so this is fast enough
    for (int i = 0; i < (int)all.size() && i < howMany; i++) {
        int biggest = i;
        for (int j = i + 1; j < (int)all.size(); j++) {
            if (all[j].balance > all[biggest].balance) biggest = j;
        }
        TopAccount hold = all[i];
        all[i] = all[biggest];
        all[biggest] = hold;
    }

    std::vector<TopAccount> best;
    for (int i = 0; i < (int)all.size() && i < howMany; i++) best.push_back(all[i]);
    return best;
}

int countByType(Bank& bank, std::string type) {
    int count = 0;
    for (int i = 0; i < (int)bank.transactions.size(); i++) {
        if (bank.transactions[i].type == type) count++;
    }
    return count;
}

Result runProfitForAll(Bank& bank) {
    int me = currentAdminIndex(bank);
    if (me < 0) return bad("please sign in first");
    if (bank.admins[me].role != "Manager") return bad("only a manager can run the profit");

    long today = dateToDays(todayStamp());
    int paidCount = 0;
    double paidTotal = 0;

    for (int i = 0; i < (int)bank.accounts.size(); i++) {
        // profit is only paid on active savings accounts
        if (bank.accounts[i].type != "Savings") continue;
        if (bank.accounts[i].status != "Active") continue;
        if (bank.accounts[i].balance <= 0) continue;

        long last = dateToDays(bank.accounts[i].lastProfitDate);
        if (last > 0 && today - last < PROFIT_GAP_DAYS) continue;

        // one month of the yearly rate, so the yearly rate divided by twelve
        double profit = bank.accounts[i].balance * (SAVINGS_RATE / 100.0) / 12.0;

        // less than one rupee is not worth a transaction row
        if (profit < 1.0) continue;

        bank.accounts[i].balance = bank.accounts[i].balance + profit;
        bank.accounts[i].lastProfitDate = todayStamp();

        addTransaction(bank, i, "ProfitCredit", "System", profit,
                       "monthly savings profit at " + std::to_string((int)SAVINGS_RATE) +
                       " percent a year");

        paidCount++;
        paidTotal = paidTotal + profit;
    }

    if (paidCount == 0) return bad("no savings account is due for profit today");

    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "PROFIT_RUN",
             "paid " + formatMoney(paidTotal) + " of profit into " +
             std::to_string(paidCount) + " accounts", "Alert");

    return good("profit paid into " + std::to_string(paidCount) + " accounts, total " +
                formatMoney(paidTotal));
}

int nextProfitInDays(Bank& bank) {
    long today = dateToDays(todayStamp());
    int soonest = PROFIT_GAP_DAYS;

    for (int i = 0; i < (int)bank.accounts.size(); i++) {
        if (bank.accounts[i].type != "Savings") continue;
        if (bank.accounts[i].status != "Active") continue;

        long last = dateToDays(bank.accounts[i].lastProfitDate);
        if (last <= 0) return 0;  // this account has never been paid, it is due now

        int waiting = PROFIT_GAP_DAYS - (int)(today - last);
        if (waiting < 0) waiting = 0;
        if (waiting < soonest) soonest = waiting;
    }
    return soonest;
}

std::string exportReportFile(Bank& bank) {
    BankSummary s = makeSummary(bank);
    std::string report = "";

    report = report + "NOVA BANK LIMITED, full bank report\n";
    report = report + "printed on " + prettyStamp(nowStamp()) + "\n";
    report = report + "==============================================\n\n";

    report = report + "ACCOUNTS\n";
    report = report + padRight("  total accounts", 26) + std::to_string(s.totalAccounts) + "\n";
    report = report + padRight("  active", 26) + std::to_string(s.activeAccounts) + "\n";
    report = report + padRight("  frozen", 26) + std::to_string(s.frozenAccounts) + "\n";
    report = report + padRight("  closed", 26) + std::to_string(s.closedAccounts) + "\n";
    report = report + padRight("  savings", 26) + std::to_string(s.savingsAccounts) + "\n";
    report = report + padRight("  current", 26) + std::to_string(s.currentAccounts) + "\n\n";

    report = report + "MONEY\n";
    report = report + padRight("  total deposits", 26) + formatMoney(s.totalDeposits) + "\n";
    report = report + padRight("  savings money", 26) + formatMoney(s.savingsMoney) + "\n";
    report = report + padRight("  current money", 26) + formatMoney(s.currentMoney) + "\n";
    report = report + padRight("  average balance", 26) + formatMoney(s.averageBalance) + "\n";
    report = report + padRight("  cash inside the atm", 26) + formatMoney(s.atmCash) + "\n\n";

    report = report + "ACTIVITY\n";
    report = report + padRight("  all transactions", 26) + std::to_string(s.totalTransactions) + "\n";
    report = report + padRight("  today transactions", 26) + std::to_string(s.todayTransactions) + "\n";
    report = report + padRight("  money in today", 26) + formatMoney(s.todayDeposited) + "\n";
    report = report + padRight("  money out today", 26) + formatMoney(s.todayWithdrawn) + "\n\n";

    report = report + "LOANS\n";
    report = report + padRight("  waiting for approval", 26) + std::to_string(s.pendingLoans) + "\n";
    report = report + padRight("  running loans", 26) + std::to_string(s.runningLoans) + "\n";
    report = report + padRight("  money still owed", 26) + formatMoney(s.loanMoneyOut) + "\n\n";

    report = report + "TOP CUSTOMERS\n";
    std::vector<TopAccount> best = topAccounts(bank, 10);
    for (int i = 0; i < (int)best.size(); i++) {
        report = report + "  " + padRight(std::to_string(i + 1) + ".", 5) +
                 padRight(best[i].accountNo, 13) + padRight(best[i].name, 22) +
                 formatMoney(best[i].balance) + "\n";
    }
    report = report + "\n";

    report = report + "LAST 7 DAYS\n";
    std::vector<DayTotals> days = lastDaysTotals(bank, 7);
    for (int i = 0; i < (int)days.size(); i++) {
        report = report + "  " + padRight(days[i].date, 14) +
                 padRight("in " + formatMoney(days[i].deposits), 24) +
                 "out " + formatMoney(days[i].withdrawals) + "\n";
    }

    report = report + "\n==============================================\n";
    report = report + "end of report\n";

    makeFolder(bank.folder + "/reports");
    std::string path = bank.folder + "/reports/bank_report_" + fileStamp() + ".txt";
    if (!writeTextFile(path, report)) return "";

    addAudit(bank, bank.loggedInAdmin, "admin", "EXPORT_REPORT",
             "saved a full bank report to a file", "Info");
    return path;
}
