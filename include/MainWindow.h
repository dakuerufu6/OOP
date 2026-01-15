#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLineEdit>
#include <QTableView>
#include <QPushButton>
#include <QComboBox>
#include <QStandardItemModel>
#include <QSortFilterProxyModel>

#include "PhoneBookManager.h"

class AllColumnsFilterProxyModel : public QSortFilterProxyModel {
    Q_OBJECT
public:
    explicit AllColumnsFilterProxyModel(QObject* parent = nullptr);

protected:
    bool filterAcceptsRow(int source_row, const QModelIndex& source_parent) const override;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void onSearchTextChanged(const QString& text);
    void onSortRequested();
    void onStorageChanged(int idx);
    void onDbSettings();


private:
    void buildUi();
    void loadFromManagerToModel();
    int selectedSourceRowOrMinusOne() const;

private:
    PhoneBookManager manager;

    QLineEdit* searchEdit = nullptr;

    QTableView* tableView = nullptr;
    QStandardItemModel* model = nullptr;
    AllColumnsFilterProxyModel* proxy = nullptr;

    QPushButton* addBtn = nullptr;
    QPushButton* editBtn = nullptr;
    QPushButton* delBtn = nullptr;

    QComboBox* sortColumnCombo = nullptr;
    QComboBox* sortOrderCombo = nullptr;
    QPushButton* sortBtn = nullptr;

    QComboBox* storageCombo = nullptr;
    QPushButton* dbSettingsBtn = nullptr;

};

#endif
