#ifndef QTIFWUPDATER_H
#define QTIFWUPDATER_H

#include "updater/ocupdater.h"

#include <QScopedPointer>
#include <QTemporaryFile>

namespace OCC {

class QtIfwUpdater : public OCUpdater
{
    Q_OBJECT
public:
    explicit QtIfwUpdater(const QUrl &url);
    bool handleStartup() override;

    [[nodiscard]] static bool isQtIfwInstall();

private slots:
    void slotWriteFile();
    void slotDownloadFinished();

private:
    void versionInfoArrived(const UpdateInfo &info) override;
    void showNoUrlDialog(const UpdateInfo &info);
    void showUpdateErrorDialog(const QString &targetVersion);
    void wipeUpdateData();
    void markUpdateReady();

    QScopedPointer<QTemporaryFile> _file;
    QString _targetFile;
};

} // namespace OCC

#endif // QTIFWUPDATER_H
