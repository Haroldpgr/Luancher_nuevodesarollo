#include "MainWindow.h"
#include "microsoft/MicrosoftOAuth.h"
#include "microsoft/MicrosoftVerifier.h"
#include "home/HomeWindow.h"
#include "../resources/launcher_logo_data.h"
#include <QIcon>   
#include <QPixmap>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QLabel>
#include <QLineEdit>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    stackedWidget = new QStackedWidget(this);
    setCentralWidget(stackedWidget);

    QPixmap windowIconPixmap;
    // ¡CAMBIO CLAVE AQUÍ! Usar las variables con el nuevo nombre:
    bool loadedWindowIcon = windowIconPixmap.loadFromData(launcher_logo_ico_data, launcher_logo_ico_size, "ICO");

    if (loadedWindowIcon && !windowIconPixmap.isNull()) {
        this->setWindowIcon(QIcon(windowIconPixmap));
    } else {
        qDebug() << "ERROR: No se pudo cargar el icono de la ventana desde datos binarios.";
    }

    homeWindowInstance = nullptr;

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
            background-color: #3f51b5; /* Azul/Morado principal */
            color: white;
            border: none;
            border-radius: 12px; /* Más redondeado */
            padding: 10px 20px;
            font-size: 15px;
            /* font-weight: bold; /* Opcional, antes no estaba */
            outline: none;
        }

        QPushButton:hover {
            background-color: #5c6bc0; /* Un poco más claro */
        }

        QPushButton:pressed {
            background-color: #303f9f; /* Un poco más oscuro */
        }

        QPushButton#สำคัญ { /* Botones de Cancelar/Eliminar */
            background-color: #78262f; /* Rojo oscuro, menos estridente que el anterior #e74c3c */
        }
        QPushButton#สำคัญ:hover {
            background-color: #99303d;
        }
        QPushButton#สำคัญ:pressed {
            background-color: #60101b;
        }

        QComboBox, QLineEdit {
            background-color: #2b2b3d; /* Fondo oscuro para campos de texto */
            color: white;
            border: 1px solid #3f51b5; /* Borde con color de acento */
            border-radius: 8px;
            padding: 8px; /* Ajustado de 6px a 8px */
            font-size: 14px;
        }

        QComboBox::drop-down {
            border: none;
        }

        QComboBox::down-arrow {
            image: url(:/icons/arrow_down.png); /* Mantener si el ícono existe y es adecuado */
        }

        QLabel {
            font-size: 16px; /* Ajustado de 18px a 16px */
            /* font-weight: bold; /* Quitado para que no todas las labels sean bold por defecto */
            color: #eaeaea; /* Un blanco un poco menos brillante que 'white' */
            margin-bottom: 8px; /* Ajustado de 10px */
        }

        QLabel#titleLabel { /* Estilo para títulos principales */
            font-size: 22px; /* Ajustado de 24px */
            font-weight: bold;
            color: #ffffff;
            margin-bottom: 15px;
        }

        QStackedWidget {
            background-color: transparent; /* Importante para que el gradiente del QWidget se vea */
        }

        QFrame#containerFrame {
            background-color: #2a2a40; /* Fondo de contenedor, similar al stop1 del gradiente */
            border-radius: 8px;
        }

        QLineEdit::placeholder { /* Color del placeholder */
            color: #777790; /* Un gris azulado/morado claro */
        }
    )");
}

MainWindow::~MainWindow() {
    // Widgets owned by stackedWidget are automatically deleted
}

void MainWindow::setupMainPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Bienvenido a Darkyva Launcher", this);
    title->setObjectName("titleLabel"); // Aplicar estilo de título
    title->setAlignment(Qt::AlignCenter);

    QPushButton *addAccountBtn = new QPushButton("Ingresar nueva cuenta", this);
    QPushButton *selectAccountBtn = new QPushButton("Iniciar Sesión", this);

    layout->addWidget(title);
    layout->addSpacing(20);
    layout->addWidget(addAccountBtn);
    layout->addSpacing(10);
    layout->addWidget(selectAccountBtn);

    connect(addAccountBtn, &QPushButton::clicked, this, [this]() {
        stackedWidget->setCurrentIndex(1);
    });

    connect(selectAccountBtn, &QPushButton::clicked, this, &MainWindow::showAccountSelectPage);

    stackedWidget->addWidget(page); // Index 0
}

void MainWindow::setupLoginTypePage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Selecciona el tipo de cuenta", this);
    title->setObjectName("titleLabel"); // Aplicar estilo de título
    title->setAlignment(Qt::AlignCenter);

    QPushButton *msBtn = new QPushButton("Iniciar sesión con Microsoft", this);
    QPushButton *npBtn = new QPushButton("Crear cuenta No Premium", this);
    QPushButton *backBtn = new QPushButton("Cancelar", this);
    backBtn->setObjectName("สำคัญ"); // Estilo de botón importante (rojo)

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

    stackedWidget->addWidget(page); // Index 1
}

void MainWindow::setupNoPremiumLoginPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Crear Cuenta No Premium", this);
    title->setObjectName("titleLabel"); // Aplicar estilo de título
    title->setAlignment(Qt::AlignCenter);

    accountComboBox = new QComboBox(this);
    accountComboBox->setEditable(true);
    accountComboBox->setPlaceholderText("Ingresa tu nombre de usuario"); // Placeholder

    QPushButton *loginBtn = new QPushButton("Crear e Iniciar Sesión", this);
    QPushButton *backBtn = new QPushButton("Cancelar", this);
    backBtn->setObjectName("สำคัญ"); // Estilo de botón importante (rojo)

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

    stackedWidget->addWidget(page); // Index 2
}

void MainWindow::setupAccountSelectPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Cuentas guardadas", this);
    title->setObjectName("titleLabel"); // Aplicar estilo de título
    title->setAlignment(Qt::AlignCenter);

    savedAccountsCombo = new QComboBox(this);
    savedAccountsCombo->setEditable(false);

    QPushButton *selectBtn = new QPushButton("Seleccionar cuenta", this);
    QPushButton *deleteBtn = new QPushButton("Eliminar cuenta", this);
    deleteBtn->setObjectName("สำคัญ"); // Estilo de botón importante (rojo)
    QPushButton *backBtn = new QPushButton("Cancelar", this);
    backBtn->setObjectName("สำคัญ"); // Estilo de botón importante (rojo)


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

    stackedWidget->addWidget(page); // Index 3
}

void MainWindow::showAccountSelectPage() {
    updateSavedAccountsCombo();
    stackedWidget->setCurrentIndex(3);
}

void MainWindow::onMicrosoftLogin() {
    MicrosoftOAuth *oauth = new MicrosoftOAuth(this);
    connect(oauth, &MicrosoftOAuth::accessTokenReceived, this, [this, oauth](const QString &accessToken) {
        MicrosoftVerifier *verifier = new MicrosoftVerifier(this);
        connect(verifier, &MicrosoftVerifier::verificationResult, this, [this, verifier, oauth](bool ownsMinecraft) {
            if (ownsMinecraft) {
                // TODO: Obtener el nombre de usuario real de Microsoft aquí
                Account acc{"UsuarioMicrosoft", true};
                onAccountReady(acc);
            } else {
                QMessageBox::warning(this, "Cuenta no válida", "Esta cuenta no posee Minecraft.");
            }
            verifier->deleteLater();
            oauth->deleteLater();
        });
        verifier->verifyOwnership(accessToken);
    });
    connect(oauth, &MicrosoftOAuth::errorOccurred, this, [oauth](const QString &err) {
        QMessageBox::critical(nullptr, "Error OAuth", err);
        oauth->deleteLater();
    });
    oauth->startLogin();
}

void MainWindow::onAccountReady(const Account &account) {
    currentAccount = account;
    saveAccount(account);

    if (homeWindowInstance) {
        stackedWidget->removeWidget(homeWindowInstance);
        homeWindowInstance->deleteLater();
        homeWindowInstance = nullptr;
    }

    homeWindowInstance = new HomeWindow(currentAccount, this);

    connect(homeWindowInstance, &HomeWindow::goBackToMainWindow,
            this, &MainWindow::showHomePageFromHomeWindow);

    stackedWidget->addWidget(homeWindowInstance);
    stackedWidget->setCurrentWidget(homeWindowInstance);

    resize(1100, 650);
    setWindowTitle("Darkyva Studio - Inicio");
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

void MainWindow::showHomePageFromHomeWindow() {
    stackedWidget->setCurrentIndex(3); // Go back to the AccountSelectPage
    setWindowTitle("Darkyva - Selección de cuenta");
    resize(500, 300);
}