// data.h
//
// what this file does:
// this file has all the structures of our banking system in one place. a
// structure is just a box that holds related information together, so an Account
// box holds one customer, a Transaction box holds one money movement and so on.
// the big Bank box holds everything at once and that is the only variable the
// whole program shares.
//
// we kept the types simple on purpose. account type and status are saved as
// plain text like "Savings" and "Active" so when we open accounts.txt during
// viva we can read it straight away without any code.
//
// structures in this file:
//   Account      one customer and their account details, balance and pin
//   Transaction  one money movement with its id, amount, time and new balance
//   Loan         one loan application with its profit rate and instalments
//   Admin        one bank staff member who can log into the admin side
//   AuditEntry   one line of the audit log saying who did what and when
//   SupportRequest  a message a locked out customer sends to the bank staff
//   CashTray     how many notes of each value the atm is holding
//   Result       the yes or no answer plus a message that our functions return
//   Bank         the whole bank, all the lists plus the running id numbers
//
// functions in this file:
//   good   builds a Result that worked, with a message
//   bad    builds a Result that failed, with the reason

#ifndef DATA_H
#define DATA_H

#include <string>
#include <vector>

// how many different note values our atm machine holds
const int NOTE_KINDS = 4;

// the note values, we keep them biggest first so the note picking works
const int NOTE_VALUES[NOTE_KINDS] = {5000, 1000, 500, 100};

// one customer account, this covers every field the project sheet asked for
struct Account {
    std::string accountNo;
    std::string name;
    std::string cnic;
    std::string phone;
    std::string email;
    std::string address;
    int age;

    std::string type;     // "Savings" or "Current"
    std::string status;   // "Active", "Frozen" or "Closed"
    double balance;
    std::string openedOn;

    std::string pinSalt;  // random text saved with the account
    std::string pinHash;  // the mixed code, never the real pin
    int wrongPinCount;

    double withdrawnToday;      // how much has gone out today
    std::string withdrawnDate;  // which day that total belongs to

    std::string lastProfitDate;
    std::string lastLogin;
};

// one money movement, every deposit, withdrawal and transfer makes one of these
struct Transaction {
    std::string id;
    std::string accountNo;
    std::string type;     // "Deposit", "Withdraw", "TransferOut" and so on
    std::string channel;  // "Atm", "Counter" or "System"
    double amount;
    double balanceAfter;
    std::string stamp;
    std::string note;
};

// one loan application, this is a bonus feature from the project sheet
struct Loan {
    std::string id;
    std::string accountNo;
    double principal;
    double ratePercent;   // yearly simple profit rate the bank charges
    int months;
    double outstanding;   // how much is still left to pay back
    std::string status;   // "Pending", "Approved", "Rejected" or "Closed"
    std::string purpose;
    std::string requestedOn;
    std::string decidedOn;
    std::string decidedBy;
};

// one staff member of the bank administration side
struct Admin {
    std::string username;
    std::string fullName;
    std::string passSalt;
    std::string passHash;
    std::string role;     // "Manager" or "Teller"
    std::string createdOn;
    std::string lastLogin;
};

// one line of the audit log, this is about actions not about money
struct AuditEntry {
    std::string id;
    std::string stamp;
    std::string actor;    // the staff username or the customer account number
    std::string role;     // "admin", "customer" or "system"
    std::string action;   // a short code like LOGIN or FREEZE
    std::string details;  // free text that explains what happened
    std::string level;    // "Info", "Warning" or "Alert"
};

// one help message from a customer whose card got locked. the customer cannot
// sign in any more, so this is the only way they can reach the bank from the
// atm screen, and the staff side shows it as a waiting notification
struct SupportRequest {
    std::string id;
    std::string accountNo;
    std::string name;      // copied from the account so the staff list reads well
    std::string phone;     // the number the customer wants to be called back on
    std::string reason;    // why the card is locked, in the customer own words
    std::string status;    // "New" or "Done"
    std::string createdOn;
    std::string handledBy;  // the staff username who dealt with it
    std::string handledOn;
    std::string reply;      // what the staff member did about it
};

// how many notes of each value are sitting inside the atm right now
struct CashTray {
    int counts[NOTE_KINDS];
};

// one row of a note plan, for example three notes of five thousand
struct NotePlan {
    int noteValue;
    int count;
};

// the answer our banking functions give back, so the screen always knows what
// to tell the user
struct Result {
    bool ok;
    std::string message;
};

// the whole bank in one box, main.cpp makes exactly one of these
struct Bank {
    std::string folder;

    std::vector<Account> accounts;
    std::vector<Transaction> transactions;
    std::vector<Loan> loans;
    std::vector<Admin> admins;
    std::vector<AuditEntry> auditLog;
    std::vector<SupportRequest> requests;
    CashTray cash;

    // running numbers so two records can never get the same id
    long nextAccountNumber;
    long nextTransactionNumber;
    long nextLoanNumber;
    long nextAuditNumber;
    long nextRequestNumber;

    // who is signed in at the moment, an empty text means nobody
    std::string loggedInAdmin;
    std::string loggedInAccount;

    // the one time password that is waiting to be typed for a big transfer
    std::string otpCode;
    std::string otpToAccount;
    std::string otpNote;
    double otpAmount;
    long otpIssuedAt;
    int otpWrongTries;

    // the notes the atm handed out last time, used by the receipt screen
    std::vector<NotePlan> lastNotes;
    std::string lastReceiptPath;
};

Result good(std::string message);
Result bad(std::string message);

#endif
