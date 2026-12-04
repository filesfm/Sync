/*
 * SPDX-FileCopyrightText: 2026 files.fm
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "getstoragedatajob.h"

#include "account.h"
#include "creds/httpcredentials.h"
#include "creds/abstractcredentials.h"

#include <QLoggingCategory>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>

namespace OCC {

Q_LOGGING_CATEGORY(lcGetStorageDataJob, "nextcloud.sync.networkjob.getstoragedata", QtInfoMsg)

namespace {
    // The API reports sizes in MB; it does not document whether that is
    // decimal (1000^2) or binary (1024^2) megabytes. Binary megabytes are
    // used here to match Utility::octetsToString's binary GB/TB display,
    // which is what the rest of this client uses for quota figures.
    constexpr qint64 bytesPerMb = 1024LL * 1024LL;
}

GetStorageDataJob::GetStorageDataJob(const AccountPtr account, QObject *parent)
    : AbstractNetworkJob(account, QString(), parent)
{
}

void GetStorageDataJob::start()
{
    QNetworkRequest request;
    // Prevent Basic Auth and use the appPassword/user_access_token instead
    request.setAttribute(HttpCredentials::DontAddCredentialsAttribute, true);

    QUrl url(QStringLiteral("https://api.files.fm/api/get_storage_data.php"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("user"), _account->credentials()->user());
    query.addQueryItem(QStringLiteral("user_access_token"), _account->credentials()->password());
    url.setQuery(query);
    sendRequest("GET", url, request);

    AbstractNetworkJob::start();
}

bool GetStorageDataJob::finished()
{
    if (reply()->error() != QNetworkReply::NoError) {
        qCWarning(lcGetStorageDataJob) << "GetStorageDataJob failed:" << reply()->errorString();
        Q_EMIT storageDataError(reply()->errorString());
        return true;
    }

    QJsonParseError parseError;
    const auto doc = QJsonDocument::fromJson(reply()->readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        qCWarning(lcGetStorageDataJob) << "Failed to parse JSON response:" << parseError.errorString();
        Q_EMIT storageDataError(parseError.errorString());
        return true;
    }

    const auto root = doc.object();
    if (!root.value(QStringLiteral("success")).toBool()) {
        const auto message = root.value(QStringLiteral("message")).toString();
        qCWarning(lcGetStorageDataJob) << "GetStorageDataJob returned failure:" << message;
        Q_EMIT storageDataError(message);
        return true;
    }

    const auto data = root.value(QStringLiteral("data")).toObject();
    const auto usedMb = data.value(QStringLiteral("used_mb")).toVariant().toDouble();
    const auto quotaMb = data.value(QStringLiteral("quota_mb")).toVariant().toDouble();

    const auto usedBytes = static_cast<qint64>(usedMb * bytesPerMb);
    const auto quotaBytes = static_cast<qint64>(quotaMb * bytesPerMb);

    Q_EMIT storageDataReceived(usedBytes, quotaBytes);
    return true;
}

}
