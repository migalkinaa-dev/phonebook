#include "validator.h"

#include <codecvt>
#include <locale>
#include <regex>
#include <ctime>

bool Validator::isValidName(const std::string& value) {
    std::string v = trim(value);
    // первая — буква, дальше буквы/цифры/дефис/пробел, последняя — буква или цифра.
    // для кириллицы обычный std::regex работает побайтово и ломается,
    // поэтому переводим строку в wstring и используем wregex
    std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    std::wstring w = conv.from_bytes(v);
    static const std::wregex re(
        LR"(^[A-Za-zА-Яа-яЁё]([A-Za-zА-Яа-яЁё0-9 -]*[A-Za-zА-Яа-яЁё0-9])?$)");
    return std::regex_match(w, re);
}

bool Validator::isValidPhone(const std::string& value) {
    std::string v = trim(value);
    // +7 или 8, потом код (в скобках или без), потом 7 цифр с возможными дефисами
    static const std::regex re(R"(^(\+7|8)(\(\d{3}\)|\d{3})\d{3}-?\d{2}-?\d{2}$)");
    return std::regex_match(v, re);
}

bool Validator::isValidEmail(const std::string& value) {
    std::string v = removeSpaces(value);
    static const std::regex re(R"(^[A-Za-z0-9]+@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*$)");
    return std::regex_match(v, re);
}

bool Validator::isValidBirthDate(const std::string& value) {
    std::string v = trim(value);
    // формат проверяем регуляркой, а корректность самой даты — кодом ниже
    static const std::regex re(R"(^(\d{2})\.(\d{2})\.(\d{4})$)");
    std::smatch m;
    if (!std::regex_match(v, m, re)) return false;

    int day = std::stoi(m[1].str());
    int month = std::stoi(m[2].str());
    int year = std::stoi(m[3].str());

    if (month < 1 || month > 12) return false;
    if (day < 1 || day > daysInMonth(month, year)) return false;

    // дата должна быть меньше текущей
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    int curYear = now->tm_year + 1900;
    int curMonth = now->tm_mon + 1;
    int curDay = now->tm_mday;

    if (year != curYear) return year < curYear;
    if (month != curMonth) return month < curMonth;
    return day < curDay;
}

std::string Validator::trim(const std::string& value) {
    const char* ws = " \t\r\n";
    std::size_t begin = value.find_first_not_of(ws);
    if (begin == std::string::npos) return "";
    std::size_t end = value.find_last_not_of(ws);
    return value.substr(begin, end - begin + 1);
}

std::string Validator::removeSpaces(const std::string& value) {
    std::string result;
    for (char c : value) {
        if (c != ' ' && c != '\t') result += c;
    }
    return result;
}

bool Validator::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Validator::daysInMonth(int month, int year) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) return 29;
    return days[month - 1];
}
