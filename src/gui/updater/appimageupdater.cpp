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

#include "updater/appimageupdater.h"

#include "configfile.h"
#include "theme.h"
#include "common/utility.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSslConfiguration>
#include <QStyle>
#include <QVBoxLayout>

namespace OCC {

namespace {
const auto updateAvailableC = QStringLiteral("Updater/updateAvailable");
const auto updateTargetVersionC = QStringLiteral("Updater/updateTargetVersion");
const auto updateTargetVersionStringC = QStringLiteral("Updater/updateTargetVersionString");
const auto autoUpdateAttemptedC = QStringLiteral("Updater/autoUpdateAttempted");
const auto versionPatternC = QStringLiteral("^[0-9]+(\\.[0-9]+){0,3}$");
}

AppImageUpdater::AppImageUpdater(const QUrl &url)
    : OCUpdater(url)
{
}

QString AppImageUpdater::runningPackagePath()
{
#ifdef Q_OS_FREEBSD
    // Set by the bundle's launcher (admin/freebsd/launcher.c).
    return QString::fromLocal8Bit(qgetenv("FILES_FM_SYNC_BUNDLE"));
#else
    return QString::fromLocal8Bit(qgetenv("APPIMAGE"));
#endif
}

#ifdef Q_OS_FREEBSD
QString AppImageUpdater::stagedBundlePath()
{
    // The launcher looks for exactly this name; see admin/freebsd/launcher.c.
    return runningPackagePath() + QLatin1String(".new");
}
#endif

void AppImageUpdater::versionInfoArrived(const UpdateInfo &info)
{
    qCInfo(lcUpdater) << "Version info arrived:"
                       << "Your version:" << Helper::currentVersionToInt()
                       << "Available version:" << info.version()
                       << "Available version string:" << info.versionString()
                       << "Web url:" << info.web()
                       << "Download url:" << info.downloadUrl();

    const auto appImagePath = runningPackagePath();
    if (appImagePath.isEmpty()) {
        qCWarning(lcUpdater) << "Not running from an AppImage or bundle, skipping self-update";
        setDownloadState(UpToDate);
        return;
    }

    if (info.version().isEmpty()) {
        setDownloadState(UpToDate);
        return;
    }

    static const QRegularExpression versionPattern(versionPatternC);
    if (!versionPattern.match(info.version()).hasMatch()) {
        qCWarning(lcUpdater) << "Update feed returned a malformed version string, ignoring:" << info.version();
        setDownloadState(UpToDate);
        return;
    }

    if (Helper::currentVersionToInt() >= Helper::stringVersionToInt(info.version())) {
        qCInfo(lcUpdater) << "Client is on latest version!";
        setDownloadState(UpToDate);
        return;
    }

    const auto url = info.downloadUrl();
    if (url.isEmpty()) {
        showNoUrlDialog(info);
        return;
    }

    const QFileInfo appImageInfo(appImagePath);
#ifdef Q_OS_FREEBSD
    if (!QFileInfo(appImageInfo.absolutePath()).isWritable()) {
        qCWarning(lcUpdater) << "Bundle location is not writable, can only notify about the update";
        showNoUrlDialog(info);
        return;
    }
    _targetFile = appImageInfo.absolutePath() + QLatin1String("/files_fm_sync-") + info.version() + QLatin1String("-freebsd.tar.xz");

    if (QFile::exists(_targetFile)) {
        if (QFile::exists(stagedBundlePath() + QLatin1String("/.complete"))) {
            setDownloadState(DownloadComplete);
        } else {
            unpackTarball();
        }
        return;
    }
#else
    _targetFile = appImageInfo.absolutePath() + QLatin1String("/files_fm_sync-") + info.versionString() + QLatin1String(".AppImage");

    if (QFile::exists(_targetFile)) {
        setDownloadState(DownloadComplete);
        return;
    }
#endif

    auto request = QNetworkRequest(QUrl(url));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    auto sslConfig = QSslConfiguration::defaultConfiguration();
    sslConfig.setBackendConfigurationOption(QByteArrayLiteral("Groups"), QByteArrayLiteral("X25519MLKEM768:SecP256r1MLKEM768:DEFAULT"));
    request.setSslConfiguration(sslConfig);
    QNetworkReply *reply = qnam()->get(request);

    _file.reset(new QTemporaryFile(appImageInfo.absolutePath() + QLatin1String("/.files_fm_sync-update.XXXXXX")));
    _file->setAutoRemove(true);
    if (!_file->open()) {
        qCWarning(lcUpdater) << "Could not create a temporary file for the AppImage download";
        reply->abort();
        setDownloadState(DownloadFailed);
        return;
    }

    connect(reply, &QIODevice::readyRead, this, &AppImageUpdater::slotWriteFile);
    connect(reply, &QNetworkReply::finished, this, &AppImageUpdater::slotDownloadFinished);
    setDownloadState(Downloading);
}

void AppImageUpdater::slotWriteFile()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (_file->isOpen()) {
        _file->write(reply->readAll());
    }
}

void AppImageUpdater::slotDownloadFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        qCWarning(lcUpdater) << "AppImage download failed:" << reply->errorString();
        _file->remove();
        setDownloadState(DownloadFailed);
        return;
    }

    _file->close();

    const auto fail = [this](const QString &reason) {
        qCWarning(lcUpdater) << "Rejecting downloaded AppImage update:" << reason;
        _file->remove();
        setDownloadState(DownloadFailed);
    };

    const auto fileSize = QFileInfo(_file->fileName()).size();
    if (fileSize <= 0) {
        fail(QStringLiteral("empty download"));
        return;
    }

    const auto contentLength = reply->header(QNetworkRequest::ContentLengthHeader);
    if (contentLength.isValid() && contentLength.toLongLong() != fileSize) {
        fail(QStringLiteral("size mismatch (truncated download)"));
        return;
    }

    QFile downloaded(_file->fileName());
    if (!downloaded.open(QIODevice::ReadOnly)) {
        fail(QStringLiteral("could not reopen downloaded file"));
        return;
    }

#ifdef Q_OS_FREEBSD
    if (downloaded.read(6) != QByteArrayLiteral("\xfd""7zXZ\x00")) {
        downloaded.close();
        fail(QStringLiteral("not an xz archive"));
        return;
    }
    downloaded.close();
#else
    if (downloaded.read(4) != QByteArrayLiteral("\x7f""ELF")) {
        downloaded.close();
        fail(QStringLiteral("not an ELF binary"));
        return;
    }
    downloaded.close();

    if (!_file->setPermissions(_file->permissions() | QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther)) {
        fail(QStringLiteral("could not make the downloaded file executable"));
        return;
    }
#endif

    _file->setAutoRemove(false);
    if (!_file->rename(_targetFile)) {
        qCWarning(lcUpdater) << "Could not move downloaded update into place:" << _file->errorString();
        _file->remove();
        setDownloadState(DownloadFailed);
        return;
    }

#ifdef Q_OS_FREEBSD
    unpackTarball();
#else
    markUpdateReady();
#endif
}

void AppImageUpdater::markUpdateReady()
{
    ConfigFile cfg;
    QSettings settings(cfg.configFile(), QSettings::IniFormat);

    QFile oldTargetFile(settings.value(updateAvailableC).toString());
    if (oldTargetFile.fileName() != _targetFile && oldTargetFile.exists()) {
        oldTargetFile.remove();
    }

    qCInfo(lcUpdater) << "Downloaded and verified update to" << _targetFile;
    settings.setValue(updateTargetVersionC, updateInfo().version());
    settings.setValue(updateTargetVersionStringC, updateInfo().versionString());
    settings.setValue(updateAvailableC, _targetFile);
    setDownloadState(DownloadComplete);
}

#ifdef Q_OS_FREEBSD
void AppImageUpdater::unpackTarball()
{
    // Unpack next to the bundle (same filesystem, so the final rename is
    // atomic) into a scratch directory, and only rename it to <bundle>.new
    // once it is complete and looks like a bundle.
    const auto parentDir = QFileInfo(runningPackagePath()).absolutePath();
    _unpackDir.reset(new QTemporaryDir(parentDir + QLatin1String("/.files_fm_sync-unpack.XXXXXX")));
    if (!_unpackDir->isValid()) {
        qCWarning(lcUpdater) << "Could not create a directory to unpack the update:" << _unpackDir->errorString();
        setDownloadState(DownloadFailed);
        return;
    }

    auto *tar = new QProcess(this);
    tar->setProgram(QStringLiteral("/usr/bin/tar"));
    tar->setArguments({QStringLiteral("-xJf"), _targetFile, QStringLiteral("-C"), _unpackDir->path()});
    connect(tar, &QProcess::finished, this, [this, tar](int exitCode, QProcess::ExitStatus exitStatus) {
        tar->deleteLater();

        const auto fail = [this](const QString &reason) {
            qCWarning(lcUpdater) << "Rejecting downloaded FreeBSD update:" << reason;
            QFile::remove(_targetFile);
            _unpackDir.reset();
            setDownloadState(DownloadFailed);
        };

        if (exitStatus != QProcess::NormalExit || exitCode != 0) {
            fail(QStringLiteral("tar failed: ") + QString::fromLocal8Bit(tar->readAllStandardError()));
            return;
        }

        // The archive holds one top-level directory: files_fm_sync-<ver>-freebsd<abi>-<arch>.
        const auto entries = QDir(_unpackDir->path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        if (entries.size() != 1) {
            fail(QStringLiteral("unexpected archive layout"));
            return;
        }
        const auto unpacked = _unpackDir->path() + QLatin1Char('/') + entries.first();
        if (!QFileInfo(unpacked + QLatin1String("/files_fm_sync")).isExecutable()
            || !QFileInfo(unpacked + QLatin1String("/bin/files_fm_sync")).isExecutable()) {
            fail(QStringLiteral("archive is not a Files.fm Sync bundle"));
            return;
        }

        const auto staged = stagedBundlePath();
        QDir(staged).removeRecursively();
        if (!QDir().rename(unpacked, staged)) {
            fail(QStringLiteral("could not move the unpacked update to ") + staged);
            return;
        }
        _unpackDir.reset();

        // Written last: the launcher only swaps in a bundle that has it.
        QFile marker(staged + QLatin1String("/.complete"));
        if (!marker.open(QIODevice::WriteOnly)) {
            QDir(staged).removeRecursively();
            fail(QStringLiteral("could not mark the update complete"));
            return;
        }
        marker.close();

        markUpdateReady();
    });
    tar->start();
}
#endif

void AppImageUpdater::wipeUpdateData()
{
    ConfigFile cfg;
    QSettings settings(cfg.configFile(), QSettings::IniFormat);
    const auto updateFileName = settings.value(updateAvailableC).toString();
    if (!updateFileName.isEmpty() && updateFileName != runningPackagePath()) {
        QFile::remove(updateFileName);
    }
#ifdef Q_OS_FREEBSD
    if (!runningPackagePath().isEmpty()) {
        QDir(stagedBundlePath()).removeRecursively();
    }
#endif
    settings.remove(updateAvailableC);
    settings.remove(updateTargetVersionC);
    settings.remove(updateTargetVersionStringC);
    settings.remove(autoUpdateAttemptedC);
}

bool AppImageUpdater::handleStartup()
{
    ConfigFile cfg;
    QSettings settings(cfg.configFile(), QSettings::IniFormat);

    if (cfg.skipUpdateCheck() || !cfg.autoUpdateCheck()) {
        qCInfo(lcUpdater) << "Skipping installation of update due to config settings";
        return false;
    }

    const auto updateFileName = settings.value(updateAvailableC).toString();
    if (!updateFileName.isEmpty() && QFile::exists(updateFileName)) {
        qCInfo(lcUpdater) << "An updater file is available";
        if (updateSucceeded()) {
            // Already running the target version, whether through our own
            // restart or because the user installed it by hand.
            qCInfo(lcUpdater) << "Already updated to" << settings.value(updateTargetVersionC).toString();
            wipeUpdateData();
            return false;
        }
        if (settings.value(autoUpdateAttemptedC, false).toBool()) {
            qCInfo(lcUpdater) << "The requested update attempt has failed" << settings.value(updateTargetVersionC).toString();
            showUpdateErrorDialog(settings.value(updateTargetVersionStringC).toString());
            return false;
        }
        qCInfo(lcUpdater) << "Triggering an update";
        return performUpdate();
    }
    return false;
}

void AppImageUpdater::showNoUrlDialog(const UpdateInfo &info)
{
    auto *msgBox = new QDialog;
    msgBox->setAttribute(Qt::WA_DeleteOnClose);
    msgBox->setWindowFlags(msgBox->windowFlags() & ~Qt::WindowContextHelpButtonHint);

    QIcon infoIcon = msgBox->style()->standardIcon(QStyle::SP_MessageBoxInformation);
    int iconSize = msgBox->style()->pixelMetric(QStyle::PM_MessageBoxIconSize);

    msgBox->setWindowIcon(infoIcon);

    auto *layout = new QVBoxLayout(msgBox);
    auto *hlayout = new QHBoxLayout;
    layout->addLayout(hlayout);

    msgBox->setWindowTitle(tr("New Version Available"));

    auto *ico = new QLabel;
    ico->setFixedSize(iconSize, iconSize);
    ico->setPixmap(infoIcon.pixmap(iconSize));
    auto *lbl = new QLabel;
    QString txt = tr("<p>A new version of the %1 Client is available.</p>"
                      "<p><b>%2</b> is available for download. The installed version is %3.</p>")
                      .arg(Utility::escape(Theme::instance()->appNameGUI()),
                          Utility::escape(info.versionString()), Utility::escape(clientVersion()));

    lbl->setText(txt);
    lbl->setTextFormat(Qt::RichText);
    lbl->setWordWrap(true);

    hlayout->addWidget(ico);
    hlayout->addWidget(lbl);

    auto *bb = new QDialogButtonBox;
    QPushButton *reject = bb->addButton(tr("Skip this time"), QDialogButtonBox::AcceptRole);
    QPushButton *getupdate = bb->addButton(tr("Get update"), QDialogButtonBox::AcceptRole);

    connect(reject, &QAbstractButton::clicked, msgBox, &QDialog::reject);
    connect(getupdate, &QAbstractButton::clicked, msgBox, &QDialog::accept);

    connect(getupdate, &QAbstractButton::clicked, this, &AppImageUpdater::slotOpenUpdateUrl);

    layout->addWidget(bb);

    msgBox->open();
}

void AppImageUpdater::showUpdateErrorDialog(const QString &targetVersion)
{
    auto msgBox = new QDialog;
    msgBox->setAttribute(Qt::WA_DeleteOnClose);
    msgBox->setWindowFlags(msgBox->windowFlags() & ~Qt::WindowContextHelpButtonHint);

    QIcon infoIcon = msgBox->style()->standardIcon(QStyle::SP_MessageBoxInformation);
    int iconSize = msgBox->style()->pixelMetric(QStyle::PM_MessageBoxIconSize);

    msgBox->setWindowIcon(infoIcon);

    auto layout = new QVBoxLayout(msgBox);
    auto hlayout = new QHBoxLayout;
    layout->addLayout(hlayout);

    msgBox->setWindowTitle(tr("Update Failed"));

    auto ico = new QLabel;
    ico->setFixedSize(iconSize, iconSize);
    ico->setPixmap(infoIcon.pixmap(iconSize));
    auto lbl = new QLabel;
    QString txt = tr("<p>A new version of the %1 Client is available but the updating process failed.</p>"
                      "<p><b>%2</b> has been downloaded. The installed version is %3. If you confirm restart and update, the client will restart to complete the installation.</p>")
                      .arg(Utility::escape(Theme::instance()->appNameGUI()),
                          Utility::escape(targetVersion), Utility::escape(clientVersion()));

    lbl->setText(txt);
    lbl->setTextFormat(Qt::RichText);
    lbl->setWordWrap(true);

    hlayout->addWidget(ico);
    hlayout->addWidget(lbl);

    auto bb = new QDialogButtonBox;
    auto askagain = bb->addButton(tr("Ask again later"), QDialogButtonBox::ResetRole);
    auto retry = bb->addButton(tr("Restart and update"), QDialogButtonBox::AcceptRole);
    auto getupdate = bb->addButton(tr("Update manually"), QDialogButtonBox::AcceptRole);

    connect(askagain, &QAbstractButton::clicked, msgBox, &QDialog::reject);
    connect(retry, &QAbstractButton::clicked, msgBox, &QDialog::accept);
    connect(getupdate, &QAbstractButton::clicked, msgBox, &QDialog::accept);

    connect(retry, &QAbstractButton::clicked, this, [this]() {
        slotStartInstaller();
    });
    connect(getupdate, &QAbstractButton::clicked, this, [this]() {
        slotOpenUpdateUrl();
    });

    layout->addWidget(bb);

    msgBox->open();
}

} // namespace OCC
