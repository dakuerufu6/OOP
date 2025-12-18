#ifndef CONTACTDIALOG_H
#define CONTACTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QStandardItemModel>

#include "PhoneBookEntry.h"

class ContactDialog : public QDialog {
    Q_OBJECT
public:
    explicit ContactDialog(QWidget* parent = nullptr);

    PhoneBookEntry toEntry() const;
    void fillFromModelRow(const QStandardItemModel* model, int row);

private slots:
    void onAccept();

private:
    QLineEdit* firstNameEdit = nullptr;
    QLineEdit* lastNameEdit = nullptr;
    QLineEdit* middleNameEdit = nullptr;
    QLineEdit* addressEdit = nullptr;
    QLineEdit* birthDateEdit = nullptr;   // YYYY-MM-DD (необязательно)
    QLineEdit* emailEdit = nullptr;       // обязательно
    QPlainTextEdit* phonesEdit = nullptr; // обязательно минимум 1 телефон, по одному в строке
};

#endif
