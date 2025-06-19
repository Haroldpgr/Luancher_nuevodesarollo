#include "MicrosoftOAuth.h"
#include <QDesktopServices>
#include <QUrlQuery>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

MicrosoftOAuth::MicrosoftOAuth(QObject *parent) : QObject(parent) {
    manager = new QNetworkAccessManager(this);
    // Cambia estos valores por los de tu app registrada en Azure
    clientId = "TU_CLIENT_ID";
    redirectUri = "http://localhost:5000/callback"; // Debe coincidir con el de Azure
    clientSecret = ""; // Si tu app lo requiere
}

void MicrosoftOAuth::startLogin() {
    // 1. Construye la URL de autorización
    QUrl authUrl("https://login.live.com/oauth20_authorize.srf");
    QUrlQuery query;
    query.addQueryItem("client_id", clientId);
    query.addQueryItem("response_type", "code");
    query.addQueryItem("redirect_uri", redirectUri);
    query.addQueryItem("scope", "XboxLive.signin offline_access");
    authUrl.setQuery(query);

    // 2. Abre el navegador para que el usuario inicie sesión
    QDesktopServices::openUrl(authUrl);

    // 3. Aquí debes iniciar un servidor HTTP local para capturar el "code" en redirectUri
    // Por simplicidad, pide al usuario que copie el "code" manualmente
    QString code;
    qDebug() << "Después de iniciar sesión, pega aquí el 'code' de la URL de redirección:";
    QTextStream s(stdin);
    code = s.readLine();

    // 4. Intercambia el code por el access_token
    QUrl tokenUrl("https://login.live.com/oauth20_token.srf");
    QUrlQuery tokenQuery;
    tokenQuery.addQueryItem("client_id", clientId);
    tokenQuery.addQueryItem("redirect_uri", redirectUri);
    tokenQuery.addQueryItem("grant_type", "authorization_code");
    tokenQuery.addQueryItem("code", code);
    if (!clientSecret.isEmpty())
        tokenQuery.addQueryItem("client_secret", clientSecret);

    QByteArray postData = tokenQuery.toString(QUrl::FullyEncoded).toUtf8();

    QNetworkRequest request(tokenUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    QNetworkReply *reply = manager->post(request, postData);
    connect(reply, &QNetworkReply::finished, this, &MicrosoftOAuth::onTokenReply);
}

void MicrosoftOAuth::onTokenReply() {
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    if (reply->error() == QNetworkReply::NoError) {
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QString accessToken = doc.object().value("access_token").toString();
        if (!accessToken.isEmpty()) {
            emit accessTokenReceived(accessToken);
        } else {
            emit errorOccurred("No se pudo obtener el access_token.");
        }
    } else {
        emit errorOccurred(reply->errorString());
    }
    reply->deleteLater();
}