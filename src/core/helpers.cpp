// helpers.cpp
//
// what this file does:
// this is the real code of all the helper functions. nothing here knows about
// banking, it is only text, money, date and small maths, so it is easy to test
// and easy to explain in viva.
//
// functions in this file:
//   splitLine      walks the line and starts a new piece at every separator
//   joinParts      loops the pieces and puts a separator between them
//   trim           moves two markers inward while they sit on a space
//   lower          copies the text and lowers every letter
//   hasText        uses find and checks the answer is not npos
//   hasTextNoCase  lowers both texts first and then calls hasText
//   isAllDigits    checks every character is between 0 and 9
//   safeField      swaps pipe, newline and and sign for safe words
//   unsafeField    swaps those safe words back to the real characters
//   padRight       keeps adding spaces until the width is reached
//   hideMiddle     keeps some letters at each end and stars the middle
//   addCommas      small private helper that puts commas in a digit text
//   formatMoney    joins Rs, the grouped digits and the two decimals
//   shortMoney     makes k, lac and crore style short labels
//   readMoney      reads digits and one dot into a double
//   nowStamp       asks the system clock and prints date and time
//   todayStamp     asks the system clock and prints only the date
//   dateOnly       cuts a stamp at the space and keeps the left half
//   prettyStamp    rebuilds a stamp with a short month name and am or pm
//   fileStamp      prints the clock with no spaces or colons
//   makeSalt       picks 8 random letters and digits
//   hashPin        mixes salt and pin many times into a hex code
//   checkPin       hashes the typed pin and compares the two codes
//   randomDigits   picks random digits one by one
//   makeId         prints a prefix and a number with leading zeros
//   makeFolder     calls mkdir so the data folder always exists

#include "core/helpers.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

// this is our own tiny random number maker, we seed it once from the clock
static unsigned long randomSeed = 0;

static int nextRandom(int limit) {
    if (randomSeed == 0) {
        randomSeed = (unsigned long)time(0);
    }
    // this is the classic linear method that we studied in class
    randomSeed = randomSeed * 1103515245 + 12345;
    unsigned long value = (randomSeed / 65536) % 32768;
    return (int)(value % (unsigned long)limit);
}

std::vector<std::string> splitLine(std::string line, char separator) {
    std::vector<std::string> parts;
    std::string current = "";

    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == separator) {
            parts.push_back(current);
            current = "";
        } else {
            current = current + line[i];
        }
    }
    // the last piece has no separator after it so we add it by hand
    parts.push_back(current);
    return parts;
}

std::string joinParts(std::vector<std::string> parts, char separator) {
    std::string out = "";
    for (int i = 0; i < (int)parts.size(); i++) {
        if (i > 0) out = out + separator;
        out = out + parts[i];
    }
    return out;
}

std::string trim(std::string text) {
    int start = 0;
    int end = (int)text.size();

    while (start < end && isspace((unsigned char)text[start])) start++;
    while (end > start && isspace((unsigned char)text[end - 1])) end--;

    return text.substr(start, end - start);
}

std::string lower(std::string text) {
    for (int i = 0; i < (int)text.size(); i++) {
        text[i] = (char)tolower((unsigned char)text[i]);
    }
    return text;
}

bool hasText(std::string big, std::string small) {
    if (small == "") return true;
    return big.find(small) != std::string::npos;
}

bool hasTextNoCase(std::string big, std::string small) {
    return hasText(lower(big), lower(small));
}

bool isAllDigits(std::string text) {
    if (text == "") return false;
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') return false;
    }
    return true;
}

std::string safeField(std::string text) {
    // our files use the pipe character between fields, so if a customer name had
    // a pipe inside it the file would break. we swap it for a safe word.
    std::string out = "";
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == '|') out = out + "{pipe}";
        else if (text[i] == '\n') out = out + "{nl}";
        else if (text[i] == '\r') out = out + "";
        else out = out + text[i];
    }
    return out;
}

std::string unsafeField(std::string text) {
    std::string out = "";
    int i = 0;
    while (i < (int)text.size()) {
        if (text.compare(i, 6, "{pipe}") == 0) {
            out = out + "|";
            i = i + 6;
        } else if (text.compare(i, 4, "{nl}") == 0) {
            out = out + "\n";
            i = i + 4;
        } else {
            out = out + text[i];
            i++;
        }
    }
    return out;
}

std::string padRight(std::string text, int width) {
    while ((int)text.size() < width) text = text + " ";
    return text;
}

std::string hideMiddle(std::string text, int keepFront, int keepBack) {
    int size = (int)text.size();
    if (size <= keepFront + keepBack) return text;

    std::string out = text.substr(0, keepFront);
    for (int i = keepFront; i < size - keepBack; i++) out = out + "*";
    out = out + text.substr(size - keepBack);
    return out;
}

// puts a comma after every three digits counting from the right
static std::string addCommas(std::string digits) {
    std::string backwards = "";
    int count = 0;

    for (int i = (int)digits.size() - 1; i >= 0; i--) {
        backwards = backwards + digits[i];
        count++;
        if (count % 3 == 0 && i > 0) backwards = backwards + ",";
    }

    // we built it backwards so now we turn it around
    std::string out = "";
    for (int i = (int)backwards.size() - 1; i >= 0; i--) out = out + backwards[i];
    return out;
}

std::string formatMoney(double amount) {
    bool negative = false;
    if (amount < 0) {
        negative = true;
        amount = -amount;
    }

    // we work in paisa here so the rounding is done only once
    long totalPaisa = (long)(amount * 100.0 + 0.5);
    long rupees = totalPaisa / 100;
    long paisa = totalPaisa % 100;

    char tail[8];
    snprintf(tail, sizeof(tail), "%02ld", paisa);

    std::string out = "Rs. " + addCommas(std::to_string(rupees)) + "." + tail;
    if (negative) out = "Rs. (" + addCommas(std::to_string(rupees)) + "." + tail + ")";
    return out;
}

std::string shortMoney(double amount) {
    char buffer[64];
    if (amount >= 10000000.0) snprintf(buffer, sizeof(buffer), "Rs. %.2f cr", amount / 10000000.0);
    else if (amount >= 100000.0) snprintf(buffer, sizeof(buffer), "Rs. %.2f lac", amount / 100000.0);
    else if (amount >= 1000.0) snprintf(buffer, sizeof(buffer), "Rs. %.1fk", amount / 1000.0);
    else snprintf(buffer, sizeof(buffer), "Rs. %.0f", amount);
    return std::string(buffer);
}

bool readMoney(std::string typed, double& out) {
    // first we drop spaces and commas so "1, 200" still works
    std::string clean = "";
    for (int i = 0; i < (int)typed.size(); i++) {
        if (typed[i] == ' ' || typed[i] == ',') continue;
        clean = clean + typed[i];
    }
    if (clean == "") return false;

    bool seenDot = false;
    int decimals = 0;
    double whole = 0;
    double frac = 0;

    for (int i = 0; i < (int)clean.size(); i++) {
        char c = clean[i];
        if (c == '.') {
            if (seenDot) return false;  // two dots is not a real number
            seenDot = true;
            continue;
        }
        if (c < '0' || c > '9') return false;

        if (seenDot == false) {
            whole = whole * 10 + (c - '0');
            if (whole > 1000000000.0) return false;  // stop silly big input
        } else {
            if (decimals >= 2) continue;  // we only keep paisa
            frac = frac * 10 + (c - '0');
            decimals++;
        }
    }

    if (decimals == 1) frac = frac * 10;  // "1.5" means fifty paisa
    out = whole + frac / 100.0;
    return true;
}

// small helper that gives the current time in a struct we can read
static struct tm clockNow() {
    time_t raw = time(0);
    struct tm parts;
#ifdef _WIN32
    localtime_s(&parts, &raw);
#else
    localtime_r(&raw, &parts);
#endif
    return parts;
}

std::string nowStamp() {
    struct tm t = clockNow();
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
            t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    return std::string(buffer);
}

std::string todayStamp() {
    struct tm t = clockNow();
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    return std::string(buffer);
}

std::string dateOnly(std::string stamp) {
    int space = (int)stamp.find(' ');
    if (space < 0) return stamp;
    return stamp.substr(0, space);
}

std::string prettyStamp(std::string stamp) {
    // we expect the shape "yyyy-mm-dd hh:mm:ss", if it looks wrong we return it
    // as it is instead of crashing
    if ((int)stamp.size() < 19) return stamp;

    const char* monthNames[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

    int year = atoi(stamp.substr(0, 4).c_str());
    int month = atoi(stamp.substr(5, 2).c_str());
    int day = atoi(stamp.substr(8, 2).c_str());
    int hour = atoi(stamp.substr(11, 2).c_str());
    int minute = atoi(stamp.substr(14, 2).c_str());

    if (month < 1 || month > 12) return stamp;

    std::string half = "am";
    if (hour >= 12) half = "pm";

    int shownHour = hour % 12;
    if (shownHour == 0) shownHour = 12;

    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%02d %s %04d, %02d:%02d %s",
            day, monthNames[month - 1], year, shownHour, minute, half.c_str());
    return std::string(buffer);
}

std::string fileStamp() {
    struct tm t = clockNow();
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%04d%02d%02d_%02d%02d%02d",
            t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    return std::string(buffer);
}

std::string makeSalt() {
    std::string letters = "abcdefghijklmnopqrstuvwxyz0123456789";
    std::string salt = "";
    for (int i = 0; i < 8; i++) salt = salt + letters[nextRandom(36)];
    return salt;
}

std::string hashPin(std::string salt, std::string pin) {
    // we never save the real pin. we mix the salt and the pin together many
    // times so the saved code cannot be turned back into the pin by hand.
    std::string mixed = salt + ":" + pin + ":novabank";
    unsigned long long value = 14695981039346656037ULL;

    for (int round = 0; round < 3000; round++) {
        for (int i = 0; i < (int)mixed.size(); i++) {
            value = value ^ (unsigned long long)(unsigned char)mixed[i];
            value = value * 1099511628211ULL;
        }
        value = value ^ (value >> 29);
        value = value * 6364136223846793005ULL;
        value = value ^ (value >> 32);
    }

    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%016llx", value);
    return std::string(buffer);
}

bool checkPin(std::string salt, std::string savedHash, std::string typedPin) {
    return hashPin(salt, typedPin) == savedHash;
}

std::string randomDigits(int howMany) {
    std::string out = "";
    for (int i = 0; i < howMany; i++) out = out + (char)('0' + nextRandom(10));
    return out;
}

std::string makeId(std::string prefix, int width, long number) {
    std::string digits = std::to_string(number);
    while ((int)digits.size() < width) digits = "0" + digits;
    return prefix + digits;
}

void makeFolder(std::string path) {
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0755);
#endif
}
