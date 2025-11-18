#include "../include/PhoneBookUI.h"
#include <iostream>
#include <limits>

using namespace std;

void PhoneBookUI::showMainMenu() {

    showTitle("СИСТЕМА УПРАВЛЕНИЯ ТЕЛЕФОННОЙ КНИГОЙ");
    
    cout << "1. Добавить новый контакт" << endl;
    cout << "2. Просмотреть все контакты" << endl;
    cout << "3. Поиск контактов" << endl;
    cout << "4. Сортировка контактов" << endl;
    cout << "5. Редактировать контакт" << endl;
    cout << "6. Удалить контакт" << endl;
    cout << "7. Выход из программы" << endl;
    cout << "---------------------------------" << endl;
}

void PhoneBookUI::displayContactList(const vector<PhoneBookEntry>& contacts) {
    if (contacts.empty()) {
        cout << "В телефонной книге нет контактов." << endl;
        return;
    }
    
    cout << "> Контакты телефонной книги (" << contacts.size() << ")" << endl;
    for (size_t i = 0; i < contacts.size(); ++i) {
        displayContactDetails(contacts[i], i);
    }
}

void PhoneBookUI::displayContactDetails(const PhoneBookEntry& contact, int index) {
    if (index >= 0) {
        cout << "[" << index << "] ";
    }
    
    cout << contact.getLastName() << " " << contact.getFirstName();
    if (!contact.getMiddleName().empty()) {
        cout << " " << contact.getMiddleName();
    }
    cout << endl;
    
    if (!contact.getHomeAddress().empty()) {
        cout << "Адрес: " << contact.getHomeAddress() << endl;
    }
    if (!contact.getBirthDate().empty()) {
        cout << "Дата рождения: " << contact.getBirthDate() << endl;
    }
    if (!contact.getEmailAddress().empty()) {
        cout << "Email: " << contact.getEmailAddress() << endl;
    }
    
    const auto& phones = contact.getPhoneNumbers();
    if (!phones.empty()) {
        cout << "Телефоны: ";
        for (size_t i = 0; i < phones.size(); ++i) {
            cout << phones[i];
            if (i < phones.size() - 1) cout << ", ";
        }
        cout << endl;
    }
    cout << "------------------------------" << endl;
}

// Получение строкового ввода от пользователя
string PhoneBookUI::getInput(const string& prompt) {
    string input;
    cout << prompt;
    getline(cin, input);
    return input;
}

// Получение числового ввода от пользователя с проверкой
int PhoneBookUI::getNumericInput(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        cin >> value;
        
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Неверный ввод. Пожалуйста, введите число." << endl;
        } else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            break;
        }
    }
    return value;
}

// Получение данных контакта от пользователя
PhoneBookEntry PhoneBookUI::getContactFromUser() {
    PhoneBookEntry contact;
    
    cout << "> Ввод информации о контакте" << endl;
    
    // Ввод имени с валидацией
    while (true) {
        try {
            string firstName = getInput("Имя*: ");
            contact.setFirstName(firstName);
            break;
        } catch (const invalid_argument& e) {
            cout << "Ошибка: " << e.what() << endl;
            cout << "Пожалуйста, попробуйте снова." << endl;
        }
    }
    
    // Ввод фамилии с валидацией
    while (true) {
        try {
            string lastName = getInput("Фамилия*: ");
            contact.setLastName(lastName);
            break;
        } catch (const invalid_argument& e) {
            cout << "Ошибка: " << e.what() << endl;
            cout << "Пожалуйста, попробуйте снова." << endl;
        }
    }
    
    // Ввод отчества (опционально)
    while (true) {
        string middleName = getInput("Отчество: ");
        if (middleName.empty()) {
            cout << "Отчество пропущено." << endl;
            break;
        }
        try {
            contact.setMiddleName(middleName);
            break;
        } catch (const invalid_argument& e) {
            cout << "Ошибка: " << e.what() << endl;
            cout << "Пожалуйста, попробуйте снова или нажмите Enter для пропуска." << endl;
        }
    }

    // Ввод адреса (без валидации)
    string address = getInput("Домашний адрес: ");
    contact.setHomeAddress(address);

    // Ввод даты рождения (опционально)
    while (true) {
        string birthDate = getInput("Дата рождения (ГГГГ-ММ-ДД): ");
        if (birthDate.empty()) {
            cout << "Дата рождения пропущена." << endl;
            break;
        }
        try {
            contact.setBirthDate(birthDate);
            break;
        } catch (const invalid_argument& e) {
            cout << "Ошибка: " << e.what() << endl;
            cout << "Пожалуйста, попробуйте снова или нажмите Enter для пропуска." << endl;
        }
    }

    // Ввод email (опционально)
    while (true) {
        string email = getInput("Email адрес: ");
        if (email.empty()) {
            cout << "Email пропущен." << endl;
            break;
        }
        try {
            contact.setEmailAddress(email);
            break;
        } catch (const invalid_argument& e) {
            cout << "Ошибка: " << e.what() << endl;
            cout << "Пожалуйста, попробуйте снова или нажмите Enter для пропуска." << endl;
        }
    }

    // Ввод номеров телефонов (можно несколько)
    cout << "Введите номера телефонов (пустая строка для завершения):" << endl;
    while (true) {
        string phone = getInput("Телефон: ");
        if (phone.empty()) break;
        
        try {
            contact.addPhoneNumber(phone);
            cout << "Номер телефона успешно добавлен!" << endl;
        } catch (const invalid_argument& e) {
            cout << "Ошибка: " << e.what() << endl;
            cout << "Пожалуйста, попробуйте снова." << endl;
        }
    }
    
    return contact;
}

void PhoneBookUI::showTitle(const string& title) {
    cout << "--------------------------------------" << endl;
    cout << "    " << title << endl;
    cout << "--------------------------------------" << endl;
}