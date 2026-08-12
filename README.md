# Nova Bank — Banking System and ATM Simulation

A C++ group project for FOCP. One program holds **both** modules the project sheet asks for:

- **Bank Administration** — staff sign in, open and manage accounts, counter deposits and
  withdrawals, loans, ATM cash refills, reports and an audit log.
- **ATM Customer Machine** — card and PIN sign in, withdraw, deposit, transfer with a one time
  code, mini statement, change PIN and loans.

Both modules read and write **the same account files**, so anything one side does the other
side sees immediately. Everything is saved to disk the moment it changes.

The whole thing is written in **C++ only**. The single outside library is
[Dear ImGui](https://github.com/ocornut/imgui), which is itself C++, and it is what turns the
project into a real desktop window instead of a console menu.

---

## 1. What it looks like

A real resizable desktop window with a dark banking dashboard theme:

- a side menu with ten admin pages
- stat cards, a hand drawn 7 day bar chart with hover tooltips, sortable style tables
- an ATM screen with big touch style tiles, a number pad and a printed paper receipt
- green and red toast messages that slide in after every action

---

## 2. Building and running

### What you need first

| Thing | Why |
|---|---|
| A C++17 compiler | g++, clang or MSVC |
| CMake 3.16 or newer | to make the build files |
| GLFW 3 | opens the desktop window |

Installing GLFW:

```bash
# mac
brew install glfw cmake pkg-config

# ubuntu or debian
sudo apt install build-essential cmake pkg-config libglfw3-dev

# windows, easiest with vcpkg
vcpkg install glfw3
```

### Build and run

```bash
./build.sh          # just build
./build.sh run      # build then start the program
./build.sh test     # build then run the rule tests
./build.sh clean    # delete the build folder
```

Or the plain CMake way if you prefer:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
./build/NovaBank
```

Dear ImGui is already inside `external/imgui`, so there is nothing to download.

### First run

The very first time you start it, the program notices the `data` folder is empty and builds a
small demo bank so the screens are not blank. Delete the `data` folder any time you want a
clean start.

**Demo logins**

| Who | Username | Password |
|---|---|---|
| Manager (can do everything) | `admin` | `admin123` |
| Teller (counter work only) | `teller` | `teller123` |

| Customer | Account number | PIN |
|---|---|---|
| Ayesha Khan (savings) | `1000001001` | `2468` |
| Bilal Ahmed (current) | `1000001002` | `1357` |
| Sana Malik (savings) | `1000001003` | `9753` |

---

## 3. Every feature, and where the code lives

### A. Bank Administration module

| Feature | Where |
|---|---|
| Staff sign in with a protected password | `adminLogin` in `admin_ops.cpp` |
| Two staff roles, manager and teller | `createStaff`, `managerOnly` in `admin_ops.cpp` |
| Open a new account, every field checked | `openAccount` in `admin_ops.cpp` |
| Search accounts by name, number, cnic or phone | `searchAccounts` in `admin_ops.cpp` |
| Filter by status and by account type | `AccountFilter` in `admin_ops.h` |
| Edit customer contact details | `updateAccountDetails` |
| Freeze and unfreeze an account (manager only) | `setAccountFrozen` |
| Clear a card that locked itself (manager only) | `unlockAccount` |
| See the unlock requests, answer them (manager only) | `listRequests`, `resolveRequest` in `support_ops.cpp` |
| Give a customer a brand new PIN (manager only) | `resetCustomerPin` |
| Close an account, with safety checks (manager only) | `closeAccount` |
| Counter deposit and withdrawal | `counterDeposit`, `counterWithdraw` |
| Every transaction in the bank, searchable | `drawTransactions` in `gui_admin.cpp` |
| Approve or reject a loan | `approveLoan`, `rejectLoan` in `loan_ops.cpp` |
| Refill the ATM with notes | `refillAtm` in `admin_ops.cpp` |
| Dashboard with charts and totals | `makeSummary`, `lastDaysTotals` in `reports.cpp` |
| Full bank report saved to a text file | `exportReportFile` in `reports.cpp` |

### B. ATM Customer module

| Feature | Where |
|---|---|
| Sign in with account number and PIN | `atmLogin` in `atm_ops.cpp` |
| Balance enquiry with limits shown | `drawBalance` in `gui_atm.cpp` |
| Withdraw cash, five separate rule checks | `atmWithdraw` in `atm_ops.cpp` |
| Deposit cash | `atmDeposit` |
| Transfer to another account | `startTransfer`, `confirmTransfer` |
| Mini statement, searchable | `miniStatement`, `searchHistory` |
| Change PIN | `changeCustomerPin` |
| Apply for a loan and pay instalments | `requestLoan`, `repayLoan` in `loan_ops.cpp` |
| Contact the bank when the card is locked | `submitUnlockRequest` in `support_ops.cpp` |

### Bonus features (all of them are done)

| Bonus feature from the sheet | How we did it |
|---|---|
| **Hidden PIN entry** | every PIN box uses `ImGuiInputTextFlags_Password`, so only stars show. `labelledPassword` in `gui_widgets.cpp` |
| **Automatic account locking** | three wrong PINs and the account status becomes Frozen. Only staff can unlock it. `atmLogin` in `atm_ops.cpp` |
| **Locked card help desk** | a customer whose card was blocked cannot sign in any more, so the ATM sign in screen has a help form. They give their account number, their CNIC and a phone number, the request lands in `data/requests.txt`, and the staff side shows an amber count on the side menu, a red line on the dashboard and a toast the moment a staff member signs in. One click unlocks the card and closes the request. `support_ops.cpp` |
| **ATM cash inventory** | the machine holds real counts of Rs. 5000, 1000, 500 and 100 notes. A withdrawal only succeeds when the machine can actually make that amount, using the greedy biggest note first method. `planNotes`, `canAtmPay` in `atm_ops.cpp` |
| **Receipt file generation** | every withdrawal, deposit and transfer writes a printed style slip into `data/receipts`. `receipt.cpp` |
| **Savings profit calculation** | 4.5 percent a year, paid once every 30 days into active savings accounts, each payment writes its own transaction. `runProfitForAll` in `reports.cpp` |
| **Transaction search and filter** | both sides have search boxes, plus filters by kind, by credit or debit and by date. `searchHistory`, `drawTransactions` |
| **OTP for large transfers** | anything above Rs. 50,000 needs a 6 digit code that lives 2 minutes and allows 3 tries. `startTransfer`, `confirmTransfer` |
| **Audit log** | every sign in, failed PIN, freeze, loan decision and refill is written to `data/audit.txt` with a level of Info, Warning or Alert. `addAudit` in `storage.cpp` |
| **PIN and data protection** | no PIN or password is ever stored as plain text. Each one gets a random salt, then salt and PIN are mixed together 3000 times into a hex code, and only that code is saved. `hashPin`, `checkPin` in `helpers.cpp` |
| **Loan management** | apply, approve, reject, disburse, instalments, progress bar, one loan at a time, lending capped at five times the balance. `loan_ops.cpp` |
| **GUI version** | the entire project is the GUI version |

### Extra features we added ourselves

- Two staff roles with a real difference between them, every risky action goes
  through one `managerOnly` gate that also writes a `DENIED` line into the audit log
- A live note plan preview: type an amount and the withdraw screen shows which notes will come out **before** you press the button
- A number pad on the ATM sign in screen
- Toast messages instead of a wall of console text
- A minimum balance rule that differs by account type
- A daily withdrawal limit that resets by itself when the date changes
- A bank report and a mini statement that can both be exported as text files
- A teller cash limit, a teller may only pay out Rs. 50,000 at a time
- A test program with 100 checks that proves the rules work (`./build.sh test`)

---

## 4. Business rules (section 4 of the project sheet)

| Rule | What we enforce |
|---|---|
| Unique records | one open account per CNIC, account numbers come from a saved counter so they can never repeat |
| PIN | exactly 4 digits, no `1234` or `4321` style guesses, no four identical digits, stored salted and hashed, 3 wrong tries locks the card |
| Money input | must be a clean number above zero, read by our own parser so letters and double dots are refused |
| Withdrawal | must be a multiple of 100, minimum balance must stay in the account, daily limit must not be crossed, the ATM must physically hold those notes |
| Account status | only an Active account can move money, Frozen and Closed are blocked everywhere |
| Staff permissions | a teller may open accounts, edit contact details, take deposits and pay out up to Rs. 50,000. Freezing, closing, unlocking a card, issuing a new PIN, answering an unlock request, adding staff, loan decisions, the ATM refill, the profit run, the report export and the audit log are all manager only, and a refused attempt is written to the audit log |
| Unlock request | only a locked account can send one, the CNIC must match the account, a call back number is required and one waiting request per account is allowed |
| Transfer | receiving account must exist and be Active, cannot send to yourself, minimum balance protected, both sides get their own transaction row |
| Persistence | every function saves its file straight after it changes something, so closing the program never loses anything |

Other rules we chose: savings keep Rs. 500 and can take Rs. 25,000 a day, current keep
Rs. 1,000 and can take Rs. 50,000 a day, customers must be 18 or older, an account with money
or an unpaid loan cannot be closed.

---

## 5. How the code is organised

```
BANKING_SYSTEM/
├── CMakeLists.txt          how to build everything
├── build.sh                one command build, run, test and clean
├── README.md               this file
├── data/                   made on first run, all the saved records
│   ├── accounts.txt        one line per customer account
│   ├── transactions.txt    one line per money movement
│   ├── loans.txt           one line per loan application
│   ├── admins.txt          one line per staff member
│   ├── cashtray.txt        how many notes the atm holds
│   ├── counters.txt        the next id numbers so ids never repeat
│   ├── audit.txt           one line per action anybody did
│   ├── requests.txt        one line per locked card help request
│   ├── receipts/           printed slips written by the atm
│   └── reports/            exported bank reports
├── external/imgui/         the dear imgui library
├── tests/
│   └── test_logic.cpp      100 checks over all the banking rules
└── src/
    ├── main.cpp            opens the window and runs the drawing loop
    │
    ├── core/               things the whole project needs
    │   ├── data.h          all the structures, Account, Transaction, Loan, Bank
    │   ├── helpers.h/.cpp  text, money, date, hashing, small maths
    │   └── rules.h/.cpp    every business rule as one small function
    │
    ├── storage/            the only folder that touches the disk
    │   └── storage.h/.cpp  load and save, id numbers, the audit log
    │
    ├── bank/               the banking rules, no window code at all
    │   ├── admin_ops.h/.cpp   the whole bank administration module
    │   ├── atm_ops.h/.cpp     the whole atm customer module
    │   ├── loan_ops.h/.cpp    loan apply, approve, reject and repay
    │   ├── support_ops.h/.cpp the locked card help requests
    │   ├── reports.h/.cpp     dashboard numbers, charts, the profit run
    │   └── receipt.h/.cpp     the printed slips
    │
    └── gui/                everything you can see, and nothing else
        ├── gui_theme.h/.cpp    colours, rounding and fonts
        ├── gui_widgets.h/.cpp  our cards, badges, bar chart and buttons
        ├── gui_app.h/.cpp      screen state, the side menu, the page router
        ├── gui_login.cpp       the welcome and both sign in screens
        ├── gui_admin.cpp       all eleven admin pages
        └── gui_atm.cpp         all nine atm screens
```

### The idea behind the layout

The four folders **are** the four layers, and each layer only ever talks to the one
below it. You can see this in any include line, because the path names the layer:

```
  src/gui/         draws things and reads clicks, changes no data by itself
      ↓ calls
  src/bank/        every banking rule and calculation
      ↓ calls
  src/storage/     turns each record into a line of text and back again
      ↓ uses
  src/core/        structures, helpers and the rule checks, used by everyone
```

```cpp
// the top of src/gui/gui_admin.cpp, the folders tell you the whole story
#include "bank/admin_ops.h"
#include "core/rules.h"
#include "storage/storage.h"
```

Nothing in `bank/` or `storage/` includes anything from `gui/`. That is why the same
`openAccount` function is used by the window **and** by the test program, and why the
test program builds without any window code at all.

### Style choices

The code is written in plain simple C++ on purpose, so every member can read and explain any
line during viva:

- plain `struct` boxes for data, free functions for the work, no classes and no inheritance
- account type and status are saved as plain words like `Savings` and `Active`, so the data
  files can be read in Notepad without running anything
- records are found by their position in the list, and a missing record returns `-1`
- money is kept as a `double` of rupees, and formatting rounds once through paisa in
  `formatMoney`, which keeps the code simple and the printed amounts exact to two decimals
- every file starts with a comment saying what the file does and listing each function

---

## 6. Dividing the work between three members

Every member owns a full vertical slice, that is the rules **and** the screens for their
part, so nobody is stuck waiting for somebody else, and each member can demo their own
feature end to end.

### Member 1 — Foundation, files and the data layer

**Owns:** `helpers.h/.cpp`, `data.h`, `rules.h/.cpp`, `storage.h/.cpp`, `main.cpp`,
`CMakeLists.txt`, `build.sh`, `tests/test_logic.cpp`

**Responsible for**
- all the structures, so the other two agree on what an Account is
- reading and writing every data file, and the line format of each record
- the salted PIN hashing and the account locking data
- every business rule function in `rules.cpp`
- account, transaction, loan and audit id numbers
- the demo bank that appears on first run
- the test program

**Can demo in viva:** open `accounts.txt` and read a record out loud, show that no PIN appears
anywhere in it, delete the data folder and show the bank rebuild itself, run `./build.sh test`
and show 100 checks pass.

### Member 2 — Bank Administration module

**Owns:** `admin_ops.h/.cpp`, `reports.h/.cpp`, the approve and reject half of
`loan_ops.cpp`, `gui_admin.cpp`, `gui_theme.cpp`

**Responsible for**
- staff sign in and the two staff roles
- opening, searching, editing, freezing and closing accounts
- the counter desk deposits and withdrawals
- ATM cash refills
- the dashboard numbers, the 7 day chart, the top customers list
- the savings profit run and the exported bank report
- the audit log page
- the whole colour theme

**Can demo in viva:** open a new account and show each validation message one by one, freeze
an account and then fail to use it at the ATM, approve a loan and watch the money land, run
the profit payment, export a report and open the text file.

### Member 3 — ATM Customer module

**Owns:** `atm_ops.h/.cpp`, `receipt.h/.cpp`, the apply and repay half of `loan_ops.cpp`,
`gui_atm.cpp`, `gui_login.cpp`, `gui_widgets.h/.cpp`

**Responsible for**
- customer sign in and the three wrong PIN lock
- withdrawal with all five checks and the real note counting
- deposit, transfer and the one time code
- change PIN
- the mini statement and the history search
- the printed receipt and statement files
- loan applications and instalments from the customer side
- all the reusable screen pieces, cards, badges, the bar chart and the number pad

**Can demo in viva:** type a wrong PIN three times and watch the card lock, ask for an amount
the machine cannot make and show why, withdraw and open the receipt file, send a transfer
above Rs. 50,000 and go through the code step.

### Shared work

`gui_app.h/.cpp` is the integration point that holds the screen state and picks the page.
Agree on it together in the first week, then only add fields to `AppState` when your own
screen needs them. Whoever finishes first should own it.

### A suggested plan over four weeks

| Week | Member 1 | Member 2 | Member 3 |
|---|---|---|---|
| 1 | structures, file read and write, id numbers | theme and the app shell together with member 3 | reusable widgets, the sign in screens |
| 2 | the rules functions, hashing, the demo bank | staff sign in, open account, the accounts table | customer sign in, locking, balance, withdraw |
| 3 | the test program, fix whatever it finds | counter desk, transactions page, cash refills | deposit, transfer, OTP, change PIN, receipts |
| 4 | README, the data file documentation | dashboard, reports, profit run, loan decisions | mini statement, loan apply and repay, polish |

> The project sheet is clear that division of work is allowed but **every member must
> understand the whole program**. Before the viva, sit together and have each member explain
> somebody else's file out loud.

---

## 7. Likely viva questions, and where to point

| Question | Answer, and the file to open |
|---|---|
| Where is your file handling? | `storage.cpp`, `readFileLines` and `writeFileLines` use `ifstream` and `ofstream` |
| How do you stop a data file breaking if a name has a pipe in it? | `safeField` and `unsafeField` in `helpers.cpp` |
| Show me a structure | `data.h`, the `Account` structure has all 18 fields |
| Where are arrays or vectors used? | `Bank` in `data.h` holds a `vector` of each record, and `CashTray` uses a plain array of 4 counts |
| Where is a loop doing real work? | `planNotes` in `atm_ops.cpp` picks the notes, `topAccounts` in `reports.cpp` is a selection sort |
| How do you validate input? | every function in `rules.cpp`, each one is a single rule |
| Is the PIN safe? | `hashPin` in `helpers.cpp`, open `accounts.txt` and show there is no PIN in it |
| How does the account lock work? | `atmLogin` in `atm_ops.cpp`, `wrongPinCount` reaches 3 and the status becomes Frozen |
| Why can a withdrawal fail? | five reasons, all listed at the top of `atmWithdraw` in `atm_ops.cpp` |
| Where does persistence happen? | every operation calls a save function before it returns, for example `saveAccounts(bank)` |
| How does a transfer keep both accounts correct? | `confirmTransfer` writes two transactions, `TransferOut` and `TransferIn` |
| How is the profit calculated? | `runProfitForAll` in `reports.cpp`, balance times 4.5 percent divided by 12 |
| How is loan profit calculated? | `loanTotalPayable` in `loan_ops.cpp`, principal times rate times years |
| How do you know it all works? | `./build.sh test`, 100 checks across every rule |

---

## 8. Things a marker might ask us to improve

We would rather list these ourselves than be caught out:

- Money is a `double`. For a class project the amounts are small and `formatMoney` rounds once
  through paisa, so the printed figures are always exact to two decimals. A real bank would
  store whole paisa in a `long long` instead.
- Our PIN hash is written by hand for teaching. A real system would use a slow purpose built
  password hash such as bcrypt or argon2.
- The OTP is shown on screen because a class project cannot send an SMS.
- Records are searched with a simple loop from the start of the list. That is fine for a few
  thousand accounts, but a real bank would use a database with an index.
