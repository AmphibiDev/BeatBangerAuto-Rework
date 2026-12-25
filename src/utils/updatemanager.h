#ifndef UPDATEMANAGER_H
#define UPDATEMANAGER_H

#include <QNetworkAccessManager>

class UpdateManager : public QObject
{
    Q_OBJECT

public:
    explicit UpdateManager(QObject* parent = nullptr);

    void checkForUpdates();

private:
    void showUpdateDialog(const QString& tag);

    QNetworkAccessManager m_networkManager;
};

#endif
