#ifndef UPDATEMANAGER_H
#define UPDATEMANAGER_H

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QMessageBox>
#include <QDesktopServices>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

#include "../utils/constants.h"

class UpdateManager : public QObject
{
    Q_OBJECT

public:
    explicit UpdateManager(QObject *parent = nullptr);

    Q_INVOKABLE void checkForUpdates();

signals:
    void updateCheckFinished();

private slots:
    void onConfigDownloadFinished();

private:
    QNetworkAccessManager* m_networkManager;
    QNetworkReply* m_currentReply;

    QString m_githubConfigUrl;
    bool m_updateDialogShown;

    void abortNetworkRequest();
    void showUpdateDialog();
};

#endif
