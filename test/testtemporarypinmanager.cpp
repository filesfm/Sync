/*
 * SPDX-FileCopyrightText: 2026 Nextcloud GmbH and Nextcloud contributors
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <QtTest>
#include <QTemporaryDir>
#include <QMap>
#include <QSet>
#include <QTimeZone>

#include "common/syncjournaldb.h"
#include "common/vfs.h"
#include "libsync/temporarypinmanager.h"

using namespace OCC;

namespace {

class FakePinVfs : public VfsOff
{
public:
    Optional<PinState> pinState(const QString &folderPath) override
    {
        return _pins.value(folderPath, PinState::Inherited);
    }

    bool setPinState(const QString &folderPath, PinState state) override
    {
        _pins[folderPath] = state;
        return true;
    }

    AvailabilityResult availability(const QString &folderPath, const AvailabilityRecursivity) override
    {
        if (_hydrated.contains(folderPath)) {
            return VfsItemAvailability::AlwaysLocal;
        }
        return VfsItemAvailability::OnlineOnly;
    }

    void setHydrated(const QString &folderPath, bool hydrated)
    {
        if (hydrated) {
            _hydrated.insert(folderPath);
        } else {
            _hydrated.remove(folderPath);
        }
    }

    QMap<QString, PinState> _pins;
    QSet<QString> _hydrated;
};

}

class TestTemporaryPinManager : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> _dir;
    QDateTime _now = QDateTime::fromSecsSinceEpoch(1'800'000'000, QTimeZone::utc());
    std::unique_ptr<SyncJournalDb> _db;
    FakePinVfs _vfs;

    std::unique_ptr<TemporaryPinManager> manager()
    {
        return std::make_unique<TemporaryPinManager>(_db.get(), &_vfs, [this] { return _now; });
    }

private Q_SLOTS:
    void init()
    {
        _dir = std::make_unique<QTemporaryDir>();
        QVERIFY(_dir->isValid());
        _db = std::make_unique<SyncJournalDb>(_dir->filePath(QStringLiteral("journal.db")));
        _vfs._pins.clear();
        _vfs._hydrated.clear();
        _now = QDateTime::fromSecsSinceEpoch(1'800'000'000, QTimeZone::utc());
    }

    void cleanup()
    {
        _db.reset();
    }

    void pinCreatesEntryAndAlwaysLocal()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(3600)));
        QVERIFY(pins->hasEntry(QStringLiteral("project")));
        QCOMPARE(_vfs._pins.value(QStringLiteral("project")), PinState::AlwaysLocal);
        QCOMPARE(pins->entries().size(), 1);
    }

    void noReleaseBeforeExpiry()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(3600)));
        _now = _now.addSecs(3599);
        QVERIFY(!pins->processExpired());
        QCOMPARE(_vfs._pins.value(QStringLiteral("project")), PinState::AlwaysLocal);
        QVERIFY(!pins->entries().first().releasing);
    }

    void expiryReleasesToOnlineOnly()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(3600)));
        _now = _now.addSecs(3600);
        _vfs.setHydrated(QStringLiteral("project"), true);
        QVERIFY(pins->processExpired());
        QCOMPARE(_vfs._pins.value(QStringLiteral("project")), PinState::OnlineOnly);
        QVERIFY(pins->entries().first().releasing);
    }

    void releasingEntryIsDroppedOnceDehydrated()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(60)));
        _now = _now.addSecs(60);
        _vfs.setHydrated(QStringLiteral("project"), true);
        QVERIFY(pins->processExpired());
        QVERIFY(pins->hasEntry(QStringLiteral("project")));

        _vfs.setHydrated(QStringLiteral("project"), false);
        QVERIFY(!pins->processExpired());
        QVERIFY(!pins->hasEntry(QStringLiteral("project")));
    }

    void extendKeepsPinAlive()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(3600)));
        QVERIFY(pins->extend(QStringLiteral("project"), _now.addSecs(7 * 86400)));
        _now = _now.addSecs(3600);
        QVERIFY(!pins->processExpired());
        QCOMPARE(_vfs._pins.value(QStringLiteral("project")), PinState::AlwaysLocal);
        QCOMPARE(pins->entries().first().expiresAt, _now.addSecs(7 * 86400 - 3600));
    }

    void extendAfterReleaseRestoresAlwaysLocal()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(60)));
        _now = _now.addSecs(60);
        _vfs.setHydrated(QStringLiteral("project"), true);
        QVERIFY(pins->processExpired());
        QVERIFY(pins->extend(QStringLiteral("project"), _now.addSecs(3600)));
        QCOMPARE(_vfs._pins.value(QStringLiteral("project")), PinState::AlwaysLocal);
        QVERIFY(!pins->entries().first().releasing);
    }

    void removeEndsPinAndResetsState()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(3600)));
        QVERIFY(pins->remove(QStringLiteral("project")));
        QVERIFY(!pins->hasEntry(QStringLiteral("project")));
        QCOMPARE(_vfs._pins.value(QStringLiteral("project")), PinState::Inherited);
    }

    void activeAncestorPinKeepsChildLocal()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(7 * 86400)));
        QVERIFY(pins->pin(QStringLiteral("project/notes.txt"), _now.addSecs(3600)));
        _now = _now.addSecs(3600);
        QVERIFY(!pins->processExpired());
        QVERIFY(!pins->hasEntry(QStringLiteral("project/notes.txt")));
        QVERIFY(pins->hasEntry(QStringLiteral("project")));
        QCOMPARE(_vfs._pins.value(QStringLiteral("project")), PinState::AlwaysLocal);
    }

    void expiringFolderKeepsActiveChildPin()
    {
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(3600)));
        QVERIFY(pins->pin(QStringLiteral("project/notes.txt"), _now.addSecs(7 * 86400)));
        _now = _now.addSecs(3600);
        QVERIFY(pins->processExpired());
        QCOMPARE(_vfs._pins.value(QStringLiteral("project")), PinState::OnlineOnly);
        QCOMPARE(_vfs._pins.value(QStringLiteral("project/notes.txt")), PinState::AlwaysLocal);
    }

    void permanentPinAboveIsNotReleased()
    {
        _vfs._pins.insert(QString(), PinState::AlwaysLocal);
        auto pins = manager();
        QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(60)));
        _now = _now.addSecs(60);
        QVERIFY(!pins->processExpired());
        QVERIFY(!pins->hasEntry(QStringLiteral("project")));
    }

    void refusesToPinPermanentlyAvailableItem()
    {
        _vfs._pins.insert(QStringLiteral("docs"), PinState::AlwaysLocal);
        auto pins = manager();
        QVERIFY(!pins->pin(QStringLiteral("docs"), _now.addSecs(60)));
        QVERIFY(!pins->hasEntry(QStringLiteral("docs")));
    }

    void recordsSurviveReopeningJournal()
    {
        {
            auto pins = manager();
            QVERIFY(pins->pin(QStringLiteral("project"), _now.addSecs(3600)));
        }
        _db.reset();
        _db = std::make_unique<SyncJournalDb>(_dir->filePath(QStringLiteral("journal.db")));
        auto pins = manager();
        QVERIFY(pins->hasEntry(QStringLiteral("project")));
        QCOMPARE(pins->entries().first().expiresAt, _now.addSecs(3600));
    }
};

QTEST_GUILESS_MAIN(TestTemporaryPinManager)
#include "testtemporarypinmanager.moc"
