#include "InstanceWidget.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QIcon>
#include <QDebug>
#include <QMessageBox>
#include "../resources/settings_data.h"

// Constructor corregido
InstanceWidget::InstanceWidget(const QString &name, QWidget *parent)
    : QWidget(parent), m_instanceName(name)  // Inicializar m_instanceName
{
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 2, 8, 2);

    QString iconPath = ":/icons/minecraft.svg";
    if (m_instanceName.compare("forge", Qt::CaseInsensitive) == 0)  // Usar m_instanceName
        iconPath = ":/icons/forge.svg";
    else if (m_instanceName.compare("server", Qt::CaseInsensitive) == 0)  // Usar m_instanceName
        iconPath = ":/icons/server.svg";

    QLabel *iconLabel = new QLabel(this);
    QPixmap pix(iconPath);
    if (!pix.isNull()) {
        iconLabel->setPixmap(pix.scaled(20, 20, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        qDebug() << "Failed to load icon:" << iconPath;
        iconLabel->setText("X"); // Indicador visual de error
    }
    layout->addWidget(iconLabel);

    QLabel *label = new QLabel(m_instanceName, this);  // Usar m_instanceName
    label->setStyleSheet("color: #eaeaea; font-size: 15px;");
    layout->addWidget(label);

    layout->addStretch();

    settingsBtn = new QPushButton(this);

    // Cargar el icono de settings desde los datos binarios
    QPixmap pixmapSettings;
    bool loadedSettings = pixmapSettings.loadFromData(settings_png_data, settings_png_size, "PNG");

    if (loadedSettings && !pixmapSettings.isNull()) {
        settingsBtn->setIcon(QIcon(pixmapSettings));
    } else {
        qDebug() << "ERROR: Failed to load settings icon from binary data!";
        settingsBtn->setText("..."); // Fallback visual
    }

    settingsBtn->setFlat(true);
    settingsBtn->setFixedSize(24, 24);
    settingsBtn->setStyleSheet("border: none;");
    layout->addWidget(settingsBtn);

    // Create and configure deleteBtn
    deleteBtn = new QPushButton(this);
    deleteBtn->setText("X"); // Using text "X" as icon placeholder
    deleteBtn->setToolTip("Eliminar esta instancia");
    deleteBtn->setFlat(true);
    deleteBtn->setFixedSize(24, 24); // Match settingsBtn for alignment
    deleteBtn->setStyleSheet(
        "QPushButton { color: #ff6347; /* Tomato Red */ border: none; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { color: #ff0000; /* Brighter Red on hover */ }"
    );
    layout->addWidget(deleteBtn);

    connect(settingsBtn, &QPushButton::clicked, this, [this]() {
        emit settingsClicked(m_instanceName);  // Usar m_instanceName
    });

    // Connect deleteBtn
    connect(deleteBtn, &QPushButton::clicked, this, [this]() {
        emit deleteRequested(m_instanceName);
    });
}

// Implementación del getter
//QString InstanceWidget::instanceName() const {
  //  return m_instanceName;
//}