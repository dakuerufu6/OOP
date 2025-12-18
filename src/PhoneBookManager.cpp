#include "PhoneBookManager.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

PhoneBookManager::PhoneBookManager(const std::string& file)
    : dataFile(file)
{
    loadFromFile();
}

std::string PhoneBookManager::trim(const std::string& s)
{
    size_t b = 0;
    while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) ++b;

    size_t e = s.size();
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;

    return s.substr(b, e - b);
}

std::string PhoneBookManager::toLower(const std::string& s)
{
    std::string out = s;
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

// Добавление контакта
bool PhoneBookManager::addContact(const PhoneBookEntry& entry)
{
    if (!entry.isValidEntry()) {
        std::cout << "Error: invalid contact data\n";
        return false;
    }

    if (contactExists(entry)) {
        std::cout << "Error: contact already exists\n";
        return false;
    }

    contacts.push_back(entry);
    if (!saveToFile()) {
        contacts.pop_back();
        std::cout << "Error: failed to save file\n";
        return false;
    }

    return true;
}

// Удаление контакта по индексу
bool PhoneBookManager::deleteContact(int index)
{
    if (index < 0 || index >= static_cast<int>(contacts.size())) {
        std::cout << "Error: invalid index\n";
        return false;
    }

    PhoneBookEntry backup = contacts[index];
    contacts.erase(contacts.begin() + index);

    if (!saveToFile()) {
        contacts.insert(contacts.begin() + index, backup);
        std::cout << "Error: failed to save file\n";
        return false;
    }

    return true;
}

// Обновление контакта по индексу
bool PhoneBookManager::updateContact(int index, const PhoneBookEntry& entry)
{
    if (index < 0 || index >= static_cast<int>(contacts.size())) {
        std::cout << "Error: invalid index\n";
        return false;
    }

    if (!entry.isValidEntry()) {
        std::cout << "Error: invalid contact data\n";
        return false;
    }

    PhoneBookEntry old = contacts[index];
    contacts[index] = entry;

    if (!saveToFile()) {
        contacts[index] = old;
        std::cout << "Error: failed to save file\n";
        return false;
    }

    return true;
}

// Поиск по всем полям (включая телефоны)
std::vector<PhoneBookEntry> PhoneBookManager::searchContacts(const std::string& query) const
{
    std::vector<PhoneBookEntry> results;
    const std::string q = toLower(trim(query));

    if (q.empty()) {
        return contacts;
    }

    for (const auto& c : contacts) {
        std::string all;

        all += c.getFirstName() + " ";
        all += c.getLastName() + " ";
        all += c.getMiddleName() + " ";
        all += c.getHomeAddress() + " ";
        all += c.getBirthDate() + " ";
        all += c.getEmailAddress() + " ";

        const auto phones = c.getPhoneNumbers();
        for (const auto& p : phones) {
            all += p + " ";
        }

        if (toLower(all).find(q) != std::string::npos) {
            results.push_back(c);
        }
    }

    return results;
}

// Сортировка по критерию
void PhoneBookManager::sortContacts(SortCriteria criteria)
{
    switch (criteria) {
    case SortCriteria::BY_FIRST_NAME:
        std::sort(contacts.begin(), contacts.end(),
            [](const PhoneBookEntry& a, const PhoneBookEntry& b) {
                return PhoneBookManager::compareStrings(a.getFirstName(), b.getFirstName());
            });
        break;

    case SortCriteria::BY_LAST_NAME:
        std::sort(contacts.begin(), contacts.end(),
            [](const PhoneBookEntry& a, const PhoneBookEntry& b) {
                return PhoneBookManager::compareStrings(a.getLastName(), b.getLastName());
            });
        break;

    case SortCriteria::BY_EMAIL:
        std::sort(contacts.begin(), contacts.end(),
            [](const PhoneBookEntry& a, const PhoneBookEntry& b) {
                return PhoneBookManager::compareStrings(a.getEmailAddress(), b.getEmailAddress());
            });
        break;

    case SortCriteria::BY_BIRTH_DATE:
        std::sort(contacts.begin(), contacts.end(),
            [](const PhoneBookEntry& a, const PhoneBookEntry& b) {
                return PhoneBookManager::compareStrings(a.getBirthDate(), b.getBirthDate());
            });
        break;
    }

    // По условию у вас менеджер сам сохраняет изменения
    saveToFile();
}

// Загрузка из файла
bool PhoneBookManager::loadFromFile()
{
    contacts.clear();

    std::ifstream file(dataFile);
    if (!file.is_open()) {
        // Если файла нет — это не критично, просто пустая книга
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        // Формат: first|last|middle|address|birth|email|phone1, phone2,...
        std::stringstream ss(line);

        std::string firstName, lastName, middleName, address, birthDate, email, phonesStr;

        std::getline(ss, firstName, '|');
        std::getline(ss, lastName, '|');
        std::getline(ss, middleName, '|');
        std::getline(ss, address, '|');
        std::getline(ss, birthDate, '|');
        std::getline(ss, email, '|');
        std::getline(ss, phonesStr); // остаток строки

        PhoneBookEntry contact(
            trim(firstName),
            trim(lastName),
            trim(middleName),
            trim(address),
            trim(birthDate),
            trim(email)
        );

        // телефоны через запятую
        std::stringstream pss(phonesStr);
        std::string phone;
        while (std::getline(pss, phone, ',')) {
            phone = trim(phone);
            if (!phone.empty()) {
                // addPhoneNumber у вас может кидать исключение, поэтому аккуратно
                try {
                    contact.addPhoneNumber(phone);
                } catch (...) {
                    // игнорируем некорректный телефон
                }
            }
        }

        contacts.push_back(contact);
    }

    return true;
}

// Сохранение в файл
bool PhoneBookManager::saveToFile() const
{
    std::ofstream file(dataFile);
    if (!file.is_open()) {
        std::cout << "Error: cannot open file for write: " << dataFile << "\n";
        return false;
    }

    for (const auto& c : contacts) {
        file << c.getFirstName() << "|"
             << c.getLastName() << "|"
             << c.getMiddleName() << "|"
             << c.getHomeAddress() << "|"
             << c.getBirthDate() << "|"
             << c.getEmailAddress() << "|";

        const auto phones = c.getPhoneNumbers();
        for (size_t i = 0; i < phones.size(); ++i) {
            file << phones[i];
            if (i + 1 < phones.size()) file << ", ";
        }
        file << "\n";
    }

    return true;
}

// Получить все контакты
std::vector<PhoneBookEntry> PhoneBookManager::getAllContacts() const
{
    return contacts;
}

int PhoneBookManager::getContactCount() const
{
    return static_cast<int>(contacts.size());
}

void PhoneBookManager::displayAll() const
{
    for (const auto& c : contacts) {
        c.displayContact();
    }
}

bool PhoneBookManager::contactExists(const PhoneBookEntry& entry) const
{
    return findContactIndex(entry) != -1;
}

int PhoneBookManager::findContactIndex(const PhoneBookEntry& entry) const
{
    for (size_t i = 0; i < contacts.size(); ++i) {
        const auto& ex = contacts[i];

        // Критерий дубликата как в вашем старом коде: first + last + email
        if (ex.getFirstName() == entry.getFirstName() &&
            ex.getLastName() == entry.getLastName() &&
            ex.getEmailAddress() == entry.getEmailAddress()) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool PhoneBookManager::compareStrings(const std::string& a, const std::string& b)
{
    return toLower(a) < toLower(b);
}
