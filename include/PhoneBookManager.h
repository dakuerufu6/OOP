#ifndef PHONE_BOOK_MANAGER_H
#define PHONE_BOOK_MANAGER_H

#include "PhoneBookEntry.h"
#include <vector>
#include <string>

enum class SortCriteria {
    BY_FIRST_NAME,
    BY_LAST_NAME,
    BY_EMAIL,
    BY_BIRTH_DATE
};

class PhoneBookManager {
public:
    explicit PhoneBookManager(const std::string& file = "data/phonebook.txt");

    // CRUD
    bool addContact(const PhoneBookEntry& entry);
    bool deleteContact(int index);
    bool updateContact(int index, const PhoneBookEntry& entry);

    // Search / sort
    std::vector<PhoneBookEntry> searchContacts(const std::string& query) const;
    void sortContacts(SortCriteria criteria);

    // File I/O
    bool loadFromFile();
    bool saveToFile() const;

    // Access
    std::vector<PhoneBookEntry> getAllContacts() const;
    int getContactCount() const;

    // Debug
    void displayAll() const;

private:
    std::vector<PhoneBookEntry> contacts;
    std::string dataFile;

    bool contactExists(const PhoneBookEntry& entry) const;
    int findContactIndex(const PhoneBookEntry& entry) const;
    static bool compareStrings(const std::string& a, const std::string& b);

    static std::string trim(const std::string& s);
    static std::string toLower(const std::string& s);
};

#endif
