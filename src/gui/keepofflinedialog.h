/*
 * SPDX-FileCopyrightText: 2026 Nextcloud GmbH and Nextcloud contributors
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QDialog>

class QComboBox;
class QLabel;
class QSpinBox;

namespace OCC {

class KeepOfflineDialog : public QDialog
{
    Q_OBJECT

public:
    KeepOfflineDialog(const QString &title, const QString &question, QWidget *parent = nullptr);

    [[nodiscard]] qint64 durationSeconds() const;

private:
    void updateExpiry();

    QSpinBox *_amount = nullptr;
    QComboBox *_unit = nullptr;
    QLabel *_expiry = nullptr;
};

}
