// support_ops.cpp
//
// what this file does:
// this is the real code of the locked card help desk. submitUnlockRequest is
// the important one, it runs five checks before it will save anything, the
// account must exist, it must not be closed, it must really be locked, the cnic
// must match the one on the account and the same customer must not already have
// a request waiting. that last check stops someone pressing the button twenty
// times and filling the staff list with the same message.
//
// resolveRequest is the staff side. the staff member can unlock the card while
// closing the request, and then both things happen in one click, which is what
// really happens at a bank counter.
//
// functions in this file:
//   submitUnlockRequest  the five checks then the new record and the audit line
//   newRequestCount      counts the requests whose status is still New
//   accountHasNewRequest looks for a waiting request of one account
//   listRequests         copies the list backwards so the newest is on top
//   resolveRequest       manager only, marks it done and can unlock the card

#include "bank/support_ops.h"

#include "bank/admin_ops.h"
#include "core/helpers.h"
#include "core/rules.h"
#include "storage/storage.h"

// the longest help message we keep, a lock is a short story and the staff
// member reads it on a small panel
static const int MAX_REASON_LETTERS = 200;

Result submitUnlockRequest(Bank& bank, std::string accountNo, std::string cnic,
                           std::string phone, std::string reason) {
    std::string cleanNo = trim(accountNo);
    if (cleanNo == "") return bad("please enter your account number");

    int index = findAccountIndex(bank, cleanNo);
    if (index < 0) {
        addAudit(bank, cleanNo, "customer", "REQUEST_FAIL",
                 "a help request was tried with an account number that does not exist",
                 "Warning");
        return bad("no account found with that number");
    }

    if (bank.accounts[index].status == "Closed") {
        return bad("this account is closed, please come to the branch with your cnic");
    }

    // check one, there is no point sending a message about a card that works
    bool locked = (bank.accounts[index].status == "Frozen") ||
                  (bank.accounts[index].wrongPinCount > 0);
    if (!locked) {
        return bad("this card is not locked, please try your pin again");
    }

    // check two, the cnic is the only proof of identity we can ask for here
    // because the customer cannot sign in to prove who they are
    std::string cleanCnic = trim(cnic);
    Result cnicShape = checkCnic(cleanCnic);
    if (!cnicShape.ok) return cnicShape;

    if (cleanCnic != bank.accounts[index].cnic) {
        addAudit(bank, cleanNo, "customer", "REQUEST_FAIL",
                 "a help request was tried with a cnic that does not match the account",
                 "Alert");
        return bad("that cnic does not match this account, please check it again");
    }

    // check three, the staff member has to be able to call the customer back
    std::string cleanPhone = trim(phone);
    Result phoneShape = checkPhone(cleanPhone);
    if (!phoneShape.ok) return phoneShape;

    // check four, one waiting request per account is enough
    if (accountHasNewRequest(bank, cleanNo)) {
        return bad("we already have your request, the bank will call you shortly");
    }

    std::string cleanReason = trim(reason);
    if ((int)cleanReason.size() > MAX_REASON_LETTERS) {
        return bad("please keep the message under " + std::to_string(MAX_REASON_LETTERS) +
                   " letters");
    }
    if (cleanReason == "") cleanReason = "my card was locked at the atm";

    SupportRequest r;
    r.id = newRequestId(bank);
    r.accountNo = cleanNo;
    r.name = bank.accounts[index].name;
    r.phone = cleanPhone;
    r.reason = cleanReason;
    r.status = "New";
    r.createdOn = nowStamp();
    r.handledBy = "";
    r.handledOn = "";
    r.reply = "";

    bank.requests.push_back(r);
    saveRequests(bank);
    saveCounters(bank);

    // the audit line is what makes this a notification, it is an alert so it
    // stands out in red on the audit page as well as on the requests page
    addAudit(bank, cleanNo, "customer", "UNLOCK_REQUEST",
             "customer " + r.name + " asked the bank to unlock the card, reply on " +
                 cleanPhone,
             "Alert");

    return good("thank you, your request " + r.id +
                " has reached the bank and a staff member will call you on " + cleanPhone);
}

int newRequestCount(Bank& bank) {
    int count = 0;
    for (int i = 0; i < (int)bank.requests.size(); i++) {
        if (bank.requests[i].status == "New") count++;
    }
    return count;
}

bool accountHasNewRequest(Bank& bank, std::string accountNo) {
    for (int i = 0; i < (int)bank.requests.size(); i++) {
        if (bank.requests[i].accountNo != accountNo) continue;
        if (bank.requests[i].status == "New") return true;
    }
    return false;
}

std::vector<SupportRequest> listRequests(Bank& bank, bool onlyNew) {
    std::vector<SupportRequest> rows;

    // backwards, because the newest request is at the end of the list and the
    // staff member should see it first
    for (int i = (int)bank.requests.size() - 1; i >= 0; i--) {
        if (onlyNew && bank.requests[i].status != "New") continue;
        rows.push_back(bank.requests[i]);
    }
    return rows;
}

Result resolveRequest(Bank& bank, std::string requestId, bool unlockTheAccount,
                      std::string reply) {
    // closing a request means the bank says the customer is who they claim to
    // be, so a teller may read these messages but only a manager may answer one
    Result allowed = managerOnly(bank, "answer an unlock request");
    if (!allowed.ok) return allowed;

    int index = findRequestIndex(bank, requestId);
    if (index < 0) return bad("that request could not be found");
    if (bank.requests[index].status != "New") return bad("this request is already done");

    std::string done = "the request was closed";

    // unlocking is a normal admin action, so we call the function that already
    // knows how to do it instead of touching the account here
    if (unlockTheAccount) {
        Result unlocked = unlockAccount(bank, bank.requests[index].accountNo);
        if (!unlocked.ok) return unlocked;
        done = "the card was unlocked";
    }

    bank.requests[index].status = "Done";
    bank.requests[index].handledBy = bank.loggedInAdmin;
    bank.requests[index].handledOn = nowStamp();
    bank.requests[index].reply = trim(reply);

    saveRequests(bank);
    addAudit(bank, bank.loggedInAdmin, "admin", "REQUEST_DONE",
             "dealt with help request " + requestId + " from account " +
                 bank.requests[index].accountNo + ", " + done,
             "Warning");

    return good("request " + requestId + " is closed, " + done);
}
