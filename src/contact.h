#pragma once

#include <string>
#include <vector>

// Тип телефонного номера. enum class, чтобы не перепутать со строкой
enum class PhoneType { Home, Work, Service };

std::string phoneTypeToString(PhoneType type);
PhoneType phoneTypeFromString(const std::string& str);

struct PhoneNumber {
    PhoneType type;
    std::string number;
};

// Контакт телефонного справочника.
// Обязательные поля (имя, фамилия, email) передаются в конструктор,
// остальное можно дописывать сеттерами. Сеттеры проверяют значения
// через Validator и бросают std::invalid_argument, если данные плохие.
class Contact {
public:
    Contact(const std::string& firstName, const std::string& lastName,
            const std::string& email);

    // уникальный номер контакта, выдаёт справочник при добавлении
    int id() const { return id_; }
    void setId(int id) { id_ = id; }

    const std::string& firstName() const { return firstName_; }
    const std::string& lastName() const { return lastName_; }
    const std::string& middleName() const { return middleName_; }
    const std::string& address() const { return address_; }
    const std::string& birthDate() const { return birthDate_; }
    const std::string& email() const { return email_; }
    const std::vector<PhoneNumber>& phones() const { return phones_; }

    void setFirstName(const std::string& value);
    void setLastName(const std::string& value);
    void setMiddleName(const std::string& value);
    void setAddress(const std::string& value);
    void setBirthDate(const std::string& value);
    void setEmail(const std::string& value);

    void addPhone(PhoneType type, const std::string& number);
    bool removePhone(std::size_t index);
    void clearPhones() { phones_.clear(); }

private:
    int id_ = 0;
    std::string firstName_;
    std::string lastName_;
    std::string middleName_;
    std::string address_;
    std::string birthDate_;  // храним строкой в формате ДД.ММ.ГГГГ
    std::string email_;
    std::vector<PhoneNumber> phones_;
};
