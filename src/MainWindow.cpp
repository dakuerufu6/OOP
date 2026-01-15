#include "../include/MainWindow.h"
#include "../include/ContactDialog.h"

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>


AllColumnsFilterProxyModel::AllColumnsFilterProxyModel(QObject* parent)
    : QSortFilterProxyModel(parent)
{
    setFilterCaseSensitivity(Qt::CaseInsensitive);
    setSortCaseSensitivity(Qt::CaseInsensitive);
}

bool AllColumnsFilterProxyModel::filterAcceptsRow(int source_row, const QModelIndex& source_parent) const
{
    if (filterRegularExpression().pattern().isEmpty())
        return true;

    const int cols = sourceModel()->columnCount(source_parent);
    for (int c = 0; c < cols; ++c) {
        QModelIndex idx = sourceModel()->index(source_row, c, source_parent);
        QString cell = sourceModel()->data(idx, Qt::DisplayRole).toString();
        if (cell.contains(filterRegularExpression()))
            return true;
    }
    return false;
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , manager("data/phonebook.txt")
{
    buildUi();
    loadFromManagerToModel();
}

void MainWindow::buildUi()
{
    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout* root = new QVBoxLayout(central);

    // Верхняя панель: поиск + хранилище
    QHBoxLayout* top = new QHBoxLayout();

    searchEdit = new QLineEdit();
    searchEdit->setPlaceholderText("Поиск по всему содержимому...");
    top->addWidget(searchEdit, 1);

    storageCombo = new QComboBox();
    storageCombo->addItem("Файл (data/phonebook.txt)", (int)StorageBackend::File);
    storageCombo->addItem("PostgreSQL", (int)StorageBackend::Postgres);
    top->addWidget(storageCombo);

    dbSettingsBtn = new QPushButton("Настройки БД...");
    top->addWidget(dbSettingsBtn);

    root->addLayout(top);

    // Таблица
    tableView = new QTableView();
    model = new QStandardItemModel(this);

    model->setColumnCount(7);
    model->setHeaderData(0, Qt::Horizontal, "Имя");
    model->setHeaderData(1, Qt::Horizontal, "Фамилия");
    model->setHeaderData(2, Qt::Horizontal, "Отчество");
    model->setHeaderData(3, Qt::Horizontal, "Адрес");
    model->setHeaderData(4, Qt::Horizontal, "Дата рождения");
    model->setHeaderData(5, Qt::Horizontal, "Email");
    model->setHeaderData(6, Qt::Horizontal, "Телефоны");

    proxy = new AllColumnsFilterProxyModel(this);
    proxy->setSourceModel(model);

    tableView->setModel(proxy);
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView->horizontalHeader()->setStretchLastSection(true);
    tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tableView->setSortingEnabled(true); // сортировка по клику на заголовок

    root->addWidget(tableView);

    // Нижняя панель: кнопки + сортировка
    QHBoxLayout* bottom = new QHBoxLayout();

    addBtn = new QPushButton("Добавить");
    editBtn = new QPushButton("Редактировать");
    delBtn = new QPushButton("Удалить");

    bottom->addWidget(addBtn);
    bottom->addWidget(editBtn);
    bottom->addWidget(delBtn);

    bottom->addStretch(1);

    sortColumnCombo = new QComboBox();
    sortColumnCombo->addItem("Имя", 0);
    sortColumnCombo->addItem("Фамилия", 1);
    sortColumnCombo->addItem("Отчество", 2);
    sortColumnCombo->addItem("Адрес", 3);
    sortColumnCombo->addItem("Дата рождения", 4);
    sortColumnCombo->addItem("Email", 5);
    sortColumnCombo->addItem("Телефоны", 6);

    sortOrderCombo = new QComboBox();
    sortOrderCombo->addItem("По возрастанию", (int)Qt::AscendingOrder);
    sortOrderCombo->addItem("По убыванию", (int)Qt::DescendingOrder);

    sortBtn = new QPushButton("Сортировать");

    bottom->addWidget(sortColumnCombo);
    bottom->addWidget(sortOrderCombo);
    bottom->addWidget(sortBtn);

    root->addLayout(bottom);

    setWindowTitle("Телефонная книга (Qt)");
    resize(1100, 600);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEdit);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::onDelete);
    connect(searchEdit, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);
    connect(sortBtn, &QPushButton::clicked, this, &MainWindow::onSortRequested);
    connect(storageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onStorageChanged);
    connect(dbSettingsBtn, &QPushButton::clicked, this, &MainWindow::onDbSettings);

}

void MainWindow::loadFromManagerToModel()
{
    model->removeRows(0, model->rowCount());

    const auto contacts = manager.getAllContacts();
    model->setRowCount((int)contacts.size());

    for (int r = 0; r < (int)contacts.size(); ++r) {
        const auto& c = contacts[r];

        const QString phones = QString::fromStdString([&]{
            const auto p = c.getPhoneNumbers();
            std::string s;
            for (size_t i = 0; i < p.size(); ++i) {
                s += p[i];
                if (i + 1 < p.size()) s += ", ";
            }
            return s;
        }());

        model->setData(model->index(r, 0), QString::fromStdString(c.getFirstName()));
        model->setData(model->index(r, 1), QString::fromStdString(c.getLastName()));
        model->setData(model->index(r, 2), QString::fromStdString(c.getMiddleName()));
        model->setData(model->index(r, 3), QString::fromStdString(c.getHomeAddress()));
        model->setData(model->index(r, 4), QString::fromStdString(c.getBirthDate()));
        model->setData(model->index(r, 5), QString::fromStdString(c.getEmailAddress()));
        model->setData(model->index(r, 6), phones);
    }
}

int MainWindow::selectedSourceRowOrMinusOne() const
{
    const auto sel = tableView->selectionModel()->selectedRows();
    if (sel.isEmpty())
        return -1;

    QModelIndex proxyIndex = sel.first();
    QModelIndex srcIndex = proxy->mapToSource(proxyIndex);
    return srcIndex.row();
}

void MainWindow::onSearchTextChanged(const QString& text)
{
    proxy->setFilterRegularExpression(QRegularExpression(text, QRegularExpression::CaseInsensitiveOption));
}

void MainWindow::onSortRequested()
{
    int col = sortColumnCombo->currentData().toInt();
    Qt::SortOrder order = (Qt::SortOrder)sortOrderCombo->currentData().toInt();
    tableView->sortByColumn(col, order);
}

void MainWindow::onAdd()
{
    ContactDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    PhoneBookEntry entry = dlg.toEntry();
    if (!manager.addContact(entry)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось добавить контакт (проверь данные/дубликаты).");
        return;
    }

    loadFromManagerToModel();
}

void MainWindow::onEdit()
{
    int srcRow = selectedSourceRowOrMinusOne();
    if (srcRow < 0) {
        QMessageBox::information(this, "Редактирование", "Выберите контакт в таблице.");
        return;
    }

    // берём текущие данные из модели (они в порядке manager.getAllContacts())
    ContactDialog dlg(this);
    dlg.fillFromModelRow(model, srcRow);

    if (dlg.exec() != QDialog::Accepted)
        return;

    PhoneBookEntry updated = dlg.toEntry();
    if (!manager.updateContact(srcRow, updated)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось обновить контакт (проверь данные).");
        return;
    }

    loadFromManagerToModel();
}

void MainWindow::onDelete()
{
    int srcRow = selectedSourceRowOrMinusOne();
    if (srcRow < 0) {
        QMessageBox::information(this, "Удаление", "Выберите контакт в таблице.");
        return;
    }

    auto res = QMessageBox::question(this, "Подтверждение", "Удалить выбранный контакт?");
    if (res != QMessageBox::Yes)
        return;

    if (!manager.deleteContact(srcRow)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось удалить контакт.");
        return;
    }

    loadFromManagerToModel();
}

void MainWindow::onStorageChanged(int)
{
    StorageBackend b = (StorageBackend)storageCombo->currentData().toInt();

    if (!manager.setBackend(b)) {
        QMessageBox::warning(this, "Ошибка подключения/загрузки",
                             QString::fromStdString(manager.lastError()));
        // откатим выбор в GUI обратно к текущему backend менеджера
        int want = (int)manager.backend();
        int idx = storageCombo->findData(want);
        if (idx >= 0) {
            QSignalBlocker block(storageCombo);
            storageCombo->setCurrentIndex(idx);
        }
        return;
    }

    loadFromManagerToModel();
}

void MainWindow::onDbSettings()
{
    bool ok = false;

    QString host = QInputDialog::getText(this, "Настройки БД", "Host:", QLineEdit::Normal, "localhost", &ok);
    if (!ok) return;

    int port = QInputDialog::getInt(this, "Настройки БД", "Port:", 5432, 1, 65535, 1, &ok);
    if (!ok) return;

    QString dbName = QInputDialog::getText(this, "Настройки БД", "Database:", QLineEdit::Normal, "phonebook", &ok);
    if (!ok) return;

    QString user = QInputDialog::getText(this, "Настройки БД", "User:", QLineEdit::Normal, "postgres", &ok);
    if (!ok) return;

    QString pass = QInputDialog::getText(this, "Настройки БД", "Password:", QLineEdit::Password, "", &ok);
    if (!ok) return;

    manager.configureDb(host.toStdString(), port, dbName.toStdString(), user.toStdString(), pass.toStdString());

    QMessageBox::information(this, "Готово", "Настройки БД сохранены в рамках текущего запуска приложения.\n"
                                            "Переключись на PostgreSQL, чтобы проверить подключение.");
}
