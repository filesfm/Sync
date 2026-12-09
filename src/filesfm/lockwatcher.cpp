#include "lockwatcher.h"
#include "filehandles.h"

#include <QDebug>

namespace {
constexpr int checkIntervalMs = 10 * 1000;
}

LockWatcher::LockWatcher(QObject *parent)
    : QObject(parent)
{
    connect(&_timer, &QTimer::timeout, this, &LockWatcher::checkFiles);
}

void LockWatcher::start()
{
    _timer.start(checkIntervalMs);
}

void LockWatcher::addPath(const QString &path)
{
    _watchedPaths.insert(path);
}

void LockWatcher::removePath(const QString &path)
{
    _watchedPaths.remove(path);

    QSet<QString> stale;
    for (const auto &file : std::as_const(_previouslyLockedFiles)) {
        if (file.startsWith(path)) {
            stale.insert(file);
        }
    }
    _previouslyLockedFiles.subtract(stale);
}

void LockWatcher::checkFiles()
{
    if (_watchedPaths.isEmpty()) {
        return;
    }

    QSet<QString> currentlyLockedFiles;
    try {
        currentlyLockedFiles = getFileHandles(_watchedPaths);
    } catch (const std::exception &e) {
        qWarning() << "Exception while getting file handles:" << e.what();
        return;
    } catch (...) {
        qWarning() << "Unknown exception while getting file handles.";
        return;
    }

    const auto newLocks = currentlyLockedFiles - _previouslyLockedFiles;
    const auto unlocked = _previouslyLockedFiles - currentlyLockedFiles;

    for (const auto &file : newLocks) {
        qWarning() << "Locked file:" << file;
        emit fileLocked(file);
    }

    for (const auto &file : unlocked) {
        emit fileUnlocked(file);
        qWarning() << "Unlocked file:" << file;
    }

    _previouslyLockedFiles = currentlyLockedFiles;
}
