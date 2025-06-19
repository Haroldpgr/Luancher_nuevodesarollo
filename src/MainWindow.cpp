#include "MainWindow.h"
#include "microsoft/MicrosoftOAuth.h"
#include "microsoft/MicrosoftVerifier.h"
#include "home/HomeWindow.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    stackedWidget = new QStackedWidget(this);
    setCentralWidget(stackedWidget);

    setupMainPage();
    setupLoginTypePage();
    setupNoPremiumLoginPage();
    setupAccountSelectPage();

    setWindowTitle("Darkyva - Selección de cuenta");
    resize(500, 300);

    setStyleSheet(R"(
        QWidget {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #1e1e2f, stop:1 #2a2a40);
            color: white;
            font-family: 'Segoe UI';
        }

        QPushButton {
            background-color: #3f51b5;
            color: white;
            border: none;
            border-radius: 12px;
            padding: 10px 20px;
            font-size: 15px;
        }

        QPushButton:hover {
            background-color: #5c6bc0;
        }

        QPushButton:pressed {
            background-color: #303f9f;
        }

        QComboBox, QLineEdit {
            background-color: #2b2b3d;
            color: white;
            border-radius: 8px;
            padding: 6px;
        }

        QLabel {
            font-size: 18px;
            font-weight: bold;
            margin-bottom: 10px;
        }
    )");
}

MainWindow::~MainWindow() {}

void MainWindow::setupMainPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Bienvenido a Darkyva Launcher", this);
    title->setAlignment(Qt::AlignCenter);

    QPushButton *addAccountBtn = new QPushButton("Ingresar nueva cuenta", this);
    QPushButton *selectAccountBtn = new QPushButton("Inicar Sesión", this);

    layout->addWidget(title);
    layout->addSpacing(20);
    layout->addWidget(addAccountBtn);
    layout->addSpacing(10);
    layout->addWidget(selectAccountBtn);

    connect(addAccountBtn, &QPushButton::clicked, this, [this]() {
        stackedWidget->setCurrentIndex(1);
    });

    connect(selectAccountBtn, &QPushButton::clicked, this, &MainWindow::showAccountSelectPage);

    stackedWidget->addWidget(page);
}

void MainWindow::setupLoginTypePage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Selecciona el tipo de cuenta", this);
    title->setAlignment(Qt::AlignCenter);

    QPushButton *msBtn = new QPushButton("Iniciar sesión con Microsoft", this);
    QPushButton *npBtn = new QPushButton("Crear cuenta No Premium", this);
    QPushButton *backBtn = new QPushButton("Cancelar", this);

    layout->addWidget(title);
    layout->addSpacing(20);
    layout->addWidget(msBtn);
    layout->addWidget(npBtn);
    layout->addSpacing(10);
    layout->addWidget(backBtn);

    connect(msBtn, &QPushButton::clicked, this, &MainWindow::onMicrosoftLogin);
    connect(npBtn, &QPushButton::clicked, this, [this]() {
        accountComboBox->clear();
        stackedWidget->setCurrentIndex(2);
    });
    connect(backBtn, &QPushButton::clicked, this, [this]() {
        stackedWidget->setCurrentIndex(0);
    });

    stackedWidget->addWidget(page);
}

void MainWindow::setupNoPremiumLoginPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Crear Cuenta No Premium", this);
    title->setAlignment(Qt::AlignCenter);

    accountComboBox = new QComboBox(this);
    accountComboBox->setEditable(true);
    accountComboBox->clear();

    QPushButton *loginBtn = new QPushButton("Crear e Iniciar Sesión", this);
    QPushButton *backBtn = new QPushButton("Cancelar", this);

    layout->addWidget(title);
    layout->addSpacing(10);
    layout->addWidget(accountComboBox);
    layout->addSpacing(10);
    layout->addWidget(loginBtn);
    layout->addWidget(backBtn);

    connect(loginBtn, &QPushButton::clicked, this, [this]() {
        QString username = accountComboBox->currentText().trimmed();

        if (username.isEmpty()) {
            QMessageBox::warning(this, "Error", "Debes ingresar un nombre de usuario.");
            return;
        }

        QList<Account> accounts = loadAccounts();

        for (const Account &acc : accounts) {
            if (acc.username == username && !acc.isPremium) {
                QMessageBox::warning(this, "Error", "Esta cuenta ya está registrada.");
                return;
            }
        }

        int nonPremiumCount = 0;
        for (const Account &acc : accounts) {
            if (!acc.isPremium) nonPremiumCount++;
        }

        if (nonPremiumCount >= 3) {
            QMessageBox::warning(this, "Límite alcanzado", "Solo puedes tener 3 cuentas No Premium guardadas.");
            return;
        }

        Account newAccount{username, false};
        accounts.append(newAccount);
        saveAccounts(accounts);

        onAccountReady(newAccount);
    });

    connect(backBtn, &QPushButton::clicked, this, [this]() {
        stackedWidget->setCurrentIndex(1);
    });

    stackedWidget->addWidget(page);
}

void MainWindow::setupAccountSelectPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Cuentas guardadas", this);
    title->setAlignment(Qt::AlignCenter);

    savedAccountsCombo = new QComboBox(this);
    savedAccountsCombo->setEditable(false);

    QPushButton *selectBtn = new QPushButton("Seleccionar cuenta", this);
    QPushButton *deleteBtn = new QPushButton("Eliminar cuenta", this);
    QPushButton *backBtn = new QPushButton("Cancelar", this);

    layout->addWidget(title);
    layout->addSpacing(10);
    layout->addWidget(savedAccountsCombo);
    layout->addWidget(selectBtn);
    layout->addWidget(deleteBtn);
    layout->addWidget(backBtn);

    connect(selectBtn, &QPushButton::clicked, this, [this]() {
        int index = savedAccountsCombo->currentIndex();
        QList<Account> accounts = loadAccounts();
        if (index >= 0 && index < accounts.size()) {
            onAccountReady(accounts[index]);
        }
    });

    connect(deleteBtn, &QPushButton::clicked, this, [this]() {
        int index = savedAccountsCombo->currentIndex();
        if (index < 0) return;

        QString userToDelete = savedAccountsCombo->currentText().split(" (").first();

        int confirm = QMessageBox::question(this, "Confirmar", "¿Estás seguro de eliminar esta cuenta?");
        if (confirm == QMessageBox::Yes) {
            deleteAccount(userToDelete);
            updateSavedAccountsCombo();
            updateAccountComboBox();
        }
    });

    connect(backBtn, &QPushButton::clicked, this, [this]() {
        stackedWidget->setCurrentIndex(0);
    });

    stackedWidget->addWidget(page);
}

void MainWindow::showAccountSelectPage() {
    updateSavedAccountsCombo();
    stackedWidget->setCurrentIndex(3);
}

void MainWindow::onMicrosoftLogin() {
    MicrosoftOAuth *oauth = new MicrosoftOAuth(this);
    connect(oauth, &MicrosoftOAuth::accessTokenReceived, this, [this](const QString &accessToken) {
        MicrosoftVerifier *verifier = new MicrosoftVerifier(this);
        connect(verifier, &MicrosoftVerifier::verificationResult, this, [this](bool ownsMinecraft) {
            if (ownsMinecraft) {
                Account acc{"UsuarioMicrosoft", true};
                onAccountReady(acc);
            } else {
                QMessageBox::warning(this, "Cuenta no válida", "Esta cuenta no posee Minecraft.");
            }
        });
        verifier->verifyOwnership(accessToken);
    });
    connect(oauth, &MicrosoftOAuth::errorOccurred, this, [](const QString &err) {
        QMessageBox::critical(nullptr, "Error OAuth", err);
    });
    oauth->startLogin();
}

void MainWindow::onAccountReady(const Account &account) {
    currentAccount = account;
    saveAccount(account);
    HomeWindow *home = new HomeWindow(currentAccount, nullptr);
    home->show();
    this->close();
}

QList<Account> MainWindow::loadAccounts() {
    QList<Account> accounts;
    QFile file("accounts.json");
    if (file.open(QIODevice::ReadOnly)) {
        QJsonArray array = QJsonDocument::fromJson(file.readAll()).array();
        for (const QJsonValue &val : array) {
            QJsonObject obj = val.toObject();
            accounts.append({obj["username"].toString(), obj["isPremium"].toBool()});
        }
        file.close();
    }
    return accounts;
}

void MainWindow::saveAccount(const Account &account) {
    QList<Account> accounts = loadAccounts();
    for (const Account &acc : accounts)
        if (acc.username == account.username && acc.isPremium == account.isPremium)
            return;

    accounts.append(account);
    saveAccounts(accounts);
}

void MainWindow::saveAccounts(const QList<Account> &accounts) {
    QJsonArray array;
    for (const Account &acc : accounts) {
        QJsonObject obj;
        obj["username"] = acc.username;
        obj["isPremium"] = acc.isPremium;
        array.append(obj);
    }

    QFile file("accounts.json");
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(array).toJson());
        file.close();
    }
}

void MainWindow::deleteAccount(const QString &username) {
    QList<Account> accounts = loadAccounts();
    QList<Account> updated;

    for (const Account &acc : accounts) {
        if (acc.username != username || acc.isPremium)
            updated.append(acc);
    }

    saveAccounts(updated);
}

void MainWindow::updateSavedAccountsCombo() {
    savedAccountsCombo->clear();
    QList<Account> accounts = loadAccounts();
    for (const Account &acc : accounts) {
        if (!acc.isPremium)
            savedAccountsCombo->addItem(acc.username + " (No Premium)");
    }
}

void MainWindow::updateAccountComboBox() {
    accountComboBox->clear();
}