#include "ModsPageWidget.h"
#include "ModListItemWidget.h" // Include the new custom widget header
#include <QListWidgetItem>     // For placeholder items (though we're replacing them)
#include <QDebug>              // For placeholder slot output
#include <QFile>               // For loading JSON
#include <QJsonDocument>       // For parsing JSON
#include <QJsonArray>          // For parsing JSON
#include <QJsonObject>         // For parsing JSON


ModsPageWidget::ModsPageWidget(QWidget *parent) : QWidget(parent) {
    setupUi(); // Sets up basic UI elements like modsListWidget
    loadModsFromFile(); // Loads data into m_allModsData
    populateModsList(); // Populates modsListWidget from m_allModsData

    // Connect signals (optional for this step, can be done when functionality is added)
    // connect(searchBar, &QLineEdit::textChanged, this, &ModsPageWidget::onSearchTextChanged);
    // connect(modLoaderFilterCombo, &QComboBox::currentTextChanged, this, &ModsPageWidget::onModLoaderFilterChanged);
    // connect(minecraftVersionFilterCombo, &QComboBox::currentTextChanged, this, &ModsPageWidget::onMcVersionFilterChanged);
}

ModsPageWidget::~ModsPageWidget() {
    // Destructor content if needed, e.g., if manual cleanup of items in modsListWidget is required
    // For QListWidget, items are usually children and might be deleted automatically or need explicit deletion
    // depending on how they are added. For now, assume default QObject parent-child cleanup.
}

void ModsPageWidget::setupUi() {
    mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);

    titleLabel = new QLabel("Explorador de Mods", this);
    titleLabel->setObjectName("titleLabel"); // For styling via stylesheet
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #3f51b5; margin-bottom: 10px;"); // Example style
    mainLayout->addWidget(titleLabel);

    // Filters Layout
    filtersLayout = new QHBoxLayout();
    filtersLayout->setSpacing(10);

    searchBar = new QLineEdit(this);
    searchBar->setPlaceholderText("Buscar mods por nombre...");
    filtersLayout->addWidget(searchBar, 2); // Give search bar more stretch factor

    modLoaderFilterCombo = new QComboBox(this);
    modLoaderFilterCombo->addItem("Todos los Modloaders");
    modLoaderFilterCombo->addItem("Forge");
    modLoaderFilterCombo->addItem("Fabric");
    modLoaderFilterCombo->addItem("Quilt");
    modLoaderFilterCombo->addItem("NeoForge");
    filtersLayout->addWidget(modLoaderFilterCombo, 1);

    minecraftVersionFilterCombo = new QComboBox(this);
    minecraftVersionFilterCombo->addItem("Todas las Versiones de MC");
    // Placeholder MC versions - will be populated dynamically later
    minecraftVersionFilterCombo->addItem("1.20.1");
    minecraftVersionFilterCombo->addItem("1.19.4");
    minecraftVersionFilterCombo->addItem("1.18.2");
    filtersLayout->addWidget(minecraftVersionFilterCombo, 1);

    mainLayout->addLayout(filtersLayout);

    // Mod List Area
    modsListWidget = new QListWidget(this);
    modsListWidget->setObjectName("modsList"); // For styling
    // The population of modsListWidget is now handled by populateModsList() called from constructor
    mainLayout->addWidget(modsListWidget);

    this->setLayout(mainLayout);
}

// Placeholder slot implementations
void ModsPageWidget::onSearchTextChanged(const QString &text) {
    // Implement search logic later
    qDebug("Search: %s", qUtf8Printable(text));
}

void ModsPageWidget::onModLoaderFilterChanged(const QString &filter) {
    // Implement filter logic later
    qDebug("Modloader Filter: %s", qUtf8Printable(filter));
}

void ModsPageWidget::loadModsFromFile() {
    m_allModsData.clear();

    QFile file(":/data/mods.json");// Ruta basada en prefix del .qrc
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    qWarning() << "ERROR: No se pudo abrir mods.json";
    return;
    }

    QByteArray jsonData = file.readAll();
    qDebug() << "Contenido del JSON:" << jsonData;
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (doc.isNull() || !doc.isArray()) {
        qWarning() << "Failed to create QJsonDocument from mods data or it's not an array.";
        return;
    }

    QJsonArray modsArray = doc.array();
    for (const QJsonValue &value : modsArray) {
        QJsonObject modObject = value.toObject();
        ModDisplayData modData;
        modData.name = modObject.value("name").toString();
        modData.description = modObject.value("description").toString();
        modData.url = modObject.value("url").toString();
        modData.modloaderType = modObject.value("modloaderType").toString();
        modData.minecraftVersion = modObject.value("minecraftVersion").toString();
        modData.iconPath = modObject.value("iconPath").toString();
        m_allModsData.append(modData);
    }

    qDebug() << "Se cargaron" << m_allModsData.count() << "mods";
    for (const auto& mod : m_allModsData) {
        qDebug() << "Mod cargado:" << mod.name << mod.minecraftVersion << mod.modloaderType;
    }
}

void ModsPageWidget::populateModsList() {
    modsListWidget->clear();

    if (m_allModsData.isEmpty()) {
        QListWidgetItem *emptyItem = new QListWidgetItem("No hay mods para mostrar. Verifica el archivo mods.json.", modsListWidget);
        modsListWidget->addItem(emptyItem);
        return;
    }

    QString selectedModLoader = modLoaderFilterCombo->currentText();
    QString selectedVersion = minecraftVersionFilterCombo->currentText();

    // Normaliza filtros
    bool modLoaderIsAll = selectedModLoader == "Todos los Modloaders";
    bool versionIsAll = selectedVersion == "Todas las Versiones de MC";

    int shownMods = 0;
    for (const ModDisplayData &modData : m_allModsData) {
        // Comparaciones insensibles a mayúsculas y espacios
        QString modLoader = modData.modloaderType.trimmed();
        QString version = modData.minecraftVersion.trimmed();

        bool modLoaderMatches =
            modLoaderIsAll ||
            modLoader.compare(selectedModLoader, Qt::CaseInsensitive) == 0 ||
            modLoader.compare("Any", Qt::CaseInsensitive) == 0;

        bool versionMatches =
            versionIsAll ||
            version.compare(selectedVersion, Qt::CaseInsensitive) == 0 ||
            version.compare("Any", Qt::CaseInsensitive) == 0;

        if (modLoaderMatches && versionMatches) {
            ModListItemWidget *modItemWidget = new ModListItemWidget(modData.name, modData.description, modData.url, modsListWidget);
            QListWidgetItem *listItem = new QListWidgetItem(modsListWidget);
            listItem->setSizeHint(modItemWidget->sizeHint());
            modsListWidget->addItem(listItem);
            modsListWidget->setItemWidget(listItem, modItemWidget);
            ++shownMods;
        }
    }

    if (shownMods == 0) {
        QListWidgetItem *emptyItem = new QListWidgetItem("No hay mods que coincidan con los filtros actuales.", modsListWidget);
        modsListWidget->addItem(emptyItem);
    }
}
void ModsPageWidget::onMcVersionFilterChanged(const QString &filter) {
    // Puedes dejarlo como depuración por ahora
    qDebug() << "MC Version Filter changed to:" << filter;
}
