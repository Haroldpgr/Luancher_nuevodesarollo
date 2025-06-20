#pragma once

#include <QProcess> // ✅ Esto debe ir primero
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QTextEdit>
#include <QPushButton>
#include <QToolButton>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QScrollArea>
#include "../networking/VersionFetcher.h"



// Forward declaration for QFrame::Shape if needed, or include QFrame
class QFrame;
#include "../networking/VersionFetcher.h" // Include VersionFetcher
#include <QMap> // For QMap

class NewCrearInstanceWidget : public QWidget {
    Q_OBJECT

public:
    explicit NewCrearInstanceWidget(QWidget *parent = nullptr);

    // Getters for all settings
    QString instanceName() const;
    QString selectedTipo() const;
    QString selectedMinecraftVersion() const;
    QString selectedModLoaderVersion() const;
    QString gameDirectory() const;
    bool useSeparateGameDir() const;
    int resolutionWidth() const;
    int resolutionHeight() const;
    bool isFullscreen() const;
    QString allocatedRam() const;
    QString javaExecutable() const;
    QString jvmArguments() const;
    QString launcherVisibility() const;
    bool compatibilityMode() const;

signals:
    void instanceCreated(const QString &instanceName);
    void cancelClicked();

private slots:
    void onTipoComboChanged(const QString &type);
    void onMinecraftVersionComboChanged(const QString &version);

    void browseGameDirectory();
    void browseJavaExecutable();
    void toggleAdvancedOptions(bool checked);
    void updateGameDirEditState(bool checked);

    void finalizeInstanceCreation();

    void finalizeInstanceCreationLogic(bool successfulOperation, const QString& relevantPath);


    // VersionFetcher handler slots
    void handleVanillaVersions(const QStringList &versions, const QStringList &types);
    void handleForgeVersions(const QMap<QString, QStringList> &versions);
    void handleFabricGameVersions(const QStringList &mcVersions);
    void handleFabricLoaderVersions(const QStringList &versions);    
    void handleQuiltGameVersions(const QStringList &versions);
    void handleQuiltLoaderVersions(const QStringList &versions);
    void handleNeoForgeVersions(const QMap<QString, QStringList> &neoForgeVersionMap);
    void handleFetchError(const QString &errorMessage);

    // Installer/Download related slots
    void handleVanillaClientJarUrl(const QString &versionId, const QUrl &clientJarUrl, const QUrl &assetIndexUrl, const QString &mainClass, const QString &minecraftArguments);
    void handleForgeInstallerUrl(const QUrl &installerUrl, const QString &mcVersion, const QString &forgeVersion);
    void handleFabricInstallerUrl(const QString &installerUrl); // Existing, ensure it's used correctly
    void handleQuiltInstallerUrl(const QString &installerUrl);  // Existing, ensure it's used correctly
    void handleNeoForgeInstallerUrl(const QUrl &installerUrl, const QString &mcVersion, const QString &neoForgeVersion);
    void handleGenericInstallerDownloadFinished(const QString &savePath, bool success, const QString &errorString);
    void handleFileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    // Installer Process Slots
    void onInstallerProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void handleInstallerProcessError(QProcess::ProcessError error);
    void readInstallerProcessOutput();
    void readInstallerProcessErrorOutput();

private:
    void setupUi();
    void applyStyling();
    QFrame* createSeparator();
    void clearMinecraftVersionCombo(); // Helper
    void clearModLoaderVersionCombo(); // Helper
    void clearVersionCombo(); // Helper to clear all version-related comboboxes
    
    VersionFetcher* versionFetcher; // Declare VersionFetcher member
    
    // Data storage for fetched versions
    QMap<QString, QStringList> currentForgeVersionMap;
    QStringList currentFabricMcVersions;
    QStringList currentFabricLoaderVersions;
    QStringList currentFabricGameVersions;
    QString currentFabricInstallerUrl;      // Already existed, ensure correct usage
    QStringList currentQuiltMcVersions;
    QStringList currentQuiltGameVersions;
    QStringList currentQuiltLoaderVersions;
    QString currentQuiltInstallerUrl;      // Already existed, ensure correct usage
    QString currentQuiltMcVersion;
    QString currentQuiltSelectedLoaderVersion;
    QMap<QString, QStringList> currentNeoForgeVersionMap;
    QUrl currentNeoForgeInstallerUrl;
    QString currentNeoForgeMcVersion;
    QString currentNeoForgeSelectedVersion;

    // Vanilla specific details
    QUrl currentVanillaClientJarUrl;
    QString currentVanillaAssetIndexUrlString; // Changed from QUrl to QString for QSettings
    QString currentVanillaMainClass;
    QString currentVanillaMinecraftArguments;

    // Generic download/installer process members
    QUrl currentModInstallerUrl;
    QString currentModMcVersion;
    QString currentModSelectedVersionString;
    QString instancePathForDownload;
    QString currentlyDownloadingForType;
    QString downloadedInstallerPath;
    
    QProcess* installerProcess;// For running installers    
    QTextEdit *installerOutputConsole;    // Optional: to display installer logs
    QPushButton *viewInstallerLogBtn;     // Optional: to show/hide console

    // --- UI Elements ---
    QLabel *titleLabel;
    QLabel *statusLabel;

    QGroupBox *basicInfoGroup;
    QLineEdit *nameEdit;
    QComboBox *tipoCombo;
    QComboBox *versionCombo;
    QGroupBox *versionGroup;
    QComboBox *minecraftVersionCombo;
    QComboBox *modLoaderVersionCombo;
    QLabel *modLoaderVersionLabel;

    QGroupBox *gameDirGroup;
    QCheckBox *separateDirCheck;
    QLineEdit *gameDirEdit;
    QToolButton *browseDirBtn;
    QLabel *gameDirHelpLabel;

    QToolButton *advancedOptionsBtn;
    QGroupBox *advancedGroup;
    QSpinBox *widthSpin;
    QSpinBox *heightSpin;
    QCheckBox *fullscreenCheck;
    QComboBox *ramCombo;
    QLineEdit *javaPathEdit;
    QToolButton *browseJavaBtn;
    QTextEdit *jvmArgsEdit;
    QComboBox *launcherVisCombo;
    QCheckBox *compatCheck;
    QLabel *compatHelpLabel;

    QPushButton *createBtn;
    QPushButton *cancelBtn;

};
