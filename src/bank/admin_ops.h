// admin_ops.h
//
// what this file does:
// this file is the bank administration module, which is section 3 part a of our
// project sheet. it has the staff login, opening a new account, searching and
// editing accounts, freezing and closing them, counter deposits and withdrawals,
// unlocking a blocked pin, adding new staff and refilling the atm.
//
// none of these functions draw anything on the screen and none of them open a
// file by hand, they change the Bank and then call a save function. that is what
// keeps the project modular and easy to split between three members.
//
// structures in this file:
//   NewAccountForm   everything the open account screen collects
//   AccountFilter    the search text and the tick boxes of the accounts table
//
// functions in this file:
//   adminLogin           checks a staff username and password
//   adminLogout          signs the staff member out
//   currentAdminIndex    position of the signed in staff member, or minus one
//   loggedInIsManager    true only when the signed in staff member is a manager
//   managerOnly          refuses the action and logs it when a teller tries it
//   openAccount          checks every field rule then creates the account
//   updateAccountDetails edits phone, email and address of a customer
//   closeAccount         manager only, closes an account after the safety checks
//   setAccountFrozen     manager only, freezes or unfreezes one account
//   unlockAccount        manager only, clears the lock after three wrong pins
//   resetCustomerPin     manager only, gives a customer a brand new pin
//   counterDeposit       cash deposit made at the bank counter
//   counterWithdraw      cash withdrawal, a teller may only pay out so much
//   createStaff          manager only, adds another staff login
//   refillAtm            manager only, adds notes into the machine
//   searchAccounts       applies the text and the tick box filters together

#ifndef ADMIN_OPS_H
#define ADMIN_OPS_H

#include <string>
#include <vector>

#include "core/data.h"

// everything the new account form collects, the amounts are still text here
// because the user has only typed them and we have not checked them yet
struct NewAccountForm {
    std::string name;
    std::string cnic;
    std::string phone;
    std::string email;
    std::string address;
    int age;
    std::string type;
    std::string openingDeposit;
    std::string pin;
    std::string confirmPin;
};

// the filters that the accounts table can apply at the same time
struct AccountFilter {
    std::string text;
    bool onlyActive;
    bool onlyFrozen;
    bool onlyClosed;
    bool onlySavings;
    bool onlyCurrent;
};

Result adminLogin(Bank& bank, std::string username, std::string password);
void adminLogout(Bank& bank);
int currentAdminIndex(Bank& bank);

// the one place that decides whether the signed in staff member is allowed to
// do a risky action. every manager only function calls managerOnly first, and
// the screen calls loggedInIsManager to grey the buttons out beforehand
bool loggedInIsManager(Bank& bank);
Result managerOnly(Bank& bank, std::string action);

Result openAccount(Bank& bank, NewAccountForm form, std::string& createdAccountNo);
Result updateAccountDetails(Bank& bank, std::string accountNo, std::string phone,
                            std::string email, std::string address);
Result closeAccount(Bank& bank, std::string accountNo);
Result setAccountFrozen(Bank& bank, std::string accountNo, bool freeze);
Result unlockAccount(Bank& bank, std::string accountNo);
Result resetCustomerPin(Bank& bank, std::string accountNo, std::string newPin);

Result counterDeposit(Bank& bank, std::string accountNo, std::string typedAmount);
Result counterWithdraw(Bank& bank, std::string accountNo, std::string typedAmount);

Result createStaff(Bank& bank, std::string username, std::string fullName,
                   std::string password, std::string role);
Result refillAtm(Bank& bank, int noteValue, int howMany);

std::vector<Account> searchAccounts(Bank& bank, AccountFilter filter);

#endif
