#include "ServersPageWidget.h"
#include "../home/HomeWindow.h" // Include HomeWindow header
#include <QListWidgetItem>
#include <QMessageBox> // For placeholder join action
#include <QDebug>      // For qInfo, if used
#include <QSettings>   // For loading instance settings
#include <QFile>       // For loading JSON
#include <QJsonDocument> // For parsing JSON
#include <QJsonArray>  // For parsing JSON
#include <QJsonObject> // For parsing JSON


ServersPageWidget::ServersPageWidget(HomeWindow *homeWin, QWidget *parent)
    : QWidget(parent), m_homeWindow(homeWin) {
    setupUi();
    loadServersDataFromFile();
    populateServersList();
}

ServersPageWidget::~ServersPageWidget() {}

void ServersPageWidget::setupUi() {
    mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);

    titleLabel = new QLabel("Lista de Servidores", this);
    titleLabel->setObjectName("titleLabel");
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #3f51b5; margin-bottom: 10px;");
    mainLayout->addWidget(titleLabel);

    serversListWidget = new QListWidget(this);
    serversListWidget->setObjectName("serversList");
    serversListWidget->setStyleSheet("QListWidget { background-color: #2c2f33; border-radius: 6px; } ");
    mainLayout->addWidget(serversListWidget);

    this->setLayout(mainLayout);
}

void ServersPageWidget::populateServersList() {
    serversListWidget->clear(); // Clear existing items

    if (m_allServersData.isEmpty()) {
        QListWidgetItem *emptyItem = new QListWidgetItem("No hay servidores para mostrar. Verifica servers.json.", serversListWidget);
        serversListWidget->addItem(emptyItem);
        return;
    }

    for (const ServerDisplayData &data : m_allServersData) {
        // ServerListItemWidget constructor currently takes name, desc, ip, port.
        // iconPath is stored in ServerDisplayData but not yet used by ServerListItemWidget's constructor.
        ServerListItemWidget *itemWidget = new ServerListItemWidget(
            data.name,
            data.description,
            data.ip,
            data.port,
            // data.iconPath, // Pass if ServerListItemWidget constructor is updated for it
            serversListWidget
        );
        QListWidgetItem *listItem = new QListWidgetItem(serversListWidget);
        listItem->setSizeHint(itemWidget->sizeHint());
        serversListWidget->addItem(listItem);
        serversListWidget->setItemWidget(listItem, itemWidget);

        // Re-connect the signal for each new itemWidget
        connect(itemWidget, &ServerListItemWidget::joinServerClicked, this, &ServersPageWidget::handleJoinServer);
    }
}

void ServersPageWidget::loadServersDataFromFile() {
    m_allServersData.clear();
    QFile file(":/data/servers.json"); // Path from QRC

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Couldn't open servers.json file from resources.";
        return;
    }

    QByteArray jsonData = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (doc.isNull() || !doc.isArray()) {
        qWarning() << "Failed to create QJsonDocument from servers data or it's not an array.";
        return;
    }

    QJsonArray serversArray = doc.array();
    for (const QJsonValue &value : serversArray) {
        QJsonObject serverObject = value.toObject();
        ServerDisplayData serverData; // Using the struct from ServersPageWidget.h
        serverData.name = serverObject.value("name").toString();
        serverData.description = serverObject.value("description").toString();
        serverData.ip = serverObject.value("ip").toString();
        serverData.port = serverObject.value("port").toInt(25565); // Default port if missing/invalid
        serverData.iconPath = serverObject.value("iconPath").toString();
        m_allServersData.append(serverData);
    }
    qDebug() << "Loaded" << m_allServersData.count() << "servers from JSON.";
}

void ServersPageWidget::handleJoinServer(const QString &name, const QString &ip, int port) {
    if (!m_homeWindow) {
        QMessageBox::critical(this, "Error Interno", "Referencia a HomeWindow no establecida.");
        return;
    }

    QString selectedInstanceName = m_homeWindow->getCurrentlySelectedInstanceName();

    if (selectedInstanceName.isEmpty()) {
        QMessageBox::warning(this, "Instancia no Seleccionada",
                             "Por favor, selecciona una instancia de Minecraft en la página principal (Inicio) antes de intentar unirte a un servidor.");
        return;
    }

    QSettings settings("MinimalLauncher", "Instancias");
    QString groupName = "instance_" + selectedInstanceName;
    settings.beginGroup(groupName);

    if (!settings.childKeys().isEmpty()) { // Check if instance config exists
        QString instanceGameDir = settings.value("gameDir").toString();
        QString instanceJavaPath = settings.value("javaPath").toString();
        // Load other necessary settings like JVM args, version, modloader type etc.
        // For example:
        // QString mcVersion = settings.value("version").toString();
        // QString jvmArgs = settings.value("jvmArgs").toString();
        settings.endGroup();

        qDebug() << "--- Framework de Conexión a Servidor ---";
        qDebug() << "Servidor a Unirse:";
        qDebug() << "  Nombre:" << name;
        qDebug() << "  IP:" << ip;
        qDebug() << "  Puerto:" << port;
        qDebug() << "Instancia de Minecraft Seleccionada:";
        qDebug() << "  Nombre:" << selectedInstanceName;
        qDebug() << "  Directorio:" << instanceGameDir;
        qDebug() << "  Ruta de Java (ejemplo):" << instanceJavaPath;
        // qDebug() << "  Versión MC (ejemplo):" << mcVersion;
        // qDebug() << "  Argumentos JVM (ejemplo):" << jvmArgs;
        qDebug() << "-----------------------------------------";
        qDebug() << "TODO: Implementa la lógica para iniciar Minecraft aquí.";
        qDebug() << "Debes usar la configuración de la instancia recuperada y los detalles del servidor (IP, puerto)";
        qDebug() << "para construir los argumentos de línea de comando de Minecraft, incluyendo:";
        qDebug() << "  --server" << ip << "--port" << QString::number(port);
        qDebug() << "-----------------------------------------";

        QMessageBox::information(this,
                                 "Framework: Unirse al Servidor",
                                 QString("Preparando para unirse a '%1' (%2:%3) usando la instancia '%4'.\n\n"
                                         "Desarrollador: Revisa la salida de la consola para ver los detalles de la configuración y el punto de integración.\n\n"
                                         "Aquí es donde implementarías la lógica para iniciar el proceso de Minecraft con los argumentos necesarios (ej: --server %2 --port %3).")
                                     .arg(name, ip, QString::number(port), selectedInstanceName));
    } else {
        settings.endGroup(); // Ensure group is ended even if no keys
        QMessageBox::critical(this, "Error de Instancia",
                              QString("No se pudo cargar la configuración para la instancia seleccionada: '%1'.").arg(selectedInstanceName));
         qWarning() << "Configuración no encontrada para la instancia:" << selectedInstanceName;
    }
}
