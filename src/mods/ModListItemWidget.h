#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QString>
#include <QDesktopServices> // For opening URLs
#include <QUrl>

class ModListItemWidget : public QWidget {
    Q_OBJECT

public:
    explicit ModListItemWidget(const QString &modName,
                               const QString &modDescription,
                               const QString &viewMoreUrl,
                               QWidget *parent = nullptr);
    ~ModListItemWidget();

private slots:
    void onViewMoreClicked();
    void onInstallClicked();
    void onUninstallClicked();

private:
    void setupUi();

    // Data
    QString m_modName;
    QString m_modDescription;
    QString m_viewMoreUrl;

    // UI Elements
    QLabel *modIconLabel; // Placeholder for an icon
    QLabel *modNameLabel;
    QLabel *modDescriptionLabel;
    QPushButton *viewMoreBtn;
    QPushButton *installBtn; // Placeholder for install button (step 3)
    QPushButton *uninstallBtn; // Placeholder for uninstall button (step 3)


    // Layouts
    QHBoxLayout *mainLayout;
    QVBoxLayout *textLayout; // For name and description
    QVBoxLayout *buttonsLayout; // For view more, install, uninstall buttons
};
