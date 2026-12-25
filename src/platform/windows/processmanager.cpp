#include "../processmanager.h"

#include <windows.h>
#include <tlhelp32.h>

struct ProcessManager::Native
{
    HANDLE process = nullptr;

    ~Native()
    {
        if (process) {
            CloseHandle(process);
        }
    }
};

ProcessManager::ProcessManager()
    : m_native(std::make_unique<Native>())
{
}

ProcessManager::~ProcessManager() = default;

std::unique_ptr<ProcessManager> ProcessManager::findGame()
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return {};
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    DWORD pid = 0;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, L"BeatBanger.exe") == 0) {
                pid = entry.th32ProcessID;
                break;
            }
            if (!pid && _wcsicmp(entry.szExeFile, L"Beat_Banger.exe") == 0) {
                pid = entry.th32ProcessID;
            }
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    if (!pid) {
        return {};
    }

    std::unique_ptr<ProcessManager> game(new ProcessManager);
    HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    game->m_native->process = process;
    wchar_t path[32768];
    DWORD size = 32768;
    if (!process || !QueryFullProcessImageNameW(process, 0, path, &size)) {
        return {};
    }
    game->m_path = QString::fromWCharArray(path, size);
    return game;
}

qint64 ProcessManager::processId() const
{
    return GetProcessId(m_native->process);
}

bool ProcessManager::isRunning() const
{
    return WaitForSingleObject(m_native->process, 0) == WAIT_TIMEOUT;
}

QString ProcessManager::openMemory()
{
    const DWORD access =
        SYNCHRONIZE | PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION;
    HANDLE process = OpenProcess(access, FALSE, GetProcessId(m_native->process));
    if (!process || !isRunning()) {
        if (process) {
            CloseHandle(process);
        }
        return QStringLiteral("Windows denied access to Beat Banger. Run both applications as the same user.");
    }
    CloseHandle(m_native->process);
    m_native->process = process;
    return {};
}

std::vector<ProcessManager::Region> ProcessManager::regions() const
{
    std::vector<Region> result;
    MEMORY_BASIC_INFORMATION region{};
    uintptr_t address = 0;
    while (VirtualQueryEx(m_native->process, reinterpret_cast<void*>(address), &region, sizeof(region))) {
        const uintptr_t start = reinterpret_cast<uintptr_t>(region.BaseAddress);
        address = start + region.RegionSize;
        if (address <= start) {
            break;
        }
        if (region.State == MEM_COMMIT && region.Type == MEM_PRIVATE && region.Protect == PAGE_READWRITE) {
            result.push_back({start, address});
        }
    }
    return result;
}

bool ProcessManager::readMemory(uintptr_t address, void* buffer, size_t size) const
{
    SIZE_T count = 0;
    return ReadProcessMemory(m_native->process, reinterpret_cast<LPCVOID>(address), buffer, size, &count) &&
           count == size;
}

bool ProcessManager::writeMemory(uintptr_t address, const void* buffer, size_t size) const
{
    SIZE_T count = 0;
    return WriteProcessMemory(m_native->process, reinterpret_cast<LPVOID>(address), buffer, size, &count) &&
           count == size;
}
