#pragma once

#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>
#include "ServerListItemWidget.h" // Include new item widget
// Forward declare HomeWindow to avoid circular dependency if HomeWindow.h includes ServersPageWidget.h
// If HomeWindow.h does not include ServersPageWidget.h, then #include "../home/HomeWindow.h" is fine.
// For safety, let's forward declare. Full include will be in .cpp.
class HomeWindow;

class ServersPageWidget : public QWidget {
    Q_OBJECT

public:
    explicit ServersPageWidget(HomeWindow *homeWin, QWidget *parent = nullptr); // Updated constructor
    ~ServersPageWidget();

private slots:
    // Slot to handle the join server action from list items
    void handleJoinServer(const QString &name, const QString &ip, int port);

private:
    void setupUi();
    void populateServersList(); // To fill the list
    void loadServersDataFromFile(); // New method to load data

    HomeWindow *m_homeWindow = nullptr; // Pointer to HomeWindow

    // Data structure for server info
    struct ServerDisplayData {
        QString name;
        QString description;
        QString ip;
        int port;
        QString iconPath; // For future use for actual icon display
    };

    // UI Elements
    QLabel *titleLabel;
    QListWidget *serversListWidget;

    // Layout
    QVBoxLayout *mainLayout;

    // Data storage
    QList<ServerDisplayData> m_allServersData;
};
