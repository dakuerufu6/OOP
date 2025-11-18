#ifndef PHONE_BOOK_ENTRY_H
#define PHONE_BOOK_ENTRY_H

#include <string>
#include <vector>

class PhoneBookEntry {
private:
    std::string firstName;
    std::string lastName;
    std::string middleName;
    std::string homeAddress;
    std::string birthDate;
    std::string emailAddress;
    std::vector<std::string> phoneNumbers;

public:
    PhoneBookEntry();
    
    PhoneBookEntry(const std::string& first, const std::string& last, 
                   const std::string& middle, const std::string& address,
                   const std::string& birth, const std::string& email);
    
    // Accessor methods
    std::string getFirstName() const;
    std::string getLastName() const;
    std::string getMiddleName() const;
    std::string getHomeAddress() const;
    std::string getBirthDate() const;
    std::string getEmailAddress() const;
    std::vector<std::string> getPhoneNumbers() const;
    
    // Mutator methods
    void setFirstName(const std::string& first);
    void setLastName(const std::string& last);
    void setMiddleName(const std::string& middle);
    void setHomeAddress(const std::string& address);
    void setBirthDate(const std::string& birth);
    void setEmailAddress(const std::string& email);
    void addPhoneNumber(const std::string& phone);
    
    // Utility methods
    void displayContact() const;
    bool isValidEntry() const;
};

#endif