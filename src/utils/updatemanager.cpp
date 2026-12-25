#include "updatemanager.h"
#include "releaseversion.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QJsonDocument>
#include <QMessageBox>
#include <QNetworkReply>
#include <QTimer>
#include <cstdio>

namespace {
    constexpr const char* GITHUB_API_URL =
        "https://api.github.com/repos/AmphibiDev/BeatBangerAuto-Rework/releases/latest";
    constexpr const char* GITHUB_RELEASES_URL = "https://github.com/AmphibiDev/BeatBangerAuto-Rework/releases/tag/";
    constexpr int NETWORK_REQUEST_TIMEOUT = 10000;
}

UpdateManager::UpdateManager(QObject* parent)
    : QObject(parent)
{
}

void UpdateManager::checkForUpdates()
{
    QNetworkRequest request{QUrl(GITHUB_API_URL)};
    request.setHeader(QNetworkRequest::UserAgentHeader, "BeatBangerAuto/" + QCoreApplication::applicationVersion());
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::SameOriginRedirectPolicy);
    request.setTransferTimeout(NETWORK_REQUEST_TIMEOUT);

    auto* reply = m_networkManager.get(request);
    QTimer::singleShot(NETWORK_REQUEST_TIMEOUT, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool success = reply->error() == QNetworkReply::NoError && status == 200;
        const auto release = success ? QJsonDocument::fromJson(reply->readAll()).object() : QJsonObject();
        const QString installed = QCoreApplication::applicationVersion();
        const QString tag = ReleaseVersion::newerTag(release, installed);

        if (QCoreApplication::arguments().contains("--diagnostics")) {
            const auto remote = release.value("tag_name").toString();
            std::fprintf(stderr, "GitHub HTTP %d | installed %s | latest %s | %s\n", status, qPrintable(installed),
                         qPrintable(remote),
                         success ? (tag.isEmpty() ? "no update" : "update available")
                                 : qPrintable(reply->errorString()));
            std::fflush(stderr);
        }
        if (!tag.isEmpty()) {
            showUpdateDialog(tag);
        }
    });
}

void UpdateManager::showUpdateDialog(const QString& tag)
{
    auto* dialog = new QMessageBox(QMessageBox::Information, "Update available",
                                   tr("BeatBangerAuto %1 is available. You have v%2.\n\nOpen the release on GitHub?")
                                       .arg(tag, QCoreApplication::applicationVersion()),
                                   QMessageBox::Yes | QMessageBox::No);

    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setTextFormat(Qt::PlainText);
    dialog->setDefaultButton(QMessageBox::No);
    connect(dialog, &QMessageBox::finished, this, [tag](int result) {
        if (result == QMessageBox::Yes) {
            QDesktopServices::openUrl(QUrl(QString(GITHUB_RELEASES_URL) + tag));
        }
    });
    dialog->show();
}
