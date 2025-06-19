#include "EditInstanceWidget.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QFileDialog>
#include <QGroupBox>
#include <windows.h>

// Función para obtener la RAM total en GB
static int getSystemRamGB() {
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    GlobalMemoryStatusEx(&status);
    return static_cast<int>(status.ullTotalPhys / (1024 * 1024 * 1024));
}

EditInstanceWidget::EditInstanceWidget(QWidget *parent)
    : QWidget(parent)
{
    // Fondo oscuro y bordes suaves
    setStyleSheet(R"(
        QWidget {
            background-color: #23272a;
            color: #eaeaea;
            font-size: 14px;
        }
        QLineEdit, QComboBox {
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
        }
        QPushButton#saveBtn {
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
        }
    )");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 24, 32, 24);
    mainLayout->setSpacing(16);

    // Título
    QLabel *title = new QLabel("Editar instalación", this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 22px; font-weight: bold; margin-bottom: 8px;");
    mainLayout->addWidget(title);

    // Formulario principal
    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignHCenter | Qt::AlignTop);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);

    // Nombre
    nameEdit = new QLineEdit(this);
    form->addRow("Nombre de la instalación", nameEdit);

    // Versión (en una sola fila)
    QHBoxLayout *versionRow = new QHBoxLayout;
    tipoCombo = new QComboBox(this);
    tipoCombo->addItems({"Vanilla", "Forge", "Fabric", "Quilt", "NeoForge"});
    versionCombo = new QComboBox(this);
    versionCombo->addItems({"1.20.1", "1.19.4", "1.18.2"});
    modVersionCombo = new QComboBox(this);
    modVersionCombo->addItems({"-", "47.4.0", "46.0.0"});
    versionRow->addWidget(tipoCombo, 1);
    versionRow->addWidget(versionCombo, 1);
    versionRow->addWidget(modVersionCombo, 1);
    QWidget *versionWidget = new QWidget(this);
    versionWidget->setLayout(versionRow);
    form->addRow("Versión", versionWidget);

    // Directorio del juego (checkbox y campo juntos)
    QHBoxLayout *dirRow = new QHBoxLayout;
    separateFolderCheck = new QCheckBox("Use separate instance folder", this);
    gameDirEdit = new QLineEdit(this);
    QToolButton *browseBtn = new QToolButton(this);
    browseBtn->setText("...");
    dirRow->addWidget(separateFolderCheck);
    dirRow->addWidget(gameDirEdit, 1);
    dirRow->addWidget(browseBtn);
    QWidget *dirWidget = new QWidget(this);
    dirWidget->setLayout(dirRow);
    form->addRow("Directorio del juego", dirWidget);

    connect(browseBtn, &QToolButton::clicked, this, [this]() {
        QString dir = QFileDialog::getExistingDirectory(this, "Selecciona el directorio del juego");
        if (!dir.isEmpty()) gameDirEdit->setText(dir);
    });

    // Ayuda
    QLabel *dirHelp = new QLabel("Algunos mods pueden requerir que la instalación se encuentre en la carpeta .minecraft. Para usar el directorio de juego .minecraft, haz clic aquí.", this);
    dirHelp->setStyleSheet("color: #888; font-size: 11px;");
    form->addRow("", dirHelp);

    mainLayout->addLayout(form);

    // Más opciones (colapsable)
    QToolButton *advancedBtn = new QToolButton(this);
    advancedBtn->setText("Más opciones");
    advancedBtn->setCheckable(true);
    advancedBtn->setChecked(false);
    advancedBtn->setStyleSheet("font-weight: bold; color: #338aff; text-align: left;");
    mainLayout->addWidget(advancedBtn, 0, Qt::AlignLeft);

    advancedGroup = new QGroupBox(this);
    QFormLayout *advForm = new QFormLayout(advancedGroup);
    advForm->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    advForm->setFormAlignment(Qt::AlignHCenter | Qt::AlignTop);
    advForm->setHorizontalSpacing(16);
    advForm->setVerticalSpacing(10);

    // Ejemplo: Resolución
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

    // RAM
    QLabel *ramLabel = new QLabel("Memoria máxima (RAM)", this);
    advForm->addRow(ramLabel);

    ramCombo = new QComboBox(this);

    // Opción AUTO
    ramCombo->addItem("AUTO (4GB)");

    // Detectar RAM del sistema
    int ramGB = getSystemRamGB();
    // Mostrar opciones desde 512 MB hasta (ramGB - 1) GB
    ramCombo->addItem("512 MB");
    for (int gb = 1; gb < ramGB; ++gb) {
        ramCombo->addItem(QString("%1 GB").arg(gb));
        ramCombo->addItem(QString("%1.5 GB").arg(gb));
    }
    // Agregar la opción máxima (ramGB - 1) GB
    ramCombo->addItem(QString("%1 GB").arg(ramGB - 1));
    advForm->addRow(ramCombo);

    // Modo de compatibilidad
    compatCheck = new QCheckBox("Modo de compatibilidad", this);
    advForm->addRow(compatCheck);
    QLabel *compatHelp = new QLabel("Esta opción deshabilita el sistema de skins, úsalo solo si lo necesitas", this);
    compatHelp->setStyleSheet("color: #888; font-size: 11px;");
    advForm->addRow(compatHelp);

    // Visibilidad del lanzador
    QLabel *launcherVisLabel = new QLabel("Visibilidad del lanzador", this);
    advForm->addRow(launcherVisLabel);
    launcherVisCombo = new QComboBox(this);
    launcherVisCombo->addItems({"Ocultar el lanzador y volver a abrirlo cuando cierre el juego", "Mantener abierto"});
    advForm->addRow(launcherVisCombo);

    // Ejecutable de Java
    QLabel *javaLabel = new QLabel("Ejecutable de Java", this);
    advForm->addRow(javaLabel);
    QHBoxLayout *javaLayout = new QHBoxLayout();
    javaPathEdit = new QLineEdit(this);
    javaPathEdit->setPlaceholderText("Utilizar el tiempo de ejecución de Java incluido");
    javaLayout->addWidget(javaPathEdit);
    QToolButton *javaBrowseBtn = new QToolButton(this);
    javaBrowseBtn->setText("...");
    javaLayout->addWidget(javaBrowseBtn);
    advForm->addRow(javaLayout);

    connect(javaBrowseBtn, &QToolButton::clicked, this, [this]() {
        QString file = QFileDialog::getOpenFileName(this, "Selecciona el ejecutable de Java");
        if (!file.isEmpty()) javaPathEdit->setText(file);
    });

    // JVM Args
    QLabel *jvmLabel = new QLabel("Argumentos JVM", this);
    advForm->addRow(jvmLabel);
    jvmArgsEdit = new QTextEdit(this);
    jvmArgsEdit->setPlaceholderText("-XX:+UnlockExperimentalVMOptions -XX:+UseG1GC -XX:G1NewSizePercent=20 -XX:G1ReservePercent=20 -XX:MaxGCPauseMillis=50 -XX:G1HeapRegionSize=16M -Djava.net.preferIPv4Stack=true");
    advForm->addRow(jvmArgsEdit);

    advancedGroup->setLayout(advForm);
    advancedGroup->setVisible(false);
    mainLayout->addWidget(advancedGroup);

    connect(advancedBtn, &QToolButton::toggled, advancedGroup, &QGroupBox::setVisible);

    // Botones abajo a la derecha
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    cancelBtn = new QPushButton("Cancelar", this);
    cancelBtn->setObjectName("cancelBtn");
    saveBtn = new QPushButton("Guardar", this);
    saveBtn->setObjectName("saveBtn");
    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addWidget(saveBtn);
    mainLayout->addLayout(buttonLayout);

    setLayout(mainLayout);

    connect(saveBtn, &QPushButton::clicked, this, [this]() { emit saveClicked(); });
    connect(cancelBtn, &QPushButton::clicked, this, [this]() { emit cancelClicked(); });
}

// Getters y setters
QString EditInstanceWidget::instanceName() const { return nameEdit->text(); }
void EditInstanceWidget::setInstanceName(const QString &name) { nameEdit->setText(name); }

QString EditInstanceWidget::selectedTipo() const { return tipoCombo->currentText(); }
void EditInstanceWidget::setTipo(const QString &tipo) {
    int idx = tipoCombo->findText(tipo);
    if (idx >= 0) tipoCombo->setCurrentIndex(idx);
}

QString EditInstanceWidget::selectedVersion() const { return versionCombo->currentText(); }
void EditInstanceWidget::setVersion(const QString &version) {
    int idx = versionCombo->findText(version);
    if (idx >= 0) versionCombo->setCurrentIndex(idx);
}

QString EditInstanceWidget::selectedModVersion() const { return modVersionCombo->currentText(); }
void EditInstanceWidget::setModVersion(const QString &modVersion) {
    int idx = modVersionCombo->findText(modVersion);
    if (idx >= 0) modVersionCombo->setCurrentIndex(idx);
}

QString EditInstanceWidget::selectedGameDir() const { return gameDirEdit->text(); }
void EditInstanceWidget::setGameDir(const QString &dir) { gameDirEdit->setText(dir); }

bool EditInstanceWidget::useSeparateFolder() const { return separateFolderCheck->isChecked(); }
void EditInstanceWidget::setUseSeparateFolder(bool value) { separateFolderCheck->setChecked(value); }

int EditInstanceWidget::resolutionWidth() const { return widthSpin->value(); }
int EditInstanceWidget::resolutionHeight() const { return heightSpin->value(); }
void EditInstanceWidget::setResolution(int width, int height) {
    widthSpin->setValue(width);
    heightSpin->setValue(height);
}

bool EditInstanceWidget::isFullscreen() const { return fullscreenCheck->isChecked(); }
void EditInstanceWidget::setFullscreen(bool value) { fullscreenCheck->setChecked(value); }

QString EditInstanceWidget::ram() const { return ramCombo->currentText(); }
void EditInstanceWidget::setRam(const QString &ram) {
    int idx = ramCombo->findText(ram);
    if (idx >= 0) ramCombo->setCurrentIndex(idx);
}

bool EditInstanceWidget::compatibilityMode() const { return compatCheck->isChecked(); }
void EditInstanceWidget::setCompatibilityMode(bool value) { compatCheck->setChecked(value); }

QString EditInstanceWidget::launcherVisibility() const { return launcherVisCombo->currentText(); }
void EditInstanceWidget::setLauncherVisibility(const QString &vis) {
    int idx = launcherVisCombo->findText(vis);
    if (idx >= 0) launcherVisCombo->setCurrentIndex(idx);
}

QString EditInstanceWidget::javaPath() const { return javaPathEdit->text(); }
void EditInstanceWidget::setJavaPath(const QString &path) { javaPathEdit->setText(path); }

QString EditInstanceWidget::jvmArgs() const { return jvmArgsEdit->toPlainText(); }
void EditInstanceWidget::setJvmArgs(const QString &args) { jvmArgsEdit->setPlainText(args); }
