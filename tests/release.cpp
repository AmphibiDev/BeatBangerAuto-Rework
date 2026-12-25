#include "../src/utils/releaseversion.h"
#include <QJsonDocument>
#include <cstdio>

int main()
{
    auto release = [](const QString& tag, bool draft = false, bool preview = false) {
        return QJsonDocument(QJsonObject{{"tag_name", tag}, {"draft", draft}, {"prerelease", preview}}).toJson();
    };

    struct Case
    {
        QByteArray payload;
        QString local;
        QString expected;
    };

    const Case cases[] = {{release("v0.7.1"), "0.7.2", {}},
                          {release("0.7.1"), "0.7.1", {}},
                          {release("v1.0.0"), "1.0", {}},
                          {release("v0.10"), "0.9", "v0.10"},
                          {release("0.7.2"), "0.7.1", "0.7.2"},
                          {release("V1.0"), "0.9", "V1.0"},
                          {release("v2.0", true), "0.7.1", {}},
                          {release("v2.0", false, true), "0.7.1", {}},
                          {release("v2.0-rc.1"), "0.7.1", {}},
                          {release("v2.0b"), "0.7.1", {}},
                          {release("v2.0/other"), "0.7.1", {}},
                          {release("v2.0"), "bad", {}},
                          {"{}", "0.7.1", {}},
                          {"invalid", "0.7.1", {}},
                          {R"({"tag_name":"v9.1"})", "0.7.1", {}}};
    int index = 0;
    for (const auto& test : cases) {
        ++index;
        if (ReleaseVersion::newerTag(QJsonDocument::fromJson(test.payload).object(), test.local) != test.expected) {
            std::fprintf(stderr, "Failed case %d\n", index);
            return 1;
        }
    }
    std::printf("%d release checks passed\n", index);
    return 0;
}
