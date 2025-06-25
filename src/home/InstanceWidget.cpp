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
    layout->setContentsMargins(8, 4, 8, 4); // Aumentar un poco los márgenes verticales (de 2 a 4)

    // Determinar la altura mínima basada en el contenido y el padding del QListWidget::item
    // Icono: 20px, Botones: 24px. El QLabel del nombre es flexible pero debería caber.
    // Padding del QListWidget::item: 8px arriba y 8px abajo.
    // Márgenes internos del InstanceWidget: 4px arriba y 4px abajo.
    // Altura del contenido más grande (botones) = 24px.
    // Altura total aproximada necesaria = (padding item * 2) + (margen widget * 2) + altura contenido
    // (8*2) + (4*2) + 24 = 16 + 8 + 24 = 48px.
    // Podríamos redondear a 50px o un poco más para asegurar.
    // O, más simple, asegurar que el layout tenga espacio para el elemento más alto (24px) + márgenes/padding.
    // Los márgenes de QListWidget::item (padding: 8px 12px) son externos a este widget.
    // Los márgenes de este widget son 4px verticalmente.
    // El elemento más alto es el botón (24px).
    // Altura mínima = 4 (margen sup) + 24 (contenido) + 4 (margen inf) = 32px.
    // El padding del QListWidget::item (8px arriba/abajo) se añade a esto, así que el ítem ocupará ~48px.
    // Vamos a probar estableciendo una altura mínima un poco mayor que la de los botones para dar espacio al texto.
    setMinimumHeight(36); // Un poco más que la altura de los botones (24px) y el icono (20px)
                         // para dar espacio vertical al texto y considerar los márgenes internos.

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
    // label->setStyleSheet("color: #eaeaea; font-size: 15px;"); // Quitado para heredar estilo o usar QSS global
    label->setObjectName("instanceNameLabel"); // Para posible estilo específico desde QSS
    layout->addWidget(label);

    layout->addStretch();

    settingsBtn = new QPushButton(this);
    settingsBtn->setObjectName("instanceSettingsBtn"); // ID para QSS

    // Cargar el icono de settings desde los datos binarios
    QPixmap pixmapSettings;
    bool loadedSettings = pixmapSettings.loadFromData(settings_png_data, settings_png_size, "PNG");

    if (loadedSettings && !pixmapSettings.isNull()) {
        settingsBtn->setIcon(QIcon(pixmapSettings));
    } else {
        qDebug() << "ERROR: Failed to load settings icon from binary data!";
        settingsBtn->setText("..."); // Fallback visual
    }

    settingsBtn->setFlat(true); // Mantiene el aspecto sin bordes por defecto
    settingsBtn->setFixedSize(24, 24);
    // settingsBtn->setStyleSheet("border: none;"); // Quitado para heredar o usar QSS global
    layout->addWidget(settingsBtn);

    // Create and configure deleteBtn
    deleteBtn = new QPushButton(this);
    deleteBtn->setObjectName("instanceDeleteBtn"); // ID para QSS
    deleteBtn->setText("X"); // Placeholder, idealmente un icono
    deleteBtn->setToolTip("Eliminar esta instancia");
    deleteBtn->setFlat(true); // Mantiene el aspecto sin bordes por defecto
    deleteBtn->setFixedSize(24, 24);
    // deleteBtn->setStyleSheet(
    //     "QPushButton { color: #ff6347; /* Tomato Red */ border: none; font-weight: bold; font-size: 14px; }"
    //     "QPushButton:hover { color: #ff0000; /* Brighter Red on hover */ }"
    // ); // Quitado para heredar o usar QSS global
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
//    return m_instanceName;
//}