#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QString>

namespace PackProfile {
enum class Profile { Unknown, Legacy, HeartDemo, NoteDetectorDemo, Detector, Manager, ReleaseOnly, DemoOnly, LegacyOnly };
Profile detect(const QString& path, int& field);
}

#endif
