#include "../include/PhoneBookManager.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>

using namespace std;

PhoneBookManager::PhoneBookManager(const string& file) : dataFile(file) {
    loadFromFile();
}

// Добавление нового контакта
bool PhoneBookManager::addContact(const PhoneBookEntry& entry) {
    if (!entry.isValidEntry()) {
        cout << "Ошибка: Данные контакта неверны" << endl;
        return false;
    }
    
    if (contactExists(entry)) {
        cout << "Ошибка: Контакт уже существует в телефонной книге" << endl;
        return false;
    }
    
    contacts.push_back(entry);
    
    if (saveToFile()) {
        cout << "Контакт успешно добавлен в телефонную книгу!" << endl;
        return true;
    } else {
        cout << "Ошибка: Не удалось сохранить контакт в файл" << endl;
        contacts.pop_back();
        return false;
    }
}

// Удаление контакта по индексу
bool PhoneBookManager::deleteContact(int index) {
    if (index < 0 || index >= contacts.size()) {
        cout << "Ошибка: Неверный индекс контакта" << endl;
        return false;
    }
    
    PhoneBookEntry removed = contacts[index];
    contacts.erase(contacts.begin() + index);
    
    if (saveToFile()) {
        cout << "Контакт " << removed.getFirstName() << " " 
             << removed.getLastName() << " успешно удален!" << endl;
        return true;
    } else {
        cout << "Ошибка: Не удалось обновить файл телефонной книги" << endl;
        contacts.insert(contacts.begin() + index, removed);
        return false;
    }
}

// Обновление контакта
bool PhoneBookManager::updateContact(int index, const PhoneBookEntry& entry) {
    if (index < 0 || index >= contacts.size()) {
        cout << "Ошибка: Неверный индекс контакта" << endl;
        return false;
    }
    
    if (!entry.isValidEntry()) {
        cout << "Ошибка: Новые данные контакта неверны" << endl;
        return false;
    }
    
    PhoneBookEntry oldContact = contacts[index];
    contacts[index] = entry;
    
    if (saveToFile()) {
        cout << "Контакт успешно обновлен!" << endl;
        return true;
    } else {
        cout << "Ошибка: Не удалось сохранить изменения в телефонной книге" << endl;
        contacts[index] = oldContact;
        return false;
    }
}

// Поиск контактов по запросу
vector<PhoneBookEntry> PhoneBookManager::searchContacts(const string& query) const {
    vector<PhoneBookEntry> results;
    string searchTerm = query;
    
    // Приведение к нижнему регистру для регистронезависимого поиска
    transform(searchTerm.begin(), searchTerm.end(), searchTerm.begin(), ::tolower);
    
    for (const auto& contact : contacts) {
        string firstName = contact.getFirstName();
        string lastName = contact.getLastName();
        string email = contact.getEmailAddress();
        
        transform(firstName.begin(), firstName.end(), firstName.begin(), ::tolower);
        transform(lastName.begin(), lastName.end(), lastName.begin(), ::tolower);
        transform(email.begin(), email.end(), email.begin(), ::tolower);
        
        // Поиск по имени, фамилии и email
        if (firstName.find(searchTerm) != string::npos ||
            lastName.find(searchTerm) != string::npos ||
            email.find(searchTerm) != string::npos) {
            results.push_back(contact);
        } else {
            // Поиск по номерам телефонов
            for (const auto& phone : contact.getPhoneNumbers()) {
                string phoneLower = phone;
                transform(phoneLower.begin(), phoneLower.end(), phoneLower.begin(), ::tolower);
                if (phoneLower.find(searchTerm) != string::npos) {
                    results.push_back(contact);
                    break;
                }
            }
        }
    }
    
    return results;
}

// Сортировка контактов по выбранному критерию
void PhoneBookManager::sortContacts(SortCriteria criteria) {
    switch (criteria) {
        case SortCriteria::BY_FIRST_NAME:
            sort(contacts.begin(), contacts.end(), 
                [](const PhoneBookEntry& a, const PhoneBookEntry& b) {
                    return PhoneBookManager::compareStrings(
                        a.getFirstName(), b.getFirstName());
                });
            break;
            
        case SortCriteria::BY_LAST_NAME:
            sort(contacts.begin(), contacts.end(), 
                [](const PhoneBookEntry& a, const PhoneBookEntry& b) {
                    return PhoneBookManager::compareStrings(
                        a.getLastName(), b.getLastName());
                });
            break;
            
        case SortCriteria::BY_EMAIL:
            sort(contacts.begin(), contacts.end(), 
                [](const PhoneBookEntry& a, const PhoneBookEntry& b) {
                    return PhoneBookManager::compareStrings(
                        a.getEmailAddress(), b.getEmailAddress());
                });
            break;
            
        case SortCriteria::BY_BIRTH_DATE:
            sort(contacts.begin(), contacts.end(), 
                [](const PhoneBookEntry& a, const PhoneBookEntry& b) {
                    return PhoneBookManager::compareStrings(
                        a.getBirthDate(), b.getBirthDate());
                });
            break;
    }
    
    saveToFile();
}

// Сравнение строк для сортировки (регистронезависимое)
bool PhoneBookManager::compareStrings(const string& a, const string& b) {
    if (a.empty() && b.empty()) return false;
    if (a.empty()) return false;
    if (b.empty()) return true;

    string aLower = a;
    string bLower = b;
    transform(aLower.begin(), aLower.end(), aLower.begin(), ::tolower);
    transform(bLower.begin(), bLower.end(), bLower.begin(), ::tolower);
    
    return aLower < bLower;
}

// Загрузка контактов из файла
bool PhoneBookManager::loadFromFile() {
    ifstream file(dataFile);
    if (!file.is_open()) {
        cout << "Инфо: Файл телефонной книги " << dataFile 
             << " не найден (будет создан при первом сохранении)" << endl;
        return false;
    }
    
    contacts.clear();
    
    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;
        
        // Парсинг строки формата: имя|фамилия|отчество|адрес|дата|email|телефоны
        stringstream ss(line);
        string firstName, lastName, middleName, homeAddress, birthDate, emailAddress, phonesStr;
        
        getline(ss, firstName, '|');
        getline(ss, lastName, '|');
        getline(ss, middleName, '|');
        getline(ss, homeAddress, '|');
        getline(ss, birthDate, '|');
        getline(ss, emailAddress, '|');
        getline(ss, phonesStr, '|');
        
        PhoneBookEntry contact(firstName, lastName, middleName, homeAddress, birthDate, emailAddress);
        
        // Парсинг номеров телефонов (разделенных запятыми)
        stringstream phonesStream(phonesStr);
        string phone;
        while (getline(phonesStream, phone, ',')) {
            if (!phone.empty()) {
                try {
                    contact.addPhoneNumber(phone);
                } catch (const invalid_argument& e) {
                    cout << "Предупреждение: Неверный номер телефона '" << phone 
                         << "' для контакта " << firstName << " " << lastName << endl;
                }
            }
        }
        
        contacts.push_back(contact);
    }
    
    file.close();
    cout << "Загружено контактов: " << contacts.size() << " из " << dataFile << endl;
    return true;
}

// Сохранение контактов в файл
bool PhoneBookManager::saveToFile() const {
    ofstream file(dataFile);
    if (!file.is_open()) {
        cout << "Ошибка: Не удалось открыть файл телефонной книги " << dataFile << " для записи" << endl;
        return false;
    }
    
    for (const auto& contact : contacts) {
        file << contact.getFirstName() << "|"
             << contact.getLastName() << "|"
             << contact.getMiddleName() << "|"
             << contact.getHomeAddress() << "|"
             << contact.getBirthDate() << "|"
             << contact.getEmailAddress() << "|";
        
        // Сохранение номеров телефонов через запятую
        const auto& phones = contact.getPhoneNumbers();
        for (size_t i = 0; i < phones.size(); ++i) {
            file << phones[i];
            if (i < phones.size() - 1) {
                file << ",";
            }
        }
        
        file << endl;
    }
    
    file.close();
    return true;
}

vector<PhoneBookEntry> PhoneBookManager::getAllContacts() const {
    return contacts;
}

int PhoneBookManager::getContactCount() const {
    return contacts.size();
}

void PhoneBookManager::displayAll() const {
    cout << "=== Контакты телефонной книги (" << contacts.size() << ") ===" << endl;
    for (size_t i = 0; i < contacts.size(); ++i) {
        cout << "[" << i << "] ";
        contacts[i].displayContact();
    }
}

// Проверка существования контакта
bool PhoneBookManager::contactExists(const PhoneBookEntry& entry) const {
    return findContactIndex(entry) != -1;
}

// Поиск индекса контакта
int PhoneBookManager::findContactIndex(const PhoneBookEntry& entry) const {
    for (size_t i = 0; i < contacts.size(); ++i) {
        const PhoneBookEntry& existing = contacts[i];
        if (existing.getFirstName() == entry.getFirstName() &&
            existing.getLastName() == entry.getLastName() &&
            existing.getEmailAddress() == entry.getEmailAddress()) {
            return i;
        }
    }
    return -1;
}