#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel> // For titles or section labels

class ModsPageWidget : public QWidget {
    Q_OBJECT

public:
    explicit ModsPageWidget(QWidget *parent = nullptr);
    ~ModsPageWidget();

private slots:
    // Placeholder for future filter/search slots
    void onSearchTextChanged(const QString &text);
    void onModLoaderFilterChanged(const QString &filter);
    void onMcVersionFilterChanged(const QString &filter);

private:
    void setupUi();

    // Data structure for mod info
    struct ModDisplayData {
        QString name;
        QString description;
        QString url;
        QString modloaderType;
        QString minecraftVersion;
        QString iconPath; // For future use
    };

    // Private methods
    void loadModsFromFile();
    void populateModsList();

    // UI Elements
    QLabel *titleLabel;
    QLineEdit *searchBar;
    QComboBox *modLoaderFilterCombo;
    QComboBox *minecraftVersionFilterCombo;
    QListWidget *modsListWidget; // Will hold custom widgets for each mod later

    // Layouts
    QVBoxLayout *mainLayout;
    QHBoxLayout *filtersLayout;

    // Data storage
    QList<ModDisplayData> m_allModsData;
};
