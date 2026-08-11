// atm_ops.h
//
// what this file does:
// this file is the atm customer module, which is section 3 part b of our project
// sheet. it has the customer login with the automatic lock after three wrong
// pins, balance enquiry, cash withdrawal that really takes notes out of the
// machine, cash deposit, funds transfer with a one time password on big amounts,
// pin change and the mini statement.
//
// structures in this file:
//   HistoryFilter   the tick boxes and the search text of the history screen
//
// functions in this file:
//   atmLogin             checks the account number and the pin
//   atmLogout            ends the customer session
//   currentAccountIndex  position of the signed in customer, or minus one
//   resetDailyIfNewDay   clears the daily withdrawal total when the date changes
//   remainingDailyLimit  how much this customer can still take out today
//   spendableBalance     balance minus the minimum balance the bank keeps
//   totalCashInAtm       adds up all the notes inside the machine
//   planNotes            works out which notes the machine would hand out
//   canAtmPay            true when the machine can make the exact amount
//   atmWithdraw          runs every withdrawal rule then pays out the notes
//   atmDeposit           adds money and puts the notes into the machine
//   startTransfer        checks a transfer and makes an otp when it is large
//   confirmTransfer      finishes the transfer once the otp is correct
//   cancelTransfer       throws the waiting transfer and otp away
//   otpSecondsLeft       how long the waiting otp is still valid
//   otpTriesLeft         how many wrong otp tries are still allowed
//   changeCustomerPin    replaces the pin after checking the old one
//   miniStatement        the newest few transactions of this customer
//   searchHistory        filters the customer history by text, type and date

#ifndef ATM_OPS_H
#define ATM_OPS_H

#include <string>
#include <vector>

#include "core/data.h"

// the filters the customer history screen can apply at the same time
struct HistoryFilter {
    std::string text;
    bool onlyCredits;
    bool onlyDebits;
    std::string fromDate;  // empty means no lower limit
    std::string toDate;    // empty means no upper limit
};

Result atmLogin(Bank& bank, std::string accountNo, std::string pin);
void atmLogout(Bank& bank);
int currentAccountIndex(Bank& bank);

void resetDailyIfNewDay(Bank& bank, int accountIndex);
double remainingDailyLimit(Bank& bank, int accountIndex);
double spendableBalance(Bank& bank, int accountIndex);

double totalCashInAtm(Bank& bank);
std::vector<NotePlan> planNotes(Bank& bank, double amount);
bool canAtmPay(Bank& bank, double amount);

Result atmWithdraw(Bank& bank, std::string typedAmount);
Result atmDeposit(Bank& bank, std::string typedAmount);

Result startTransfer(Bank& bank, std::string toAccountNo, std::string typedAmount,
                     std::string note, bool& otpNeeded);
Result confirmTransfer(Bank& bank, std::string typedOtp);
void cancelTransfer(Bank& bank);
int otpSecondsLeft(Bank& bank);
int otpTriesLeft(Bank& bank);

Result changeCustomerPin(Bank& bank, std::string oldPin, std::string newPin,
                         std::string confirmPin);

std::vector<Transaction> miniStatement(Bank& bank, std::string accountNo, int howMany);
std::vector<Transaction> searchHistory(Bank& bank, std::string accountNo, HistoryFilter filter);

#endif
