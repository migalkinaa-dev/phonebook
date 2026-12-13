#include "contactdialog.h"
#include "validator.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ContactDialog::ContactDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Контакт");
    setMinimumWidth(420);

    auto* formLayout = new QFormLayout;
    lastNameEdit_ = new QLineEdit;
    firstNameEdit_ = new QLineEdit;
    middleNameEdit_ = new QLineEdit;
    addressEdit_ = new QLineEdit;
    birthDateEdit_ = new QLineEdit;
    emailEdit_ = new QLineEdit;
    birthDateEdit_->setPlaceholderText("ДД.ММ.ГГГГ");

    formLayout->addRow("Фамилия *:", lastNameEdit_);
    formLayout->addRow("Имя *:", firstNameEdit_);
    formLayout->addRow("Отчество:", middleNameEdit_);
    formLayout->addRow("Адрес:", addressEdit_);
    formLayout->addRow("Дата рождения:", birthDateEdit_);
    formLayout->addRow("Email *:", emailEdit_);

    // телефоны: таблица «тип — номер» + кнопки добавить/убрать строку
    phonesTable_ = new QTableWidget(0, 2);
    phonesTable_->setHorizontalHeaderLabels({"Тип", "Номер"});
    phonesTable_->horizontalHeader()->setStretchLastSection(true);
    phonesTable_->setMaximumHeight(140);

    auto* addPhoneButton = new QPushButton("Добавить номер");
    auto* removePhoneButton = new QPushButton("Убрать номер");
    auto* phoneButtonsLayout = new QHBoxLayout;
    phoneButtonsLayout->addWidget(addPhoneButton);
    phoneButtonsLayout->addWidget(removePhoneButton);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok |
                                         QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("ОК");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(formLayout);
    layout->addWidget(new QLabel("Телефоны (минимум один):"));
    layout->addWidget(phonesTable_);
    layout->addLayout(phoneButtonsLayout);
    layout->addWidget(buttons);

    connect(addPhoneButton, &QPushButton::clicked, this, &ContactDialog::addPhoneRow);
    connect(removePhoneButton, &QPushButton::clicked, this, &ContactDialog::removePhoneRow);
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    addPhoneRow();  // сразу одна пустая строка под номер
}

void ContactDialog::setContact(const Contact& contact) {
    lastNameEdit_->setText(QString::fromStdString(contact.lastName()));
    firstNameEdit_->setText(QString::fromStdString(contact.firstName()));
    middleNameEdit_->setText(QString::fromStdString(contact.middleName()));
    addressEdit_->setText(QString::fromStdString(contact.address()));
    birthDateEdit_->setText(QString::fromStdString(contact.birthDate()));
    emailEdit_->setText(QString::fromStdString(contact.email()));

    phonesTable_->setRowCount(0);
    for (const PhoneNumber& phone : contact.phones()) {
        addPhoneRow();
        int row = phonesTable_->rowCount() - 1;
        auto* typeBox = qobject_cast<QComboBox*>(phonesTable_->cellWidget(row, 0));
        typeBox->setCurrentIndex(static_cast<int>(phone.type));
        phonesTable_->setItem(row, 1,
            new QTableWidgetItem(QString::fromStdString(phone.number)));
    }
}

Contact ContactDialog::contact() const {
    Contact result(firstNameEdit_->text().toStdString(),
                   lastNameEdit_->text().toStdString(),
                   emailEdit_->text().toStdString());
    result.setMiddleName(middleNameEdit_->text().toStdString());
    result.setAddress(addressEdit_->text().toStdString());
    result.setBirthDate(birthDateEdit_->text().toStdString());

    for (int row = 0; row < phonesTable_->rowCount(); ++row) {
        QTableWidgetItem* numberItem = phonesTable_->item(row, 1);
        if (!numberItem || numberItem->text().trimmed().isEmpty()) continue;
        auto* typeBox = qobject_cast<QComboBox*>(phonesTable_->cellWidget(row, 0));
        result.addPhone(static_cast<PhoneType>(typeBox->currentIndex()),
                        numberItem->text().toStdString());
    }
    return result;
}

void ContactDialog::addPhoneRow() {
    int row = phonesTable_->rowCount();
    phonesTable_->insertRow(row);

    auto* typeBox = new QComboBox;
    typeBox->addItems({"домашний", "рабочий", "служебный"});
    phonesTable_->setCellWidget(row, 0, typeBox);
    phonesTable_->setItem(row, 1, new QTableWidgetItem);
}

void ContactDialog::removePhoneRow() {
    int row = phonesTable_->currentRow();
    if (row >= 0) phonesTable_->removeRow(row);
}

void ContactDialog::onAccept() {
    // собираем контакт — если что-то не так, сеттеры бросят исключение,
    // а мы покажем, какое именно поле не прошло
    try {
        if (!Validator::isValidName(lastNameEdit_->text().toStdString()))
            throw std::invalid_argument("Фамилия: только буквы, цифры, дефис и пробел; начало — с буквы.");
        if (!Validator::isValidName(firstNameEdit_->text().toStdString()))
            throw std::invalid_argument("Имя: только буквы, цифры, дефис и пробел; начало — с буквы.");
        if (!middleNameEdit_->text().isEmpty() &&
            !Validator::isValidName(middleNameEdit_->text().toStdString()))
            throw std::invalid_argument("Отчество: только буквы, цифры, дефис и пробел; начало — с буквы.");
        if (!Validator::isValidEmail(emailEdit_->text().toStdString()))
            throw std::invalid_argument("Email: латинские буквы и цифры, символ @ и домен.");
        if (!birthDateEdit_->text().isEmpty() &&
            !Validator::isValidBirthDate(birthDateEdit_->text().toStdString()))
            throw std::invalid_argument("Дата рождения: формат ДД.ММ.ГГГГ, дата должна быть в прошлом.");

        // телефоны: хотя бы один, каждый — в одном из форматов задания
        int phonesCount = 0;
        for (int row = 0; row < phonesTable_->rowCount(); ++row) {
            QTableWidgetItem* numberItem = phonesTable_->item(row, 1);
            if (!numberItem || numberItem->text().trimmed().isEmpty()) continue;
            ++phonesCount;
            if (!Validator::isValidPhone(numberItem->text().toStdString()))
                throw std::invalid_argument(
                    "Телефон: +78121234567, 88121234567 или вариант со скобками/дефисами из задания.");
        }
        if (phonesCount == 0)
            throw std::invalid_argument("Нужен хотя бы один телефон.");
    } catch (const std::invalid_argument& e) {
        QMessageBox::warning(this, "Проверьте данные", e.what());
        return;
    }
    accept();
}
