// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Fidan.Shell

GlassPanel {
    id: root
    component DockButton: IconButton { width: Controller.dockIconSize+18; height: width; visualIconSize: Controller.dockIconSize }
    property bool horizontal: Controller.dockPosition === "bottom"
    width: dockItems.implicitWidth + 12
    implicitHeight: dockItems.implicitHeight + 20
    height: implicitHeight
    clip: true
    radius: 14
    raised: true

    Grid {
        id: dockItems
        anchors.centerIn: parent
        columns: root.horizontal ? 10 : 1
        horizontalItemAlignment: Grid.AlignHCenter
        verticalItemAlignment: Grid.AlignVCenter
        spacing: 6

        DockButton { appIcon: "org.fidan.Files"; accessibleName: qsTr("Files"); onClicked: Controller.openFileManager() }
        DockButton { appIcon: "utilities-terminal"; accessibleName: qsTr("Terminal"); onClicked: Controller.openTerminal() }
        DockButton { appIcon: "chromium"; accessibleName: qsTr("Web Browser"); onClicked: Controller.launchPinned("chromium.desktop") }
        DockButton { appIcon: "org.fidan.Store"; active: Controller.softwareCenterVisible; accessibleName: qsTr("Software Center"); onClicked: Controller.openSoftwareCenter() }
        DockButton { appIcon: "vlc"; accessibleName: qsTr("Media"); onClicked: Controller.launchPinned("vlc.desktop") }
        DockButton { appIcon: "org.fidan.Settings"; active: Controller.settingsVisible; accessibleName: qsTr("Settings"); onClicked: Controller.openSettings() }
        DockButton { appIcon: "org.fidan.TaskManager"; accessibleName: qsTr("Task Manager"); onClicked: Controller.openTaskManager() }

        Rectangle {
            width: root.horizontal ? 1 : 28
            height: root.horizontal ? 28 : 1
            color: Theme.border(Controller.darkTheme)
        }

        DockButton {
            iconName: "apps"
            accessibleName: qsTr("All applications")
            active: Controller.launcherVisible
            onClicked: Controller.toggleLauncher()
        }
    }
}
