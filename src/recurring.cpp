#include "recurring.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

static std::vector<std::string> rSplit(const std::string& s, char d, int max) {
    std::vector<std::string> out; std::string cur; int n = 0;
    for (char c : s) {
        if (c == d && n < max) { out.push_back(cur); cur.clear(); ++n; }
        else cur += c;
    }
    out.push_back(cur); return out;
}

static std::string trimStr(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

// ── RecurringTransaction ──────────────────────────────────────────────────────

std::string RecurringTransaction::toCSV() const {
    std::ostringstream o; o << std::fixed << std::setprecision(2);
    o << id << ',' << description << ',' << amount << ','
      << (isExpense ? "expense" : "income") << ','
      << category << ',' << dayOfMonth << ',' << lastAppliedMonth;
    return o.str();
}

bool RecurringTransaction::fromCSV(const std::string& line,
                                    RecurringTransaction& out, std::string& err) {
    auto f = rSplit(line, ',', 6);
    if (f.size() < 7) { err = "expected 7 fields"; return false; }
    try { out.id = std::stoi(f[0]); } catch (...) { err = "bad id"; return false; }
    out.description = f[1];
    try { out.amount = std::stod(f[2]); } catch (...) { err = "bad amount"; return false; }
    if (out.amount <= 0) { err = "amount <= 0"; return false; }
    if      (f[3] == "expense") out.isExpense = true;
    else if (f[3] == "income")  out.isExpense = false;
    else { err = "bad type"; return false; }
    out.category = f[4];
    try { out.dayOfMonth = std::stoi(f[5]); } catch (...) { err = "bad day"; return false; }
    if (out.dayOfMonth < 1 || out.dayOfMonth > 28) { err = "day out of range"; return false; }
    out.lastAppliedMonth = f[6];
    return true;
}

// ── RecurringManager ──────────────────────────────────────────────────────────

RecurringManager::RecurringManager(const std::string& p) : path_(p) { load(); }

void RecurringManager::updateMaxId() {
    maxId_ = 0;
    for (const auto& r : items_) if (r.id > maxId_) maxId_ = r.id;
}

int RecurringManager::nextId() const { return maxId_ + 1; }

void RecurringManager::load() {
    items_.clear();
    std::ifstream f(path_); if (!f) return;
    std::string line; int ln = 0;
    while (std::getline(f, line)) {
        ++ln; line = trimStr(line); if (line.empty()) continue;
        RecurringTransaction rt; std::string err;
        if (!RecurringTransaction::fromCSV(line, rt, err))
            std::cerr << "[warning] " << path_ << " line " << ln << ": " << err << "\n";
        else items_.push_back(rt);
    }
    updateMaxId();
}

void RecurringManager::save() const {
    std::string tmp = path_ + ".tmp";
    std::ofstream f(tmp);
    for (const auto& r : items_) f << r.toCSV() << '\n';
    f.close(); std::rename(tmp.c_str(), path_.c_str());
}

void RecurringManager::addRecurring(RecurringTransaction rt) {
    if (rt.id <= 0) rt.id = nextId();
    if (rt.id > maxId_) maxId_ = rt.id;
    items_.push_back(std::move(rt)); save();
}

bool RecurringManager::removeRecurring(int id) {
    auto it = std::find_if(items_.begin(), items_.end(),
                           [id](const RecurringTransaction& r){ return r.id == id; });
    if (it == items_.end()) return false;
    items_.erase(it); updateMaxId(); save(); return true;
}

const std::vector<RecurringTransaction>& RecurringManager::getAll() const { return items_; }

std::vector<int> RecurringManager::getDueIds(const std::string& ym) const {
    std::vector<int> out;
    for (const auto& r : items_) if (r.lastAppliedMonth != ym) out.push_back(r.id);
    return out;
}

void RecurringManager::markApplied(int id, const std::string& ym) {
    for (auto& r : items_) if (r.id == id) { r.lastAppliedMonth = ym; break; }
    save();
}
