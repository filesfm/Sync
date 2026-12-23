/*
 * SPDX-FileCopyrightText: 2026 Nextcloud GmbH and Nextcloud contributors
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "temporarypinmanager.h"

#include "common/syncjournaldb.h"
#include "common/vfs.h"

#include <QLoggingCategory>
#include <QTimeZone>

#include <algorithm>

namespace {

Q_LOGGING_CATEGORY(lcTemporaryPin, "nextcloud.gui.temporarypin", QtInfoMsg)

bool isStrictAncestor(const QString &ancestor, const QString &path)
{
    if (ancestor == path) {
        return false;
    }
    return ancestor.isEmpty() || path.startsWith(ancestor + QLatin1Char('/'));
}

}

namespace OCC {

TemporaryPinManager::TemporaryPinManager(SyncJournalDb *journal, Vfs *vfs, Clock clock)
    : _journal(journal)
    , _vfs(vfs)
    , _clock(clock ? std::move(clock) : [] { return QDateTime::currentDateTimeUtc(); })
{
}

bool TemporaryPinManager::pin(const QString &relativePath, const QDateTime &expiresAt)
{
    const auto now = _clock();
    if (!hasEntry(relativePath)
        && _vfs->pinState(relativePath) && *_vfs->pinState(relativePath) == PinState::AlwaysLocal
        && !isCoveredByOtherActivePin(relativePath, entries(), now)) {
        qCInfo(lcTemporaryPin) << "Not creating temporary pin for permanently available item" << relativePath;
        return false;
    }

    if (!_vfs->setPinState(relativePath, PinState::AlwaysLocal)) {
        qCWarning(lcTemporaryPin) << "Could not set pin state of" << relativePath << "to always local";
        return false;
    }

    SyncJournalDb::TemporaryPinRecord record;
    record.path = relativePath.toUtf8();
    record.createdAt = now.toSecsSinceEpoch();
    record.expiresAt = expiresAt.toSecsSinceEpoch();
    record.releasing = false;
    return _journal->setTemporaryPin(record);
}

bool TemporaryPinManager::extend(const QString &relativePath, const QDateTime &expiresAt)
{
    const auto all = entries();
    const auto found = std::find_if(all.cbegin(), all.cend(), [&](const Entry &e) { return e.path == relativePath; });
    if (found == all.cend()) {
        return false;
    }

    if (found->releasing && !_vfs->setPinState(relativePath, PinState::AlwaysLocal)) {
        qCWarning(lcTemporaryPin) << "Could not set pin state of" << relativePath << "to always local";
        return false;
    }

    SyncJournalDb::TemporaryPinRecord record;
    record.path = relativePath.toUtf8();
    record.createdAt = _clock().toSecsSinceEpoch();
    record.expiresAt = expiresAt.toSecsSinceEpoch();
    record.releasing = false;
    return _journal->setTemporaryPin(record);
}

bool TemporaryPinManager::remove(const QString &relativePath)
{
    if (!_journal->deleteTemporaryPin(relativePath.toUtf8())) {
        return false;
    }
    if (!_vfs->setPinState(relativePath, PinState::Inherited)) {
        qCWarning(lcTemporaryPin) << "Could not reset pin state of" << relativePath;
        return false;
    }
    return true;
}

QVector<TemporaryPinManager::Entry> TemporaryPinManager::entries() const
{
    QVector<Entry> result;
    const auto records = _journal->temporaryPins();
    if (!records) {
        return result;
    }
    for (const auto &record : *records) {
        Entry entry;
        entry.path = QString::fromUtf8(record.path);
        entry.expiresAt = QDateTime::fromSecsSinceEpoch(record.expiresAt, QTimeZone::utc());
        entry.releasing = record.releasing;
        result.append(entry);
    }
    return result;
}

bool TemporaryPinManager::hasEntry(const QString &relativePath) const
{
    const auto all = entries();
    return std::any_of(all.cbegin(), all.cend(), [&](const Entry &e) { return e.path == relativePath; });
}

bool TemporaryPinManager::isCoveredByPermanentPin(const QString &relativePath) const
{
    const auto all = entries();
    auto ancestor = relativePath;
    while (!ancestor.isEmpty()) {
        const auto slash = ancestor.lastIndexOf(QLatin1Char('/'));
        ancestor = slash < 0 ? QString() : ancestor.left(slash);

        const auto isTemporary = std::any_of(all.cbegin(), all.cend(), [&](const Entry &e) { return e.path == ancestor; });
        if (isTemporary) {
            continue;
        }
        const auto state = _vfs->pinState(ancestor);
        if (state && *state != PinState::Inherited) {
            return *state == PinState::AlwaysLocal;
        }
    }
    const auto rootState = _vfs->pinState(QString());
    return rootState && *rootState == PinState::AlwaysLocal;
}

bool TemporaryPinManager::isCoveredByOtherActivePin(const QString &relativePath, const QVector<Entry> &all, const QDateTime &now) const
{
    return std::any_of(all.cbegin(), all.cend(), [&](const Entry &e) {
        return !e.releasing && e.expiresAt > now && isStrictAncestor(e.path, relativePath);
    });
}

bool TemporaryPinManager::processExpired()
{
    const auto now = _clock();
    const auto all = entries();
    bool changed = false;

    for (const auto &entry : all) {
        if (entry.releasing) {
            const auto availability = _vfs->availability(entry.path, Vfs::AvailabilityRecursivity::RecursiveAvailability);
            const bool released = !availability
                || *availability == VfsItemAvailability::OnlineOnly
                || *availability == VfsItemAvailability::AllDehydrated;
            if (released) {
                _journal->deleteTemporaryPin(entry.path.toUtf8());
            }
            continue;
        }

        if (entry.expiresAt > now) {
            continue;
        }

        if (isCoveredByOtherActivePin(entry.path, all, now) || isCoveredByPermanentPin(entry.path)) {
            qCInfo(lcTemporaryPin) << "Temporary pin expired but still covered, dropping record" << entry.path;
            _journal->deleteTemporaryPin(entry.path.toUtf8());
            continue;
        }

        if (!_vfs->setPinState(entry.path, PinState::OnlineOnly)) {
            qCWarning(lcTemporaryPin) << "Could not release temporary pin of" << entry.path;
            continue;
        }

        for (const auto &other : all) {
            if (!other.releasing && other.expiresAt > now && isStrictAncestor(entry.path, other.path)) {
                _vfs->setPinState(other.path, PinState::AlwaysLocal);
            }
        }

        SyncJournalDb::TemporaryPinRecord record;
        record.path = entry.path.toUtf8();
        record.createdAt = 0;
        record.expiresAt = entry.expiresAt.toSecsSinceEpoch();
        record.releasing = true;
        _journal->setTemporaryPin(record);
        qCInfo(lcTemporaryPin) << "Released temporary pin" << entry.path;
        changed = true;
    }

    return changed;
}

}
