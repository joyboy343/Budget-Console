#pragma once
#include <map>
#include <string>
#include <vector>

// ── AccountManager ────────────────────────────────────────────────────────────
class AccountManager {
public:
    explicit AccountManager(const std::string& path);
    double getBalance() const;
    void   adjustBalance(double amount, bool isExpense);
    void   setBalance(double balance);
    void   load(); void save() const;
private:
    std::string path_;
    double      balance_ = 0.0;
};

// ── CategoryManager ───────────────────────────────────────────────────────────
class CategoryManager {
public:
    explicit CategoryManager(const std::string& path);
    const std::vector<std::string>& getCategories() const;
    bool exists(const std::string& name) const;
    bool addCategory(const std::string& name);
    bool renameCategory(const std::string& from, const std::string& to);
    bool deleteCategory(const std::string& name);
    void load(); void save() const;
private:
    std::string              path_;
    std::vector<std::string> cats_;
};

// ── SettingsManager ───────────────────────────────────────────────────────────
class SettingsManager {
public:
    explicit SettingsManager(const std::string& path);
    std::string get(const std::string& key, const std::string& def = "") const;
    void        set(const std::string& key, const std::string& value);
    std::string getCurrency() const;
    void        setCurrency(const std::string& symbol);
    void load(); void save() const;
private:
    std::string                        path_;
    std::map<std::string, std::string> data_;
};
