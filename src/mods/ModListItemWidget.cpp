#include "ModListItemWidget.h"
#include <QPixmap> // For placeholder icon
#include <QDebug>  // For logging
#include <QMessageBox> // Added for QMessageBox

ModListItemWidget::ModListItemWidget(const QString &modName,
                                   const QString &modDescription,
                                   const QString &viewMoreUrl,
                                   QWidget *parent)
    : QWidget(parent),
      m_modName(modName),
      m_modDescription(modDescription),
      m_viewMoreUrl(viewMoreUrl) {
    setupUi();
    connect(viewMoreBtn, &QPushButton::clicked, this, &ModListItemWidget::onViewMoreClicked);
    connect(installBtn, &QPushButton::clicked, this, &ModListItemWidget::onInstallClicked);
    connect(uninstallBtn, &QPushButton::clicked, this, &ModListItemWidget::onUninstallClicked);
}

ModListItemWidget::~ModListItemWidget() {
    // Destructor
}

void ModListItemWidget::setupUi() {
    mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // Icon (Placeholder)
    modIconLabel = new QLabel(this);
    QPixmap placeholderIcon(64, 64); // Create a 64x64 placeholder
    placeholderIcon.fill(Qt::gray); // Fill with gray
    modIconLabel->setPixmap(placeholderIcon.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation)); // Scaled down a bit
    modIconLabel->setFixedSize(48, 48);
    mainLayout->addWidget(modIconLabel);

    // Text Layout (Name and Description)
    textLayout = new QVBoxLayout();
    textLayout->setSpacing(5);

    modNameLabel = new QLabel(m_modName, this);
    modNameLabel->setStyleSheet("font-size: 16px; font-weight: bold;");

    modDescriptionLabel = new QLabel(m_modDescription, this);
    modDescriptionLabel->setWordWrap(true);
    modDescriptionLabel->setStyleSheet("font-size: 12px; color: #b0b0b0;");

    textLayout->addWidget(modNameLabel);
    textLayout->addWidget(modDescriptionLabel);
    textLayout->addStretch(); // Push text to top if description is short

    mainLayout->addLayout(textLayout, 1); // Text layout takes more space

    // Buttons Layout (View More, Install, Uninstall)
    buttonsLayout = new QVBoxLayout();
    buttonsLayout->setSpacing(5);
    buttonsLayout->setAlignment(Qt::AlignTop); // Align buttons to the top of their space


    viewMoreBtn = new QPushButton("Ver Más", this);
    // Styling for viewMoreBtn can be inherited or set here if specific
    // viewMoreBtn->setStyleSheet("padding: 5px 10px;");

    // Placeholders for Install/Uninstall buttons - to be fully implemented in next step
    installBtn = new QPushButton("Instalar", this);
    // installBtn->setProperty("isPlaceholder", true); // No longer placeholder
    installBtn->setEnabled(true);

    uninstallBtn = new QPushButton("Desinstalar", this);
    // uninstallBtn->setProperty("isPlaceholder", true); // No longer placeholder
    uninstallBtn->setEnabled(true);


    buttonsLayout->addWidget(viewMoreBtn);
    buttonsLayout->addWidget(installBtn);
    buttonsLayout->addWidget(uninstallBtn);
    buttonsLayout->addStretch(); // Push buttons to top

    mainLayout->addLayout(buttonsLayout);

    this->setLayout(mainLayout);
    // Adjust overall widget height if necessary, or let it be dynamic
    // setMinimumHeight(80); // Example minimum height
}

void ModListItemWidget::onViewMoreClicked() {
    if (!m_viewMoreUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(m_viewMoreUrl));
    } else {
        qDebug() << "No URL provided for 'View More' for mod:" << m_modName;
        // Optionally, show a QMessageBox to the user
    }
}

void ModListItemWidget::onInstallClicked() {
    QString infoText = QString("Para instalar '%1', por favor visita su página web y sigue las instrucciones de instalación manual.\n\n")
                           .arg(m_modName);
    if (!m_viewMoreUrl.isEmpty()) {
        infoText.append(QString("Puedes encontrar la página del mod aquí: <a href=\"%1\">%1</a>").arg(m_viewMoreUrl));
    } else {
        infoText.append("La página del mod no fue especificada.");
    }

    QMessageBox msgBox(this);
    msgBox.setWindowTitle(QString("Instalar %1").arg(m_modName));
    msgBox.setTextFormat(Qt::RichText); // Allow links if m_viewMoreUrl is a clickable link
    msgBox.setText(infoText);
    msgBox.setIcon(QMessageBox::Information);

    QPushButton *openUrlButton = nullptr;
    if (!m_viewMoreUrl.isEmpty()) {
        openUrlButton = msgBox.addButton("Abrir Página del Mod", QMessageBox::ActionRole);
    }
    msgBox.addButton("OK", QMessageBox::AcceptRole);

    msgBox.exec();

    if (openUrlButton && msgBox.clickedButton() == openUrlButton) {
        QDesktopServices::openUrl(QUrl(m_viewMoreUrl));
    }
}

void ModListItemWidget::onUninstallClicked() {
    QMessageBox::information(this,
                             QString("Desinstalar %1").arg(m_modName),
                             QString("La gestión automática de mods (incluida la desinstalación) aún no está implementada en esta versión del launcher.\n\n"
                                     "Para desinstalar '%1', por favor, elimina manualmente sus archivos de la carpeta 'mods' dentro del directorio de la instancia del juego correspondiente.")
                                 .arg(m_modName));
}
