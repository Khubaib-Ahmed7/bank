// gui_app.h
//
// what this file does:
// this file holds the state of the screen, that is which page we are looking at
// and what the user has typed into every text box so far. dear imgui needs plain
// character arrays for its text boxes, so all the form fields live here as fixed
// size arrays.
//
// it also declares the toast messages, which are the little green and red boxes
// that slide in at the bottom right corner after every action.
//
// structures in this file:
//   Toast      one message box with its text, its colour and its time left
//   AppState   the whole screen state plus the Bank data
//
// screen numbers in this file:
//   PAGE_WELCOME       the first screen where you pick admin or atm
//   PAGE_ADMIN_LOGIN   the staff sign in screen
//   PAGE_ATM_LOGIN     the customer card and pin screen
//   PAGE_ADMIN_*       the pages of the bank administration module
//   PAGE_ATM_*         the pages of the atm customer module
//
// functions in this file:
//   startApp        sets every field to a safe starting value and loads the data
//   drawApp         draws one whole frame, this is called again and again
//   sayResult       turns a Result from the banking code into a toast
//   sayMessage      shows a toast with our own text
//   drawToasts      draws and fades the toast messages
//   clearText       empties one character array
//   copyText        copies a normal string into a character array safely
//   goToPage        changes the page and clears the forms of the old page

#ifndef GUI_APP_H
#define GUI_APP_H

#include <string>
#include <vector>

#include "core/data.h"

// the pages of the app, we keep them as plain numbers to stay simple
const int PAGE_WELCOME = 0;
const int PAGE_ADMIN_LOGIN = 1;
const int PAGE_ATM_LOGIN = 2;
// the locked card help screen, it is before the sign in so a customer who
// cannot get in any more can still reach it
const int PAGE_ATM_HELP = 3;

const int PAGE_ADMIN_DASHBOARD = 10;
const int PAGE_ADMIN_ACCOUNTS = 11;
const int PAGE_ADMIN_OPEN = 12;
const int PAGE_ADMIN_COUNTER = 13;
const int PAGE_ADMIN_TRANSACTIONS = 14;
const int PAGE_ADMIN_LOANS = 15;
const int PAGE_ADMIN_ATM = 16;
const int PAGE_ADMIN_STAFF = 17;
const int PAGE_ADMIN_AUDIT = 18;
const int PAGE_ADMIN_REPORTS = 19;
const int PAGE_ADMIN_REQUESTS = 20;

const int PAGE_ATM_MENU = 30;
const int PAGE_ATM_BALANCE = 31;
const int PAGE_ATM_WITHDRAW = 32;
const int PAGE_ATM_DEPOSIT = 33;
const int PAGE_ATM_TRANSFER = 34;
const int PAGE_ATM_STATEMENT = 35;
const int PAGE_ATM_PIN = 36;
const int PAGE_ATM_LOAN = 37;
const int PAGE_ATM_RECEIPT = 38;

// one little message box that appears at the bottom right of the window
struct Toast {
    std::string text;
    bool ok;
    float secondsLeft;
};

// everything the screen needs to remember between frames
struct AppState {
    Bank bank;
    int page;
    std::vector<Toast> toasts;

    // the sign in forms
    char adminUser[64];
    char adminPass[64];
    char atmAccount[24];
    char atmPin[8];

    // the locked card help form on the atm side and the request the staff
    // member has opened on the admin side
    char helpAccount[24];
    char helpCnic[20];
    char helpPhone[20];
    char helpReason[200];
    std::string pickedRequest;
    char requestReply[120];
    bool requestOnlyNew;

    // the open new account form
    char newName[64];
    char newCnic[20];
    char newPhone[20];
    char newEmail[64];
    char newAddress[96];
    char newAge[8];
    char newDeposit[24];
    char newPin[8];
    char newPin2[8];
    int newType;

    // the accounts table and the panel on its right
    char searchText[64];
    bool filterActive;
    bool filterFrozen;
    bool filterClosed;
    bool filterSavings;
    bool filterCurrent;
    std::string pickedAccount;
    char editPhone[20];
    char editEmail[64];
    char editAddress[96];
    char resetPinBox[8];

    // the counter deposit and withdraw screen
    char counterAccount[24];
    char counterAmount[24];

    // the all transactions screen
    char txSearch[64];
    int txTypeFilter;

    // the staff screen
    char staffUser[64];
    char staffName[64];
    char staffPass[64];
    int staffRole;

    // the atm cash tray screen
    int refillNoteChoice;
    char refillCount[8];

    // the audit log screen
    char auditSearch[64];

    // the loans screen on the admin side
    std::string pickedLoan;
    char rejectReason[80];

    // the atm withdraw, deposit and transfer screens
    char withdrawAmount[24];
    char depositAmount[24];
    char transferTo[24];
    char transferAmount[24];
    char transferNote[64];
    char transferOtp[12];
    bool waitingForOtp;

    // the atm change pin screen
    char oldPinBox[8];
    char newPinBox[8];
    char newPinBox2[8];

    // the atm loan screen
    char loanAmount[24];
    char loanPurpose[96];
    int loanMonthsChoice;
    char loanRepayAmount[24];

    // the atm history screen
    char historySearch[64];
    bool historyCredits;
    bool historyDebits;
};

void startApp(AppState& app);
void drawApp(AppState& app);

void sayResult(AppState& app, Result r);
void sayMessage(AppState& app, std::string text, bool ok);
void drawToasts(AppState& app);

void clearText(char* buffer, int size);
void copyText(char* buffer, int size, std::string text);
void goToPage(AppState& app, int page);

// these three live in their own files but every one of them is called from here
void drawWelcomePage(AppState& app);
void drawAdminLoginPage(AppState& app);
void drawAtmLoginPage(AppState& app);
void drawAtmHelpPage(AppState& app);
void drawAdminArea(AppState& app);
void drawAtmArea(AppState& app);

#endif
