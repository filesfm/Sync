/*
 * Copyright (C) 2020 by Nicolas Fella <nicolas.fella@gmx.de>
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

import QtQml
import QtQml.Models
import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

// Custom qml modules are in /theme (and included by resources.qrc)
import Style
import com.nextcloud.desktopclient

Button {
    id: root

    display: AbstractButton.IconOnly
    flat: true
    hoverEnabled: Style.hoverEffectsEnabled

    // Override default padding and insets
    padding: 0
    topPadding: 0
    bottomPadding: 0
    leftPadding: 0
    rightPadding: 0
    topInset: 0
    bottomInset: 0
    leftInset: 0
    rightInset: 0

    icon.width: Style.trayWindowHeaderHeight
    icon.height: Style.trayWindowHeaderHeight
    icon.color: "transparent"

    palette {
        text: Style.currentUserHeaderTextColor
        windowText: Style.currentUserHeaderTextColor
        buttonText: Style.currentUserHeaderTextColor
        button: Style.adjustedCurrentUserHeaderColor
    }

    // The macOS style draws a gray native bezel when a flat button is pressed.
    // Replace it there with a highlight in the header colours, like the other platforms.
    readonly property Rectangle macOSBackground: Rectangle {
        radius: 4
        color: root.palette.button
        visible: root.down || root.checked || (root.enabled && root.hovered)
        opacity: root.down || root.checked ? 1.0 : 0.5
    }
    Binding { target: root; property: "background"; value: root.macOSBackground; when: Qt.platform.os === "osx" }

    Layout.alignment: Qt.AlignRight
    Layout.preferredWidth: height
    Layout.preferredHeight: Style.trayWindowHeaderHeight
    Layout.leftMargin: 3
    Layout.rightMargin: 3
}
