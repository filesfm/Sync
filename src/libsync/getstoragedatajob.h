/*
 * SPDX-FileCopyrightText: 2026 files.fm
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef GETSTORAGEDATAJOB_H
#define GETSTORAGEDATAJOB_H

#include "abstractnetworkjob.h"

namespace OCC {

class OWNCLOUDSYNC_EXPORT GetStorageDataJob : public AbstractNetworkJob
{
    Q_OBJECT

public:
    explicit GetStorageDataJob(const AccountPtr account, QObject *parent = nullptr);

    void start() override;

Q_SIGNALS:
    void storageDataReceived(qint64 usedBytes, qint64 quotaBytes);
    void storageDataError(const QString &errorString);

private:
    bool finished() override;
};

}

#endif // GETSTORAGEDATAJOB_H
