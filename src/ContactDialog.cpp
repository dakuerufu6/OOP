#include "ContactDialog.h"
#include "ContactValidator.h"

#include <QFormLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QMessageBox>

#include <vector>
#include <string>

static std::vector<std::string> splitPhonesLinesUtf8(const QString& text)
{
    std::vector<std::string> out;

    const auto lines = text.split('\n', Qt::KeepEmptyParts);
    for (const auto& l : lines) {
        QString trimmed = l.trimmed();
        if (!trimmed.isEmpty()) {
            out.push_back(trimmed.toUtf8().constData()); // UTF-8
        }
    }

    return out;
}

ContactDialog::ContactDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Контакт"));
    setModal(true);
    resize(520, 420);

    QFormLayout* form = new QFormLayout(this);

    firstNameEdit = new QLineEdit();
    lastNameEdit = new QLineEdit();
    middleNameEdit = new QLineEdit();
    addressEdit = new QLineEdit();
    birthDateEdit = new QLineEdit();
    emailEdit = new QLineEdit();
    phonesEdit = new QPlainTextEdit();

    firstNameEdit->setPlaceholderText(tr("Обязательно"));
    lastNameEdit->setPlaceholderText(tr("Обязательно"));
    emailEdit->setPlaceholderText(tr("Обязательно"));

    birthDateEdit->setPlaceholderText(tr("YYYY-MM-DD (необязательно)"));
    phonesEdit->setPlaceholderText(tr("Обязательно: минимум один номер.\nОдин номер в строке"));

    form->addRow(tr("Имя *"), firstNameEdit);
    form->addRow(tr("Фамилия *"), lastNameEdit);
    form->addRow(tr("Отчество"), middleNameEdit);
    form->addRow(tr("Адрес"), addressEdit);
    form->addRow(tr("Дата рождения"), birthDateEdit);
    form->addRow(tr("Email *"), emailEdit);
    form->addRow(tr("Телефоны *"), phonesEdit);

    QDialogButtonBox* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    box->button(QDialogButtonBox::Ok)->setText(tr("ОК"));
    box->button(QDialogButtonBox::Cancel)->setText(tr("Отмена"));
    form->addRow(box);

    connect(box, &QDialogButtonBox::accepted, this, &ContactDialog::onAccept);
    connect(box, &QDialogButtonBox::rejected, this, &ContactDialog::reject);
}

void ContactDialog::fillFromModelRow(const QStandardItemModel* model, int row)
{
    firstNameEdit->setText(model->data(model->index(row, 0)).toString());
    lastNameEdit->setText(model->data(model->index(row, 1)).toString());
    middleNameEdit->setText(model->data(model->index(row, 2)).toString());
    addressEdit->setText(model->data(model->index(row, 3)).toString());
    birthDateEdit->setText(model->data(model->index(row, 4)).toString());
    emailEdit->setText(model->data(model->index(row, 5)).toString());

    QString phones = model->data(model->index(row, 6)).toString();
    QStringList parts = phones.split(',', Qt::SkipEmptyParts);
    for (QString& p : parts) p = p.trimmed();
    phonesEdit->setPlainText(parts.join("\n"));
}

void ContactDialog::onAccept()
{
    const QString firstName = firstNameEdit->text().trimmed();
    const QString lastName  = lastNameEdit->text().trimmed();
    const QString middle    = middleNameEdit->text().trimmed();
    const QString birth     = birthDateEdit->text().trimmed();
    const QString email     = emailEdit->text().trimmed();

    // Обязательные поля: имя, фамилия, email, минимум 1 телефон
    if (firstName.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Поле «Имя» обязательно для заполнения."));
        return;
    }
    if (lastName.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Поле «Фамилия» обязательно для заполнения."));
        return;
    }
    if (email.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Поле «Email» обязательно для заполнения."));
        return;
    }

    const auto phones = splitPhonesLinesUtf8(phonesEdit->toPlainText());
    if (phones.empty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Нужно указать минимум один номер телефона."));
        return;
    }

    // Валидация — строго через ContactValidator, показываем errorMessage из него
    {
        auto r = ContactValidator::validateName(firstName.toUtf8().constData());
        if (!r.isValid) { QMessageBox::warning(this, tr("Ошибка"), QString::fromUtf8(r.errorMessage.c_str())); return; }
    }
    {
        auto r = ContactValidator::validateName(lastName.toUtf8().constData());
        if (!r.isValid) { QMessageBox::warning(this, tr("Ошибка"), QString::fromUtf8(r.errorMessage.c_str())); return; }
    }

    if (!middle.isEmpty()) {
        auto r = ContactValidator::validateName(middle.toUtf8().constData());
        if (!r.isValid) { QMessageBox::warning(this, tr("Ошибка"), QString::fromUtf8(r.errorMessage.c_str())); return; }
    }

    if (!birth.isEmpty()) {
        auto r = ContactValidator::validateDate(birth.toUtf8().constData());
        if (!r.isValid) { QMessageBox::warning(this, tr("Ошибка"), QString::fromUtf8(r.errorMessage.c_str())); return; }
    }

    {
        auto r = ContactValidator::validateEmail(email.toUtf8().constData());
        if (!r.isValid) { QMessageBox::warning(this, tr("Ошибка"), QString::fromUtf8(r.errorMessage.c_str())); return; }
    }

    for (const auto& ph : phones) {
        auto r = ContactValidator::validatePhone(ph);
        if (!r.isValid) { QMessageBox::warning(this, tr("Ошибка"), QString::fromUtf8(r.errorMessage.c_str())); return; }
    }

    accept();
}

PhoneBookEntry ContactDialog::toEntry() const
{
    PhoneBookEntry e(
        firstNameEdit->text().trimmed().toUtf8().constData(),
        lastNameEdit->text().trimmed().toUtf8().constData(),
        middleNameEdit->text().trimmed().toUtf8().constData(),
        addressEdit->text().trimmed().toUtf8().constData(),
        birthDateEdit->text().trimmed().toUtf8().constData(),
        emailEdit->text().trimmed().toUtf8().constData()
    );

    const auto phones = splitPhonesLinesUtf8(phonesEdit->toPlainText());
    for (const auto& ph : phones) {
        e.addPhoneNumber(ph);
    }
    return e;
}
