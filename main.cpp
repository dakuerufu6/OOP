#include <iostream>
#include <locale>
#include <windows.h>
#include "include/PhoneBookApp.h"

int main() {
    // Настройка локали и кодировки для поддержки русских символов
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    setlocale(LC_ALL, "Russian");
    
    std::cout << "Запуск системы управления телефонной книгой..." << std::endl;
    
    PhoneBookApp phoneBook("data/phonebook.txt");
    phoneBook.run();
    
    std::cout << "Приложение телефонной книги закрыто." << std::endl;
    return 0;
}