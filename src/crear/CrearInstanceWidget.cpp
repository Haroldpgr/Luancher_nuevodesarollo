#include "CrearInstanceWidget.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QFileDialog>
#include <QGroupBox>
#include <QDesktopServices>
#include <QUrl>
#include <QDebug>
#include <QStandardPaths>
#include <QSettings>
#include <QDir>
#include <QMessageBox>
#include <windows.h>

// RAM total del sistema
static int getSystemRamGB() {
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    GlobalMemoryStatusEx(&status);
    return static_cast<int>(status.ullTotalPhys / (1024 * 1024 * 1024));
}

CrearInstanceWidget::CrearInstanceWidget(QWidget *parent)
    : QWidget(parent)
{
    setStyleSheet(R"(
        QWidget {
            background-color: #23272a;
            color: #eaeaea;
            font-size: 14px;
        }
        QLineEdit, QComboBox, QTextEdit, QSpinBox {
            background: #2c2f33;
            border-radius: 6px;
            padding: 6px;
            border: 1px solid #23272a;
        }
        QCheckBox {
            padding-left: 4px;
        }
        QPushButton {
            min-width: 80px;
            min-height: 32px;
            border-radius: 6px;
        }
        QPushButton#createBtn {
            background: #338aff;
            color: white;
            font-weight: bold;
        }
        QPushButton#cancelBtn {
            background: #23272a;
            color: #eaeaea;
            border: 1px solid #444;
        }
        QToolButton {
            background: #23272a;
            color: #338aff;
            border-radius: 6px;
            padding: 4px 8px;
            border: 1px solid #338aff;
        }
        QToolButton:hover {
            background: #338aff;
            color: #23272a;
        }
        QGroupBox {
            border: 1px solid #444;
            border-radius: 8px;
            margin-top: 1em;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top center;
            padding: 0 3px;
            color: #338aff;
            font-weight: bold;
        }
    )");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 24, 32, 24);
    mainLayout->setSpacing(16);

    titleLabel = new QLabel("Crear nueva instalación", this);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; margin-bottom: 8px;");
    mainLayout->addWidget(titleLabel);

    QFormLayout *form = new QFormLayout;
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);

    nameEdit = new QLineEdit(this);
    nameEdit->setPlaceholderText("Mi nueva instancia");
    form->addRow("Nombre de la instalación", nameEdit);

    QHBoxLayout *versionRow = new QHBoxLayout;
    tipoCombo = new QComboBox(this);
    tipoCombo->addItems({"Vanilla", "Forge", "Fabric", "Quilt", "NeoForge"});
    versionCombo = new QComboBox(this);
    versionCombo->addItems({"1.20.4", "1.20.1", "1.19.4", "1.18.2", "1.17.1", "1.16.5", "1.12.2"});
    modVersionCombo = new QComboBox(this);
    modVersionCombo->addItems({"-", "47.4.0 (Forge)", "0.15.11 (Fabric)"});
    versionRow->addWidget(tipoCombo, 1);
    versionRow->addWidget(versionCombo, 1);
    versionRow->addWidget(modVersionCombo, 1);
    QWidget *versionWidget = new QWidget(this);
    versionWidget->setLayout(versionRow);
    form->addRow("Versión", versionWidget);

    QHBoxLayout *dirRow = new QHBoxLayout;
    separateFolderCheck = new QCheckBox("Usar carpeta de instancia separada", this);
    separateFolderCheck->setChecked(true);
    gameDirEdit = new QLineEdit(this);
    gameDirEdit->setReadOnly(true);
    gameDirEdit->setPlaceholderText("Por defecto, dentro de .minecraft/instances");
    browseDirBtn = new QToolButton(this);
    browseDirBtn->setText("...");
    browseDirBtn->setEnabled(false);
    dirRow->addWidget(separateFolderCheck);
    dirRow->addWidget(gameDirEdit, 1);
    dirRow->addWidget(browseDirBtn);
    QWidget *dirWidget = new QWidget(this);
    dirWidget->setLayout(dirRow);
    form->addRow("Directorio del juego", dirWidget);

    connect(browseDirBtn, &QToolButton::clicked, this, &CrearInstanceWidget::browseGameDir);
    connect(separateFolderCheck, &QCheckBox::toggled, this, &CrearInstanceWidget::updateGameDirAccessibility);

    QLabel *dirHelp = new QLabel("Si dejas marcada la opción, se creará una carpeta dentro de '.minecraft/instances'.", this);
    dirHelp->setStyleSheet("color: #888; font-size: 11px;");
    dirHelp->setWordWrap(true);
    form->addRow("", dirHelp);
    mainLayout->addLayout(form);

    QToolButton *advancedBtn = new QToolButton(this);
    advancedBtn->setText("Más opciones");
    advancedBtn->setCheckable(true);
    advancedBtn->setChecked(false);
    advancedBtn->setStyleSheet("font-weight: bold; color: #338aff; text-align: left; border: none;");
    mainLayout->addWidget(advancedBtn, 0, Qt::AlignLeft);

    advancedGroup = new QGroupBox(this);
    advancedGroup->setTitle("Configuración Avanzada");
    QFormLayout *advForm = new QFormLayout(advancedGroup);

    QHBoxLayout *resRow = new QHBoxLayout;
    widthSpin = new QSpinBox(this);
    widthSpin->setRange(640, 3840);
    widthSpin->setValue(854);
    heightSpin = new QSpinBox(this);
    heightSpin->setRange(480, 2160);
    heightSpin->setValue(480);
    fullscreenCheck = new QCheckBox("Pantalla completa", this);
    resRow->addWidget(widthSpin);
    resRow->addWidget(new QLabel("x", this));
    resRow->addWidget(heightSpin);
    resRow->addWidget(fullscreenCheck);
    QWidget *resWidget = new QWidget(this);
    resWidget->setLayout(resRow);
    advForm->addRow("Resolución", resWidget);

    ramCombo = new QComboBox(this);
    ramCombo->addItem("AUTO (4GB)");
    int ramGB = getSystemRamGB();
    for (int gb = 1; gb <= ramGB; ++gb) {
        ramCombo->addItem(QString("%1 GB").arg(gb));
        if (gb < ramGB)
            ramCombo->addItem(QString("%1.5 GB").arg(gb));
    }
    ramCombo->setCurrentIndex(0);
    advForm->addRow("Memoria máxima (RAM)", ramCombo);

    compatCheck = new QCheckBox("Modo de compatibilidad", this);
    advForm->addRow(compatCheck);
    QLabel *compatHelp = new QLabel("Esta opción desactiva el sistema de skins.", this);
    compatHelp->setStyleSheet("color: #888; font-size: 11px;");
    compatHelp->setWordWrap(true);
    advForm->addRow(compatHelp);

    launcherVisCombo = new QComboBox(this);
    launcherVisCombo->addItems({"Ocultar el lanzador y volver a abrirlo", "Mantener abierto"});
    advForm->addRow("Visibilidad del lanzador", launcherVisCombo);

    QHBoxLayout *javaLayout = new QHBoxLayout();
    javaPathEdit = new QLineEdit(this);
    javaPathEdit->setPlaceholderText("Utilizar el tiempo de ejecución de Java incluido");
    javaBrowseBtn = new QToolButton(this);
    javaBrowseBtn->setText("...");
    javaLayout->addWidget(javaPathEdit);
    javaLayout->addWidget(javaBrowseBtn);
    advForm->addRow("Ejecutable de Java", javaLayout);
    connect(javaBrowseBtn, &QToolButton::clicked, this, &CrearInstanceWidget::browseJavaPath);

    jvmArgsEdit = new QTextEdit(this);
    jvmArgsEdit->setPlaceholderText("-XX:+UnlockExperimentalVMOptions ...");
    jvmArgsEdit->setFixedHeight(80);
    advForm->addRow("Argumentos JVM", jvmArgsEdit);

    advancedGroup->setLayout(advForm);
    advancedGroup->setVisible(false);
    mainLayout->addWidget(advancedGroup);

    connect(advancedBtn, &QToolButton::toggled, advancedGroup, &QGroupBox::setVisible);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    cancelBtn = new QPushButton("Cancelar", this);
    cancelBtn->setObjectName("cancelBtn");
    createBtn = new QPushButton("Crear", this);
    createBtn->setObjectName("createBtn");
    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addWidget(createBtn);
    mainLayout->addLayout(buttonLayout);

    connect(createBtn, &QPushButton::clicked, this, &CrearInstanceWidget::finalizeCreation);
    connect(cancelBtn, &QPushButton::clicked, this, [this]() { emit cancelClicked(); });
}

void CrearInstanceWidget::browseGameDir() {
    QString dir = QFileDialog::getExistingDirectory(this, "Selecciona el directorio del juego", QStandardPaths::writableLocation(QStandardPaths::HomeLocation));
    if (!dir.isEmpty()) {
        gameDirEdit->setText(dir);
        separateFolderCheck->setChecked(false);
        updateGameDirAccessibility(false);
    }
}

void CrearInstanceWidget::browseJavaPath() {
    QString file = QFileDialog::getOpenFileName(this, "Selecciona el ejecutable de Java", QStandardPaths::writableLocation(QStandardPaths::HomeLocation));
    if (!file.isEmpty()) javaPathEdit->setText(file);
}

void CrearInstanceWidget::updateGameDirAccessibility(bool checked) {
    gameDirEdit->setReadOnly(checked);
    browseDirBtn->setEnabled(!checked);
    if (checked) gameDirEdit->clear();
}

void CrearInstanceWidget::finalizeCreation() {
    QString name = instanceName().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "Error", "El nombre de la instalación no puede estar vacío.");
        return;
    }

    QSettings settings("MinimalLauncher", "Instancias");
    QString group = QString("instance_%1").arg(name);
    if (settings.childGroups().contains(group)) {
        QMessageBox::warning(this, "Error", "Ya existe una instalación con ese nombre.");
        return;
    }

    QString gameDir = selectedGameDir();
    if (useSeparateFolder()) {
        QString basePath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.minecraft/instances/" + name;
        QDir().mkpath(basePath);
        gameDir = basePath;
    }

    settings.beginGroup(group);
    settings.setValue("nombre", name);
    settings.setValue("tipo", selectedTipo());
    settings.setValue("version", selectedVersion());
    settings.setValue("modVersion", selectedModVersion());
    settings.setValue("gameDir", gameDir);
    settings.setValue("separateFolder", useSeparateFolder());
    settings.setValue("width", resolutionWidth());
    settings.setValue("height", resolutionHeight());
    settings.setValue("fullscreen", isFullscreen());
    settings.setValue("ram", ram());
    settings.setValue("compatibility", compatibilityMode());
    settings.setValue("launcherVisibility", launcherVisibility());
    settings.setValue("javaPath", javaPath());
    settings.setValue("jvmArgs", jvmArgs());
    settings.endGroup();
    settings.sync();

    emit instanceCreated(name);
}

// Getters...
QString CrearInstanceWidget::instanceName() const { return nameEdit->text(); }
QString CrearInstanceWidget::selectedTipo() const { return tipoCombo->currentText(); }
QString CrearInstanceWidget::selectedVersion() const { return versionCombo->currentText(); }
QString CrearInstanceWidget::selectedModVersion() const { return modVersionCombo->currentText(); }
QString CrearInstanceWidget::selectedGameDir() const { return gameDirEdit->text(); }
bool CrearInstanceWidget::useSeparateFolder() const { return separateFolderCheck->isChecked(); }
int CrearInstanceWidget::resolutionWidth() const { return widthSpin->value(); }
int CrearInstanceWidget::resolutionHeight() const { return heightSpin->value(); }
bool CrearInstanceWidget::isFullscreen() const { return fullscreenCheck->isChecked(); }
QString CrearInstanceWidget::ram() const { return ramCombo->currentText(); }
bool CrearInstanceWidget::compatibilityMode() const { return compatCheck->isChecked(); }
QString CrearInstanceWidget::launcherVisibility() const { return launcherVisCombo->currentText(); }
QString CrearInstanceWidget::javaPath() const { return javaPathEdit->text(); }
QString CrearInstanceWidget::jvmArgs() const { return jvmArgsEdit->toPlainText(); }

// Setters...
void CrearInstanceWidget::setInstanceName(const QString &name) { nameEdit->setText(name); }
void CrearInstanceWidget::setTipo(const QString &tipo) { int idx = tipoCombo->findText(tipo); if (idx >= 0) tipoCombo->setCurrentIndex(idx); }
void CrearInstanceWidget::setVersion(const QString &version) { int idx = versionCombo->findText(version); if (idx >= 0) versionCombo->setCurrentIndex(idx); }
void CrearInstanceWidget::setModVersion(const QString &modVersion) { int idx = modVersionCombo->findText(modVersion); if (idx >= 0) modVersionCombo->setCurrentIndex(idx); }
void CrearInstanceWidget::setGameDir(const QString &dir) { gameDirEdit->setText(dir); }
void CrearInstanceWidget::setUseSeparateFolder(bool value) { separateFolderCheck->setChecked(value); }
void CrearInstanceWidget::setResolution(int width, int height) { widthSpin->setValue(width); heightSpin->setValue(height); }
void CrearInstanceWidget::setFullscreen(bool value) { fullscreenCheck->setChecked(value); }
void CrearInstanceWidget::setRam(const QString &ram) { int idx = ramCombo->findText(ram); if (idx >= 0) ramCombo->setCurrentIndex(idx); }
void CrearInstanceWidget::setCompatibilityMode(bool value) { compatCheck->setChecked(value); }
void CrearInstanceWidget::setLauncherVisibility(const QString &vis) { int idx = launcherVisCombo->findText(vis); if (idx >= 0) launcherVisCombo->setCurrentIndex(idx); }
void CrearInstanceWidget::setJavaPath(const QString &path) { javaPathEdit->setText(path); }
void CrearInstanceWidget::setJvmArgs(const QString &args) { jvmArgsEdit->setPlainText(args); }
