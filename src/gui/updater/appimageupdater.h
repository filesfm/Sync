/*
 * Copyright (C) by Daniel Molkentin <danimo@owncloud.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
 * for more details.
 */

#ifndef APPIMAGEUPDATER_H
#define APPIMAGEUPDATER_H

#include "updater/ocupdater.h"

#include <QScopedPointer>
#include <QTemporaryDir>
#include <QTemporaryFile>

namespace OCC {

/**
 * Self-updater for the self-contained Linux AppImage and FreeBSD tarball.
 *
 * Linux: downloads the new AppImage next to the running one; on restart the
 * new AppImage is started with --update and removes the old one.
 * FreeBSD: downloads the new .tar.xz next to the bundle directory and unpacks
 * it into <bundle>.new/; on restart the bundle's launcher swaps it in.
 */
class AppImageUpdater : public OCUpdater
{
    Q_OBJECT
public:
    explicit AppImageUpdater(const QUrl &url);
    bool handleStartup() override;

private slots:
    void slotWriteFile();
    void slotDownloadFinished();

private:
    void versionInfoArrived(const UpdateInfo &info) override;
    void showNoUrlDialog(const UpdateInfo &info);
    void showUpdateErrorDialog(const QString &targetVersion);
    void wipeUpdateData();
    void markUpdateReady();
#ifdef Q_OS_FREEBSD
    void unpackTarball();
    [[nodiscard]] static QString stagedBundlePath();
#endif

    /// The running AppImage file (Linux) or bundle directory (FreeBSD).
    [[nodiscard]] static QString runningPackagePath();

    QScopedPointer<QTemporaryFile> _file;
#ifdef Q_OS_FREEBSD
    QScopedPointer<QTemporaryDir> _unpackDir;
#endif
    QString _targetFile;
};

} // namespace OCC

#endif // APPIMAGEUPDATER_H
