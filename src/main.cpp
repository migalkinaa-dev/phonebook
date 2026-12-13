#include "contact.h"
#include "phonebook.h"
#include "storage.h"
#include "validator.h"

#include <clocale>
#include <functional>
#include <iostream>
#include <string>

// ввод строки с повтором, пока валидатор не пропустит
// allowEmpty — для необязательных полей
std::string readValidated(const std::string& prompt,
                          const std::function<bool(const std::string&)>& check,
                          bool allowEmpty = false) {
    while (true) {
        std::cout << prompt;
        std::string value;
        if (!std::getline(std::cin, value)) std::exit(0);  // конец ввода (Ctrl+D)
        value = Validator::trim(value);

        if (value.empty() && allowEmpty) return value;
        if (!value.empty() && check(value)) return value;

        std::cout << "  некорректное значение, попробуйте ещё раз\n";
    }
}

void printContact(std::size_t index, const Contact& c) {
    std::cout << "[" << index << "] " << c.lastName() << " " << c.firstName();
    if (!c.middleName().empty()) std::cout << " " << c.middleName();
    std::cout << "\n";
    if (!c.address().empty()) std::cout << "    адрес: " << c.address() << "\n";
    if (!c.birthDate().empty())
        std::cout << "    дата рождения: " << c.birthDate() << "\n";
    std::cout << "    email: " << c.email() << "\n";
    for (const PhoneNumber& p : c.phones()) {
        std::cout << "    " << phoneTypeToString(p.type) << ": " << p.number << "\n";
    }
}

void listContacts(const Phonebook& book) {
    if (book.size() == 0) {
        std::cout << "справочник пуст\n";
        return;
    }
    for (std::size_t i = 0; i < book.size(); ++i) {
        printContact(i, book.contacts()[i]);
    }
}

void addContact(Phonebook& book) {
    std::string lastName = readValidated("фамилия: ", Validator::isValidName);
    std::string firstName = readValidated("имя: ", Validator::isValidName);
    std::string email = readValidated("email: ", Validator::isValidEmail);

    Contact contact(firstName, lastName, email);
    contact.setMiddleName(
        readValidated("отчество (пусто — пропустить): ", Validator::isValidName, true));
    contact.setAddress(readValidated(
        "адрес (пусто — пропустить): ", [](const std::string&) { return true; }, true));
    contact.setBirthDate(readValidated(
        "дата рождения ДД.ММ.ГГГГ (пусто — пропустить): ",
        Validator::isValidBirthDate, true));

    std::cout << "телефоны (минимум один; типы: 1 — домашний, 2 — рабочий, 3 — служебный)\n";
    while (true) {
        std::cout << "  тип (пусто — закончить): ";
        std::string typeStr;
        if (!std::getline(std::cin, typeStr)) std::exit(0);
        typeStr = Validator::trim(typeStr);

        if (typeStr.empty()) {
            if (contact.phones().empty()) {
                std::cout << "  нужен хотя бы один номер\n";
                continue;
            }
            break;
        }
        if (typeStr != "1" && typeStr != "2" && typeStr != "3") {
            std::cout << "  тип должен быть 1, 2 или 3\n";
            continue;
        }
        PhoneType type = typeStr == "1"   ? PhoneType::Home
                         : typeStr == "2" ? PhoneType::Work
                                          : PhoneType::Service;
        std::string number = readValidated("  номер: ", Validator::isValidPhone);
        contact.addPhone(type, number);
    }

    book.add(contact);
    std::cout << "контакт добавлен\n";
}

void editContact(Phonebook& book) {
    listContacts(book);
    if (book.size() == 0) return;

    std::cout << "номер контакта для редактирования: ";
    std::size_t index;
    std::cin >> index;
    std::cin.ignore();
    if (index >= book.size()) {
        std::cout << "нет такого контакта\n";
        return;
    }

    Contact& c = book.at(index);
    std::cout << "что меняем: 1 — фамилия, 2 — имя, 3 — отчество, 4 — адрес,\n"
                 "            5 — дата рождения, 6 — email, 7 — переввести телефоны: ";
    int field;
    std::cin >> field;
    std::cin.ignore();

    switch (field) {
        case 1: c.setLastName(readValidated("фамилия: ", Validator::isValidName)); break;
        case 2: c.setFirstName(readValidated("имя: ", Validator::isValidName)); break;
        case 3: c.setMiddleName(
                readValidated("отчество: ", Validator::isValidName, true)); break;
        case 4: c.setAddress(readValidated(
                "адрес: ", [](const std::string&) { return true; }, true)); break;
        case 5: c.setBirthDate(
                readValidated("дата рождения: ", Validator::isValidBirthDate, true)); break;
        case 6: c.setEmail(readValidated("email: ", Validator::isValidEmail)); break;
        case 7: {
            c.clearPhones();
            while (true) {
                std::string number = readValidated("  номер: ", Validator::isValidPhone);
                std::cout << "  тип (1 — домашний, 2 — рабочий, 3 — служебный): ";
                int t;
                std::cin >> t;
                std::cin.ignore();
                PhoneType type = t == 1   ? PhoneType::Home
                                 : t == 2 ? PhoneType::Work
                                          : PhoneType::Service;
                c.addPhone(type, number);
                std::cout << "  ещё один? (1 — да, иначе — нет): ";
                int more;
                std::cin >> more;
                std::cin.ignore();
                if (more != 1) break;
            }
            break;
        }
        default:
            std::cout << "нет такого поля\n";
            return;
    }
    book.commitChanges();
    std::cout << "контакт обновлён\n";
}

void removeContact(Phonebook& book) {
    listContacts(book);
    if (book.size() == 0) return;

    std::cout << "номер контакта для удаления: ";
    std::size_t index;
    std::cin >> index;
    std::cin.ignore();
    if (book.remove(index)) {
        std::cout << "контакт удалён\n";
    } else {
        std::cout << "нет такого контакта\n";
    }
}

void searchContacts(const Phonebook& book) {
    std::cout << "фамилия (пусто — любая): ";
    std::string lastName;
    std::getline(std::cin, lastName);
    std::cout << "имя (пусто — любое): ";
    std::string firstName;
    std::getline(std::cin, firstName);

    auto found = book.find(Validator::trim(lastName), Validator::trim(firstName));
    if (found.empty()) {
        std::cout << "ничего не найдено\n";
        return;
    }
    for (std::size_t i = 0; i < found.size(); ++i) {
        printContact(i, found[i]);
    }
}

void sortContacts(Phonebook& book) {
    std::cout << "по чему сортируем: 1 — фамилия, 2 — имя, 3 — email, 4 — дата рождения: ";
    int field;
    std::cin >> field;
    std::cin.ignore();

    std::string fieldName = field == 1   ? "lastname"
                            : field == 2 ? "firstname"
                            : field == 3 ? "email"
                                         : "birthdate";
    book.sortBy(fieldName);
    std::cout << "отсортировано\n";
}

int main() {
    // нужно для корректной работы с кириллицей (приведение к нижнему
    // регистру при поиске идёт через wide-строки)
    std::setlocale(LC_ALL, "");

    FileStorage storage("phonebook.txt");
    Phonebook book(storage);

    while (true) {
        std::cout << "\n1 — показать всех\n"
                     "2 — добавить\n"
                     "3 — редактировать\n"
                     "4 — удалить\n"
                     "5 — поиск\n"
                     "6 — сортировка\n"
                     "0 — выход\n"
                     "> ";
        int choice;
        if (!(std::cin >> choice)) break;  // конец ввода
        std::cin.ignore();

        if (choice == 0) break;
        switch (choice) {
            case 1: listContacts(book); break;
            case 2: addContact(book); break;
            case 3: editContact(book); break;
            case 4: removeContact(book); break;
            case 5: searchContacts(book); break;
            case 6: sortContacts(book); break;
            default: std::cout << "нет такого пункта\n"; break;
        }
    }
    return 0;
}
