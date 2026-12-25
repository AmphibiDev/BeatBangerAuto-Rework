#include "../processmanager.h"
#include "../../utils/gamedetector.h"

#include <QFile>
#include <libproc.h>
#include <mach/mach.h>
#include <mach/vm_map.h>
#include <sys/proc.h>
#include <sys/proc_info.h>
#include <unistd.h>

struct ProcessManager::Native
{
    pid_t pid = 0;
    uint64_t started = 0;
    mach_port_t task = MACH_PORT_NULL;

    ~Native()
    {
        if (MACH_PORT_VALID(task)) {
            mach_port_deallocate(mach_task_self(), task);
        }
    }

    uint64_t startTime() const
    {
        struct proc_bsdinfo info{};
        if (proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &info, sizeof(info)) != sizeof(info) || info.pbi_uid != getuid() ||
            info.pbi_status == SZOMB) {
            return 0;
        }
        return info.pbi_start_tvsec * 1000000ULL + info.pbi_start_tvusec;
    }

    QString executable() const
    {
        char path[PROC_PIDPATHINFO_MAXSIZE] = {};
        return proc_pidpath(pid, path, sizeof(path)) > 0 ? QFile::decodeName(path) : QString();
    }
};

ProcessManager::ProcessManager()
    : m_native(std::make_unique<Native>())
{
}

ProcessManager::~ProcessManager() = default;

std::unique_ptr<ProcessManager> ProcessManager::findGame()
{
    const int bytes = proc_listpids(PROC_UID_ONLY, getuid(), nullptr, 0);
    if (bytes <= 0) {
        return {};
    }
    std::vector<pid_t> pids(bytes / sizeof(pid_t) + 32);
    const int size = proc_listpids(PROC_UID_ONLY, getuid(), pids.data(), int(pids.size() * sizeof(pid_t)));
    if (size <= 0) {
        return {};
    }
    pids.resize(size / sizeof(pid_t));
    std::unique_ptr<ProcessManager> game(new ProcessManager);
    for (auto pid : pids) {
        if (pid <= 0 || pid == getpid()) {
            continue;
        }
        game->m_native->pid = pid;
        game->m_path = game->m_native->executable();
        if (!GameDetector::isGameName(game->m_path)) {
            continue;
        }
        game->m_native->started = game->m_native->startTime();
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
    return m_native->started && m_native->startTime() == m_native->started && m_native->executable() == m_path;
}

QString ProcessManager::openMemory()
{
    if (!MACH_PORT_VALID(m_native->task) && isRunning()) {
        if (task_for_pid(mach_task_self(), m_native->pid, &m_native->task) == KERN_SUCCESS && isRunning()) {
            return {};
        }
        return QStringLiteral(
            "macOS denied access to Beat Banger. This game build must allow debugging for external autoplay.");
    }
    return MACH_PORT_VALID(m_native->task) ? QString() : QStringLiteral("Beat Banger has closed.");
}

std::vector<ProcessManager::Region> ProcessManager::regions() const
{
    std::vector<Region> result;
    vm_address_t address = 0;
    natural_t depth = 0;
    for (;;) {
        vm_size_t size = 0;
        vm_region_submap_info_data_64_t info{};
        mach_msg_type_number_t count = VM_REGION_SUBMAP_INFO_COUNT_64;
        if (vm_region_recurse_64(m_native->task, &address, &size, &depth,
                                 reinterpret_cast<vm_region_recurse_info_t>(&info), &count) != KERN_SUCCESS) {
            break;
        }
        if (!size || address + size <= address) {
            break;
        }
        if (info.is_submap) {
            ++depth;
            continue;
        }
        if (info.protection == (VM_PROT_READ | VM_PROT_WRITE) &&
            (info.share_mode == SM_PRIVATE || info.share_mode == SM_COW || info.share_mode == SM_EMPTY)) {
            result.push_back({uintptr_t(address), uintptr_t(address + size)});
        }
        address += size;
    }
    return result;
}

bool ProcessManager::readMemory(uintptr_t address, void* buffer, size_t size) const
{
    vm_size_t count = 0;
    return vm_read_overwrite(m_native->task, address, size, reinterpret_cast<vm_address_t>(buffer), &count) ==
               KERN_SUCCESS &&
           count == size;
}

bool ProcessManager::writeMemory(uintptr_t address, const void* buffer, size_t size) const
{
    if (size > sizeof(uint32_t)) {
        return false;
    }
    return vm_write(m_native->task, address, reinterpret_cast<vm_offset_t>(buffer), mach_msg_type_number_t(size)) ==
           KERN_SUCCESS;
}
