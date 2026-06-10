#include "app.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <fstream>

// =============================================================================
//  app.cpp — Interactive UI. All business logic lives in the manager classes.
// =============================================================================

App::App(const std::string& dataDir, const std::string& accountName, Auth& auth)
    : dataDir_(dataDir), accountName_(accountName), auth_(auth)
    , acct_    (dataDir + "/balance.txt")
    , cats_    (dataDir + "/categories.txt")
    , budgets_ (dataDir + "/budgets.txt")
    , txns_    (dataDir + "/transactions.txt")
    , recur_   (dataDir + "/recurring.txt")
    , goals_   (dataDir + "/goals.txt")
    , settings_(dataDir + "/settings.txt")
{}

// ── Shared helpers ────────────────────────────────────────────────────────────

std::string App::fmt(double v) const {
    std::ostringstream o;
    o << settings_.getCurrency() << std::fixed << std::setprecision(2) << v;
    return o.str();
}

void App::saveAll() const {
    acct_.save(); cats_.save(); budgets_.save();
    txns_.save(); recur_.save(); goals_.save(); settings_.save();
}

std::vector<std::string> App::parseTags(const std::string& input) {
    std::vector<std::string> tags;
    if (input.empty()) return tags;
    std::istringstream ss(input); std::string tok;
    while (std::getline(ss, tok, ';')) if (!tok.empty()) tags.push_back(tok);
    return tags;
}

static std::string padR(const std::string& s, size_t w) {
    if (s.size() >= w) return s.substr(0, w);
    return s + std::string(w - s.size(), ' ');
}

// ── Display helpers ───────────────────────────────────────────────────────────

void App::printHeader(const std::string& title) const {
    std::cout << "\n  +" << std::string(54, '-') << "+\n"
              << "  | " << padR(title, 52) << " |\n"
              << "  | " << padR("Account: " + accountName_, 52) << " |\n"
              << "  +" << std::string(54, '-') << "+\n";
}

void App::printMainMenu() const {
    std::cout << "\n  +" << std::string(44, '=') << "+\n"
              << "  | " << padR("BUDGET MANAGER", 42) << " |\n"
              << "  +" << std::string(44, '=') << "+\n"
              << "  Account  : " << accountName_ << "\n"
              << "  Balance  : " << fmt(acct_.getBalance()) << "\n"
              << "  Currency : " << settings_.getCurrency() << "\n"
              << "\n  -- Transactions --\n"
              << "   1) View balance        2) Add income\n"
              << "   3) Record expense      4) List transactions\n"
              << "   5) Search              6) Edit tags\n"
              << "   7) Import CSV          8) Undo last\n"
              << "\n  -- Planning --\n"
              << "   9) Categories         10) Budgets\n"
              << "  11) Recurring          12) Savings goals\n"
              << "\n  -- Reports --\n"
              << "  13) Monthly summary    14) Spending trends\n"
              << "  15) Export report\n"
              << "\n  -- System --\n"
              << "  16) Currency           17) Security\n"
              << "  18) Switch account      0) Save & Exit\n"
              << "  " << std::string(44, '-') << "\n";
}

void App::printTxTable(const std::vector<Transaction>& txns) const {
    std::cout << "  " << padR("ID",5) << padR("Date",12) << padR("Amount",12)
              << padR("Type",9) << padR("Category",14) << "Tags / Note\n"
              << "  " << std::string(70, '-') << "\n";
    for (const auto& t : txns) {
        std::string tagStr;
        if (!t.tags.empty()) {
            tagStr = "[";
            for (size_t i = 0; i < t.tags.size(); ++i) {
                if (i) tagStr += ",";
                tagStr += t.tags[i];
            }
            tagStr += "] ";
        }
        std::cout << "  " << padR(std::to_string(t.id), 5)
                  << padR(t.date.toString(), 12)
                  << padR(fmt(t.amount), 12)
                  << padR(t.isExpense ? "expense" : "income", 9)
                  << padR(t.category, 14)
                  << tagStr << t.note << "\n";
    }
}

// ── Input helpers ─────────────────────────────────────────────────────────────

std::string App::readLine(const std::string& prompt,
                          const std::string& def, bool required) const {
    std::string line;
    while (true) {
        std::cout << "  " << prompt;
        if (!def.empty()) std::cout << " [" << def << "]";
        std::cout << ": ";
        if (!std::getline(std::cin, line)) { std::cout << "\n"; std::exit(0); }
        auto b = line.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) {
            if (!def.empty()) return def;
            if (!required)    return "";
            std::cout << "  (required)\n"; continue;
        }
        return line.substr(b, line.find_last_not_of(" \t\r\n") - b + 1);
    }
}

double App::readAmount(const std::string& prompt) const {
    while (true) {
        std::string s = readLine(prompt);
        try { double v = std::stod(s); if (v > 0) return v; } catch (...) {}
        std::cout << "  Enter a positive number.\n";
    }
}

Date App::readDate(const std::string& prompt) const {
    Date def = todayDate();
    while (true) {
        std::string s = readLine(prompt + " (YYYY-MM-DD)", def.toString());
        Date d; if (Date::parse(s, d)) return d;
        std::cout << "  Invalid date. Format: YYYY-MM-DD\n";
    }
}

int App::readInt(const std::string& prompt, int lo, int hi) const {
    while (true) {
        std::string s = readLine(prompt);
        try { int v = std::stoi(s); if (v >= lo && v <= hi) return v; } catch (...) {}
        std::cout << "  Enter " << lo << " to " << hi << ".\n";
    }
}

bool App::confirm(const std::string& msg) const {
    std::string s = readLine(msg + " (y/n)", "n");
    return s == "y" || s == "Y";
}

std::string App::readYearMonth(const std::string& prompt) const {
    std::string def = todayDate().toYearMonth();
    while (true) {
        std::string s = readLine(prompt + " (YYYY-MM)", def);
        if (s.size() == 7 && s[4] == '-') {
            try {
                int y = std::stoi(s.substr(0,4)), m = std::stoi(s.substr(5,2));
                if (y >= 1 && m >= 1 && m <= 12) {
                    std::ostringstream o;
                    o << std::setfill('0') << std::setw(4) << y << '-' << std::setw(2) << m;
                    return o.str();
                }
            } catch (...) {}
        }
        std::cout << "  Use YYYY-MM format.\n";
    }
}

std::string App::selectOrCreateCategory(const std::string& prompt) {
    while (true) {
        const auto& cats = cats_.getCategories();
        std::cout << "\n  " << prompt << "\n  " << std::string(28, '-') << "\n";
        if (cats.empty()) std::cout << "  (no categories yet)\n";
        else for (int i = 0; i < (int)cats.size(); ++i)
            std::cout << "  " << std::setw(2) << (i+1) << ") " << cats[i] << "\n";

        std::string inp = readLine("Number / name / 'new'");

        if (inp != "new") {
            try {
                int idx = std::stoi(inp);
                if (idx >= 1 && idx <= (int)cats.size()) return cats[idx-1];
                std::cout << "  Out of range.\n"; continue;
            } catch (...) {}
            if (cats_.exists(inp)) return inp;
            std::cout << "  Not found.\n";
            if (!confirm("  Create '" + inp + "'?")) continue;
        }
        std::string name = readLine("New category name");
        if (cats_.exists(name)) { std::cout << "  Using existing.\n"; return name; }
        cats_.addCategory(name);
        std::cout << "  Created '" << name << "'.\n";
        return name;
    }
}

// ── Startup ───────────────────────────────────────────────────────────────────

void App::applyDueRecurring() {
    std::string ym  = todayDate().toYearMonth();
    auto        due = recur_.getDueIds(ym);
    if (due.empty()) return;

    std::cout << "\n  Auto-applying " << due.size()
              << " recurring transaction(s) for " << ym << ":\n";

    for (int id : due) {
        const RecurringTransaction* rp = nullptr;
        for (const auto& r : recur_.getAll()) if (r.id == id) { rp = &r; break; }
        if (!rp) continue;

        Date d; int day = std::min(rp->dayOfMonth, 28);
        std::string ds = ym + "-" + (day < 10 ? "0" : "") + std::to_string(day);
        Date::parse(ds, d);

        Transaction t;
        t.id = txns_.nextId(); t.date = d; t.amount = rp->amount;
        t.isExpense = rp->isExpense; t.category = rp->category;
        t.note = rp->description + " (recurring)";
        txns_.addTransaction(t);
        acct_.adjustBalance(t.amount, t.isExpense);
        recur_.markApplied(id, ym);

        std::cout << "  " << (rp->isExpense ? "- " : "+ ")
                  << fmt(rp->amount) << "  " << rp->description
                  << " (" << rp->category << ")\n";
    }
    std::cout << "  Balance: " << fmt(acct_.getBalance()) << "\n";
}

// ── Transaction actions ───────────────────────────────────────────────────────

void App::viewBalance() {
    std::cout << "\n  Balance: " << fmt(acct_.getBalance()) << "\n";
}

void App::addIncome() {
    printHeader("ADD INCOME");
    Date d = readDate("Date"); double amt = readAmount("Amount");
    std::string cat  = selectOrCreateCategory("Category");
    std::string tags = readLine("Tags (semicolon-separated, optional)", "", false);
    std::string note = readLine("Note (optional)", "", false);

    std::cout << "\n  + " << fmt(amt) << "  on " << d.toString() << "  [" << cat << "]\n";
    if (!confirm("Confirm?")) { std::cout << "  Cancelled.\n"; return; }

    Transaction t;
    t.id = txns_.nextId(); t.date = d; t.amount = amt;
    t.isExpense = false; t.category = cat; t.tags = parseTags(tags); t.note = note;
    txns_.addTransaction(t); acct_.adjustBalance(amt, false);
    std::cout << "  Saved. Balance: " << fmt(acct_.getBalance()) << "\n";
}

void App::recordExpense() {
    printHeader("RECORD EXPENSE");
    Date d = readDate("Date"); double amt = readAmount("Amount");
    std::string cat  = selectOrCreateCategory("Category");
    std::string tags = readLine("Tags (semicolon-separated, optional)", "", false);
    std::string note = readLine("Note (optional)", "", false);

    std::cout << "\n  - " << fmt(amt) << "  on " << d.toString() << "  [" << cat << "]\n";

    if (acct_.getBalance() - amt < 0.0) {
        std::cout << "  WARNING: balance would go negative ("
                  << fmt(acct_.getBalance() - amt) << ").\n";
        if (!confirm("  Allow?")) { std::cout << "  Cancelled.\n"; return; }
    }
    if (!confirm("Confirm?")) { std::cout << "  Cancelled.\n"; return; }

    // Non-blocking budget warning with rollover
    std::string ym = d.toYearMonth(), prev = BudgetManager::prevMonth(ym);
    double prevSpent = 0.0;
    if (!prev.empty())
        for (const auto& tx : txns_.listTransactions({prev, cat, ""}))
            if (tx.isExpense) prevSpent += tx.amount;
    double effBudget = budgets_.getEffectiveBudget(ym, cat, prevSpent);
    if (effBudget >= 0.0) {
        double spent = 0.0;
        for (const auto& tx : txns_.listTransactions({ym, cat, ""}))
            if (tx.isExpense) spent += tx.amount;
        if (spent + amt > effBudget)
            std::cout << "  NOTE: over budget for '" << cat << "' ("
                      << fmt(spent + amt) << " / " << fmt(effBudget) << ")\n";
    }

    Transaction t;
    t.id = txns_.nextId(); t.date = d; t.amount = amt;
    t.isExpense = true; t.category = cat; t.tags = parseTags(tags); t.note = note;
    txns_.addTransaction(t); acct_.adjustBalance(amt, true);
    std::cout << "  Saved. Balance: " << fmt(acct_.getBalance()) << "\n";
}

void App::listTransactions() {
    printHeader("LIST TRANSACTIONS");
    std::cout << "  1) All  2) By month  3) By category  4) Month + category\n";
    int c = readInt("Choice", 1, 4);
    TransactionFilter f;
    if (c == 2 || c == 4) f.yearMonth = readYearMonth("Month");
    if (c == 3 || c == 4) {
        const auto& cats = cats_.getCategories();
        for (int i = 0; i < (int)cats.size(); ++i)
            std::cout << "  " << (i+1) << ") " << cats[i] << "\n";
        f.category = readLine("Category (blank = all)", "", false);
    }
    auto txns = txns_.listTransactions(f);
    if (txns.empty()) { std::cout << "  No transactions found.\n"; return; }

    const int PAGE = 10;
    int total = (int)txns.size(), pages = (total+PAGE-1)/PAGE, page = 0;
    while (true) {
        int from = page*PAGE, to = std::min(from+PAGE, total);
        std::cout << "\n  Page " << (page+1) << "/" << pages
                  << "  (" << total << " results)\n";
        printTxTable({txns.begin()+from, txns.begin()+to});
        if (pages <= 1) break;
        std::cout << "  [n]ext [p]rev [q]uit: ";
        std::string nav; if (!std::getline(std::cin, nav)) break;
        if      (nav=="n" && page<pages-1) ++page;
        else if (nav=="p" && page>0)       --page;
        else if (nav=="q")                  break;
    }
}

void App::searchTransactions() {
    printHeader("SEARCH TRANSACTIONS");
    std::string kw = readLine("Keyword");
    auto txns = txns_.listTransactions({"", "", kw});
    if (txns.empty()) { std::cout << "  No results for '" << kw << "'.\n"; return; }
    std::cout << "\n  " << txns.size() << " result(s):\n";
    printTxTable(txns);
}

void App::manageTags() {
    printHeader("EDIT TAGS");
    int id = readInt("Transaction ID", 1, txns_.nextId());
    auto all = txns_.listTransactions({});
    auto it  = std::find_if(all.begin(), all.end(),
                            [id](const Transaction& t){ return t.id == id; });
    if (it == all.end()) { std::cout << "  Not found.\n"; return; }

    Transaction t = *it;
    std::cout << "  " << t.date.toString() << "  " << fmt(t.amount)
              << "  [" << t.category << "]  " << t.note << "\n";
    std::cout << "  Current tags: ";
    if (t.tags.empty()) std::cout << "(none)\n";
    else {
        for (size_t i = 0; i < t.tags.size(); ++i) {
            if (i) std::cout << ", ";
            std::cout << t.tags[i];
        }
        std::cout << "\n";
    }
    t.tags = parseTags(readLine("New tags (blank to clear)", "", false));
    txns_.removeTransaction(id);
    txns_.addTransaction(t);
    std::cout << "  Tags updated.\n";
}



void App::undoLastTransaction() {
    printHeader("UNDO LAST TRANSACTION");
    auto last = txns_.getLastTransaction();
    if (!last) { std::cout << "  No transactions to undo.\n"; return; }
    const auto& t = *last;
    std::cout << "\n  " << (t.isExpense ? "- " : "+ ") << fmt(t.amount)
              << "  " << t.date.toString() << "  [" << t.category << "]"
              << "  " << t.note << "  (ID " << t.id << ")\n";
    if (!confirm("Undo?")) { std::cout << "  Cancelled.\n"; return; }
    acct_.adjustBalance(t.amount, !t.isExpense);
    txns_.removeTransaction(t.id);
    std::cout << "  Done. Balance: " << fmt(acct_.getBalance()) << "\n";
}

// ── Planning actions ──────────────────────────────────────────────────────────

void App::manageCategories() {
    while (true) {
        printHeader("CATEGORIES");
        const auto& cats = cats_.getCategories();
        if (cats.empty()) std::cout << "  (none)\n";
        else for (int i = 0; i < (int)cats.size(); ++i)
            std::cout << "  " << std::setw(2) << (i+1) << ") " << cats[i] << "\n";
        std::cout << "\n  1) Add  2) Rename  3) Delete  0) Back\n";
        int c = readInt("Choice", 0, 3); if (c == 0) break;
        if (c == 1) {
            std::string n = readLine("Name");
            std::cout << (cats_.addCategory(n) ? "  Added.\n" : "  Already exists.\n");
        } else if (c == 2) {
            std::string from = readLine("Current name");
            if (!cats_.exists(from)) { std::cout << "  Not found.\n"; continue; }
            std::string to = readLine("New name");
            if (cats_.renameCategory(from, to)) {
                txns_.renameCategory(from, to);
                std::cout << "  Renamed.\n";
            } else std::cout << "  Failed.\n";
        } else if (c == 3) {
            std::string n = readLine("Name to delete");
            if (!cats_.exists(n)) { std::cout << "  Not found.\n"; continue; }
            auto used = txns_.listTransactions({"", n, ""});
            if (!used.empty()) {
                std::cout << "  " << used.size() << " transaction(s) use this.\n";
                if (!confirm("  Delete anyway?")) continue;
            }
            cats_.deleteCategory(n); std::cout << "  Deleted.\n";
        }
    }
}

void App::manageBudgets() {
    while (true) {
        printHeader("BUDGETS");
        std::cout << "  1) Set/update  2) Remove  3) View month  4) Copy from month  0) Back\n";
        int c = readInt("Choice", 0, 4); if (c == 0) break;
        if (c == 1) {
            std::string ym = readYearMonth("Month");
            std::string cat = selectOrCreateCategory("Category");
            double amt = readAmount("Amount");
            budgets_.setBudget(ym, cat, amt);
            std::cout << "  Set: " << cat << " / " << ym << " = " << fmt(amt) << "\n";
        } else if (c == 2) {
            budgets_.removeBudget(readYearMonth("Month"), readLine("Category"));
            std::cout << "  Removed.\n";
        } else if (c == 3) {
            std::string ym = readYearMonth("Month");
            auto map = budgets_.getBudgetsForMonth(ym);
            if (map.empty()) { std::cout << "  No budgets for " << ym << ".\n"; continue; }
            std::cout << "\n  Budgets for " << ym << ":\n" << "  " << std::string(30,'-') << "\n";
            for (const auto& [cat, amt] : map)
                std::cout << "  " << padR(cat, 20) << fmt(amt) << "\n";
        } else if (c == 4) {
            std::string src = readYearMonth("Copy FROM month");
            auto srcMap = budgets_.getBudgetsForMonth(src);
            if (srcMap.empty()) { std::cout << "  No budgets in " << src << ".\n"; continue; }
            std::cout << "  " << srcMap.size() << " budget(s) found in " << src << ".\n";
            std::string dest = readYearMonth("Copy TO month");
            if (src == dest) { std::cout << "  Same month, nothing to do.\n"; continue; }
            bool overwrite = false;
            if (!budgets_.getBudgetsForMonth(dest).empty())
                overwrite = confirm("  Destination has budgets. Overwrite?");
            int n = budgets_.copyBudgets(src, dest, overwrite);
            std::cout << "  Copied " << n << " budget(s) to " << dest << ".\n";
        }
    }
}

void App::manageRecurring() {
    while (true) {
        printHeader("RECURRING TRANSACTIONS");
        const auto& all = recur_.getAll();
        if (all.empty()) std::cout << "  (none)\n";
        else {
            std::cout << "  " << padR("ID",4) << padR("Description",22)
                      << padR("Amount",12) << padR("Type",9)
                      << padR("Category",14) << "Day\n"
                      << "  " << std::string(65,'-') << "\n";
            for (const auto& r : all)
                std::cout << "  " << padR(std::to_string(r.id),4)
                          << padR(r.description,22) << padR(fmt(r.amount),12)
                          << padR(r.isExpense?"expense":"income",9)
                          << padR(r.category,14) << r.dayOfMonth << "\n";
        }
        std::cout << "\n  1) Add  2) Delete  3) Apply due  0) Back\n";
        int c = readInt("Choice", 0, 3); if (c == 0) break;
        if (c == 1) {
            RecurringTransaction r; r.id = recur_.nextId();
            r.description = readLine("Description"); r.amount = readAmount("Amount");
            std::cout << "  1) Expense  2) Income\n";
            r.isExpense   = (readInt("Type", 1, 2) == 1);
            r.category    = selectOrCreateCategory("Category");
            r.dayOfMonth  = readInt("Day of month (1-28)", 1, 28);
            recur_.addRecurring(r); std::cout << "  Added.\n";
        } else if (c == 2) {
            if (all.empty()) { std::cout << "  Nothing to delete.\n"; continue; }
            int id = readInt("ID to delete", 1, recur_.nextId());
            std::cout << (recur_.removeRecurring(id) ? "  Deleted.\n" : "  Not found.\n");
        } else if (c == 3) {
            applyDueRecurring();
        }
    }
}

void App::manageSavingsGoals() {
    while (true) {
        printHeader("SAVINGS GOALS");
        const auto& all = goals_.getAll();
        if (all.empty()) std::cout << "  (no goals)\n";
        else {
            std::cout << "  " << padR("ID",4) << padR("Goal",22)
                      << padR("Saved",12) << padR("Target",12) << "Progress\n"
                      << "  " << std::string(60,'-') << "\n";
            for (const auto& g : all) {
                int pct  = (int)(g.progress() * 100);
                int bars = pct / 5;
                std::string bar = "[" + std::string(bars,'#') + std::string(20-bars,'.') + "]";
                std::cout << "  " << padR(std::to_string(g.id),4)
                          << padR(g.name,22) << padR(fmt(g.savedAmount),12)
                          << padR(fmt(g.targetAmount),12)
                          << bar << " " << pct << "%"
                          << (g.achieved ? "  DONE" : "") << "\n";
            }
        }
        std::cout << "\n  1) Add  2) Update saved  3) Mark achieved  4) Delete  0) Back\n";
        int c = readInt("Choice", 0, 4); if (c == 0) break;
        if (c == 1) {
            SavingsGoal g; g.id = goals_.nextId();
            g.name         = readLine("Goal name");
            g.targetAmount = readAmount("Target amount");
            g.deadline     = readLine("Deadline YYYY-MM (optional)", "", false);
            goals_.addGoal(g); std::cout << "  Goal added.\n";
        } else if (c == 2) {
            if (all.empty()) { std::cout << "  No goals.\n"; continue; }
            int id = readInt("Goal ID", 1, goals_.nextId());
            auto g = goals_.findById(id);
            if (!g) { std::cout << "  Not found.\n"; continue; }
            std::cout << "  Current: " << fmt(g->savedAmount) << " / " << fmt(g->targetAmount) << "\n";
            double amt = readAmount("New total saved amount");
            goals_.updateSaved(id, amt);
            std::cout << (amt >= g->targetAmount ? "  Goal ACHIEVED!\n"
                                                 : "  Updated. Remaining: " + fmt(g->targetAmount - amt) + "\n");
        } else if (c == 3) {
            if (all.empty()) { std::cout << "  No goals.\n"; continue; }
            int id = readInt("Goal ID", 1, goals_.nextId());
            std::cout << (goals_.markAchieved(id) ? "  Marked achieved.\n" : "  Not found.\n");
        } else if (c == 4) {
            if (all.empty()) { std::cout << "  No goals.\n"; continue; }
            int id = readInt("Goal ID", 1, goals_.nextId());
            std::cout << (goals_.removeGoal(id) ? "  Deleted.\n" : "  Not found.\n");
        }
    }
}

// ── Report actions ────────────────────────────────────────────────────────────

void App::monthlySummary() {
    printHeader("MONTHLY SUMMARY");
    std::string ym = readYearMonth("Month");
    ReportGenerator rg(txns_, budgets_, cats_, acct_.getBalance(), settings_.getCurrency());
    std::cout << rg.formatSummary(rg.generateMonthlySummary(ym));
}

void App::spendingTrends() {
    printHeader("SPENDING TRENDS");
    std::string ym1 = readYearMonth("Older month");
    std::string ym2 = readYearMonth("Newer month");
    if (ym1 == ym2) { std::cout << "  Choose two different months.\n"; return; }
    ReportGenerator rg(txns_, budgets_, cats_, acct_.getBalance(), settings_.getCurrency());
    std::cout << rg.formatTrends(ym1, ym2);
}

void App::exportMonthlyReport() {
    printHeader("EXPORT REPORT");
    std::string ym   = readYearMonth("Month");
    std::string path = readLine("Output file", "report-" + ym + ".txt");
    ReportGenerator rg(txns_, budgets_, cats_, acct_.getBalance(), settings_.getCurrency());
    auto s = rg.generateMonthlySummary(ym);
    std::cout << (rg.exportSummary(s, path) ? "  Saved to '" + path + "'.\n"
                                            : "  ERROR: could not write '" + path + "'.\n");
}

// ── System actions ────────────────────────────────────────────────────────────

void App::currencySetting() {
    printHeader("CURRENCY");
    std::cout << "  Current: '" << settings_.getCurrency() << "'\n\n"
              << "  1) Rs.  2) $  3) EUR  4) GBP  5) Custom\n";
    int c = readInt("Choice", 1, 5);
    std::string sym;
    switch (c) {
        case 1: sym = "Rs. "; break;
        case 2: sym = "$ ";   break;
        case 3: sym = "EUR "; break;
        case 4: sym = "GBP "; break;
        case 5: sym = readLine("Symbol (e.g. 'JPY ')"); break;
        default: sym = "Rs. ";
    }
    settings_.setCurrency(sym);
    std::cout << "  Currency set to '" << sym << "'.\n";
}

void App::securitySettings() {
    while (true) {
        printHeader("SECURITY");
        std::cout << "  PIN: " << (auth_.isPinSet() ? "ENABLED" : "DISABLED") << "\n\n";
        if (!auth_.isPinSet()) std::cout << "  1) Set PIN\n";
        else { std::cout << "  1) Change PIN\n  2) Remove PIN\n"; }
        std::cout << "  0) Back\n";
        int c = readInt("Choice", 0, 2); if (c == 0) break;
        if (c == 1) { if (!auth_.isPinSet()) auth_.setupPin(); else auth_.changePin(); }
        else if (c == 2) auth_.removePin();
    }
}

// ── Main run loop ─────────────────────────────────────────────────────────────

bool App::run() {
    std::cout << "  Loading data...\n";
    applyDueRecurring();

    while (true) {
        printMainMenu();
        int ch = readInt("Choice", 0, 18);
        switch (ch) {
            case  1: viewBalance();         break;
            case  2: addIncome();           break;
            case  3: recordExpense();       break;
            case  4: listTransactions();    break;
            case  5: searchTransactions();  break;
            case  6: manageTags();          break;
            case  7: importCsv();           break;
            case  8: undoLastTransaction(); break;
            case  9: manageCategories();    break;
            case 10: manageBudgets();       break;
            case 11: manageRecurring();     break;
            case 12: manageSavingsGoals();  break;
            case 13: monthlySummary();      break;
            case 14: spendingTrends();      break;
            case 15: exportMonthlyReport(); break;
            case 16: currencySetting();     break;
            case 17: securitySettings();    break;
            case 18: saveAll(); return true;
            case  0:
                std::cout << "\n  Saving... ";
                saveAll();
                std::cout << "Done. Goodbye!\n\n";
                return false;
        }
    }
}

// =============================================================================
//  CSV Import — kept here since it's only called from importCsv()
// =============================================================================

static std::vector<std::string> splitCsvRow(const std::string& line) {
    std::vector<std::string> fields; std::string cur; bool inQ=false;
    for (size_t i=0;i<line.size();++i) {
        char c=line[i];
        if (c=='"') { if (inQ&&i+1<line.size()&&line[i+1]=='"') {cur+='"';++i;} else inQ=!inQ; }
        else if (c==','&&!inQ) { fields.push_back(cur); cur.clear(); }
        else cur+=c;
    }
    fields.push_back(cur); return fields;
}
static std::string csvTrim(const std::string& s) {
    auto b=s.find_first_not_of(" \t\r\n"); if (b==std::string::npos) return "";
    return s.substr(b,s.find_last_not_of(" \t\r\n")-b+1);
}
static int readColNum(const std::string& prompt, int maxCol) {
    while (true) {
        std::cout << "  " << prompt << " (0-" << maxCol << ", -1 to skip): ";
        std::string s; if (!std::getline(std::cin,s)) std::exit(0);
        try { int v=std::stoi(s); if (v>=-1&&v<=maxCol) return v; } catch (...) {}
        std::cout << "  Enter -1 to " << maxCol << ".\n";
    }
}

void App::importCsv() {
    printHeader("IMPORT CSV");
    std::string path = readLine("CSV file path");

    std::ifstream f(path);
    if (!f) { std::cout << "  Cannot open file.\n"; return; }

    // Read preview lines
    std::vector<std::string> preview;
    std::string line;
    while (std::getline(f,line) && preview.size()<4) preview.push_back(line);
    f.close();
    if (preview.empty()) { std::cout << "  File is empty.\n"; return; }

    // Show column index header
    auto headers = splitCsvRow(preview[0]);
    int maxCol = (int)headers.size()-1;
    std::cout << "\n  -- File preview --\n  Col: ";
    for (int i=0;i<=maxCol;++i) std::cout << std::setw(3)<<i<<" ";
    std::cout << "\n";
    for (const auto& l : preview) {
        auto fields = splitCsvRow(l);
        std::cout << "       ";
        for (const auto& fld : fields) std::cout << std::setw(3)<<csvTrim(fld).substr(0,10)<<" ";
        std::cout << "\n";
    }

    std::cout << "\n  Map columns:\n";
    int dateCol   = readColNum("Date column",   maxCol);
    int amtCol    = readColNum("Amount column", maxCol);
    if (dateCol<0||amtCol<0) { std::cout << "  Date and Amount required.\n"; return; }

    int typeCol=-1; bool allExpense=true; std::string expKw;
    std::cout << "  Debit/Credit column? (y/n): ";
    std::string ans; std::getline(std::cin,ans);
    if (ans=="y"||ans=="Y") {
        typeCol=readColNum("Debit/Credit column",maxCol); allExpense=false;
        std::cout << "  Keyword that means EXPENSE (e.g. debit): ";
        std::getline(std::cin,expKw);
    }
    int catCol  = readColNum("Category column (-1=default)", maxCol);
    int noteCol = readColNum("Note column (-1=none)",         maxCol);
    std::string defaultCat = readLine("Default category");

    // Import
    std::ifstream fin(path); if (!fin) return;
    std::vector<Transaction> imported; bool first=true; int skipped=0;
    int nextId = txns_.nextId();

    while (std::getline(fin,line)) {
        if (first) { first=false; continue; }
        line=csvTrim(line); if (line.empty()) continue;
        auto fields=splitCsvRow(line);
        auto safe=[&](int idx)->std::string {
            return (idx>=0&&idx<(int)fields.size()) ? csvTrim(fields[idx]) : "";
        };
        Date d; if (!Date::parse(safe(dateCol),d)) { ++skipped; continue; }
        std::string amtStr; for (char c:safe(amtCol)) { if (std::isdigit(c)||c=='.'||c=='-') amtStr+=c; }
        double amt=0; try { amt=std::stod(amtStr); } catch (...) { ++skipped; continue; }
        if (amt<0) amt=-amt;
        if (amt<=0) { ++skipped; continue; }
        bool isExp=allExpense;
        if (typeCol>=0) {
            std::string tf=safe(typeCol);
            std::transform(tf.begin(),tf.end(),tf.begin(),::tolower);
            std::string kw=expKw; std::transform(kw.begin(),kw.end(),kw.begin(),::tolower);
            isExp=(tf.find(kw)!=std::string::npos);
        }
        std::string cat=catCol>=0?safe(catCol):defaultCat;
        if (cat.empty()) cat=defaultCat;
        if (!cats_.exists(cat)) cats_.addCategory(cat);
        Transaction t;
        t.id=nextId++; t.date=d; t.amount=amt; t.isExpense=isExp;
        t.category=cat; t.note=noteCol>=0?safe(noteCol):"";
        imported.push_back(t);
    }
    if (skipped>0) std::cout << "  (skipped " << skipped << " bad rows)\n";
    if (imported.empty()) { std::cout << "  Nothing imported.\n"; return; }

    std::cout << "\n  Preview (" << std::min(3,(int)imported.size()) << " of " << imported.size() << "):\n";
    printTxTable({imported.begin(), imported.begin()+std::min(3,(int)imported.size())});
    if (!confirm("Import all " + std::to_string(imported.size()) + " row(s)?")) {
        std::cout << "  Cancelled.\n"; return;
    }
    for (auto& tx : imported) { txns_.addTransaction(tx); acct_.adjustBalance(tx.amount,tx.isExpense); }
    std::cout << "  Imported " << imported.size() << " transaction(s).\n"
              << "  Balance: " << fmt(acct_.getBalance()) << "\n";
}
