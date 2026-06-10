#include "savings_goal.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

static std::vector<std::string> sgSplit(const std::string& s, char d, int max) {
    std::vector<std::string> out; std::string cur; int n = 0;
    for (char c : s) {
        if (c == d && n < max) { out.push_back(cur); cur.clear(); ++n; }
        else cur += c;
    }
    out.push_back(cur); return out;
}

static std::string sgTrim(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

// ── SavingsGoal ───────────────────────────────────────────────────────────────

double SavingsGoal::progress() const {
    if (targetAmount <= 0) return 1.0;
    return std::min(savedAmount / targetAmount, 1.0);
}
double SavingsGoal::remaining() const { return std::max(0.0, targetAmount - savedAmount); }

std::string SavingsGoal::toCSV() const {
    std::ostringstream o; o << std::fixed << std::setprecision(2);
    o << id << ',' << name << ',' << targetAmount << ','
      << savedAmount << ',' << deadline << ',' << (achieved ? "1" : "0");
    return o.str();
}

bool SavingsGoal::fromCSV(const std::string& line, SavingsGoal& out, std::string& err) {
    auto f = sgSplit(line, ',', 5);
    if (f.size() < 6) { err = "expected 6 fields"; return false; }
    try { out.id = std::stoi(f[0]); } catch (...) { err = "bad id"; return false; }
    out.name = f[1];
    try { out.targetAmount = std::stod(f[2]); } catch (...) { err = "bad target"; return false; }
    try { out.savedAmount  = std::stod(f[3]); } catch (...) { err = "bad saved"; return false; }
    out.deadline = f[4];
    out.achieved = (f[5] == "1");
    return true;
}

// ── SavingsGoalManager ────────────────────────────────────────────────────────

SavingsGoalManager::SavingsGoalManager(const std::string& p) : path_(p) { load(); }

void SavingsGoalManager::updateMaxId() {
    maxId_ = 0;
    for (const auto& g : goals_) if (g.id > maxId_) maxId_ = g.id;
}

int SavingsGoalManager::nextId() const { return maxId_ + 1; }

void SavingsGoalManager::load() {
    goals_.clear();
    std::ifstream f(path_); if (!f) return;
    std::string line; int ln = 0;
    while (std::getline(f, line)) {
        ++ln; line = sgTrim(line); if (line.empty()) continue;
        SavingsGoal g; std::string err;
        if (!SavingsGoal::fromCSV(line, g, err))
            std::cerr << "[warning] " << path_ << " line " << ln << ": " << err << "\n";
        else goals_.push_back(g);
    }
    updateMaxId();
}

void SavingsGoalManager::save() const {
    std::string tmp = path_ + ".tmp";
    std::ofstream f(tmp);
    for (const auto& g : goals_) f << g.toCSV() << '\n';
    f.close(); std::rename(tmp.c_str(), path_.c_str());
}

void SavingsGoalManager::addGoal(SavingsGoal g) {
    if (g.id <= 0) g.id = nextId();
    if (g.id > maxId_) maxId_ = g.id;
    goals_.push_back(std::move(g)); save();
}

bool SavingsGoalManager::removeGoal(int id) {
    auto it = std::find_if(goals_.begin(), goals_.end(),
                           [id](const SavingsGoal& g){ return g.id == id; });
    if (it == goals_.end()) return false;
    goals_.erase(it); updateMaxId(); save(); return true;
}

bool SavingsGoalManager::updateSaved(int id, double amount) {
    for (auto& g : goals_) if (g.id == id) {
        g.savedAmount = amount;
        if (g.savedAmount >= g.targetAmount) g.achieved = true;
        save(); return true;
    }
    return false;
}

bool SavingsGoalManager::markAchieved(int id) {
    for (auto& g : goals_) if (g.id == id) { g.achieved = true; save(); return true; }
    return false;
}

const std::vector<SavingsGoal>& SavingsGoalManager::getAll() const { return goals_; }

std::optional<SavingsGoal> SavingsGoalManager::findById(int id) const {
    for (const auto& g : goals_) if (g.id == id) return g;
    return std::nullopt;
}
