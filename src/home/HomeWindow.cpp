#include "HomeWindow.h"
#include "InstanceWidget.h"
#include "render/Skin3DWidget.h"
#include "../render/HeadWidget.h" // Asegúrate de que esta ruta sea correcta
// #include "../crear/CrearInstanceWidget.h" // Old
#include "../crear/NewCrearInstanceWidget.h" // New
// #include "../editar/EditInstanceWidget.h" // Old
#include "../editar/NewEditInstanceWidget.h" // New
#include "../Account.h"
#include "../resources/arrow_back_data.h"
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>
#include <QListWidget>
#include <QMenu>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QSettings>
#include <QDesktopServices>
#include <QUrl>
#include <QPixmap>
#include <QFileDialog>
#include <QDir>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QFileDialog>
#include <QPainter>
#include <QStackedWidget>
#include <QIcon>
#include <QSize>
// Función que conecta el menú contextual a una instancia
void HomeWindow::conectarContexto(InstanceWidget *widget, const QString &name, QListWidget *instanceList, QListWidgetItem *item)
{
    connect(widget, &InstanceWidget::settingsClicked, this, [=]()
            {
        QMenu menu;
        menu.setStyleSheet("QMenu { background: #2a2a40; color: #eaeaea; border-radius: 6px; }"
                           "QMenu::item:selected { background: #3f51b5; color: white; }");

        menu.addAction("Editar instalación", [=]() {
            if (editPage) {
                centralStack->removeWidget(editPage);
                editPage->deleteLater();
                editPage = nullptr;
            }
            editPage = new NewEditInstanceWidget(this); // Use NewEditInstanceWidget

            QSettings s("MinimalLauncher", "Instancias");
            QString groupNameForLoad = QString("instance_%1").arg(name); // Use 'name' for loading
            s.beginGroup(groupNameForLoad);
            editPage->loadInstanceData(s, name); // Pass settings and original name
            s.endGroup();

            centralStack->addWidget(editPage);
            centralStack->setCurrentWidget(editPage);

            // Connect to instanceSaved signal
            connect(editPage, &NewEditInstanceWidget::instanceSaved, this, [=](const QString &originalName, const QString &newName) {
                QSettings ss("MinimalLauncher", "Instancias");
                QString originalGroup = QString("instance_%1").arg(originalName);

                // If name could change and did, we'd need to remove old group and save to new.
                // But since name is read-only in NewEditInstanceWidget, we just save to original group.
                ss.beginGroup(originalGroup);
                ss.setValue("nombre", newName); // newName is instanceName() from widget
                ss.setValue("tipo", editPage->selectedTipo());
                ss.setValue("version", editPage->selectedMinecraftVersion().split(" ").first()); // Save raw MC version
                ss.setValue("modVersion", editPage->selectedModLoaderVersion().split(" ").first()); // Save raw mod version

                // For Forge/NeoForge, save the full display string if needed for exact restoration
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

                // Update UI ListWidget item text if name changed (though it's read-only now)
                // widget->setName(newName); // 'widget' is the InstanceWidget from conectarContexto

                centralStack->setCurrentWidget(homePage);
                if (editPage) {
                    centralStack->removeWidget(editPage);
                    editPage->deleteLater();
                    editPage = nullptr;
                }
            });

            connect(editPage, &NewEditInstanceWidget::cancelClicked, this, [=]() {
                centralStack->setCurrentWidget(homePage);
                 if (editPage) {
                    centralStack->removeWidget(editPage);
                    editPage->deleteLater();
                    editPage = nullptr;
                }
            });

            connect(editPage, &NewEditInstanceWidget::deleteClicked, this, [this, instanceList, item, name](const QString &instanceNameToDelete) {
                // Name here is the original name captured by the outer lambda
                QSettings settings("MinimalLauncher", "Instancias");
                QString groupToDelete = QString("instance_%1").arg(instanceNameToDelete);

                bool useSeparate = settings.value(groupToDelete + "/separateFolder", true).toBool();
                QString gameDir = settings.value(groupToDelete + "/gameDir").toString();

                settings.remove(groupToDelete); // Remove from QSettings
                settings.sync();

                // Remove from UI list
                // It's safer to find the item again in case the list was modified,
                // but for now, assume 'item' captured by the outer lambda is still valid.
                // If 'item' is not valid, we'd need to iterate instanceList to find the item by 'instanceNameToDelete'.
                int row = instanceList->row(item);
                if (row != -1) {
                    delete instanceList->takeItem(row);
                } else {
                     qDebug() << "Could not find item in list for deletion:" << instanceNameToDelete;
                     // Fallback: Iterate and find by name if item pointer is stale
                     for(int i = 0; i < instanceList->count(); ++i) {
                        QListWidgetItem* currentItem = instanceList->item(i);
                        InstanceWidget* currentWidget = qobject_cast<InstanceWidget*>(instanceList->itemWidget(currentItem));
                        if (currentWidget && currentWidget->instanceName() == instanceNameToDelete){
                            delete instanceList->takeItem(i);
                            break;
                        }
                    }
                }

                // Remove the instance's game directory if it's a separate directory
                if (useSeparate && !gameDir.isEmpty()) {
                    QDir dir(gameDir);
                    if (dir.exists()) {
                        if (!dir.removeRecursively()) {
                             QMessageBox::warning(this, "Error Borrando Directorio",
                                                  QString("No se pudo borrar el directorio de la instancia: %1").arg(gameDir));
                        }
                    }
                }

                centralStack->setCurrentWidget(homePage);
                if (editPage) {
                    centralStack->removeWidget(editPage);
                    editPage->deleteLater();
                    editPage = nullptr;
                }
            });
        });

        menu.addAction(QIcon(":/icons/folder.png"), "Abrir directorio", [=]() {
            QSettings s("MinimalLauncher", "Instancias");
            QString groupToOpen = QString("instance_%1").arg(name); // Use 'name' from conectarContexto
            s.beginGroup(groupToOpen);
            QString dir = s.value("gameDir").toString();
            s.endGroup();
            if (!dir.isEmpty())
                QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
            else
                QMessageBox::warning(nullptr, "Directorio no encontrado", "No se ha configurado un directorio.");
        });

        // The "Borrar instalación" action is removed from here as it's handled by NewEditInstanceWidget's deleteBtn
        // menu.addAction(QIcon(":/icons/trash.png"), "Borrar instalación", [=]() { ... });

        menu.exec(QCursor::pos()); });
}

/*************  ✨ Windsurf Command ⭐  *************/
/**
 * Constructs a HomeWindow object, which serves as the main window for the Darkyva Launcher.

/*******  ff43f1cb-0ae5-4edc-adf9-c4fead92686d  *******/
HomeWindow::HomeWindow(const Account &account, QWidget *parent)
    : QMainWindow(parent)
{
    QHBoxLayout *mainLayout = nullptr;
    QWidget *central = new QWidget(this);
    mainLayout = new QHBoxLayout(central); // Ahora miWidget existe // Asegúrate de aplicar el layout a central
    setCentralWidget(central);

    // Panel izquierdo
    QWidget *leftPanel = new QWidget(this);
    leftPanel->setStyleSheet("background-color: #2a2a40; border-radius: 10px;");
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);

    // Botón de flecha hacia atrás
    QPushButton *backArrowBtn = new QPushButton(this);
    QPixmap pixmap;
    // Ruta que estás usando
    bool loaded = pixmap.loadFromData(arrow_back_png_data, arrow_back_png_size, "PNG"); // Usa la ruta completa que crees que es correcta

    QIcon backIcon(pixmap);

    if (!loaded || backIcon.isNull()) {
        qDebug() << "ERROR: ¡El icono NO SE PUDO CARGAR DESDE DATOS BINARIOS!";
        qDebug() << "Verifique si el formato (PNG en loadFromData) es correcto y si los datos son válidos.";
        QMessageBox::warning(this, "Error de Carga",
                             "No se pudo cargar el icono de retroceso desde los datos binarios incrustados.");
    } else {
        qDebug() << "INFO: Icono cargado exitosamente DESDE DATOS BINARIOS.";
    }

    backArrowBtn->setIcon(backIcon);
    backArrowBtn->setIconSize(QSize(32, 32)); // Ajusta el tamaño según necesites
    backArrowBtn->setFixedSize(40, 40); // Mantén el tamaño fijo si quieres

    // Estilo para que el botón no tenga borde y el fondo sea transparente,
    // pero manteniendo el color del icono si este no es blanco.
    backArrowBtn->setStyleSheet(R"(
    QPushButton {
        background-color: #2a2a40; /* TEMPORAL: Fondo azul para ver si el icono aparece */
        border: none;
        /* padding: 0px; */ /* Comenta o quita esto para la prueba */
    }
    QPushButton:hover {
        background-color: #3f51b5;
    }
    )");

    leftLayout->addWidget(backArrowBtn);
    leftLayout->addStretch();

    // Conecta el botón a la nueva señal goBackToMainWindow
    connect(backArrowBtn, &QPushButton::clicked, this, &HomeWindow::goBackToMainWindow);

    // Conexión para volver a la página principal del launcher
    connect(backArrowBtn, &QPushButton::clicked, this, [=]()
            {
    if (centralStack) {
        centralStack->setCurrentIndex(0);  // Asume que MainWindow está en el índice 0
    } });
    QLabel *logo = new QLabel("Darkyva Launcher", this);
    logo->setStyleSheet("font-size: 20px; font-weight: bold; color: #3f51b5;");
    logo->setAlignment(Qt::AlignCenter);
    leftLayout->addWidget(logo);

    // Avatar + nombre del usuario
    QWidget *userInfo = new QWidget(this);
    QHBoxLayout *userLayout = new QHBoxLayout(userInfo);
    userLayout->setContentsMargins(8, 8, 8, 8);
    userLayout->setSpacing(8);

    // Imagen de avatar
    avatar = new QLabel(this);
    avatar->setFixedSize(32, 32);
    avatar->setPixmap(QPixmap(":/skins/default.png").scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    userLayout->addWidget(avatar);

    // Nombre del usuario
    QLabel *userText = new QLabel(QString("Conectado como\n%1").arg(account.username), this);
    userText->setStyleSheet("color: #d0d0d0; font-size: 12px;");
    userLayout->addWidget(userText);
    userInfo->setLayout(userLayout);
    leftLayout->addWidget(userInfo);

    // Botón para elegir skin
    QPushButton *selectSkinBtn = new QPushButton("Elegir Skin", this);
    selectSkinBtn->setStyleSheet("background-color: #444; color:white; border-radius:6px; padding:4px;");
    leftLayout->addWidget(selectSkinBtn);

    // Descargar el avatar renderizado desde Minotar
    netManager = new QNetworkAccessManager(this);
    QString skinUrl = QString("https://minotar.net/helm/%1/32.png").arg(account.username);
    QNetworkRequest request((QUrl(skinUrl)));

    QNetworkReply *reply = netManager->get(request);
    connect(reply, &QNetworkReply::finished, this, [=]()
            {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray imgData = reply->readAll();
            QPixmap pixmap;
            pixmap.loadFromData(imgData);
            avatar->setPixmap(pixmap.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        reply->deleteLater(); });

    // Lista de instancias
    QListWidget *instanceList = new QListWidget(this);
    instanceList->setStyleSheet("background-color:rgb(28, 31, 33); border-radius: 6px;");
    leftLayout->addWidget(instanceList);

    // Cargar instancias existentes
    QSettings settings("MinimalLauncher", "Instancias");
    for (const QString &group : settings.childGroups())
    {
        settings.beginGroup(group);
        QString name = settings.value("nombre").toString();
        settings.endGroup();

        if (name.isEmpty())
            continue;

        QListWidgetItem *item = new QListWidgetItem(instanceList);
        InstanceWidget *widget = new InstanceWidget(name, instanceList);
        item->setSizeHint(widget->sizeHint());
        instanceList->addItem(item);
        instanceList->setItemWidget(item, widget);
        conectarContexto(widget, name, instanceList, item);
    }

    QPushButton *playBtn = new QPushButton("JUGAR", this);
    playBtn->setStyleSheet("background-color: #3f51b5; color: white; font-size: 18px; padding: 12px; border-radius: 8px;");
    leftLayout->addWidget(playBtn);

    QPushButton *addInstanceBtn = new QPushButton("+ Crear instancia", this);
    addInstanceBtn->setStyleSheet("background-color: #3f51b5; color: white; border-radius: 8px; padding: 8px;");
    connect(addInstanceBtn, &QPushButton::clicked, this, [this, instanceList]()
            {
                if (crearPage)
                {
                    centralStack->removeWidget(crearPage);
                    crearPage->deleteLater();
                    crearPage = nullptr;
                }

                crearPage = new NewCrearInstanceWidget(this); // Use NewCrearInstanceWidget
                centralStack->addWidget(crearPage);
                centralStack->setCurrentWidget(crearPage);

                connect(crearPage, &NewCrearInstanceWidget::instanceCreated, this, [this, instanceList](const QString &name) // Update signal source
                        {
        QSettings settings("MinimalLauncher", "Instancias");
        QString group = QString("instance_%1").arg(name);
        settings.beginGroup(group);
        QString nombre = settings.value("nombre").toString();
        settings.endGroup();

        if (!nombre.isEmpty()) {
            QListWidgetItem *item = new QListWidgetItem(instanceList);
            InstanceWidget *widget = new InstanceWidget(nombre, instanceList);
            item->setSizeHint(widget->sizeHint());
            instanceList->addItem(item);
            instanceList->setItemWidget(item, widget);
            conectarContexto(widget, nombre, instanceList, item);  // Asegura menú funciona
        }

        centralStack->setCurrentWidget(homePage);
        if (crearPage) {
            centralStack->removeWidget(crearPage);
            crearPage->deleteLater();
            crearPage = nullptr;
        } });
        // Add connection for cancelClicked
        connect(crearPage, &NewCrearInstanceWidget::cancelClicked, this, [this]() {
            centralStack->setCurrentWidget(homePage);
            if (crearPage) {
                centralStack->removeWidget(crearPage);
                crearPage->deleteLater();
                crearPage = nullptr;
            }
        });
    });
    leftLayout->addWidget(addInstanceBtn);

    // Cargar skin guardada o default
    QSettings userSettings("DarkyvaLauncher", "User");
    QString skinPath = userSettings.value("skinPath", ":/skins/default.png").toString();
    QPixmap skinMap(skinPath);
    if (!skinMap.isNull())
        avatar->setPixmap(skinMap.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // Widget para mostrar skin 3D
    Skin3DWidget *skinViewer = new Skin3DWidget(this);
    skinViewer->setFixedSize(200, 250);
    leftLayout->addWidget(skinViewer, 0, Qt::AlignCenter);
    if (!skinMap.isNull())
        skinViewer->setSkin(skinMap.toImage());
    // Botón para seleccionar skin
    connect(selectSkinBtn, &QPushButton::clicked, this, [=]()
            {
        QString file = QFileDialog::getOpenFileName(this,"Elegir Skin", QDir::homePath(),"Imágenes (*.png *.jpg)");
        if(file.isEmpty()) return;
        QImage img(file);
        if(img.isNull()){
            QMessageBox::warning(this,"Error","Imagen inválida."); return;
        }
        if(img.size() == QSize(64,32)){
            QImage ext(64,64,QImage::Format_RGBA8888);
            ext.fill(Qt::transparent);
            QPainter p(&ext); p.drawImage(0,0,img); p.end();
            img = ext;
        }
        if(img.size() != QSize(64,64)){
            QMessageBox::warning(this,"Error","Skin debe tener 64×64 o 64×32."); return;
        }
        skinViewer->setSkin(img);
        avatar->setPixmap(QPixmap::fromImage(img).scaled(32,32,Qt::KeepAspectRatio,Qt::SmoothTransformation));
        QSettings s("DarkyvaLauncher","User");
        s.setValue("skinPath", file);
        s.sync(); });

    // Panel central
    centralStack = new QStackedWidget(this);
    homePage = new QWidget(this);
    homePage->setStyleSheet("background-color: #1e1e2f; border-radius: 10px;");
    QVBoxLayout *centerLayout = new QVBoxLayout(homePage);

    QLabel *notif = new QLabel("¡Bienvenido a Darkyva Launcher!", this);
    notif->setStyleSheet("background-color:  #2a2a40; color: white; padding: 8px; font-weight: bold;");
    notif->setAlignment(Qt::AlignCenter);
    centerLayout->addWidget(notif);

    QLabel *newsTitle = new QLabel("<h2>Novedades y actualizaciones</h2>", this);
    newsTitle->setAlignment(Qt::AlignCenter);
    newsTitle->setStyleSheet("color: #eaeaea;");
    centerLayout->addWidget(newsTitle);

    QLabel *newsDesc = new QLabel("Descubre las últimas mejoras de tu launcher favorito.", this);
    newsDesc->setAlignment(Qt::AlignCenter);
    newsDesc->setStyleSheet("color: #b0b0b0;");
    centerLayout->addWidget(newsDesc);

    centerLayout->addStretch();
    homePage->setLayout(centerLayout);
    centralStack->addWidget(homePage);

    // Añadir ambos paneles al layout principal
    mainLayout->addWidget(leftPanel, 1);
    mainLayout->addWidget(centralStack, 3);

    // Acción de crear instancia
    connect(addInstanceBtn, &QPushButton::clicked, this, [=]()
            {
        if (crearPage) {
            centralStack->removeWidget(crearPage);
            crearPage->deleteLater();
            crearPage = nullptr;
        }
        crearPage = new NewCrearInstanceWidget(this); // Use NewCrearInstanceWidget
        centralStack->addWidget(crearPage);
        centralStack->setCurrentWidget(crearPage);

        connect(crearPage, &NewCrearInstanceWidget::instanceCreated, this, [=](const QString &name) { // Update signal source
            QSettings settings("MinimalLauncher", "Instancias");
            QString group = QString("instance_%1").arg(name);
            settings.beginGroup(group);
            QString nombre = settings.value("nombre").toString();
            settings.endGroup();

            if (!nombre.isEmpty()) {
                QListWidgetItem *item = new QListWidgetItem(instanceList);
                InstanceWidget *widget = new InstanceWidget(nombre, instanceList);
                item->setSizeHint(widget->sizeHint());
                instanceList->addItem(item);
                instanceList->setItemWidget(item, widget);
                conectarContexto(widget, nombre, instanceList, item);
            }

            centralStack->setCurrentWidget(homePage);
            if (crearPage) {
                centralStack->removeWidget(crearPage);
                crearPage->deleteLater();
                crearPage = nullptr;
            }
        }); });

    setWindowTitle("Darkyva Studio - Inicio");
    resize(1100, 650);
}
