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
    oss << c.id() << ";" << c.lastName() << ";" << c.firstName() << ";"
        << c.middleName() << ";" << c.address() << ";" << c.birthDate() << ";"
        << c.email() << ";";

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
    if (fields.size() != 8) {
        throw std::runtime_error("expected 8 fields, got " +
                                 std::to_string(fields.size()));
    }

    Contact contact(fields[2], fields[1], fields[6]);  // имя, фамилия, email
    contact.setId(std::stoi(fields[0]));
    contact.setMiddleName(fields[3]);
    contact.setAddress(fields[4]);
    contact.setBirthDate(fields[5]);

    if (!fields[7].empty()) {
        std::stringstream phonesStream(fields[7]);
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
