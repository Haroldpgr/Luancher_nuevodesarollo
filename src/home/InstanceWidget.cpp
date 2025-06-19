#include "InstanceWidget.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QIcon>
#include <QFile>
#include <QDebug>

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

    // Depuración: ¿existe el recurso?
    qDebug() << "Existe el recurso?" << QFile::exists(iconPath);

    QLabel *iconLabel = new QLabel(this);
    QPixmap pix(iconPath);
    iconLabel->setPixmap(pix.scaled(20, 20, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    layout->addWidget(iconLabel);

    QLabel *label = new QLabel(name, this);
    label->setStyleSheet("color: #eaeaea; font-size: 15px;");
    layout->addWidget(label);

    layout->addStretch();

    settingsBtn = new QPushButton(this);
    settingsBtn->setIcon(QIcon(":/icons/Ajustes.svg"));
    settingsBtn->setFlat(true);
    settingsBtn->setFixedSize(24, 24);
    settingsBtn->setStyleSheet("border: none;");
    layout->addWidget(settingsBtn);

    connect(settingsBtn, &QPushButton::clicked, this, [this]() {
        emit settingsClicked(instanceName);
    });
}