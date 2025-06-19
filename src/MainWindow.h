#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QComboBox>
#include "Account.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    QStackedWidget *stackedWidget;
    QComboBox *accountComboBox;         // Editable - para crear nuevas cuentas
    QComboBox *savedAccountsCombo;      // No editable - para mostrar cuentas guardadas

    Account currentAccount;

    void setupMainPage();
    void setupLoginTypePage();
    void setupNoPremiumLoginPage();
    void setupAccountSelectPage();

    void updateSavedAccountsCombo();
    void updateAccountComboBox();

    void onMicrosoftLogin();
    void onAccountReady(const Account &account);
    QList<Account> loadAccounts();
    void saveAccount(const Account &account);
    void saveAccounts(const QList<Account> &accounts);
    void deleteAccount(const QString &username);

private slots:
    void showAccountSelectPage();
};

#endif // MAINWINDOW_H
