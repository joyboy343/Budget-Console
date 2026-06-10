#pragma once
#include "budget_manager.h"
#include "account.h"
#include "transaction_manager.h"
#include <string>
#include <vector>

struct CategoryReport {
    std::string category;
    double spent=0, budget=-1, rollover=0;
    double effectiveBudget() const { return budget>=0 ? budget+rollover : -1.0; }
};
struct MonthlySummary {
    std::string yearMonth;
    double totalIncome=0, totalExpense=0, netChange=0, currentBalance=0;
    std::vector<CategoryReport> categories;
    std::vector<Transaction>    topExpenses;
};
struct TrendRow {
    std::string category;
    double spent1=0, spent2=0;
    double change()    const { return spent2-spent1; }
    double changePct() const {
        if (spent1<0.01) return spent2>0?100.0:0.0;
        return ((spent2-spent1)/spent1)*100.0;
    }
};

class ReportGenerator {
public:
    ReportGenerator(const TransactionManager& tm, const BudgetManager& bm,
                    const CategoryManager& cm, double balance,
                    const std::string& currency="Rs. ");

    MonthlySummary      generateMonthlySummary(const std::string& ym, int topN=5) const;
    std::string         formatSummary(const MonthlySummary& s) const;
    std::vector<TrendRow> generateTrends(const std::string& ym1, const std::string& ym2) const;
    std::string         formatTrends(const std::string& ym1, const std::string& ym2) const;
    bool                exportSummary(const MonthlySummary& s, const std::string& path) const;

private:
    const TransactionManager& tm_;
    const BudgetManager&      bm_;
    const CategoryManager&    cm_;
    double      currentBalance_;
    std::string currency_;
    std::string fmt(double v) const;
    std::string barChart(double spent, double budget, int width=14) const;
};
