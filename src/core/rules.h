// rules.h
//
// what this file does:
// section 4 of our project sheet lists the business rules of the bank, for
// example the pin must be 4 digits and money must be more than zero. this file
// turns every written rule into one small function that answers yes or no and
// also gives the reason, so the screen can show a helpful message.
//
// functions in this file:
//   good              builds an answer that worked
//   bad               builds an answer that failed with the reason
//   checkName         name must be letters and spaces only
//   checkCnic         cnic must be exactly 13 digits
//   checkPhone        phone must be 11 digits and start with 03
//   checkEmail        email must have an at sign and a dot after it
//   checkAddress      address must not be too short or too long
//   checkAge          customer must be 18 or older
//   checkPinFormat    pin must be 4 digits and not an easy guess
//   checkAmount       money must be a clean number above zero
//   minimumBalance    the money that must always stay in an account
//   dailyLimit        how much an account may take out in one day
//   isAccountUsable   true only when the account status is active
//   otpLimit          the transfer amount above which an otp is needed
//   tellerCashLimit   the most cash a teller may pay out without a manager
//   isCreditType      true when a transaction type brings money in

#ifndef RULES_H
#define RULES_H

#include <string>

#include "core/data.h"

Result checkName(std::string value);
Result checkCnic(std::string value);
Result checkPhone(std::string value);
Result checkEmail(std::string value);
Result checkAddress(std::string value);
Result checkAge(int value);
Result checkPinFormat(std::string value);
Result checkAmount(std::string typed, double& out);

double minimumBalance(std::string accountType);
double dailyLimit(std::string accountType);
bool isAccountUsable(Account a);
double otpLimit();
double tellerCashLimit();
bool isCreditType(std::string transactionType);

#endif
