#include "date.h"
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

bool Date::parse(const std::string& s, Date& out) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    try {
        Date d;
        d.year  = std::stoi(s.substr(0, 4));
        d.month = std::stoi(s.substr(5, 2));
        d.day   = std::stoi(s.substr(8, 2));
        if (!d.isValid()) return false;
        out = d;
        return true;
    } catch (...) {
        return false;
    }
}

bool Date::isValid() const {
    if (year < 1 || month < 1 || month > 12 || day < 1) return false;
    const int dim[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = dim[month];
    if (month == 2) {
        bool leap = (year % 4 == 0) && (year % 100 != 0 || year % 400 == 0);
        if (leap) maxDay = 29;
    }
    return day <= maxDay;
}

std::string Date::toString() const {
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(4) << year << '-'
        << std::setw(2) << month << '-'
        << std::setw(2) << day;
    return oss.str();
}

std::string Date::toYearMonth() const {
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(4) << year << '-'
        << std::setw(2) << month;
    return oss.str();
}

bool Date::operator<(const Date& o) const {
    if (year  != o.year)  return year  < o.year;
    if (month != o.month) return month < o.month;
    return day < o.day;
}
bool Date::operator==(const Date& o) const {
    return year == o.year && month == o.month && day == o.day;
}
bool Date::operator<=(const Date& o) const { return !(o < *this); }
bool Date::operator>(const Date& o)  const { return o < *this; }

Date todayDate() {
    std::time_t t = std::time(nullptr);
    std::tm* tm = std::localtime(&t);
    return {tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday};
}
