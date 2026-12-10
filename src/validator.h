#pragma once

#include <string>

// Все проверки вводимых данных — в одном месте.
// Используется и при вводе из меню, и внутри Contact.
class Validator {
public:
    // фамилия/имя/отчество: буквы, цифры, дефис и пробел;
    // начинается только с буквы, не заканчивается дефисом
    static bool isValidName(const std::string& value);

    // +78121234567, 88121234567, +7(812)1234567, 8(812)1234567,
    // +7(812)123-45-67, 8(812)123-45-67
    static bool isValidPhone(const std::string& value);

    // латиница и цифры + @ + домен (в домене допускаются точки)
    static bool isValidEmail(const std::string& value);

    // ДД.ММ.ГГГГ, настоящая дата (високосные годы учитываются),
    // строго раньше текущей
    static bool isValidBirthDate(const std::string& value);

    // убрать пробелы по краям
    static std::string trim(const std::string& value);

    // убрать вообще все пробелы (для email)
    static std::string removeSpaces(const std::string& value);

private:
    static bool isLeapYear(int year);
    static int daysInMonth(int month, int year);
};
