// test_logic.cpp
//
// what this file does:
// this is a small test program that checks our banking rules without opening
// any window. it makes a bank inside a folder called testdata, then tries every
// rule from the project sheet, both the ways that should work and the ways that
// should be refused. at the end it prints how many checks passed.
//
// we wrote it because clicking through the window by hand after every change
// was slow, and because it proves in viva that the rules really work.
//
// build and run it with:
//   ./build.sh test
//
// functions in this file:
//   check       prints one line, ok or FAIL, and counts the answer
//   freshBank   makes an empty Bank structure pointing at the testdata folder
//   main        runs every check in order and prints the final score

#include <cstdio>
#include <string>

#include "bank/admin_ops.h"
#include "bank/atm_ops.h"
#include "core/data.h"
#include "core/helpers.h"
#include "bank/loan_ops.h"
#include "bank/receipt.h"
#include "bank/reports.h"
#include "core/rules.h"
#include "bank/support_ops.h"
#include "storage/storage.h"

static int passedCount = 0;
static int failedCount = 0;

// prints one test line and remembers whether it worked
static void check(std::string what, bool didItWork, std::string extra) {
    if (didItWork) {
        passedCount++;
        printf("  ok    %s\n", what.c_str());
    } else {
        failedCount++;
        printf("  FAIL  %s   %s\n", what.c_str(), extra.c_str());
    }
}

// gives back an empty bank with every field at a safe starting value
static Bank freshBank() {
    Bank b;
    b.folder = "testdata";
    b.nextAccountNumber = 1001;
    b.nextTransactionNumber = 1;
    b.nextLoanNumber = 1;
    b.nextAuditNumber = 1;
    b.nextRequestNumber = 1;
    b.loggedInAdmin = "";
    b.loggedInAccount = "";
    b.otpCode = "";
    b.otpToAccount = "";
    b.otpNote = "";
    b.otpAmount = 0;
    b.otpIssuedAt = 0;
    b.otpWrongTries = 0;
    b.lastReceiptPath = "";
    for (int i = 0; i < NOTE_KINDS; i++) b.cash.counts[i] = 0;
    return b;
}

int main() {
    Bank bank = freshBank();
    loadBank(bank);

    printf("\n== staff login\n");
    check("wrong password is refused", !adminLogin(bank, "admin", "wrong").ok, "");
    check("right password is accepted", adminLogin(bank, "admin", "admin123").ok, "");

    printf("\n== opening an account, every rule\n");
    NewAccountForm form;
    form.name = "Test User";
    form.cnic = "1111122222333";
    form.phone = "03001112222";
    form.email = "test@mail.com";
    form.address = "somewhere in lahore";
    form.age = 25;
    form.type = "Savings";
    form.openingDeposit = "10000";
    form.pin = "5678";
    form.confirmPin = "5678";

    std::string madeNo = "";

    NewAccountForm shortCnic = form;
    shortCnic.cnic = "123";
    check("a short cnic is refused", !openAccount(bank, shortCnic, madeNo).ok, "");

    NewAccountForm easyPin = form;
    easyPin.pin = "1234";
    easyPin.confirmPin = "1234";
    check("an easy pin is refused", !openAccount(bank, easyPin, madeNo).ok, "");

    NewAccountForm tooYoung = form;
    tooYoung.age = 15;
    check("a customer under 18 is refused", !openAccount(bank, tooYoung, madeNo).ok, "");

    NewAccountForm smallDeposit = form;
    smallDeposit.openingDeposit = "100";
    check("a deposit below the minimum is refused", !openAccount(bank, smallDeposit, madeNo).ok, "");

    NewAccountForm sameCnic = form;
    sameCnic.cnic = "3520112345671";
    check("a cnic that already has an account is refused",
          !openAccount(bank, sameCnic, madeNo).ok, "");

    check("a correct form makes the account", openAccount(bank, form, madeNo).ok, "");
    check("the account number looks right",
          madeNo.size() == 10 && madeNo.substr(0, 2) == "10", madeNo);

    printf("\n== the counter desk\n");
    check("a deposit works", counterDeposit(bank, madeNo, "5000").ok, "");

    int where = findAccountIndex(bank, madeNo);
    check("the balance is now 15000", bank.accounts[where].balance == 15000.0, "");
    check("taking out too much is refused", !counterWithdraw(bank, madeNo, "20000").ok, "");
    check("a normal withdrawal works", counterWithdraw(bank, madeNo, "1000").ok, "");
    check("the balance is now 14000", bank.accounts[where].balance == 14000.0, "");

    printf("\n== what a teller is not allowed to do\n");
    adminLogin(bank, "teller", "teller123");
    check("a teller cannot freeze an account", !setAccountFrozen(bank, madeNo, true).ok, "");
    check("a teller cannot unlock a card", !unlockAccount(bank, madeNo).ok, "");
    check("a teller cannot issue a new pin", !resetCustomerPin(bank, madeNo, "8462").ok, "");
    check("a teller cannot close an account", !closeAccount(bank, madeNo).ok, "");
    check("a teller cannot add staff",
          !createStaff(bank, "newone", "New Person", "secret123", "Teller").ok, "");
    check("a teller cannot refill the atm", !refillAtm(bank, 1000, 10).ok, "");
    check("a teller can still take a deposit", counterDeposit(bank, madeNo, "1000").ok, "");
    check("a teller can pay out a small amount", counterWithdraw(bank, madeNo, "1000").ok, "");
    check("a teller cannot pay out more than the teller limit",
          !counterWithdraw(bank, madeNo, "60000").ok, "");
    check("the refusal was written into the audit log",
          bank.auditLog[bank.auditLog.size() - 1].action == "DENIED",
          bank.auditLog[bank.auditLog.size() - 1].action);

    adminLogin(bank, "admin", "admin123");
    counterDeposit(bank, madeNo, "60000");
    check("a manager can pay out the same big amount",
          counterWithdraw(bank, madeNo, "60000").ok, "");
    check("a manager can freeze and unfreeze", setAccountFrozen(bank, madeNo, true).ok, "");
    check("the account is frozen again",
          bank.accounts[findAccountIndex(bank, madeNo)].status == "Frozen", "");
    check("a manager can unfreeze it", setAccountFrozen(bank, madeNo, false).ok, "");

    printf("\n== the atm locks a card after 3 wrong pins\n");
    check("wrong pin one", !atmLogin(bank, madeNo, "1111").ok, "");
    check("wrong pin two", !atmLogin(bank, madeNo, "2222").ok, "");
    check("wrong pin three locks the card", !atmLogin(bank, madeNo, "3333").ok, "");
    check("the account is now frozen", bank.accounts[findAccountIndex(bank, madeNo)].status == "Frozen", "");
    check("even the right pin is refused while frozen", !atmLogin(bank, madeNo, "5678").ok, "");

    printf("\n== the locked out customer asks the bank for help\n");
    check("a wrong cnic is refused",
          !submitUnlockRequest(bank, madeNo, "9999988888777", "03001112222", "help me").ok, "");
    check("a bad phone number is refused",
          !submitUnlockRequest(bank, madeNo, "1111122222333", "123", "help me").ok, "");
    check("an account number that does not exist is refused",
          !submitUnlockRequest(bank, "9999999999", "1111122222333", "03001112222", "help").ok, "");
    check("a correct request reaches the bank",
          submitUnlockRequest(bank, madeNo, "1111122222333", "03001112222",
                              "i forgot my pin and the machine blocked my card").ok, "");
    check("the staff side has one waiting request", newRequestCount(bank) == 1, "");
    check("the same customer cannot send it twice",
          !submitUnlockRequest(bank, madeNo, "1111122222333", "03001112222", "again").ok, "");

    std::string requestId = bank.requests[0].id;
    check("the request kept the customer name",
          bank.requests[0].name == "Test User", bank.requests[0].name);
    adminLogin(bank, "teller", "teller123");
    check("a teller cannot answer an unlock request",
          !resolveRequest(bank, requestId, true, "let them back in").ok, "");
    check("the card is still locked after the teller tried",
          bank.accounts[findAccountIndex(bank, madeNo)].status == "Frozen", "");

    adminLogin(bank, "admin", "admin123");
    check("a manager closes it and unlocks the card",
          resolveRequest(bank, requestId, true, "checked the cnic and called back").ok, "");
    check("nothing is waiting any more", newRequestCount(bank) == 0, "");
    check("the same request cannot be closed twice",
          !resolveRequest(bank, requestId, true, "again").ok, "");
    check("the account is active again",
          bank.accounts[findAccountIndex(bank, madeNo)].status == "Active", "");

    check("a staff member can unlock it", unlockAccount(bank, madeNo).ok, "");
    check("the customer can sign in again", atmLogin(bank, madeNo, "5678").ok, "");
    check("a card that is not locked cannot ask for help",
          !submitUnlockRequest(bank, madeNo, "1111122222333", "03001112222", "just asking").ok, "");

    printf("\n== the atm withdrawal rules\n");
    check("an amount that is not a multiple of 100 is refused", !atmWithdraw(bank, "1550").ok, "");
    check("zero is refused", !atmWithdraw(bank, "0").ok, "");

    double cashBefore = totalCashInAtm(bank);
    check("a normal withdrawal works", atmWithdraw(bank, "5000").ok, "");
    check("the machine really lost that cash", totalCashInAtm(bank) == cashBefore - 5000.0, "");
    check("the notes were written down", bank.lastNotes.size() > 0, "");
    check("a receipt file was written",
          bank.lastReceiptPath != "" && fileExists(bank.lastReceiptPath), bank.lastReceiptPath);

    where = findAccountIndex(bank, madeNo);
    check("the daily total was counted", bank.accounts[where].withdrawnToday == 5000.0, "");
    check("going over the daily limit is refused", !atmWithdraw(bank, "25000").ok, "");

    printf("\n== the atm deposit\n");
    cashBefore = totalCashInAtm(bank);
    check("a deposit works", atmDeposit(bank, "2000").ok, "");
    check("the machine really gained that cash", totalCashInAtm(bank) == cashBefore + 2000.0, "");

    printf("\n== transfers\n");
    bool needsCode = false;
    check("sending to yourself is refused",
          !startTransfer(bank, madeNo, "500", "test", needsCode).ok, "");
    check("sending to an account that does not exist is refused",
          !startTransfer(bank, "9999999999", "500", "test", needsCode).ok, "");

    double theirBalance = bank.accounts[findAccountIndex(bank, "1000001001")].balance;
    check("a small transfer goes straight through",
          startTransfer(bank, "1000001001", "1000", "gift", needsCode).ok, "");
    check("no code was asked for", needsCode == false, "");
    check("the other account was credited",
          bank.accounts[findAccountIndex(bank, "1000001001")].balance == theirBalance + 1000.0, "");

    printf("\n== the one time code on a large transfer\n");
    atmLogout(bank);
    atmLogin(bank, "1000001002", "1357");
    check("a large transfer asks for a code",
          startTransfer(bank, "1000001001", "60000", "big one", needsCode).ok, "");
    check("the code flag is on", needsCode == true, "");
    check("a 6 digit code was made", bank.otpCode.size() == 6, "");
    check("a wrong code is refused", !confirmTransfer(bank, "000000").ok, "");
    check("the right code finishes the transfer", confirmTransfer(bank, bank.otpCode).ok, "");

    printf("\n== changing the pin\n");
    check("a wrong old pin is refused", !changeCustomerPin(bank, "0000", "4682", "4682").ok, "");
    check("two new pins that differ are refused",
          !changeCustomerPin(bank, "1357", "4682", "4683").ok, "");
    check("an easy new pin is refused", !changeCustomerPin(bank, "1357", "1234", "1234").ok, "");
    check("a good new pin is saved", changeCustomerPin(bank, "1357", "4682", "4682").ok, "");

    atmLogout(bank);
    check("the new pin signs in", atmLogin(bank, "1000001002", "4682").ok, "");

    printf("\n== loans\n");
    check("a loan that is too small is refused",
          !requestLoan(bank, "1000001002", "500", 12, "i need some money").ok, "");
    check("a term we do not offer is refused",
          !requestLoan(bank, "1000001002", "50000", 7, "i need some money").ok, "");
    check("a correct application is accepted",
          requestLoan(bank, "1000001002", "50000", 12, "buy a laptop for study").ok, "");
    check("a second application is refused",
          !requestLoan(bank, "1000001002", "20000", 12, "one more please").ok, "");
    check("one application is waiting", pendingLoanCount(bank) == 1, "");

    std::string loanId = bank.loans[0].id;
    adminLogin(bank, "teller", "teller123");
    check("a teller cannot approve a loan", !approveLoan(bank, loanId).ok, "");

    adminLogin(bank, "admin", "admin123");
    double beforeLoan = bank.accounts[findAccountIndex(bank, "1000001002")].balance;
    check("a manager can approve a loan", approveLoan(bank, loanId).ok, "");
    check("the money went into the account",
          bank.accounts[findAccountIndex(bank, "1000001002")].balance == beforeLoan + 50000.0, "");

    Loan theLoan = bank.loans[findLoanIndex(bank, loanId)];
    check("the amount owed equals the total payable",
          theLoan.outstanding == loanTotalPayable(theLoan), "");
    check("50000 over 12 months at 12 percent is 56000",
          loanTotalPayable(theLoan) == 56000.0, std::to_string(loanTotalPayable(theLoan)));
    check("an instalment can be paid", repayLoan(bank, loanId, "6000").ok, "");
    check("the amount owed went down",
          bank.loans[findLoanIndex(bank, loanId)].outstanding == 50000.0, "");

    printf("\n== closing an account\n");
    check("an account with money in it cannot be closed", !closeAccount(bank, madeNo).ok, "");

    printf("\n== the savings profit run\n");
    Result profit = runProfitForAll(bank);
    printf("        the profit run said: %s\n", profit.message.c_str());

    printf("\n== reports and saving to file\n");
    BankSummary summary = makeSummary(bank);
    check("the summary counts every account",
          summary.totalAccounts == (int)bank.accounts.size(), "");

    std::string reportPath = exportReportFile(bank);
    check("the report file was written", reportPath != "" && fileExists(reportPath), reportPath);

    saveEverything(bank);

    // now we load the whole bank again from the files, like closing the program
    // and opening it later, and check nothing was lost
    Bank second = freshBank();
    loadBank(second);

    check("the accounts came back", second.accounts.size() == bank.accounts.size(), "");
    check("the transactions came back", second.transactions.size() == bank.transactions.size(), "");
    check("the loans came back", second.loans.size() == bank.loans.size(), "");
    check("the help requests came back", second.requests.size() == bank.requests.size(), "");
    check("the balances survived",
          second.accounts[findAccountIndex(second, madeNo)].balance ==
              bank.accounts[findAccountIndex(bank, madeNo)].balance, "");
    check("the atm cash survived", totalCashInAtm(second) == totalCashInAtm(bank), "");
    check("the pin still works after loading again",
          atmLogin(second, "1000001002", "4682").ok, "");

    printf("\n== money handling\n");
    check("1234567.5 prints nicely",
          formatMoney(1234567.5) == "Rs. 1,234,567.50", formatMoney(1234567.5));

    double amount = 0;
    check("1,500.50 is read correctly", readMoney("1,500.50", amount) && amount == 1500.5, "");
    check("letters are refused", !readMoney("12ab", amount), "");
    check("two dots are refused", !readMoney("1.2.3", amount), "");

    printf("\n=====================================\n");
    printf("passed %d, failed %d\n\n", passedCount, failedCount);

    if (failedCount > 0) return 1;
    return 0;
}
