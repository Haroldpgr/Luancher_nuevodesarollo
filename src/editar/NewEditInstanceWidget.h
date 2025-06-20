#pragma once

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

// Forward declaration
class QFrame;
class QSettings; // For loadInstanceData
#include "../networking/VersionFetcher.h" // Include VersionFetcher
#include <QMap> // For QMap

class NewEditInstanceWidget : public QWidget {
    Q_OBJECT

public:
    explicit NewEditInstanceWidget(QWidget *parent = nullptr);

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

    void loadInstanceData(const QSettings &settings, const QString &originalName);

signals:
    void instanceSaved(const QString &originalName, const QString &newName);
    void cancelClicked();
    void deleteClicked(const QString &instanceName);

private slots:
    void onTipoComboChanged(const QString &type);
    void onMinecraftVersionComboChanged(const QString &version);

    void browseGameDirectory();
    void browseJavaExecutable();
    void toggleAdvancedOptions(bool checked);
    void updateGameDirEditState(bool checked);

    void finalizeInstanceSave();
    void requestInstanceDelete();

    // VersionFetcher handler slots
    void handleVanillaVersions(const QStringList &versions, const QStringList &versionTypes);
    void handleForgeVersions(const QMap<QString, QStringList> &forgeVersionMap);
    void handleFabricGameVersions(const QStringList &mcVersions);
    void handleFabricLoaderVersions(const QStringList &loaderVersions);
    void handleQuiltGameVersions(const QStringList &mcVersions);
    void handleQuiltLoaderVersions(const QStringList &loaderVersions);
    void handleNeoForgeVersions(const QMap<QString, QStringList> &neoForgeVersionMap);
    void handleFetchError(const QString &errorString);

private:
    void setupUi();
    void applyStyling();
    QFrame* createSeparator();
    void clearMinecraftVersionCombo(); // Helper
    void clearModLoaderVersionCombo(); // Helper

    VersionFetcher* versionFetcher; // Declare VersionFetcher member

    // Data storage for fetched versions
    QMap<QString, QStringList> currentForgeVersionMap;
    QStringList currentFabricMcVersions;
    QStringList currentFabricLoaderVersions;
    QStringList currentQuiltMcVersions;
    QStringList currentQuiltLoaderVersions;
    QMap<QString, QStringList> currentNeoForgeVersionMap;

    // For restoring selections during load
    QString loadedMinecraftVersion;
    QString loadedModLoaderVersion;
    bool versionDataBeingLoaded;

    // Members to store loaded paths and metadata
    QString loadedClientJarPath;
    QString loadedAssetIndexUrlString;
    QString loadedMainClass;
    QString loadedMinecraftArguments;
    QString loadedInstallerJarPath;
    bool wasModInstalledFlag; // Renamed for clarity from wasModInstalled
    bool quiltRequiresManualInstallFlag; // Added


    // --- UI Elements ---
    QLabel *titleLabel;
    QLabel *statusLabel;

    QGroupBox *basicInfoGroup;
    QLineEdit *nameEdit;        // Will be set to read-only after loading
    QComboBox *tipoCombo;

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

    QPushButton *saveBtn;
    QPushButton *cancelBtn;
    QPushButton *deleteBtn;

    QString originalInstanceName;
};
