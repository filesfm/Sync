/*
 * Copyright (C) 2024 by Claudio Cambra <claudio.cambra@nextcloud.com>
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
import QtQuick.Controls
import QtQuick.Layouts

import "../"

import Style
import com.nextcloud.desktopclient

Button {
    id: root

    readonly property alias userLineInstantiator: userLineInstantiator
    readonly property alias accountMenu: accountMenu
    property color parentBackgroundColor: "transparent"

    display: AbstractButton.IconOnly
    flat: true
    hoverEnabled: Style.hoverEffectsEnabled

    // The macOS style draws a gray native bezel when a flat button is pressed.
    // Replace it there with a rounded highlight in the header colours that matches
    // the border drawn around this button in TrayWindowHeader.
    readonly property bool isMacOS: Qt.platform.os === "osx"
    readonly property Rectangle macOSBackground: Rectangle {
        radius: 15
        color: root.palette.button
        visible: root.down || accountMenu.visible || (root.enabled && root.hovered)
        opacity: root.down || accountMenu.visible ? 1.0 : 0.5
    }
    Binding { target: root; property: "background"; value: root.macOSBackground; when: root.isMacOS }
    Binding { target: root; property: "leftInset"; value: 0; when: root.isMacOS }
    Binding { target: root; property: "rightInset"; value: 0; when: root.isMacOS }
    Binding { target: root; property: "topInset"; value: 0; when: root.isMacOS }
    Binding { target: root; property: "bottomInset"; value: 0; when: root.isMacOS }

    Accessible.role: Accessible.ButtonMenu
    Accessible.name: qsTr("Current account")
    Accessible.onPressAction: root.clicked()

    palette {
        text: Style.currentUserHeaderTextColor
        windowText: Style.currentUserHeaderTextColor
        buttonText: Style.currentUserHeaderTextColor
        button: Style.adjustedCurrentUserHeaderColor
    }

    // We call open() instead of popup() because we want to position it
    // exactly below the dropdown button, not the mouse
    onClicked: {
        syncPauseButton.text = Systray.syncIsPaused ? qsTr("Resume sync for all") : qsTr("Pause sync for all")
        if (accountMenu.visible) {
            accountMenu.close()
        } else {
            accountMenu.open()
        }
    }

    Menu {
        id: accountMenu

        // x coordinate grows towards the right
        // y coordinate grows towards the bottom
        x: root.x - 5
        y: (root.y + Style.trayWindowHeaderHeight - 5)

        width: Style.rootWidth
        height: Math.min(implicitHeight, maxMenuHeight)
        closePolicy: Menu.CloseOnPressOutsideParent | Menu.CloseOnEscape

        background: Rectangle {
            // Force opaque
            color: Qt.rgba(palette.base.r, palette.base.g, palette.base.b, 1.0)
            border.color: palette.dark
            radius: 8
            implicitWidth: 220
        }

        // The macOS style uses large negative insets to leave room for its own shadow.
        // Our custom background has no shadow, so on macOS the insets only add empty borders.
        readonly property bool isMacOS: Qt.platform.os === "osx"
        Binding { target: accountMenu; property: "leftInset"; value: 0; when: accountMenu.isMacOS }
        Binding { target: accountMenu; property: "rightInset"; value: 0; when: accountMenu.isMacOS }
        Binding { target: accountMenu; property: "topInset"; value: 0; when: accountMenu.isMacOS }
        Binding { target: accountMenu; property: "bottomInset"; value: 0; when: accountMenu.isMacOS }

        onClosed: {
            // HACK: reload account Instantiator immediately by restting it - could be done better I guess
            // see also onVisibleChanged above
            userLineInstantiator.active = false;
            userLineInstantiator.active = true;
        }


        Instantiator {
            id: userLineInstantiator
            model: UserModel
            delegate: MenuItem {
                implicitHeight: instantiatedUserLine.height
                UserLine {
                    id: instantiatedUserLine
                    width: parent.width
                    onShowUserStatusSelector: {
                        userStatusDrawer.openUserStatusDrawer(model.index);
                        accountMenu.close();
                    }
                    onClicked: UserModel.currentUserId = model.index;
                }
            }
            onObjectAdded: accountMenu.insertItem(index, object)
            onObjectRemoved: accountMenu.removeItem(object)
        }

        MenuItem {
            id: addAccountButton
            hoverEnabled: true
            visible: Systray.enableAddAccount

            icon.source: "image://svgimage-custom-color/add-account.svg/" + palette.windowText
            icon.width: Style.accountAvatarSize - 12
            icon.height: Style.accountAvatarSize - 12
            text: qsTr("Add account")
            onClicked: UserModel.addAccount()

            Accessible.role: Accessible.MenuItem
            Accessible.name: qsTr("Add new account")
            Accessible.onPressAction: addAccountButton.clicked()
            leftPadding: 14
            rightPadding: 18

            // The macOS style has no spacing between the icon and the label
            Binding { target: addAccountButton; property: "spacing"; value: Style.userLineSpacing; when: accountMenu.isMacOS }
            // The FluentWinUI3 (Windows 11) style's default padding is excessive for this compact menu
            Binding { target: addAccountButton; property: "topPadding"; value: 8; when: Systray.usesFluentStyle }
            Binding { target: addAccountButton; property: "bottomPadding"; value: 8; when: Systray.usesFluentStyle }
        }

        MenuSeparator {}

        MenuItem {
            id: syncPauseButton
            height: Systray.anySyncFolders ? implicitHeight : 0
            font.pixelSize: Style.topLinePixelSize
            hoverEnabled: true
            enabled: Systray.anySyncFolders
            visible: Systray.anySyncFolders
            onClicked: Systray.syncIsPaused = !Systray.syncIsPaused
            Accessible.role: Accessible.MenuItem
            Accessible.name: Systray.syncIsPaused ? qsTr("Resume sync for all") : qsTr("Pause sync for all")
            Accessible.onPressAction: syncPauseButton.clicked()
            // The FluentWinUI3 (Windows 11) style's default padding is excessive for this compact menu
            Binding { target: syncPauseButton; property: "topPadding"; value: 8; when: Systray.usesFluentStyle }
            Binding { target: syncPauseButton; property: "bottomPadding"; value: 8; when: Systray.usesFluentStyle }
        }

        MenuItem {
            id: settingsButton
            text: qsTr("Settings")
            font.pixelSize: Style.topLinePixelSize
            hoverEnabled: true
            onClicked: Systray.openSettings()
            Accessible.role: Accessible.MenuItem
            Accessible.name: text
            Accessible.onPressAction: settingsButton.clicked()
            Binding { target: settingsButton; property: "topPadding"; value: 8; when: Systray.usesFluentStyle }
            Binding { target: settingsButton; property: "bottomPadding"; value: 8; when: Systray.usesFluentStyle }
        }

        MenuItem {
            id: exitButton
            text: qsTr("Exit");
            font.pixelSize: Style.topLinePixelSize
            hoverEnabled: true
            onClicked: Systray.shutdown()
            Accessible.role: Accessible.MenuItem
            Accessible.name: text
            Accessible.onPressAction: exitButton.clicked()
            Binding { target: exitButton; property: "topPadding"; value: 8; when: Systray.usesFluentStyle }
            Binding { target: exitButton; property: "bottomPadding"; value: 8; when: Systray.usesFluentStyle }
        }
    }

    RowLayout {
        id: accountControlRowLayout

        height: Style.trayWindowHeaderHeight
        width: Style.rootWidth
        spacing: 0
        anchors.verticalCenter: parent.verticalCenter

        Image {
            id: currentAccountAvatar

            Layout.leftMargin: Style.trayHorizontalMargin
            verticalAlignment: Qt.AlignCenter
            cache: false
            source: (UserModel.currentUser && UserModel.currentUser.avatar !== "") ? UserModel.currentUser.avatar : "image://avatars/fallbackWhite"
            Layout.preferredHeight: Style.accountAvatarSize
            Layout.preferredWidth: Style.accountAvatarSize

            Accessible.role: Accessible.Graphic
            Accessible.name: qsTr("Current account avatar")

            Rectangle {
                id: currentAccountStatusIndicatorBackground
                visible: UserModel.currentUser && UserModel.currentUser.isConnected
                         && UserModel.currentUser.serverHasUserStatus
                         && UserModel.currentUser.status !== UserStatus.Invisible
                         && UserModel.currentUser.status !== UserStatus.Offline
                width: Style.accountAvatarStateIndicatorSize +  + Style.trayFolderStatusIndicatorSizeOffset
                height: width
                color: root.parentBackgroundColor
                anchors.bottom: currentAccountAvatar.bottom
                anchors.right: currentAccountAvatar.right
                radius: width * Style.trayFolderStatusIndicatorRadiusFactor
            }

            Image {
                id: currentAccountStatusIndicator
                visible: UserModel.currentUser && UserModel.currentUser.isConnected
                         && UserModel.currentUser.serverHasUserStatus
                         && UserModel.currentUser.status !== UserStatus.Invisible
                         && UserModel.currentUser.status !== UserStatus.Offline
                source: UserModel.currentUser ? UserModel.currentUser.statusIcon : ""
                cache: false
                x: currentAccountStatusIndicatorBackground.x + 1
                y: currentAccountStatusIndicatorBackground.y + 1
                sourceSize.width: Style.accountAvatarStateIndicatorSize
                sourceSize.height: Style.accountAvatarStateIndicatorSize

                Accessible.role: Accessible.Indicator
                Accessible.name: UserModel.desktopNotificationsAllowed ? qsTr("Current account status is online") : qsTr("Current account status is do not disturb")
            }
        }

        Column {
            id: accountLabels
            spacing: 0
            Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
            Layout.leftMargin: Style.userStatusSpacing
            Layout.fillWidth: true
            Layout.maximumWidth: parent.width

            EnforcedPlainTextLabel {
                id: currentAccountUser
                Layout.alignment: Qt.AlignLeft | Qt.AlignBottom
                width: Style.currentAccountLabelWidth
                color: Style.currentUserHeaderTextColor
                text: UserModel.currentUser ? UserModel.currentUser.name : ""
                elide: Text.ElideRight

                font.pixelSize: Style.topLinePixelSize + 2
                font.bold: true
            }

            EnforcedPlainTextLabel {
                id: currentAccountServer
                Layout.alignment: Qt.AlignLeft | Qt.AlignBottom
                width: Style.currentAccountLabelWidth
                color: "#9a9a9a"
                text: UserModel.currentUser ? UserModel.currentUser.server : ""
                elide: Text.ElideRight
                visible: UserModel.numUsers() > 1
                font.pixelSize: Style.subLinePixelSize
            }

            RowLayout {
                id: currentUserStatus
                visible: UserModel.currentUser && UserModel.currentUser.isConnected &&
                         UserModel.currentUser.serverHasUserStatus
                spacing: Style.accountLabelsSpacing
                width: parent.width

                EnforcedPlainTextLabel {
                    id: emoji
                    visible: UserModel.currentUser && UserModel.currentUser.statusEmoji !== ""
                    width: Style.userStatusEmojiSize
                    color: Style.currentUserHeaderTextColor
                    text: UserModel.currentUser ? UserModel.currentUser.statusEmoji : ""
                }
                EnforcedPlainTextLabel {
                    id: message
                    Layout.alignment: Qt.AlignLeft | Qt.AlignBottom
                    Layout.fillWidth: true
                    visible: UserModel.currentUser && UserModel.currentUser.statusMessage !== ""
                    width: Style.currentAccountLabelWidth
                    color: Style.currentUserHeaderTextColor
                    text: UserModel.currentUser && UserModel.currentUser.statusMessage !== ""
                          ? UserModel.currentUser.statusMessage
                          : UserModel.currentUser ? UserModel.currentUser.server : ""
                    elide: Text.ElideRight
                    font.pixelSize: Style.subLinePixelSize
                }
            }
        }

        Loader {
            active: root.indicator === null
            sourceComponent: Image {
                Layout.alignment: Qt.AlignRight
                verticalAlignment: Qt.AlignCenter
                horizontalAlignment: Qt.AlignRight
                Layout.leftMargin: Style.accountDropDownCaretMargin
                source:  "image://svgimage-custom-color/caret-down.svg/" + palette.windowText
                sourceSize.width: Style.accountDropDownCaretSize
                sourceSize.height: Style.accountDropDownCaretSize
                Accessible.role: Accessible.PopupMenu
                Accessible.name: qsTr("Account switcher and settings menu")
            }
        }
    }
}
