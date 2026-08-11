// loan_ops.h
//
// what this file does:
// loan management is one of the bonus features on the project sheet. a customer
// asks for a loan from the atm side, a manager approves or rejects it from the
// admin side, and after approval the money is paid into the account and the
// customer pays it back in monthly instalments.
//
// we use the simple profit formula from class, that is profit equals principal
// times rate times years, because it is easy to explain and easy to check with
// a calculator during viva.
//
// functions in this file:
//   loanTotalPayable     principal plus the simple profit for the whole term
//   loanMonthlyPayment   the total divided by the number of months
//   loanProgressPercent  how much of the loan has already been paid back
//   loansForAccount      all the loans that belong to one customer
//   pendingLoanCount     how many applications are waiting for a decision
//   requestLoan          the customer applies for a loan
//   approveLoan          a manager approves it and the money is paid in
//   rejectLoan           a manager rejects it with a reason
//   repayLoan            the customer pays one instalment or any amount

#ifndef LOAN_OPS_H
#define LOAN_OPS_H

#include <string>
#include <vector>

#include "core/data.h"

double loanTotalPayable(Loan l);
double loanMonthlyPayment(Loan l);
double loanProgressPercent(Loan l);

std::vector<Loan> loansForAccount(Bank& bank, std::string accountNo);
int pendingLoanCount(Bank& bank);

Result requestLoan(Bank& bank, std::string accountNo, std::string typedAmount,
                   int months, std::string purpose);
Result approveLoan(Bank& bank, std::string loanId);
Result rejectLoan(Bank& bank, std::string loanId, std::string reason);
Result repayLoan(Bank& bank, std::string loanId, std::string typedAmount);

#endif
