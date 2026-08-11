// reports.h
//
// what this file does:
// this file works out all the numbers that the dashboard and the reports screen
// show, like how many accounts the bank has, how much money it is holding and
// how the deposits and withdrawals looked over the last few days. it also has
// the savings profit run, which is one of the bonus features.
//
// none of these functions change any customer data except the profit run, they
// only read the lists and add things up.
//
// structures in this file:
//   BankSummary   one box holding all the dashboard numbers
//   DayTotals     the deposits and withdrawals of one date, used by the chart
//   TopAccount    one row of the richest customers list
//
// functions in this file:
//   makeSummary        counts and adds everything for the dashboard
//   lastDaysTotals     builds the chart data for the last few days
//   topAccounts        finds the customers with the biggest balances
//   countByType        counts how many transactions of one type exist
//   runProfitForAll    pays monthly profit into every savings account
//   nextProfitInDays   how many days until profit can be paid again
//   exportReportFile   writes the full bank report into a text file

#ifndef REPORTS_H
#define REPORTS_H

#include <string>
#include <vector>

#include "core/data.h"

// every number the dashboard needs, worked out in one pass
struct BankSummary {
    int totalAccounts;
    int activeAccounts;
    int frozenAccounts;
    int closedAccounts;
    int savingsAccounts;
    int currentAccounts;

    double totalDeposits;    // all the customer money the bank is holding
    double savingsMoney;
    double currentMoney;
    double averageBalance;

    int totalTransactions;
    int todayTransactions;
    double todayDeposited;
    double todayWithdrawn;

    int pendingLoans;
    int runningLoans;
    double loanMoneyOut;

    double atmCash;
    int atmNotes[NOTE_KINDS];
    bool atmIsLow;
};

// one bar of the daily chart
struct DayTotals {
    std::string date;
    double deposits;
    double withdrawals;
};

// one row of the top customers table
struct TopAccount {
    std::string accountNo;
    std::string name;
    std::string type;
    double balance;
};

BankSummary makeSummary(Bank& bank);
std::vector<DayTotals> lastDaysTotals(Bank& bank, int howManyDays);
std::vector<TopAccount> topAccounts(Bank& bank, int howMany);
int countByType(Bank& bank, std::string type);

Result runProfitForAll(Bank& bank);
int nextProfitInDays(Bank& bank);

std::string exportReportFile(Bank& bank);

#endif
