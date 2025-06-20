#pragma once

#include <QFile> 
#include <QObject>
#include <QStringList>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QUrl>
#include <QDebug> // For error reporting
#include <QMap>   // Added for Forge versions

class VersionFetcher : public QObject {
    Q_OBJECT

public:
    
    QString getInstanceName() const { return instanceName; }
    QString getInstancePath() const { return instancePath; }
    QString getInstanceVersion() const { return instanceVersion; }
    explicit VersionFetcher(QObject *parent = nullptr);
    void fetchVanillaVersions();
    void fetchForgeVersions();
    void fetchFabricVersions();
    void fetchQuiltVersions();
    void fetchNeoForgeVersions();
    void fetchVanillaClientJarUrl(const QString &versionId);
    void downloadFile(const QUrl &url, const QString &savePath);
    // New methods for specific installer URLs
    void fetchForgeInstallerUrl(const QString &mcVersion, const QString &forgeFullVersionString);
    void fetchNeoForgeInstallerUrl(const QString &mcVersion, const QString &neoForgeFullVersionString);


signals:
    void vanillaVersionsFetched(const QStringList &versions, const QStringList &versionTypes);
    void vanillaClientJarUrlFetched(const QString &versionId, const QUrl &clientJarUrl, const QUrl &assetIndexUrl, const QString &mainClass, const QString &minecraftArguments);
    void forgeVersionsFetched(const QMap<QString, QStringList> &forgeVersionMap);
    void forgeInstallerUrlFetched(const QUrl &installerUrl, const QString &mcVersion, const QString &forgeVersion); // New signal
    void fabricGameVersionsFetched(const QStringList &mcVersions);
    void fabricLoaderVersionsFetched(const QStringList &loaderVersions);
    void fabricInstallerUrlFetched(const QString &installerUrl);
    void quiltGameVersionsFetched(const QStringList &mcVersions);
    void quiltLoaderVersionsFetched(const QStringList &loaderVersions);
    void quiltInstallerUrlFetched(const QString &installerUrl);
    void neoForgeVersionsFetched(const QMap<QString, QStringList> &neoForgeVersionMap);
    void neoForgeInstallerUrlFetched(const QUrl &installerUrl, const QString &mcVersion, const QString &neoForgeVersion); // New signal
    void fileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void fileDownloadFinished(const QString &savePath, bool success, const QString &errorMessage);
    void fetchError(const QString &errorString);

public slots:
    void onVanillaVersionsReply(QNetworkReply *reply);
    void onVanillaVersionSpecificJsonReply(QNetworkReply *reply); // New slot for specific Vanilla version JSON
    void onFileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal); // New slot for download progress
    void onFileDownloaded(QNetworkReply *reply); // New slot for download completion
    void onForgePromotionsReply(QNetworkReply *reply);
    void onFabricVersionsReply(QNetworkReply *reply);
    void onQuiltVersionsReply(QNetworkReply *reply);
    void onNeoForgeListingReply(QNetworkReply *reply); // New slot for NeoForge

private:

    QString extractMcVersionFromNeoForge(const QString &neoForgeVersion); // Helper for NeoForge
    void parseAndEmitForgeVersions();
    void parseAndEmitFabricGameVersions();
    void parseAndEmitFabricLoaderVersions();
    void findAndEmitLatestStableFabricInstallerUrl();
    void parseAndEmitQuiltGameVersions();                            // Helper for Quilt MC versions
    void parseAndEmitQuiltLoaderVersions();                          // Helper for Quilt loader versions
    void findAndEmitLatestStableQuiltInstallerUrl();                 // Helper for Quilt installer URL

    QNetworkAccessManager *manager;
    QString currentDownloadSavePath;                // To store save path for current download
    QString currentVanillaVersionIdForDetails;      // To know which version the specific JSON is for
    QJsonObject forgePromotionsData;
    QJsonArray fabricGameData;
    QJsonArray fabricLoaderData;
    QJsonArray fabricInstallerData;
    QJsonArray quiltGameData;
    QJsonArray quiltLoaderData;
    QMap<QString, QStringList> neoForgeVersionCache;
    QMap<QString, QJsonObject> fullMojangVersionData; // Cache for full Mojang version objects by ID
    // QMap<QString, QJsonObject> vanillaVersionDetailsCache; // Not strictly needed if we emit directly
    // For Quilt, installer URL might be constructed or taken from a specific loader/game version entry if available.
    QString instanceName;
    QString instancePath;
    QString instanceVersion;
};
