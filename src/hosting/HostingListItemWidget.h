#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QString>

class HostingListItemWidget : public QWidget {
    Q_OBJECT

public:
    explicit HostingListItemWidget(const QString &name,
                                   const QString &description,
                                   const QString &logoPath, // Path to logo image, can be from qrc
                                   const QString &infoUrl,  // URL for "View More Info"
                                   const QString &servicesUrl, // URL for "View Services"
                                   QWidget *parent = nullptr);
    ~HostingListItemWidget();

    // Getters for URLs if needed by parent
    QString infoUrl() const { return m_infoUrl; }
    QString servicesUrl() const { return m_servicesUrl; }

signals:
    void viewMoreInfoClicked(const QString &name, const QString &infoUrl); // Emits name for context
    void viewServicesClicked(const QString &name, const QString &servicesUrl);

private slots:
    void onInternalViewMoreInfoClicked();
    void onInternalViewServicesClicked();

private:
    void setupUi();

    // Data
    QString m_name;
    QString m_description;
    QString m_logoPath;
    QString m_infoUrl;
    QString m_servicesUrl;

    // UI Elements
    QLabel *logoLabel;
    QLabel *nameLabel;
    QLabel *descriptionLabel;
    QPushButton *viewMoreInfoBtn;
    QPushButton *viewServicesBtn;

    // Layouts
    QHBoxLayout *mainLayout;
    QVBoxLayout *textLayout;
    QVBoxLayout *buttonsLayout;
};
