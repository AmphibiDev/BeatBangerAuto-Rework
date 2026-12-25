#ifndef AUTOPLAYSESSION_H
#define AUTOPLAYSESSION_H

#include "../platform/processmanager.h"
#include "../utils/gamedetector.h"

#include <QString>
#include <functional>
#include <memory>

class AutoplaySession
{
public:
    enum class State
    {
        Waiting,
        Active,
        Ambiguous,
        Error,
        Closed,
        Unsupported
    };

    AutoplaySession(ProcessManager& process, GameDetector::Profile profile, int field);
    ~AutoplaySession();
    State poll(const std::function<bool()>& cancel);
    bool restore();
    bool supported() const;
    QString version() const;

private:
    struct Data;
    std::unique_ptr<Data> m_data;
};

#endif
