#include "updatemanager.h"

#include <QVersionNumber>

UpdateManager::UpdateManager(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_currentReply(nullptr)
    , m_githubConfigUrl(Constants::GITHUB_CONFIG_URL)
    , m_updateDialogShown(false)
{
}

void UpdateManager::checkForUpdates()
{
    abortNetworkRequest();

    QUrl configUrl(m_githubConfigUrl);
    QNetworkRequest request(configUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader, "BeatBangerAuto");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    request.setTransferTimeout(10000);
    m_currentReply = m_networkManager->get(request);
    connect(m_currentReply, &QNetworkReply::finished, this, &UpdateManager::onConfigDownloadFinished);
}

void UpdateManager::onConfigDownloadFinished()
{
    if (!m_currentReply) return;

    QNetworkReply* reply = m_currentReply;
    m_currentReply = nullptr;
    reply->deleteLater();

    if (reply->error() == QNetworkReply::NoError && !m_updateDialogShown) {
        QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
        QString version = document.object().value("app_version").toString();
        QVersionNumber remoteVersion = QVersionNumber::fromString(version).normalized();
        QVersionNumber currentVersion = QVersionNumber::fromString(Constants::APP_VERSION).normalized();

        if (remoteVersion > currentVersion) {
            m_updateDialogShown = true;
            showUpdateDialog();
        }
    }

    emit updateCheckFinished();
}

void UpdateManager::abortNetworkRequest()
{
    if (m_currentReply) {
        m_currentReply->disconnect(this);
        m_currentReply->abort();
        m_currentReply->deleteLater();
        m_currentReply = nullptr;
    }
}

void UpdateManager::showUpdateDialog()
{
    QMessageBox msgBox(
        QMessageBox::Warning,
        "New app version is available!",
        "This program requires an update to function properly<br>"
        "Would you like to visit GitHub releases tab to download update?",
        QMessageBox::Yes | QMessageBox::No
    );

    msgBox.setWindowFlags(msgBox.windowFlags() & ~Qt::WindowContextHelpButtonHint);
    msgBox.setTextFormat(Qt::RichText);
    msgBox.setDefaultButton(QMessageBox::Yes);

    if (msgBox.exec() == QMessageBox::Yes) {
        QDesktopServices::openUrl(QUrl(Constants::GITHUB_RELEASES_URL));
    }
}
