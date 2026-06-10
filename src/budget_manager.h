#pragma once
#include <map>
#include <optional>
#include <string>

class BudgetManager {
public:
    explicit BudgetManager(const std::string& path);

    void setBudget(const std::string& yearMonth, const std::string& category, double amount);
    std::optional<double> getBudget(const std::string& yearMonth, const std::string& category) const;
    void removeBudget(const std::string& yearMonth, const std::string& category);

    std::map<std::string, double> getBudgetsForMonth(const std::string& yearMonth) const;

    // Copy all budgets from one month to another.
    // If overwrite=false, skips categories already set in destMonth.
    // Returns the number of budgets copied.
    int copyBudgets(const std::string& srcMonth,
                    const std::string& destMonth,
                    bool overwrite = false);

    // Returns budget + any rollover from the previous month.
    // prevMonthSpent = how much was spent in category the month before.
    double getEffectiveBudget(const std::string& yearMonth,
                              const std::string& category,
                              double prevMonthSpent) const;

    // Returns "YYYY-MM" of the month before ym (e.g. "2026-03" -> "2026-02")
    static std::string prevMonth(const std::string& ym);

    void load();
    void save() const;

private:
    std::string path_;
    std::map<std::string, std::map<std::string, double>> budgets_;
};
