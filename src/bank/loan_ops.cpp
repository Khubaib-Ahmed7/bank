// loan_ops.cpp
//
// what this file does:
// this is the real code of the loan feature. the rules we chose are that a
// customer can only have one loan running at a time, the loan cannot be bigger
// than five times the balance, and the bank charges a simple yearly profit rate
// that depends on how long the term is.
//
// functions in this file:
//   rateForMonths        picks the profit rate, a longer loan costs more
//   loanTotalPayable     principal plus profit for the whole term
//   loanMonthlyPayment   total payable divided by the months
//   loanProgressPercent  paid amount as a percent of the total
//   loansForAccount      loop that keeps the loans of one customer
//   pendingLoanCount     counts the applications that are still waiting
//   requestLoan          checks the customer and makes a pending application
//   approveLoan          manager only, pays the money into the account
//   rejectLoan           manager only, marks the application as rejected
//   repayLoan            takes money from the account and reduces the loan

#include "bank/loan_ops.h"

#include "bank/admin_ops.h"
#include "core/helpers.h"
#include "core/rules.h"
#include "storage/storage.h"

// a longer loan is more risky for the bank so it costs a little more
static double rateForMonths(int months) {
    if (months <= 6) return 10.0;
    if (months <= 12) return 12.0;
    if (months <= 24) return 14.0;
    return 16.0;
}

double loanTotalPayable(Loan l) {
    // simple profit, we turn the months into years first
    double years = (double)l.months / 12.0;
    double profit = l.principal * (l.ratePercent / 100.0) * years;
    return l.principal + profit;
}

double loanMonthlyPayment(Loan l) {
    if (l.months <= 0) return loanTotalPayable(l);
    return loanTotalPayable(l) / l.months;
}

double loanProgressPercent(Loan l) {
    double total = loanTotalPayable(l);
    if (total <= 0) return 100.0;

    double paid = total - l.outstanding;
    if (paid < 0) paid = 0;
    return (paid / total) * 100.0;
}

std::vector<Loan> loansForAccount(Bank& bank, std::string accountNo) {
    std::vector<Loan> mine;
    for (int i = 0; i < (int)bank.loans.size(); i++) {
        if (bank.loans[i].accountNo == accountNo) mine.push_back(bank.loans[i]);
    }
    return mine;
}

int pendingLoanCount(Bank& bank) {
    int count = 0;
    for (int i = 0; i < (int)bank.loans.size(); i++) {
        if (bank.loans[i].status == "Pending") count++;
    }
    return count;
}

Result requestLoan(Bank& bank, std::string accountNo, std::string typedAmount,
                   int months, std::string purpose) {
    int index = findAccountIndex(bank, accountNo);
    if (index < 0) return bad("that account number does not exist");
    if (!isAccountUsable(bank.accounts[index])) return bad("this account cannot be used right now");

    if (months != 6 && months != 12 && months != 24 && months != 36) {
        return bad("please choose 6, 12, 24 or 36 months");
    }

    if ((int)trim(purpose).size() < 5) return bad("please write why you need the loan");

    double amount = 0;
    Result check = checkAmount(typedAmount, amount);
    if (!check.ok) return check;

    if (amount < 10000) return bad("the smallest loan our bank gives is " + formatMoney(10000));
    if (amount > 2000000) return bad("the biggest loan our bank gives is " + formatMoney(2000000));

    // one customer can only run one loan at a time
    for (int i = 0; i < (int)bank.loans.size(); i++) {
        if (bank.loans[i].accountNo != accountNo) continue;
        if (bank.loans[i].status == "Pending") return bad("you already have an application waiting");
        if (bank.loans[i].status == "Approved" && bank.loans[i].outstanding > 0) {
            return bad("please finish paying your current loan first");
        }
    }

    // the bank does not lend more than five times what is in the account
    double allowed = bank.accounts[index].balance * 5.0;
    if (amount > allowed) {
        return bad("with your balance the bank can lend up to " + formatMoney(allowed));
    }

    Loan l;
    l.id = newLoanId(bank);
    l.accountNo = accountNo;
    l.principal = amount;
    l.ratePercent = rateForMonths(months);
    l.months = months;
    l.outstanding = 0;  // nothing is owed until a manager approves it
    l.status = "Pending";
    l.purpose = trim(purpose);
    l.requestedOn = nowStamp();
    l.decidedOn = "";
    l.decidedBy = "";
    bank.loans.push_back(l);

    saveLoans(bank);
    saveCounters(bank);
    addAudit(bank, accountNo, "customer", "LOAN_REQUEST",
             "asked for " + formatMoney(amount) + " over " + std::to_string(months) + " months",
             "Info");

    return good("application " + l.id + " sent, a manager will look at it soon");
}

Result approveLoan(Bank& bank, std::string loanId) {
    int me = currentAdminIndex(bank);
    if (me < 0) return bad("please sign in first");
    if (bank.admins[me].role != "Manager") return bad("only a manager can approve a loan");

    int loanIndex = findLoanIndex(bank, loanId);
    if (loanIndex < 0) return bad("that loan id does not exist");
    if (bank.loans[loanIndex].status != "Pending") return bad("this application is already decided");

    int accountIndex = findAccountIndex(bank, bank.loans[loanIndex].accountNo);
    if (accountIndex < 0) return bad("the customer account could not be found");
    if (!isAccountUsable(bank.accounts[accountIndex])) {
        return bad("the customer account is not active any more");
    }

    bank.loans[loanIndex].status = "Approved";
    bank.loans[loanIndex].outstanding = loanTotalPayable(bank.loans[loanIndex]);
    bank.loans[loanIndex].decidedOn = nowStamp();
    bank.loans[loanIndex].decidedBy = bank.loggedInAdmin;

    // the loan money goes straight into the customer account
    double amount = bank.loans[loanIndex].principal;
    bank.accounts[accountIndex].balance = bank.accounts[accountIndex].balance + amount;
    addTransaction(bank, accountIndex, "LoanDisbursed", "System", amount,
                   "loan " + loanId + " paid into the account");

    saveLoans(bank);
    saveAccounts(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "LOAN_APPROVE",
             "approved loan " + loanId + " of " + formatMoney(amount), "Alert");

    return good("loan " + loanId + " approved and " + formatMoney(amount) + " paid in");
}

Result rejectLoan(Bank& bank, std::string loanId, std::string reason) {
    int me = currentAdminIndex(bank);
    if (me < 0) return bad("please sign in first");
    if (bank.admins[me].role != "Manager") return bad("only a manager can reject a loan");

    int loanIndex = findLoanIndex(bank, loanId);
    if (loanIndex < 0) return bad("that loan id does not exist");
    if (bank.loans[loanIndex].status != "Pending") return bad("this application is already decided");
    if ((int)trim(reason).size() < 4) return bad("please write a short reason for the customer");

    bank.loans[loanIndex].status = "Rejected";
    bank.loans[loanIndex].outstanding = 0;
    bank.loans[loanIndex].decidedOn = nowStamp();
    bank.loans[loanIndex].decidedBy = bank.loggedInAdmin;
    bank.loans[loanIndex].purpose = bank.loans[loanIndex].purpose + " [rejected: " + trim(reason) + "]";

    saveLoans(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "LOAN_REJECT",
             "rejected loan " + loanId + " because " + trim(reason), "Warning");

    return good("loan " + loanId + " has been rejected");
}

Result repayLoan(Bank& bank, std::string loanId, std::string typedAmount) {
    int loanIndex = findLoanIndex(bank, loanId);
    if (loanIndex < 0) return bad("that loan id does not exist");
    if (bank.loans[loanIndex].status != "Approved") return bad("this loan is not running");
    if (bank.loans[loanIndex].outstanding <= 0) return bad("this loan is already paid off");

    int accountIndex = findAccountIndex(bank, bank.loans[loanIndex].accountNo);
    if (accountIndex < 0) return bad("the customer account could not be found");
    if (!isAccountUsable(bank.accounts[accountIndex])) {
        return bad("this account cannot be used right now");
    }

    double amount = 0;
    Result check = checkAmount(typedAmount, amount);
    if (!check.ok) return check;

    // paying more than what is left would be wrong so we cut it down
    if (amount > bank.loans[loanIndex].outstanding) amount = bank.loans[loanIndex].outstanding;

    double keep = minimumBalance(bank.accounts[accountIndex].type);
    double spendable = bank.accounts[accountIndex].balance - keep;
    if (spendable < 0) spendable = 0;

    if (amount > spendable) {
        return bad("you only have " + formatMoney(spendable) + " free to pay the instalment");
    }

    bank.accounts[accountIndex].balance = bank.accounts[accountIndex].balance - amount;
    bank.loans[loanIndex].outstanding = bank.loans[loanIndex].outstanding - amount;

    // a tiny leftover from the decimals should not keep the loan open
    if (bank.loans[loanIndex].outstanding < 1.0) {
        bank.loans[loanIndex].outstanding = 0;
        bank.loans[loanIndex].status = "Closed";
    }

    addTransaction(bank, accountIndex, "LoanRepayment", "System", amount,
                   "instalment for loan " + loanId);

    saveLoans(bank);
    saveAccounts(bank);
    addAudit(bank, bank.loans[loanIndex].accountNo, "customer", "LOAN_REPAY",
             formatMoney(amount) + " paid towards loan " + loanId, "Info");

    if (bank.loans[loanIndex].status == "Closed") {
        return good("well done, loan " + loanId + " is fully paid off");
    }
    return good(formatMoney(amount) + " paid, " +
                formatMoney(bank.loans[loanIndex].outstanding) + " is still left");
}
