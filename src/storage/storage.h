// storage.h
//
// what this file does:
// this file is the file handling part of our project. it turns every structure
// into one line of text and back again, and it loads and saves all the data
// files inside the data folder. because every banking function calls a save
// function straight after it changes something, nothing is ever lost when the
// program is closed.
//
// we look records up by their position in the list, so most find functions give
// back an index number, and they give back minus one when nothing was found.
//
// functions in this file:
//   fileExists         true when the file is already on the disk
//   readFileLines      reads a data file and skips blank and comment lines
//   writeFileLines     writes the header and all the lines, replacing the file
//   appendFileLine     adds one line at the end of a file
//   writeTextFile      writes a whole block of text, used for receipts
//   accountToLine      packs one account into a single line
//   lineToAccount      reads one line back into an account
//   transactionToLine  packs one transaction into a single line
//   lineToTransaction  reads one line back into a transaction
//   loanToLine         packs one loan into a single line
//   lineToLoan         reads one line back into a loan
//   adminToLine        packs one staff member into a single line
//   lineToAdmin        reads one line back into a staff member
//   auditToLine        packs one audit entry into a single line
//   lineToAudit        reads one line back into an audit entry
//   requestToLine      packs one customer help request into a single line
//   lineToRequest      reads one line back into a help request
//   loadBank           reads every data file at program start
//   saveEverything     writes every data file back to the disk
//   saveAccounts       writes only accounts.txt
//   saveTransactions   writes only transactions.txt
//   saveLoans          writes only loans.txt
//   saveAdmins         writes only admins.txt
//   saveRequests       writes only requests.txt
//   saveCashTray       writes only cashtray.txt
//   saveCounters       writes the next id numbers so ids never repeat
//   findAccountIndex   position of one account in the list, or minus one
//   findAdminIndex     position of one staff member, or minus one
//   findLoanIndex      position of one loan, or minus one
//   findRequestIndex   position of one help request, or minus one
//   cnicAlreadyUsed    true when this cnic already has an open account
//   newAccountNo       makes the next account number
//   newTransactionId   makes the next transaction id
//   newLoanId          makes the next loan id
//   newAuditId         makes the next audit id
//   newRequestId       makes the next help request id
//   addAudit           writes one line into the audit log
//   addTransaction     saves one money movement and returns it
//   seedDemoData       builds a small demo bank on the very first run

#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include <vector>

#include "core/data.h"

// plain file helpers
bool fileExists(std::string path);
std::vector<std::string> readFileLines(std::string path);
bool writeFileLines(std::string path, std::string header, std::vector<std::string> lines);
bool appendFileLine(std::string path, std::string line);
bool writeTextFile(std::string path, std::string text);

// turning one record into a line and back again
std::string accountToLine(Account a);
bool lineToAccount(std::string line, Account& out);
std::string transactionToLine(Transaction t);
bool lineToTransaction(std::string line, Transaction& out);
std::string loanToLine(Loan l);
bool lineToLoan(std::string line, Loan& out);
std::string adminToLine(Admin a);
bool lineToAdmin(std::string line, Admin& out);
std::string auditToLine(AuditEntry e);
bool lineToAudit(std::string line, AuditEntry& out);
std::string requestToLine(SupportRequest r);
bool lineToRequest(std::string line, SupportRequest& out);

// loading and saving the whole bank
void loadBank(Bank& bank);
void saveEverything(Bank& bank);
void saveAccounts(Bank& bank);
void saveTransactions(Bank& bank);
void saveLoans(Bank& bank);
void saveAdmins(Bank& bank);
void saveRequests(Bank& bank);
void saveCashTray(Bank& bank);
void saveCounters(Bank& bank);

// searching inside the lists
int findAccountIndex(Bank& bank, std::string accountNo);
int findAdminIndex(Bank& bank, std::string username);
int findLoanIndex(Bank& bank, std::string loanId);
int findRequestIndex(Bank& bank, std::string requestId);
bool cnicAlreadyUsed(Bank& bank, std::string cnic, std::string exceptAccountNo);

// making new id numbers
std::string newAccountNo(Bank& bank);
std::string newTransactionId(Bank& bank);
std::string newLoanId(Bank& bank);
std::string newAuditId(Bank& bank);
std::string newRequestId(Bank& bank);

// writing new records
void addAudit(Bank& bank, std::string actor, std::string role,
              std::string action, std::string details, std::string level);
Transaction addTransaction(Bank& bank, int accountIndex, std::string type,
                           std::string channel, double amount, std::string note);

void seedDemoData(Bank& bank);

#endif
