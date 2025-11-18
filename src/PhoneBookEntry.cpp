#include "../include/PhoneBookEntry.h"
#include "../include/ContactValidator.h"
#include <iostream>
#include <vector>

using namespace std;

PhoneBookEntry::PhoneBookEntry() 
    : firstName(""), lastName(""), middleName(""), 
      homeAddress(""), birthDate(""), emailAddress("") {
}

PhoneBookEntry::PhoneBookEntry(const string& first, const string& last, 
                 const string& middle, const string& address,
                 const string& birth, const string& email) {
    setFirstName(first);
    setLastName(last);
    setMiddleName(middle);
    setHomeAddress(address);
    setBirthDate(birth);
    setEmailAddress(email);
}

string PhoneBookEntry::getFirstName() const {
    return firstName;
}

string PhoneBookEntry::getLastName() const {
    return lastName;
}

string PhoneBookEntry::getMiddleName() const {
    return middleName;
}

string PhoneBookEntry::getHomeAddress() const {
    return homeAddress;
}

string PhoneBookEntry::getBirthDate() const {
    return birthDate;
}

string PhoneBookEntry::getEmailAddress() const {
    return emailAddress;
}

vector<string> PhoneBookEntry::getPhoneNumbers() const {
    return phoneNumbers;
}

void PhoneBookEntry::setFirstName(const string& first) {
    ValidationResult result = ContactValidator::validateName(first);
    if (!result.isValid) {
        throw invalid_argument("First name error: " + result.errorMessage);
    }
    firstName = ContactValidator::trimWhitespace(first);
}

void PhoneBookEntry::setLastName(const string& last) {
    ValidationResult result = ContactValidator::validateName(last);
    if (!result.isValid) {
        throw invalid_argument("Last name error: " + result.errorMessage);
    }
    lastName = ContactValidator::trimWhitespace(last);
}

void PhoneBookEntry::setMiddleName(const string& middle) {
    if (!middle.empty()) {
        ValidationResult result = ContactValidator::validateName(middle);
        if (!result.isValid) {
            throw invalid_argument("Middle name error: " + result.errorMessage);
        }
        middleName = ContactValidator::trimWhitespace(middle);
    } else {
        middleName = "";
    }
}

void PhoneBookEntry::setHomeAddress(const string& address) {
    homeAddress = ContactValidator::trimWhitespace(address);
}

void PhoneBookEntry::setBirthDate(const string& birth) {
    if (!birth.empty()) {
        ValidationResult result = ContactValidator::validateDate(birth);
        if (!result.isValid) {
            throw invalid_argument("Birth date error: " + result.errorMessage);
        }
        birthDate = ContactValidator::trimWhitespace(birth);
    } else {
        birthDate = "";
    }
}

void PhoneBookEntry::setEmailAddress(const string& email) {
    if (!email.empty()) {
        ValidationResult result = ContactValidator::validateEmail(email);
        if (!result.isValid) {
            throw invalid_argument("Email error: " + result.errorMessage);
        }
        emailAddress = ContactValidator::trimWhitespace(email);
    } else {
        emailAddress = "";
    }
}

void PhoneBookEntry::addPhoneNumber(const string& phone) {
    ValidationResult result = ContactValidator::validatePhone(phone);
    if (!result.isValid) {
        throw invalid_argument("Phone number error: " + result.errorMessage);
    }
    phoneNumbers.push_back(ContactValidator::trimWhitespace(phone));
}

void PhoneBookEntry::displayContact() const {
    cout << "Contact: " << firstName << " " << lastName << " " << middleName << endl;
    cout << "Address: " << homeAddress << endl;
    cout << "Birth Date: " << birthDate << endl;
    cout << "Email: " << emailAddress << endl;
    cout << "Phone Numbers: ";
    for (const auto& phone : phoneNumbers) {
        cout << phone << " ";
    }
    cout << "-------------------------------" << endl;
}

bool PhoneBookEntry::isValidEntry() const {
    return !firstName.empty() && !lastName.empty();
}