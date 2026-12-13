#pragma once

#include "phonebook.h"

#include <QMainWindow>

class QLineEdit;
class QTableWidget;

// Главное окно справочника: таблица контактов, кнопки
// добавить/редактировать/удалить и фильтры поиска по фамилии и имени.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    // storageName — просто подпись в заголовке, где лежат данные
    MainWindow(Phonebook& book, const QString& storageName);

private slots:
    void refresh();
    void addContact();
    void editContact();
    void removeContact();
    void applyFilter();

private:
    Phonebook& book_;
    QTableWidget* table_;
    QLineEdit* lastNameFilter_;
    QLineEdit* firstNameFilter_;

    void fillTable(const std::vector<Contact>& contacts);
    // id выбранного в таблице контакта или -1
    int selectedContactId() const;
};
