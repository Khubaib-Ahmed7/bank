// helpers.h
//
// what this file does:
// this file has all the small helper functions we use again and again in the
// project, like cutting a line into pieces, printing money nicely, getting the
// date and time, and hiding a pin. we put them all here so the banking files
// stay clean and short.
//
// functions in this file:
//   splitLine      cuts one line into pieces using a separator character
//   joinParts      glues pieces back together with a separator
//   trim           removes spaces from the start and the end of a text
//   lower          makes a lower case copy of a text
//   hasText        true when one text is found inside another text
//   hasTextNoCase  same as hasText but upper and lower case do not matter
//   isAllDigits    true when the text has only digits and is not empty
//   safeField      changes the pipe character so our files do not break
//   unsafeField    changes it back when we read the file
//   padRight       adds spaces to the right so receipts line up
//   hideMiddle     hides the middle letters of a text, used for the cnic
//   formatMoney    turns a number into a text like "Rs. 45,200.00"
//   shortMoney     turns a number into a short text like "Rs. 45.2k"
//   readMoney      reads what the user typed and gives back a number
//   nowStamp       today date and time like "2026-08-11 14:35:07"
//   todayStamp     today date only like "2026-08-11"
//   dateOnly       takes the date part out of a full stamp
//   prettyStamp    nicer date like "11 Aug 2026, 02:35 pm"
//   fileStamp      date and time with no spaces, safe for a file name
//   makeSalt       makes a small random text for pin protection
//   hashPin        mixes the salt and the pin into a code we can save
//   checkPin       hashes the typed pin and compares it with the saved code
//   randomDigits   makes a random number text of the length we ask for
//   makeId         builds an id like TXN000042 from a name and a number
//   makeFolder     creates a folder if it is not there yet

#ifndef HELPERS_H
#define HELPERS_H

#include <string>
#include <vector>

// text helpers
std::vector<std::string> splitLine(std::string line, char separator);
std::string joinParts(std::vector<std::string> parts, char separator);
std::string trim(std::string text);
std::string lower(std::string text);
bool hasText(std::string big, std::string small);
bool hasTextNoCase(std::string big, std::string small);
bool isAllDigits(std::string text);
std::string safeField(std::string text);
std::string unsafeField(std::string text);
std::string padRight(std::string text, int width);
std::string hideMiddle(std::string text, int keepFront, int keepBack);

// money helpers, we keep money as a normal double of rupees
std::string formatMoney(double amount);
std::string shortMoney(double amount);
bool readMoney(std::string typed, double& out);

// date and time helpers
std::string nowStamp();
std::string todayStamp();
std::string dateOnly(std::string stamp);
std::string prettyStamp(std::string stamp);
std::string fileStamp();

// pin protection helpers
std::string makeSalt();
std::string hashPin(std::string salt, std::string pin);
bool checkPin(std::string salt, std::string savedHash, std::string typedPin);

// other small helpers
std::string randomDigits(int howMany);
std::string makeId(std::string prefix, int width, long number);
void makeFolder(std::string path);

#endif
