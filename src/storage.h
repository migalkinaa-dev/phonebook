#pragma once

#include "contact.h"

#include <string>
#include <vector>

// Интерфейс хранилища. Вся программа работает только через него,
// поэтому в задаче 2 можно будет подставить DbStorage (PostgreSQL)
// вместо FileStorage, не меняя остальной код.
class IStorage {
public:
    virtual ~IStorage() = default;
    virtual std::vector<Contact> load() = 0;
    virtual void save(const std::vector<Contact>& contacts) = 0;
};

// Хранение в текстовом файле.
// Формат: один контакт на строку, поля через ';'
// (в самих полях ';' быть не может — валидатор не пропустит).
// Телефоны внутри строки через запятую: тип:номер
class FileStorage : public IStorage {
public:
    explicit FileStorage(const std::string& filename);

    std::vector<Contact> load() override;
    void save(const std::vector<Contact>& contacts) override;

private:
    std::string filename_;

    static std::string contactToLine(const Contact& contact);
    static Contact lineToContact(const std::string& line);
};
