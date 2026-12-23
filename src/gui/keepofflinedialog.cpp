/*
 * SPDX-FileCopyrightText: 2026 Nextcloud GmbH and Nextcloud contributors
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "keepofflinedialog.h"

#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLocale>
#include <QSpinBox>
#include <QVBoxLayout>

namespace OCC {

KeepOfflineDialog::KeepOfflineDialog(const QString &title, const QString &question, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(title);

    _amount = new QSpinBox(this);
    _amount->setRange(1, 999);
    _amount->setValue(1);

    _unit = new QComboBox(this);
    _unit->addItem(tr("hours"), 3600);
    _unit->addItem(tr("days"), 24 * 3600);
    _unit->setCurrentIndex(1);

    _expiry = new QLabel(this);

    auto form = new QFormLayout;
    form->addRow(tr("Keep offline for:"), _amount);
    form->addRow(QString(), _unit);
    form->addRow(tr("Expires:"), _expiry);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(question, this));
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(_amount, &QSpinBox::valueChanged, this, &KeepOfflineDialog::updateExpiry);
    connect(_unit, &QComboBox::currentIndexChanged, this, &KeepOfflineDialog::updateExpiry);
    updateExpiry();
}

qint64 KeepOfflineDialog::durationSeconds() const
{
    return static_cast<qint64>(_amount->value()) * _unit->currentData().toLongLong();
}

void KeepOfflineDialog::updateExpiry()
{
    const auto expiresAt = QDateTime::currentDateTime().addSecs(durationSeconds());
    _expiry->setText(QLocale().toString(expiresAt, QLocale::ShortFormat));
}

}
