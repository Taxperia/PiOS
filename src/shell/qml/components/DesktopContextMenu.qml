// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Fidan.Shell

GlassPanel {
    id: root
    width: 270
    height: menuColumn.height + 14
    radius: 13
    raised: true
    clip: false
    focus: visible

    signal settingsPageRequested(string page)
    signal dismissed

    property bool sortMenuVisible: false
    property var selectedPaths: []
    readonly property bool fileMenu: selectedPaths.length > 0
    onVisibleChanged: if (visible) DesktopFiles.refreshClipboard()
    readonly property string sortedBy: DesktopItems.sortMode
    readonly property bool submenuOnLeft: parent && x + width * 2 > parent.width

    function closeMenu() {
        sortMenuVisible = false
        dismissed()
    }

    function notify(summary, body) {
        Notifications.Notify("Project Fidan", 0, "", summary, body, [], {}, 3000)
    }

    function run(action) {
        if (action === "open-file") {
            if (!DesktopItems.openPath(selectedPaths[0])) notify(qsTr("Could not open item"), "")
        } else if (action === "trash-file") {
            DesktopFiles.trashEntries(DesktopFiles.rowsForPaths(selectedPaths))
        } else if (action === "copy-file" || action === "cut-file") {
            DesktopFiles.copyEntries(DesktopFiles.rowsForPaths(selectedPaths), action === "cut-file")
        } else if (action === "open-trash") {
            Controller.openTrash()
        } else if (action === "new-folder") {
            const name = Controller.createDesktopFolder()
            if (name.length > 0) notify(qsTr("Folder created"), name)
        } else if (action === "new-file") {
            const name = Controller.createDesktopFile()
            if (name.length > 0) notify(qsTr("File created"), name)
        } else if (action === "paste") {
            DesktopFiles.paste()
        } else if (action === "terminal") {
            Controller.openDesktopTerminal()
        } else if (action === "wallpaper" || action === "personalize") {
            settingsPageRequested("Personalization")
        } else if (action === "display") {
            settingsPageRequested("Display")
        } else if (action === "refresh") {
            DesktopItems.refresh()
            notify(qsTr("Desktop refreshed"), qsTr("Desktop contents are up to date."))
        }
        closeMenu()
    }

    Keys.onEscapePressed: closeMenu()
    Keys.onPressed: event => {
        if (!root.fileMenu || DesktopFiles.busy) return
        if (event.key === Qt.Key_Delete) {
            root.run("trash-file")
            event.accepted = true
        } else if ((event.key === Qt.Key_C || event.key === Qt.Key_X) && (event.modifiers & Qt.ControlModifier)) {
            root.run(event.key === Qt.Key_C ? "copy-file" : "cut-file")
            event.accepted = true
        }
    }

    component MenuRow: Rectangle {
        id: row
        property string title: ""
        property string shortcut: ""
        property string iconName: "apps"
        property bool enabled: true
        property bool arrow: false
        property bool selected: false
        signal triggered

        width: menuColumn.width
        height: 34
        radius: 7
        color: enabled && (rowMouse.containsMouse || selected) ? Controller.themeColor("#315F46", Controller.themeMode, Controller.darkTheme) : "transparent"
        opacity: enabled ? 1.0 : 0.42

        SystemIcon {
            anchors.left: parent.left
            anchors.leftMargin: 9
            anchors.verticalCenter: parent.verticalCenter
            width: 18
            height: 18
            name: row.iconName
            color: row.enabled && (rowMouse.containsMouse || row.selected) ? Theme.accent : Theme.text(Controller.darkTheme)
        }
        Text {
            anchors.left: parent.left
            anchors.leftMargin: 43
            anchors.verticalCenter: parent.verticalCenter
            text: row.title
            color: Theme.text(Controller.darkTheme)
            font.family: Theme.fontFamily
            font.pixelSize: 11
            font.weight: Font.Medium
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: row.arrow ? 28 : 10
            anchors.verticalCenter: parent.verticalCenter
            visible: row.shortcut.length > 0
            text: row.shortcut
            color: Theme.muted(Controller.darkTheme)
            font.family: Theme.fontFamily
            font.pixelSize: 9
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            visible: row.arrow
            text: "›"
            color: Theme.text(Controller.darkTheme)
            font.family: "sans-serif"
            font.pixelSize: 21
        }
        MouseArea {
            id: rowMouse
            anchors.fill: parent
            enabled: row.enabled
            hoverEnabled: true
            cursorShape: row.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: row.triggered()
        }
        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }

    component MenuSeparator: Item {
        width: menuColumn.width
        height: 9
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            color: Theme.border(Controller.darkTheme)
            opacity: 0.65
            height: 1
        }
    }

    Column {
        id: menuColumn
        x: 7
        y: 7
        width: root.width - 14

        MenuRow { visible: root.fileMenu; title: qsTr("Aç"); iconName: "folder"; enabled: root.selectedPaths.length === 1; onTriggered: root.run("open-file") }
        MenuRow { visible: root.fileMenu; title: qsTr("Kopyala"); iconName: "copy"; shortcut: "Ctrl+C"; enabled: !DesktopFiles.busy; onTriggered: root.run("copy-file") }
        MenuRow { visible: root.fileMenu; title: qsTr("Kes"); iconName: "cut"; shortcut: "Ctrl+X"; enabled: !DesktopFiles.busy; onTriggered: root.run("cut-file") }
        MenuRow { objectName: "desktop-trash-selection"; visible: root.fileMenu; title: qsTr("Çöp Kutusu’na taşı"); iconName: "trash"; shortcut: "Delete"; enabled: !DesktopFiles.busy; onTriggered: root.run("trash-file") }
        MenuRow { visible: !root.fileMenu; title: qsTr("New Folder"); shortcut: "Shift+Ctrl+N"; iconName: "new-folder"; onTriggered: root.run("new-folder") }
        MenuRow { visible: !root.fileMenu; title: qsTr("New File"); iconName: "file"; onTriggered: root.run("new-file") }
        MenuSeparator { visible: !root.fileMenu }
        MenuRow { visible: !root.fileMenu; title: qsTr("Paste"); shortcut: "Ctrl+V"; iconName: "clipboard"; enabled: DesktopFiles.canPaste && !DesktopFiles.busy; onTriggered: root.run("paste") }
        MenuRow { visible: !root.fileMenu; title: qsTr("Çöp Kutusu’nu aç"); iconName: "trash"; onTriggered: root.run("open-trash") }
        MenuSeparator { visible: !root.fileMenu }
        MenuRow { visible: !root.fileMenu; title: qsTr("Open in Terminal"); shortcut: "Ctrl+Alt+T"; iconName: "terminal"; onTriggered: root.run("terminal") }
        MenuSeparator { visible: !root.fileMenu }
        MenuRow { visible: !root.fileMenu; title: qsTr("Change Wallpaper"); iconName: "picture"; onTriggered: root.run("wallpaper") }
        MenuRow { visible: !root.fileMenu; title: qsTr("Display Settings"); iconName: "display"; onTriggered: root.run("display") }
        MenuRow {
            visible: !root.fileMenu
            title: qsTr("Sort By")
            iconName: "sort"
            arrow: true
            selected: root.sortMenuVisible
            onTriggered: root.sortMenuVisible = !root.sortMenuVisible
        }
        MenuRow { visible: !root.fileMenu; title: qsTr("Refresh"); shortcut: "F5"; iconName: "refresh"; onTriggered: root.run("refresh") }
        MenuSeparator { visible: !root.fileMenu }
        MenuRow { visible: !root.fileMenu; title: qsTr("Personalize"); iconName: "appearance"; onTriggered: root.run("personalize") }
    }

    GlassPanel {
        id: sortMenu
        visible: root.sortMenuVisible
        width: 168
        height: sortColumn.height + 14
        x: root.submenuOnLeft ? -width + 6 : root.width - 6
        y: 252
        radius: 11
        raised: true
        z: 3

        Column {
            id: sortColumn
            x: 7
            y: 7
            width: parent.width - 14
            Repeater {
                model: ["Name", "Type", "Date Modified"]
                Rectangle {
                    required property string modelData
                    width: sortColumn.width
                    height: 32
                    radius: 7
                    color: sortMouse.containsMouse ? Controller.themeColor("#315F46", Controller.themeMode, Controller.darkTheme) : "transparent"
                    Text { anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter; text: modelData; color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 10 }
                    Text { anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; visible: root.sortedBy === modelData; text: "✓"; color: Theme.accent; font.pixelSize: 12 }
                    MouseArea {
                        id: sortMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            DesktopItems.sortMode = modelData
                            root.notify(qsTr("Desktop sorted"), modelData)
                            root.closeMenu()
                        }
                    }
                }
            }
        }
    }
}
