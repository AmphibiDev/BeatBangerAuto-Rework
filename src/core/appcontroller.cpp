#include "appcontroller.h"

AppController::AppController(MemoryScanner* scanner, UpdateManager* updateManager, QObject* parent)
    : QObject(parent)
    , m_scanner(scanner)
    , m_updateManager(updateManager)
    , m_isUpdating(false)
{
    setupConnections();
}

void AppController::setupConnections()
{
    connect(m_scanner, &MemoryScanner::updateCheckStarted, this, &AppController::onUpdateCheckRequested);
    connect(m_updateManager, &UpdateManager::updateCheckFinished, this, &AppController::handleUpdateFinished);
}

void AppController::onUpdateCheckRequested()
{
    if (m_isUpdating) {
        return;
    }
    m_isUpdating = true;
    m_updateManager->checkForUpdates();
}

void AppController::handleUpdateFinished()
{
    m_isUpdating = false;
    m_scanner->onUpdateDone();
}
