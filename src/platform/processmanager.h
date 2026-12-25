#ifndef PROCESSMANAGER_H
#define PROCESSMANAGER_H

#include <QString>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

class ProcessManager
{
public:
    struct Region
    {
        uintptr_t start;
        uintptr_t end;
    };

    static std::unique_ptr<ProcessManager> findGame();
    ~ProcessManager();

    const QString& imagePath() const
    {
        return m_path;
    }

    qint64 processId() const;
    bool isRunning() const;
    QString openMemory();
    std::vector<Region> regions() const;
    bool readMemory(uintptr_t address, void* buffer, size_t size) const;
    bool writeMemory(uintptr_t address, const void* buffer, size_t size) const;

private:
    struct Native;

    ProcessManager();
    std::unique_ptr<Native> m_native;
    QString m_path;
};

#endif
