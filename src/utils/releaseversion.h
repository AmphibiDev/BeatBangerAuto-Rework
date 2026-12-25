#ifndef RELEASEVERSION_H
#define RELEASEVERSION_H

#include <QJsonObject>
#include <QRegularExpression>
#include <QVersionNumber>

namespace ReleaseVersion {
    inline QVersionNumber parse(const QString& text)
    {
        static const QRegularExpression pattern(R"(\A[vV]?([0-9]+(?:\.[0-9]+){1,2})\z)");
        const auto match = pattern.match(text.trimmed());
        if (!match.hasMatch()) {
            return {};
        }

        const QString number = match.captured(1);
        qsizetype end = 0;
        const auto version = QVersionNumber::fromString(number, &end);
        return end == number.size() ? version.normalized() : QVersionNumber();
    }

    inline QString newerTag(const QJsonObject& release, const QString& installed)
    {
        if (release.value("draft").toBool(true) || release.value("prerelease").toBool(true)) {
            return {};
        }

        const QString tag = release.value("tag_name").toString().trimmed();
        const auto current = parse(installed);
        const auto latest = parse(tag);
        if (current.isNull() || latest.isNull() || latest <= current) {
            return {};
        }
        return tag;
    }
}

#endif
