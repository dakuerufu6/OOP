#ifndef PHONE_BOOK_APP_H
#define PHONE_BOOK_APP_H

#include "PhoneBookManager.h"
#include "PhoneBookUI.h"

class PhoneBookApp {
private:
    PhoneBookManager manager;
    bool isRunning;

public:
    PhoneBookApp(const std::string& filename = "phonebook.dat");
    void run();

private:
    void handleAddContact();
    void handleViewContacts();
    void handleSearchContacts();
    void handleSortContacts();
    void handleEditContact();
    void handleDeleteContact();
    
    void showSortMenu();
    int selectContact(const std::vector<PhoneBookEntry>& contacts);
};

#endif