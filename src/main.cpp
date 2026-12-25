#include "core/memoryscanner.h"
#include "utils/updatemanager.h"

#include <QApplication>
#include <QDir>
#include <QLockFile>
#include <QMessageBox>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTimer>
#include <cstdio>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationVersion(BEATBANGER_VERSION);

    QLockFile lock(QDir::temp().filePath("BeatBangerAuto-Rework.lock"));
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        return 2;
    }

    MemoryScanner scanner;
    UpdateManager updateManager;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("scanner", &scanner);
    engine.loadFromModule("BeatBangerAuto", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    QObject::connect(&scanner, &MemoryScanner::accessDenied, &app, [](const QString& reason) {
        auto* dialog = new QMessageBox(QMessageBox::Warning, "BeatBangerAuto", reason);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->show();
    });

    const auto args = app.arguments();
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

    if (args.contains("--on")) {
        scanner.toggle();
    }

    if (!args.contains("--offline")) {
        QTimer::singleShot(0, &updateManager, &UpdateManager::checkForUpdates);
    }

    return app.exec();
}
