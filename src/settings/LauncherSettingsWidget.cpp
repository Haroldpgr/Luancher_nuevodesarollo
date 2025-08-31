#include "LauncherSettingsWidget.h"
#include <QFormLayout>
#include <QFileDialog>
#include <QMessageBox>

LauncherSettingsWidget::LauncherSettingsWidget(QWidget *parent)
    : QWidget(parent) {
    setupUi();
    applyStyling(); // Opcional
    loadSettings();

    connect(saveButton, &QPushButton::clicked, this, &LauncherSettingsWidget::saveSettings);
    connect(cancelButton, &QPushButton::clicked, this, &LauncherSettingsWidget::onCancelClicked);
    connect(browseJavaPathBtn, &QPushButton::clicked, this, [this](){
        QString currentPath = javaPathEdit->text();
        QString filePath = QFileDialog::getOpenFileName(this,
                                tr("Seleccionar ejecutable de Java"),
                                currentPath.isEmpty() ? QDir::homePath() : QFileInfo(currentPath).absolutePath(),
                                tr("Ejecutables (java.exe javaw.exe java)") + ";;Todos los archivos (*)");
        if (!filePath.isEmpty()) {
            javaPathEdit->setText(filePath);
        }
    });
}

LauncherSettingsWidget::~LauncherSettingsWidget() {
    // Destructor
}

QString LauncherSettingsWidget::getConfigFilePath() {
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return appDataPath + "/DarkyvaLauncher/launcher_config.json";
}

void LauncherSettingsWidget::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    titleLabel = new QLabel("Configuración del Launcher", this);
    titleLabel->setObjectName("titleLabel"); // Usar el mismo estilo de título
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);

    QGroupBox *settingsGroup = new QGroupBox("General", this);
    QFormLayout *formLayout = new QFormLayout(settingsGroup);

    // Java Path
    QHBoxLayout *javaPathLayout = new QHBoxLayout();
    javaPathEdit = new QLineEdit(this);
    javaPathEdit->setPlaceholderText("Automático (Buscar en el sistema o usar Java incluído)");
    browseJavaPathBtn = new QPushButton("...", this);
    browseJavaPathBtn->setFixedSize(30,30); // Pequeño botón de browse
    javaPathLayout->addWidget(javaPathEdit);
    javaPathLayout->addWidget(browseJavaPathBtn);
    formLayout->addRow(new QLabel("Ruta de Java por defecto:", this), javaPathLayout);

    // Default RAM
    defaultRamCombo = new QComboBox(this);
    defaultRamCombo->addItem("Automático (ej. 4GB)"); // Placeholder, llenar con lógica real si es necesario
    // Podrías popular esto con valores comunes como en NewCrearInstanceWidget
    formLayout->addRow(new QLabel("RAM por defecto para nuevas instancias:", this), defaultRamCombo);

    // Añadir más campos aquí

    mainLayout->addWidget(settingsGroup);
    mainLayout->addStretch(1);

    // Botones de Guardar/Cancelar
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    cancelButton = new QPushButton("Cancelar", this);
    saveButton = new QPushButton("Guardar", this);
    saveButton->setObjectName("accent"); // Estilo de botón de acento
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(saveButton);
    mainLayout->addLayout(buttonLayout);

    setLayout(mainLayout);
}

void LauncherSettingsWidget::applyStyling() {
    // Podrías copiar estilos de MainWindow/HomeWindow o tener unos dedicados
    // Para mantener la consistencia, es mejor que herede o use una hoja de estilos global.
    // Por ahora, dejamos que herede.
    // Si necesitas estilos específicos:
    // this->setStyleSheet("QLabel#titleLabel { font-size: 20px; ... }");
}

void LauncherSettingsWidget::loadSettings() {
    QFile configFile(getConfigFilePath());
    if (!configFile.exists()) {
        qDebug() << "Archivo de configuración del launcher no encontrado en loadSettings:" << configFile.fileName();
        return;
    }

    if (!configFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "No se pudo abrir el archivo de configuración para leer:" << configFile.errorString();
        return;
    }

    QByteArray configData = configFile.readAll();
    configFile.close();
    QJsonDocument configDoc = QJsonDocument::fromJson(configData);

    if (configDoc.isNull() || !configDoc.isObject()) {
        qWarning() << "Error al parsear launcher_config.json";
        return;
    }

    QJsonObject configObject = configDoc.object();
    javaPathEdit->setText(configObject.value("javaPath").toString());

    // Cargar más configuraciones aquí
    // defaultRamCombo->setCurrentText(configObject.value("defaultRam").toString());
    // Ejemplo:
    if (configObject.contains("defaultRam")) {
        QString savedRam = configObject.value("defaultRam").toString();
        int index = defaultRamCombo->findText(savedRam);
        if (index != -1) {
            defaultRamCombo->setCurrentIndex(index);
        } else {
            // Si no se encuentra, añadirlo o seleccionar un default
            // defaultRamCombo->addItem(savedRam); // Ojo con duplicados si se carga varias veces
            // defaultRamCombo->setCurrentText(savedRam);
            qDebug() << "RAM por defecto guardada (" << savedRam << ") no encontrada en ComboBox.";
        }
    }


    qDebug() << "Configuraciones del launcher cargadas desde" << configFile.fileName();
}

void LauncherSettingsWidget::saveSettings() {
    QFile configFile(getConfigFilePath());
    QJsonObject configObject;

    // Leer configuración existente para no sobrescribir todo
    if (configFile.exists() && configFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QByteArray currentConfigData = configFile.readAll();
        configFile.close();
        QJsonDocument currentConfigDoc = QJsonDocument::fromJson(currentConfigData);
        if (currentConfigDoc.isObject()) {
            configObject = currentConfigDoc.object();
        }
    }

    // Actualizar valores
    configObject["javaPath"] = javaPathEdit->text();
    configObject["defaultRam"] = defaultRamCombo->currentText(); // Guardar el texto actual
    // Guardar más configuraciones aquí

    if (!configFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::critical(this, "Error", "No se pudo abrir el archivo de configuración para escribir: " + configFile.errorString());
        return;
    }

    QJsonDocument configDoc(configObject);
    configFile.write(configDoc.toJson(QJsonDocument::Indented));
    configFile.close();

    QMessageBox::information(this, "Guardado", "Configuración guardada con éxito.");
    emit settingsSaved();
}

void LauncherSettingsWidget::onCancelClicked() {
    // Simplemente emite la señal, HomeWindow se encargará de ocultar esta página.
    emit cancelSettings();
}
