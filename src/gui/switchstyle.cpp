/*
 * Copyright (C) by Nextcloud GmbH
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
 * for more details.
 */

#include "switchstyle.h"

#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPushButton>
#include <QStyleOptionButton>
#include <QStyleOptionSpinBox>

#include "theme.h"

namespace OCC {

namespace {
    constexpr int switchWidth = 36;
    constexpr int switchHeight = 20;
    constexpr qreal switchMargin = 2.0;
}

int SwitchStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    switch (metric) {
    case PM_IndicatorWidth:
        return switchWidth;
    case PM_IndicatorHeight:
        return switchHeight;
    default:
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

void SwitchStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    if (element == PE_IndicatorCheckBox) {
        if (const auto *buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option);
            buttonOption && !(buttonOption->state & State_NoChange)) {
            drawSwitch(buttonOption, painter);
            return;
        }
    }

    if (element == PE_PanelButtonCommand) {
        if (const auto *buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option);
            buttonOption && !(buttonOption->features & QStyleOptionButton::Flat)
            && (qobject_cast<const QPushButton *>(widget) || qobject_cast<const QAbstractItemView *>(widget))) {
            drawButtonPanel(buttonOption, painter);
            return;
        }
    }

    if (element == PE_IndicatorRadioButton) {
        if (const auto *buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            drawRadioButton(buttonOption, painter);
            return;
        }
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void SwitchStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    if (control == CC_SpinBox) {
        if (const auto *spinBoxOption = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
            spinBoxOption && spinBoxOption->buttonSymbols == QAbstractSpinBox::UpDownArrows
            && qobject_cast<const QAbstractSpinBox *>(widget)) {
            drawSpinBox(spinBoxOption, painter, widget);
            return;
        }
    }

    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

void SwitchStyle::drawSwitch(const QStyleOptionButton *option, QPainter *painter) const
{
    const QRectF rect(option->rect);
    if (rect.width() < switchHeight || rect.height() < 4.0) {
        return;
    }

    const auto checked = option->state & State_On;
    const auto enabled = option->state & State_Enabled;
    const auto hovered = enabled && (option->state & State_MouseOver);
    const auto pressed = enabled && (option->state & State_Sunken);
    const auto focused = enabled && (option->state & State_HasFocus);
    const auto dark = Theme::isDarkColor(option->palette.color(QPalette::Window));

    QColor trackColor = checked ? Theme::defaultColor() : (dark ? QColor(90, 90, 90) : QColor(205, 205, 205));
    QColor borderColor = dark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 20);

    if (pressed) {
        trackColor = trackColor.darker(112);
    } else if (hovered) {
        trackColor = checked ? trackColor.lighter(110) : trackColor.darker(108);
    }

    if (!enabled) {
        trackColor.setAlpha(100);
        borderColor.setAlpha(10);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const auto radius = rect.height() / 2.0;

    if (focused) {
        const auto focusRect = rect.adjusted(-2.0, -2.0, 2.0, 2.0);
        QColor focusColor = option->palette.color(QPalette::Highlight);
        focusColor.setAlpha(140);
        painter->setPen(QPen(focusColor, 1.5));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(focusRect, focusRect.height() / 2.0, focusRect.height() / 2.0);
    }

    painter->setPen(QPen(borderColor, 1.0));
    painter->setBrush(trackColor);
    painter->drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    const auto thumbDiameter = rect.height() - switchMargin * 2;
    const auto rtl = option->direction == Qt::RightToLeft;
    const auto thumbOn = rtl ? !checked : checked;
    const auto thumbX = thumbOn ? rect.right() - switchMargin - thumbDiameter : rect.left() + switchMargin;
    const QRectF thumbRect(thumbX, rect.top() + switchMargin, thumbDiameter, thumbDiameter);

    QColor shadowColor(0, 0, 0, enabled ? 45 : 20);
    painter->setPen(Qt::NoPen);
    painter->setBrush(shadowColor);
    painter->drawEllipse(thumbRect.translated(0.0, 0.4));

    QColor thumbColor = Qt::white;
    if (!enabled) {
        thumbColor.setAlpha(190);
    }
    painter->setBrush(thumbColor);
    painter->drawEllipse(thumbRect);

    painter->restore();
}

void SwitchStyle::drawButtonPanel(const QStyleOptionButton *option, QPainter *painter) const
{
    const QRectF rect(option->rect);
    if (rect.width() < 4.0 || rect.height() < 4.0) {
        return;
    }

    const auto enabled = option->state & State_Enabled;
    const auto hovered = enabled && (option->state & State_MouseOver);
    const auto pressed = enabled && (option->state & State_Sunken);
    const auto focused = enabled && (option->state & State_HasFocus);
    const auto isDefault = option->features & QStyleOptionButton::DefaultButton;

    QColor fillColor = option->palette.color(QPalette::Button);
    QColor borderColor = isDefault ? Theme::defaultColor() : option->palette.color(QPalette::Mid);

    if (pressed) {
        fillColor = fillColor.darker(108);
    } else if (hovered) {
        fillColor = fillColor.lighter(106);
    }

    if (!enabled) {
        fillColor.setAlpha(140);
        borderColor.setAlpha(90);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const auto radius = qMin(6.0, qMin(rect.width(), rect.height()) / 2.0);

    if (focused) {
        const auto focusRect = rect.adjusted(-2.0, -2.0, 2.0, 2.0);
        QColor focusColor = option->palette.color(QPalette::Highlight);
        focusColor.setAlpha(140);
        painter->setPen(QPen(focusColor, 1.5));
        painter->setBrush(Qt::NoBrush);
        const auto focusRadius = radius + 2.0;
        painter->drawRoundedRect(focusRect, focusRadius, focusRadius);
    }

    painter->setPen(QPen(borderColor, isDefault ? 1.5 : 1.0));
    painter->setBrush(fillColor);
    painter->drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    painter->restore();
}

void SwitchStyle::drawSpinBox(const QStyleOptionSpinBox *option, QPainter *painter, const QWidget *widget) const
{
    const QRectF rect(option->rect);
    if (rect.width() < 8.0 || rect.height() < 8.0) {
        return;
    }

    const auto enabled = option->state & State_Enabled;
    const auto hovered = enabled && (option->state & State_MouseOver);
    const auto pressed = enabled && (option->state & State_Sunken);
    const auto focused = enabled && (option->state & State_HasFocus);

    const QRectF upRect(proxy()->subControlRect(CC_SpinBox, option, SC_SpinBoxUp, widget));
    const QRectF downRect(proxy()->subControlRect(CC_SpinBox, option, SC_SpinBoxDown, widget));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const auto radius = qMin(6.0, rect.height() / 2.0);
    const auto innerRect = rect.adjusted(0.5, 0.5, -0.5, -0.5);

    if (focused) {
        const auto focusRect = rect.adjusted(-2.0, -2.0, 2.0, 2.0);
        QColor focusColor = option->palette.color(QPalette::Highlight);
        focusColor.setAlpha(140);
        painter->setPen(QPen(focusColor, 1.5));
        painter->setBrush(Qt::NoBrush);
        const auto focusRadius = radius + 2.0;
        painter->drawRoundedRect(focusRect, focusRadius, focusRadius);
    }

    if (option->frame) {
        QColor fillColor = option->palette.color(QPalette::Base);
        QColor borderColor = focused ? Theme::defaultColor() : option->palette.color(QPalette::Mid);

        if (!enabled) {
            fillColor.setAlpha(140);
            borderColor.setAlpha(90);
        }

        painter->setPen(QPen(borderColor, focused ? 1.5 : 1.0));
        painter->setBrush(fillColor);
        painter->drawRoundedRect(innerRect, radius, radius);
    }

    if (!upRect.isEmpty() || !downRect.isEmpty()) {
        painter->save();
        QPainterPath clipPath;
        clipPath.addRoundedRect(innerRect, radius, radius);
        painter->setClipPath(clipPath);

        if (hovered || pressed) {
            QRectF activeRect;
            if (option->activeSubControls & SC_SpinBoxUp) {
                activeRect = upRect;
            } else if (option->activeSubControls & SC_SpinBoxDown) {
                activeRect = downRect;
            }

            if (!activeRect.isEmpty()) {
                QColor highlightColor = option->palette.color(QPalette::Button);
                highlightColor = pressed ? highlightColor.darker(112) : highlightColor.lighter(108);
                painter->setPen(Qt::NoPen);
                painter->setBrush(highlightColor);
                painter->drawRect(activeRect);
            }
        }

        const auto rtl = option->direction == Qt::RightToLeft;
        const auto separatorX = rtl ? qMax(upRect.right(), downRect.right()) : qMin(upRect.left(), downRect.left());
        QColor separatorColor = option->palette.color(QPalette::Mid);
        if (!enabled) {
            separatorColor.setAlpha(90);
        }
        painter->setPen(QPen(separatorColor, 1.0));
        painter->drawLine(QPointF(separatorX, rect.top() + 3.0), QPointF(separatorX, rect.bottom() - 3.0));

        QColor arrowColor = option->palette.color(QPalette::WindowText);
        arrowColor.setAlpha(170);
        QColor disabledArrowColor = arrowColor;
        disabledArrowColor.setAlpha(70);

        const auto upEnabled = enabled && (option->stepEnabled & QAbstractSpinBox::StepUpEnabled);
        const auto downEnabled = enabled && (option->stepEnabled & QAbstractSpinBox::StepDownEnabled);

        drawSpinArrow(painter, upRect, true, upEnabled ? arrowColor : disabledArrowColor);
        drawSpinArrow(painter, downRect, false, downEnabled ? arrowColor : disabledArrowColor);

        painter->restore();
    }

    painter->restore();
}

void SwitchStyle::drawSpinArrow(QPainter *painter, const QRectF &rect, bool up, const QColor &color) const
{
    if (rect.isEmpty()) {
        return;
    }

    const auto cx = rect.center().x();
    const auto cy = rect.center().y();
    constexpr qreal halfWidth = 3.0;
    constexpr qreal halfHeight = 1.5;

    QPolygonF triangle;
    if (up) {
        triangle << QPointF(cx - halfWidth, cy + halfHeight) << QPointF(cx + halfWidth, cy + halfHeight) << QPointF(cx, cy - halfHeight);
    } else {
        triangle << QPointF(cx - halfWidth, cy - halfHeight) << QPointF(cx + halfWidth, cy - halfHeight) << QPointF(cx, cy + halfHeight);
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawPolygon(triangle);
}

void SwitchStyle::drawRadioButton(const QStyleOptionButton *option, QPainter *painter) const
{
    const QRectF rect(option->rect);
    if (rect.width() < 4.0 || rect.height() < 4.0) {
        return;
    }

    const auto checked = option->state & State_On;
    const auto enabled = option->state & State_Enabled;
    const auto hovered = enabled && (option->state & State_MouseOver);
    const auto pressed = enabled && (option->state & State_Sunken);
    const auto focused = enabled && (option->state & State_HasFocus);

    const auto diameter = qMin(rect.width(), rect.height());
    const QRectF circleRect(rect.center().x() - diameter / 2.0, rect.center().y() - diameter / 2.0, diameter, diameter);

    QColor fillColor = option->palette.color(QPalette::Base);
    QColor borderColor = checked ? Theme::defaultColor() : option->palette.color(QPalette::Mid);

    if (pressed) {
        borderColor = borderColor.darker(112);
    } else if (hovered) {
        borderColor = checked ? borderColor.lighter(110) : borderColor.darker(108);
    }

    if (!enabled) {
        fillColor.setAlpha(140);
        borderColor.setAlpha(110);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    if (focused) {
        const auto focusRect = circleRect.adjusted(-3.0, -3.0, 3.0, 3.0);
        QColor focusColor = option->palette.color(QPalette::Highlight);
        focusColor.setAlpha(140);
        painter->setPen(QPen(focusColor, 1.5));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(focusRect);
    }

    painter->setPen(QPen(borderColor, checked ? 1.6 : 1.2));
    painter->setBrush(fillColor);
    painter->drawEllipse(circleRect.adjusted(0.8, 0.8, -0.8, -0.8));

    if (checked) {
        QColor dotColor = Theme::defaultColor();
        if (!enabled) {
            dotColor.setAlpha(140);
        }
        const auto dotDiameter = diameter * 0.42;
        const QRectF dotRect(rect.center().x() - dotDiameter / 2.0, rect.center().y() - dotDiameter / 2.0, dotDiameter, dotDiameter);
        painter->setPen(Qt::NoPen);
        painter->setBrush(dotColor);
        painter->drawEllipse(dotRect);
    }

    painter->restore();
}

}
