#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QGroupBox>
#include <QTextEdit>

class EditInstanceWidget : public QWidget {
    Q_OBJECT
public:
    explicit EditInstanceWidget(QWidget *parent = nullptr);

    // Getters y setters
    QString instanceName() const;
    void setInstanceName(const QString &name);

    QString selectedTipo() const;
    void setTipo(const QString &tipo);

    QString selectedVersion() const;
    void setVersion(const QString &version);

    QString selectedModVersion() const;
    void setModVersion(const QString &modVersion);

    QString selectedGameDir() const;
    void setGameDir(const QString &dir);

    bool useSeparateFolder() const;
    void setUseSeparateFolder(bool value);

    int resolutionWidth() const;
    int resolutionHeight() const;
    void setResolution(int width, int height);

    bool isFullscreen() const;
    void setFullscreen(bool value);

    QString ram() const;
    void setRam(const QString &ram);

    bool compatibilityMode() const;
    void setCompatibilityMode(bool value);

    QString launcherVisibility() const;
    void setLauncherVisibility(const QString &vis);

    QString javaPath() const;
    void setJavaPath(const QString &path);

    QString jvmArgs() const;
    void setJvmArgs(const QString &args);

signals:
    void saveClicked();
    void cancelClicked();

private:
    QLineEdit *nameEdit;
    QComboBox *tipoCombo;
    QComboBox *versionCombo;
    QComboBox *modVersionCombo;
    QCheckBox *separateFolderCheck;
    QLineEdit *gameDirEdit;
    QGroupBox *advancedGroup;
    QSpinBox *widthSpin;
    QSpinBox *heightSpin;
    QCheckBox *fullscreenCheck;
    QComboBox *ramCombo;
    QCheckBox *compatCheck;
    QComboBox *launcherVisCombo;
    QLineEdit *javaPathEdit;
    QTextEdit *jvmArgsEdit;
    QPushButton *saveBtn;
    QPushButton *cancelBtn;
};

