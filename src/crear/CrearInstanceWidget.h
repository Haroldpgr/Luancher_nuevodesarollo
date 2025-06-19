#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QGroupBox>
#include <QTextEdit>
#include <QLabel>
#include <QToolButton>

class CrearInstanceWidget : public QWidget {
    Q_OBJECT
public:
    explicit CrearInstanceWidget(QWidget *parent = nullptr);

    QString instanceName() const;
    QString selectedTipo() const;
    QString selectedVersion() const;
    QString selectedModVersion() const;
    QString selectedGameDir() const;
    bool useSeparateFolder() const;
    int resolutionWidth() const;
    int resolutionHeight() const;
    bool isFullscreen() const;
    QString ram() const;
    bool compatibilityMode() const;
    QString launcherVisibility() const;
    QString javaPath() const;
    QString jvmArgs() const;

    void setInstanceName(const QString &name);
    void setTipo(const QString &tipo);
    void setVersion(const QString &version);
    void setModVersion(const QString &modVersion);
    void setGameDir(const QString &dir);
    void setUseSeparateFolder(bool value);
    void setResolution(int width, int height);
    void setFullscreen(bool value);
    void setRam(const QString &ram);
    void setCompatibilityMode(bool value);
    void setLauncherVisibility(const QString &vis);
    void setJavaPath(const QString &path);
    void setJvmArgs(const QString &args);

signals:
    void instanceCreated(const QString &instanceName);
    void cancelClicked();

private slots:
    void browseGameDir();
    void browseJavaPath();
    void updateGameDirAccessibility(bool checked);
    void finalizeCreation(); // NUEVO

private:
    QLabel *titleLabel;
    QLineEdit *nameEdit;
    QComboBox *tipoCombo;
    QComboBox *versionCombo;
    QComboBox *modVersionCombo;
    QCheckBox *separateFolderCheck;
    QLineEdit *gameDirEdit;
    QToolButton *browseDirBtn;
    QToolButton *javaBrowseBtn;
    QGroupBox *advancedGroup;
    QSpinBox *widthSpin;
    QSpinBox *heightSpin;
    QCheckBox *fullscreenCheck;
    QComboBox *ramCombo;
    QCheckBox *compatCheck;
    QComboBox *launcherVisCombo;
    QLineEdit *javaPathEdit;
    QTextEdit *jvmArgsEdit;
    QPushButton *createBtn;
    QPushButton *cancelBtn;
};
