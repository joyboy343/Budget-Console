#include "account.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

static bool atomicWrite(const std::string& path, const std::string& data) {
    std::string tmp = path + ".tmp";
    std::ofstream f(tmp);
    if (!f) return false;
    f << data; f.close();
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}
static std::string trim(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

// ── AccountManager ────────────────────────────────────────────────────────────
AccountManager::AccountManager(const std::string& p) : path_(p) { load(); }
double AccountManager::getBalance() const { return balance_; }
void AccountManager::adjustBalance(double amount, bool isExpense) {
    balance_ += isExpense ? -amount : amount; save();
}
void AccountManager::setBalance(double b) { balance_ = b; save(); }
void AccountManager::load() {
    balance_ = 0.0;
    std::ifstream f(path_); if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        line = trim(line); if (line.empty()) continue;
        try { balance_ = std::stod(line); } catch (...) {}
        break;
    }
}
void AccountManager::save() const {
    std::ostringstream o; o << std::fixed << std::setprecision(2) << balance_ << '\n';
    atomicWrite(path_, o.str());
}

// ── CategoryManager ───────────────────────────────────────────────────────────
CategoryManager::CategoryManager(const std::string& p) : path_(p) { load(); }
const std::vector<std::string>& CategoryManager::getCategories() const { return cats_; }
bool CategoryManager::exists(const std::string& n) const {
    return std::find(cats_.begin(), cats_.end(), n) != cats_.end();
}
bool CategoryManager::addCategory(const std::string& n) {
    if (n.empty() || exists(n)) return false;
    cats_.push_back(n); save(); return true;
}
bool CategoryManager::renameCategory(const std::string& from, const std::string& to) {
    if (to.empty() || exists(to)) return false;
    auto it = std::find(cats_.begin(), cats_.end(), from);
    if (it == cats_.end()) return false;
    *it = to; save(); return true;
}
bool CategoryManager::deleteCategory(const std::string& n) {
    auto it = std::find(cats_.begin(), cats_.end(), n);
    if (it == cats_.end()) return false;
    cats_.erase(it); save(); return true;
}
void CategoryManager::load() {
    cats_.clear();
    std::ifstream f(path_); if (!f) return;
    std::string line;
    while (std::getline(f, line)) { line = trim(line); if (!line.empty()) cats_.push_back(line); }
}
void CategoryManager::save() const {
    std::string out;
    for (const auto& c : cats_) out += c + '\n';
    atomicWrite(path_, out);
}

// ── SettingsManager ───────────────────────────────────────────────────────────
SettingsManager::SettingsManager(const std::string& p) : path_(p) { load(); }
std::string SettingsManager::get(const std::string& k, const std::string& d) const {
    auto it = data_.find(k); return it != data_.end() ? it->second : d;
}
void SettingsManager::set(const std::string& k, const std::string& v) { data_[k]=v; save(); }
std::string SettingsManager::getCurrency() const { return get("currency", "Rs. "); }
void SettingsManager::setCurrency(const std::string& s) { set("currency", s); }
void SettingsManager::load() {
    data_.clear();
    std::ifstream f(path_); if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        auto eq = line.find('='); if (eq == std::string::npos) continue;
        data_[trim(line.substr(0,eq))] = trim(line.substr(eq+1));
    }
}
void SettingsManager::save() const {
    std::string out;
    for (const auto& [k,v] : data_) out += k + '=' + v + '\n';
    atomicWrite(path_, out);
}
