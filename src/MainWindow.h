#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QComboBox>
#include "Account.h"
#include "home/HomeWindow.h" // ¡Asegúrate de incluir HomeWindow.h aquí!

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    QStackedWidget *stackedWidget;
    QComboBox *accountComboBox;        // Editable - para crear nuevas cuentas
    QComboBox *savedAccountsCombo;     // No editable - para mostrar cuentas guardadas

    Account currentAccount;
    HomeWindow *homeWindowInstance = nullptr; // Agrega una instancia de HomeWindow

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
    void showHomePageFromHomeWindow(); // ¡Nuevo slot para manejar el regreso!
};

#endif // MAINWINDOW_H