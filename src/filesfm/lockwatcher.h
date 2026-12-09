#ifndef LOCKWATCHER_H
#define LOCKWATCHER_H

#include <QObject>
#include <QSet>
#include <QString>
#include <QTimer>

class LockWatcher : public QObject
{
    Q_OBJECT
public:
    explicit LockWatcher(QObject *parent = nullptr);

public slots:
    void start();
    void addPath(const QString &path);
    void removePath(const QString &path);

signals:
    void fileLocked(const QString &path);
    void fileUnlocked(const QString &path);

private slots:
    void checkFiles();

private:
    QSet<QString> _watchedPaths;
    QSet<QString> _previouslyLockedFiles;
    QTimer _timer;
};

#endif // LOCKWATCHER_H
