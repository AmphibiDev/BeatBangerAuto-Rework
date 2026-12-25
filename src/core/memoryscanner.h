#ifndef MEMORYSCANNER_H
#define MEMORYSCANNER_H

#include <QObject>
#include <QString>
#include <QThread>
#include <memory>

class MemoryScanner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool autoplayEnabled READ autoplayEnabled NOTIFY autoplayEnabledChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString gameVersion READ gameVersion NOTIFY gameVersionChanged)

public:
    explicit MemoryScanner(QObject* parent = nullptr);
    ~MemoryScanner() override;

    Q_INVOKABLE void toggle();

    bool autoplayEnabled() const;
    QString statusText() const;
    QString gameVersion() const;

signals:
    void accessDenied(const QString& reason);
    void autoplayEnabledChanged(bool enabled);
    void statusTextChanged(const QString& text);
    void gameVersionChanged(const QString& version);

private:
    void setAutoplayEnabled(bool enabled);
    void updateStatus(const QString& status);
    void updateGameVersion(const QString& version);
    void startScan(bool enabled);
    void stop();
    void monitor(quint64 session, bool enabled);

    bool m_autoplayEnabled = false;
    QString m_status = "Made by Amphibi";
    QString m_gameVersion = "Not Detected";
    quint64 m_generation = 0;
    std::unique_ptr<QThread> m_worker;
};

#endif
