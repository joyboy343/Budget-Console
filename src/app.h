#pragma once
#include "account.h"
#include "auth.h"
#include "budget_manager.h"
#include "recurring.h"
#include "report_generator.h"
#include "savings_goal.h"
#include "transaction_manager.h"
#include <string>

class App {
public:
    App(const std::string& dataDir, const std::string& accountName, Auth& auth);
    bool run(); // returns true = switch account

private:
    std::string        dataDir_;
    std::string        accountName_;
    Auth&              auth_;

    AccountManager     acct_;
    CategoryManager    cats_;
    BudgetManager      budgets_;
    TransactionManager txns_;
    RecurringManager   recur_;
    SavingsGoalManager goals_;
    SettingsManager    settings_;

    // startup
    void applyDueRecurring();

    // menus
    void viewBalance();
    void addIncome();
    void recordExpense();
    void listTransactions();
    void searchTransactions();
    void manageTags();
    void importCsv();
    void manageCategories();
    void manageBudgets();
    void manageRecurring();
    void manageSavingsGoals();
    void monthlySummary();
    void spendingTrends();
    void exportMonthlyReport();
    void currencySetting();
    void securitySettings();
    void undoLastTransaction();

    // input helpers
    std::string readLine(const std::string& prompt,
                         const std::string& def = "", bool required = true) const;
    double      readAmount(const std::string& prompt) const;
    Date        readDate(const std::string& prompt) const;
    int         readInt(const std::string& prompt, int lo, int hi) const;
    bool        confirm(const std::string& msg) const;
    std::string readYearMonth(const std::string& prompt) const;
    std::string selectOrCreateCategory(const std::string& prompt);

    // display helpers
    void printHeader(const std::string& title) const;
    void printMainMenu() const;
    void printTxTable(const std::vector<Transaction>& txns) const;

    std::string fmt(double v) const;
    static std::vector<std::string> parseTags(const std::string& input);
    void saveAll() const;
};
