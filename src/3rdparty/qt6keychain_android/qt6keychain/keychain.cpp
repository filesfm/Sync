#include "keychain.h"

#include <QSettings>
#include <QTimer>

namespace QKeychain {

static QString storageKey(const QString &service, const QString &key)
{
    return QStringLiteral("qkeychain_android/%1/%2").arg(service, key);
}

Job::Job(const QString &service, QObject *parent)
    : QObject(parent)
    , m_service(service)
{
    connect(this, &Job::finished, this, [this]() {
        if (m_autoDelete) {
            deleteLater();
        }
    });
}

Job::~Job() = default;

QSettings *Job::settings() const
{
    return m_settings;
}

void Job::setSettings(QSettings *settings)
{
    m_settings = settings;
}

void Job::start()
{
    QTimer::singleShot(0, this, [this]() { doStart(); });
}

QString Job::service() const
{
    return m_service;
}

Error Job::error() const
{
    return m_error;
}

QString Job::errorString() const
{
    return m_errorString;
}

bool Job::autoDelete() const
{
    return m_autoDelete;
}

void Job::setAutoDelete(bool autoDelete)
{
    m_autoDelete = autoDelete;
}

bool Job::insecureFallback() const
{
    return m_insecureFallback;
}

void Job::setInsecureFallback(bool insecureFallback)
{
    m_insecureFallback = insecureFallback;
}

QString Job::key() const
{
    return m_key;
}

void Job::setKey(const QString &key)
{
    m_key = key;
}

void Job::emitFinished()
{
    m_error = NoError;
    m_errorString.clear();
    Q_EMIT finished(this);
}

void Job::emitFinishedWithError(Error error, const QString &errorString)
{
    m_error = error;
    m_errorString = errorString;
    Q_EMIT finished(this);
}

ReadPasswordJob::ReadPasswordJob(const QString &service, QObject *parent)
    : Job(service, parent)
{
}

ReadPasswordJob::~ReadPasswordJob() = default;

QByteArray ReadPasswordJob::binaryData() const
{
    return m_data;
}

QString ReadPasswordJob::textData() const
{
    return QString::fromUtf8(m_data);
}

void ReadPasswordJob::doStart()
{
    QSettings settings;
    const auto storageKeyStr = storageKey(service(), key());
    if (!settings.contains(storageKeyStr)) {
        emitFinishedWithError(EntryNotFound, QStringLiteral("Entry not found"));
        return;
    }
    m_data = settings.value(storageKeyStr).toByteArray();
    emitFinished();
}

WritePasswordJob::WritePasswordJob(const QString &service, QObject *parent)
    : Job(service, parent)
{
}

WritePasswordJob::~WritePasswordJob() = default;

void WritePasswordJob::setBinaryData(const QByteArray &data)
{
    m_data = data;
}

void WritePasswordJob::setTextData(const QString &data)
{
    m_data = data.toUtf8();
}

void WritePasswordJob::doStart()
{
    QSettings settings;
    settings.setValue(storageKey(service(), key()), m_data);
    emitFinished();
}

DeletePasswordJob::DeletePasswordJob(const QString &service, QObject *parent)
    : Job(service, parent)
{
}

DeletePasswordJob::~DeletePasswordJob() = default;

void DeletePasswordJob::doStart()
{
    QSettings settings;
    const auto storageKeyStr = storageKey(service(), key());
    if (!settings.contains(storageKeyStr)) {
        emitFinishedWithError(EntryNotFound, QStringLiteral("Entry not found"));
        return;
    }
    settings.remove(storageKeyStr);
    emitFinished();
}

bool isAvailable()
{
    return true;
}

} // namespace QKeychain
