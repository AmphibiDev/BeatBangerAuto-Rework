#include "memoryscanner.h"
#include "autoplaysession.h"

#include <QCoreApplication>
#include <QDebug>
#include <QTimer>
#include <utility>

MemoryScanner::MemoryScanner(QObject* parent)
    : QObject(parent)
{
}

MemoryScanner::~MemoryScanner()
{
    stop();
}

bool MemoryScanner::autoplayEnabled() const
{
    return m_autoplayEnabled;
}

QString MemoryScanner::statusText() const
{
    return m_status;
}

QString MemoryScanner::gameVersion() const
{
    return m_gameVersion;
}

void MemoryScanner::setAutoplayEnabled(bool enabled)
{
    if (m_autoplayEnabled != enabled) {
        m_autoplayEnabled = enabled;
        emit autoplayEnabledChanged(enabled);
    }
}

void MemoryScanner::updateStatus(const QString& status)
{
    if (m_status != status) {
        m_status = status;
        emit statusTextChanged(status);
    }
}

void MemoryScanner::updateGameVersion(const QString& version)
{
    if (m_gameVersion != version) {
        m_gameVersion = version;
        emit gameVersionChanged(version);
    }
}

void MemoryScanner::toggle()
{
    const bool enabled = !m_autoplayEnabled;
    stop();
    setAutoplayEnabled(enabled);

    if (!enabled) {
        updateStatus("Made by Amphibi");
    }

    startScan(enabled);
}

void MemoryScanner::startScan(bool enabled)
{
    quint64 session = m_generation;
    m_worker.reset(QThread::create([this, session, enabled] { monitor(session, enabled); }));
    m_worker->start();
}

void MemoryScanner::stop()
{
    ++m_generation;

    if (m_worker) {
        m_worker->requestInterruption();
        m_worker->wait();
        m_worker.reset();
    }
}

void MemoryScanner::monitor(quint64 session, bool enabled)
{
    using Result = AutoplaySession::State;
    auto cancel = [] { return QThread::currentThread()->isInterruptionRequested(); };

    QString lastMessage;
    QString lastVersion;
    auto publish = [&](bool active, QString message, QString version) {
        if (lastMessage == message && lastVersion == version) {
            return;
        }
        lastMessage = message;
        lastVersion = version;

        QTimer::singleShot(0, this, [this, session, enabled, active, message, version] {
            if (session != m_generation) {
                return;
            }

            updateGameVersion(version.isEmpty() ? "Not Detected" : version);
            setAutoplayEnabled(enabled);
            if (!enabled) {
                updateStatus("Made by Amphibi");
            } else {
                updateStatus(active ? "Autoplay is active" : "Waiting for a game");
            }

            if (QCoreApplication::arguments().contains("--diagnostics")) {
                qInfo().noquote() << message << m_gameVersion << m_status;
            }
        });
    };

    auto delay = [&](int ms) {
        for (int i = 0; i < ms && !cancel(); i += 20) {
            QThread::msleep(20);
        }
    };

    while (!cancel()) {
        auto process = ProcessManager::findGame();
        if (!process) {
            publish(false, "Waiting for a game", {});
            if (!enabled) {
                return;
            }
            delay(500);
            continue;
        }

        int field = -1;
        const auto profile = GameDetector::detect(process->imagePath(), field);
        AutoplaySession game(*process, profile, field);
        const QString name = game.version();
        if (enabled && game.supported()) {
            const QString error = process->openMemory();
            if (!error.isEmpty()) {
                if (!process->isRunning()) {
                    continue;
                }
                enabled = false;
                QTimer::singleShot(0, this, [this, session, error] {
                    if (session == m_generation) {
                        emit accessDenied(error);
                    }
                });
            }
        }

        if (!enabled) {
            publish(false, "Autoplay off", name);
            while (!cancel() && process->isRunning()) {
                delay(200);
            }
            continue;
        }

        int fastRetries = 6;
        while (!cancel()) {
            const auto state = game.poll(cancel);
            if (state == Result::Closed) {
                break;
            }
            switch (state) {
                case Result::Active:
                    publish(true, "Autoplay is active", name);
                    break;
                case Result::Waiting:
                    publish(false, "Waiting for level", name);
                    break;
                case Result::Ambiguous:
                    publish(false, "Waiting for scene", name);
                    break;
                case Result::Unsupported:
                    publish(false, "Unknown build", name);
                    break;
                case Result::Error:
                    publish(false, "Memory unavailable", name);
                    break;
                default:
                    break;
            }
            if (state == Result::Active) {
                fastRetries = 12;
                delay(40);
            } else if (state == Result::Waiting) {
                delay(fastRetries > 0 ? 80 : 400);
                if (fastRetries > 0) {
                    --fastRetries;
                }
            } else {
                delay(1000);
            }
        }

        enabled = false;
        lastMessage.clear();
        if (!game.restore() && process->isRunning()) {
            publish(false, "Restore failed", name);
            return;
        }
    }
}
