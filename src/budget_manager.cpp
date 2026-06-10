#include "budget_manager.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

static bool atomicWrite(const std::string& path, const std::string& data) {
    std::string tmp = path + ".tmp";
    std::ofstream f(tmp); if (!f) return false;
    f << data; f.close();
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}
static std::string trimB(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

BudgetManager::BudgetManager(const std::string& p) : path_(p) { load(); }

void BudgetManager::load() {
    budgets_.clear();
    std::ifstream f(path_); if (!f) return;
    std::string line; int ln = 0;
    while (std::getline(f, line)) {
        ++ln; line = trimB(line); if (line.empty()) continue;
        std::istringstream ss(line);
        std::string ym, cat, amtStr;
        if (!std::getline(ss,ym,',') || !std::getline(ss,cat,',') || !std::getline(ss,amtStr)) {
            std::cerr << "[warning] budgets.txt line " << ln << ": malformed\n"; continue;
        }
        try { budgets_[trimB(ym)][trimB(cat)] = std::stod(trimB(amtStr)); }
        catch (...) { std::cerr << "[warning] budgets.txt line " << ln << ": bad amount\n"; }
    }
}

void BudgetManager::save() const {
    std::ostringstream o; o << std::fixed << std::setprecision(2);
    for (const auto& [ym,cats] : budgets_)
        for (const auto& [cat,amt] : cats)
            o << ym << ',' << cat << ',' << amt << '\n';
    atomicWrite(path_, o.str());
}

void BudgetManager::setBudget(const std::string& ym, const std::string& cat, double amt) {
    budgets_[ym][cat] = amt; save();
}
std::optional<double> BudgetManager::getBudget(const std::string& ym, const std::string& cat) const {
    auto it = budgets_.find(ym); if (it==budgets_.end()) return std::nullopt;
    auto it2 = it->second.find(cat); if (it2==it->second.end()) return std::nullopt;
    return it2->second;
}
void BudgetManager::removeBudget(const std::string& ym, const std::string& cat) {
    auto it = budgets_.find(ym); if (it==budgets_.end()) return;
    it->second.erase(cat); if (it->second.empty()) budgets_.erase(it); save();
}
std::map<std::string,double> BudgetManager::getBudgetsForMonth(const std::string& ym) const {
    auto it = budgets_.find(ym); return it==budgets_.end() ? std::map<std::string,double>{} : it->second;
}
std::string BudgetManager::prevMonth(const std::string& ym) {
    if (ym.size()!=7) return "";
    try {
        int y=std::stoi(ym.substr(0,4)), m=std::stoi(ym.substr(5,2));
        if (--m==0) { m=12; --y; }
        std::ostringstream o; o<<std::setfill('0')<<std::setw(4)<<y<<'-'<<std::setw(2)<<m;
        return o.str();
    } catch (...) { return ""; }
}
double BudgetManager::getEffectiveBudget(const std::string& ym, const std::string& cat, double prevSpent) const {
    auto b = getBudget(ym,cat); if (!b) return -1.0;
    std::string prev = prevMonth(ym); if (prev.empty()) return *b;
    auto pb = getBudget(prev,cat); if (!pb) return *b;
    double roll = *pb - prevSpent;
    if (roll > 0.005) return *b + roll;
    return *b;
}
int BudgetManager::copyBudgets(const std::string& src, const std::string& dest, bool overwrite) {
    auto srcMap = getBudgetsForMonth(src); if (srcMap.empty()) return 0;
    int copied = 0;
    for (const auto& [cat,amt] : srcMap) {
        if (!overwrite && getBudget(dest,cat).has_value()) continue;
        budgets_[dest][cat] = amt;
        ++copied;
    }
    if (copied>0) save();
    return copied;
}
