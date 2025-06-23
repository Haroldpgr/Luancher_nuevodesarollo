#include "HostingPageWidget.h"
#include <QListWidgetItem>
#include <QDesktopServices> // For opening URLs
#include <QUrl>            // For QUrl
#include <QMessageBox>     // For showing more info
#include <QSettings>       // For potential future use with QSettings
#include <QFile>           // For loading JSON
#include <QJsonDocument>   // For parsing JSON
#include <QJsonArray>      // For parsing JSON
#include <QJsonObject>     // For parsing JSON
#include <QDebug>          // For error logging

HostingPageWidget::HostingPageWidget(QWidget *parent) : QWidget(parent) {
    setupUi(); // Basic UI elements
    loadHostingDataFromFile(); // Load data into m_allHostingData
    populateHostingList(); // Populate list from m_allHostingData
}

HostingPageWidget::~HostingPageWidget() {}

void HostingPageWidget::setupUi() {
    mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);

    titleLabel = new QLabel("Recomendaciones de Hosting", this);
    titleLabel->setObjectName("titleLabel"); // Use HomeWindow's titleLabel style or define new
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #3f51b5; margin-bottom: 10px;");
    mainLayout->addWidget(titleLabel);

    hostingListWidget = new QListWidget(this);
    hostingListWidget->setObjectName("hostingList");
    hostingListWidget->setStyleSheet("QListWidget { background-color: #2c2f33; border-radius: 6px; } "); // Example style
    mainLayout->addWidget(hostingListWidget);

    this->setLayout(mainLayout);
}

void HostingPageWidget::populateHostingList() {
    hostingListWidget->clear(); // Clear existing items

    if (m_allHostingData.isEmpty()) {
        QListWidgetItem *emptyItem = new QListWidgetItem("No hay recomendaciones de hosting para mostrar.", hostingListWidget);
        // Optionally style this item to make it look like a message
        hostingListWidget->addItem(emptyItem);
        return;
    }

    for (const HostingDisplayData &data : m_allHostingData) {
        HostingListItemWidget *itemWidget = new HostingListItemWidget(
            data.name,
            data.description,
            data.logoPath,
            data.infoUrl,     // Pass infoUrl
            data.servicesUrl, // Pass servicesUrl
            hostingListWidget
        );
        QListWidgetItem *listItem = new QListWidgetItem(hostingListWidget);
        listItem->setSizeHint(itemWidget->sizeHint());
        hostingListWidget->addItem(listItem);
        hostingListWidget->setItemWidget(listItem, itemWidget);

        // Connections are still important
        connect(itemWidget, &HostingListItemWidget::viewMoreInfoClicked, this, &HostingPageWidget::handleViewMoreInfo);
        connect(itemWidget, &HostingListItemWidget::viewServicesClicked, this, &HostingPageWidget::handleViewServices);
    }
}

void HostingPageWidget::loadHostingDataFromFile() {
    m_allHostingData.clear();
    QFile file(":/data/hosting.json"); // Path from QRC

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Couldn't open hosting.json file from resources.";
        // Optionally, populate with a default error message item in populateHostingList
        return;
    }

    QByteArray jsonData = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (doc.isNull() || !doc.isArray()) {
        qWarning() << "Failed to create QJsonDocument from hosting data or it's not an array.";
        return;
    }

    QJsonArray hostingArray = doc.array();
    for (const QJsonValue &value : hostingArray) {
        QJsonObject hostObject = value.toObject();
        HostingDisplayData hostData; // Using the struct from HostingPageWidget.h
        hostData.name = hostObject.value("name").toString();
        hostData.description = hostObject.value("description").toString();
        hostData.logoPath = hostObject.value("logoPath").toString();
        hostData.infoUrl = hostObject.value("infoUrl").toString();
        hostData.servicesUrl = hostObject.value("servicesUrl").toString();
        hostData.detailedDescription = hostObject.value("detailedDescription").toString();
        m_allHostingData.append(hostData);
    }
    qDebug() << "Loaded" << m_allHostingData.count() << "hosting providers from JSON.";
}


void HostingPageWidget::handleViewMoreInfo(const QString &name, const QString &infoUrl) {
    QString detailedDesc = "No se encontró información detallada para '" + name + "'.";
    for (const auto& hostData : m_allHostingData) {
        if (hostData.name == name) {
            detailedDesc = hostData.detailedDescription;
            break;
        }
    }
    if (detailedDesc.isEmpty()){ // If detailedDescription field was empty in JSON
         detailedDesc = QString("No hay descripción detallada disponible para '%1'.\nVisita su sitio web para más detalles.").arg(name);
    }

    QMessageBox msgBox(this);
    msgBox.setWindowTitle(QString("Más sobre %1").arg(name));
    msgBox.setText(detailedDesc); // Use the fetched detailed description
    msgBox.setTextFormat(Qt::PlainText); // Assuming detailedDescription is plain text

    // The infoUrl is passed directly from the signal, which got it from HostingListItemWidget's data
    if (!infoUrl.isEmpty()) {
       QPushButton *visitButton = msgBox.addButton("Visitar Sitio Web", QMessageBox::ActionRole);
       // No need to capture infoUrl again if it's passed as parameter
       connect(visitButton, &QPushButton::clicked, [infoUrl](){ QDesktopServices::openUrl(QUrl(infoUrl)); });
    }
    msgBox.addButton("Cerrar", QMessageBox::AcceptRole);
    msgBox.exec();
}

void HostingPageWidget::handleViewServices(const QString &name, const QString &servicesUrl) {
    if (!servicesUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(servicesUrl));
    } else {
        QMessageBox::information(this, "URL no disponible", QString("No hay una URL de servicios especificada para %1.").arg(name));
    }
}
