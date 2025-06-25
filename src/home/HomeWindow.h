#ifndef HOMEWINDOW_H
#define HOMEWINDOW_H

#include <QMainWindow>
#include <QListWidget>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSettings>
#include <QNetworkAccessManager>
#include <QMenu>
#include <QDir>
#include <QUrl>
#include <QDesktopServices>
#include <QPainter>
#include <QMessageBox>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDebug>
#include <QPixmap>
#include <QIcon>
#include <QGuiApplication>
#include <QScreen>
#include <QTextEdit>
#include <QGroupBox>
#include <QCursor>
#include <QProgressBar> // Añadir QProgressBar

#include "account.h"
#include "../crear/newcrearinstancewidget.h"
#include "InstanceWidget.h"
#include "../mods/modspagewidget.h"
#include "../hosting/hostingpagewidget.h"
#include "../servers/serverspagewidget.h"
#include "../editar/NewEditInstanceWidget.h"
#include "../render/skin3dwidget.h"

class HomeWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit HomeWindow(const Account &account, QWidget *parent = nullptr);
    ~HomeWindow();
    void goBackToMainWindow();
    QString getCurrentlySelectedInstanceName() const;

// --- CHANGE START ---
private slots: // Changed from 'private:'
// --- CHANGE END ---
    void onChangeBackgroundClicked();
    void onPlayButtonClicked(); // Slot para el botón Jugar

private:
    void setupUI();
    void setupLauncherDirectories(); // Para crear directorios en %appdata%
    void applyBackground(const QString &imagePath);
    // Removed QListWidget *instanceList parameter as it's not used and m_instanceList is safer
    void conectarContexto(InstanceWidget *widget, const QString &name, QListWidgetItem *item);

    Account m_account;

    // UI elements
    QWidget *leftPanel;
    QVBoxLayout *leftLayout;
    QHBoxLayout *mainLayout;
    QLabel *avatar;
    QPushButton *selectSkinBtn;
    QPushButton *addInstanceBtn;
    QListWidget *m_instanceList;

    QPushButton *modsPageBtn;
    QPushButton *hostingPageBtn;
    QPushButton *serversPageBtn;
    QPushButton *m_changeBackgroundBtn;

    QStackedWidget *centralStack;
    QWidget *homePage;

    NewCrearInstanceWidget *crearPage;
    NewEditInstanceWidget *editPage;
    ModsPageWidget *modsPage;
    HostingPageWidget *hostingPage;
    ServersPageWidget *serversPage;
    Skin3DWidget *skinViewer;

    QNetworkAccessManager *netManager;
    QProgressBar *m_progressBar; // Barra de progreso
    QLabel *m_progressLabel;   // Etiqueta para el texto de progreso
};

#endif // HOMEWINDOW_H