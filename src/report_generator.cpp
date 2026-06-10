#include "report_generator.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>

ReportGenerator::ReportGenerator(const TransactionManager& tm,
                                 const BudgetManager& bm,
                                 const CategoryManager& cm,
                                 double currentBalance,
                                 const std::string& currency)
    : tm_(tm), bm_(bm), cm_(cm)
    , currentBalance_(currentBalance), currency_(currency)
{}

// ── Helpers ───────────────────────────────────────────────────────────────────

std::string ReportGenerator::fmt(double v) const {
    std::ostringstream o;
    o << currency_ << std::fixed << std::setprecision(2) << v;
    return o.str();
}

static std::string padR(const std::string& s, size_t w) {
    if (s.size() >= w) return s.substr(0, w);
    return s + std::string(w - s.size(), ' ');
}

static std::string rep(char c, int n) { return std::string(std::max(0, n), c); }

// Plain ASCII bar: ### for filled, ... for empty
std::string ReportGenerator::barChart(double spent, double budget, int width) const {
    if (budget <= 0) return "[" + rep('.', width) + "]";
    int filled = std::min((int)(spent / budget * width), width);
    return "[" + rep('#', filled) + rep('.', width - filled) + "]";
}

// ── Monthly summary ───────────────────────────────────────────────────────────

MonthlySummary ReportGenerator::generateMonthlySummary(const std::string& ym, int topN) const {
    MonthlySummary s;
    s.yearMonth      = ym;
    s.currentBalance = currentBalance_;

    std::map<std::string, double> catSpent;
    std::vector<Transaction> expenses;

    for (const auto& t : tm_.listTransactions({ym, "", ""})) {
        if (t.isExpense) {
            s.totalExpense += t.amount;
            catSpent[t.category] += t.amount;
            expenses.push_back(t);
        } else {
            s.totalIncome += t.amount;
        }
    }
    s.netChange = s.totalIncome - s.totalExpense;

    // Previous month spending (for rollover calculation)
    std::string prev = BudgetManager::prevMonth(ym);
    std::map<std::string, double> prevSpent;
    if (!prev.empty())
        for (const auto& t : tm_.listTransactions({prev, "", ""}))
            if (t.isExpense) prevSpent[t.category] += t.amount;

    // Build category reports
    auto budgets = bm_.getBudgetsForMonth(ym);
    std::set<std::string> allCats;
    for (const auto& [c, dummy] : catSpent) allCats.insert(c);
    for (const auto& [c, dummy] : budgets)  allCats.insert(c);

    for (const auto& cat : allCats) {
        CategoryReport cr;
        cr.category = cat;
        cr.spent    = catSpent.count(cat) ? catSpent.at(cat) : 0.0;
        if (budgets.count(cat)) {
            cr.budget = budgets.at(cat);
            if (!prev.empty()) {
                auto pb = bm_.getBudget(prev, cat);
                if (pb.has_value()) {
                    double ps = prevSpent.count(cat) ? prevSpent.at(cat) : 0.0;
                    double roll = *pb - ps;
                    if (roll > 0.005) cr.rollover = roll;
                }
            }
        }
        s.categories.push_back(cr);
    }
    std::sort(s.categories.begin(), s.categories.end(),
              [](const CategoryReport& a, const CategoryReport& b){
                  return a.category < b.category; });

    std::sort(expenses.begin(), expenses.end(),
              [](const Transaction& a, const Transaction& b){ return a.amount > b.amount; });
    int n = std::min(topN, (int)expenses.size());
    s.topExpenses.assign(expenses.begin(), expenses.begin() + n);
    return s;
}

std::string ReportGenerator::formatSummary(const MonthlySummary& s) const {
    std::ostringstream out;
    const int W = 58;

    out << "\n  +" << rep('-', W) << "+\n"
        << "  | " << padR("Monthly Summary -- " + s.yearMonth, W-2) << " |\n"
        << "  +" << rep('-', W) << "+\n";

    auto row = [&](const std::string& label, const std::string& val) {
        out << "  " << padR(label, 22) << val << "\n";
    };
    row("Total income",    fmt(s.totalIncome));
    row("Total expenses",  fmt(s.totalExpense));
    row("Net change",      (s.netChange >= 0 ? "+" : "") + fmt(s.netChange));
    row("Current balance", fmt(s.currentBalance));

    if (!s.categories.empty()) {
        out << "\n  By category:\n"
            << "  " << padR("Category", 16) << " "
            << padR("Spent", 10) << " "
            << padR("Budget", 12) << " "
            << "Chart           Status\n"
            << "  " << rep('-', 68) << "\n";

        for (const auto& cr : s.categories) {
            double eff = cr.effectiveBudget();
            

            std::string budStr = cr.budget >= 0 ? fmt(cr.budget) : "(none)";
            if (cr.rollover > 0.005) budStr += "+" + fmt(cr.rollover);

            std::string status;
            if (eff >= 0) {
                double diff = eff - cr.spent;
                if      (diff < -0.005)       status = "OVER " + fmt(-diff);
                else if (std::fabs(diff)<0.005) status = "At limit";
                else                           status = "rem. " + fmt(diff);
                if (cr.rollover > 0.005) status += " (incl. rollover)";
            }

            out << "  " << padR(cr.category, 16) << " "
                << std::setw(10) << fmt(cr.spent) << " "
                << std::setw(12) << budStr << " "
                << barChart(cr.spent, eff, 14) << "  " << status << "\n";
        }
    }

    if (!s.topExpenses.empty()) {
        out << "\n  Top " << s.topExpenses.size() << " expense(s):\n";
        int i = 1;
        for (const auto& t : s.topExpenses) {
            out << "  " << i++ << ")  " << t.date.toString()
                << "  " << std::setw(12) << fmt(t.amount)
                << "  " << padR(t.category, 14);
            if (!t.note.empty()) out << "  " << t.note;
            out << "\n";
        }
    } else {
        out << "\n  No expenses for " << s.yearMonth << ".\n";
    }
    out << "\n";
    return out.str();
}

// ── Spending trends ───────────────────────────────────────────────────────────

std::vector<TrendRow> ReportGenerator::generateTrends(const std::string& ym1,
                                                       const std::string& ym2) const {
    std::map<std::string, double> s1, s2;
    for (const auto& t : tm_.listTransactions({ym1,"",""})) if (t.isExpense) s1[t.category] += t.amount;
    for (const auto& t : tm_.listTransactions({ym2,"",""})) if (t.isExpense) s2[t.category] += t.amount;

    std::set<std::string> cats;
    for (const auto& [c,dummy] : s1) cats.insert(c);
    for (const auto& [c,dummy] : s2) cats.insert(c);

    std::vector<TrendRow> rows;
    for (const auto& cat : cats) {
        TrendRow r; r.category = cat;
        r.spent1 = s1.count(cat) ? s1.at(cat) : 0.0;
        r.spent2 = s2.count(cat) ? s2.at(cat) : 0.0;
        rows.push_back(r);
    }
    std::sort(rows.begin(), rows.end(),
              [](const TrendRow& a, const TrendRow& b){
                  return std::fabs(a.change()) > std::fabs(b.change()); });
    return rows;
}

std::string ReportGenerator::formatTrends(const std::string& ym1,
                                           const std::string& ym2) const {
    auto rows = generateTrends(ym1, ym2);
    std::ostringstream out;

    out << "\n  +" << rep('-', 66) << "+\n"
        << "  Spending Trends: " << ym1 << "  -->  " << ym2 << "\n"
        << "  +" << rep('-', 66) << "+\n";

    if (rows.empty()) { out << "  No data.\n\n"; return out.str(); }

    out << "  " << padR("Category",16) << " " << padR(ym1,12) << " "
        << padR(ym2,12) << " " << padR("Change",12) << " Trend\n"
        << "  " << rep('-', 66) << "\n";

    double tot1 = 0, tot2 = 0;
    for (const auto& r : rows) {
        double pct = r.changePct();
        std::string chg = (r.change()>=0 ? "+" : "") + fmt(r.change());
        std::string trend;
        if      (pct >  20) trend = "  ^^^";
        else if (pct >   5) trend = "   ^^ ";
        else if (pct < -20) trend = "  vvv";
        else if (pct <  -5) trend = "   vv ";
        else                trend = "   -- ";

        std::ostringstream p;
        p << std::fixed << std::setprecision(1) << (pct>=0?"+":"") << pct << "%";

        out << "  " << padR(r.category,16) << " "
            << std::setw(12) << fmt(r.spent1) << " "
            << std::setw(12) << fmt(r.spent2) << " "
            << std::setw(12) << chg << " " << trend << " " << p.str() << "\n";
        tot1 += r.spent1; tot2 += r.spent2;
    }
    double totChg = tot2 - tot1;
    out << "  " << rep('-', 66) << "\n"
        << "  " << padR("TOTAL",16) << " "
        << std::setw(12) << fmt(tot1) << " "
        << std::setw(12) << fmt(tot2) << " "
        << std::setw(12) << (totChg>=0?"+":"") + fmt(totChg) << "\n\n";
    return out.str();
}

bool ReportGenerator::exportSummary(const MonthlySummary& s,
                                    const std::string& path) const {
    std::ofstream f(path);
    if (!f) return false;
    f << formatSummary(s);
    return static_cast<bool>(f);
}
