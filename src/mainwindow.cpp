#include "mainwindow.h"
#include "contactdialog.h"
#include "validator.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(Phonebook& book, const QString& storageName)
    : book_(book) {
    setWindowTitle("Телефонный справочник — " + storageName);
    resize(900, 500);

    table_ = new QTableWidget(0, 7);
    table_->setHorizontalHeaderLabels(
        {"Фамилия", "Имя", "Отчество", "Телефоны", "Email",
         "Дата рождения", "Адрес"});
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // сортировка по столбцам — из коробки
    table_->setSortingEnabled(true);

    auto* addButton = new QPushButton("Добавить");
    auto* editButton = new QPushButton("Редактировать");
    auto* removeButton = new QPushButton("Удалить");
    auto* buttonsLayout = new QHBoxLayout;
    buttonsLayout->addWidget(addButton);
    buttonsLayout->addWidget(editButton);
    buttonsLayout->addWidget(removeButton);
    buttonsLayout->addStretch();

    // поиск по фамилии и имени (оба поля необязательные)
    lastNameFilter_ = new QLineEdit;
    lastNameFilter_->setPlaceholderText("фамилия");
    firstNameFilter_ = new QLineEdit;
    firstNameFilter_->setPlaceholderText("имя");
    auto* searchButton = new QPushButton("Найти");
    auto* resetButton = new QPushButton("Сбросить");
    auto* filterLayout = new QHBoxLayout;
    filterLayout->addWidget(new QLabel("Поиск:"));
    filterLayout->addWidget(lastNameFilter_);
    filterLayout->addWidget(firstNameFilter_);
    filterLayout->addWidget(searchButton);
    filterLayout->addWidget(resetButton);
    filterLayout->addStretch();

    auto* central = new QWidget;
    auto* layout = new QVBoxLayout(central);
    layout->addLayout(buttonsLayout);
    layout->addLayout(filterLayout);
    layout->addWidget(table_);
    setCentralWidget(central);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addContact);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editContact);
    connect(removeButton, &QPushButton::clicked, this, &MainWindow::removeContact);
    connect(searchButton, &QPushButton::clicked, this, &MainWindow::applyFilter);
    connect(resetButton, &QPushButton::clicked, this, [this] {
        lastNameFilter_->clear();
        firstNameFilter_->clear();
        refresh();
    });
    connect(table_, &QTableWidget::cellDoubleClicked,
            this, [this](int, int) { editContact(); });

    refresh();
}

void MainWindow::refresh() {
    fillTable(book_.contacts());
}

void MainWindow::fillTable(const std::vector<Contact>& contacts) {
    table_->setSortingEnabled(false);  // на время заполнения, иначе строки уезжают
    table_->setRowCount(0);

    for (const Contact& c : contacts) {
        int row = table_->rowCount();
        table_->insertRow(row);

        QString phones;
        for (const PhoneNumber& p : c.phones()) {
            if (!phones.isEmpty()) phones += "\n";
            phones += QString::fromStdString(phoneTypeToString(p.type)) + ": " +
                      QString::fromStdString(p.number);
        }

        auto* lastNameItem =
            new QTableWidgetItem(QString::fromStdString(c.lastName()));
        // id контакта прячем в первую ячейку строки — по нему находим контакт
        lastNameItem->setData(Qt::UserRole, c.id());

        table_->setItem(row, 0, lastNameItem);
        table_->setItem(row, 1,
            new QTableWidgetItem(QString::fromStdString(c.firstName())));
        table_->setItem(row, 2,
            new QTableWidgetItem(QString::fromStdString(c.middleName())));
        table_->setItem(row, 3, new QTableWidgetItem(phones));
        table_->setItem(row, 4,
            new QTableWidgetItem(QString::fromStdString(c.email())));
        table_->setItem(row, 5,
            new QTableWidgetItem(QString::fromStdString(c.birthDate())));
        table_->setItem(row, 6,
            new QTableWidgetItem(QString::fromStdString(c.address())));
    }
    table_->setSortingEnabled(true);
}

int MainWindow::selectedContactId() const {
    int row = table_->currentRow();
    if (row < 0) return -1;
    QTableWidgetItem* item = table_->item(row, 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

void MainWindow::addContact() {
    ContactDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) return;

    try {
        book_.add(dialog.contact());
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка", e.what());
        return;
    }
    refresh();
}

void MainWindow::editContact() {
    int id = selectedContactId();
    if (id < 0) {
        QMessageBox::information(this, "Редактирование",
                                 "Сначала выберите контакт в таблице.");
        return;
    }

    // ищем контакт по id
    for (std::size_t i = 0; i < book_.size(); ++i) {
        if (book_.contacts()[i].id() != id) continue;

        ContactDialog dialog(this);
        dialog.setContact(book_.contacts()[i]);
        if (dialog.exec() != QDialog::Accepted) return;

        try {
            Contact updated = dialog.contact();
            updated.setId(id);
            book_.at(i) = updated;
            book_.commitChanges();
        } catch (const std::exception& e) {
            QMessageBox::critical(this, "Ошибка", e.what());
            return;
        }
        refresh();
        return;
    }
}

void MainWindow::removeContact() {
    int id = selectedContactId();
    if (id < 0) {
        QMessageBox::information(this, "Удаление",
                                 "Сначала выберите контакт в таблице.");
        return;
    }

    for (std::size_t i = 0; i < book_.size(); ++i) {
        if (book_.contacts()[i].id() != id) continue;
        const Contact& c = book_.contacts()[i];
        auto answer = QMessageBox::question(
            this, "Удаление",
            "Удалить контакт " + QString::fromStdString(c.lastName()) + " " +
                QString::fromStdString(c.firstName()) + "?");
        if (answer != QMessageBox::Yes) return;

        book_.remove(i);
        refresh();
        return;
    }
}

void MainWindow::applyFilter() {
    std::string lastName =
        Validator::trim(lastNameFilter_->text().toStdString());
    std::string firstName =
        Validator::trim(firstNameFilter_->text().toStdString());
    fillTable(book_.find(lastName, firstName));
}
