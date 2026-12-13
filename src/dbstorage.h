#pragma once

#include "storage.h"

#include <QString>

// Хранение контактов в PostgreSQL через Qt SQL.
// Схема — две таблицы: contacts и phone_numbers
// (телефоны ссылаются на контакт, ON DELETE CASCADE).
class DbStorage : public IStorage {
public:
    // host пустой = локальное подключение через unix-сокет,
    // тогда пароль не нужен (peer auth)
    DbStorage(const QString& database, const QString& user,
              const QString& host = QString(),
              const QString& password = QString(), int port = 5432);
    ~DbStorage() override;

    std::vector<Contact> load() override;
    void save(const std::vector<Contact>& contacts) override;

private:
    QString connectionName_;

    void ensureSchema();
};
