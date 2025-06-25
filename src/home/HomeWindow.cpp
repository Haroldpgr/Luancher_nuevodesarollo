// Qt core modules
#include "HomeWindow.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDebug>
#include <QPixmap>
#include <QIcon>
#include <QPainter>
#include <QNetworkReply>
#include <QListWidgetItem>
#include <QCoreApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QGroupBox>
#include <QCursor>
#include <QDesktopServices>
#include <QMenu>
#include <QDir>


void HomeWindow::conectarContexto(InstanceWidget *widget, const QString &name, QListWidgetItem *item)
// --- CHANGE END ---
{
    // The instanceList parameter is commented out as it's not directly used inside the lambda,
    // and m_instanceList (the member) is used instead, which is safer.

    connect(widget, &InstanceWidget::settingsClicked, this, [this, name, item]() // Capture 'this', 'name', 'item' for the menu scope
            {
        QMenu menu;
        menu.setStyleSheet("QMenu { background: #2a2a40; color: #eaeaea; border-radius: 6px; }"
                           "QMenu::item:selected { background: #3f51b5; color: white; }");

        menu.addAction("Editar instalación", [this, name]() { // Capture 'this' and 'name'. 'item' is not needed here.
            if (editPage) {
                centralStack->removeWidget(editPage);
                editPage->deleteLater();
                editPage = nullptr;
            }
            editPage = new NewEditInstanceWidget(this);

            QSettings s("MinimalLauncher", "Instancias");
            QString groupNameForLoad = QString("instance_%1").arg(name);
            s.beginGroup(groupNameForLoad);
            editPage->loadInstanceData(s, name); // Pass settings and original name
            s.endGroup();

            centralStack->addWidget(editPage);
            centralStack->setCurrentWidget(editPage);

            // Connect to instanceSaved signal
            connect(editPage, &NewEditInstanceWidget::instanceSaved, this, [this](const QString &originalName, const QString &newName) {
                QSettings ss("MinimalLauncher", "Instancias");
                QString originalGroup = QString("instance_%1").arg(originalName);
                ss.beginGroup(originalGroup);

                ss.setValue("nombre", newName);
                ss.setValue("tipo", editPage->selectedTipo());
                ss.setValue("version", editPage->selectedMinecraftVersion().split(" ").first());
                ss.setValue("modVersion", editPage->selectedModLoaderVersion().split(" ").first());

                if(editPage->selectedTipo() == "Forge") {
                    ss.setValue("forgeFullVersion", editPage->selectedModLoaderVersion());
                } else if (editPage->selectedTipo() == "NeoForge") {
                    ss.setValue("neoForgeFullVersion", editPage->selectedModLoaderVersion());
                }

                ss.setValue("gameDir", editPage->gameDirectory());
                ss.setValue("separateFolder", editPage->useSeparateGameDir());
                ss.setValue("width", editPage->resolutionWidth());
                ss.setValue("height", editPage->resolutionHeight());
                ss.setValue("fullscreen", editPage->isFullscreen());
                ss.setValue("ram", editPage->allocatedRam());
                ss.setValue("compatibility", editPage->compatibilityMode());
                ss.setValue("launcherVisibility", editPage->launcherVisibility());
                ss.setValue("javaPath", editPage->javaExecutable());
                ss.setValue("jvmArgs", editPage->jvmArguments());
                ss.endGroup();
                ss.sync();

                centralStack->setCurrentWidget(homePage);
                if (editPage) {
                    centralStack->removeWidget(editPage);
                    editPage->deleteLater();
                    editPage = nullptr;
                }
            });

            connect(editPage, &NewEditInstanceWidget::cancelClicked, this, [this]() {
                centralStack->setCurrentWidget(homePage);
                if (editPage) {
                    centralStack->removeWidget(editPage);
                    editPage->deleteLater();
                    editPage = nullptr;
                }
            });

            // --- CHANGE START ---
            // Removed 'item' from capture list here, as deletion is handled by iterating m_instanceList
            // The item parameter in conectarContexto is only used for the *direct* InstanceWidget::deleteRequested,
            // not the delete through the edit page.
            connect(editPage, &NewEditInstanceWidget::deleteClicked, this, [this, name](const QString &instanceNameToDelete) {
            // --- CHANGE END ---
                QMessageBox::StandardButton reply;
                reply = QMessageBox::question(this,
                                              "Confirmar Borrado",
                                              QString("¿Estás seguro de que quieres eliminar la instancia '%1'?\n"
                                                      "Esta acción también borrará su directorio si es una carpeta separada.\n\n"
                                                      "Esta acción no se puede deshacer.").arg(instanceNameToDelete),
                                              QMessageBox::Yes | QMessageBox::No);

                if (reply == QMessageBox::No) {
                    return;
                }

                QSettings settings("MinimalLauncher", "Instancias");
                QString groupToDelete = QString("instance_%1").arg(instanceNameToDelete);

                settings.beginGroup(groupToDelete);
                bool useSeparate = settings.value("separateFolder", true).toBool();
                QString gameDir = settings.value("gameDir").toString();
                settings.endGroup();

                settings.remove(groupToDelete);
                settings.sync();

                int row = -1;
                for(int i = 0; i < m_instanceList->count(); ++i) {
                    QListWidgetItem* currentItem = m_instanceList->item(i);
                    InstanceWidget* currentWidget = qobject_cast<InstanceWidget*>(m_instanceList->itemWidget(currentItem));
                    if (currentWidget && currentWidget->instanceName() == instanceNameToDelete){
                        row = i;
                        break;
                    }
                }

                if (row != -1) {
                    delete m_instanceList->takeItem(row);
                } else {
                    qDebug() << "Could not find item in list for deletion (edit page):" << instanceNameToDelete;
                }

                if (useSeparate && !gameDir.isEmpty()) {
                    QDir dir(gameDir);
                    if (dir.exists()) { // Removed isReadable check here, as removeRecursively often handles permissions issues by failing itself.
                        if (!dir.removeRecursively()) {
                            QMessageBox::warning(this, "Error Borrando Directorio",
                                                 QString("No se pudo borrar el directorio de la instancia: %1\n"
                                                         "Verifique los permisos o si algún archivo está en uso.").arg(gameDir));
                        } else {
                            qDebug() << "Instancia y directorio borrados (edit page):" << instanceNameToDelete << gameDir;
                        }
                    } else {
                        qDebug() << "El directorio de la instancia no existe (edit page), no se borrará:" << gameDir;
                    }
                } else {
                    qDebug() << "Instancia borrada (sin borrar directorio, edit page):" << instanceNameToDelete;
                }

                centralStack->setCurrentWidget(homePage);
                if (editPage) {
                    centralStack->removeWidget(editPage);
                    editPage->deleteLater();
                    editPage = nullptr;
                }
            });
        }); // End of "Editar instalación" action

        menu.addAction(QIcon(":/icons/folder.png"), "Abrir directorio", [this, name]() {
            QSettings s("MinimalLauncher", "Instancias");
            QString groupToOpen = QString("instance_%1").arg(name);
            s.beginGroup(groupToOpen);
            QString dir = s.value("gameDir").toString();
            s.endGroup();
            if (!dir.isEmpty() && QDir(dir).exists())
                QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
            else
                QMessageBox::warning(this, "Directorio no encontrado", "No se ha configurado un directorio válido o no existe.");
        });

        menu.exec(QCursor::pos()); });                                                                // End of connect(widget, &InstanceWidget::settingsClicked...)

    // Connect the new deleteRequested signal from InstanceWidget (for the direct delete button on widget)
    // --- CHANGE START ---
    // Kept 'item' capture here as it comes directly from the list iteration for the widget creation.
    connect(widget, &InstanceWidget::deleteRequested, this, [this, item, name](const QString &instanceNameToDelete)
            // --- CHANGE END ---
            {
        QMessageBox::StandardButton reply;
        reply = QMessageBox::question(this,
                                      "Confirmar Borrado",
                                      QString("¿Estás seguro de que quieres eliminar la instancia '%1'?\n"
                                              "Esta acción también borrará su directorio si es una carpeta separada.\n\n"
                                              "Esta acción no se puede deshacer.").arg(instanceNameToDelete),
                                      QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            QSettings settings("MinimalLauncher", "Instancias");
            QString groupToDelete = QString("instance_%1").arg(instanceNameToDelete);

            settings.beginGroup(groupToDelete);
            bool useSeparate = settings.value("separateFolder", true).toBool();
            QString gameDir = settings.value("gameDir").toString();
            settings.endGroup();

            settings.remove(groupToDelete);
            settings.sync();

            int row = -1;
            for(int i = 0; i < m_instanceList->count(); ++i) {
                QListWidgetItem* currentItemInLoop = m_instanceList->item(i);
                InstanceWidget* currentWidgetInLoop = qobject_cast<InstanceWidget*>(m_instanceList->itemWidget(currentItemInLoop));
                if (currentWidgetInLoop && currentWidgetInLoop->instanceName() == instanceNameToDelete) {
                    row = i;
                    break;
                }
            }

            if (row != -1) {
                delete m_instanceList->takeItem(row);
            } else {
                qDebug() << "Could not find item in list for deletion:" << instanceNameToDelete;
            }

            if (useSeparate && !gameDir.isEmpty()) {
                QDir dir(gameDir);
                if (dir.exists()) { // Removed isReadable check here
                    if (!dir.removeRecursively()) {
                        QMessageBox::warning(this, "Error Borrando Directorio",
                                             QString("No se pudo borrar el directorio de la instancia: %1\n"
                                                     "Verifique los permisos o si algún archivo está en uso.")
                                             .arg(gameDir));
                    } else {
                        qDebug() << "Instancia y directorio borrados:" << instanceNameToDelete << gameDir;
                    }
                } else {
                    qDebug() << "El directorio de la instancia no existe, no se borrará:" << gameDir;
                }
            } else {
                qDebug() << "Instancia borrada (sin borrar directorio):" << instanceNameToDelete;
            }
        } }); // End of connect(widget, &InstanceWidget::deleteRequested...)
}

HomeWindow::HomeWindow(const Account &account, QWidget *parent)
    : QMainWindow(parent),
      m_account(account),
      leftPanel(nullptr),
      leftLayout(nullptr),
      mainLayout(nullptr),
      avatar(nullptr),
      selectSkinBtn(nullptr),
      addInstanceBtn(nullptr),
      m_instanceList(nullptr),
      modsPageBtn(nullptr),
      hostingPageBtn(nullptr),
      serversPageBtn(nullptr),
      m_changeBackgroundBtn(nullptr),
      crearPage(nullptr),
      editPage(nullptr),
      modsPage(nullptr),
      hostingPage(nullptr),
      serversPage(nullptr),
      skinViewer(nullptr),
      netManager(nullptr),
      centralStack(nullptr),
      homePage(nullptr),
      m_progressBar(nullptr), // Inicializar el nuevo miembro
      m_progressLabel(nullptr) // Inicializar el nuevo miembro
{
    setupUI();
    setupLauncherDirectories(); // Llamar a la nueva función
}

HomeWindow::~HomeWindow()
{
}

void HomeWindow::setupLauncherDirectories()
{
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (appDataPath.isEmpty()) {
        qWarning() << "No se pudo obtener la ruta de AppData.";
        // Considerar mostrar un error al usuario o manejarlo de alguna forma
        return;
    }

    QDir launcherDir(appDataPath + "/DarkyvaLauncher");
    if (!launcherDir.exists()) {
        if (!launcherDir.mkpath(".")) {
            qWarning() << "No se pudo crear el directorio del launcher:" << launcherDir.path();
            return;
        }
        qDebug() << "Directorio del launcher creado en:" << launcherDir.path();
    }

    QDir instancesDir(launcherDir.path() + "/instances");
    if (!instancesDir.exists()) {
        if (!instancesDir.mkpath(".")) {
            qWarning() << "No se pudo crear el directorio de instancias:" << instancesDir.path();
            // No es crítico si solo se crea el directorio base del launcher
        } else {
            qDebug() << "Directorio de instancias creado en:" << instancesDir.path();
        }
    }

    // Crear archivo de configuración básico si no existe
    QFile configFile(launcherDir.path() + "/launcher_config.json");
    if (!configFile.exists()) {
        if (configFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QJsonObject defaultConfig;
            defaultConfig["launcherVersion"] = QCoreApplication::applicationVersion(); // Guardar versión del launcher
            defaultConfig["javaPath"] = ""; // Placeholder para la ruta de Java global

            QJsonDocument configDoc(defaultConfig);
            configFile.write(configDoc.toJson());
            configFile.close();
            qDebug() << "Archivo de configuración del launcher creado en:" << configFile.fileName();
        } else {
            qWarning() << "No se pudo crear el archivo de configuración del launcher:" << configFile.fileName();
        }
    }
}


void HomeWindow::setupUI()
{
    // Heredar el estilo de MainWindow y añadir/modificar específicos para HomeWindow
    // Nota: Algunos estilos básicos como QWidget, QLabel, QPushButton ya están definidos en MainWindow
    // y se heredarán. Aquí podemos refinar o añadir estilos específicos para HomeWindow.
    QString homeWindowStyleSheet = R"(
        /* QMainWindow se hereda de MainWindow, incluyendo el fondo gradiente */

        QWidget#leftPanel {
            background-color: #2a2a40; /* Tono oscuro del gradiente original */
            border-radius: 10px;
            padding: 10px;
        }
        QWidget#homePage {
            background-color: #1e1e2f; /* Tono más oscuro para el área de contenido principal */
            border-radius: 10px;
        }
        /* QPushButton hereda el estilo base de MainWindow (#3f51b5) */
        /* Podemos dejar QPushButton#accent como estaba o cambiarlo si es necesario */
        QPushButton#accent { /* Botón JUGAR */
            background-color: #3f51b5; /* Azul/Morado principal */
            font-weight: bold; /* Mantener bold para el botón principal */
        }
        QPushButton#accent:hover {
            background-color: #5c6bc0;
        }
        QPushButton#accent:pressed {
            background-color: #303f9f;
        }

        QListWidget {
            background-color: #1e1e2f; /* Fondo oscuro para la lista */
            border: 1px solid #2a2a40; /* Borde sutil con el tono del panel */
            border-radius: 6px;
            outline: none;
        }
        QListWidget::item {
            padding: 8px 12px;
            border-bottom: 1px solid #2a2a40; /* Separador */
            color: #eaeaea; /* Texto blanco/gris claro */
        }
        QListWidget::item:hover {
            background-color: #3f51b5; /* Acento al pasar el mouse */
            color: white;
        }
        QListWidget::item:selected {
            background-color: #5c6bc0; /* Un poco más claro para selección */
            color: white;
            border-left: 3px solid #ffffff; /* Indicador de selección blanco */
        }
        QGroupBox {
            background-color: #2a2a40; /* Fondo de groupbox */
            border: 1px solid #3f51b5; /* Borde con color de acento */
            border-radius: 8px;
            margin-top: 1em;
            padding: 15px;
            font-size: 14px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 8px;
            background-color: #3f51b5; /* Título con fondo de acento */
            color: white;
            border-radius: 4px;
            font-weight: bold;
            font-size: 16px;
        }
        QLabel#logoLabel {
            font-size: 22px;
            font-weight: bold;
            color: #5c6bc0; /* Color de acento para el logo */
            margin-bottom: 10px;
        }
        QLabel#usernameLabel {
            font-size: 14px;
            font-weight: normal;
            color: #eaeaea;
        }
        QLabel#avatarLabel {
             border-radius: 24px; /* Avatar más redondeado */
             border: 1px solid #3f51b5; /* Borde opcional para el avatar */
        }

        QPushButton#backArrowBtn {
            background-color: transparent;
            border: none;
            padding: 4px;
            margin-bottom:10px;
        }
        QPushButton#backArrowBtn:hover {
            background-color: #3f51b5; /* Acento hover */
        }

        QLabel#instanceNameLabel {
            font-size: 15px;
            color: #eaeaea;
        }
        QPushButton#instanceSettingsBtn, QPushButton#instanceDeleteBtn {
            background-color: transparent;
            border: none;
            padding: 2px;
            border-radius: 4px;
        }
        QPushButton#instanceSettingsBtn:hover, QPushButton#instanceDeleteBtn:hover {
            background-color: #5c6bc0; /* Acento hover */
        }
        QPushButton#instanceDeleteBtn {
            color: #ff6961; /* Un rojo suave para el botón de borrar */
            font-weight: bold;
        }
        QPushButton#instanceDeleteBtn:hover {
            color: #ff4235;
            background-color: #78262f; /* Fondo rojo oscuro al pasar el mouse, igual que en MainWindow */
        }

        QProgressBar {
            border: 1px solid #2a2a40;
            border-radius: 5px;
            text-align: center;
            color: #eaeaea;
            background-color: #1e1e2f;
        }
        QProgressBar::chunk {
            background-color: #3f51b5; /* Color de acento para el progreso */
            border-radius: 5px;
        }
        QLabel#progressLabel {
            font-size: 13px;
            color: #bdc3c7; /* Se mantiene gris claro, es legible */
            margin-bottom: 2px;
        }
    )";
    // No se concatena this->styleSheet() aquí porque MainWindow ya lo aplica globalmente.
    // Aplicar directamente para HomeWindow y sus hijos.
    this->setStyleSheet(homeWindowStyleSheet);

    // Layout principal que contendrá el contenido actual y la barra de progreso debajo
    QVBoxLayout *overallLayout = new QVBoxLayout();
    overallLayout->setContentsMargins(0,0,0,0); // Sin márgenes para que ocupe toda la ventana
    overallLayout->setSpacing(0); // Sin espaciado entre el contenido y la barra de progreso

    QWidget *centralContentWidget = new QWidget(this); // Widget para el contenido principal (paneles)
    centralContentWidget->setObjectName("homeCentralWidget"); // Mantener el ID para el fondo
    mainLayout = new QHBoxLayout(centralContentWidget); // Este es el layout que ya tenías para leftPanel y centralStack
    // mainLayout->setContentsMargins(...); // Si tenías márgenes específicos para esta área
    // mainLayout->setSpacing(...); // Si tenías espaciado específico

    overallLayout->addWidget(centralContentWidget, 1); // El contenido principal ocupa la mayor parte del espacio

    // Crear la etiqueta de progreso y la barra de progreso
    m_progressLabel = new QLabel("Estado: Listo", this);
    m_progressLabel->setObjectName("progressLabel");
    m_progressLabel->setAlignment(Qt::AlignCenter);
    m_progressLabel->setVisible(false); // Ocultar inicialmente
    overallLayout->addWidget(m_progressLabel);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(false); // Ocultar inicialmente
    m_progressBar->setFixedHeight(10); // Barra de progreso delgada
    overallLayout->addWidget(m_progressBar);


    // Configurar el widget central de QMainWindow para usar overallLayout
    QWidget *centralContainer = new QWidget(this);
    centralContainer->setLayout(overallLayout);
    setCentralWidget(centralContainer);


    // Ahora, leftPanel y centralStack se añaden a 'mainLayout' como antes
    leftPanel = new QWidget(this);
    leftPanel->setObjectName("leftPanel"); // ID para el estilo
    // leftPanel->setStyleSheet("background-color: #2a2a40; border-radius: 10px;"); // Se maneja por QSS
    leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setSpacing(10); // Espaciado entre widgets en el panel izquierdo

    QPushButton *backArrowBtn = new QPushButton(this);
    backArrowBtn->setObjectName("backArrowBtn"); // ID para estilo
    backArrowBtn->setIcon(QIcon(":/app_icons/arrow_back.png"));
    backArrowBtn->setIconSize(QSize(28, 28)); // Ligeramente más pequeño
    backArrowBtn->setFixedSize(36, 36);    // Ligeramente más pequeño
    // backArrowBtn->setStyleSheet(R"(
    // QPushButton { background-color: transparent; border: none; padding: 4px; }
    // QPushButton:hover { background-color: #3f51b5; }
// )"); // Se maneja por QSS
    leftLayout->addWidget(backArrowBtn, 0, Qt::AlignTop); // Alineado arriba
    connect(backArrowBtn, &QPushButton::clicked, this, &HomeWindow::goBackToMainWindow);
    // Duplicated button and connections removed.

    // leftLayout->addStretch(); // Mover addStretch más abajo si es necesario o quitarlo si el layout se llena bien

    QLabel *logo = new QLabel("Darkyva Launcher", this);
    logo->setObjectName("logoLabel"); // ID para estilo
    // logo->setStyleSheet("font-size: 20px; font-weight: bold; color: #3f51b5;"); // Se maneja por QSS
    logo->setAlignment(Qt::AlignCenter);
    leftLayout->addWidget(logo);

    QWidget *userInfo = new QWidget(this);
    // userInfo->setStyleSheet("background-color: #2c3e50; border-radius: 6px; padding: 5px;"); // Fondo para el user info
    QHBoxLayout *userLayout = new QHBoxLayout(userInfo);
    userLayout->setContentsMargins(8, 8, 8, 8);
    userLayout->setSpacing(10); // Espacio entre avatar y texto

    avatar = new QLabel(this);
    avatar->setObjectName("avatarLabel"); // ID para estilo (ej. border-radius)
    avatar->setFixedSize(48, 48); // Avatar más grande
    avatar->setScaledContents(true); // Para que la imagen escale bien al tamaño del QLabel
    // avatar->setPixmap(QPixmap(":/skins/default.png").scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation)); // Se carga después
    userLayout->addWidget(avatar);

    QLabel *userText = new QLabel(QString("Conectado como\n%1").arg(m_account.username), this);
    userText->setObjectName("usernameLabel"); // ID para estilo
    userLayout->addWidget(userText);
    userInfo->setLayout(userLayout);
    leftLayout->addWidget(userInfo);

    selectSkinBtn = new QPushButton("Elegir Skin", this);
    // selectSkinBtn->setObjectName("navigationButton"); // Podría tener un estilo común para botones de navegación
    leftLayout->addWidget(selectSkinBtn);
    connect(selectSkinBtn, &QPushButton::clicked, this, [this]()
            {
        QString file = QFileDialog::getOpenFileName(this, "Elegir Skin", QDir::homePath(), "Imágenes (*.png *.jpg)");
        if (file.isEmpty()) return;
        QImage img(file);
        if (img.isNull()){ QMessageBox::warning(this, "Error", "Imagen inválida."); return; }
        if (img.size() == QSize(64,32)){
            QImage ext(64,64,QImage::Format_RGBA8888);
            ext.fill(Qt::transparent);
            QPainter p(&ext); p.drawImage(0,0,img); p.end();
            img = ext;
        }
        if (img.size() != QSize(64,64)){
            QMessageBox::warning(this, "Error", "Skin debe tener 64x64 o 64x32."); return;
        }
        if (skinViewer) skinViewer->setSkin(img);
        if (avatar) avatar->setPixmap(QPixmap::fromImage(img).scaled(32,32,Qt::KeepAspectRatio,Qt::SmoothTransformation));
        QSettings s("DarkyvaLauncher","User");
        s.setValue("skinPath", file);
        s.sync(); });

    netManager = new QNetworkAccessManager(this);
    QString skinUrl = QString("https://minotar.net/helm/%1/32.png").arg(m_account.username);
    QNetworkRequest request((QUrl(skinUrl)));
    QNetworkReply *reply = netManager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
            {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray imgData = reply->readAll();
            QPixmap pixmap;
            pixmap.loadFromData(imgData);
            if (avatar) avatar->setPixmap(pixmap); // No es necesario escalar aquí si avatarLabel tiene setScaledContents(true) y un tamaño fijo
        } else {
            qDebug() << "Failed to fetch skin from Minotar:" << reply->errorString();
            QSettings userSettings("DarkyvaLauncher", "User");
            QString savedSkinPath = userSettings.value("skinPath", ":/skins/default.png").toString();
            QPixmap savedSkinMap(savedSkinPath);
            if (!savedSkinMap.isNull()) {
                if (avatar) avatar->setPixmap(savedSkinMap);
                if (skinViewer) skinViewer->setSkin(savedSkinMap.toImage());
            } else {
                // Fallback a un default si todo falla
                 if (avatar) avatar->setPixmap(QPixmap(":/skins/default.png"));
            }
        }
        reply->deleteLater(); });

    m_instanceList = new QListWidget(this);
    m_instanceList->setObjectName("instanceList"); // ID para estilo
    leftLayout->addWidget(m_instanceList);
    leftLayout->setStretchFactor(m_instanceList, 1); // Hacer que la lista de instancias ocupe el espacio disponible

    QSettings settings("MinimalLauncher", "Instancias");
    for (const QString &group : settings.childGroups())
    {
        settings.beginGroup(group);
        QString name = settings.value("nombre").toString();
        settings.endGroup();
        if (name.isEmpty())
            continue;

        QListWidgetItem *item = new QListWidgetItem(m_instanceList);
        InstanceWidget *widget = new InstanceWidget(name, m_instanceList);
        item->setSizeHint(widget->sizeHint());
        m_instanceList->addItem(item);
        m_instanceList->setItemWidget(item, widget);
        // --- CHANGE START ---
        // Passed 'item' to conectarContexto
        conectarContexto(widget, name, item);
        // --- CHANGE END ---
    }

    // Seleccionar la primera instancia por defecto si hay alguna
    if (m_instanceList->count() > 0) {
        m_instanceList->setCurrentRow(0);
    }

    // Asegurar que el skinViewer se actualice si ya hay una skin guardada al inicio
    QSettings userSettingsInitial("DarkyvaLauncher", "User");
    QString initialSkinPathForViewer = userSettingsInitial.value("skinPath", ":/skins/default.png").toString();
    QPixmap initialSkinMapForViewer(initialSkinPathForViewer);
    if (!initialSkinMapForViewer.isNull() && skinViewer) {
        skinViewer->setSkin(initialSkinMapForViewer.toImage());
    } else if (skinViewer) {
        skinViewer->setSkin(QPixmap(":/skins/default.png").toImage());
    }


    QPushButton *playBtn = new QPushButton("JUGAR", this);
    playBtn->setObjectName("accent"); // Estilo de botón de acción principal
    playBtn->setFixedHeight(40); // Altura fija para el botón Jugar
    connect(playBtn, &QPushButton::clicked, this, &HomeWindow::onPlayButtonClicked); // Conectar el botón
    leftLayout->addWidget(playBtn);

    addInstanceBtn = new QPushButton("+ Crear instancia", this);
    // addInstanceBtn->setObjectName("accent"); // Ya no es accent, es un botón normal
    leftLayout->addWidget(addInstanceBtn);

    connect(addInstanceBtn, &QPushButton::clicked, this, [this]()
            {
        if (crearPage) {
            centralStack->removeWidget(crearPage);
            crearPage->deleteLater();
            crearPage = nullptr;
        }
        crearPage = new NewCrearInstanceWidget(this);
        centralStack->addWidget(crearPage);
        centralStack->setCurrentWidget(crearPage);

        connect(crearPage, &NewCrearInstanceWidget::instanceCreated, this, [this](const QString &name) {
            QSettings settings("MinimalLauncher", "Instancias");
            QString group = QString("instance_%1").arg(name);
            settings.beginGroup(group);
            QString nombre = settings.value("nombre").toString();
            settings.endGroup();

            if (!nombre.isEmpty()) {
                QListWidgetItem *item = new QListWidgetItem(m_instanceList);
                InstanceWidget *widget = new InstanceWidget(nombre, m_instanceList);
                item->setSizeHint(widget->sizeHint());
                m_instanceList->addItem(item);
                m_instanceList->setItemWidget(item, widget);
                // --- CHANGE START ---
                // Passed 'item' to conectarContexto
                conectarContexto(widget, nombre, item);
                // --- CHANGE END ---
            }

            centralStack->setCurrentWidget(homePage);
            if (crearPage) {
                centralStack->removeWidget(crearPage);
                crearPage->deleteLater();
                crearPage = nullptr;
            }
        });
        connect(crearPage, &NewCrearInstanceWidget::cancelClicked, this, [this]() {
            centralStack->setCurrentWidget(homePage);
            if (crearPage) {
                centralStack->removeWidget(crearPage);
                crearPage->deleteLater();
                crearPage = nullptr;
            }
        }); });

    // Contenedor para botones de navegación secundarios
    QWidget* navigationButtonsWidget = new QWidget();
    QVBoxLayout* navigationButtonsLayout = new QVBoxLayout(navigationButtonsWidget);
    navigationButtonsLayout->setContentsMargins(0,0,0,0);
    navigationButtonsLayout->setSpacing(5);


    modsPageBtn = new QPushButton("Mods", this);
    // modsPageBtn->setObjectName("navigationButton");
    navigationButtonsLayout->addWidget(modsPageBtn);
    connect(modsPageBtn, &QPushButton::clicked, [this]()
            {
        if (!modsPage) {
            modsPage = new ModsPageWidget(this);
            centralStack->addWidget(modsPage);
        }
        centralStack->setCurrentWidget(modsPage); });

    hostingPageBtn = new QPushButton("Hosting", this);
    // hostingPageBtn->setObjectName("navigationButton");
    navigationButtonsLayout->addWidget(hostingPageBtn);
    connect(hostingPageBtn, &QPushButton::clicked, this, [this]()
            {
        if (!hostingPage) {
            hostingPage = new HostingPageWidget(this);
            centralStack->addWidget(hostingPage);
        }
        centralStack->setCurrentWidget(hostingPage); });

    serversPageBtn = new QPushButton("Servidores", this);
    // serversPageBtn->setObjectName("navigationButton");
    navigationButtonsLayout->addWidget(serversPageBtn);
    connect(serversPageBtn, &QPushButton::clicked, this, [this]()
            {
        if (!serversPage) {
            serversPage = new ServersPageWidget(this, this);
            centralStack->addWidget(serversPage);
        }
        centralStack->setCurrentWidget(serversPage); });

    leftLayout->addWidget(navigationButtonsWidget);

    leftLayout->addStretch(1); // Empuja el skin viewer y cambiar fondo hacia abajo

    skinViewer = new Skin3DWidget(this);
    skinViewer->setFixedSize(180, 220); // Un poco más pequeño
    leftLayout->addWidget(skinViewer, 0, Qt::AlignCenter);

    m_changeBackgroundBtn = new QPushButton("Cambiar Fondo", this);
    // m_changeBackgroundBtn->setStyleSheet("background-color: #555; color: white; border-radius: 6px; padding: 8px;"); // Se maneja por QSS
    leftLayout->addWidget(m_changeBackgroundBtn);
    connect(m_changeBackgroundBtn, &QPushButton::clicked, this, &HomeWindow::onChangeBackgroundClicked);


    // La carga inicial del skin en avatar y skinViewer ya se maneja antes y después de la creación de m_instanceList

    centralStack = new QStackedWidget(this);
    centralStack->setObjectName("centralStack");


    homePage = new QWidget(this);
    homePage->setObjectName("homePage"); // ID para estilo
    // homePage->setStyleSheet("background-color: #1e1e2f; border-radius: 10px;"); // Se maneja por QSS
    QVBoxLayout *centerLayout = new QVBoxLayout(homePage);

    QGroupBox *welcomeGroup = new QGroupBox("Bienvenido", this);
    QVBoxLayout *wgLayout = new QVBoxLayout(welcomeGroup);
    QLabel *notif = new QLabel("¡Bienvenido a Darkyva Launcher!", this);
    wgLayout->addWidget(notif);
    welcomeGroup->setLayout(wgLayout);
    centerLayout->addWidget(welcomeGroup);

    QGroupBox *newsGroup = new QGroupBox("Novedades", this);
    QVBoxLayout *ngLayout = new QVBoxLayout(newsGroup);
    QLabel *newsTitle = new QLabel("Novedades y Actualizaciones", this);
    newsTitle->setStyleSheet("font-size: 18px; font-weight: bold; color: #3f51b5; margin-bottom: 5px;");
    ngLayout->addWidget(newsTitle);

    QLabel *newsDesc = new QLabel("Descubre las últimas mejoras de tu launcher favorito.", this);
    ngLayout->addWidget(newsDesc);
    newsGroup->setLayout(ngLayout);
    centerLayout->addWidget(newsGroup);

    centerLayout->addStretch();
    centralStack->addWidget(homePage);

    mainLayout->addWidget(leftPanel, 1);
    mainLayout->addWidget(centralStack, 3);

    setWindowTitle("Darkyva Studio - Inicio");
    resize(1100, 650);

    QSettings appearanceSettings("DarkyvaLauncher", "Appearance");
    QString savedBgPath = appearanceSettings.value("backgroundPath").toString();
    if (!savedBgPath.isEmpty())
    {
        applyBackground(savedBgPath);
    }
    else
    {
        applyBackground("");
    }
}

void HomeWindow::goBackToMainWindow()
{
    if (centralStack->currentWidget() != homePage)
    {
        centralStack->setCurrentWidget(homePage);
        if (crearPage)
        {
            centralStack->removeWidget(crearPage);
            crearPage->deleteLater();
            crearPage = nullptr;
        }
        if (editPage)
        {
            centralStack->removeWidget(editPage);
            editPage->deleteLater();
            editPage = nullptr;
        }
    }
}

QString HomeWindow::getCurrentlySelectedInstanceName() const
{
    if (m_instanceList && m_instanceList->currentItem())
    {
        QListWidgetItem *currentItem = m_instanceList->currentItem();
        if (currentItem)
        {
            InstanceWidget *widget = qobject_cast<InstanceWidget *>(m_instanceList->itemWidget(currentItem));
            if (widget)
            {
                return widget->instanceName();
            }
        }
    }
    return QString();
}

void HomeWindow::onChangeBackgroundClicked()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "Seleccionar Imagen de Fondo",
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        "Imágenes y GIFs (*.png *.jpg *.jpeg *.bmp *.gif)");

    if (!filePath.isEmpty())
    {
        bool isAnimated = filePath.toLower().endsWith(".gif");
        applyBackground(filePath);

        QSettings appearanceSettings("DarkyvaLauncher", "Appearance");
        appearanceSettings.setValue("backgroundPath", filePath);
        appearanceSettings.setValue("backgroundIsAnimated", isAnimated);
        appearanceSettings.sync();
    }
}

void HomeWindow::applyBackground(const QString &imagePath)
{
    QWidget *cw = centralWidget()->findChild<QWidget*>("homeCentralWidget"); // Buscar el widget específico
    if (!cw) {
        qWarning() << "QWidget#homeCentralWidget no encontrado para aplicar fondo.";
        return;
    }

    if (imagePath.isEmpty() || !QFile::exists(imagePath))
    {
        qDebug() << "Aplicando fondo por defecto (ruta de imagen vacía o archivo no existe):" << imagePath;
        cw->setStyleSheet("QWidget#homeCentralWidget { background-color: #2c3e50; border-image: none; }"); // Usar color base del tema
        return;
    }

    // Escapar la ruta del archivo para usarla en QSS url()
    QString escapedPath = imagePath;
    escapedPath.replace("\\", "/"); // Asegurar slashes hacia adelante para QSS
                                   // No se necesita QUrl::fromLocalFile para QSS, solo la ruta directa.

    // Aplicar solo al widget #homeCentralWidget para no afectar a otros elementos del overallLayout
    QString style = QString(
                        "QWidget#homeCentralWidget {"
                        "   border-image: url(\"%1\") 0 0 0 0 stretch stretch;"
                        "   background-origin: border-box;" // background-origin y clip a border-box para cubrir todo el widget
                        "   background-clip: border-box;"
                        "}"
                        "QWidget#homeCentralWidget > QStackedWidget {" // Asegurar que el StackedWidget dentro sea transparente
                        "   background-color: transparent;"
                        "}"
                       ).arg(escapedPath);

    // Es importante que los estilos de leftPanel y homePage (si es un QWidget separado con ese nombre)
    // se manejen en la hoja de estilos principal para no ser sobreescritos aquí o causar conflictos.
    // Solo estamos cambiando el fondo de homeCentralWidget.

    cw->setStyleSheet(style);
    qDebug() << "Fondo de imagen aplicado:" << imagePath;
}


void HomeWindow::onPlayButtonClicked()
{
    QString instanceName = getCurrentlySelectedInstanceName();
    if (instanceName.isEmpty()) {
        QMessageBox::warning(this, "Error", "No hay ninguna instancia seleccionada para jugar.");
        return;
    }

    qDebug() << "Botón Jugar presionado para la instancia:" << instanceName;

    // Mostrar barra de progreso y etiqueta
    if (m_progressLabel) {
        m_progressLabel->setText(QString("Preparando %1...").arg(instanceName));
        m_progressLabel->setVisible(true);
    }
    if (m_progressBar) {
        m_progressBar->setValue(0);
        m_progressBar->setVisible(true);
    }

    // TODO: Recuperar configuración de la instancia desde QSettings
    QSettings settings("MinimalLauncher", "Instancias");
    QString groupName = QString("instance_%1").arg(instanceName);
    settings.beginGroup(groupName);
    QString version = settings.value("version").toString();
    QString gameDir = settings.value("gameDir").toString();
    // ... obtener más configuraciones ...
    settings.endGroup();

    qDebug() << "  Versión:" << version;
    qDebug() << "  Directorio del juego:" << gameDir;

    if (gameDir.isEmpty()) {
        QMessageBox::critical(this, "Error de Configuración", QString("El directorio del juego para la instancia '%1' no está configurado.").arg(instanceName));
        if (m_progressLabel) m_progressLabel->setVisible(false);
        if (m_progressBar) m_progressBar->setVisible(false);
        return;
    }

    // Crear directorio del juego si no existe
    QDir dir(gameDir);
    if (!dir.exists()) {
        if (m_progressLabel) m_progressLabel->setText(QString("Creando directorio %1...").arg(gameDir));
        if (!dir.mkpath(".")) {
            QMessageBox::critical(this, "Error", QString("No se pudo crear el directorio del juego: %1").arg(gameDir));
            if (m_progressLabel) m_progressLabel->setVisible(false);
            if (m_progressBar) m_progressBar->setVisible(false);
            return;
        }
    }


    // Simulación de progreso (reemplazar con lógica real más adelante)
    // Aquí es donde iría la lógica de descarga, instalación y ejecución.
    // Por ahora, solo simularemos algunos pasos.

    // Ejemplo de cómo podrías actualizar el progreso:
    // Para una tarea real, esto estaría conectado a señales de QNetworkReply o QProcess.

    // Simulación Paso 1: "Descargando"
    if (m_progressBar && m_progressLabel) {
        m_progressLabel->setText(QString("Descargando archivos para %1...").arg(instanceName));
        // Simular un delay y actualización de progreso
        // En un caso real, esto sería asíncrono.
        // Para mantener la UI responsiva, esta simulación debería hacerse con QTimer.
        // Por simplicidad aquí, será bloqueante, lo cual NO es ideal para una app real.
        for (int i = 0; i <= 50; ++i) {
            m_progressBar->setValue(i);
            QCoreApplication::processEvents(); // Mantener la UI actualizada (NO USAR EN PRODUCCIÓN PARA DELAYS LARGOS)
            // QThread::msleep(20); // Pequeña pausa
        }
    }

    // Simulación Paso 2: "Instalando"
    if (m_progressBar && m_progressLabel) {
        m_progressLabel->setText(QString("Instalando componentes para %1...").arg(instanceName));
        for (int i = 51; i <= 80; ++i) {
            m_progressBar->setValue(i);
            QCoreApplication::processEvents();
            // QThread::msleep(25);
        }
    }

    // Simulación Paso 3: "Iniciando"
    if (m_progressBar && m_progressLabel) {
        m_progressLabel->setText(QString("Iniciando %1...").arg(instanceName));
        for (int i = 81; i <= 100; ++i) {
            m_progressBar->setValue(i);
            QCoreApplication::processEvents();
            // QThread::msleep(15);
        }
    }

    qDebug() << "Simulación de inicio completada para" << instanceName;

    // Opcional: Ocultar la barra después de un tiempo o cuando el juego realmente se cierre.
    // Por ahora, la dejamos visible al 100%.
    // if (m_progressLabel) m_progressLabel->setText("¡Juego iniciado!"); // O algún mensaje final
}