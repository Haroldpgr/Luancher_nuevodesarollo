#include "InstanceWidget.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QIcon>
#include <QFile> // Mantener si usas QFile::exists para otros propósitos, sino se podría quitar
#include <QDebug>
#include <QMessageBox>
#include "../resources/settings_data.h"


InstanceWidget::InstanceWidget(const QString &name, QWidget *parent)
    : QWidget(parent), instanceName(name)
{
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 2, 8, 2);

    QString iconPath = ":/icons/minecraft.svg";
    if (name.compare("forge", Qt::CaseInsensitive) == 0)
        iconPath = ":/icons/forge.svg";
    else if (name.compare("server", Qt::CaseInsensitive) == 0)
        iconPath = ":/icons/server.svg";

    QLabel *iconLabel = new QLabel(this);
    QPixmap pix(iconPath); // Esto podría cargar un pixmap nulo si el QRC está fallando
    iconLabel->setPixmap(pix.scaled(20, 20, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    layout->addWidget(iconLabel);

    QLabel *label = new QLabel(name, this);
    label->setStyleSheet("color: #eaeaea; font-size: 15px;");
    layout->addWidget(label);

    layout->addStretch();

    settingsBtn = new QPushButton(this);

    // Cargar el icono de settings desde los datos binarios
    QPixmap pixmapSettings;
    bool loadedSettings = pixmapSettings.loadFromData(settings_png_data, settings_png_size, "PNG"); // <--- Ajusta "PNG" si es SVG u otro formato

    QIcon settingsIcon(pixmapSettings); // Crea el QIcon a partir del QPixmap cargado

    // --- Líneas de depuración para verificar la carga ---
    if (!loadedSettings || settingsIcon.isNull()) {
        qDebug() << "ERROR: ¡El icono de AJUSTES (en InstanceWidget) NO SE PUDO CARGAR DESDE DATOS BINARIOS!";
        qDebug() << "Verifique si settings_data.h es correcto y el formato ('PNG'/'SVG') en loadFromData.";
        QMessageBox::warning(this, "Error de Carga",
                             "No se pudo cargar el icono de ajustes en el InstanceWidget.");
    } else {
        qDebug() << "INFO: Icono de AJUSTES (en InstanceWidget) cargado exitosamente DESDE DATOS BINARIOS.";
    }

    settingsBtn->setIcon(settingsIcon); // Asigna el QIcon cargado al botón
    settingsBtn->setFlat(true);
    settingsBtn->setFixedSize(24, 24);
    settingsBtn->setStyleSheet("border: none;");
    layout->addWidget(settingsBtn);

    connect(settingsBtn, &QPushButton::clicked, this, [this]() {
        emit settingsClicked(instanceName);
    });
}