#include "../src/core/autoplaysession.h"

#include <QCoreApplication>
#include <QProcess>
#include <cstdio>

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    if (argc != 2 || ProcessManager::findGame()) {
        std::puts("Skipping while Beat Banger is running");
        return 77;
    }
    QProcess child;
    child.start(QString::fromLocal8Bit(argv[1]), QStringList{});
    auto readLine = [&] {
        while (!child.canReadLine()) {
            if (!child.waitForReadyRead(5000)) {
                std::fprintf(stderr, "Fixture failed: %s %d\n", qPrintable(child.errorString()), child.exitCode());
                return QByteArray();
            }
        }
        return child.readLine().trimmed();
    };
    if (!child.waitForStarted(5000) || readLine() != "ready") {
        std::fprintf(stderr, "Start failed: %s\n", qPrintable(child.errorString()));
        return 1;
    }
    auto process = ProcessManager::findGame();
    if (!process || process->processId() != child.processId()) {
        std::fprintf(stderr, "Unexpected process ID\n");
        return 2;
    }
    const auto error = process->openMemory();
    if (!error.isEmpty()) {
        std::fprintf(stderr, "%s\n", qPrintable(error));
        child.closeWriteChannel();
        child.waitForFinished(5000);
#ifdef Q_OS_MACOS
        return 77;
#else
        return 3;
#endif
    }

    auto state = [&] {
        child.write("?");
        return readLine();
    };
    AutoplaySession game(*process, GameDetector::Profile::Manager, 1);
    if (state() != "0 0 0" || game.poll([] { return false; }) != AutoplaySession::State::Active || state() != "0 1 0" ||
        !game.restore() || state() != "0 0 0") {
        std::fprintf(stderr, "Autoplay or restore failed\n");
        return 4;
    }
    child.closeWriteChannel();
    if (!child.waitForFinished(5000) || process->isRunning()) {
        return 5;
    }
    std::puts("Autoplay and restore passed");
    return 0;
}
