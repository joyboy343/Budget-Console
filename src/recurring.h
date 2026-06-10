#pragma once
#include <optional>
#include <string>
#include <vector>

// ── RecurringTransaction ──────────────────────────────────────────────────────
struct RecurringTransaction {
    int         id            = 0;
    std::string description;
    double      amount        = 0.0;
    bool        isExpense     = true;
    std::string category;
    int         dayOfMonth    = 1;   // 1-28
    std::string lastAppliedMonth;    // "YYYY-MM" or ""

    std::string toCSV() const;
    static bool fromCSV(const std::string& line, RecurringTransaction& out, std::string& err);
};

// ── RecurringManager ──────────────────────────────────────────────────────────
class RecurringManager {
public:
    explicit RecurringManager(const std::string& path);

    void addRecurring(RecurringTransaction rt);
    bool removeRecurring(int id);
    const std::vector<RecurringTransaction>& getAll() const;
    std::vector<int> getDueIds(const std::string& yearMonth) const;
    void markApplied(int id, const std::string& yearMonth);
    int  nextId() const;
    void load(); void save() const;

private:
    std::string                       path_;
    std::vector<RecurringTransaction> items_;
    int                               maxId_ = 0;
    void updateMaxId();
};
