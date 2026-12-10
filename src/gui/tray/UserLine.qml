/*
 * Copyright (C) 2019 by Dominique Fuchs <32204802+DominiqueFuchs@users.noreply.github.com>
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

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

// Custom qml modules are in /theme (and included by resources.qrc)
import Style
import com.nextcloud.desktopclient

AbstractButton {
    id: userLine

    signal showUserStatusSelector(int id)


    Accessible.role: Accessible.MenuItem
    Accessible.name: qsTr("Switch to account") + " " + model.name + ((model.isCurrentUser && UserModel.numUsers() > 1) ? (" " + qsTr("(current account)")) : "")

    height: Style.trayWindowHeaderHeight

    contentItem: RowLayout {
        id: userLineLayout
        spacing: Style.userLineSpacing

        Image {
            id: accountAvatar
            Layout.leftMargin: Style.accountIconsMenuMargin
            verticalAlignment: Qt.AlignCenter
            cache: false
            source: model.avatar !== "" ? model.avatar : Style.darkMode ? "image://avatars/fallbackWhite" : "image://avatars/fallbackBlack"
            Layout.preferredHeight: Style.accountAvatarSize
            Layout.preferredWidth: Style.accountAvatarSize

            Rectangle {
                id: accountStatusIndicatorBackground
                visible: model.isConnected && model.serverHasUserStatus
                width: accountStatusIndicator.sourceSize.width + 2
                height: width
                color: "white"
                anchors.bottom: accountAvatar.bottom
                anchors.right: accountAvatar.right
                radius: width * Style.trayFolderStatusIndicatorRadiusFactor
            }

            Image {
                id: accountStatusIndicator
                visible: model.isConnected && model.serverHasUserStatus
                source: model.statusIcon
                cache: false
                x: accountStatusIndicatorBackground.x + 1
                y: accountStatusIndicatorBackground.y + 1
                sourceSize.width: Style.accountAvatarStateIndicatorSize
                sourceSize.height: Style.accountAvatarStateIndicatorSize

                Accessible.role: Accessible.Indicator
                Accessible.name: model.desktopNotificationsAllowed ? qsTr("Current account status is online") : qsTr("Current account status is do not disturb")
            }
        }

        ColumnLayout {
            id: accountLabels
            Layout.leftMargin: Style.accountLabelsSpacing
            Layout.fillWidth: true
            Layout.fillHeight: true

            EnforcedPlainTextLabel {
                id: accountUser
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignLeft | Qt.AlignBottom
                verticalAlignment: Text.AlignBottom
                text: name
                elide: Text.ElideRight
                font.pixelSize: Style.topLinePixelSize
                font.bold: true
            }

            RowLayout {
                id: statusLayout
                Layout.fillWidth: true
                height: visible ? implicitHeight : 0
                visible: model.isConnected &&
                         model.serverHasUserStatus &&
                         (model.statusEmoji !== "" || model.statusMessage !== "")

                EnforcedPlainTextLabel {
                    id: emoji
                    visible: model.statusEmoji !== ""
                    text: statusEmoji
                    topPadding: -Style.accountLabelsSpacing
                }

                EnforcedPlainTextLabel {
                    id: message
                    Layout.fillWidth: true
                    visible: model.statusMessage !== ""
                    text: statusMessage
                    elide: Text.ElideRight
                    font.pixelSize: Style.subLinePixelSize
                    leftPadding: Style.accountLabelsSpacing
                }
            }

            EnforcedPlainTextLabel {
                id: accountServer
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
                verticalAlignment: Text.AlignTop
                text: server
                elide: Text.ElideRight
                font.pixelSize: Style.subLinePixelSize
            }
        }

        EnforcedPlainTextLabel {
            id: currentAccountIndicator
            visible: model.isCurrentUser && UserModel.numUsers() > 1
            Layout.alignment: Qt.AlignVCenter
            Layout.rightMargin: Style.accountLabelsSpacing
            text: "✓"
            color: palette.highlight
            font.pixelSize: Style.topLinePixelSize
            font.bold: true

            Accessible.role: Accessible.Indicator
            Accessible.name: qsTr("This is the currently active account")
        }

        Button {
            id: userMoreButton
            Layout.preferredWidth: Style.headerButtonIconSize
            Layout.fillHeight: true
            flat: true

            // The macOS style draws a gray native bezel when a flat button is pressed.
            // Replace it there with a rounded highlight, like the other platforms.
            readonly property bool isMacOS: Qt.platform.os === "osx"
            readonly property Rectangle macOSBackground: Rectangle {
                radius: 4
                color: userMoreButton.palette.button
                visible: userMoreButton.down || userMoreButtonMenu.visible || (userMoreButton.enabled && userMoreButton.hovered)
                opacity: userMoreButton.down || userMoreButtonMenu.visible ? 1.0 : 0.5
            }
            Binding { target: userMoreButton; property: "background"; value: userMoreButton.macOSBackground; when: userMoreButton.isMacOS }
            Binding { target: userMoreButton; property: "leftInset"; value: 0; when: userMoreButton.isMacOS }
            Binding { target: userMoreButton; property: "rightInset"; value: 0; when: userMoreButton.isMacOS }
            Binding { target: userMoreButton; property: "topInset"; value: 0; when: userMoreButton.isMacOS }
            Binding { target: userMoreButton; property: "bottomInset"; value: 0; when: userMoreButton.isMacOS }

            Accessible.role: Accessible.ButtonMenu
            Accessible.name: qsTr("Account actions")
            Accessible.onPressAction: userMoreButtonMouseArea.clicked()

            onClicked: {
                if (userMoreButtonMenu.visible) {
                    userMoreButtonMenu.close()
                } else {
                    const pos = userMoreButton.mapToItem(Overlay.overlay, userMoreButton.width, 0)
                    userMoreButtonMenu.x = pos.x
                    userMoreButtonMenu.y = pos.y
                    userMoreButtonMenu.open()
                }
            }

            icon.source: "image://svgimage-custom-color/more.svg/" + palette.windowText

            Popup {
                id: userMoreButtonMenu
                parent: Overlay.overlay
                padding: 1
                closePolicy: Popup.CloseOnPressOutsideParent | Popup.CloseOnEscape

                contentItem: ColumnLayout {
                    spacing: 0

                    ItemDelegate {
                        visible: model.isConnected && model.serverHasUserStatus
                        Layout.fillWidth: true
                        Layout.preferredHeight: visible ? implicitHeight : 0
                        id: setStatusButton
                        text: qsTr("Set status")
                        font.pixelSize: Style.topLinePixelSize
                        hoverEnabled: true
                        Binding { target: setStatusButton; property: "leftPadding"; value: 14; when: Systray.usesFluentStyle }
                        Binding { target: setStatusButton; property: "rightPadding"; value: 18; when: Systray.usesFluentStyle }
                        Binding { target: setStatusButton; property: "topPadding"; value: 8; when: Systray.usesFluentStyle }
                        Binding { target: setStatusButton; property: "bottomPadding"; value: 8; when: Systray.usesFluentStyle }
                        onClicked: {
                            showUserStatusSelector(index)
                            userMoreButtonMenu.close()
                        }
                   }

                    ItemDelegate {
                        id: logOutButton
                        Layout.fillWidth: true
                        text: model.isConnected ? qsTr("Log out") : qsTr("Log in")
                        font.pixelSize: Style.topLinePixelSize
                        hoverEnabled: true
                        Binding { target: logOutButton; property: "leftPadding"; value: 14; when: Systray.usesFluentStyle }
                        Binding { target: logOutButton; property: "rightPadding"; value: 18; when: Systray.usesFluentStyle }
                        Binding { target: logOutButton; property: "topPadding"; value: 8; when: Systray.usesFluentStyle }
                        Binding { target: logOutButton; property: "bottomPadding"; value: 8; when: Systray.usesFluentStyle }
                        onClicked: {
                            model.isConnected ? UserModel.logout(index) : UserModel.login(index)
                            accountMenu.close()
                            userMoreButtonMenu.close()
                        }

                        Accessible.role: Accessible.Button
                        Accessible.name: model.isConnected ? qsTr("Log out") : qsTr("Log in")
                   }

                    ItemDelegate {
                        id: removeAccountButton
                        Layout.fillWidth: true
                        text: qsTr("Remove account")
                        font.pixelSize: Style.topLinePixelSize
                        hoverEnabled: true
                        Binding { target: removeAccountButton; property: "leftPadding"; value: 14; when: Systray.usesFluentStyle }
                        Binding { target: removeAccountButton; property: "rightPadding"; value: 18; when: Systray.usesFluentStyle }
                        Binding { target: removeAccountButton; property: "topPadding"; value: 8; when: Systray.usesFluentStyle }
                        Binding { target: removeAccountButton; property: "bottomPadding"; value: 8; when: Systray.usesFluentStyle }
                        onClicked: {
                            UserModel.removeAccount(index)
                            accountMenu.close()
                            userMoreButtonMenu.close()
                        }

                        Accessible.role: Accessible.Button
                        Accessible.name: text
                        Accessible.onPressAction: removeAccountButton.clicked()
                   }
                }
            }
        }
    }
}   // MenuItem userLine
