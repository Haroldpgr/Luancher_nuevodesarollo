#include "VersionFetcher.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>

VersionFetcher::VersionFetcher(QObject *parent) : QObject(parent)
{
    manager = new QNetworkAccessManager(this);
    currentDownloadSavePath = "";           // Inicializar ruta de descarga
    currentVanillaVersionIdForDetails = ""; // Inicializar ID de versión
}

void VersionFetcher::fetchVanillaVersions()
{
    QNetworkRequest request(QUrl("https://launchermeta.mojang.com/mc/game/version_manifest.json"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
            { onVanillaVersionSpecificJsonReply(reply); });
}

void VersionFetcher::onVanillaVersionsReply(QNetworkReply *reply)
{
    if (reply->error() == QNetworkReply::NoError)
    {
        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);

        if (doc.isNull() || !doc.isObject())
        {
            qDebug() << "Error: Failed to parse JSON from version manifest.";
            emit fetchError("Failed to parse version manifest JSON.");
            reply->deleteLater();
            return;
        }

        QJsonObject rootObject = doc.object();
        if (!rootObject.contains("versions") || !rootObject.value("versions").isArray())
        {
            qDebug() << "Error: JSON manifest does not contain a 'versions' array.";
            emit fetchError("Invalid version manifest format: missing 'versions' array.");
            reply->deleteLater();
            return;
        }

        QJsonArray versionsArray = rootObject.value("versions").toArray();
        QStringList versions;
        QStringList versionTypes;
        fullMojangVersionData.clear();

        for (const QJsonValue &value : versionsArray)
        {
            QJsonObject versionObject = value.toObject();
            if (versionObject.contains("id") && versionObject.contains("type") && versionObject.contains("url"))
            {
                QString id = versionObject.value("id").toString();
                QString type = versionObject.value("type").toString();
                fullMojangVersionData.insert(id, versionObject);

                if (id.startsWith("1.8") || id.startsWith("1.9") ||
                    id.startsWith("1.1") || id.startsWith("1.2") ||
                    (id.count('.') > 0 && id.split('.').first().toInt() >= 2))
                {
                    if (id.startsWith("1.1") && !id.startsWith("1.10") && !id.startsWith("1.11") &&
                        !id.startsWith("1.12") && !id.startsWith("1.13") && !id.startsWith("1.14") &&
                        !id.startsWith("1.15") && !id.startsWith("1.16") && !id.startsWith("1.17") &&
                        !id.startsWith("1.18") && !id.startsWith("1.19"))
                    {
                        bool isNewEnough = false;
                        QStringList parts = id.split('.');
                        if (parts.length() >= 2)
                        {
                            if (parts[0].toInt() > 1)
                                isNewEnough = true;
                            else if (parts[0].toInt() == 1 && parts[1].toInt() >= 8)
                                isNewEnough = true;
                        }
                        if (!isNewEnough)
                            continue;
                    }
                    versions.append(id);
                    versionTypes.append(type);
                }
                else
                {
                    bool isSnapshot = false;
                    if (type == "snapshot" && id.contains("w"))
                    {
                        QString majorVersionPrefix = id.split('w').first();
                        if (majorVersionPrefix.toInt() >= 20)
                        {
                            isSnapshot = true;
                        }
                    }
                    if (isSnapshot)
                    {
                        versions.append(id);
                        versionTypes.append(type);
                    }
                }
            }
        }
        emit vanillaVersionsFetched(versions, versionTypes);
    }
    else
    {
        qDebug() << "Error fetching vanilla versions:" << reply->errorString();
        emit fetchError(reply->errorString());
    }
    reply->deleteLater();
}

void VersionFetcher::fetchForgeVersions()
{
    if (!forgePromotionsData.isEmpty())
    {
        parseAndEmitForgeVersions();
        return;
    }

    QNetworkRequest request(QUrl("https://files.minecraftforge.net/net/minecraftforge/forge/promotions_slim.json"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
            { onForgePromotionsReply(reply); });
}

void VersionFetcher::onForgePromotionsReply(QNetworkReply *reply)
{
    if (reply->error() == QNetworkReply::NoError)
    {
        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);

        if (doc.isNull() || !doc.isObject() || !doc.object().contains("promos") || !doc.object().value("promos").isObject())
        {
            qDebug() << "Error: Failed to parse JSON from Forge promotions or format is invalid.";
            emit fetchError("Failed to parse Forge promotions JSON or invalid format.");
            reply->deleteLater();
            return;
        }
        forgePromotionsData = doc.object().value("promos").toObject();
        parseAndEmitForgeVersions();
    }
    else
    {
        qDebug() << "Error fetching Forge versions:" << reply->errorString();
        emit fetchError("Error fetching Forge versions: " + reply->errorString());
    }
    reply->deleteLater();
}

void VersionFetcher::parseAndEmitForgeVersions()
{
    QMap<QString, QStringList> forgeVersionMap;
    if (forgePromotionsData.isEmpty())
    {
        emit forgeVersionsFetched(forgeVersionMap);
        return;
    }

    QStringList keys = forgePromotionsData.keys();
    for (const QString &key : keys)
    {
        QString mcVersionPart = key.split('-').first();

        bool isNewEnough = false;
        QStringList mcParts = mcVersionPart.split('.');
        if (mcParts.length() >= 2)
        {
            if (mcParts[0].toInt() > 1)
                isNewEnough = true;
            else if (mcParts[0].toInt() == 1 && mcParts[1].toInt() >= 8)
                isNewEnough = true;
        }
        if (!isNewEnough)
            continue;

        QString forgeFullVersion = forgePromotionsData.value(key).toString();
        QString recommendationType;

        if (key.endsWith("-latest"))
            recommendationType = "Latest";
        else if (key.endsWith("-recommended"))
            recommendationType = "Recommended";
        else if (key.contains("-latest-"))
            recommendationType = "Latest";
        else if (key.contains("-recommended-"))
            recommendationType = "Recommended";

        QString displayVersion = forgeFullVersion;
        if (!recommendationType.isEmpty())
        {
            displayVersion += QString(" (%1)").arg(recommendationType);
        }

        if (!forgeVersionMap[mcVersionPart].contains(displayVersion))
        {
            forgeVersionMap[mcVersionPart].append(displayVersion);
        }
    }

    for (QStringList &list : forgeVersionMap)
    {
        std::sort(list.begin(), list.end(), [](const QString &a, const QString &b)
                  { return a.compare(b, Qt::CaseInsensitive) < 0; });
    }

    emit forgeVersionsFetched(forgeVersionMap);
}

void VersionFetcher::fetchFabricVersions()
{
    if (!fabricGameData.isEmpty() && !fabricLoaderData.isEmpty() && !fabricInstallerData.isEmpty())
    {
        parseAndEmitFabricGameVersions();
        parseAndEmitFabricLoaderVersions();
        findAndEmitLatestStableFabricInstallerUrl();
        return;
    }

    QNetworkRequest request(QUrl("https://meta.fabricmc.net/v2/versions"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
            { onFabricVersionsReply(reply); });
}

void VersionFetcher::onFabricVersionsReply(QNetworkReply *reply)
{
    if (reply->error() == QNetworkReply::NoError)
    {
        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);

        if (doc.isNull() || !doc.isObject())
        {
            qDebug() << "Error: Failed to parse JSON from Fabric meta or format is invalid.";
            emit fetchError("Failed to parse Fabric meta JSON or invalid format.");
            reply->deleteLater();
            return;
        }
        QJsonObject rootObj = doc.object();
        fabricGameData = rootObj.value("game").toArray();
        fabricLoaderData = rootObj.value("loader").toArray();
        fabricInstallerData = rootObj.value("installer").toArray();

        parseAndEmitFabricGameVersions();
        parseAndEmitFabricLoaderVersions();
        findAndEmitLatestStableFabricInstallerUrl();
    }
    else
    {
        qDebug() << "Error fetching Fabric versions:" << reply->errorString();
        emit fetchError("Error fetching Fabric versions: " + reply->errorString());
    }
    reply->deleteLater();
}

void VersionFetcher::parseAndEmitFabricGameVersions()
{
    QStringList mcVersionsList;
    for (const QJsonValue &value : fabricGameData)
    {
        QJsonObject obj = value.toObject();
        if (obj.contains("version") && obj.contains("stable"))
        {
            QString version = obj.value("version").toString();

            bool isNewEnough = false;
            QStringList mcParts = version.split('.');
            if (mcParts.length() >= 2)
            {
                if (mcParts[0].toInt() > 1)
                    isNewEnough = true;
                else if (mcParts[0].toInt() == 1 && mcParts[1].toInt() >= 8)
                    isNewEnough = true;
            }
            if (isNewEnough)
            {
                mcVersionsList.append(version);
            }
        }
    }

    std::sort(mcVersionsList.begin(), mcVersionsList.end(), [](const QString &a, const QString &b)
              {
        QStringList partsA = a.split('.');
        QStringList partsB = b.split('.');
        for (int i = 0; i < qMin(partsA.size(), partsB.size()); ++i)
        {
            int numA = partsA[i].toInt();
            int numB = partsB[i].toInt();
            if (numA != numB)
                return numA > numB;
        }
        return partsA.size() > partsB.size(); });

    emit fabricGameVersionsFetched(mcVersionsList);
}

void VersionFetcher::parseAndEmitFabricLoaderVersions()
{
    QStringList loaderVersionList;
    for (const QJsonValue &value : fabricLoaderData)
    {
        QJsonObject obj = value.toObject();
        if (obj.contains("separator") && obj.contains("build") && obj.contains("maven") && obj.contains("version") && obj.contains("stable"))
        {
            if (obj.value("stable").toBool())
            {
                loaderVersionList.append(obj.value("version").toString());
            }
        }
    }

    std::sort(loaderVersionList.begin(), loaderVersionList.end(), std::greater<QString>());
    emit fabricLoaderVersionsFetched(loaderVersionList);
}

void VersionFetcher::findAndEmitLatestStableFabricInstallerUrl()
{
    QString latestStableUrl;
    for (const QJsonValue &value : fabricInstallerData)
    {
        QJsonObject obj = value.toObject();
        if (obj.contains("url") && obj.contains("stable"))
        {
            if (obj.value("stable").toBool())
            {
                latestStableUrl = obj.value("url").toString();
                break;
            }
        }
    }
    if (!latestStableUrl.isEmpty())
    {
        emit fabricInstallerUrlFetched(latestStableUrl);
    }
    else
    {
        qDebug() << "No stable Fabric installer found.";
        emit fabricInstallerUrlFetched("");
    }
}

void VersionFetcher::fetchQuiltVersions()
{
    if (!quiltGameData.isEmpty() && !quiltLoaderData.isEmpty())
    {
        parseAndEmitQuiltGameVersions();
        parseAndEmitQuiltLoaderVersions();
        findAndEmitLatestStableQuiltInstallerUrl();
        return;
    }

    QNetworkRequest request(QUrl("https://meta.quiltmc.org/v3/versions"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
            { onQuiltVersionsReply(reply); });
}

void VersionFetcher::onQuiltVersionsReply(QNetworkReply *reply)
{
    if (reply->error() == QNetworkReply::NoError)
    {
        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);

        if (doc.isNull() || !doc.isObject())
        {
            qDebug() << "Error: Failed to parse JSON from Quilt meta or format is invalid.";
            emit fetchError("Failed to parse Quilt meta JSON or invalid format.");
            reply->deleteLater();
            return;
        }
        QJsonObject rootObj = doc.object();
        quiltGameData = rootObj.value("game").toArray();
        quiltLoaderData = rootObj.value("loader").toArray();

        parseAndEmitQuiltGameVersions();
        parseAndEmitQuiltLoaderVersions();
        findAndEmitLatestStableQuiltInstallerUrl();
    }
    else
    {
        qDebug() << "Error fetching Quilt versions:" << reply->errorString();
        emit fetchError("Error fetching Quilt versions: " + reply->errorString());
    }
    reply->deleteLater();
}

void VersionFetcher::parseAndEmitQuiltGameVersions()
{
    QStringList mcVersionsList;
    for (const QJsonValue &value : quiltGameData)
    {
        QJsonObject obj = value.toObject();
        if (obj.contains("version") && obj.contains("stable"))
        {
            QString version = obj.value("version").toString();

            bool isNewEnough = false;
            QStringList mcParts = version.split('.');
            if (mcParts.length() >= 2)
            {
                if (mcParts[0].toInt() > 1)
                    isNewEnough = true;
                else if (mcParts[0].toInt() == 1 && mcParts[1].toInt() >= 8)
                    isNewEnough = true;
            }
            if (isNewEnough)
            {
                mcVersionsList.append(version);
            }
        }
    }

    std::sort(mcVersionsList.begin(), mcVersionsList.end(), [](const QString &a, const QString &b)
              {
        QStringList partsA = a.split('.');
        QStringList partsB = b.split('.');
        for (int i = 0; i < qMin(partsA.size(), partsB.size()); ++i) {
            int numA = partsA[i].toInt();
            int numB = partsB[i].toInt();
            if (numA != numB) return numA > numB;
        }
        return partsA.size() > partsB.size(); });

    emit quiltGameVersionsFetched(mcVersionsList);
}

void VersionFetcher::parseAndEmitQuiltLoaderVersions()
{
    QStringList loaderVersionList;
    for (const QJsonValue &value : quiltLoaderData)
    {
        QJsonObject obj = value.toObject();
        if (obj.contains("version"))
        {
            loaderVersionList.append(obj.value("version").toString());
        }
    }

    std::sort(loaderVersionList.begin(), loaderVersionList.end(), std::greater<QString>());
    emit quiltLoaderVersionsFetched(loaderVersionList);
}

void VersionFetcher::findAndEmitLatestStableQuiltInstallerUrl()
{
    emit quiltInstallerUrlFetched(QString("https://quiltmc.org/api/v1/download-latest-installer/java-universal"));
}

void VersionFetcher::fetchForgeInstallerUrl(const QString &mcVersion, const QString &forgeFullVersionString)
{
    QString forgeVersion = forgeFullVersionString.split(' ').first();
    QString urlString = QString("https://maven.minecraftforge.net/net/minecraftforge/forge/%1-%2/forge-%1-%2-installer.jar")
                            .arg(mcVersion, forgeVersion);
    emit forgeInstallerUrlFetched(QUrl(urlString), mcVersion, forgeVersion);
}

void VersionFetcher::fetchNeoForgeInstallerUrl(const QString &mcVersion, const QString &neoForgeFullVersionString)
{
    QString urlString = QString("https://maven.neoforged.net/releases/net/neoforged/neoforge/%1/neoforge-%1-installer.jar")
                            .arg(neoForgeFullVersionString);
    emit neoForgeInstallerUrlFetched(QUrl(urlString), mcVersion, neoForgeFullVersionString);
}

void VersionFetcher::fetchVanillaClientJarUrl(const QString &versionId)
{
    currentVanillaVersionIdForDetails = versionId;
    if (!fullMojangVersionData.contains(versionId))
    {
        emit fetchError("Version details not found in manifest for " + versionId);
        return;
    }

    // CORRECCIÓN: Acceso directo al objeto JSON
    QJsonObject versionObject = fullMojangVersionData.value(versionId);
    QString specificVersionUrl = versionObject.value("url").toString();

    if (specificVersionUrl.isEmpty())
    {
        emit fetchError("URL for version " + versionId + " is empty in manifest.");
        return;
    }

    QNetworkRequest request;
    request.setUrl(QUrl(specificVersionUrl));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onVanillaVersionSpecificJsonReply(reply);
    });
}

void VersionFetcher::onVanillaVersionSpecificJsonReply(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError)
    {
        emit fetchError("Failed to fetch specific version JSON for " + currentVanillaVersionIdForDetails + ": " + reply->errorString());
        reply->deleteLater();
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (doc.isNull() || !doc.isObject())
    {
        emit fetchError("Invalid JSON for specific version " + currentVanillaVersionIdForDetails);
        reply->deleteLater();
        return;
    }

    QJsonObject versionDetails = doc.object();
    QUrl clientJarUrl;
    if (versionDetails.contains("downloads"))
    {
        QJsonValue downloadsValue = versionDetails.value("downloads");
        if (downloadsValue.isObject())
        {
            QJsonObject downloadsObj = downloadsValue.toObject();
            if (downloadsObj.contains("client"))
            {
                QJsonValue clientValue = downloadsObj.value("client");
                if (clientValue.isObject())
                {
                    QJsonObject clientObj = clientValue.toObject();
                    if (clientObj.contains("url"))
                    {
                        clientJarUrl = QUrl(clientObj.value("url").toString());
                    }
                }
            }
        }
    }

    QUrl assetIndexUrl;
    if (versionDetails.contains("assetIndex"))
    {
        QJsonValue assetIndexValue = versionDetails.value("assetIndex");
        if (assetIndexValue.isObject())
        {
            QJsonObject assetIndexObj = assetIndexValue.toObject();
            if (assetIndexObj.contains("url"))
            {
                assetIndexUrl = QUrl(assetIndexObj.value("url").toString());
            }
        }
    }

    QString mainClass = versionDetails.value("mainClass").toString();
    QString minecraftArguments;

    if (versionDetails.contains("minecraftArguments"))
    {
        minecraftArguments = versionDetails.value("minecraftArguments").toString();
    }
    else if (versionDetails.contains("arguments") && versionDetails["arguments"].isObject())
    {
        QJsonValue gameArgsValue = versionDetails["arguments"].toObject().value("game");
        if (gameArgsValue.isArray())
        {
            QStringList argsList;
            for (const QJsonValue &val : gameArgsValue.toArray())
            {
                if (val.isString())
                {
                    argsList.append(val.toString());
                }
            }
            minecraftArguments = argsList.join(" ");
        }
    }

    if (clientJarUrl.isValid() && assetIndexUrl.isValid() && !mainClass.isEmpty())
    {
        emit vanillaClientJarUrlFetched(currentVanillaVersionIdForDetails, clientJarUrl, assetIndexUrl, mainClass, minecraftArguments);
    }
    else
    {
        emit fetchError("Could not parse all required details from version JSON for " + currentVanillaVersionIdForDetails);
    }

    reply->deleteLater();
}

void VersionFetcher::downloadFile(const QUrl &url, const QString &savePath)
{
    if (url.isEmpty() || !url.isValid())
    {
        emit fileDownloadFinished(savePath, false, "Invalid URL provided for download.");
        return;
    }
    currentDownloadSavePath = savePath;
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *downloadReply = manager->get(request);
    connect(downloadReply, &QNetworkReply::downloadProgress, this, &VersionFetcher::onFileDownloadProgress);
    connect(downloadReply, &QNetworkReply::finished, this, [this, downloadReply]()
            { onFileDownloaded(downloadReply); });
}

void VersionFetcher::onFileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    emit fileDownloadProgress(bytesReceived, bytesTotal);
}

void VersionFetcher::onFileDownloaded(QNetworkReply *reply)
{
    QString savePath = currentDownloadSavePath;
    bool success = false;
    QString errorMsg;

    if (reply->error() == QNetworkReply::NoError)
    {
        QFile file(savePath);
        if (file.open(QIODevice::WriteOnly))
        {
            file.write(reply->readAll());
            file.close();
            success = true;
        }
        else
        {
            errorMsg = "Could not save downloaded file: " + file.errorString();
        }
    }
    else
    {
        errorMsg = "Download failed: " + reply->errorString();
    }

    emit fileDownloadFinished(savePath, success, errorMsg);
    reply->deleteLater();
}

QString VersionFetcher::extractMcVersionFromNeoForge(const QString &neoForgeVersion)
{
    if (neoForgeVersion.startsWith("0."))
    {
        QStringList parts = neoForgeVersion.split('.');
        if (parts.size() > 1)
        {
            return parts[1];
        }
    }
    else
    {
        QStringList parts = neoForgeVersion.split('.');
        if (parts.size() >= 2)
        {
            if (parts[0] == "20" && parts[1].startsWith("4"))
                return "1.20.4";
            if (parts[0] == "20" && parts[1].startsWith("5"))
                return "1.20.5";
            if (parts[0] == "20" && parts[1].startsWith("6"))
                return "1.20.6";
            if (parts[0] == "21" && parts[1].startsWith("0"))
                return "1.21";
            return QString("1.%1.%2").arg(parts[0], parts[1]);
        }
    }
    return QString();
}

void VersionFetcher::fetchNeoForgeVersions()
{
    if (!neoForgeVersionCache.isEmpty())
    {
        emit neoForgeVersionsFetched(neoForgeVersionCache);
        return;
    }

    QNetworkRequest request(QUrl("https://maven.neoforged.net/releases/net/neoforged/neoforge/"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
            { onNeoForgeListingReply(reply); });
}

void VersionFetcher::onNeoForgeListingReply(QNetworkReply *reply)
{
    if (reply->error() == QNetworkReply::NoError)
    {
        QString htmlContent = QString::fromUtf8(reply->readAll());
        neoForgeVersionCache.clear();

        QRegularExpression regex("<a href=\"([\\d\\w\\.-]+)/\">\\1/</a>");
        QRegularExpressionMatchIterator i = regex.globalMatch(htmlContent);

        bool versionsFound = false;
        while (i.hasNext())
        {
            versionsFound = true;
            QRegularExpressionMatch match = i.next();
            QString fullNeoForgeVersion = match.captured(1);

            QString mcVersion;
            if (fullNeoForgeVersion.startsWith("20.4."))
                mcVersion = "1.20.4";
            else if (fullNeoForgeVersion.startsWith("20.2."))
                mcVersion = "1.20.2";
            else if (fullNeoForgeVersion.startsWith("20.5."))
                mcVersion = "1.20.5";
            else if (fullNeoForgeVersion.startsWith("20.6."))
                mcVersion = "1.20.6";
            else if (fullNeoForgeVersion.startsWith("21.0."))
                mcVersion = "1.21";

            if (!mcVersion.isEmpty())
            {
                neoForgeVersionCache[mcVersion].append(fullNeoForgeVersion);
            }
        }

        if (!versionsFound && neoForgeVersionCache.isEmpty())
        {
            qDebug() << "No NeoForge versions found or regex failed.";
            emit fetchError("Error parsing NeoForge versions or no versions found.");
        }
        else
        {
            for (QStringList &list : neoForgeVersionCache)
            {
                std::sort(list.begin(), list.end(), [](const QString &a, const QString &b)
                          { return a.compare(b, Qt::CaseInsensitive) < 0; });
            }
            emit neoForgeVersionsFetched(neoForgeVersionCache);
        }
    }
    else
    {
        qDebug() << "Error fetching NeoForge listing:" << reply->errorString();
        emit fetchError("Error fetching NeoForge versions: " + reply->errorString());
    }
    reply->deleteLater();
}