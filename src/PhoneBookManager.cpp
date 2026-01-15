#include "PhoneBookManager.h"

#include <QString>
#include <QDate>
#include <QVariant>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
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

StorageBackend PhoneBookManager::backend() const
{
    return m_backend;
}

std::string PhoneBookManager::lastError() const
{
    return m_lastError;
}

bool PhoneBookManager::configureDb(const std::string& host, int port,
                                   const std::string& dbName_,
                                   const std::string& user,
                                   const std::string& pass)
{
    dbHost = host;
    dbPort = port;
    dbName = dbName_;
    dbUser = user;
    dbPass = pass;
    return true;
}

bool PhoneBookManager::setBackend(StorageBackend b)
{
    if (b == m_backend)
        return true;

    // пробуем переключиться, при неудаче откатываемся
    StorageBackend prev = m_backend;

    if (b == StorageBackend::File) {
        m_backend = StorageBackend::File;
        dbIds.clear();
        if (!loadFromFile()) {
            // файл может отсутствовать — это не критично, просто пустая книга
            return true;
        }
        return true;
    }

    // b == Postgres
    m_backend = StorageBackend::Postgres;
    if (!loadFromDb()) {
        m_backend = prev;
        return false;
    }
    return true;
}

static const char* kConnName = "phonebook_connection";

bool PhoneBookManager::dbEnsureConnected() const
{
    m_lastError.clear();

    QSqlDatabase db;
    if (QSqlDatabase::contains(kConnName)) {
        db = QSqlDatabase::database(kConnName);
    } else {
        db = QSqlDatabase::addDatabase("QPSQL", kConnName);
    }

    db.setHostName(QString::fromStdString(dbHost));
    db.setPort(dbPort);
    db.setDatabaseName(QString::fromStdString(dbName));
    db.setUserName(QString::fromStdString(dbUser));
    db.setPassword(QString::fromStdString(dbPass));

    if (!db.open()) {
        m_lastError = ("DB open failed: " + db.lastError().text()).toStdString();
        return false;
    }
    return true;
}

bool PhoneBookManager::dbEnsureSchema() const
{
    m_lastError.clear();
    QSqlDatabase db = QSqlDatabase::database(kConnName);
    QSqlQuery q(db);

    if (!q.exec(
        "CREATE TABLE IF NOT EXISTS contacts ("
        "  id SERIAL PRIMARY KEY,"
        "  first_name TEXT NOT NULL,"
        "  last_name  TEXT NOT NULL,"
        "  middle_name TEXT,"
        "  address TEXT,"
        "  birth_date DATE,"
        "  email TEXT NOT NULL UNIQUE"
        ");"
    )) {
        m_lastError = ("Schema contacts failed: " + q.lastError().text()).toStdString();
        return false;
    }

    if (!q.exec(
        "CREATE TABLE IF NOT EXISTS phones ("
        "  id SERIAL PRIMARY KEY,"
        "  contact_id INT NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,"
        "  phone TEXT NOT NULL"
        ");"
    )) {
        m_lastError = ("Schema phones failed: " + q.lastError().text()).toStdString();
        return false;
    }

    return true;
}

bool PhoneBookManager::loadFromDb()
{
    contacts.clear();
    dbIds.clear();

    if (!dbEnsureConnected())
        return false;
    if (!dbEnsureSchema())
        return false;

    QSqlDatabase db = QSqlDatabase::database(kConnName);

    QSqlQuery q(db);
    if (!q.exec("SELECT id, first_name, last_name, middle_name, address, birth_date, email "
                "FROM contacts ORDER BY id")) {
        m_lastError = ("SELECT contacts failed: " + q.lastError().text()).toStdString();
        return false;
    }

    while (q.next()) {
        int id = q.value(0).toInt();
        QString first = q.value(1).toString();
        QString last  = q.value(2).toString();
        QString middle= q.value(3).toString();
        QString addr  = q.value(4).toString();

        QString birthStr;
        if (!q.value(5).isNull()) {
            QDate d = q.value(5).toDate();
            birthStr = d.isValid() ? d.toString("yyyy-MM-dd") : "";
        }

        QString email = q.value(6).toString();

        PhoneBookEntry entry(
            first.toUtf8().constData(),
            last.toUtf8().constData(),
            middle.toUtf8().constData(),
            addr.toUtf8().constData(),
            birthStr.toUtf8().constData(),
            email.toUtf8().constData()
        );

        // телефоны
        QSqlQuery qp(db);
        qp.prepare("SELECT phone FROM phones WHERE contact_id = :id ORDER BY id");
        qp.bindValue(":id", id);

        if (!qp.exec()) {
            m_lastError = ("SELECT phones failed: " + qp.lastError().text()).toStdString();
            return false;
        }

        while (qp.next()) {
            QString phone = qp.value(0).toString();
            try {
                entry.addPhoneNumber(phone.toUtf8().constData());
            } catch (...) {
                // если в БД внезапно мусор — просто пропустим
            }
        }

        contacts.push_back(entry);
        dbIds.push_back(id);
    }

    return true;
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

    if (m_backend == StorageBackend::File) {
        contacts.push_back(entry);
        if (!saveToFile()) {
            contacts.pop_back();
            std::cout << "Error: failed to save file\n";
            return false;
        }
        return true;
    }

    return addContactDb(entry);
}

bool PhoneBookManager::addContactDb(const PhoneBookEntry& entry)
{
    if (!dbEnsureConnected() || !dbEnsureSchema())
        return false;

    QSqlDatabase db = QSqlDatabase::database(kConnName);
    if (!db.transaction()) {
        m_lastError = ("DB transaction failed: " + db.lastError().text()).toStdString();
        return false;
    }

    QSqlQuery q(db);
    q.prepare("INSERT INTO contacts(first_name, last_name, middle_name, address, birth_date, email) "
              "VALUES(:fn,:ln,:mn,:addr,:bd,:em) RETURNING id");

    q.bindValue(":fn", QString::fromStdString(entry.getFirstName()));
    q.bindValue(":ln", QString::fromStdString(entry.getLastName()));
    q.bindValue(":mn", QString::fromStdString(entry.getMiddleName()));
    q.bindValue(":addr", QString::fromStdString(entry.getHomeAddress()));

    // birth_date: пусто => NULL
    QString bd = QString::fromStdString(entry.getBirthDate()).trimmed();
    if (bd.isEmpty()) {
        q.bindValue(":bd", QVariant(QVariant::Date));
    } else {
        QDate d = QDate::fromString(bd, "yyyy-MM-dd");
        if (!d.isValid()) d = QDate(); // на всякий
        q.bindValue(":bd", d);
    }

    q.bindValue(":em", QString::fromStdString(entry.getEmailAddress()));

    if (!q.exec() || !q.next()) {
        m_lastError = ("INSERT contacts failed: " + q.lastError().text()).toStdString();
        db.rollback();
        return false;
    }

    int contactId = q.value(0).toInt();

    // phones
    QSqlQuery qp(db);
    qp.prepare("INSERT INTO phones(contact_id, phone) VALUES(:id,:ph)");

    for (const auto& ph : entry.getPhoneNumbers()) {
        qp.bindValue(":id", contactId);
        qp.bindValue(":ph", QString::fromStdString(ph));
        if (!qp.exec()) {
            m_lastError = ("INSERT phones failed: " + qp.lastError().text()).toStdString();
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        m_lastError = ("DB commit failed: " + db.lastError().text()).toStdString();
        db.rollback();
        return false;
    }

    // обновляем память
    contacts.push_back(entry);
    dbIds.push_back(contactId);
    return true;
}


// Удаление контакта по индексу
bool PhoneBookManager::deleteContact(int index)
{
    if (index < 0 || index >= static_cast<int>(contacts.size())) {
        std::cout << "Error: invalid index\n";
        return false;
    }

    if (m_backend == StorageBackend::File) {
        PhoneBookEntry backup = contacts[index];
        contacts.erase(contacts.begin() + index);

        if (!saveToFile()) {
            contacts.insert(contacts.begin() + index, backup);
            std::cout << "Error: failed to save file\n";
            return false;
        }
        return true;
    }

    return deleteContactDb(index);
}

bool PhoneBookManager::deleteContactDb(int index)
{
    if (index < 0 || index >= (int)dbIds.size()) {
        m_lastError = "DB id mapping is missing for this row";
        return false;
    }

    if (!dbEnsureConnected() || !dbEnsureSchema())
        return false;

    int id = dbIds[index];
    QSqlDatabase db = QSqlDatabase::database(kConnName);

    QSqlQuery q(db);
    q.prepare("DELETE FROM contacts WHERE id=:id");
    q.bindValue(":id", id);

    if (!q.exec()) {
        m_lastError = ("DELETE contacts failed: " + q.lastError().text()).toStdString();
        return false;
    }

    contacts.erase(contacts.begin() + index);
    dbIds.erase(dbIds.begin() + index);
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

    if (m_backend == StorageBackend::File) {
        PhoneBookEntry old = contacts[index];
        contacts[index] = entry;

        if (!saveToFile()) {
            contacts[index] = old;
            std::cout << "Error: failed to save file\n";
            return false;
        }
        return true;
    }

    return updateContactDb(index, entry);
}

bool PhoneBookManager::updateContactDb(int index, const PhoneBookEntry& entry)
{
    if (index < 0 || index >= (int)dbIds.size()) {
        m_lastError = "DB id mapping is missing for this row";
        return false;
    }

    if (!dbEnsureConnected() || !dbEnsureSchema())
        return false;

    int id = dbIds[index];

    QSqlDatabase db = QSqlDatabase::database(kConnName);
    if (!db.transaction()) {
        m_lastError = ("DB transaction failed: " + db.lastError().text()).toStdString();
        return false;
    }

    QSqlQuery q(db);
    q.prepare("UPDATE contacts SET first_name=:fn, last_name=:ln, middle_name=:mn, "
              "address=:addr, birth_date=:bd, email=:em WHERE id=:id");

    q.bindValue(":fn", QString::fromStdString(entry.getFirstName()));
    q.bindValue(":ln", QString::fromStdString(entry.getLastName()));
    q.bindValue(":mn", QString::fromStdString(entry.getMiddleName()));
    q.bindValue(":addr", QString::fromStdString(entry.getHomeAddress()));

    QString bd = QString::fromStdString(entry.getBirthDate()).trimmed();
    if (bd.isEmpty()) {
        q.bindValue(":bd", QVariant(QVariant::Date));
    } else {
        QDate d = QDate::fromString(bd, "yyyy-MM-dd");
        q.bindValue(":bd", d);
    }

    q.bindValue(":em", QString::fromStdString(entry.getEmailAddress()));
    q.bindValue(":id", id);

    if (!q.exec()) {
        m_lastError = ("UPDATE contacts failed: " + q.lastError().text()).toStdString();
        db.rollback();
        return false;
    }

    // перезаписываем телефоны
    QSqlQuery qd(db);
    qd.prepare("DELETE FROM phones WHERE contact_id=:id");
    qd.bindValue(":id", id);
    if (!qd.exec()) {
        m_lastError = ("DELETE phones failed: " + qd.lastError().text()).toStdString();
        db.rollback();
        return false;
    }

    QSqlQuery qi(db);
    qi.prepare("INSERT INTO phones(contact_id, phone) VALUES(:id,:ph)");
    for (const auto& ph : entry.getPhoneNumbers()) {
        qi.bindValue(":id", id);
        qi.bindValue(":ph", QString::fromStdString(ph));
        if (!qi.exec()) {
            m_lastError = ("INSERT phones failed: " + qi.lastError().text()).toStdString();
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        m_lastError = ("DB commit failed: " + db.lastError().text()).toStdString();
        db.rollback();
        return false;
    }

    contacts[index] = entry;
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
    if (m_backend == StorageBackend::File) {
        saveToFile();
    }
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
