cmake_minimum_required(VERSION 3.16)
project(PhoneBookQT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 5.14
find_package(Qt5 5.14 REQUIRED COMPONENTS Widgets Sql)

# Автогенерация для Qt (MOC/Ui/Rcc)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Если вы добавили новые файлы GUI:
set(APP_SOURCES
    main.cpp

    src/ContactValidator.cpp
    src/PhoneBookApp.cpp
    src/PhoneBookEntry.cpp
    src/PhoneBookManager.cpp
    src/PhoneBookUI.cpp

    src/MainWindow.cpp
    src/ContactDialog.cpp
)

set(APP_HEADERS
    include/ContactValidator.h
    include/PhoneBookApp.h
    include/PhoneBookEntry.h
    include/PhoneBookManager.h
    include/PhoneBookUI.h

    include/MainWindow.h
    include/ContactDialog.h
)

add_executable(${PROJECT_NAME}
    ${APP_SOURCES}
    ${APP_HEADERS}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(PhoneBookQT PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Widgets
    Qt5::Sql
)

# Чтобы "data/phonebook.txt" работал при запуске из build/
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/data
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/data/phonebook.txt
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/data/phonebook.txt
)
