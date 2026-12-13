#pragma once

#include "contact.h"

#include <QDialog>

class QLineEdit;
class QTableWidget;

// Диалог добавления/редактирования контакта.
// Проверяет поля через Validator и не даёт закрыться по ОК,
// пока данные некорректные.
class ContactDialog : public QDialog {
    Q_OBJECT
public:
    // для редактирования передаём существующий контакт,
    // для добавления — создаём на заглушке и потом читаем форму
    explicit ContactDialog(QWidget* parent = nullptr);

    void setContact(const Contact& contact);
    Contact contact() const;

private slots:
    void onAccept();
    void addPhoneRow();
    void removePhoneRow();

private:
    QLineEdit* lastNameEdit_;
    QLineEdit* firstNameEdit_;
    QLineEdit* middleNameEdit_;
    QLineEdit* addressEdit_;
    QLineEdit* birthDateEdit_;
    QLineEdit* emailEdit_;
    QTableWidget* phonesTable_;
};
