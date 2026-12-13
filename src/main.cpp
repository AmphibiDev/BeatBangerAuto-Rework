#include "core/appcontroller.h"
#include "core/memoryscanner.h"
#include "utils/updatemanager.h"

#include <QApplication>
#include <QLockFile>
#include <QDir>
#include <QTimer>
#include <cstdio>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QLockFile lock(QDir::temp().filePath("BeatBangerAuto-Rework.lock"));
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        return 2;
    }
    MemoryScanner scanner;
    UpdateManager updateManager;
    AppController controller(&scanner, &updateManager);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("scanner", &scanner);
    engine.rootContext()->setContextProperty("updateManager", &updateManager);
    engine.loadFromModule("BeatBangerAuto", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    const auto args = app.arguments();
    if (args.contains("--on")) {
        scanner.toggle();
    }
    if (args.contains("--diagnostics")) {
        QObject::connect(&scanner, &MemoryScanner::statusTextChanged, &app, [&](const QString& text) {
            std::fprintf(stderr, "%s | %s\n", qPrintable(scanner.gameVersion()), qPrintable(text));
            std::fflush(stderr);
        });
    }
    int index = args.indexOf("--seconds");
    if (index > 0) {
        int seconds = args.value(index + 1).toInt();
        if (seconds > 0 && seconds <= 86400) {
            QTimer::singleShot(seconds * 1000, &app, &QCoreApplication::quit);
        }
    }
    return app.exec();
}
