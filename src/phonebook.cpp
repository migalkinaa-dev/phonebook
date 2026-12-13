#include "phonebook.h"

#include <algorithm>
#include <codecvt>
#include <locale>
#include <stdexcept>

// приводим к нижнему регистру через wstring — для кириллицы обычный
// tolower не работает (символы многобайтовые)
static std::wstring toLower(const std::string& s) {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    std::wstring w = conv.from_bytes(s);
    for (wchar_t& c : w) c = std::towlower(c);
    return w;
}

Phonebook::Phonebook(IStorage& storage) : storage_(storage) {
    contacts_ = storage_.load();
    // следующий свободный id — после максимального из загруженных
    for (const Contact& c : contacts_) {
        if (c.id() >= nextId_) nextId_ = c.id() + 1;
    }
}

void Phonebook::add(const Contact& contact) {
    Contact copy = contact;
    copy.setId(nextId_++);
    contacts_.push_back(copy);
    persist();
}

bool Phonebook::remove(std::size_t index) {
    if (index >= contacts_.size()) return false;
    contacts_.erase(contacts_.begin() + index);
    persist();
    return true;
}

std::vector<Contact> Phonebook::find(const std::string& lastName,
                                     const std::string& firstName) const {
    std::wstring lastW = toLower(lastName);
    std::wstring firstW = toLower(firstName);

    std::vector<Contact> result;
    for (const Contact& c : contacts_) {
        bool matchesLast = lastW.empty() ||
            toLower(c.lastName()).find(lastW) != std::wstring::npos;
        bool matchesFirst = firstW.empty() ||
            toLower(c.firstName()).find(firstW) != std::wstring::npos;
        if (matchesLast && matchesFirst) {
            result.push_back(c);
        }
    }
    return result;
}

void Phonebook::sortBy(const std::string& field) {
    if (field == "lastname") {
        std::sort(contacts_.begin(), contacts_.end(),
                  [](const Contact& a, const Contact& b) {
                      return a.lastName() < b.lastName();
                  });
    } else if (field == "firstname") {
        std::sort(contacts_.begin(), contacts_.end(),
                  [](const Contact& a, const Contact& b) {
                      return a.firstName() < b.firstName();
                  });
    } else if (field == "email") {
        std::sort(contacts_.begin(), contacts_.end(),
                  [](const Contact& a, const Contact& b) {
                      return a.email() < b.email();
                  });
    } else if (field == "birthdate") {
        // строки ДД.ММ.ГГГГ напрямую не сравнишь, сравниваем по частям
        std::sort(contacts_.begin(), contacts_.end(),
                  [](const Contact& a, const Contact& b) {
                      // ГГГГММДД — так строки сравниваются правильно
                      auto key = [](const std::string& d) {
                          return d.size() == 10 ? d.substr(6) + d.substr(3, 2) + d.substr(0, 2) : d;
                      };
                      return key(a.birthDate()) < key(b.birthDate());
                  });
    } else {
        throw std::invalid_argument("unknown sort field: " + field);
    }
    persist();
}

void Phonebook::persist() {
    storage_.save(contacts_);
}
