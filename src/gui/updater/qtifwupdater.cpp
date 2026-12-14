#include "updater/qtifwupdater.h"

#include "config.h"
#include "configfile.h"
#include "theme.h"
#include "common/utility.h"

#include <QCoreApplication>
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
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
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

QtIfwUpdater::QtIfwUpdater(const QUrl &url)
    : OCUpdater(url)
{
}

bool QtIfwUpdater::isQtIfwInstall()
{
    return QFileInfo::exists(QCoreApplication::applicationDirPath() + QStringLiteral("/../maintenancetool"));
}

void QtIfwUpdater::versionInfoArrived(const UpdateInfo &info)
{
    qCInfo(lcUpdater) << "Version info arrived:"
                       << "Your version:" << Helper::currentVersionToInt()
                       << "Available version:" << info.version()
                       << "Available version string:" << info.versionString()
                       << "Web url:" << info.web()
                       << "Download url:" << info.downloadUrl();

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

    const auto updateDir = ConfigFile().configPath() + QStringLiteral("updates/");
    QDir().mkpath(updateDir);
    _targetFile = updateDir + QStringLiteral("files_fm_sync-") + info.version() + QStringLiteral("-x86_64.run");

    if (QFile::exists(_targetFile)) {
        setDownloadState(DownloadComplete);
        return;
    }

    auto request = QNetworkRequest(QUrl(url));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = qnam()->get(request);

    _file.reset(new QTemporaryFile(updateDir + QStringLiteral(".files_fm_sync-update.XXXXXX")));
    _file->setAutoRemove(true);
    if (!_file->open()) {
        qCWarning(lcUpdater) << "Could not create a temporary file for the installer download";
        reply->abort();
        setDownloadState(DownloadFailed);
        return;
    }

    connect(reply, &QIODevice::readyRead, this, &QtIfwUpdater::slotWriteFile);
    connect(reply, &QNetworkReply::finished, this, &QtIfwUpdater::slotDownloadFinished);
    setDownloadState(Downloading);
}

void QtIfwUpdater::slotWriteFile()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (_file->isOpen()) {
        _file->write(reply->readAll());
    }
}

void QtIfwUpdater::slotDownloadFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        qCWarning(lcUpdater) << "Installer download failed:" << reply->errorString();
        _file->remove();
        setDownloadState(DownloadFailed);
        return;
    }

    _file->close();

    const auto fail = [this](const QString &reason) {
        qCWarning(lcUpdater) << "Rejecting downloaded installer update:" << reason;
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

    _file->setAutoRemove(false);
    if (!_file->rename(_targetFile)) {
        qCWarning(lcUpdater) << "Could not move downloaded update into place:" << _file->errorString();
        _file->remove();
        setDownloadState(DownloadFailed);
        return;
    }

    markUpdateReady();
}

void QtIfwUpdater::markUpdateReady()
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

void QtIfwUpdater::wipeUpdateData()
{
    ConfigFile cfg;
    QSettings settings(cfg.configFile(), QSettings::IniFormat);
    const auto updateFileName = settings.value(updateAvailableC).toString();
    if (!updateFileName.isEmpty()) {
        QFile::remove(updateFileName);
    }
    settings.remove(updateAvailableC);
    settings.remove(updateTargetVersionC);
    settings.remove(updateTargetVersionStringC);
    settings.remove(autoUpdateAttemptedC);
}

bool QtIfwUpdater::handleStartup()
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

void QtIfwUpdater::showNoUrlDialog(const UpdateInfo &info)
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

    connect(getupdate, &QAbstractButton::clicked, this, &QtIfwUpdater::slotOpenUpdateUrl);

    layout->addWidget(bb);

    msgBox->open();
}

void QtIfwUpdater::showUpdateErrorDialog(const QString &targetVersion)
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
