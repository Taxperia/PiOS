// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Fidan.Shell

GlassPanel {
    id: root
    component DockButton: IconButton {
        id: button
        required property string glyph
        required property color tint
        width: Controller.dockIconSize + 18; height: width
        Rectangle {
            anchors.centerIn: parent
            width: Controller.dockIconSize + 6; height: width; radius: width * 0.26
            gradient: Gradient {
                GradientStop { position: 0; color: Qt.lighter(button.tint, 1.16) }
                GradientStop { position: 1; color: Qt.darker(button.tint, 1.14) }
            }
            SystemIcon {
                anchors.centerIn: parent
                width: Math.round(parent.width * 0.64); height: width
                name: button.glyph; color: "white"
            }
        }
    }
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

        DockButton { glyph: "folder"; tint: "#386bd2"; accessibleName: qsTr("Files"); onClicked: Controller.openFileManager() }
        DockButton { glyph: "terminal"; tint: "#4d5269"; accessibleName: qsTr("Terminal"); onClicked: Controller.openTerminal() }
        DockButton { glyph: "globe"; tint: "#2d76c9"; accessibleName: qsTr("Web Browser"); onClicked: Controller.launchPinned("chromium.desktop") }
        DockButton { glyph: "store"; tint: "#7550ce"; active: Controller.softwareCenterVisible; accessibleName: qsTr("Software Center"); onClicked: Controller.openSoftwareCenter() }
        DockButton { glyph: "play"; tint: "#bc5838"; accessibleName: qsTr("Media"); onClicked: Controller.launchPinned("vlc.desktop") }
        DockButton { glyph: "settings"; tint: "#4a55ac"; active: Controller.settingsVisible; accessibleName: qsTr("Settings"); onClicked: Controller.openSettings() }
        DockButton { glyph: "activity"; tint: "#536ec0"; accessibleName: qsTr("Task Manager"); onClicked: Controller.openTaskManager() }

        Rectangle {
            width: root.horizontal ? 1 : 28
            height: root.horizontal ? 28 : 1
            color: Theme.border(Controller.darkTheme)
        }

        DockButton {
            glyph: "apps"
            tint: "#ab4b8c"
            accessibleName: qsTr("All applications")
            active: Controller.launcherVisible
            onClicked: Controller.toggleLauncher()
        }
    }
}
