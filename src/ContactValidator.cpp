#include "ContactValidator.h"
#include <iostream>
#include <algorithm>
#include <locale>
#include <ctime>

using namespace std;

// Регулярные выражения для валидации
const regex ContactValidator::NAME_REGEX(R"(^[a-zA-Zа-яА-ЯёЁ][a-zA-Zа-яА-ЯёЁ0-9\s\-]*[a-zA-Zа-яА-ЯёЁ0-9]$)");
const regex ContactValidator::PHONE_REGEX(R"(^(\+7|8)[\s\-]?\(?\d{3}\)?[\s\-]?\d{3}[\s\-]?\d{2}[\s\-]?\d{2}$)");
const regex ContactValidator::EMAIL_REGEX(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
const regex ContactValidator::DATE_REGEX(R"(^(\d{4})-(0[1-9]|1[0-2])-(0[1-9]|[12][0-9]|3[01])$)");

// Валидация имени
ValidationResult ContactValidator::validateName(const string& name) {
    setlocale(LC_ALL, "Russian");

    string cleaned = trimWhitespace(name);

    if (cleaned.empty()) {
        return {false, "Имя и фамилия не могут быть пустым"};
    }
    
    if (cleaned.length() < 2) {
        return {false, "Имя и фамилия должны содержать минимум 2 символа"};
    }
    
    // Проверка первого символа
    char firstChar = cleaned[0];
    if (isdigit(firstChar) || firstChar == '-') {
        return {false, "Имя и фамилия должны начинаться с буквы"};
    }
    
    // Проверка последнего символа
    char lastChar = cleaned[cleaned.length() - 1];
    if (lastChar == '-') {
        return {false, "Имя и фамилия не могут заканчиваться дефисом"};
    }
    
    // Проверка на двойные дефисы
    if (cleaned.find("--") != string::npos) {
        return {false, "Имя и фамилия не могут содержать подряд идущие дефисы"};
    }
    
    // Проверка допустимых символов
    for (size_t i = 0; i < cleaned.length(); ++i) {
        unsigned char c = cleaned[i];
        
        bool isValid = false;
        
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            isValid = true;
        }
        else if (c >= '0' && c <= '9') {
            isValid = (i > 0); // цифры разрешены, но не на первой позиции
        }
        else if (c == ' ' || c == '-') {
            isValid = true;
        }
        else if (c >= 128) {
            isValid = true; // русские символы
        }
        
        if (!isValid) {
            return {false, "Имя или фамилия содержат недопустимый символ: '" + string(1, c) + "'"};
        }
    }
    
    return {true, ""};
}

// Валидация номера телефона
ValidationResult ContactValidator::validatePhone(const string& phone) {
    string cleaned = trimWhitespace(phone);
    
    if (cleaned.empty()) {
        return {false, "Номер телефона не может быть пустым"};
    }
    
    // Проверка формата регулярным выражением
    if (!regex_match(cleaned, PHONE_REGEX)) {
        return {false, "Неверный формат телефона. Примеры: +79161234567, 8(912)123-45-67, 88121234567"};
    }
    
    // Извлечение только цифр для проверки длины
    string digitsOnly;
    for (char c : cleaned) {
        if (isdigit(c)) {
            digitsOnly += c;
        }
    }
    
    // Проверка что номер содержит 11 цифр (российский формат)
    if (digitsOnly.length() != 11) {
        return {false, "Номер телефона должен содержать ровно 11 цифр"};
    }
    
    return {true, ""};
}

// Валидация email адреса
ValidationResult ContactValidator::validateEmail(const string& email) {
    string cleaned = trimWhitespace(email);
    
    if (cleaned.empty()) {
        return {false, "Email не может быть пустым"};
    }
    
    // Проверка наличия символа @
    size_t atPos = cleaned.find('@');
    if (atPos == string::npos) {
        return {false, "Email должен содержать символ @"};
    }
    
    // Проверка пробелов вокруг @
    size_t originalAtPos = email.find('@');
    if (originalAtPos != string::npos) {
        if (originalAtPos > 0 && isspace(email[originalAtPos - 1])) {
            return {false, "Email не может содержать пробелы перед символом @"};
        }
        if (originalAtPos < email.length() - 1 && isspace(email[originalAtPos + 1])) {
            return {false, "Email не может содержать пробелы после символа @"};
        }
    }
    
    // Проверка регулярным выражением
    if (!regex_match(cleaned, EMAIL_REGEX)) {
        string username = cleaned.substr(0, atPos);
        string domain = cleaned.substr(atPos + 1);
        
        // Проверка имени пользователя
        for (char c : username) {
            if (!isalnum(c) && c != '.' && c != '_' && c != '%' && c != '+' && c != '-') {
                return {false, "Имя пользователя содержит недопустимый символ: " + string(1, c)};
            }
        }
        
        // Проверка домена
        if (domain.find('.') == string::npos) {
            return {false, "Домен должен содержать точку (.)"};
        }
        
        // Проверка символов домена
        for (char c : domain) {
            if (!isalnum(c) && c != '.' && c != '-') {
                return {false, "Домен содержит недопустимый символ: " + string(1, c)};
            }
        }
        
        return {false, "Неверный формат email. Пример: user@example.com"};
    }
    
    return {true, ""};
}

// Валидация даты
ValidationResult ContactValidator::validateDate(const string& date) {
    string cleaned = trimWhitespace(date);
    
    if (cleaned.empty()) {
        return {false, "Дата не может быть пустой"};
    }
    
    // Проверка формата ГГГГ-ММ-ДД
    if (!regex_match(cleaned, DATE_REGEX)) {
        return {false, "Формат даты должен быть ГГГГ-ММ-ДД. Пример: 1990-05-15"};
    }
    
    // Парсинг даты
    int year, month, day;
    if (sscanf(cleaned.c_str(), "%d-%d-%d", &year, &month, &day) != 3) {
        return {false, "Ошибка парсинга даты"};
    }
    
    // Проверка месяца
    if (month < 1 || month > 12) {
        return {false, "Месяц должен быть от 01 до 12"};
    }
    
    // Проверка дней в месяце с учетом високосных годов
    int maxDays = getDaysInMonth(month, year);
    if (day < 1 || day > maxDays) {
        return {false, "День должен быть от 01 до " + to_string(maxDays) + " для данного месяца/года"};
    }
    
    // Проверка что дата не в будущем
    time_t now = time(0);
    tm* current_time = localtime(&now);
    int current_year = current_time->tm_year + 1900;
    int current_month = current_time->tm_mon + 1;
    int current_day = current_time->tm_mday;
    
    if (year > current_year) {
        return {false, "Дата не может быть в будущем"};
    }
    if (year == current_year && month > current_month) {
        return {false, "Дата не может быть в будущем"};
    }
    if (year == current_year && month == current_month && day > current_day) {
        return {false, "Дата не может быть в будущем"};
    }
    
    return {true, ""};
}

// Удаление пробельных символов с начала и конца строки
string ContactValidator::trimWhitespace(const string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == string::npos) return "";
    
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

// Проверка високосного года
bool ContactValidator::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// Получение количества дней в месяце
int ContactValidator::getDaysInMonth(int month, int year) {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return isLeapYear(year) ? 29 : 28;
        default:
            return 0;
    }
}
