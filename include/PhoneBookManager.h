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

enum class StorageBackend {
    File = 0,
    Postgres = 1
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

    // Storage
    bool setBackend(StorageBackend b);
    StorageBackend backend() const;

    bool configureDb(const std::string& host, int port,
                     const std::string& dbName,
                     const std::string& user,
                     const std::string& pass);

    std::string lastError() const;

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
    StorageBackend m_backend = StorageBackend::File;
    mutable std::string m_lastError;

    // Для режима Postgres: id контактов в БД, параллельно вектору contacts
    std::vector<int> dbIds;

    // Настройки подключения (в std::string чтобы не тащить Qt в заголовок сильно)
    std::string dbHost = "localhost";
    int dbPort = 5432;
    std::string dbName = "phonebook";
    std::string dbUser = "postgres";
    std::string dbPass = "postgres";

    // DB helpers
    bool dbEnsureConnected() const;
    bool dbEnsureSchema() const;
    bool loadFromDb();
    bool addContactDb(const PhoneBookEntry& entry);
    bool updateContactDb(int index, const PhoneBookEntry& entry);
    bool deleteContactDb(int index);
};

#endif
