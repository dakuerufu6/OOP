#include "../include/PhoneBookApp.h"
#include <iostream>

using namespace std;

PhoneBookApp::PhoneBookApp(const string& filename) 
    : manager(filename), isRunning(true) {
}

// Главный цикл приложения
void PhoneBookApp::run() {
    while (isRunning) {
        PhoneBookUI::showMainMenu();
        
        int choice = PhoneBookUI::getNumericInput("Выберите опцию: ");
        
        switch (choice) {
            case 1:
                handleAddContact();
                break;
            case 2:
                handleViewContacts();
                break;
            case 3:
                handleSearchContacts();
                break;
            case 4:
                handleSortContacts();
                break;
            case 5:
                handleEditContact();
                break;
            case 6:
                handleDeleteContact();
                break;
            case 7:
                isRunning = false;
                cout << "Завершение работы приложения." << endl;
                break;
            default:
                cout << "Неверная опция. Пожалуйста, попробуйте снова." << endl;
                break;
        }
    }
}

// Обработка добавления нового контакта
void PhoneBookApp::handleAddContact() {
    PhoneBookUI::showTitle("ДОБАВЛЕНИЕ НОВОГО КОНТАКТА");
    
    PhoneBookEntry contact = PhoneBookUI::getContactFromUser();
    
    if (manager.addContact(contact)) {
    } else {
        cout << "Не удалось добавить контакт." << endl;
    }
}

// Обработка просмотра всех контактов
void PhoneBookApp::handleViewContacts() {
    PhoneBookUI::showTitle("ВСЕ КОНТАКТЫ");
    
    auto contacts = manager.getAllContacts();
    PhoneBookUI::displayContactList(contacts);
    cout << endl;
}

// Обработка поиска контактов
void PhoneBookApp::handleSearchContacts() {
    PhoneBookUI::showTitle("ПОИСК КОНТАКТОВ");
    
    string query = PhoneBookUI::getInput("Введите запрос для поиска: ");
    auto results = manager.searchContacts(query);
    
    cout << "Найдено контактов: " << results.size() << endl;
    PhoneBookUI::displayContactList(results);
    cout << endl;
}

// Обработка сортировки контактов
void PhoneBookApp::handleSortContacts() {
    PhoneBookUI::showTitle("СОРТИРОВКА КОНТАКТОВ");
    
    showSortMenu();
    int choice = PhoneBookUI::getNumericInput("Выберите критерий сортировки: ");
    
    SortCriteria criteria;
    switch (choice) {
        case 1: criteria = SortCriteria::BY_FIRST_NAME; break;
        case 2: criteria = SortCriteria::BY_LAST_NAME; break;
        case 3: criteria = SortCriteria::BY_EMAIL; break;
        case 4: criteria = SortCriteria::BY_BIRTH_DATE; break;
        default:
            cout << "Неверный выбор." << endl;
            return;
    }
    
    manager.sortContacts(criteria);
    cout << "Контакты успешно отсортированы!" << endl;
    cout << endl;
}

// Обработка редактирования контакта
void PhoneBookApp::handleEditContact() {
    PhoneBookUI::showTitle("РЕДАКТИРОВАНИЕ КОНТАКТА");
    
    auto contacts = manager.getAllContacts();
    if (contacts.empty()) {
        cout << "Нет контактов для редактирования." << endl;
        return;
    }
    
    PhoneBookUI::displayContactList(contacts);
    int index = selectContact(contacts);
    
    if (index >= 0) {
        cout << "Редактирование контакта:" << endl;
        PhoneBookUI::displayContactDetails(contacts[index], index);
        
        PhoneBookEntry updatedContact = PhoneBookUI::getContactFromUser();
        
        if (manager.updateContact(index, updatedContact)) {
            cout << "Контакт успешно обновлен!" << endl;
        } else {
            cout << "Не удалось обновить контакт." << endl;
        }
    }
    cout << endl;
}

// Обработка удаления контакта
void PhoneBookApp::handleDeleteContact() {
    PhoneBookUI::showTitle("УДАЛЕНИЕ КОНТАКТА");
    
    auto contacts = manager.getAllContacts();
    if (contacts.empty()) {
        cout << "Нет контактов для удаления." << endl;
        return;
    }
    
    PhoneBookUI::displayContactList(contacts);
    int index = selectContact(contacts);
    
    if (index >= 0) {
        cout << "Вы уверены, что хотите удалить этот контакт? (y/n): ";
        string confirmation;
        getline(cin, confirmation);
        
        if (confirmation == "y" || confirmation == "Y") {
            if (manager.deleteContact(index)) {
                cout << "Контакт успешно удален!" << endl;
            } else {
                cout << "Не удалось удалить контакт." << endl;
            }
        } else {
            cout << "Удаление отменено." << endl;
        }
    }
    cout << endl;
}

// Меню сортировки
void PhoneBookApp::showSortMenu() {
    cout << "Сортировать по:" << endl;
    cout << "1. Имени" << endl;
    cout << "2. Фамилии" << endl;
    cout << "3. Email" << endl;
    cout << "4. Дате рождения" << endl;
}

// Выбор контакта по индексу
int PhoneBookApp::selectContact(const vector<PhoneBookEntry>& contacts) {
    int index = PhoneBookUI::getNumericInput("Введите номер контакта: ");
    
    if (index < 0 || index >= static_cast<int>(contacts.size())) {
        cout << "Неверный номер контакта." << endl;
        return -1;
    }
    
    return index;
}