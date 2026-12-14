#ifndef KEYCHAIN_H
#define KEYCHAIN_H

#define QKEYCHAIN_EXPORT

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QByteArray>

class QSettings;

#define QTKEYCHAIN_VERSION 0x000100

namespace QKeychain {

enum Error {
    NoError = 0,
    EntryNotFound,
    CouldNotDeleteEntry,
    AccessDeniedByUser,
    AccessDenied,
    NoBackendAvailable,
    NotImplemented,
    OtherError
};

class QKEYCHAIN_EXPORT Job : public QObject
{
    Q_OBJECT
public:
    explicit Job(const QString &service, QObject *parent = nullptr);
    ~Job() override;

    QSettings *settings() const;
    void setSettings(QSettings *settings);

    void start();

    QString service() const;

    Error error() const;
    QString errorString() const;

    bool autoDelete() const;
    void setAutoDelete(bool autoDelete);

    bool insecureFallback() const;
    void setInsecureFallback(bool insecureFallback);

    QString key() const;
    void setKey(const QString &key);

    void emitFinished();
    void emitFinishedWithError(Error, const QString &errorString);

Q_SIGNALS:
    void finished(QKeychain::Job *);

protected:
    virtual void doStart() = 0;

private:
    QString m_service;
    QString m_key;
    QSettings *m_settings = nullptr;
    Error m_error = NoError;
    QString m_errorString;
    bool m_autoDelete = true;
    bool m_insecureFallback = false;
};

class QKEYCHAIN_EXPORT ReadPasswordJob : public Job
{
    Q_OBJECT
public:
    explicit ReadPasswordJob(const QString &service, QObject *parent = nullptr);
    ~ReadPasswordJob() override;

    QByteArray binaryData() const;
    QString textData() const;

protected:
    void doStart() override;

private:
    QByteArray m_data;
};

class QKEYCHAIN_EXPORT WritePasswordJob : public Job
{
    Q_OBJECT
public:
    explicit WritePasswordJob(const QString &service, QObject *parent = nullptr);
    ~WritePasswordJob() override;

    void setBinaryData(const QByteArray &data);
    void setTextData(const QString &data);

protected:
    void doStart() override;

private:
    QByteArray m_data;
};

class QKEYCHAIN_EXPORT DeletePasswordJob : public Job
{
    Q_OBJECT
public:
    explicit DeletePasswordJob(const QString &service, QObject *parent = nullptr);
    ~DeletePasswordJob() override;

protected:
    void doStart() override;
};

QKEYCHAIN_EXPORT bool isAvailable();

} // namespace QKeychain

#endif
