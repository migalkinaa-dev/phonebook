#include "contact.h"
#include "validator.h"

#include <stdexcept>

std::string phoneTypeToString(PhoneType type) {
    switch (type) {
        case PhoneType::Home: return "home";
        case PhoneType::Work: return "work";
        case PhoneType::Service: return "service";
    }
    return "unknown";
}

PhoneType phoneTypeFromString(const std::string& str) {
    if (str == "home") return PhoneType::Home;
    if (str == "work") return PhoneType::Work;
    if (str == "service") return PhoneType::Service;
    throw std::invalid_argument("unknown phone type: " + str);
}

Contact::Contact(const std::string& firstName, const std::string& lastName,
                 const std::string& email) {
    // через сеттеры, чтобы сразу прогнать валидацию
    setFirstName(firstName);
    setLastName(lastName);
    setEmail(email);
}

void Contact::setFirstName(const std::string& value) {
    if (!Validator::isValidName(value))
        throw std::invalid_argument("invalid first name");
    firstName_ = Validator::trim(value);
}

void Contact::setLastName(const std::string& value) {
    if (!Validator::isValidName(value))
        throw std::invalid_argument("invalid last name");
    lastName_ = Validator::trim(value);
}

void Contact::setMiddleName(const std::string& value) {
    if (!value.empty() && !Validator::isValidName(value))
        throw std::invalid_argument("invalid middle name");
    middleName_ = Validator::trim(value);
}

void Contact::setAddress(const std::string& value) {
    // к адресу в задании нет требований по формату, просто чистим пробелы
    address_ = Validator::trim(value);
}

void Contact::setBirthDate(const std::string& value) {
    if (!value.empty() && !Validator::isValidBirthDate(value))
        throw std::invalid_argument("invalid birth date");
    birthDate_ = Validator::trim(value);
}

void Contact::setEmail(const std::string& value) {
    if (!Validator::isValidEmail(value))
        throw std::invalid_argument("invalid email");
    // из email выкидываем вообще все пробелы (в т.ч. вокруг @)
    email_ = Validator::removeSpaces(value);
}

void Contact::addPhone(PhoneType type, const std::string& number) {
    if (!Validator::isValidPhone(number))
        throw std::invalid_argument("invalid phone number");
    phones_.push_back({type, Validator::trim(number)});
}

bool Contact::removePhone(std::size_t index) {
    if (index >= phones_.size()) return false;
    phones_.erase(phones_.begin() + index);
    return true;
}
