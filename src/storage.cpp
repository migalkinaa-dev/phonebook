#include "storage.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

FileStorage::FileStorage(const std::string& filename) : filename_(filename) {}

std::vector<Contact> FileStorage::load() {
    std::vector<Contact> result;
    std::ifstream in(filename_);
    if (!in.is_open()) {
        // файла ещё нет — значит, справочник пустой, это не ошибка
        return result;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(in, line)) {
        ++lineNumber;
        if (line.empty()) continue;
        try {
            result.push_back(lineToContact(line));
        } catch (const std::exception& e) {
            // битую строку пропускаем, но сообщаем — данные жалко
            std::cerr << "warning: skipped line " << lineNumber
                      << " (" << e.what() << ")" << std::endl;
        }
    }
    return result;
}

void FileStorage::save(const std::vector<Contact>& contacts) {
    std::ofstream out(filename_, std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("cannot open file for writing: " + filename_);
    }
    for (const Contact& c : contacts) {
        out << contactToLine(c) << "\n";
    }
}

std::string FileStorage::contactToLine(const Contact& c) {
    std::ostringstream oss;
    oss << c.lastName() << ";" << c.firstName() << ";" << c.middleName() << ";"
        << c.address() << ";" << c.birthDate() << ";" << c.email() << ";";

    bool first = true;
    for (const PhoneNumber& p : c.phones()) {
        if (!first) oss << ",";
        oss << phoneTypeToString(p.type) << ":" << p.number;
        first = false;
    }
    return oss.str();
}

Contact FileStorage::lineToContact(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ';')) {
        fields.push_back(field);
    }
    if (fields.size() != 7) {
        throw std::runtime_error("expected 7 fields, got " +
                                 std::to_string(fields.size()));
    }

    Contact contact(fields[1], fields[0], fields[5]);  // имя, фамилия, email
    contact.setMiddleName(fields[2]);
    contact.setAddress(fields[3]);
    contact.setBirthDate(fields[4]);

    if (!fields[6].empty()) {
        std::stringstream phonesStream(fields[6]);
        std::string phoneField;
        while (std::getline(phonesStream, phoneField, ',')) {
            std::size_t colon = phoneField.find(':');
            if (colon == std::string::npos) {
                throw std::runtime_error("bad phone field: " + phoneField);
            }
            contact.addPhone(phoneTypeFromString(phoneField.substr(0, colon)),
                             phoneField.substr(colon + 1));
        }
    }
    return contact;
}
