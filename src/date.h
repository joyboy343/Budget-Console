#pragma once
#include <string>

struct Date {
    int year = 0, month = 0, day = 0;

    // Parse "YYYY-MM-DD" → true on success
    static bool parse(const std::string& s, Date& out);
    bool isValid() const;
    std::string toString() const;       // "YYYY-MM-DD"
    std::string toYearMonth() const;    // "YYYY-MM"

    bool operator<(const Date& o) const;
    bool operator==(const Date& o) const;
    bool operator<=(const Date& o) const;
    bool operator>(const Date& o) const;
};

Date todayDate(); // returns today from the system clock
