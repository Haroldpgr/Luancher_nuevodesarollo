#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

class LauncherSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit LauncherSettingsWidget(QWidget *parent = nullptr);
    ~LauncherSettingsWidget();

signals:
    void settingsSaved(); // Podría ser útil para notificar a HomeWindow
    void cancelSettings(); // Para volver sin guardar

public slots: // Cambiado a public slots para que HomeWindow pueda llamar a loadSettings
    void loadSettings();

private slots:
    void saveSettings();
    void onCancelClicked();

private:
    void setupUi();
    void applyStyling(); // Opcional, podría heredar de HomeWindow o tener la suya

    QString getConfigFilePath();

    // UI Elements
    QLabel *titleLabel;
    QLineEdit *javaPathEdit;
    QPushButton *browseJavaPathBtn;
    QComboBox *defaultRamCombo;
    // Añadir más QLineEdit, QComboBox, QCheckBox para otras configuraciones según sea necesario

    QPushButton *saveButton;
    QPushButton *cancelButton;
};
