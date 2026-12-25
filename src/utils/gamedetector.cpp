#include "gamedetector.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QtEndian>
#include <cstring>
#include <zstd.h>

namespace GameDetector {
    static quint32 readWord(const QByteArray& bytes, qsizetype offset)
    {
        return qFromLittleEndian<quint32>(bytes.constData() + offset);
    }

    static int autoplayField(const QByteArray& data, qsizetype start, const QList<QByteArray>& names)
    {
        auto identifier = [&](qsizetype offset) {
            quint32 token = readWord(data, offset);
            return (token & 255) == 130 ? names.value(token >> 8) : QByteArray();
        };

        int result = -1;
        for (qsizetype position = start; position + 112 <= data.size(); ++position) {
            quint32 declaration = readWord(data, position);
            if (declaration != (128 | 70) && declaration != (128 | 69)) {
                continue;
            }
            if (readWord(data, position + 32) != declaration || readWord(data, position + 64) != declaration ||
                readWord(data, position + 96) != declaration || identifier(position + 104) != "gamemode") {
                continue;
            }

            QList<QByteArray> fields;
            for (int index = 0; index < 3; ++index) {
                qsizetype offset = position + index * 32;
                if (identifier(offset + 24) != "bool") {
                    return -1;
                }
                fields.append(identifier(offset + 8));
            }

            if (result >= 0 || !fields.contains("devmode") || !fields.contains("testmode") ||
                !fields.contains("dev_autoplay")) {
                return -1;
            }
            result = fields.indexOf("dev_autoplay");
        }
        return result;
    }

    static QList<QByteArray> identifiers(const QByteArray& script, bool legacy, int* field)
    {
        if (script.size() < 24 || !script.startsWith("GDSC")) {
            return {};
        }

        QByteArray data = script;
        qsizetype offset = 24;
        quint32 count = readWord(data, 8);
        if (!legacy) {
            quint32 size = readWord(script, 8);
            if (size > 4194304) {
                return {};
            }

            if (size) {
                data.resize(size);
                if (ZSTD_decompress(data.data(), size, script.constData() + 12, script.size() - 12) != size) {
                    return {};
                }
            } else {
                data = script.mid(12);
            }

            offset = readWord(script, 4) >= 101 ? 16 : 20;
            if (data.size() < offset) {
                return {};
            }
            count = readWord(data, 0);
        }

        if (count > 32768) {
            return {};
        }

        QList<QByteArray> names;
        int width = legacy ? 1 : 4;
        for (quint32 i = 0; i < count; ++i) {
            if (offset + 4 > data.size()) {
                return {};
            }
            quint32 length = readWord(data, offset);
            offset += 4;
            if (length > 4096 || length * width > data.size() - offset) {
                return {};
            }

            QByteArray name;
            for (quint32 j = 0; j < length; ++j) {
                quint32 value = legacy ? quint8(data[offset]) : readWord(data, offset);
                offset += width;
                value ^= legacy ? 0xb6u : 0xb6b6b6b6u;
                name.append(value < 128 ? char(value) : '?');
            }
            while (name.endsWith(char(0))) {
                name.chop(1);
            }
            names.append(name);
        }
        if (field && !legacy) {
            *field = autoplayField(data, offset, names);
        }
        return names;
    }

    static Profile inspect(QFile& file, int& field)
    {
        if (!file.open(QIODevice::ReadOnly) || file.size() < 88) {
            return Profile::Unknown;
        }
        const quint64 size = file.size();
        quint64 base = 0;
        if (file.read(4) != "GDPC") {
            if (!file.seek(size - 12)) {
                return Profile::Unknown;
            }
            auto tail = file.read(12);
            if (tail.size() != 12 || !tail.endsWith("GDPC")) {
                return Profile::Unknown;
            }
            auto length = qFromLittleEndian<quint64>(tail.constData());
            if (length > size - 12 || length < 88) {
                return Profile::Unknown;
            }
            base = size - 12 - length;
        }
        if (!file.seek(base)) {
            return Profile::Unknown;
        }
        auto header = file.read(88);
        if (header.size() != 88 || !header.startsWith("GDPC")) {
            return Profile::Unknown;
        }
        auto format = qFromLittleEndian<quint32>(header.constData() + 4);
        if (format < 1 || format > 4) {
            return Profile::Unknown;
        }
        quint64 directoryOffset = 84;
        quint64 offsetBase = 0;
        if (format >= 2) {
            const auto flags = qFromLittleEndian<quint32>(header.constData() + 20);
            if (flags != 2) {
                return Profile::Unknown;
            }
            directoryOffset = format == 2 ? 96 : qFromLittleEndian<quint64>(header.constData() + 32);
            const auto data = qFromLittleEndian<quint64>(header.constData() + 24);
            if (data > size - base || directoryOffset > size - base) {
                return Profile::Unknown;
            }
            offsetBase = base + data;
        }
        if (!file.seek(base + directoryOffset)) {
            return Profile::Unknown;
        }
        auto countBytes = file.read(4);
        if (countBytes.size() != 4) {
            return Profile::Unknown;
        }
        const auto count = qFromLittleEndian<quint32>(countBytes.constData());
        if (count > 200000) {
            return Profile::Unknown;
        }
        QList<QByteArray> manager;
        QList<QByteArray> detector;
        for (quint32 i = 0; i < count; ++i) {
            auto lengthBytes = file.read(4);
            if (lengthBytes.size() != 4) {
                break;
            }
            auto nameLength = qFromLittleEndian<quint32>(lengthBytes.constData());
            if (nameLength > 4096) {
                break;
            }
            auto name = file.read(nameLength);
            auto record = file.read(format == 1 ? 32 : 36);
            if (record.size() != (format == 1 ? 32 : 36)) {
                break;
            }
            while (name.endsWith('\0')) {
                name.chop(1);
            }
            QByteArray scriptName = name.mid(name.lastIndexOf('/') + 1).toLower();
            scriptName.replace("_", "");

            bool isLegacy = format == 1 && scriptName == "notedetector.gdc";
            bool isHeartDemo = format == 1 && scriptName == "heart.gdc";
            bool isNoteDetectorDemo = format == 1 && scriptName == "notedetection.gdc";
            bool isManager = format >= 2 && scriptName == "gamemanager.gdc";
            bool isDetector = format >= 2 && scriptName == "notedetector.gdc";
            if (!isLegacy && !isHeartDemo && !isNoteDetectorDemo && !isManager && !isDetector) {
                continue;
            }

            auto position = qFromLittleEndian<quint64>(record.constData());
            auto length = qFromLittleEndian<quint64>(record.constData() + 8);
            if (length > 1024 * 1024 || position > size - offsetBase || length > size - offsetBase - position) {
                break;
            }
            auto next = file.pos();
            if (!file.seek(offsetBase + position)) {
                break;
            }
            QByteArray script = file.read(length);
            if (quint64(script.size()) != length || !file.seek(next)) {
                return Profile::Unknown;
            }

            int candidateField = -1;
            auto names = identifiers(script, format == 1, isManager ? &candidateField : nullptr);
            if (isLegacy || isHeartDemo || isNoteDetectorDemo) {
                if (isLegacy && names.contains("Game") && names.contains("check_note") && names.contains("auto_note")) {
                    return names.contains("autoplay") ? Profile::Legacy : Profile::LegacyOnly;
                }
                if (isHeartDemo && names.contains("gameActive") && names.contains("check_note")) {
                    return names.contains("autoplay") ? Profile::HeartDemo : Profile::DemoOnly;
                }
                if (isNoteDetectorDemo && names.contains("active_notes") && names.contains("set_note_accuracy")) {
                    return names.contains("AUTO") ? Profile::NoteDetectorDemo : Profile::DemoOnly;
                }
                continue;
            }

            if (!names.contains("autoplay") && !names.contains("dev_autoplay")) {
                continue;
            }
            if (isManager) {
                field = candidateField;
                manager = names;
            } else {
                detector = names;
            }

            if (!manager.isEmpty() && !detector.isEmpty()) {
                if (field >= 0 && manager.contains("dev_autoplay") && detector.contains("dev_autoplay") &&
                    manager.contains("devmode") && manager.contains("testmode")) {
                    return Profile::Manager;
                }
                if (manager.contains("autoplay") && detector.contains("autoplay") && detector.contains("active")) {
                    return Profile::Detector;
                }
                return Profile::ReleaseOnly;
            }
        }
        return Profile::Unknown;
    }

    bool isGameName(const QString& path)
    {
        QString name = QFileInfo(path).fileName().toLower();
        for (const auto& suffix : {".x86_64", ".arm64", ".aarch64", ".bin", ".pck"}) {
            if (name.endsWith(suffix)) {
                name.chop(qsizetype(std::strlen(suffix)));
                break;
            }
        }
        name.remove(' ').remove('_').remove('-');
        return name == "beatbanger" || name == "beatbangerdemo" || name == "beatbangerlegacy";
    }

    Profile detect(const QString& path, int& field)
    {
        field = -1;
        QFile executable(path);
        auto profile = inspect(executable, field);
        if (profile != Profile::Unknown) {
            return profile;
        }
        QFileInfo info(path);
        QDir directory = info.dir();
        if (directory.dirName() == "MacOS" && directory.exists("../Resources")) {
            directory.cd("../Resources");
        }

        const auto base = info.completeBaseName();
        const auto packs = directory.entryList({"*.pck"}, QDir::Files);
        QStringList candidates;
        for (const auto& pack : packs) {
            if (QFileInfo(pack).completeBaseName().compare(base, Qt::CaseInsensitive) == 0) {
                candidates = QStringList{pack};
                break;
            }
            if (isGameName(pack)) {
                candidates.append(pack);
            }
        }
        if (candidates.isEmpty() && directory.dirName() == "Resources" && packs.size() == 1) {
            candidates = packs;
        }
        if (candidates.size() != 1) {
            return Profile::Unknown;
        }
        field = -1;
        QFile pack(directory.filePath(candidates.first()));
        return inspect(pack, field);
    }
}
