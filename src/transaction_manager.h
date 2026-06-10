#pragma once
#include "transaction.h"
#include <optional>
#include <string>
#include <vector>

struct TransactionFilter {
    std::string yearMonth; // "" = all months
    std::string category;  // "" = all categories
    std::string keyword;   // "" = no keyword filter; matches note OR category (case-insensitive)
};

class TransactionManager {
public:
    explicit TransactionManager(const std::string& path);

    void addTransaction(Transaction t);          // assigns id if <= 0
    bool removeTransaction(int id);
    std::optional<Transaction> getLastTransaction() const; // highest id

    // Returns matching transactions sorted by date descending, then id descending
    std::vector<Transaction> listTransactions(const TransactionFilter& filter = {}) const;

    // Update the category name in every stored transaction
    void renameCategory(const std::string& from, const std::string& to);

    int nextId() const;

    void load();
    void save() const;

private:
    std::string path_;
    std::vector<Transaction> txns_;
    int maxId_ = 0;

    void updateMaxId();
};
