#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QString>

class ServerListItemWidget : public QWidget {
    Q_OBJECT

public:
    explicit ServerListItemWidget(const QString &name,
                                  const QString &description,
                                  const QString &ip,
                                  int port,
                                  // const QString &iconPath, // Optional for later
                                  QWidget *parent = nullptr);
    ~ServerListItemWidget();

    // Getters for server details if parent needs them
    QString serverName() const { return m_name; }
    QString serverIp() const { return m_ip; }
    int serverPort() const { return m_port; }

signals:
    void joinServerClicked(const QString &name, const QString &ip, int port);

private slots:
    void onInternalJoinServerClicked();

private:
    void setupUi();

    // Data
    QString m_name;
    QString m_description;
    QString m_ip;
    int m_port;
    // QString m_iconPath;

    // UI Elements
    QLabel *serverIconLabel; // Placeholder for an icon
    QLabel *serverNameLabel;
    QLabel *serverDescriptionLabel;
    QPushButton *joinServerBtn;

    // Layouts
    QHBoxLayout *mainLayout;
    QVBoxLayout *textLayout;
};
