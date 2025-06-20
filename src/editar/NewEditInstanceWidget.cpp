#include "NewEditInstanceWidget.h"
#include <QFrame>
#include <QFileDialog>
#include <QStandardPaths>
#include <QMessageBox>
#include <QDebug>
#include <QSettings>
#include <QDir>      // For QDir().mkpath()

// Helper function (can be moved to a utility class later if needed)
#ifdef _WIN32
#include <windows.h>
static int getSystemRamGB() {
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    GlobalMemoryStatusEx(&status);
    return static_cast<int>(status.ullTotalPhys / (1024 * 1024 * 1024));
}
#else
// Basic fallback for non-Windows, can be improved
static int getSystemRamGB() {
    return 8; // Default to 8GB if not on Windows or more specific detection isn't implemented
}
#endif

NewEditInstanceWidget::NewEditInstanceWidget(QWidget *parent)
    : QWidget(parent) {
    setupUi();
    applyStyling();

    // Connect signals and slots
    connect(tipoCombo, &QComboBox::currentTextChanged, this, &NewEditInstanceWidget::onTipoComboChanged);
    connect(minecraftVersionCombo, &QComboBox::currentTextChanged, this, &NewEditInstanceWidget::onMinecraftVersionComboChanged);
    connect(browseDirBtn, &QToolButton::clicked, this, &NewEditInstanceWidget::browseGameDirectory);
    connect(browseJavaBtn, &QToolButton::clicked, this, &NewEditInstanceWidget::browseJavaExecutable);
    connect(advancedOptionsBtn, &QToolButton::toggled, this, &NewEditInstanceWidget::toggleAdvancedOptions);
    connect(separateDirCheck, &QCheckBox::toggled, this, &NewEditInstanceWidget::updateGameDirEditState);

    connect(saveBtn, &QPushButton::clicked, this, &NewEditInstanceWidget::finalizeInstanceSave);
    connect(cancelBtn, &QPushButton::clicked, this, &NewEditInstanceWidget::cancelClicked);
    connect(deleteBtn, &QPushButton::clicked, this, &NewEditInstanceWidget::requestInstanceDelete);


    // Initial state
    advancedGroup->setVisible(false);
    updateGameDirEditState(separateDirCheck->isChecked());

    versionFetcher = new VersionFetcher(this);
    versionDataBeingLoaded = false;

    connect(versionFetcher, &VersionFetcher::vanillaVersionsFetched, this, &NewEditInstanceWidget::handleVanillaVersions);
    connect(versionFetcher, &VersionFetcher::forgeVersionsFetched, this, &NewEditInstanceWidget::handleForgeVersions);
    connect(versionFetcher, &VersionFetcher::fabricGameVersionsFetched, this, &NewEditInstanceWidget::handleFabricGameVersions);
    connect(versionFetcher, &VersionFetcher::fabricLoaderVersionsFetched, this, &NewEditInstanceWidget::handleFabricLoaderVersions);
    connect(versionFetcher, &VersionFetcher::quiltGameVersionsFetched, this, &NewEditInstanceWidget::handleQuiltGameVersions);
    connect(versionFetcher, &VersionFetcher::quiltLoaderVersionsFetched, this, &NewEditInstanceWidget::handleQuiltLoaderVersions);
    connect(versionFetcher, &VersionFetcher::neoForgeVersionsFetched, this, &NewEditInstanceWidget::handleNeoForgeVersions);
    connect(versionFetcher, &VersionFetcher::fetchError, this, &NewEditInstanceWidget::handleFetchError);
    // Note: loadInstanceData will call onTipoComboChanged initially.
    // Connect installer URL signals (though not strictly used for downloads in Edit mode, good for consistency if needed later)
    // connect(versionFetcher, &VersionFetcher::fabricInstallerUrlFetched, ...);
    // connect(versionFetcher, &VersionFetcher::quiltInstallerUrlFetched, ...);
    // connect(versionFetcher, &VersionFetcher::forgeInstallerUrlFetched, ...);
    // connect(versionFetcher, &VersionFetcher::neoForgeInstallerUrlFetched, ...);
}

void NewEditInstanceWidget::clearMinecraftVersionCombo() {
    minecraftVersionCombo->clear();
    minecraftVersionCombo->addItem("--- Seleccione Versión ---");
}

void NewEditInstanceWidget::clearModLoaderVersionCombo() {
    modLoaderVersionCombo->clear();
    modLoaderVersionCombo->addItem("---");
}


void NewEditInstanceWidget::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(25, 20, 25, 20);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mainLayout->addWidget(scrollArea);

    QWidget *scrollWidget = new QWidget();
    scrollArea->setWidget(scrollWidget);
    QVBoxLayout *scrollLayout = new QVBoxLayout(scrollWidget);
    scrollLayout->setSpacing(15);

    titleLabel = new QLabel("Editar Instalación", this); // Changed title
    titleLabel->setObjectName("titleLabel");
    scrollLayout->addWidget(titleLabel, 0, Qt::AlignCenter);

    statusLabel = new QLabel(" ", this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setFixedHeight(20);
    scrollLayout->addWidget(statusLabel);

    // --- Basic Info Group ---
    basicInfoGroup = new QGroupBox("Información Básica", this);
    QFormLayout *basicInfoLayout = new QFormLayout(basicInfoGroup);
    nameEdit = new QLineEdit(this);
    nameEdit->setPlaceholderText("Nombre de la Instancia");
    // Name edit will be set to read-only after loading, but allow editing for new name potentially
    basicInfoLayout->addRow("Nombre de la Instalación:", nameEdit);
    tipoCombo = new QComboBox(this);
    tipoCombo->addItems({"Vanilla", "Forge", "Fabric", "Quilt", "NeoForge"});
    basicInfoLayout->addRow("Tipo de Instalación:", tipoCombo);
    scrollLayout->addWidget(basicInfoGroup);

    // --- Version Group ---
    versionGroup = new QGroupBox("Versión del Juego y Modloader", this);
    QFormLayout *versionLayout = new QFormLayout(versionGroup);
    minecraftVersionCombo = new QComboBox(this);
    minecraftVersionCombo->addItem("---");
    versionLayout->addRow("Versión de Minecraft:", minecraftVersionCombo);
    modLoaderVersionLabel = new QLabel("Versión del Modloader:", this);
    modLoaderVersionCombo = new QComboBox(this);
    modLoaderVersionCombo->addItem("---");
    versionLayout->addRow(modLoaderVersionLabel, modLoaderVersionCombo);
    scrollLayout->addWidget(versionGroup);

    // --- Game Directory Group ---
    gameDirGroup = new QGroupBox("Directorio del Juego", this);
    QVBoxLayout *gameDirVLayout = new QVBoxLayout(gameDirGroup);
    separateDirCheck = new QCheckBox("Usar directorio de juego separado", this);
    gameDirVLayout->addWidget(separateDirCheck);
    QHBoxLayout *gameDirHLayout = new QHBoxLayout();
    gameDirEdit = new QLineEdit(this);
    gameDirEdit->setPlaceholderText("Directorio del juego");
    browseDirBtn = new QToolButton(this);
    browseDirBtn->setText("...");
    gameDirHLayout->addWidget(gameDirEdit, 1);
    gameDirHLayout->addWidget(browseDirBtn);
    gameDirVLayout->addLayout(gameDirHLayout);
    gameDirHelpLabel = new QLabel("Si está marcado, el directorio será '.minecraft/instances/<nombre>'.\nDesmárcalo para elegir una ubicación personalizada.", this);
    gameDirHelpLabel->setObjectName("helpLabel");
    gameDirVLayout->addWidget(gameDirHelpLabel);
    scrollLayout->addWidget(gameDirGroup);

    scrollLayout->addWidget(createSeparator());

    // --- Advanced Options ---
    advancedOptionsBtn = new QToolButton(this);
    advancedOptionsBtn->setText("Opciones Avanzadas ▼");
    advancedOptionsBtn->setCheckable(true);
    advancedOptionsBtn->setObjectName("advancedOptionsBtn");
    scrollLayout->addWidget(advancedOptionsBtn);

    advancedGroup = new QGroupBox("Configuración Avanzada", this);
    advancedGroup->setObjectName("advancedGroup");
    QFormLayout *advancedLayout = new QFormLayout(advancedGroup);

    QHBoxLayout *resLayout = new QHBoxLayout();
    widthSpin = new QSpinBox(this);
    widthSpin->setRange(640, 7680);
    heightSpin = new QSpinBox(this);
    heightSpin->setRange(480, 4320);
    fullscreenCheck = new QCheckBox("Pantalla Completa", this);
    resLayout->addWidget(widthSpin);
    resLayout->addWidget(new QLabel("x"));
    resLayout->addWidget(heightSpin);
    resLayout->addStretch();
    resLayout->addWidget(fullscreenCheck);
    advancedLayout->addRow("Resolución:", resLayout);

    ramCombo = new QComboBox(this);
    int totalRam = getSystemRamGB();
    ramCombo->addItem(QString("Automático (%1GB)").arg(qMin(4, totalRam / 2)));
    for (int i = 1; i <= totalRam; ++i) {
        ramCombo->addItem(QString("%1 GB").arg(i));
    }
    advancedLayout->addRow("RAM Asignada:", ramCombo);

    QHBoxLayout *javaPathLayout = new QHBoxLayout();
    javaPathEdit = new QLineEdit(this);
    javaPathEdit->setPlaceholderText("Automático (Java incluído)");
    browseJavaBtn = new QToolButton(this);
    browseJavaBtn->setText("...");
    javaPathLayout->addWidget(javaPathEdit, 1);
    javaPathLayout->addWidget(browseJavaBtn);
    advancedLayout->addRow("Ejecutable de Java:", javaPathLayout);

    jvmArgsEdit = new QTextEdit(this);
    jvmArgsEdit->setPlaceholderText("-XX:+UnlockExperimentalVMOptions ...");
    jvmArgsEdit->setFixedHeight(60);
    advancedLayout->addRow("Argumentos JVM:", jvmArgsEdit);

    launcherVisCombo = new QComboBox(this);
    launcherVisCombo->addItems({"Ocultar lanzador y reabrir", "Mantener lanzador abierto"});
    advancedLayout->addRow("Visibilidad del Lanzador:", launcherVisCombo);

    compatCheck = new QCheckBox("Modo de compatibilidad (desactiva skins)", this);
    advancedLayout->addRow(compatCheck);

    scrollLayout->addWidget(advancedGroup);
    scrollLayout->addStretch(1);

    // --- Action Buttons ---
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    deleteBtn = new QPushButton("Borrar", this); // New Delete Button
    deleteBtn->setObjectName("deleteButton");
    buttonLayout->addWidget(deleteBtn);
    buttonLayout->addStretch(1);
    cancelBtn = new QPushButton("Cancelar", this);
    cancelBtn->setObjectName("cancelButton");
    saveBtn = new QPushButton("Guardar", this); // Changed from "Crear"
    saveBtn->setObjectName("saveButton"); // Changed object name
    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addWidget(saveBtn);
    scrollLayout->addLayout(buttonLayout);
}

QFrame* NewEditInstanceWidget::createSeparator() {
    QFrame *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setFixedHeight(1);
    line->setStyleSheet("background-color: #444;");
    return line;
}

void NewEditInstanceWidget::applyStyling() {
    // Styling is largely the same as NewCrearInstanceWidget, can be refactored
    this->setStyleSheet(R"(
        QWidget {
            background-color: #23272a; color: #eaeaea; font-size: 14px;
        }
        QGroupBox {
            background-color: #2c2f33; border: 1px solid #444;
            border-radius: 8px; margin-top: 1em; padding: 1em;
        }
        QGroupBox::title {
            subcontrol-origin: margin; subcontrol-position: top left;
            padding: 0 5px 0 5px; color: #338aff; font-weight: bold;
            background-color: #2c2f33; border-radius: 4px;
        }
        QLineEdit, QComboBox, QSpinBox, QTextEdit {
            background-color: #1e1e2e; color: #eaeaea;
            border: 1px solid #444; border-radius: 5px;
            padding: 6px; min-height: 20px;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QTextEdit:focus {
            border: 1px solid #338aff;
        }
        QPushButton {
            min-height: 32px; border-radius: 6px;
            padding: 5px 15px; font-weight: bold;
        }
        QToolButton {
            background-color: #3a3f44; color: #eaeaea;
            border: 1px solid #555; border-radius: 5px; padding: 6px;
        }
        QToolButton:hover { background-color: #4a4f54; }
        QCheckBox { spacing: 5px; }
        QCheckBox::indicator { width: 16px; height: 16px; }
        QScrollArea { border: none; }
    )");

    titleLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #338aff; margin-bottom: 10px;");
    statusLabel->setStyleSheet("font-size: 12px; color: #aaa;");
    gameDirHelpLabel->setStyleSheet("font-size: 11px; color: #888; padding-left: 20px;");
    advancedOptionsBtn->setStyleSheet(
        "QToolButton { border: none; color: #338aff; font-weight: normal; text-align: left; padding: 5px 0; }"
        "QToolButton::menu-indicator { image: none; }"
    );
    saveBtn->setStyleSheet("background-color: #338aff; color: white;"); // Save button
    cancelBtn->setStyleSheet("background-color: #4a4f54; color: #eaeaea;");
    deleteBtn->setStyleSheet("background-color: #d32f2f; color: white;"); // Delete button style
}

// --- Getters ---
QString NewEditInstanceWidget::instanceName() const { return nameEdit->text().trimmed(); }
QString NewEditInstanceWidget::selectedTipo() const { return tipoCombo->currentText(); }
QString NewEditInstanceWidget::selectedMinecraftVersion() const { return minecraftVersionCombo->currentText(); }
QString NewEditInstanceWidget::selectedModLoaderVersion() const { return modLoaderVersionCombo->currentText(); }
QString NewEditInstanceWidget::gameDirectory() const { return gameDirEdit->text().trimmed(); }
bool NewEditInstanceWidget::useSeparateGameDir() const { return separateDirCheck->isChecked(); }
int NewEditInstanceWidget::resolutionWidth() const { return widthSpin->value(); }
int NewEditInstanceWidget::resolutionHeight() const { return heightSpin->value(); }
bool NewEditInstanceWidget::isFullscreen() const { return fullscreenCheck->isChecked(); }
QString NewEditInstanceWidget::allocatedRam() const { return ramCombo->currentText(); }
QString NewEditInstanceWidget::javaExecutable() const { return javaPathEdit->text().trimmed(); }
QString NewEditInstanceWidget::jvmArguments() const { return jvmArgsEdit->toPlainText().trimmed(); }
QString NewEditInstanceWidget::launcherVisibility() const { return launcherVisCombo->currentText(); }
bool NewEditInstanceWidget::compatibilityMode() const { return compatCheck->isChecked(); }

// --- loadInstanceData ---
void NewEditInstanceWidget::loadInstanceData(const QSettings &settings, const QString &origName) {
    originalInstanceName = origName;
    nameEdit->setText(settings.value("nombre", origName).toString());
    nameEdit->setReadOnly(true); // Name is usually not editable for existing instances to avoid issues
                                 // Or, if it is, originalName must be used for QSettings group on save.

    tipoCombo->setCurrentText(settings.value("tipo").toString());
    // Version and ModLoaderVersion will be set after async fetch, triggered by onTipoComboChanged

    gameDirEdit->setText(settings.value("gameDir").toString());
    separateDirCheck->setChecked(settings.value("separateFolder", true).toBool());
    updateGameDirEditState(separateDirCheck->isChecked()); // Ensure editability is correct

    widthSpin->setValue(settings.value("width", 854).toInt());
    heightSpin->setValue(settings.value("height", 480).toInt());
    fullscreenCheck->setChecked(settings.value("fullscreen", false).toBool());

    ramCombo->setCurrentText(settings.value("ram").toString());
    // Fallback if saved RAM value is not in combo
    if (ramCombo->currentIndex() == -1) ramCombo->setCurrentIndex(0);

    javaPathEdit->setText(settings.value("javaPath").toString());
    jvmArgsEdit->setPlainText(settings.value("jvmArgs").toString());
    launcherVisCombo->setCurrentText(settings.value("launcherVisibility").toString());
    compatCheck->setChecked(settings.value("compatibility", false).toBool());

    // Trigger version loading for the loaded type
    // This will then trigger modloader version loading if applicable
    // The actual selection of saved versions will be handled by version fetcher handlers
    // Store the version strings that need to be selected once data is loaded
    loadedMinecraftVersion = settings.value("version").toString();
    // Handle potential differences in how mod versions are stored (e.g. Forge full vs just loader)
    QString type = settings.value("tipo").toString();
    if (type == "Forge") {
        loadedModLoaderVersion = settings.value("forgeFullVersion", settings.value("modVersion").toString()).toString();
    } else if (type == "NeoForge") {
        loadedModLoaderVersion = settings.value("neoForgeFullVersion", settings.value("modVersion").toString()).toString();
    } else {
        loadedModLoaderVersion = settings.value("modVersion").toString();
    }

    versionDataBeingLoaded = true;
    tipoCombo->setCurrentText(type); // This will trigger onTipoComboChanged
    // The actual selection of minecraftVersionCombo and modLoaderVersionCombo
    // will be handled by their respective data handler slots or on...Changed slots
    // Load specific paths and metadata
    loadedClientJarPath = settings.value("clientJarPath").toString();
    loadedAssetIndexUrlString = settings.value("assetIndexUrl").toString();
    loadedMainClass = settings.value("mainClass").toString();
    loadedMinecraftArguments = settings.value("minecraftArguments").toString();
    loadedInstallerJarPath = settings.value("installerJarPath").toString();
    wasModInstalledFlag = settings.value("modInstalled", false).toBool(); // Corrected member name
    quiltRequiresManualInstallFlag = settings.value("quiltRequiresManualInstall", false).toBool(); // Added loading

    // versionDataBeingLoaded = true; // This was duplicated
    // tipoCombo->setCurrentText(type);  // This was duplicated
    // The first call to tipoCombo->setCurrentText(type) above correctly triggers the load.
}


// --- Slots Implementation ---
void NewEditInstanceWidget::onTipoComboChanged(const QString &type) {
    qDebug() << "Edit: Tipo changed to:" << type;
    statusLabel->setText("Obteniendo versiones de Minecraft para " + type + "...");

    bool isVanilla = (type == "Vanilla");
    modLoaderVersionLabel->setVisible(!isVanilla);
    modLoaderVersionCombo->setVisible(!isVanilla);

    if (!versionDataBeingLoaded) {
        clearMinecraftVersionCombo();
        clearModLoaderVersionCombo();
        loadedMinecraftVersion.clear();
        loadedModLoaderVersion.clear();
    } else {
        minecraftVersionCombo->clear();
        minecraftVersionCombo->addItem("--- Cargando ---");
        minecraftVersionCombo->setCurrentIndex(0);
        if (!isVanilla) {
            modLoaderVersionCombo->clear();
            modLoaderVersionCombo->addItem("--- Cargando ---");
            modLoaderVersionCombo->setCurrentIndex(0);
        }
    }

    if (type == "Vanilla") versionFetcher->fetchVanillaVersions();
    else if (type == "Forge") versionFetcher->fetchForgeVersions();
    else if (type == "Fabric") versionFetcher->fetchFabricVersions();
    else if (type == "Quilt") versionFetcher->fetchQuiltVersions();
    else if (type == "NeoForge") versionFetcher->fetchNeoForgeVersions();
    else {
        statusLabel->setText("Tipo no soportado para carga de versiones.");
        clearMinecraftVersionCombo();
        minecraftVersionCombo->addItem("N/A");
        minecraftVersionCombo->setCurrentIndex(0);
        if (!isVanilla) {
            clearModLoaderVersionCombo();
            modLoaderVersionCombo->addItem("N/A");
            modLoaderVersionCombo->setCurrentIndex(0);
        }
        versionDataBeingLoaded = false;
    }
}

void NewEditInstanceWidget::onMinecraftVersionComboChanged(const QString &mcVersionText) {
    qDebug() << "Edit: MC Version changed to display text:" << mcVersionText;
    QString mcVersion = minecraftVersionCombo->currentData().toString();
     if (mcVersion.isEmpty() && !mcVersionText.startsWith("---")) mcVersion = mcVersionText.split(" ").first();


    clearModLoaderVersionCombo();
    QString currentType = tipoCombo->currentText();

    if (mcVersion.isEmpty() || mcVersionText.startsWith("--- Seleccione") || mcVersionText.startsWith("--- Cargando")) {
        statusLabel->setText("Seleccione una versión de Minecraft.");
        if (versionDataBeingLoaded && currentType != "Vanilla") {
            // Still waiting for mod loaders
        } else {
            versionDataBeingLoaded = false;
        }
        return;
    }

    statusLabel->setText("Cargando versiones de Modloader para " + currentType + " " + mcVersion + "...");

    if (currentType == "Forge") {
        if (currentForgeVersionMap.contains(mcVersion)) {
            modLoaderVersionCombo->addItems(currentForgeVersionMap.value(mcVersion));
            statusLabel->setText("Seleccione una versión de Forge.");
        } else { statusLabel->setText("No hay versiones de Forge para " + mcVersion + "."); modLoaderVersionCombo->addItem("N/A");}
    } else if (currentType == "Fabric") {
        if (!currentFabricLoaderVersions.isEmpty()) {
            modLoaderVersionCombo->addItems(currentFabricLoaderVersions);
            statusLabel->setText("Seleccione una versión de Fabric Loader.");
        } else { statusLabel->setText("Cargando loaders de Fabric..."); modLoaderVersionCombo->addItem("Cargando...");}
    } else if (currentType == "Quilt") {
        if (!currentQuiltLoaderVersions.isEmpty()) {
            modLoaderVersionCombo->addItems(currentQuiltLoaderVersions);
            statusLabel->setText("Seleccione una versión de Quilt Loader.");
        } else { statusLabel->setText("Cargando loaders de Quilt..."); modLoaderVersionCombo->addItem("Cargando...");}
    } else if (currentType == "NeoForge") {
        if (currentNeoForgeVersionMap.contains(mcVersion)) {
            modLoaderVersionCombo->addItems(currentNeoForgeVersionMap.value(mcVersion));
            statusLabel->setText("Seleccione una versión de NeoForge.");
        } else { statusLabel->setText("No hay versiones de NeoForge para " + mcVersion + "."); modLoaderVersionCombo->addItem("N/A");}
    } else { // Vanilla
        statusLabel->setText("Versión de Vanilla seleccionada.");
    }

    // Ensure "---" is the first item if others are added, then try to restore selection or default to "---"
    if(modLoaderVersionCombo->count() > 0 && modLoaderVersionCombo->itemText(0) != "---"){
        modLoaderVersionCombo->insertItem(0, "---");
    }
    modLoaderVersionCombo->setCurrentIndex(0);


    if (versionDataBeingLoaded && currentType != "Vanilla") {
        int idx = modLoaderVersionCombo->findText(loadedModLoaderVersion);
        if (idx != -1) {
            modLoaderVersionCombo->setCurrentIndex(idx);
            qDebug() << "Restored mod loader version:" << loadedModLoaderVersion;
        } else if (!loadedModLoaderVersion.isEmpty() && modLoaderVersionCombo->count() > 1) {
            qDebug() << "Mod loader version" << loadedModLoaderVersion << "not found in list. Items:" << modLoaderVersionCombo->count();
             // Do not default to first actual item, let user choose if specific not found
        }
        versionDataBeingLoaded = false;
    } else if (modLoaderVersionCombo->count() > 0) {
         modLoaderVersionCombo->setCurrentIndex(0); // Default to "---"
    }
}

void NewEditInstanceWidget::browseGameDirectory() {
    QString dir = QFileDialog::getExistingDirectory(this, "Seleccionar Directorio", gameDirEdit->text());
    if (!dir.isEmpty()) gameDirEdit->setText(dir);
}

void NewEditInstanceWidget::browseJavaExecutable() {
    QString file = QFileDialog::getOpenFileName(this, "Seleccionar Java", javaPathEdit->text());
    if (!file.isEmpty()) javaPathEdit->setText(file);
}

void NewEditInstanceWidget::toggleAdvancedOptions(bool checked) {
    advancedGroup->setVisible(checked);
    advancedOptionsBtn->setText(checked ? "Opciones Avanzadas ▲" : "Opciones Avanzadas ▼");
}

void NewEditInstanceWidget::updateGameDirEditState(bool checked) {
    gameDirEdit->setReadOnly(checked);
    browseDirBtn->setEnabled(!checked);
    if (checked) { // If using separate dir, auto-fill based on instance name
        QString instName = nameEdit->text().trimmed(); // Use current name, even if it's the original
        if (!instName.isEmpty()) {
             gameDirEdit->setText(QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft/instances/" + instName);
        } else {
            // If name is somehow empty (e.g. during initial load before name is set from settings)
            gameDirEdit->setText(QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft/instances/");
        }
    }
}

void NewEditInstanceWidget::finalizeInstanceSave() {
    QString currentName = instanceName(); // This is the potentially new name from nameEdit
    if (currentName.isEmpty()) {
        QMessageBox::warning(this, "Nombre Requerido", "El nombre de la instalación no puede estar vacío.");
        nameEdit->setFocus();
        return;
    }
    // Add other validations as needed (versions selected, etc.)

    QSettings settings("MinimalLauncher", "Instancias");
    // If name changed, we need to remove old group and save to new.
    // For simplicity, if name can change, the calling window (HomeWindow) should handle rename logic (remove old, add new).
    // Here, we assume originalInstanceName is the key for saving.
    // If nameEdit is read-only, originalInstanceName == currentName.

    settings.beginGroup(QString("instance_%1").arg(originalInstanceName));

    // If name *can* be changed, and it *has* changed:
    // This simple save will just update the content of the *original* instance's settings group.
    // A true rename would involve removing the old settings group and creating a new one.
    // For this example, we'll just update. If name is editable, signal needs to inform HomeWindow.
    settings.setValue("nombre", currentName);
    settings.setValue("tipo", selectedTipo());

    QString currentSelectedMCVersionData = minecraftVersionCombo->currentData().toString();
    if(currentSelectedMCVersionData.isEmpty()) currentSelectedMCVersionData = selectedMinecraftVersion().split(" ").first();

    QString currentSelectedModLoaderVersionDisplay = selectedModLoaderVersion();
    // For modVerToSave, we want the raw version number if possible, not "N/A" or "---" unless it's vanilla
    QString currentModLoaderVersionRaw = currentSelectedModLoaderVersionDisplay.split(" ").first();
    if (currentSelectedModLoaderVersionDisplay == "---" || currentSelectedModLoaderVersionDisplay == "N/A") {
        currentModLoaderVersionRaw = ""; // Store empty if it's a placeholder
    }


    bool mcVersionActuallyChanged = (currentSelectedMCVersionData != loadedMinecraftVersion);
    bool modLoaderActuallyChanged = false;
    if (selectedTipo() != "Vanilla") {
        // Compare against the originally loaded mod loader version string.
        // loadedModLoaderVersion would have stored the full display string like "X.Y.Z (Type)" or just "X.Y.Z"
        modLoaderActuallyChanged = (currentSelectedModLoaderVersionDisplay != loadedModLoaderVersion);
    }


    settings.setValue("version", currentSelectedMCVersionData);

    if (selectedTipo() == "Forge") {
        settings.setValue("forgeFullVersion", currentSelectedModLoaderVersionDisplay);
        settings.setValue("modVersion", currentModLoaderVersionRaw);
    } else if (selectedTipo() == "NeoForge") {
        settings.setValue("neoForgeFullVersion", currentSelectedModLoaderVersionDisplay);
        settings.setValue("modVersion", currentSelectedModLoaderVersionDisplay);
    } else { // Fabric, Quilt, Vanilla (where modVersionRaw will be empty or "---")
         settings.setValue("modVersion", currentModLoaderVersionRaw);
    }

    QString finalGameDir = gameDirectory();
    if (useSeparateGameDir()) {
        finalGameDir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft/instances/" + currentName;
        QDir dir(finalGameDir);
        if (!dir.exists()) dir.mkpath(".");
    } else if (finalGameDir.isEmpty()) {
        finalGameDir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft";
    }
    settings.setValue("gameDir", finalGameDir);
    settings.setValue("separateFolder", useSeparateGameDir());

    settings.setValue("width", resolutionWidth());
    settings.setValue("height", resolutionHeight());
    settings.setValue("fullscreen", isFullscreen());
    settings.setValue("ram", allocatedRam());
    settings.setValue("javaPath", javaExecutable());
    settings.setValue("jvmArgs", jvmArguments());
    settings.setValue("launcherVisibility", launcherVisibility());
    settings.setValue("compatibility", compatibilityMode());
    // Preserve original loaded metadata for paths and installation status
    settings.setValue("clientJarPath", loadedClientJarPath);
    settings.setValue("assetIndexUrl", loadedAssetIndexUrlString);
    settings.setValue("mainClass", loadedMainClass);
    settings.setValue("minecraftArguments", loadedMinecraftArguments);
    settings.setValue("installerJarPath", loadedInstallerJarPath);
    settings.setValue("modInstalled", wasModInstalledFlag); // Corrected member name
    settings.setValue("quiltRequiresManualInstall", quiltRequiresManualInstallFlag); // Added saving


    settings.endGroup();
    settings.sync();

    if (mcVersionActuallyChanged || modLoaderActuallyChanged) {
        QMessageBox::information(this, "Cambios Guardados",
            "Los cambios en la configuración de la instancia se han guardado.\n\n"
            "Sin embargo, la versión de Minecraft o del Modloader ha cambiado. "
            "Es posible que la instancia no funcione correctamente sin reinstalar o actualizar manualmente los archivos. "
            "La funcionalidad de actualización avanzada estará disponible más adelante.");
    } else {
        QMessageBox::information(this, "Guardado", "Instalación '" + currentName + "' guardada.");
    }
    emit instanceSaved(originalInstanceName, currentName);
}

void NewEditInstanceWidget::requestInstanceDelete() {
    if (QMessageBox::question(this, "Confirmar Borrado",
                              "¿Estás seguro de que quieres borrar la instalación '" + originalInstanceName + "'?\n¡Esta acción no se puede deshacer!",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
        emit deleteClicked(originalInstanceName);
    }
}

// --- VersionFetcher Handlers ---
void NewEditInstanceWidget::handleVanillaVersions(const QStringList &versions, const QStringList &versionTypes) {
    if (tipoCombo->currentText() != "Vanilla") { versionDataBeingLoaded = false; return; }
    clearMinecraftVersionCombo();
    for (int i = 0; i < versions.size(); ++i) {
        minecraftVersionCombo->addItem(QString("%1 (%2)").arg(versions.at(i), versionTypes.at(i)), versions.at(i));
    }
    statusLabel->setText("Seleccione una versión de Vanilla.");
    if (versionDataBeingLoaded) {
        int idx = minecraftVersionCombo->findData(loadedMinecraftVersion);
        if (idx != -1) minecraftVersionCombo->setCurrentIndex(idx);
        else if (minecraftVersionCombo->count() > 1) minecraftVersionCombo->setCurrentIndex(1);
        versionDataBeingLoaded = false; // Vanilla has no mod loader, so loading is done
    } else if (minecraftVersionCombo->count() > 1) {
        minecraftVersionCombo->setCurrentIndex(1);
    }
}

void NewEditInstanceWidget::handleForgeVersions(const QMap<QString, QStringList> &forgeVersionMap) {
    if (tipoCombo->currentText() != "Forge") { versionDataBeingLoaded = false; return; }
    currentForgeVersionMap = forgeVersionMap;
    clearMinecraftVersionCombo();
    QStringList mcVers = forgeVersionMap.keys();
    std::sort(mcVers.begin(), mcVers.end(), [](const QString& a, const QString& b) { return a > b; });
    for(const QString& ver : mcVers) { minecraftVersionCombo->addItem(ver, ver); }
    modLoaderVersionLabel->show();
    modLoaderVersionCombo->show();
    statusLabel->setText("Seleccione una versión de Minecraft para Forge.");
    if (versionDataBeingLoaded) {
        int idx = minecraftVersionCombo->findData(loadedMinecraftVersion);
        if (idx != -1) minecraftVersionCombo->setCurrentIndex(idx); // This will trigger onMinecraftVersionComboChanged
        else if (minecraftVersionCombo->count() > 1) minecraftVersionCombo->setCurrentIndex(1);
        // versionDataBeingLoaded remains true until mod loader is also set
    } else if (minecraftVersionCombo->count() > 1) {
        minecraftVersionCombo->setCurrentIndex(1);
    }
}

void NewEditInstanceWidget::handleFabricGameVersions(const QStringList &mcVersions) {
    if (tipoCombo->currentText() != "Fabric") { versionDataBeingLoaded = false; return; }
    currentFabricMcVersions = mcVersions;
    clearMinecraftVersionCombo();
    for(const QString& ver : mcVersions) { minecraftVersionCombo->addItem(ver, ver); }
    modLoaderVersionLabel->show();
    modLoaderVersionCombo->show();
    statusLabel->setText("Seleccione una versión de Minecraft para Fabric.");
    if (versionDataBeingLoaded) {
        int idx = minecraftVersionCombo->findData(loadedMinecraftVersion);
        if (idx != -1) minecraftVersionCombo->setCurrentIndex(idx);
        else if (minecraftVersionCombo->count() > 1) minecraftVersionCombo->setCurrentIndex(1);
    } else if (minecraftVersionCombo->count() > 1) {
        minecraftVersionCombo->setCurrentIndex(1);
    }
    // Also ensure loader versions are populated if already available
    if (!currentFabricLoaderVersions.isEmpty() && minecraftVersionCombo->currentIndex() > 0) {
       onMinecraftVersionComboChanged(minecraftVersionCombo->currentData().toString());
    }
}

void NewEditInstanceWidget::handleFabricLoaderVersions(const QStringList &loaderVersions) {
    if (tipoCombo->currentText() != "Fabric") { /* versionDataBeingLoaded might be false here if type changed during fetch */ return; }
    currentFabricLoaderVersions = loaderVersions;
    if (minecraftVersionCombo->currentIndex() > 0 && minecraftVersionCombo->currentText() != "--- Seleccione Versión de MC ---") {
        onMinecraftVersionComboChanged(minecraftVersionCombo->currentData().toString());
    } else if (versionDataBeingLoaded) { // If MC version is still "--- Cargando ---" but loaders arrived
        clearModLoaderVersionCombo(); // Clear "--- Cargando ---"
        modLoaderVersionCombo->addItems(currentFabricLoaderVersions);
        if(modLoaderVersionCombo->count() > 0) modLoaderVersionCombo->setCurrentIndex(0);
        // Attempt to set loadedModLoaderVersion if this was the final piece of data
        int idx = modLoaderVersionCombo->findText(loadedModLoaderVersion);
        if (idx != -1) {
            modLoaderVersionCombo->setCurrentIndex(idx);
        }
        versionDataBeingLoaded = false; // Assume this is the last step for Fabric if MC is placeholder
    }
}

void NewEditInstanceWidget::handleQuiltGameVersions(const QStringList &mcVersions) {
    if (tipoCombo->currentText() != "Quilt") { versionDataBeingLoaded = false; return; }
    currentQuiltMcVersions = mcVersions;
    clearMinecraftVersionCombo();
    for(const QString& ver : mcVersions) { minecraftVersionCombo->addItem(ver, ver); }
    modLoaderVersionLabel->show();
    modLoaderVersionCombo->show();
    statusLabel->setText("Seleccione una versión de Minecraft para Quilt.");
     if (versionDataBeingLoaded) {
        int idx = minecraftVersionCombo->findData(loadedMinecraftVersion);
        if (idx != -1) minecraftVersionCombo->setCurrentIndex(idx);
        else if (minecraftVersionCombo->count() > 1) minecraftVersionCombo->setCurrentIndex(1);
    } else if (minecraftVersionCombo->count() > 1) {
        minecraftVersionCombo->setCurrentIndex(1);
    }
    if (!currentQuiltLoaderVersions.isEmpty() && minecraftVersionCombo->currentIndex() > 0) {
       onMinecraftVersionComboChanged(minecraftVersionCombo->currentData().toString());
    }
}

void NewEditInstanceWidget::handleQuiltLoaderVersions(const QStringList &loaderVersions) {
    if (tipoCombo->currentText() != "Quilt") { return; }
    currentQuiltLoaderVersions = loaderVersions;
    if (minecraftVersionCombo->currentIndex() > 0 && minecraftVersionCombo->currentText() != "--- Seleccione Versión de MC ---") {
        onMinecraftVersionComboChanged(minecraftVersionCombo->currentData().toString());
    } else if (versionDataBeingLoaded) {
        clearModLoaderVersionCombo();
        modLoaderVersionCombo->addItems(currentQuiltLoaderVersions);
         if(modLoaderVersionCombo->count() > 0) modLoaderVersionCombo->setCurrentIndex(0);
        int idx = modLoaderVersionCombo->findText(loadedModLoaderVersion);
        if (idx != -1) {
            modLoaderVersionCombo->setCurrentIndex(idx);
        }
        versionDataBeingLoaded = false;
    }
}

void NewEditInstanceWidget::handleNeoForgeVersions(const QMap<QString, QStringList> &neoForgeVersionMap) {
    if (tipoCombo->currentText() != "NeoForge") { versionDataBeingLoaded = false; return; }
    currentNeoForgeVersionMap = neoForgeVersionMap;
    clearMinecraftVersionCombo();
    QStringList mcVers = neoForgeVersionMap.keys();
    std::sort(mcVers.begin(), mcVers.end(), [](const QString& a, const QString& b) { return a > b; });
    for(const QString& ver : mcVers) { minecraftVersionCombo->addItem(ver, ver); }
    modLoaderVersionLabel->show();
    modLoaderVersionCombo->show();
    statusLabel->setText("Seleccione una versión de Minecraft para NeoForge.");
    if (versionDataBeingLoaded) {
        int idx = minecraftVersionCombo->findData(loadedMinecraftVersion);
        if (idx != -1) minecraftVersionCombo->setCurrentIndex(idx);
        else if (minecraftVersionCombo->count() > 1) minecraftVersionCombo->setCurrentIndex(1);
    } else if (minecraftVersionCombo->count() > 1) {
        minecraftVersionCombo->setCurrentIndex(1);
    }
}

void NewEditInstanceWidget::handleFetchError(const QString &errorString) {
    statusLabel->setText("Error: " + errorString);
    statusLabel->setStyleSheet("color: red;");
    QMessageBox::warning(this, "Error de Red", "No se pudieron obtener las versiones: " + errorString);
    QString currentType = tipoCombo->currentText();
    if (minecraftVersionCombo->count() <= 1 || minecraftVersionCombo->itemText(0).startsWith("--- Cargando")) {
         minecraftVersionCombo->clear();
         minecraftVersionCombo->addItem("Error al cargar");
         minecraftVersionCombo->setCurrentIndex(0);
    }
    if ((modLoaderVersionCombo->count() <=1 || modLoaderVersionCombo->itemText(0).startsWith("--- Cargando")) && currentType != "Vanilla"){
        modLoaderVersionCombo->clear();
        modLoaderVersionCombo->addItem("Error al cargar");
        modLoaderVersionCombo->setCurrentIndex(0);
    }
    versionDataBeingLoaded = false; // Stop loading process on error
}
