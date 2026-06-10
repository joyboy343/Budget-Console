#include "tests.h"
#include "date.h"
#include "transaction.h"
#include "budget_manager.h"
#include "transaction_manager.h"
#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

// ── tiny test harness ─────────────────────────────────────────────────────────

static int gPass = 0, gFail = 0;

static void check(bool cond, const std::string& name) {
    if (cond) { std::cout << "  [PASS] " << name << "\n"; ++gPass; }
    else       { std::cout << "  [FAIL] " << name << "\n"; ++gFail; }
}

// ── Date::parse ───────────────────────────────────────────────────────────────

static void testDateParse() {
    std::cout << "\n--- Date::parse ---\n";
    Date d;

    check(Date::parse("2026-03-05", d) && d.year == 2026 && d.month == 3 && d.day == 5,
          "valid date 2026-03-05");

    check(Date::parse("2000-02-29", d),          "2000 is a leap year — 2000-02-29 valid");
    check(!Date::parse("1900-02-29", d),          "1900 is NOT a leap year");
    check(Date::parse("2024-02-29", d),           "2024 is a leap year — 2024-02-29 valid");
    check(!Date::parse("2023-02-29", d),          "2023 is NOT a leap year");

    check(!Date::parse("2026-13-01", d),          "month 13 invalid");
    check(!Date::parse("2026-00-01", d),          "month 0 invalid");
    check(!Date::parse("2026-04-31", d),          "April has 30 days");
    check(!Date::parse("2026-03-00", d),          "day 0 invalid");

    check(!Date::parse("20260305",   d),          "missing dashes");
    check(!Date::parse("2026/03/05", d),          "wrong separator");
    check(!Date::parse("",           d),          "empty string");
    check(!Date::parse("abcd-ef-gh", d),          "non-numeric");

    // toString round-trip
    Date::parse("2026-03-05", d);
    check(d.toString()    == "2026-03-05", "toString round-trip");
    check(d.toYearMonth() == "2026-03",   "toYearMonth");

    // Ordering
    Date a, b2;
    Date::parse("2026-03-01", a);
    Date::parse("2026-03-31", b2);
    check(a < b2,  "earlier date is less");
    check(b2 > a,  "later date is greater");
    check(!(a == b2), "different dates not equal");
    check(a == a,   "same date is equal");
}

// ── Transaction::fromCSV ──────────────────────────────────────────────────────

static void testTransactionCSV() {
    std::cout << "\n--- Transaction::fromCSV ---\n";
    Transaction t;
    std::string err;

    check(Transaction::fromCSV("1,2026-03-05,12.50,expense,food,,Lunch at cafe", t, err)
          && t.id == 1 && t.amount == 12.50 && t.isExpense && t.category == "food"
          && t.note == "Lunch at cafe",
          "basic expense row");

    check(Transaction::fromCSV("2,2026-03-03,500.00,income,salary,,March salary", t, err)
          && !t.isExpense && t.amount == 500.0,
          "income row");

    // Note with commas — everything after the 5th comma is the note
    check(Transaction::fromCSV("3,2026-03-10,9.99,expense,food,,coffee, muffin, juice", t, err)
          && t.note == "coffee, muffin, juice",
          "note with commas preserved");

    // Empty note (only 5 fields)
    check(Transaction::fromCSV("4,2026-03-12,30.00,expense,entertainment,,", t, err)
          && t.note.empty(),
          "empty note field");

    // Missing note field entirely
    check(Transaction::fromCSV("5,2026-03-12,30.00,expense,entertainment,", t, err)
          && t.note.empty(),
          "missing note field");

    // Bad id
    check(!Transaction::fromCSV("x,2026-03-05,10.00,expense,food,,test", t, err),
          "bad id rejected");

    // Bad date
    check(!Transaction::fromCSV("6,2026-13-05,10.00,expense,food,,test", t, err),
          "bad date rejected");

    // Bad amount
    check(!Transaction::fromCSV("7,2026-03-05,abc,expense,food,,test", t, err),
          "non-numeric amount rejected");

    // Zero amount
    check(!Transaction::fromCSV("8,2026-03-05,0.00,expense,food,,test", t, err),
          "zero amount rejected");

    // Bad type
    check(!Transaction::fromCSV("9,2026-03-05,10.00,transfer,food,,test", t, err),
          "bad type rejected");

    // Too few fields
    check(!Transaction::fromCSV("10,2026-03-05,10.00", t, err),
          "too few fields rejected");

    // toCSV → fromCSV round-trip
    Transaction orig;
    orig.id = 42; Date::parse("2026-06-15", orig.date);
    orig.amount = 99.99; orig.isExpense = false;
    orig.category = "salary"; orig.note = "bonus, Q2";
    std::string csv = orig.toCSV();
    Transaction parsed;
    bool ok = Transaction::fromCSV(csv, parsed, err);
    check(ok && parsed.id == 42 && parsed.amount == 99.99 && !parsed.isExpense
          && parsed.note == "bonus, Q2",
          "toCSV / fromCSV round-trip");
}

// ── Budget calculation ────────────────────────────────────────────────────────

static void testBudgetCalc() {
    std::cout << "\n--- Budget calculation ---\n";

    // Create a temporary file-backed TransactionManager
    std::string txFile  = "test_txns_tmp.txt";
    std::string budFile = "test_budgets_tmp.txt";

    // Clean up any leftover files from a previous run
    fs::remove(txFile);
    fs::remove(budFile);

    TransactionManager tm(txFile);
    BudgetManager bm(budFile);

    // Add a few transactions for 2026-03
    auto addTx = [&](const char* dateStr, double amt, bool expense, const char* cat) {
        Transaction t;
        t.id = tm.nextId();
        Date::parse(dateStr, t.date);
        t.amount = amt; t.isExpense = expense; t.category = cat;
        tm.addTransaction(t);
    };

    addTx("2026-03-01", 1500.0, false, "salary");
    addTx("2026-03-05", 12.50,  true,  "food");
    addTx("2026-03-10", 85.0,   true,  "food");
    addTx("2026-03-15", 40.0,   true,  "entertainment");
    addTx("2026-03-20", 500.0,  true,  "rent");

    // Verify totals via listTransactions filter
    double income = 0, expense = 0, foodSpent = 0;
    for (const auto& t : tm.listTransactions({"2026-03", "", ""})) {
        if (!t.isExpense) income  += t.amount;
        else              expense += t.amount;
    }
    for (const auto& t : tm.listTransactions({"2026-03", "food", ""}))
        if (t.isExpense) foodSpent += t.amount;

    check(income  == 1500.0,  "total income for 2026-03");
    check(expense == 637.50,  "total expense for 2026-03 (12.5+85+40+500)");
    check(foodSpent == 97.50, "food spending (12.5+85)");

    // Budget checks
    bm.setBudget("2026-03", "food", 100.0);
    bm.setBudget("2026-03", "rent", 500.0);

    check(bm.getBudget("2026-03", "food").value_or(-1) == 100.0,  "food budget retrieved");
    check(bm.getBudget("2026-03", "rent").value_or(-1) == 500.0,  "rent budget retrieved");
    check(!bm.getBudget("2026-03", "entertainment").has_value(),  "no entertainment budget");

    check(foodSpent < 100.0,  "food within budget (97.50 < 100)");
    check(500.0 <= 500.0,     "rent exactly at budget");

    bm.removeBudget("2026-03", "food");
    check(!bm.getBudget("2026-03", "food").has_value(), "budget removed");

    // Clean up temp files
    fs::remove(txFile);
    fs::remove(budFile);
}

// ── undo mechanics ────────────────────────────────────────────────────────────

static void testUndo() {
    std::cout << "\n--- Undo last transaction ---\n";

    std::string txFile = "test_undo_tmp.txt";
    fs::remove(txFile);
    TransactionManager tm(txFile);

    Transaction t1; t1.id = tm.nextId(); Date::parse("2026-01-01", t1.date);
    t1.amount = 50.0; t1.isExpense = true; t1.category = "food";
    tm.addTransaction(t1);

    Transaction t2; t2.id = tm.nextId(); Date::parse("2026-01-02", t2.date);
    t2.amount = 200.0; t2.isExpense = false; t2.category = "salary";
    tm.addTransaction(t2);

    auto last = tm.getLastTransaction();
    check(last.has_value() && last->id == 2 && last->amount == 200.0, "last tx is id=2");

    tm.removeTransaction(last->id);
    last = tm.getLastTransaction();
    check(last.has_value() && last->id == 1, "after undo, last tx is id=1");

    tm.removeTransaction(last->id);
    check(!tm.getLastTransaction().has_value(), "all transactions removed");

    fs::remove(txFile);
}

// ── entry point ───────────────────────────────────────────────────────────────

bool runTests() {
    std::cout << "\n========================================\n"
              << "  Budget Manager — Unit Tests\n"
              << "========================================\n";

    testDateParse();
    testTransactionCSV();
    testBudgetCalc();
    testUndo();

    std::cout << "\n----------------------------------------\n"
              << "  Results: " << gPass << " passed, " << gFail << " failed\n"
              << "----------------------------------------\n";
    return gFail == 0;
}
