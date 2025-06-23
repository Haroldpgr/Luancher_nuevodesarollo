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
      homePage(nullptr)
{
    setupUI();
}

HomeWindow::~HomeWindow()
{
}

void HomeWindow::setupUI()
{
    QString generalStyleSheet = R"(
        QMainWindow { background-color: #1e1e2f; }
        QWidget { color: #eaeaea; }
        QLabel { color: #d0d0d0; font-size: 13px; }
        QPushButton { background-color: #444; color: white; border-radius: 6px; padding: 8px; font-size: 13px; }
        QPushButton:hover { background-color: #555; }
        QPushButton#accent { background-color: #3f51b5; color: white; }
        QPushButton#accent:hover { background-color: #4a67d6; }
        QListWidget { background-color: rgb(28, 31, 33); border-radius: 6px; border: 1px solid #444; }
        QListWidget::item { padding: 5px; }
        QGroupBox { background-color: #2a2a40; border: 1px solid #444; border-radius: 8px; margin-top: 1em; padding: 1em; }
        QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; padding: 0 5px 0 5px; color: #3f51b5; font-weight: bold; background-color: #2a2a40; border-radius: 4px; }
        QStackedWidget { background-color: transparent; }
    )";
    this->setStyleSheet(generalStyleSheet);

    QWidget *central = new QWidget(this);
    central->setObjectName("homeCentralWidget");
    mainLayout = new QHBoxLayout(central);
    setCentralWidget(central);

    leftPanel = new QWidget(this);
    leftPanel->setStyleSheet("background-color: #2a2a40; border-radius: 10px;");
    leftLayout = new QVBoxLayout(leftPanel);

    QPushButton *backArrowBtn = new QPushButton(this);
    backArrowBtn->setIcon(QIcon(":/app_icons/arrow_back.png"));
    backArrowBtn->setIconSize(QSize(32, 32));
    backArrowBtn->setFixedSize(40, 40);
    backArrowBtn->setStyleSheet(R"(
    QPushButton { background-color: transparent; border: none; padding: 4px; }
    QPushButton:hover { background-color: #3f51b5; }
)");
    leftLayout->addWidget(backArrowBtn);
    connect(backArrowBtn, &QPushButton::clicked, this, &HomeWindow::goBackToMainWindow);
    backArrowBtn->setIconSize(QSize(32, 32));
    backArrowBtn->setFixedSize(40, 40);
    backArrowBtn->setStyleSheet(R"(
        QPushButton { background-color: transparent; border: none; padding: 4px; }
        QPushButton:hover { background-color: #3f51b5; }
    )");
    leftLayout->addWidget(backArrowBtn);
    leftLayout->addStretch();
    connect(backArrowBtn, &QPushButton::clicked, this, &HomeWindow::goBackToMainWindow);

    QLabel *logo = new QLabel("Darkyva Launcher", this);
    logo->setStyleSheet("font-size: 20px; font-weight: bold; color: #3f51b5;");
    logo->setAlignment(Qt::AlignCenter);
    leftLayout->addWidget(logo);

    QWidget *userInfo = new QWidget(this);
    QHBoxLayout *userLayout = new QHBoxLayout(userInfo);
    userLayout->setContentsMargins(8, 8, 8, 8);
    userLayout->setSpacing(8);

    avatar = new QLabel(this);
    avatar->setFixedSize(32, 32);
    avatar->setPixmap(QPixmap(":/skins/default.png").scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    userLayout->addWidget(avatar);

    QLabel *userText = new QLabel(QString("Conectado como\n%1").arg(m_account.username), this);
    userLayout->addWidget(userText);
    userInfo->setLayout(userLayout);
    leftLayout->addWidget(userInfo);

    selectSkinBtn = new QPushButton("Elegir Skin", this);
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
            if (avatar) avatar->setPixmap(pixmap.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            qDebug() << "Failed to fetch skin from Minotar:" << reply->errorString();
            QSettings userSettings("DarkyvaLauncher", "User");
            QString savedSkinPath = userSettings.value("skinPath", ":/skins/default.png").toString();
            QPixmap savedSkinMap(savedSkinPath);
            if (!savedSkinMap.isNull()) {
                if (avatar) avatar->setPixmap(savedSkinMap.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                if (skinViewer) skinViewer->setSkin(savedSkinMap.toImage());
            }
        }
        reply->deleteLater(); });

    m_instanceList = new QListWidget(this);
    leftLayout->addWidget(m_instanceList);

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

    QPushButton *playBtn = new QPushButton("JUGAR", this);
    playBtn->setObjectName("accent");
    leftLayout->addWidget(playBtn);

    addInstanceBtn = new QPushButton("+ Crear instancia", this);
    addInstanceBtn->setObjectName("accent");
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

    modsPageBtn = new QPushButton("Mods", this);
    modsPageBtn->setObjectName("modsPageBtn");
    leftLayout->addWidget(modsPageBtn);
    connect(modsPageBtn, &QPushButton::clicked, [this]()
            {
        if (!modsPage) {
            modsPage = new ModsPageWidget(this);
            centralStack->addWidget(modsPage);
        }
        centralStack->setCurrentWidget(modsPage); });

    hostingPageBtn = new QPushButton("Hosting", this);
    hostingPageBtn->setObjectName("accent");
    leftLayout->addWidget(hostingPageBtn);
    connect(hostingPageBtn, &QPushButton::clicked, this, [this]()
            {
        if (!hostingPage) {
            hostingPage = new HostingPageWidget(this);
            centralStack->addWidget(hostingPage);
        }
        centralStack->setCurrentWidget(hostingPage); });

    serversPageBtn = new QPushButton("Servidores", this);
    serversPageBtn->setObjectName("accent");
    leftLayout->addWidget(serversPageBtn);
    connect(serversPageBtn, &QPushButton::clicked, this, [this]()
            {
        if (!serversPage) {
            serversPage = new ServersPageWidget(this, this);
            centralStack->addWidget(serversPage);
        }
        centralStack->setCurrentWidget(serversPage); });

    m_changeBackgroundBtn = new QPushButton("Cambiar Fondo", this);
    m_changeBackgroundBtn->setStyleSheet("background-color: #555; color: white; border-radius: 6px; padding: 8px;");
    leftLayout->addWidget(m_changeBackgroundBtn);
    connect(m_changeBackgroundBtn, &QPushButton::clicked, this, &HomeWindow::onChangeBackgroundClicked);

    skinViewer = new Skin3DWidget(this);
    skinViewer->setFixedSize(200, 250);
    leftLayout->addWidget(skinViewer, 0, Qt::AlignCenter);

    QSettings userSettings("DarkyvaLauncher", "User");
    QString initialSkinPath = userSettings.value("skinPath", ":/skins/default.png").toString();
    QPixmap initialSkinMap(initialSkinPath);
    if (!initialSkinMap.isNull())
    {
        if (skinViewer)
            skinViewer->setSkin(initialSkinMap.toImage());
        if (avatar)
            avatar->setPixmap(initialSkinMap.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    centralStack = new QStackedWidget(this);

    homePage = new QWidget(this);
    homePage->setStyleSheet("background-color: #1e1e2f; border-radius: 10px;");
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
    QWidget *cw = centralWidget();
    if (!cw)
        return;

    if (imagePath.isEmpty() || !QFile::exists(imagePath))
    {
        qDebug() << "Applying default background (image path empty or file does not exist):" << imagePath;
        // --- CHANGE START ---
        // Removed .arg() as it's not needed for direct string literal.
        cw->setStyleSheet("QWidget#homeCentralWidget { background-color: #1e1e2f; border-image: none; }");
        // --- CHANGE END ---
        return;
    }

    QString imageUrl = QUrl::fromLocalFile(imagePath).toString(QUrl::FullyEncoded).replace("'", "%27").replace("(", "%28").replace(")", "%29");

    QString style = QString(
                        "QWidget#homeCentralWidget {"
                        "   border-image: url('%1') 0 0 0 0 stretch stretch;"
                        "   background-origin: content;"
                        "   background-clip: border-box;"
                        "}"
                        "QWidget#homeCentralWidget QStackedWidget {"
                        "   background-color: transparent;"
                        "}"
                        "QWidget#leftPanel { background-color: #2a2a40; border-radius: 10px; }"
                        "QWidget#homePage { background-color: #1e1e2f; border-radius: 10px; }")
                        .arg(imageUrl);

    cw->setStyleSheet(style);
    qDebug() << "Applied background image:" << imagePath;
}