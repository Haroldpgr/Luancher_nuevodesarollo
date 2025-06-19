#include "MicrosoftVerifier.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

MicrosoftVerifier::MicrosoftVerifier(QObject *parent) : QObject(parent) {
    manager = new QNetworkAccessManager(this);
}

void MicrosoftVerifier::verifyOwnership(const QString &accessToken) {
    QNetworkRequest request(QUrl("https://api.minecraftservices.com/entitlements/mcstore"));
    request.setRawHeader("Authorization", QString("Bearer %1").arg(accessToken).toUtf8());
    QNetworkReply *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, [this, reply]() { onEntitlementsReply(reply); });
}

void MicrosoftVerifier::onEntitlementsReply(QNetworkReply *reply) {
    bool owns = false;
    if (reply->error() == QNetworkReply::NoError) {
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonArray items = doc.object().value("items").toArray();
        for (const QJsonValue &item : items) {
            if (item.toObject().value("name").toString() == "game_minecraft") {
                owns = true;
                break;
            }
        }
    }
    emit verificationResult(owns);
    reply->deleteLater();
}