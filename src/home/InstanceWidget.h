#pragma once
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QPixmap>

class InstanceWidget : public QWidget {
    Q_OBJECT
public:
    InstanceWidget(const QString &name, QWidget *parent = nullptr);

signals:
    void settingsClicked(const QString &name);

private:
    QString instanceName;
    QPushButton *settingsBtn;
    QLabel *iconLabel;
    QString iconPath = ":/icons/minecraft.svg"; // O el que corresponda
    QPixmap pix = QPixmap(iconPath);
};