#include "NewCrearInstanceWidget.h"
#include <QFrame>
#include <QFileDialog>
#include <QStandardPaths>
#include <QMessageBox>
#include <QDebug>
#include <QSettings>
#include <QDir>
#include <QProcess>
#include <algorithm> // For std::sort
// For QDir().mkpath()

// Helper function (can be moved to a utility class later if needed)
#ifdef _WIN32
#include <windows.h>
static int getSystemRamGB()
{
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    GlobalMemoryStatusEx(&status);
    return static_cast<int>(status.ullTotalPhys / (1024 * 1024 * 1024));
}
#else
// Basic fallback for non-Windows, can be improved
static int getSystemRamGB()
{
    return 8; // Default to 8GB if not on Windows or more specific detection isn't implemented
}
#endif

NewCrearInstanceWidget::NewCrearInstanceWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    applyStyling();

    // Connect signals and slots
    connect(tipoCombo, &QComboBox::currentTextChanged, this, &NewCrearInstanceWidget::onTipoComboChanged);
    connect(minecraftVersionCombo, &QComboBox::currentTextChanged, this, &NewCrearInstanceWidget::onMinecraftVersionComboChanged);
    connect(browseDirBtn, &QToolButton::clicked, this, &NewCrearInstanceWidget::browseGameDirectory);
    connect(browseJavaBtn, &QToolButton::clicked, this, &NewCrearInstanceWidget::browseJavaExecutable);
    connect(advancedOptionsBtn, &QToolButton::toggled, this, &NewCrearInstanceWidget::toggleAdvancedOptions);
    connect(separateDirCheck, &QCheckBox::toggled, this, &NewCrearInstanceWidget::updateGameDirEditState);
    connect(createBtn, &QPushButton::clicked, this, &NewCrearInstanceWidget::finalizeInstanceCreation);
    connect(cancelBtn, &QPushButton::clicked, this, &NewCrearInstanceWidget::cancelClicked);
    // Initial state
    advancedGroup->setVisible(false);
    updateGameDirEditState(separateDirCheck->isChecked());

    versionFetcher = new VersionFetcher(this); // ✅ Correcto
    connect(versionFetcher, &VersionFetcher::vanillaVersionsFetched, this, &NewCrearInstanceWidget::handleVanillaVersions);
    connect(versionFetcher, &VersionFetcher::forgeVersionsFetched, this, &NewCrearInstanceWidget::handleForgeVersions);
    connect(versionFetcher, &VersionFetcher::fabricGameVersionsFetched, this, &NewCrearInstanceWidget::handleFabricGameVersions);
    connect(versionFetcher, &VersionFetcher::fabricLoaderVersionsFetched, this, &NewCrearInstanceWidget::handleFabricLoaderVersions);
    connect(versionFetcher, &VersionFetcher::fabricInstallerUrlFetched, this, [this](const QString &url){
        // This lambda captures the URL and stores it.
        // finalizeInstanceCreation will call handleFabricInstallerUrl directly with this stored URL.
        this->currentFabricInstallerUrl = url;
        qDebug() << "Fabric Installer URL received and stored:" << url;
        // If the creation process was waiting for this URL, it should be manually re-triggered or handled by a state machine.
        // For now, we assume selection happens before "Create" is pressed.
    });
    connect(versionFetcher, &VersionFetcher::quiltGameVersionsFetched, this, &NewCrearInstanceWidget::handleQuiltGameVersions);
    connect(versionFetcher, &VersionFetcher::quiltLoaderVersionsFetched, this, &NewCrearInstanceWidget::handleQuiltLoaderVersions);
    connect(versionFetcher, &VersionFetcher::quiltInstallerUrlFetched, this, [this](const QString &url){
        // This lambda captures the URL and stores it.
        // finalizeInstanceCreation will call handleQuiltInstallerUrl directly with this stored URL.
        this->currentQuiltInstallerUrl = url;
        qDebug() << "Quilt Installer URL received and stored:" << url;
    });
    connect(versionFetcher, &VersionFetcher::neoForgeVersionsFetched, this, &NewCrearInstanceWidget::handleNeoForgeVersions);
    connect(versionFetcher, &VersionFetcher::neoForgeInstallerUrlFetched, this, &NewCrearInstanceWidget::handleNeoForgeInstallerUrl);
    connect(versionFetcher, &VersionFetcher::fetchError, this, &NewCrearInstanceWidget::handleFetchError);

    // Installer/Download Process Signals (vanillaVersionFetcher is used for all downloads)
    // Correcto - usa versionFetcher, que ya tienes en tu .h
    connect(versionFetcher, &VersionFetcher::vanillaClientJarUrlFetched, this, &NewCrearInstanceWidget::handleVanillaClientJarUrl);
    connect(versionFetcher, &VersionFetcher::fileDownloadProgress, this, &NewCrearInstanceWidget::handleFileDownloadProgress);
    connect(versionFetcher, static_cast<void (VersionFetcher::*)(const QString &, bool, const QString &)>(&VersionFetcher::fileDownloadFinished),
            this, &NewCrearInstanceWidget::handleGenericInstallerDownloadFinished);
    // QProcess for installers
    installerProcess = new QProcess(this);
    connect(installerProcess, &QProcess::finished, this, &NewCrearInstanceWidget::onInstallerProcessFinished);
    connect(installerProcess, QOverload<QProcess::ProcessError>::of(&QProcess::errorOccurred), this, &NewCrearInstanceWidget::handleInstallerProcessError);
    connect(installerProcess, &QProcess::readyReadStandardOutput, this, &NewCrearInstanceWidget::readInstallerProcessOutput);
    connect(installerProcess, &QProcess::readyReadStandardError, this, &NewCrearInstanceWidget::readInstallerProcessErrorOutput);

    onTipoComboChanged(tipoCombo->currentText()); // Initial population for the default type
}

void NewCrearInstanceWidget::clearMinecraftVersionCombo()
{
    minecraftVersionCombo->clear();
    minecraftVersionCombo->addItem("--- Seleccione Versión ---");
}

void NewCrearInstanceWidget::clearModLoaderVersionCombo()
{
    modLoaderVersionCombo->clear();
    modLoaderVersionCombo->addItem("---"); // Placeholder for when no MC version is selected or no loaders apply
}

void NewCrearInstanceWidget::setupUi()
{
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

    titleLabel = new QLabel("Crear Nueva Instalación", this);
    titleLabel->setObjectName("titleLabel");
    scrollLayout->addWidget(titleLabel, 0, Qt::AlignCenter);

    statusLabel = new QLabel(" ", this); // Placeholder for status messages
    statusLabel->setObjectName("statusLabel");
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setFixedHeight(20); // Reserve some space
    scrollLayout->addWidget(statusLabel);

    // --- Basic Info Group ---
    basicInfoGroup = new QGroupBox("Información Básica", this);
    QFormLayout *basicInfoLayout = new QFormLayout(basicInfoGroup);
    nameEdit = new QLineEdit(this);
    nameEdit->setPlaceholderText("Mi Asombrosa Instancia");
    basicInfoLayout->addRow("Nombre de la Instalación:", nameEdit);
    tipoCombo = new QComboBox(this);
    tipoCombo->addItems({"Vanilla", "Forge", "Fabric", "Quilt", "NeoForge"});
    basicInfoLayout->addRow("Tipo de Instalación:", tipoCombo);
    scrollLayout->addWidget(basicInfoGroup);

    // --- Version Group ---
    versionGroup = new QGroupBox("Versión del Juego y Modloader", this);
    QFormLayout *versionLayout = new QFormLayout(versionGroup);
    minecraftVersionCombo = new QComboBox(this);
    minecraftVersionCombo->addItem("---"); // Placeholder
    versionLayout->addRow("Versión de Minecraft:", minecraftVersionCombo);
    modLoaderVersionLabel = new QLabel("Versión del Modloader:", this);
    modLoaderVersionCombo = new QComboBox(this);
    modLoaderVersionCombo->addItem("---"); // Placeholder
    versionLayout->addRow(modLoaderVersionLabel, modLoaderVersionCombo);
    scrollLayout->addWidget(versionGroup);

    // --- Game Directory Group ---
    gameDirGroup = new QGroupBox("Directorio del Juego", this);
    QVBoxLayout *gameDirVLayout = new QVBoxLayout(gameDirGroup);
    separateDirCheck = new QCheckBox("Usar directorio de juego separado", this);
    separateDirCheck->setChecked(true);
    gameDirVLayout->addWidget(separateDirCheck);
    QHBoxLayout *gameDirHLayout = new QHBoxLayout();
    gameDirEdit = new QLineEdit(this);
    gameDirEdit->setPlaceholderText("Directorio del juego (se autocompletará)");
    browseDirBtn = new QToolButton(this);
    browseDirBtn->setText("...");
    gameDirHLayout->addWidget(gameDirEdit, 1);
    gameDirHLayout->addWidget(browseDirBtn);
    gameDirVLayout->addLayout(gameDirHLayout);
    gameDirHelpLabel = new QLabel("Si está marcado, se creará una carpeta en '.minecraft/instances/<nombre>'.\nDesmárcalo para elegir una ubicación personalizada.", this);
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
    widthSpin->setValue(854);
    heightSpin = new QSpinBox(this);
    heightSpin->setRange(480, 4320);
    heightSpin->setValue(480);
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
    for (int i = 1; i <= totalRam; ++i)
    {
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
    // compatHelpLabel = new QLabel("Puede ser útil para algunos mods antiguos o sistemas específicos.", this);
    // compatHelpLabel->setObjectName("helpLabel");
    // advancedLayout->addRow("", compatHelpLabel); // No label row for checkbox help

    scrollLayout->addWidget(advancedGroup);
    scrollLayout->addStretch(1); // Pushes buttons to bottom if content is short

    // --- Action Buttons ---
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch(1);
    cancelBtn = new QPushButton("Cancelar", this);
    cancelBtn->setObjectName("cancelButton");
    createBtn = new QPushButton("Crear", this);
    createBtn->setObjectName("createButton");
    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addWidget(createBtn);

    // Installer Output Console (Optional UI)
    installerOutputConsole = new QTextEdit(this);
    installerOutputConsole->setReadOnly(true);
    installerOutputConsole->setLineWrapMode(QTextEdit::NoWrap);
    installerOutputConsole->setMaximumHeight(150); // Or some reasonable max height
    installerOutputConsole->hide();                // Initially hidden

    viewInstallerLogBtn = new QPushButton("Ver Registro del Instalador", this);
    viewInstallerLogBtn->setObjectName("viewLogButton");
    viewInstallerLogBtn->setCheckable(true);
    viewInstallerLogBtn->hide(); // Initially hidden
    connect(viewInstallerLogBtn, &QPushButton::toggled, installerOutputConsole, &QTextEdit::setVisible);

    QVBoxLayout *bottomLayout = new QVBoxLayout(); // Layout to hold buttons and console
    bottomLayout->addLayout(buttonLayout);
    bottomLayout->addWidget(viewInstallerLogBtn);
    bottomLayout->addWidget(installerOutputConsole);
    scrollLayout->addLayout(bottomLayout);
}

QFrame *NewCrearInstanceWidget::createSeparator()
{
    QFrame *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setFixedHeight(1);
    line->setStyleSheet("background-color: #444;"); // Or use QPalette
    return line;
}

void NewCrearInstanceWidget::applyStyling()
{
    // General styling (can be moved to a global stylesheet)
    this->setStyleSheet(R"(
        QWidget {
            background-color: #23272a; /* Dark background */
            color: #eaeaea; /* Light text */
            font-size: 14px;
        }
        QGroupBox {
            background-color: #2c2f33; /* Slightly lighter group boxes */
            border: 1px solid #444;
            border-radius: 8px;
            margin-top: 1em;
            padding: 1em;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 5px 0 5px;
            color: #338aff; /* Accent color for titles */
            font-weight: bold;
            background-color: #2c2f33; /* Match groupbox bg */
            border-radius: 4px; /* Optional: rounded corners for title background */
        }
        QLineEdit, QComboBox, QSpinBox, QTextEdit {
            background-color: #1e1e2e; /* Even darker input fields */
            color: #eaeaea;
            border: 1px solid #444;
            border-radius: 5px;
            padding: 6px;
            min-height: 20px; /* Ensure they are not too small */
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QTextEdit:focus {
            border: 1px solid #338aff; /* Accent color on focus */
        }
        QComboBox::drop-down {
            border: none;
        }
        QComboBox::down-arrow {
            image: url(:/icons/arrow_down.png); /* Add an icon for dropdown arrow */
        }
        QPushButton {
            min-height: 32px;
            border-radius: 6px;
            padding: 5px 15px;
            font-weight: bold;
        }
        QToolButton {
            background-color: #3a3f44;
            color: #eaeaea;
            border: 1px solid #555;
            border-radius: 5px;
            padding: 6px;
        }
        QToolButton:hover {
            background-color: #4a4f54;
        }
        QCheckBox {
            spacing: 5px; /* Space between checkbox and text */
        }
        QCheckBox::indicator {
            width: 16px;
            height: 16px;
        }
        QScrollArea {
            border: none; /* No border for the scroll area itself */
        }
    )");

    // Specific object styling
    titleLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #338aff; margin-bottom: 10px;");
    statusLabel->setStyleSheet("font-size: 12px; color: #aaa;");

    gameDirHelpLabel->setStyleSheet("font-size: 11px; color: #888; padding-left: 20px;");
    // compatHelpLabel->setStyleSheet("font-size: 11px; color: #888; padding-left: 20px;");

    advancedOptionsBtn->setStyleSheet(
        "QToolButton { border: none; color: #338aff; font-weight: normal; text-align: left; padding: 5px 0; }"
        "QToolButton::menu-indicator { image: none; }" // Hide if not a menu button
        "QToolButton:checked { /* Optional: style when checked */ }");
    advancedOptionsBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon); // If you add an icon later

    createBtn->setStyleSheet("background-color: #338aff; color: white;");
    cancelBtn->setStyleSheet("background-color: #4a4f54; color: #eaeaea;");
}

// --- Getters ---
QString NewCrearInstanceWidget::instanceName() const { return nameEdit->text().trimmed(); }
QString NewCrearInstanceWidget::selectedTipo() const { return tipoCombo->currentText(); }
QString NewCrearInstanceWidget::selectedMinecraftVersion() const { return minecraftVersionCombo->currentText(); }
QString NewCrearInstanceWidget::selectedModLoaderVersion() const { return modLoaderVersionCombo->currentText(); }
QString NewCrearInstanceWidget::gameDirectory() const { return gameDirEdit->text().trimmed(); }
bool NewCrearInstanceWidget::useSeparateGameDir() const { return separateDirCheck->isChecked(); }
int NewCrearInstanceWidget::resolutionWidth() const { return widthSpin->value(); }
int NewCrearInstanceWidget::resolutionHeight() const { return heightSpin->value(); }
bool NewCrearInstanceWidget::isFullscreen() const { return fullscreenCheck->isChecked(); }
QString NewCrearInstanceWidget::allocatedRam() const { return ramCombo->currentText(); }
QString NewCrearInstanceWidget::javaExecutable() const { return javaPathEdit->text().trimmed(); }
QString NewCrearInstanceWidget::jvmArguments() const { return jvmArgsEdit->toPlainText().trimmed(); }
QString NewCrearInstanceWidget::launcherVisibility() const { return launcherVisCombo->currentText(); }
bool NewCrearInstanceWidget::compatibilityMode() const { return compatCheck->isChecked(); }

// --- Slots Implementation (Placeholders for now) ---
void NewCrearInstanceWidget::onTipoComboChanged(const QString &type)
{
    qDebug() << "Tipo changed to:" << type;
    clearMinecraftVersionCombo();
    clearModLoaderVersionCombo();
    statusLabel->setText("Obteniendo versiones de Minecraft para " + type + "...");

    bool isVanilla = (type == "Vanilla");
    modLoaderVersionLabel->setVisible(!isVanilla);
    modLoaderVersionCombo->setVisible(!isVanilla);

    if (type == "Vanilla")
    {
        versionFetcher->fetchVanillaVersions();
    }
    else if (type == "Forge")
    {
        versionFetcher->fetchForgeVersions();
    }
    else if (type == "Fabric")
    {
        versionFetcher->fetchFabricVersions(); // Fetches game, loader, and installer
    }
    else if (type == "Quilt")
    {
        versionFetcher->fetchQuiltVersions(); // Fetches game and loader
    }
    else if (type == "NeoForge")
    {
        versionFetcher->fetchNeoForgeVersions();
    }
    else
    {
        statusLabel->setText("Tipo de instalación no soportado para carga de versiones.");
        minecraftVersionCombo->addItem("N/A");
    }
}

void NewCrearInstanceWidget::onMinecraftVersionComboChanged(const QString &mcVersion)
{
    qDebug() << "MC Version changed to:" << mcVersion;
    clearModLoaderVersionCombo();
    QString currentType = tipoCombo->currentText();

    if (mcVersion.startsWith("--- Seleccione") || mcVersion.isEmpty())
    {
        statusLabel->setText("Seleccione una versión de Minecraft.");
        return;
    }

    statusLabel->setText("Obteniendo versiones de Modloader para " + currentType + " " + mcVersion + "...");

    if (currentType == "Forge")
    {
        if (currentForgeVersionMap.contains(mcVersion))
        {
            modLoaderVersionCombo->addItems(currentForgeVersionMap.value(mcVersion));
            statusLabel->setText("Seleccione una versión de Forge para " + mcVersion + ".");
        }
        else
        {
            modLoaderVersionCombo->addItem("N/A");
            statusLabel->setText("No hay versiones de Forge para " + mcVersion + ".");
        }
    }
    else if (currentType == "Fabric")
    {
        // Fabric loaders are generally cross-compatible; list all stable ones.
        if (!currentFabricLoaderVersions.isEmpty())
        {
            modLoaderVersionCombo->addItems(currentFabricLoaderVersions);
            statusLabel->setText("Seleccione una versión de Fabric Loader.");
        }
        else
        {
            modLoaderVersionCombo->addItem("Cargando..."); // In case loaders haven't arrived yet
        }
    }
    else if (currentType == "Quilt")
    {
        // Quilt loaders are also generally cross-compatible.
        if (!currentQuiltLoaderVersions.isEmpty())
        {
            modLoaderVersionCombo->addItems(currentQuiltLoaderVersions);
            statusLabel->setText("Seleccione una versión de Quilt Loader.");
        }
        else
        {
            modLoaderVersionCombo->addItem("Cargando...");
        }
    }
    else if (currentType == "NeoForge")
    {
        if (currentNeoForgeVersionMap.contains(mcVersion))
        {
            modLoaderVersionCombo->addItems(currentNeoForgeVersionMap.value(mcVersion));
            statusLabel->setText("Seleccione una versión de NeoForge para " + mcVersion + ".");
        }
        else
        {
            modLoaderVersionCombo->addItem("N/A");
            statusLabel->setText("No hay versiones de NeoForge para " + mcVersion + ".");
        }
    }
    else
    {                                          // Vanilla or unhandled
        modLoaderVersionCombo->addItem("---"); // Should be hidden anyway
        statusLabel->setText("Seleccione una versión de " + currentType + ".");
    }
    if (modLoaderVersionCombo->count() > 0)
        modLoaderVersionCombo->setCurrentIndex(0);
}

void NewCrearInstanceWidget::browseGameDirectory()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Seleccionar Directorio del Juego",
                                                    gameDirEdit->text().isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::HomeLocation) : gameDirEdit->text());
    if (!dir.isEmpty())
    {
        gameDirEdit->setText(dir);
        separateDirCheck->setChecked(false); // User selected a custom path
    }
}

void NewCrearInstanceWidget::browseJavaExecutable()
{
    QString file = QFileDialog::getOpenFileName(this, "Seleccionar Ejecutable de Java",
                                                javaPathEdit->text().isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::HomeLocation) : QFileInfo(javaPathEdit->text()).path());
    if (!file.isEmpty())
    {
        javaPathEdit->setText(file);
    }
}

void NewCrearInstanceWidget::toggleAdvancedOptions(bool checked)
{
    advancedGroup->setVisible(checked);
    advancedOptionsBtn->setText(checked ? "Opciones Avanzadas ▲" : "Opciones Avanzadas ▼");
}

void NewCrearInstanceWidget::updateGameDirEditState(bool checked)
{
    gameDirEdit->setReadOnly(checked);
    browseDirBtn->setEnabled(!checked);
    if (checked && !nameEdit->text().isEmpty())
    {
        QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft/instances/" + nameEdit->text().trimmed();
        gameDirEdit->setText(defaultPath);
    }
    else if (checked)
    {
        gameDirEdit->setText(QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft/instances/");
    }
    // Consider connecting nameEdit's textChanged to update this if `checked` is true.
}

void NewCrearInstanceWidget::finalizeInstanceCreation()
{
    QString name = instanceName();
    if (name.isEmpty())
    {
        QMessageBox::warning(this, "Nombre Requerido", "Por favor, introduce un nombre para la instalación.");
        nameEdit->setFocus();
        return;
    }

    if (selectedMinecraftVersion() == "---" || selectedMinecraftVersion().startsWith("--- Fetching ---"))
    {
        QMessageBox::warning(this, "Versión Requerida", "Por favor, selecciona una versión de Minecraft.");
        return;
    }

    if (selectedTipo() != "Vanilla" && (selectedModLoaderVersion() == "---" || selectedModLoaderVersion().startsWith("--- Fetching ---")))
    {
        QMessageBox::warning(this, "Versión de Modloader Requerida", "Por favor, selecciona una versión del modloader.");
        return;
    }

    // After existing validations (instance name, Minecraft version, modloader version)

    currentlyDownloadingForType = tipoCombo->currentText();

    // Use currentData for raw version if available, otherwise parse from text
    currentModMcVersion = minecraftVersionCombo->currentData().toString();
    if (currentModMcVersion.isEmpty() || currentModMcVersion.startsWith("---")) {
        // Fallback to parsing text if currentData is not set or is placeholder
        currentModMcVersion = minecraftVersionCombo->currentText().split(" ").first();
    }

    currentModSelectedVersionString = modLoaderVersionCombo->currentText().split(" ").first();
    if (currentModSelectedVersionString == "---") {
        currentModSelectedVersionString = ""; // Handle placeholder for Vanilla or if no modloader selected/needed
    }

    // Determine instancePathForDownload
    if (separateDirCheck->isChecked()) {
        QString baseName = nameEdit->text().trimmed();
        if (baseName.isEmpty()) { // Should have been caught by earlier validation
             QMessageBox::warning(this, "Nombre Requerido", "El nombre de la instancia no puede estar vacío.");
             nameEdit->setFocus();
             return;
        }
        instancePathForDownload = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft/instances/" + baseName;
    } else if (!gameDirEdit->text().trimmed().isEmpty()) {
        instancePathForDownload = gameDirEdit->text().trimmed();
    } else {
        // This case: separateDirCheck is NOT checked, AND gameDirEdit is EMPTY
        QMessageBox::warning(this, "Directorio Inválido", "Por favor, especifica un directorio de juego válido o desmarca la opción y completa el nombre de la instancia.");
        gameDirEdit->setFocus(); // Or nameEdit if separateDir is intended
        return;
    }

    // Create the instancePathForDownload directory
    QDir dir(instancePathForDownload);
    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            QMessageBox::critical(this, "Error de Directorio", "No se pudo crear el directorio: " + instancePathForDownload);
            return;
        }
    }

    // Disable buttons
    createBtn->setEnabled(false);
    cancelBtn->setEnabled(false);

    statusLabel->setText("Iniciando creación de instancia...");

    // Switch-like structure based on currentlyDownloadingForType
    if (currentlyDownloadingForType == "Vanilla") {
        versionFetcher->fetchVanillaClientJarUrl(currentModMcVersion);
    } else if (currentlyDownloadingForType == "Forge") {
        // For Forge, currentModSelectedVersionString should be the full version string like "1.12.2-14.23.5.2859 Recommended"
        // The slot onMinecraftVersionComboChanged populates modLoaderVersionCombo with these full strings.
        // So, modLoaderVersionCombo->currentText() is the correct value to pass.
        versionFetcher->fetchForgeInstallerUrl(currentModMcVersion, modLoaderVersionCombo->currentText());
    } else if (currentlyDownloadingForType == "Fabric") {
        if (!currentFabricInstallerUrl.isEmpty() && QUrl(currentFabricInstallerUrl).isValid()) {
            // handleFabricInstallerUrl is a slot in this class that will take the URL and start the download.
            // It's already connected to versionFetcher's signal, but we call it directly if URL is already known.
            // Or rather, we trigger the download process which then calls handleFabricInstallerUrl.
            // The prompt asks to call `this->handleFabricInstallerUrl(currentFabricInstallerUrl);`
            // This implies `handleFabricInstallerUrl` is the one initiating the download.
             this->handleFabricInstallerUrl(currentFabricInstallerUrl); // Assuming this slot now initiates download with the stored URL.

        } else {
            QMessageBox::warning(this, "Error de Fabric", "No se encontró la URL del instalador de Fabric. Intenta seleccionar la versión de nuevo.");
            createBtn->setEnabled(true);
            cancelBtn->setEnabled(true);
            statusLabel->setText(" ");
            return;
        }
    } else if (currentlyDownloadingForType == "Quilt") {
         if (!currentQuiltInstallerUrl.isEmpty() && QUrl(currentQuiltInstallerUrl).isValid()) {
            // Similar to Fabric, call the handler that initiates the download with the stored URL.
            this->handleQuiltInstallerUrl(currentQuiltInstallerUrl);
        } else {
            QMessageBox::warning(this, "Error de Quilt", "No se encontró la URL del instalador de Quilt.");
            createBtn->setEnabled(true);
            cancelBtn->setEnabled(true);
            statusLabel->setText(" ");
            return;
        }
    } else if (currentlyDownloadingForType == "NeoForge") {
        // Similar to Forge, modLoaderVersionCombo->currentText() should hold the full NeoForge version string.
        versionFetcher->fetchNeoForgeInstallerUrl(currentModMcVersion, modLoaderVersionCombo->currentText());
    } else {
        QMessageBox::warning(this, "Error", "Tipo de instalación desconocido: " + currentlyDownloadingForType);
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        return;
    }
}

// --- Installer URL and Download Handlers ---

void NewCrearInstanceWidget::handleVanillaClientJarUrl(const QString &versionId, const QUrl &clientJarUrl, const QUrl &assetIndexUrl, const QString &mainClass, const QString &minecraftArguments)
{
    if (currentlyDownloadingForType != "Vanilla" || versionId != minecraftVersionCombo->currentData().toString())
    { // Use currentData for raw version
        qDebug() << "Stale Vanilla client JAR URL or wrong type/version, ignoring. Expected:" << currentlyDownloadingForType << minecraftVersionCombo->currentData().toString() << "Got:" << versionId;
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        if (viewInstallerLogBtn)
            viewInstallerLogBtn->hide();
        if (installerOutputConsole)
            installerOutputConsole->hide();
        return;
    }
    if (!clientJarUrl.isValid() || clientJarUrl.isEmpty())
    {
        QMessageBox::warning(this, "Error", "Failed to retrieve client JAR URL for Vanilla " + versionId);
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        if (viewInstallerLogBtn)
            viewInstallerLogBtn->hide();
        if (installerOutputConsole)
            installerOutputConsole->hide();
        return;
    }
    currentVanillaClientJarUrl = clientJarUrl;
    currentVanillaAssetIndexUrlString = assetIndexUrl.toString();
    currentVanillaMainClass = mainClass;
    currentVanillaMinecraftArguments = minecraftArguments;

    statusLabel->setText("Descargando JAR cliente de Minecraft " + versionId + "...");
    QString jarFileName = versionId + ".jar";
    // For Vanilla, downloadedInstallerPath is the final client JAR path
    downloadedInstallerPath = instancePathForDownload + "/" + jarFileName;

    // Directory creation is now handled in finalizeInstanceCreation before this slot is called.
    // QDir dir(instancePathForDownload);
    // if (!dir.exists() && !dir.mkpath("."))
    // {
    //     QMessageBox::critical(this, "Error de Directorio", "No se pudo crear el directorio: " + instancePathForDownload);
    //     createBtn->setEnabled(true);
    //     cancelBtn->setEnabled(true);
    //     statusLabel->setText(" ");
    //     return;
    // }

    versionFetcher->downloadFile(currentVanillaClientJarUrl, downloadedInstallerPath);
}

void NewCrearInstanceWidget::handleForgeInstallerUrl(const QUrl &installerUrl, const QString &mcVersion, const QString &forgeVersion)
{
    if (currentlyDownloadingForType != "Forge" || mcVersion != currentModMcVersion)
    {
        qDebug() << "Stale Forge installer URL or wrong type/version, ignoring.";
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        return;
    }
    if (!installerUrl.isValid() || installerUrl.isEmpty())
    {
        QMessageBox::warning(this, "Error", "No se pudo determinar la URL del instalador de Forge.");
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        return;
    }
    currentModInstallerUrl = installerUrl;
    statusLabel->setText(QString("Descargando instalador de Forge %1 para MC %2...").arg(forgeVersion, mcVersion));
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString fileName = QString("Forge-%1-%2-installer.jar").arg(mcVersion, forgeVersion.split(" ").first()); // Use only version number for filename
    downloadedInstallerPath = tempDir + "/" + fileName;
    versionFetcher->downloadFile(currentModInstallerUrl, downloadedInstallerPath);
}

void NewCrearInstanceWidget::handleFabricInstallerUrl(const QString &installerUrlStr)
{
    if (currentlyDownloadingForType != "Fabric")
    {
        qDebug() << "Stale Fabric installer URL or wrong type, ignoring.";
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        return;
    }
    QUrl installerUrl(installerUrlStr);
    if (!installerUrl.isValid() || installerUrl.isEmpty())
    {
        QMessageBox::warning(this, "Error", "No se pudo determinar la URL del instalador de Fabric.");
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        return;
    }
    currentModInstallerUrl = installerUrl;
    statusLabel->setText(QString("Descargando instalador de Fabric para MC %1...").arg(currentModMcVersion));
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    // Use a generic name or include loader version if available and desired
    QString fileName = QString("Fabric-installer-%1.jar").arg(currentModSelectedVersionString.split(" ").first());
    downloadedInstallerPath = tempDir + "/" + fileName;
    versionFetcher->downloadFile(currentModInstallerUrl, downloadedInstallerPath);
}

void NewCrearInstanceWidget::handleQuiltInstallerUrl(const QString &installerUrlStr)
{
    if (currentlyDownloadingForType != "Quilt")
    {
        qDebug() << "Stale Quilt installer URL or wrong type, ignoring.";
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        return;
    }
    QUrl installerUrl(installerUrlStr); // installerUrlStr is now the static URL from VersionFetcher
    if (!installerUrl.isValid() || installerUrl.isEmpty())
    { // This check should ideally not fail with a static URL
        QMessageBox::critical(this, "Error de Quilt", "URL del instalador de Quilt inválida o no recibida.");
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        finalizeInstanceCreationLogic(false, "URL del instalador de Quilt inválida o no recibida."); // Pass an error message// Indicate failure
        return;
    }
    currentModInstallerUrl = installerUrl; // Store it as QUrl
    statusLabel->setText(QString("Descargando instalador de Quilt para MC %1...").arg(currentModMcVersion));
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString fileName = QString("Quilt-installer-%1.jar").arg(currentModSelectedVersionString.split(" ").first());
    downloadedInstallerPath = tempDir + "/" + fileName;
    versionFetcher->downloadFile(currentModInstallerUrl, downloadedInstallerPath);
}

void NewCrearInstanceWidget::handleNeoForgeInstallerUrl(const QUrl &installerUrl, const QString &mcVersion, const QString &neoForgeVersion)
{
    if (currentlyDownloadingForType != "NeoForge" || mcVersion != currentModMcVersion)
    {
        qDebug() << "Stale NeoForge installer URL or wrong type/version, ignoring.";
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        return;
    }
    if (!installerUrl.isValid() || installerUrl.isEmpty())
    {
        QMessageBox::warning(this, "Error", "No se pudo determinar la URL del instalador de NeoForge.");
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText(" ");
        return;
    }
    currentModInstallerUrl = installerUrl;
    statusLabel->setText(QString("Descargando instalador de NeoForge %1 para MC %2...").arg(neoForgeVersion, mcVersion));
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString fileName = QString("NeoForge-%1-installer.jar").arg(neoForgeVersion);
    downloadedInstallerPath = tempDir + "/" + fileName;
    versionFetcher->downloadFile(currentModInstallerUrl, downloadedInstallerPath);
}

void NewCrearInstanceWidget::handleFileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal > 0)
    {
        double megsReceived = static_cast<double>(bytesReceived) / (1024.0 * 1024.0);
        double megsTotal = static_cast<double>(bytesTotal) / (1024.0 * 1024.0);
        statusLabel->setText(QString("Descargando (%1): %2MB / %3MB (%4%)")
                                 .arg(currentlyDownloadingForType)
                                 .arg(megsReceived, 0, 'f', 1)
                                 .arg(megsTotal, 0, 'f', 1)
                                 .arg(static_cast<int>((static_cast<double>(bytesReceived) / static_cast<double>(bytesTotal)) * 100.0)));
    }
    else if (bytesReceived > 0)
    {
        statusLabel->setText(QString("Descargando (%1): %2MB...").arg(currentlyDownloadingForType).arg(static_cast<double>(bytesReceived) / (1024.0 * 1024.0), 0, 'f', 1));
    }
}

void NewCrearInstanceWidget::handleGenericInstallerDownloadFinished(const QString &savePath, bool success, const QString &errorString)
{
    // Buttons are re-enabled in onInstallerProcessFinished or here if download fails before process starts

    if (success)
    {
        if (currentlyDownloadingForType == "Vanilla")
        {
            statusLabel->setText("Descarga del cliente Vanilla completa.");
            // Vanilla doesn't have a separate installer to run, proceed to finalize settings
            finalizeInstanceCreationLogic(true, savePath);
            createBtn->setEnabled(true); // Re-enable here as no further process step
            cancelBtn->setEnabled(true);
        }
        else
        { // Modded installers
            statusLabel->setText("Ejecutando instalador de " + currentlyDownloadingForType + "...");
            downloadedInstallerPath = savePath; // Keep track of the downloaded installer

            QString javaExecutablePath = javaExecutable().isEmpty() ? "java" : javaExecutable();
            QStringList arguments;
            arguments << "-jar" << downloadedInstallerPath;

            // Ensure instancePathForDownload is set correctly before this point by finalizeInstanceCreation
            // which is called before any download starts.
            if (instancePathForDownload.isEmpty())
            { // Should not happen if finalizeInstanceCreation was called
                QMessageBox::critical(this, "Error Interno", "La ruta de la instancia no está definida antes de ejecutar el instalador.");
                createBtn->setEnabled(true);
                cancelBtn->setEnabled(true);
                statusLabel->setText(" ");
                if (viewInstallerLogBtn)
                    viewInstallerLogBtn->hide();
                if (installerOutputConsole)
                    installerOutputConsole->hide();
                return;
            }

            if (currentlyDownloadingForType == "Forge")
            {
                arguments << "--installClient" << instancePathForDownload;
            }
            else if (currentlyDownloadingForType == "Fabric")
            {
                arguments << "client" << "-dir" << instancePathForDownload << "-mcversion" << currentModMcVersion;
            }
            else if (currentlyDownloadingForType == "Quilt")
            {
                arguments << "install" << "client" << currentModMcVersion << currentModSelectedVersionString.split(" ").first() << QString("--install-dir=%1").arg(instancePathForDownload) << "--no-profile";
            }
            else if (currentlyDownloadingForType == "NeoForge")
            {
                arguments << "--installClient" << instancePathForDownload;
            }

            if (installerOutputConsole)
            {
                installerOutputConsole->clear();
                viewInstallerLogBtn->setChecked(true);
                viewInstallerLogBtn->show();
                installerOutputConsole->show();
            }
            if (viewInstallerLogBtn)
                viewInstallerLogBtn->setEnabled(false); // Disable while process runs

            installerProcess->setWorkingDirectory(QFileInfo(downloadedInstallerPath).absolutePath());
            qDebug() << "Starting installer:" << javaExecutablePath << arguments.join(" ");
            installerProcess->start(javaExecutablePath, arguments);
            // Buttons will be re-enabled in onInstallerProcessFinished or handleInstallerProcessError
        }
    }
    else
    {
        statusLabel->setText("Descarga fallida: " + errorString);
        QMessageBox::critical(this, "Descarga Fallida", errorString);
        finalizeInstanceCreationLogic(false, errorString); // This is the line to change
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        if (viewInstallerLogBtn)
            viewInstallerLogBtn->hide();
        if (installerOutputConsole)
            installerOutputConsole->hide();
    }
}

// Moved finalizeInstanceCreationLogic before handleGenericInstallerDownloadFinished
void NewCrearInstanceWidget::finalizeInstanceCreationLogic(bool successfulOperation, const QString &relevantPath)
{
    // This new method centralizes saving settings after download attempt (or if no download needed e.g. Quilt no URL)
    // 'successfulOperation' indicates if the preceding step (download or install) was successful.
    // 'relevantPath' is the path to the downloaded client JAR (Vanilla) or the downloaded installer (modded).

    if (!successfulOperation)
    {
        QMessageBox::critical(this, "Error", "No se pudo completar la operación necesaria para " + currentlyDownloadingForType + ".");
        createBtn->setEnabled(true);
        cancelBtn->setEnabled(true);
        statusLabel->setText("Falló la creación de la instancia.");
        if (viewInstallerLogBtn)
            viewInstallerLogBtn->hide();
        if (installerOutputConsole)
            installerOutputConsole->hide();
        return;
    }

    // Removed Quilt-specific empty path checks here as Quilt now always attempts download & install.
    // If download or install failed for Quilt, successfulOperation would be false.

    QSettings settings("MinimalLauncher", "Instancias");
    QString name = instanceName().trimmed();
    QString group = QString("instance_%1").arg(name);

    settings.beginGroup(group);
    settings.setValue("nombre", name);
    settings.setValue("tipo", currentlyDownloadingForType);

    QString mcVersionToSave = minecraftVersionCombo->currentData().toString();
    if (mcVersionToSave.isEmpty())
        mcVersionToSave = selectedMinecraftVersion().split(" ").first();
    settings.setValue("version", mcVersionToSave);

    settings.setValue("modVersion", selectedModLoaderVersion().split(" ").first());

    QString finalGameDir = instancePathForDownload;
    if (!useSeparateGameDir() && !gameDirectory().isEmpty())
    {
        finalGameDir = gameDirectory();
    }
    else if (!useSeparateGameDir() && gameDirectory().isEmpty())
    {
        finalGameDir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft";
    }
    if (useSeparateGameDir())
        finalGameDir = instancePathForDownload;

    QDir().mkpath(finalGameDir);

    settings.setValue("gameDir", finalGameDir);
    settings.setValue("separateFolder", useSeparateGameDir());

    if (currentlyDownloadingForType == "Vanilla" && successfulOperation)
    {
        settings.setValue("clientJarPath", QDir(finalGameDir).filePath(QFileInfo(relevantPath).fileName()));
        settings.setValue("assetIndexUrl", currentVanillaAssetIndexUrlString);
        settings.setValue("mainClass", currentVanillaMainClass);
        settings.setValue("minecraftArguments", currentVanillaMinecraftArguments);
    }
    else if (successfulOperation && !relevantPath.isEmpty())
    {
        settings.setValue("installerJarPath", relevantPath);
        settings.setValue("modInstalled", true); // This flag indicates installer ran successfully.
        if (currentlyDownloadingForType == "Forge")
            settings.setValue("forgeFullVersion", currentModSelectedVersionString);
        if (currentlyDownloadingForType == "NeoForge")
            settings.setValue("neoForgeFullVersion", currentModSelectedVersionString);
        if (currentlyDownloadingForType == "Fabric")
            settings.setValue("fabricLoaderVersion", selectedModLoaderVersion().split(" ").first());
        if (currentlyDownloadingForType == "Quilt")
        {
            settings.setValue("quiltLoaderVersion", selectedModLoaderVersion().split(" ").first());
            settings.remove("quiltRequiresManualInstall"); // Remove this flag as install is now attempted
        }
    }
    // The case for (currentlyDownloadingForType == "Quilt" && relevantPath.isEmpty()) is removed
    // as Quilt installation is now always attempted if a URL is provided (which it is, statically).
    // If that process fails, successfulOperation will be false.

    settings.setValue("width", resolutionWidth());
    settings.setValue("height", resolutionHeight());
    settings.setValue("fullscreen", isFullscreen());
    settings.setValue("ram", allocatedRam());
    settings.setValue("javaPath", javaExecutable());
    settings.setValue("jvmArgs", jvmArguments());
    settings.setValue("launcherVisibility", launcherVisibility());
    settings.setValue("compatibility", compatibilityMode());
    settings.endGroup();
    settings.sync();

    emit instanceCreated(name);
    createBtn->setEnabled(true);
    cancelBtn->setEnabled(true);
    statusLabel->setText("¡Instancia '" + name + "' creada con éxito!");
    if (viewInstallerLogBtn && !installerOutputConsole->toPlainText().isEmpty())
    {
        viewInstallerLogBtn->setText("Ver/Ocultar Registro (Finalizado)");
    }
    else if (viewInstallerLogBtn)
    {
        viewInstallerLogBtn->hide();
    }
}

void NewCrearInstanceWidget::handleNeoForgeVersions(const QMap<QString, QStringList> &neoForgeVersionMap)
{
    qDebug() << "Received NeoForge versions for" << neoForgeVersionMap.keys().size() << "MC versions.";
    currentNeoForgeVersionMap = neoForgeVersionMap;
    if (tipoCombo->currentText() != "NeoForge")
        return; // Stale reply guard

    clearVersionCombo();

    if (currentNeoForgeVersionMap.isEmpty())
    {
        minecraftVersionCombo->addItem("No MC versions for NeoForge found");
    }
    else
    {
        QStringList mcVersions = currentNeoForgeVersionMap.keys();
        // Sort MC versions if needed, NeoForge map keys might already be in a reasonable order or need specific sorting.
        std::sort(mcVersions.begin(), mcVersions.end(), [](const QString &a, const QString &b)
                  {
                      return a > b; // Descending order
                  });
        for (const QString &ver : mcVersions)
        {
            minecraftVersionCombo->addItem(ver, ver);
        }
    }

    if (minecraftVersionCombo->count() > 1)
    {                                              // If more than just placeholder
        minecraftVersionCombo->setCurrentIndex(1); // Select first actual version
    }
    else if (versionCombo->count() == 1 && minecraftVersionCombo->itemText(0) != "--- Seleccione Versión ---")
    {
        // This case should ideally not happen if clearMinecraftVersionCombo works
        minecraftVersionCombo->setCurrentIndex(0);
    }
    else
    {                                                     // Only placeholder or empty after filtering
        clearMinecraftVersionCombo();                     // Ensure it's just the placeholder
        minecraftVersionCombo->addItem("No compatibles"); // Or similar
        minecraftVersionCombo->setCurrentIndex(0);
    }
}
// Note: finalizeInstanceCreationLogic was moved before handleGenericInstallerDownloadFinished
// as it's called by it. The QProcess handlers are now correctly placed at the end.
// Implementaciones para resolver errores de enlace
void NewCrearInstanceWidget::handleVanillaVersions(const QStringList &versions, const QStringList &types)
{
    clearMinecraftVersionCombo();
    for (const QString &version : versions) {
        minecraftVersionCombo->addItem(version, version);
    }
    statusLabel->setText("Seleccione una versión de Minecraft");
}

void NewCrearInstanceWidget::handleForgeVersions(const QMap<QString, QStringList> &versions)
{
    currentForgeVersionMap = versions;
    clearMinecraftVersionCombo();
    
    QStringList mcVersions = versions.keys();
    std::sort(mcVersions.begin(), mcVersions.end(), [](const QString &a, const QString &b) {
        return a > b; // Versiones más recientes primero
    });
    
    for (const QString &version : mcVersions) {
        minecraftVersionCombo->addItem(version, version);
    }
    statusLabel->setText("Seleccione una versión de Minecraft");
}

void NewCrearInstanceWidget::handleFabricGameVersions(const QStringList &versions)
{
    currentFabricGameVersions = versions;
    clearMinecraftVersionCombo();
    
    for (const QString &version : versions) {
        minecraftVersionCombo->addItem(version, version);
    }
    statusLabel->setText("Seleccione una versión de Minecraft");
}

void NewCrearInstanceWidget::handleFabricLoaderVersions(const QStringList &versions)
{
    currentFabricLoaderVersions = versions;
    statusLabel->setText("Versiones de Fabric Loader disponibles");
}

void NewCrearInstanceWidget::handleQuiltGameVersions(const QStringList &versions)
{
    currentQuiltGameVersions = versions;
    clearMinecraftVersionCombo();
    
    for (const QString &version : versions) {
        minecraftVersionCombo->addItem(version, version);
    }
    statusLabel->setText("Seleccione una versión de Minecraft");
}

void NewCrearInstanceWidget::handleQuiltLoaderVersions(const QStringList &versions)
{
    currentQuiltLoaderVersions = versions;
    statusLabel->setText("Versiones de Quilt Loader disponibles");
}

void NewCrearInstanceWidget::handleFetchError(const QString &errorMessage)
{
    statusLabel->setText("Error: " + errorMessage);
    QMessageBox::warning(this, "Error de red", errorMessage);
}

void NewCrearInstanceWidget::onInstallerProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    createBtn->setEnabled(true);
    cancelBtn->setEnabled(true);
    
    if (exitStatus == QProcess::NormalExit && exitCode == 0) {
        statusLabel->setText("Instalación completada con éxito");
        finalizeInstanceCreationLogic(true, downloadedInstallerPath);
    } else {
        statusLabel->setText("Error en la instalación (código: " + QString::number(exitCode) + ")");
        QMessageBox::critical(this, "Error de instalación", 
                             "El instalador falló con código de salida: " + QString::number(exitCode));
    }
    
    if (viewInstallerLogBtn) {
        viewInstallerLogBtn->setText("Ver/Ocultar Registro");
        viewInstallerLogBtn->setEnabled(true);
    }
}

void NewCrearInstanceWidget::handleInstallerProcessError(QProcess::ProcessError error)
{
    createBtn->setEnabled(true);
    cancelBtn->setEnabled(true);
    statusLabel->setText("Error en el proceso de instalación");
    
    QString errorMsg;
    switch (error) {
        case QProcess::FailedToStart: errorMsg = "No se pudo iniciar el instalador"; break;
        case QProcess::Crashed: errorMsg = "El instalador se cerró inesperadamente"; break;
        case QProcess::Timedout: errorMsg = "Tiempo de espera agotado"; break;
        case QProcess::WriteError: errorMsg = "Error al escribir en el instalador"; break;
        case QProcess::ReadError: errorMsg = "Error al leer del instalador"; break;
        default: errorMsg = "Error desconocido";
    }
    
    QMessageBox::critical(this, "Error del instalador", errorMsg);
}

void NewCrearInstanceWidget::readInstallerProcessOutput()
{
    installerOutputConsole->append(installerProcess->readAllStandardOutput());
}

void NewCrearInstanceWidget::readInstallerProcessErrorOutput()
{
    installerOutputConsole->append(installerProcess->readAllStandardError());
}

void NewCrearInstanceWidget::clearVersionCombo()
{
    clearMinecraftVersionCombo();
}