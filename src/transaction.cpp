#include "transaction.h"
#include <iomanip>
#include <sstream>
#include <vector>

// Split on delim up to maxSplits times; last token is unbounded
static std::vector<std::string> splitN(const std::string& s, char d, int max) {
    std::vector<std::string> out;
    std::string cur;
    int n = 0;
    for (char c : s) {
        if (c == d && n < max) { out.push_back(cur); cur.clear(); ++n; }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

static std::vector<std::string> splitTags(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, ';'))
        if (!tok.empty()) out.push_back(tok);
    return out;
}

std::string Transaction::tagsString() const {
    std::string r;
    for (size_t i = 0; i < tags.size(); ++i) {
        if (i) r += ';';
        r += tags[i];
    }
    return r;
}

std::string Transaction::toCSV() const {
    std::ostringstream o;
    o << std::fixed << std::setprecision(2);
    o << id << ','
      << date.toString() << ','
      << amount << ','
      << (isExpense ? "expense" : "income") << ','
      << category << ','
      << tagsString() << ','
      << note;
    return o.str();
}

bool Transaction::fromCSV(const std::string& line, Transaction& out, std::string& err) {
    // id,date,amount,type,category,tags,note  (note unbounded)
    // Also handles old 6-field format: id,date,amount,type,category,note
    auto f = splitN(line, ',', 6);

    if (f.size() < 5) {
        err = "expected >= 5 fields, got " + std::to_string(f.size());
        return false;
    }

    try { out.id = std::stoi(f[0]); }
    catch (...) { err = "invalid id '" + f[0] + "'"; return false; }

    if (!Date::parse(f[1], out.date)) {
        err = "invalid date '" + f[1] + "'"; return false;
    }

    try { out.amount = std::stod(f[2]); }
    catch (...) { err = "invalid amount '" + f[2] + "'"; return false; }
    if (out.amount <= 0.0) { err = "amount must be positive"; return false; }

    if      (f[3] == "expense") out.isExpense = true;
    else if (f[3] == "income")  out.isExpense = false;
    else { err = "invalid type '" + f[3] + "'"; return false; }

    out.category = f[4];

    if (f.size() == 6) {
        // old format: field[5] is the note, no tags
        out.tags.clear();
        out.note = f[5];
    } else {
        // new format: field[5] = tags (semicolons), field[6] = note
        out.tags = splitTags(f[5]);
        out.note = (f.size() >= 7) ? f[6] : "";
    }

    return true;
}
