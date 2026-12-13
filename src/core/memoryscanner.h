#ifndef MEMORYSCANNER_H
#define MEMORYSCANNER_H

#include <QObject>
#include <QString>
#include <QThread>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>

#include <vector>
#include <array>
#include <memory>
#include <algorithm>

#include <windows.h>

#include "patternmatcher.h"
#include "../utils/configmanager.h"
#include "../utils/constants.h"
#include "../platform/windows/processmanager.h"

class MemoryScanner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool scanning READ isScanning NOTIFY scanningChanged)
    Q_PROPERTY(bool inAutoplay READ inAutoplay NOTIFY inAutoplayChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString gameVersion READ gameVersion NOTIFY gameVersionChanged)
    Q_PROPERTY(QString connectionStatus READ connectionStatus NOTIFY connectionStatusChanged)

public:
    explicit MemoryScanner(QObject *parent = nullptr);
    ~MemoryScanner();

    Q_INVOKABLE void toggle();
    Q_INVOKABLE void onUpdateDone();

    bool isScanning() const;
    bool inAutoplay() const;
    QString statusText() const;
    QString gameVersion() const;
    QString connectionStatus() const;
    void updateConnectionStatus(const QString& status);

signals:
    void scanningChanged(bool scanning);
    void inAutoplayChanged(bool active);
    void statusTextChanged(const QString& text);
    void connectionStatusChanged(const QString& text);
    void gameVersionChanged(const QString& version);
    void updateCheckStarted();

private:
    enum class State { Idle, Scanning, Autoplay };

    void setState(State newState);
    void updateStatus(const QString& status);
    void updateGameVersion(const QString& version);
    void startScan(bool enabled);
    void stop();
    void monitor(quint64 session, bool enabled);

    State m_state;
    QString m_status;
    QString m_gameVersion;
    QString m_connectionStatus;
    quint64 m_generation;
    std::unique_ptr<QThread> m_worker;
};

#endif
