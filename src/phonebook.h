#pragma once

#include "contact.h"
#include "storage.h"

#include <string>
#include <vector>

// Сам справочник: держит контакты в памяти и синхронизирует их
// с хранилищем (файл, а в задаче 2 — БД) после каждого изменения.
class Phonebook {
public:
    // хранилище передаём снаружи — так легко подменить реализацию
    explicit Phonebook(IStorage& storage);

    void add(const Contact& contact);
    bool remove(std::size_t index);

    // доступ для редактирования; после правок надо вызвать commitChanges()
    Contact& at(std::size_t index) { return contacts_.at(index); }
    void commitChanges() { persist(); }

    const std::vector<Contact>& contacts() const { return contacts_; }
    std::size_t size() const { return contacts_.size(); }

    // поиск по подстроке; пустая строка = поле не участвует в поиске
    std::vector<Contact> find(const std::string& lastName,
                              const std::string& firstName) const;

    // field: "lastname", "firstname", "email", "birthdate"
    void sortBy(const std::string& field);

private:
    IStorage& storage_;
    std::vector<Contact> contacts_;
    int nextId_ = 1;

    void persist();
};
