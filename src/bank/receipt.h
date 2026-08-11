// receipt.h
//
// what this file does:
// receipt file generation is one of the bonus features on the project sheet.
// after every withdrawal, deposit or transfer this file writes a small printed
// style slip into the data receipts folder, the same way a real atm prints
// paper. it can also build a mini statement slip.
//
// functions in this file:
//   typeInWords         turns a saved type word like TransferOut into english
//   buildReceiptText    makes the text of a normal transaction receipt
//   buildStatementText  makes the text of a mini statement slip
//   writeReceiptFile    builds the receipt text and saves it into a file
//   writeStatementFile  builds the statement text and saves it into a file

#ifndef RECEIPT_H
#define RECEIPT_H

#include <string>
#include <vector>

#include "core/data.h"

std::string typeInWords(std::string type);
std::string buildReceiptText(Account a, Transaction t, std::vector<NotePlan> notes);
std::string buildStatementText(Account a, std::vector<Transaction> rows);

std::string writeReceiptFile(std::string folder, Account a, Transaction t,
                             std::vector<NotePlan> notes);
std::string writeStatementFile(std::string folder, Account a, std::vector<Transaction> rows);

#endif
