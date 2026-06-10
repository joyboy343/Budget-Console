#pragma once
#include "date.h"
#include <string>
#include <vector>

struct Transaction {
    int         id        = 0;
    Date        date;
    double      amount    = 0.0;
    bool        isExpense = true;
    std::string category;
    std::vector<std::string> tags;   // e.g. {"lunch","work"}
    std::string note;

    // CSV format: id,date,amount,type,category,tags,note
    // tags = semicolon-separated, note = unbounded last field
    std::string toCSV() const;
    static bool fromCSV(const std::string& line, Transaction& out, std::string& err);

    std::string tagsString() const; // "lunch;work"
};
