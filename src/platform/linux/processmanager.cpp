#include "../processmanager.h"
#include "../../utils/gamedetector.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <cinttypes>
#include <cstdio>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

struct ProcessManager::Native
{
    pid_t pid = 0;
    int directory = -1;
    int memory = -1;

    ~Native()
    {
        if (memory >= 0) {
            close(memory);
        }
        if (directory >= 0) {
            close(directory);
        }
    }

    QString executable() const
    {
        char path[4096];
        const auto length = readlinkat(directory, "exe", path, sizeof(path));
        if (length <= 0 || size_t(length) == sizeof(path)) {
            return {};
        }
        return QFile::decodeName(QByteArray(path, length));
    }
};

ProcessManager::ProcessManager()
    : m_native(std::make_unique<Native>())
{
}

ProcessManager::~ProcessManager() = default;

std::unique_ptr<ProcessManager> ProcessManager::findGame()
{
    const QDir proc("/proc");
    const auto entries = proc.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Unsorted);
    for (const QString& entry : entries) {
        const int pid = entry.toInt();
        if (pid <= 0 || pid == getpid()) {
            continue;
        }

        const auto directory = proc.filePath(entry);
        if (QFileInfo(directory).ownerId() != getuid()) {
            continue;
        }
        const auto path = QFileInfo(directory + "/exe").symLinkTarget();
        if (!GameDetector::isGameName(path)) {
            continue;
        }

        std::unique_ptr<ProcessManager> game(new ProcessManager);
        game->m_native->directory = open(QFile::encodeName(directory).constData(), O_DIRECTORY | O_RDONLY | O_CLOEXEC);
        game->m_native->pid = pid;
        game->m_path = path;
        if (game->isRunning()) {
            return game;
        }
    }
    return {};
}

qint64 ProcessManager::processId() const
{
    return m_native->pid;
}

bool ProcessManager::isRunning() const
{
    return m_native->directory >= 0 && m_native->executable() == m_path;
}

QString ProcessManager::openMemory()
{
    if (m_native->memory < 0 && isRunning()) {
        m_native->memory = openat(m_native->directory, "mem", O_RDWR | O_CLOEXEC);
    }
    if (m_native->memory < 0) {
        return QStringLiteral("Linux denied access to Beat Banger. Check that both applications run under the same "
                              "user and that the system allows access to the running game.");
    }
    return {};
}

std::vector<ProcessManager::Region> ProcessManager::regions() const
{
    std::vector<Region> result;
    const int fd = openat(m_native->directory, "maps", O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return result;
    }
    QFile maps;
    if (!maps.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
        close(fd);
        return result;
    }
    for (;;) {
        const QByteArray line = maps.readLine();
        if (line.isEmpty()) {
            break;
        }
        Region region{};
        char permissions[5] = {};
        if (std::sscanf(line.constData(), "%" SCNxPTR "-%" SCNxPTR " %4s", &region.start, &region.end, permissions) ==
                3 &&
            region.start < region.end && QByteArrayView(permissions, 4) == "rw-p") {
            result.push_back(region);
        }
    }
    return result;
}

bool ProcessManager::readMemory(uintptr_t address, void* buffer, size_t size) const
{
    return pread(m_native->memory, buffer, size, off_t(address)) == ssize_t(size);
}

bool ProcessManager::writeMemory(uintptr_t address, const void* buffer, size_t size) const
{
    return pwrite(m_native->memory, buffer, size, off_t(address)) == ssize_t(size);
}
