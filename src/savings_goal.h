#pragma once
#include <optional>
#include <string>
#include <vector>

// ── SavingsGoal ───────────────────────────────────────────────────────────────
struct SavingsGoal {
    int         id           = 0;
    std::string name;
    double      targetAmount = 0.0;
    double      savedAmount  = 0.0;
    std::string deadline;            // "YYYY-MM" or ""
    bool        achieved     = false;

    double progress() const;
    double remaining() const;
    std::string toCSV() const;
    static bool fromCSV(const std::string& line, SavingsGoal& out, std::string& err);
};

// ── SavingsGoalManager ────────────────────────────────────────────────────────
class SavingsGoalManager {
public:
    explicit SavingsGoalManager(const std::string& path);

    void addGoal(SavingsGoal g);
    bool removeGoal(int id);
    bool updateSaved(int id, double newAmount);
    bool markAchieved(int id);
    const std::vector<SavingsGoal>& getAll() const;
    std::optional<SavingsGoal> findById(int id) const;
    int  nextId() const;
    void load(); void save() const;

private:
    std::string              path_;
    std::vector<SavingsGoal> goals_;
    int                      maxId_ = 0;
    void updateMaxId();
};
