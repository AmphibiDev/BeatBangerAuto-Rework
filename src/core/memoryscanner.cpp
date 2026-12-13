#include "memoryscanner.h"
#include <QCryptographicHash>
#include <functional>
#include <cstring>

class AutoplaySession
{
public:
    enum class State
    {
        Waiting,
        Ready,
        Active,
        Ambiguous,
        Error,
        Closed,
        Unsupported
    };
    AutoplaySession(ProcessHandle handle, PackProfile::Profile profile, int field);
    ~AutoplaySession();
    State poll(const std::function<bool()>& cancel);
    bool restore();
    QString version() const;

private:
    struct Data;
    std::unique_ptr<Data> m_data;
};

namespace {
using Word = uint32_t;
constexpr Word global = 0x07000000;
constexpr Word nil = 0x09000000;
constexpr size_t chunk = 2 * 1024 * 1024;
constexpr size_t overlap = 1024;
struct Gate
{
    size_t length, operand;
    Word value;
    const char* digest;
};
const std::vector<Gate> legacy = {
    {0x7e, 32, 0x04000001, "a919c75dc8e50a6b55a90c6bfc576f3fd550cc86be49604ff211b088122978a3"},
    {0x82, 53, 0x04000000, "22816dde3450f8bca7e924b07b38c80fcb517304302f5f96070140d59f5d73e6"},
    {0x2f, 6, 0x04000000, "e6f6e7629d8c3534951310cb1f72c8437355f67d8f0e6ca61d8df20d34aac8b2"}};
const std::vector<Gate> heartDemo = {
    {0x8b, 6, nil, "92d19edf97fdefb0d39af5dbbbff6806ba30331e932711e6ac6d6cb5bc27e33e"},
    {0x57, 18, 0x04000000, "5cd71e544c4d17f75c161f5e4703b4a70afbebc1dc587e4082ceba2b22cc3ae6"},
    {0x2e, 33, 0x04000003, "cc93ed832635daf049c29590ffe78265af49265d7c8e3f7984b50097a74c37ae"}};
const std::vector<Gate> noteDetectorDemo = {
    {0x95, 52, 0x04000001, "721f2210685ab852f8fbbc688ede2e05022d7ea4290e4912f50c575494f312af"},
    {0xa0, 86, 0x05000002, "00a58eac6218b43a1fc27c4bcd632cbe7b692adc6763f8533c649a16912e5ef3"}};
Word word(const uint8_t* p)
{
    Word v;
    std::memcpy(&v, p, sizeof v);
    return v;
}
bool fingerprint(const uint8_t* code, const Gate& g)
{
    std::array<Word, 160> data;
    if (g.length > data.size() || word(code + 4 * g.operand) != 0x05000001) {
        return false;
    }
    std::memcpy(data.data(), code, 4 * g.length);
    for (size_t i = 0; i < g.length; ++i) {
        if ((data[i] & 0xff000000) == global) {
            data[i] = global;
        }
    }
    auto bytes = QByteArrayView(reinterpret_cast<const char*>(data.data()), 4 * g.length);
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex() == g.digest;
}
constexpr uint8_t steam49Types[] = {1, 1, 1, 2, 1, 3, 1, 1, 1, 3,  3, 3, 28, 3, 3, 2, 2, 3, 3, 28,
                                    4, 3, 1, 1, 1, 1, 1, 1, 2, 28, 3, 2, 2,  2, 2, 2, 2, 2, 2};
constexpr uint8_t earlyTypes[] = {1, 1, 1,  2, 1, 1, 1, 1, 1, 3, 3, 3, 2,  28, 2,  3, 3, 2, 2,
                                  3, 3, 28, 4, 3, 1, 1, 1, 1, 1, 1, 2, 28, 3,  28, 2, 2, 2, 2};
constexpr uint8_t currentTypes[] = {1, 1, 1,  2, 1, 1, 1, 1, 1, 1, 3, 3, 3,  2, 28, 2, 3, 3, 2, 2,
                                    3, 3, 28, 4, 3, 1, 1, 1, 1, 1, 1, 2, 28, 3, 28, 2, 2, 2, 2};
struct Layout
{
    const uint8_t* types;
    size_t count;
    template <size_t N>
    constexpr Layout(const uint8_t (&fields)[N])
        : types(fields)
        , count(N)
    {
    }
    size_t bytes() const
    {
        return count * 24;
    }
};
bool manager(const uint8_t* p, Layout layout)
{
    for (size_t i = 0; i < layout.count; ++i) {
        if (word(p + 24 * i) != layout.types[i]) {
            return false;
        }
        if (layout.types[i] == 1 && p[24 * i + 8] > 1) {
            return false;
        }
    }
    return true;
}
constexpr size_t detectorWords = 147;
constexpr size_t vectorHeader = 16;
constexpr size_t detectorSize = vectorHeader + detectorWords * sizeof(Word);
constexpr size_t propertyIndex = 66;
bool detector3531(const uint8_t* p)
{
    if (word(p) != 1 || word(p + 4) != 0 || word(p + 8) != detectorWords || word(p + 12) != 0) {
        return false;
    }
    std::array<Word, detectorWords> code;
    std::memcpy(code.data(), p + vectorHeader, detectorWords * sizeof(Word));
    if (code[propertyIndex] != 3 || code[6] != 0) {
        return false;
    }
    const Word gameManager = code[2];
    for (size_t i = 0; i + 2 < code.size(); ++i) {
        if (code[i] != 103) {
            continue;
        }
        if (code[i + 2] != gameManager) {
            return false;
        }
        code[i + 2] = 0;
    }
    const auto data = QByteArrayView(reinterpret_cast<const char*>(code.data()), detectorWords * sizeof(Word));
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex() ==
           "3ce1bb4904d8788246ad4a7a1c1ddb525210ef0513ac26b51ba14f795e738084";
}
struct Change
{
    uintptr_t address = 0;
    std::vector<uint8_t> before, after;
    size_t offset = 0, width = 0;
    bool owned = false;
};
enum class Mode
{
    Script,
    Detector3531,
    Manager,
    Unknown
};
}

struct AutoplaySession::Data
{
    ProcessHandle handle;
    Mode mode = Mode::Unknown;
    QString label;
    Layout layout{currentTypes};
    size_t devAutoplay = 0;
    const std::vector<Gate>* gates = nullptr;
    std::vector<Change> changes;
    bool read(uintptr_t addr, void* buf, size_t n) const
    {
        return ProcessManager::readMemory(handle.get(), addr, buf, n);
    }
    bool live() const
    {
        return WaitForSingleObject(handle.get(), 0) == WAIT_TIMEOUT;
    }
    bool valid(const Change& c, std::vector<uint8_t>& now) const
    {
        now.resize(c.before.size());
        if (!read(c.address, now.data(), now.size())) {
            return false;
        }
        if (mode == Mode::Manager) {
            return manager(now.data(), layout);
        }
        return now == c.before || now == c.after;
    }
    bool write(Change& c, const std::vector<uint8_t>& target)
    {
        const auto addr = c.address + c.offset;
        const auto value = target.data() + c.offset;
        uint8_t buf[4] = {};
        return ProcessManager::writeMemory(handle.get(), addr, value, c.width) && read(addr, buf, c.width) &&
               !std::memcmp(buf, value, c.width);
    }
    bool rollback()
    {
        bool ok = true;
        for (auto it = changes.rbegin(); it != changes.rend() && live(); ++it) {
            auto& c = *it;
            if (!c.owned) {
                continue;
            }
            std::vector<uint8_t> now;
            if (!valid(c, now)) {
                continue;
            }
            if (!std::memcmp(now.data() + c.offset, c.after.data() + c.offset, c.width) && !write(c, c.before)) {
                ok = false;
                continue;
            }
            c.owned = false;
        }
        if (ok || !live()) {
            changes.clear();
        }
        return ok || !live();
    }
    State locate(const std::function<bool()>& cancel)
    {
        const size_t count = gates ? gates->size() : 1;
        std::vector<Change> found(count);
        std::vector<uint8_t> buf(chunk + overlap);
        MEMORY_BASIC_INFORMATION region{};
        for (uintptr_t addr = 0;
             !cancel() && VirtualQueryEx(handle.get(), reinterpret_cast<void*>(addr), &region, sizeof region);) {
            uintptr_t start = reinterpret_cast<uintptr_t>(region.BaseAddress);
            addr = start + region.RegionSize;
            if (addr <= start) {
                break;
            }
            if (region.State != MEM_COMMIT || region.Type != MEM_PRIVATE || region.Protect != PAGE_READWRITE) {
                continue;
            }
            for (uintptr_t base = start; base < addr && !cancel(); base += chunk) {
                size_t size = std::min<size_t>(buf.size(), addr - base);
                if (!read(base, buf.data(), size)) {
                    continue;
                }
                for (size_t i = 0; i < size && i < chunk;) {
                    size_t index = 0, length = 0, offset = 0, width = 1;
                    Word value = 1;
                    if (mode == Mode::Detector3531) {
                        if (i + detectorSize > size) {
                            break;
                        }
                        if (!detector3531(buf.data() + i)) {
                            i += 8;
                            continue;
                        }
                        length = detectorSize;
                        offset = vectorHeader + propertyIndex * sizeof(Word);
                        width = sizeof(Word);
                        value = 0;
                    } else if (gates) {
                        if (i + 8 > size) {
                            break;
                        }
                        if (word(buf.data() + i) != 1) {
                            i += 8;
                            continue;
                        }
                        auto n = word(buf.data() + i + 4);
                        while (index < count && (*gates)[index].length != n) {
                            ++index;
                        }
                        if (index == count || i + 8 + 4 * n > size ||
                            !fingerprint(buf.data() + i + 8, (*gates)[index])) {
                            i += 8;
                            continue;
                        }
                        const Gate& g = (*gates)[index];
                        length = 8 + 4 * n;
                        offset = 8 + 4 * g.operand;
                        width = 4;
                        value = g.value;
                    } else {
                        for (Layout candidate : {Layout(currentTypes), Layout(earlyTypes), Layout(steam49Types)}) {
                            if (candidate.bytes() <= size - i && manager(buf.data() + i, candidate)) {
                                layout = candidate;
                                length = candidate.bytes();
                                break;
                            }
                        }
                        if (!length) {
                            i += 8;
                            continue;
                        }
                        offset = devAutoplay;
                    }
                    auto& c = found[index];
                    if (c.address && c.address != base + i) {
                        return State::Ambiguous;
                    }
                    c.address = base + i;
                    c.offset = offset;
                    c.width = width;
                    c.before.assign(buf.begin() + i, buf.begin() + i + length);
                    c.after = c.before;
                    std::memcpy(c.after.data() + offset, &value, width);
                    i += 8;
                }
            }
        }
        if (cancel()) {
            return State::Waiting;
        }
        for (const auto& c : found) {
            if (!c.address) {
                return State::Waiting;
            }
        }
        changes = std::move(found);
        return State::Active;
    }
    State apply(const std::function<bool()>& cancel)
    {
        if (!live()) {
            return State::Closed;
        }
        if (mode == Mode::Unknown) {
            return State::Unsupported;
        }
        if (changes.empty()) {
            auto state = locate(cancel);
            if (state != State::Active) {
                return state;
            }
        }
        for (auto& c : changes) {
            std::vector<uint8_t> now;
            if (cancel() || !valid(c, now)) {
                return rollback() ? State::Waiting : State::Error;
            }
            const auto& target = c.after;
            if (!std::memcmp(now.data() + c.offset, target.data() + c.offset, c.width)) {
                continue;
            }
            c.owned = true;
            if (!write(c, target)) {
                rollback();
                return State::Error;
            }
        }
        return State::Active;
    }
};

AutoplaySession::AutoplaySession(ProcessHandle handle, PackProfile::Profile profile, int field)
    : m_data(std::make_unique<Data>())
{
    m_data->handle = std::move(handle);
    using PackProfile::Profile;

    switch (profile) {
        case Profile::Legacy:
        case Profile::LegacyOnly:
            m_data->label = "Legacy";
            if (profile == Profile::Legacy) {
                m_data->gates = &legacy;
            }
            break;
        case Profile::HeartDemo:
        case Profile::NoteDetectorDemo:
        case Profile::DemoOnly:
            m_data->label = "Demo";
            if (profile != Profile::DemoOnly) {
                m_data->gates = profile == Profile::HeartDemo ? &heartDemo : &noteDetectorDemo;
            }
            break;
        case Profile::Manager:
        case Profile::Detector:
        case Profile::ReleaseOnly:
            m_data->label = "Release";
            if (profile == Profile::Manager && field >= 0 && field < 3) {
                m_data->devAutoplay = field * 24 + 8;
                m_data->mode = Mode::Manager;
            } else if (profile == Profile::Detector) {
                m_data->mode = Mode::Detector3531;
            }
            break;
        default:
            break;
    }

    if (m_data->gates) {
        m_data->mode = Mode::Script;
    }
}

AutoplaySession::~AutoplaySession()
{
    restore();
}
QString AutoplaySession::version() const
{
    return m_data->label;
}
AutoplaySession::State AutoplaySession::poll(const std::function<bool()>& cancel)
{
    return m_data->apply(cancel);
}
bool AutoplaySession::restore()
{
    return m_data->rollback();
}

MemoryScanner::MemoryScanner(QObject *parent)
    : QObject(parent)
    , m_state(State::Idle)
    , m_status("Made by Amphibi")
    , m_gameVersion("Not Detected")
    , m_connectionStatus("")
    , m_generation(0)
{
}

MemoryScanner::~MemoryScanner()
{
    stop();
}

bool MemoryScanner::isScanning() const
{
    return m_state == State::Scanning;
}

bool MemoryScanner::inAutoplay() const
{
    return m_state == State::Autoplay;
}

QString MemoryScanner::statusText() const
{
    return m_status;
}

QString MemoryScanner::gameVersion() const
{
    return m_gameVersion;
}

QString MemoryScanner::connectionStatus() const
{
    return m_connectionStatus;
}

void MemoryScanner::setState(State newState)
{
    if (m_state == newState) {
        return;
    }

    State oldState = m_state;
    m_state = newState;

    if ((oldState == State::Scanning) != (newState == State::Scanning)) {
        emit scanningChanged(newState == State::Scanning);
    }

    if ((oldState == State::Autoplay) != (newState == State::Autoplay)) {
        emit inAutoplayChanged(newState == State::Autoplay);
    }
}

void MemoryScanner::updateStatus(const QString& status)
{
    if (m_status != status) {
        m_status = status;
        emit statusTextChanged(status);
    }
}

void MemoryScanner::updateConnectionStatus(const QString& status)
{
    if (m_connectionStatus != status) {
        m_connectionStatus = status;
        emit connectionStatusChanged(status);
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
    bool enabled = m_state == State::Idle;
    stop();
    setState(enabled ? State::Scanning : State::Idle);

    if (!enabled) {
        updateStatus("Made by Amphibi");
    }

    startScan(enabled);

    if (enabled && !QCoreApplication::arguments().contains("--offline")) {
        emit updateCheckStarted();
    }
}

void MemoryScanner::onUpdateDone()
{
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
    QString last;
    auto publish = [&](bool active, QString message, QString version) {
        if (last == message + version) {
            return;
        }
        last = message + version;
        QTimer::singleShot(0, this, [this, session, enabled, active, message, version] {
            if (session != m_generation) {
                return;
            }

            updateGameVersion(version.isEmpty() ? "Not Detected" : version);
            setState(!enabled ? State::Idle : active ? State::Autoplay : State::Scanning);
            updateStatus(!enabled ? "Made by Amphibi" : active ? "Autoplay is active" : "Waiting for a game");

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
        DWORD pid = ProcessManager::getProcessId("BeatBanger.exe");
        if (!pid) {
            pid = ProcessManager::getProcessId("Beat_Banger.exe");
        }
        if (!pid) {
            publish(false, "Waiting for a game", {});
            if (!enabled) {
                return;
            }
            delay(500);
            continue;
        }
        ProcessHandle h(OpenProcess(SYNCHRONIZE | (enabled ? PROCESS_QUERY_INFORMATION | PROCESS_VM_READ |
                                                                 PROCESS_VM_WRITE | PROCESS_VM_OPERATION
                                                           : PROCESS_QUERY_LIMITED_INFORMATION),
                                    FALSE, pid));
        if (!h) {
            publish(false, "Cannot open game", {});
            delay(1000);
            continue;
        }

        const auto exe = ProcessManager::imagePath(h.get());
        if (exe.isEmpty()) {
            delay(120);
            continue;
        }
        int field = -1;
        const auto profile = PackProfile::detect(exe, field);
        HANDLE process = h.get();
        AutoplaySession game(std::move(h), profile, field);
        const QString name = game.version();
        if (!enabled) {
            publish(false, "Autoplay off", name);
            while (!cancel() && WaitForSingleObject(process, 0) == WAIT_TIMEOUT) {
                delay(200);
            }
            continue;
        }

        int fastRetries = 6;
        while (!cancel()) {
            auto state = game.poll(cancel);
            if (state == Result::Closed) {
                break;
            }
            switch (state) {
                case Result::Active:
                    publish(true, "Autoplay is active", name);
                    break;
                case Result::Ready:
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
            if (state == Result::Active || state == Result::Ready) {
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
        last.clear();
        if (!game.restore() && WaitForSingleObject(process, 0) != WAIT_OBJECT_0) {
            publish(false, "Restore failed", name);
            return;
        }
    }
}
