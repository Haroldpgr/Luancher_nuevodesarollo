#pragma once
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QPixmap>

class InstanceWidget : public QWidget {
    Q_OBJECT
public:
    explicit InstanceWidget(const QString &name, QWidget *parent = nullptr);
    
    // Getter único para el nombre
    QString instanceName() const { return m_instanceName; }

signals:
    void settingsClicked(const QString &name);
    void deleteRequested(const QString &name); // Added signal for delete request

private:
    QString m_instanceName;   // Nombre de la instancia
    QString m_instancePath;   // Ruta de la instancia
    QString m_instanceVersion; // Versión de la instancia
    
    QPushButton *settingsBtn;
    QPushButton *deleteBtn; // Added delete button
    QLabel *iconLabel;
};