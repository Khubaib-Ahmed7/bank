// support_ops.h
//
// what this file does:
// when the atm locks a card after three wrong pins the customer is stuck, they
// cannot sign in any more and the old program gave them nothing but a red
// message. this file adds the missing half of that story. the customer can send
// a short help request from the atm sign in screen, the request is saved in
// requests.txt, and the administration side shows it as a waiting notification
// until a staff member deals with it.
//
// the customer is not signed in while doing this, so the only proof of identity
// we can ask for is the cnic that is already saved on the account, and we check
// it before the request is accepted.
//
// like every other module here, nothing in this file draws on the screen and
// nothing opens a file by hand, it changes the Bank and calls a save function.
//
// functions in this file:
//   submitUnlockRequest  a locked out customer asks the bank to unlock the card
//   newRequestCount      how many requests are still waiting for a staff member
//   accountHasNewRequest true when this account already has a waiting request
//   listRequests         the requests newest first, all of them or only the new
//   resolveRequest       manager only, deals with one request and closes it

#ifndef SUPPORT_OPS_H
#define SUPPORT_OPS_H

#include <string>
#include <vector>

#include "core/data.h"

Result submitUnlockRequest(Bank& bank, std::string accountNo, std::string cnic,
                           std::string phone, std::string reason);

int newRequestCount(Bank& bank);
bool accountHasNewRequest(Bank& bank, std::string accountNo);
std::vector<SupportRequest> listRequests(Bank& bank, bool onlyNew);

Result resolveRequest(Bank& bank, std::string requestId, bool unlockTheAccount,
                      std::string reply);

#endif
