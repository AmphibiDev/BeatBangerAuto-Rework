#include "autoplaysession.h"

#include <QCryptographicHash>
#include <algorithm>
#include <array>
#include <cstring>
#include <utility>
#include <vector>

namespace {
    using Word = uint32_t;
    constexpr Word GLOBAL_OPERAND = 0x07000000;
    constexpr Word NIL_OPERAND = 0x09000000;
    constexpr size_t CHUNK_SIZE = 2 * 1024 * 1024;
    constexpr size_t OVERLAP = 1024;

    struct Gate
    {
        size_t length;
        size_t operand;
        Word value;
        const char* digest;
    };

    const std::vector<Gate> LEGACY_GATES = {
        {0x7e, 32, 0x04000001, "a919c75dc8e50a6b55a90c6bfc576f3fd550cc86be49604ff211b088122978a3"},
        {0x82, 53, 0x04000000, "22816dde3450f8bca7e924b07b38c80fcb517304302f5f96070140d59f5d73e6"},
        {0x2f, 6, 0x04000000, "e6f6e7629d8c3534951310cb1f72c8437355f67d8f0e6ca61d8df20d34aac8b2"}};
    const std::vector<Gate> HEART_DEMO_GATES = {
        {0x8b, 6, NIL_OPERAND, "92d19edf97fdefb0d39af5dbbbff6806ba30331e932711e6ac6d6cb5bc27e33e"},
        {0x57, 18, 0x04000000, "5cd71e544c4d17f75c161f5e4703b4a70afbebc1dc587e4082ceba2b22cc3ae6"},
        {0x2e, 33, 0x04000003, "cc93ed832635daf049c29590ffe78265af49265d7c8e3f7984b50097a74c37ae"}};
    const std::vector<Gate> NOTE_DETECTOR_DEMO_GATES = {
        {0x95, 52, 0x04000001, "721f2210685ab852f8fbbc688ede2e05022d7ea4290e4912f50c575494f312af"},
        {0xa0, 86, 0x05000002, "00a58eac6218b43a1fc27c4bcd632cbe7b692adc6763f8533c649a16912e5ef3"}};

    Word readWord(const uint8_t* data)
    {
        Word value;
        std::memcpy(&value, data, sizeof value);
        return value;
    }

    bool matchesGate(const uint8_t* code, const Gate& gate)
    {
        std::array<Word, 160> data;
        if (gate.length > data.size() || readWord(code + 4 * gate.operand) != 0x05000001) {
            return false;
        }
        std::memcpy(data.data(), code, 4 * gate.length);
        for (size_t i = 0; i < gate.length; ++i) {
            if ((data[i] & 0xff000000) == GLOBAL_OPERAND) {
                data[i] = GLOBAL_OPERAND;
            }
        }
        auto bytes = QByteArrayView(reinterpret_cast<const char*>(data.data()), 4 * gate.length);
        return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex() == gate.digest;
    }

    constexpr size_t FIELD_SIZE = 24;
    constexpr uint8_t STEAM_49_TYPES[] = {1, 1, 1, 2, 1, 3, 1, 1, 1, 3,  3, 3, 28, 3, 3, 2, 2, 3, 3, 28,
                                          4, 3, 1, 1, 1, 1, 1, 1, 2, 28, 3, 2, 2,  2, 2, 2, 2, 2, 2};
    constexpr uint8_t EARLY_TYPES[] = {1, 1, 1,  2, 1, 1, 1, 1, 1, 3, 3, 3, 2,  28, 2,  3, 3, 2, 2,
                                       3, 3, 28, 4, 3, 1, 1, 1, 1, 1, 1, 2, 28, 3,  28, 2, 2, 2, 2};
    constexpr uint8_t CURRENT_TYPES[] = {1, 1, 1,  2, 1, 1, 1, 1, 1, 1, 3, 3, 3,  2, 28, 2, 3, 3, 2, 2,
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
            return count * FIELD_SIZE;
        }
    };

    bool matchesManager(const uint8_t* data, Layout layout)
    {
        for (size_t i = 0; i < layout.count; ++i) {
            if (readWord(data + FIELD_SIZE * i) != layout.types[i]) {
                return false;
            }
            if (layout.types[i] == 1 && data[FIELD_SIZE * i + 8] > 1) {
                return false;
            }
        }
        return true;
    }

    constexpr size_t DETECTOR_WORDS = 147;
    constexpr size_t VECTOR_HEADER = 16;
    constexpr size_t DETECTOR_SIZE = VECTOR_HEADER + DETECTOR_WORDS * sizeof(Word);
    constexpr size_t PROPERTY_INDEX = 66;

    bool matchesDetector(const uint8_t* data)
    {
        if (readWord(data) != 1 || readWord(data + 4) != 0 || readWord(data + 8) != DETECTOR_WORDS ||
            readWord(data + 12) != 0) {
            return false;
        }
        std::array<Word, DETECTOR_WORDS> code;
        std::memcpy(code.data(), data + VECTOR_HEADER, DETECTOR_WORDS * sizeof(Word));
        if (code[PROPERTY_INDEX] != 3 || code[6] != 0) {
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
        const auto bytes = QByteArrayView(reinterpret_cast<const char*>(code.data()), DETECTOR_WORDS * sizeof(Word));
        return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex() ==
               "3ce1bb4904d8788246ad4a7a1c1ddb525210ef0513ac26b51ba14f795e738084";
    }

    struct Change
    {
        uintptr_t address = 0;
        std::vector<uint8_t> before;
        std::vector<uint8_t> after;
        size_t offset = 0;
        size_t width = 0;
        bool owned = false;
    };
    enum class Mode
    {
        Script,
        Detector,
        Manager,
        Unknown
    };
}

struct AutoplaySession::Data
{
    explicit Data(ProcessManager& game)
        : process(game)
    {
    }

    ProcessManager& process;
    Mode mode = Mode::Unknown;
    QString label;
    Layout layout{CURRENT_TYPES};
    size_t autoplayOffset = 0;
    const std::vector<Gate>* gates = nullptr;
    std::vector<Change> changes;

    bool read(uintptr_t address, void* buffer, size_t size) const
    {
        return process.readMemory(address, buffer, size);
    }

    bool isRunning() const
    {
        return process.isRunning();
    }

    bool isValid(const Change& change, std::vector<uint8_t>& current) const
    {
        current.resize(change.before.size());
        if (!read(change.address, current.data(), current.size())) {
            return false;
        }
        if (mode == Mode::Manager) {
            return matchesManager(current.data(), layout);
        }
        return current == change.before || current == change.after;
    }

    bool write(Change& change, const std::vector<uint8_t>& target)
    {
        const auto address = change.address + change.offset;
        const auto value = target.data() + change.offset;
        uint8_t buffer[4] = {};
        return process.writeMemory(address, value, change.width) && read(address, buffer, change.width) &&
               !std::memcmp(buffer, value, change.width);
    }

    bool rollback()
    {
        bool ok = true;
        for (auto it = changes.rbegin(); it != changes.rend() && isRunning(); ++it) {
            auto& change = *it;
            if (!change.owned) {
                continue;
            }
            std::vector<uint8_t> current;
            if (!isValid(change, current)) {
                continue;
            }
            if (!std::memcmp(current.data() + change.offset, change.after.data() + change.offset, change.width) &&
                !write(change, change.before)) {
                ok = false;
                continue;
            }
            change.owned = false;
        }
        if (ok || !isRunning()) {
            changes.clear();
        }
        return ok || !isRunning();
    }

    bool scanBlock(uintptr_t base, const uint8_t* buffer, size_t size, std::vector<Change>& found)
    {
        const size_t count = found.size();
        for (size_t i = 0; i < size && i < CHUNK_SIZE; i += 8) {
            size_t index = 0;
            size_t length = 0;
            size_t offset = 0;
            size_t width = 1;
            Word value = 1;
            if (mode == Mode::Detector) {
                if (i + DETECTOR_SIZE > size) {
                    break;
                }
                if (!matchesDetector(buffer + i)) {
                    continue;
                }
                length = DETECTOR_SIZE;
                offset = VECTOR_HEADER + PROPERTY_INDEX * sizeof(Word);
                width = sizeof(Word);
                value = 0;
            } else if (gates) {
                if (i + 8 > size) {
                    break;
                }
                if (readWord(buffer + i) != 1) {
                    continue;
                }
                auto wordCount = readWord(buffer + i + 4);
                while (index < count && (*gates)[index].length != wordCount) {
                    ++index;
                }
                if (index == count || i + 8 + 4 * wordCount > size || !matchesGate(buffer + i + 8, (*gates)[index])) {
                    continue;
                }
                const Gate& gate = (*gates)[index];
                length = 8 + 4 * wordCount;
                offset = 8 + 4 * gate.operand;
                width = 4;
                value = gate.value;
            } else {
                for (Layout candidate : {Layout(CURRENT_TYPES), Layout(EARLY_TYPES), Layout(STEAM_49_TYPES)}) {
                    if (candidate.bytes() <= size - i && matchesManager(buffer + i, candidate)) {
                        layout = candidate;
                        length = candidate.bytes();
                        break;
                    }
                }
                if (!length) {
                    continue;
                }
                offset = autoplayOffset;
            }
            auto& change = found[index];
            if (change.address && change.address != base + i) {
                return false;
            }
            change.address = base + i;
            change.offset = offset;
            change.width = width;
            change.before.assign(buffer + i, buffer + i + length);
            change.after = change.before;
            std::memcpy(change.after.data() + offset, &value, width);
        }
        return true;
    }

    State locate(const std::function<bool()>& cancel)
    {
        const size_t count = gates ? gates->size() : 1;
        std::vector<Change> found(count);
        std::vector<uint8_t> buffer(CHUNK_SIZE + OVERLAP);
        for (const auto& region : process.regions()) {
            if (cancel()) {
                return State::Waiting;
            }
            for (uintptr_t base = region.start; base < region.end && !cancel(); base += CHUNK_SIZE) {
                const size_t size = std::min<size_t>(buffer.size(), region.end - base);
                if (!read(base, buffer.data(), size)) {
                    continue;
                }
                if (!scanBlock(base, buffer.data(), size, found)) {
                    return State::Ambiguous;
                }
            }
        }
        if (cancel()) {
            return State::Waiting;
        }
        for (const auto& change : found) {
            if (!change.address) {
                return State::Waiting;
            }
        }
        changes = std::move(found);
        return State::Active;
    }

    State apply(const std::function<bool()>& cancel)
    {
        if (!isRunning()) {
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
        for (auto& change : changes) {
            std::vector<uint8_t> current;
            if (cancel() || !isValid(change, current)) {
                return rollback() ? State::Waiting : State::Error;
            }
            const auto& target = change.after;
            if (!std::memcmp(current.data() + change.offset, target.data() + change.offset, change.width)) {
                continue;
            }
            change.owned = true;
            if (!write(change, target)) {
                rollback();
                return State::Error;
            }
        }
        return State::Active;
    }
};

AutoplaySession::AutoplaySession(ProcessManager& process, GameDetector::Profile profile, int field)
    : m_data(std::make_unique<Data>(process))
{
    using GameDetector::Profile;

    switch (profile) {
        case Profile::Legacy:
        case Profile::LegacyOnly:
            m_data->label = "Legacy";
            if (profile == Profile::Legacy) {
                m_data->gates = &LEGACY_GATES;
            }
            break;
        case Profile::HeartDemo:
        case Profile::NoteDetectorDemo:
        case Profile::DemoOnly:
            m_data->label = "Demo";
            if (profile != Profile::DemoOnly) {
                m_data->gates = profile == Profile::HeartDemo ? &HEART_DEMO_GATES : &NOTE_DETECTOR_DEMO_GATES;
            }
            break;
        case Profile::Manager:
        case Profile::Detector:
        case Profile::ReleaseOnly:
            m_data->label = "Release";
            if (profile == Profile::Manager && field >= 0 && field < 3) {
                m_data->autoplayOffset = field * FIELD_SIZE + 8;
                m_data->mode = Mode::Manager;
            } else if (profile == Profile::Detector) {
                m_data->mode = Mode::Detector;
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

bool AutoplaySession::supported() const
{
    return m_data->mode != Mode::Unknown;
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
