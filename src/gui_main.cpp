#include "dbstorage.h"
#include "mainwindow.h"
#include "phonebook.h"
#include "storage.h"

#include <QApplication>
#include <QFileInfo>
#include <QMessageBox>
#include <QSettings>

#include <memory>
#include <stdexcept>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // хранилище выбирается конфигурационным файлом:
    // storage/type = file | postgres
    try {
        QString configPath = argc > 1 ? QString::fromLocal8Bit(argv[1])
                                      : "config.ini";
        if (!QFileInfo::exists(configPath))
            throw std::runtime_error(
                "не найден config.ini — запускайте из папки проекта"
                " или передайте путь к конфигу аргументом");

        QSettings settings(configPath, QSettings::IniFormat);
        QString type = settings.value("storage/type", "file").toString();

        std::unique_ptr<IStorage> storage;
        QString storageName;
        if (type == "postgres") {
            storage = std::make_unique<DbStorage>(
                settings.value("postgres/database", "phonebook").toString(),
                settings.value("postgres/user", qEnvironmentVariable("USER"))
                    .toString(),
                settings.value("postgres/host", "").toString(),
                qEnvironmentVariable("PHONEBOOK_DB_PASSWORD"),
                settings.value("postgres/port", 5432).toInt());
            storageName = "PostgreSQL";
        } else if (type == "file") {
            QString path = settings.value("storage/file", "phonebook.txt").toString();
            storage = std::make_unique<FileStorage>(path.toStdString());
            storageName = "файл " + path;
        } else {
            throw std::runtime_error(
                "storage/type в config.ini должен быть file или postgres");
        }

        Phonebook book(*storage);
        MainWindow window(book, storageName);
        window.show();
        return app.exec();
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Ошибка запуска", e.what());
        return 1;
    }
}
