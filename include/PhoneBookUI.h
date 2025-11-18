#ifndef PHONE_BOOK_UI_H
#define PHONE_BOOK_UI_H

#include "PhoneBookEntry.h"
#include <vector>
#include <string>

class PhoneBookUI {
public:
    static void showMainMenu();
    static void displayContactList(const std::vector<PhoneBookEntry>& contacts);
    static void displayContactDetails(const PhoneBookEntry& contact, int index = -1);
    
    static std::string getInput(const std::string& prompt);
    static int getNumericInput(const std::string& prompt);
    static PhoneBookEntry getContactFromUser();
    
    static void showTitle(const std::string& title);
};

#endif