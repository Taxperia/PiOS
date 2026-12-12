// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Fidan.Shell

Window {
    id: window
    property bool contextMenuVisible: false
    function openContextMenu(x, y, paths) {
        desktopContextMenu.selectedPaths = paths
        desktopContextMenu.x = Math.max(8, Math.min(x, window.width - desktopContextMenu.width - 8))
        desktopContextMenu.y = Math.max(8, Math.min(y, window.height - desktopContextMenu.height - 8))
        contextMenuVisible = true
        desktopContextMenu.forceActiveFocus()
    }
    color: "transparent"
    flags: Qt.FramelessWindowHint
    Component.onCompleted: {
        LayerShell.configure(window, "background")
        visible = !Controller.previewMode
    }
    DesktopBackground { anchors.fill: parent }
    DesktopIcons {
        id: desktopIcons
        anchors.left: parent.left
        anchors.leftMargin: Controller.dockPosition === "left" ? 92 * Controller.interfaceScale : 22
        anchors.top: parent.top
        anchors.topMargin: (Controller.panelPosition === "top" ? Theme.panelHeight * Controller.interfaceScale : 0) + 18
        anchors.bottom: parent.bottom
        anchors.bottomMargin: (Controller.dockPosition === "bottom" ? 90 * Controller.interfaceScale : 10) + (Controller.panelPosition === "bottom" ? Theme.panelHeight * Controller.interfaceScale : 0)
        anchors.right: parent.right
        anchors.rightMargin: Controller.dockPosition === "right" ? 92 * Controller.interfaceScale : 22
        z: 2
        onFileMenuRequested: (x, y, paths) => {
            const point = desktopIcons.mapToItem(window.contentItem, x, y)
            window.openContextMenu(point.x, point.y, paths)
        }
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        z: 1
        onPressed: mouse => {
            desktopIcons.dismissPopups()
            if (mouse.button !== Qt.RightButton) {
                mouse.accepted = false
                return
            }
            window.openContextMenu(mouse.x, mouse.y, [])
            mouse.accepted = true
        }
    }
    MouseArea {
        anchors.fill: parent
        visible: window.contextMenuVisible
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        z: 8
        onPressed: mouse => {
            window.contextMenuVisible = false
            mouse.accepted = true
        }
    }
    DesktopContextMenu {
        id: desktopContextMenu
        visible: window.contextMenuVisible
        z: 9
        onDismissed: { window.contextMenuVisible = false; desktopIcons.forceActiveFocus() }
        onSettingsPageRequested: page => Controller.openSettingsPage(page)
    }
    StatusCard {
        anchors.top: parent.top
        anchors.topMargin: 76
        anchors.right: parent.right
        anchors.rightMargin: 16
        visible: Controller.statusCardVisible
        z: 3
    }
}

