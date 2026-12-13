cmake_minimum_required(VERSION 3.16)
project(phonebook CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# консольная версия (задача 1) — без Qt
add_executable(phonebook
    src/main.cpp
    src/contact.cpp
    src/validator.cpp
    src/storage.cpp
    src/phonebook.cpp
)

# графическая версия (задача 2)
find_package(Qt5 REQUIRED COMPONENTS Widgets Sql)

add_executable(phonebook_gui
    src/gui_main.cpp
    src/mainwindow.cpp
    src/contactdialog.cpp
    src/contact.cpp
    src/validator.cpp
    src/storage.cpp
    src/dbstorage.cpp
    src/phonebook.cpp
)
target_link_libraries(phonebook_gui PRIVATE Qt5::Widgets Qt5::Sql)
