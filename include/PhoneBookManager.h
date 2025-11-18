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
private:
    std::vector<PhoneBookEntry> contacts;
    std::string dataFile;
    
public:
    PhoneBookManager(const std::string& file = "phonebook.dat");
    
    // Core operations
    bool addContact(const PhoneBookEntry& entry);
    bool deleteContact(int index);
    bool updateContact(int index, const PhoneBookEntry& entry);
    
    // Search and retrieval
    std::vector<PhoneBookEntry> searchContacts(const std::string& query) const;
    
    // Sorting
    void sortContacts(SortCriteria criteria);

    // File operations
    bool loadFromFile();
    bool saveToFile() const;
    
    // Access methods
    std::vector<PhoneBookEntry> getAllContacts() const;
    int getContactCount() const;
    
    // Debug utility
    void displayAll() const;

private:
    // Helper methods
    bool contactExists(const PhoneBookEntry& entry) const;
    int findContactIndex(const PhoneBookEntry& entry) const;
    static bool compareStrings(const std::string& a, const std::string& b);
};

#endif