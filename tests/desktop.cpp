#include "../src/utils/gamedetector.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <cstdio>

QByteArray legacyPack()
{
    QByteArray script("GDSC");
    QDataStream code(&script, QIODevice::Append);
    code.setByteOrder(QDataStream::LittleEndian);
    code << quint32(0) << quint32(4) << quint64(0) << quint32(0);
    for (QByteArray word : {"Game", "auto_note", "check_note", "autoplay"}) {
        code << quint32(word.size());
        for (char value : word) {
            code << quint8(value ^ 0xb6);
        }
    }

    QByteArray pack("GDPC");
    QDataStream stream(&pack, QIODevice::Append);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << quint32(1);
    stream.writeRawData(QByteArray(76, '\0').constData(), 76);
    const QByteArray name = "res://NoteDetector.gdc";
    stream << quint32(1) << quint32(name.size());
    stream.writeRawData(name.constData(), name.size());
    stream << quint64(pack.size() + 32) << quint64(script.size()) << quint64(0) << quint64(0);
    pack.append(script);
    return pack;
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir temp;
    if (!temp.isValid()) {
        return 1;
    }

    struct Case
    {
        QString executable;
        QString pack;
    };

    const Case cases[] = {
        {"linux/BeatBanger.x86_64", "linux/BeatBanger.pck"},
        {"linux-arm/Beat_Banger.arm64", "linux-arm/Beat Banger.pck"},
        {"linux-aarch64/BeatBanger.aarch64", "linux-aarch64/BeatBanger.pck"},
        {"Beat Banger.app/Contents/MacOS/Beat Banger", "Beat Banger.app/Contents/Resources/Beat Banger.pck"},
        {"demo.app/Contents/MacOS/Beat Banger Demo", "demo.app/Contents/Resources/game.pck"}};

    for (const auto& test : cases) {
        const auto path = temp.filePath(test.executable);
        QFile pack(temp.filePath(test.pack));
        QDir().mkpath(QFileInfo(path).absolutePath());
        QDir().mkpath(QFileInfo(pack).absolutePath());
        if (!GameDetector::isGameName(path) || !pack.open(QIODevice::WriteOnly)) {
            return 2;
        }
        const auto data = legacyPack();
        if (pack.write(data) != data.size()) {
            return 3;
        }
        pack.close();
        int field = 0;
        if (GameDetector::detect(path, field) != GameDetector::Profile::Legacy || field != -1) {
            std::fprintf(stderr, "Pack detection failed for %s\n", qPrintable(path));
            return 4;
        }
    }

    if (GameDetector::isGameName("BeatBangerAuto") || GameDetector::isGameName("AnotherGame.x86_64")) {
        return 5;
    }
    std::puts("Desktop path checks passed");
    return 0;
}
