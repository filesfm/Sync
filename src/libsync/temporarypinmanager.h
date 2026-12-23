/*
 * SPDX-FileCopyrightText: 2026 Nextcloud GmbH and Nextcloud contributors
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "ocsynclib.h"

#include <QDateTime>
#include <QString>
#include <QVector>

#include <functional>

namespace OCC {

class SyncJournalDb;
class Vfs;

class OCSYNC_EXPORT TemporaryPinManager
{
public:
    struct Entry
    {
        QString path;
        QDateTime expiresAt;
        bool releasing = false;
    };

    using Clock = std::function<QDateTime()>;

    TemporaryPinManager(SyncJournalDb *journal, Vfs *vfs, Clock clock = {});

    [[nodiscard]] bool pin(const QString &relativePath, const QDateTime &expiresAt);
    [[nodiscard]] bool extend(const QString &relativePath, const QDateTime &expiresAt);
    [[nodiscard]] bool remove(const QString &relativePath);

    [[nodiscard]] QVector<Entry> entries() const;
    [[nodiscard]] bool hasEntry(const QString &relativePath) const;

    /** Releases pins whose time is up and finishes releases that have completed.
     *
     * Returns true when a pin state was changed, so that the caller schedules a sync.
     */
    bool processExpired();

private:
    [[nodiscard]] bool isCoveredByPermanentPin(const QString &relativePath) const;
    [[nodiscard]] bool isCoveredByOtherActivePin(const QString &relativePath, const QVector<Entry> &all, const QDateTime &now) const;

    SyncJournalDb *_journal;
    Vfs *_vfs;
    Clock _clock;
};

}
