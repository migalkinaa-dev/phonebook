cmake_minimum_required(VERSION 3.16)
project(phonebook CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(phonebook
    src/main.cpp
    src/contact.cpp
    src/validator.cpp
    src/storage.cpp
    src/phonebook.cpp
)
