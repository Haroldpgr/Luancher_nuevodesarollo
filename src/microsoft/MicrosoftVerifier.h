#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

class MicrosoftVerifier : public QObject {
    Q_OBJECT
public:
    explicit MicrosoftVerifier(QObject *parent = nullptr);
    void verifyOwnership(const QString &accessToken);

signals:
    void verificationResult(bool ownsMinecraft);

private slots:
    void onEntitlementsReply(QNetworkReply *reply);

private:
    QNetworkAccessManager *manager;
};