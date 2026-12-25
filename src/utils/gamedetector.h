#ifndef GAMEDETECTOR_H
#define GAMEDETECTOR_H

#include <QString>

namespace GameDetector {
    enum class Profile
    {
        Unknown,
        Legacy,
        HeartDemo,
        NoteDetectorDemo,
        Detector,
        Manager,
        ReleaseOnly,
        DemoOnly,
        LegacyOnly
    };

    bool isGameName(const QString& path);
    Profile detect(const QString& path, int& field);
}

#endif
