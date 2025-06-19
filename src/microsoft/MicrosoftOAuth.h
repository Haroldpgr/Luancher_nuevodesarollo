#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QUrl>
#include <QNetworkReply>
#include <QNetworkRequest>

class MicrosoftOAuth : public QObject {
    Q_OBJECT
public:
    explicit MicrosoftOAuth(QObject *parent = nullptr);

    void startLogin();

signals:
    void accessTokenReceived(const QString &accessToken);
    void errorOccurred(const QString &error);

private slots:
    void onTokenReply();

private:
    QNetworkAccessManager *manager;
    QString clientId;
    QString redirectUri;
    QString clientSecret; // Opcional, depende de tu app
    QString codeVerifier; // Para PKCE si lo usas
};