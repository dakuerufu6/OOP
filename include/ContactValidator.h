#ifndef CONTACT_VALIDATOR_H
#define CONTACT_VALIDATOR_H

#include <string>
#include <regex>

struct ValidationResult {
    bool isValid;
    std::string errorMessage;
};

class ContactValidator {
public:
    static ValidationResult validateName(const std::string& name);
    static ValidationResult validatePhone(const std::string& phone);
    static ValidationResult validateEmail(const std::string& email);
    static ValidationResult validateDate(const std::string& date);
    
    static std::string trimWhitespace(const std::string& str);

private:
    static const std::regex NAME_REGEX;
    static const std::regex PHONE_REGEX;
    static const std::regex EMAIL_REGEX;
    static const std::regex DATE_REGEX;
    
    static bool isLeapYear(int year);
    static int getDaysInMonth(int month, int year);
};

#endif