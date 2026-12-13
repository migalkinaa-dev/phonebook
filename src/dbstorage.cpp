#include "dbstorage.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

#include <stdexcept>

DbStorage::DbStorage(const QString& database, const QString& user,
                     const QString& host, const QString& password, int port) {
    // именованное подключение, чтобы не пересекаться с подключением по умолчанию
    connectionName_ = "phonebook_" + QUuid::createUuid().toString(QUuid::WithoutBraces);

    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL", connectionName_);
    db.setDatabaseName(database);
    if (!user.isEmpty()) db.setUserName(user);
    if (!host.isEmpty()) db.setHostName(host);
    if (!password.isEmpty()) db.setPassword(password);
    db.setPort(port);

    if (!db.open()) {
        std::string error = db.lastError().text().toStdString();
        QSqlDatabase::removeDatabase(connectionName_);
        throw std::runtime_error("не удалось подключиться к PostgreSQL: " + error);
    }
    ensureSchema();
}

DbStorage::~DbStorage() {
    {
        QSqlDatabase db = QSqlDatabase::database(connectionName_, false);
        if (db.isValid()) db.close();
    }
    QSqlDatabase::removeDatabase(connectionName_);
}

void DbStorage::ensureSchema() {
    QSqlDatabase db = QSqlDatabase::database(connectionName_);
    QSqlQuery query(db);

    // не засоряем вывод служебными NOTICE от CREATE TABLE IF NOT EXISTS
    query.exec("SET client_min_messages TO 'warning'");

    // birth_date храним текстом ДД.ММ.ГГГГ — как в файловом хранилище,
    // чтобы обе реализации вели себя одинаково
    bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS contacts ("
        "  id INTEGER PRIMARY KEY,"
        "  last_name TEXT NOT NULL,"
        "  first_name TEXT NOT NULL,"
        "  middle_name TEXT NOT NULL DEFAULT '',"
        "  address TEXT NOT NULL DEFAULT '',"
        "  birth_date TEXT NOT NULL DEFAULT '',"
        "  email TEXT NOT NULL)");
    if (!ok) throw std::runtime_error(query.lastError().text().toStdString());

    ok = query.exec(
        "CREATE TABLE IF NOT EXISTS phone_numbers ("
        "  contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,"
        "  position INTEGER NOT NULL,"
        "  type INTEGER NOT NULL,"
        "  number TEXT NOT NULL,"
        "  PRIMARY KEY (contact_id, position))");
    if (!ok) throw std::runtime_error(query.lastError().text().toStdString());
}

std::vector<Contact> DbStorage::load() {
    QSqlDatabase db = QSqlDatabase::database(connectionName_);
    std::vector<Contact> result;

    QSqlQuery query(db);
    if (!query.exec("SELECT id, last_name, first_name, middle_name, address,"
                    " birth_date, email FROM contacts ORDER BY id")) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }

    while (query.next()) {
        Contact contact(query.value(2).toString().toStdString(),
                        query.value(1).toString().toStdString(),
                        query.value(6).toString().toStdString());
        contact.setId(query.value(0).toInt());
        contact.setMiddleName(query.value(3).toString().toStdString());
        contact.setAddress(query.value(4).toString().toStdString());
        contact.setBirthDate(query.value(5).toString().toStdString());

        QSqlQuery phones(db);
        phones.prepare("SELECT type, number FROM phone_numbers"
                       " WHERE contact_id = ? ORDER BY position");
        phones.addBindValue(contact.id());
        if (!phones.exec()) {
            throw std::runtime_error(phones.lastError().text().toStdString());
        }
        while (phones.next()) {
            contact.addPhone(static_cast<PhoneType>(phones.value(0).toInt()),
                             phones.value(1).toString().toStdString());
        }
        result.push_back(contact);
    }
    return result;
}

void DbStorage::save(const std::vector<Contact>& contacts) {
    QSqlDatabase db = QSqlDatabase::database(connectionName_);
    if (!db.transaction()) {
        throw std::runtime_error(db.lastError().text().toStdString());
    }

    // как и в файловом хранилище: перезаписываем всё состояние целиком,
    // телефоны удалятся сами по ON DELETE CASCADE
    QSqlQuery query(db);
    if (!query.exec("DELETE FROM contacts")) {
        std::string error = query.lastError().text().toStdString();
        db.rollback();
        throw std::runtime_error(error);
    }

    for (const Contact& c : contacts) {
        query.prepare("INSERT INTO contacts"
                      " (id, last_name, first_name, middle_name, address,"
                      "  birth_date, email) VALUES (?, ?, ?, ?, ?, ?, ?)");
        query.addBindValue(c.id());
        query.addBindValue(QString::fromStdString(c.lastName()));
        query.addBindValue(QString::fromStdString(c.firstName()));
        query.addBindValue(QString::fromStdString(c.middleName()));
        query.addBindValue(QString::fromStdString(c.address()));
        query.addBindValue(QString::fromStdString(c.birthDate()));
        query.addBindValue(QString::fromStdString(c.email()));
        if (!query.exec()) {
            std::string error = query.lastError().text().toStdString();
            db.rollback();
            throw std::runtime_error(error);
        }

        int position = 0;
        for (const PhoneNumber& p : c.phones()) {
            query.prepare("INSERT INTO phone_numbers"
                          " (contact_id, position, type, number)"
                          " VALUES (?, ?, ?, ?)");
            query.addBindValue(c.id());
            query.addBindValue(position++);
            query.addBindValue(static_cast<int>(p.type));
            query.addBindValue(QString::fromStdString(p.number));
            if (!query.exec()) {
                std::string error = query.lastError().text().toStdString();
                db.rollback();
                throw std::runtime_error(error);
            }
        }
    }

    if (!db.commit()) {
        throw std::runtime_error(db.lastError().text().toStdString());
    }
}
