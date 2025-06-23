#pragma once

#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>
#include "HostingListItemWidget.h" // Include new item widget

class HostingPageWidget : public QWidget {
    Q_OBJECT

public:
    explicit HostingPageWidget(QWidget *parent = nullptr);
    ~HostingPageWidget();

private slots:
    void handleViewMoreInfo(const QString &name, const QString &infoUrl);
    void handleViewServices(const QString &name, const QString &servicesUrl);

private:
    void setupUi();
    void populateHostingList(); // To fill the list with items
    void loadHostingDataFromFile(); // New method to load data

    // Data structure for hosting info
    struct HostingDisplayData {
        QString name;
        QString description; // Short description for list item
        QString logoPath;
        QString infoUrl;       // For "Visitar Sitio Web" button in dialog / external link
        QString servicesUrl;   // For "Ver Servicios" button
        QString detailedDescription; // For the content of "Más Información" dialog
    };

    // UI Elements
    QLabel *titleLabel;
    QListWidget *hostingListWidget;

    // Layout
    QVBoxLayout *mainLayout;

    // Data storage
    QList<HostingDisplayData> m_allHostingData;
};
