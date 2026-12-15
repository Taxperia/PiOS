// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Fidan.Shell

GlassPanel {
    id: root
    radius: 0; clip: true
    border.width: Controller.panelAppearance.border
    color: Controller.darkTheme ? Controller.themeColor("#F20D1816", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#F2EDF4F0", Controller.themeMode, Controller.darkTheme)
    function openFlyout(name) {
        Notifications.historyVisible = false
        Controller.togglePanelFlyout(name)
    }
    function taskList(windows, pins) {
        const tasks = []
        const open = new Set()
        for (const window of windows) {
            if (window.appId === "fidan-shell" || window.appId === "org.fidan.Shell") continue
            const app = Applications.applicationInfo(window.appId)
            if (app.desktopId) open.add(app.desktopId)
            tasks.push({ id: window.id, appId: window.appId, name: app.name || window.title || window.appId,
                         title: window.title, iconName: app.iconName || "application-x-executable",
                         desktopId: app.desktopId || "", active: window.active, process: app.process || window.appId })
        }
        for (const id of pins) {
            if (open.has(id)) continue
            const app = Applications.applicationInfo(id)
            tasks.push({ id: 0, appId: "", name: app.name || id, title: app.name || id,
                         iconName: app.iconName || "application-x-executable", desktopId: id, active: false, process: app.process || "" })
        }
        return tasks
    }
    RowLayout {
        anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
        IconButton { objectName: "panelLauncher"; visible: Controller.panelLauncherVisible; iconName: "menu"; compact: true; accessibleName: qsTr("Applications"); onClicked: Controller.toggleLauncher() }
        IconButton { visible: Controller.panelAppearance.workspaceMenu; iconName: "workspaces"; compact: true; active: Controller.panelFlyout === "workspaces"; accessibleName: qsTr("Çalışma alanları"); onClicked: root.openFlyout("workspaces") }
        Row {
            spacing: 3; visible: !Controller.panelAppearance.workspaceMenu && root.width > 560 && Controller.panelStyle === "detailed"
            Repeater {
                model: 3
                IconButton { required property int index; compact: true; label: String(index + 1); active: Controller.activeWorkspace === index + 1; onClicked: Controller.activateWorkspace(index + 1) }
            }
        }
        ListView {
            id: tasks
            Layout.fillWidth: true; Layout.minimumWidth: 0; Layout.preferredHeight: 34
            orientation: ListView.Horizontal; spacing: 5; clip: true
            model: root.taskList(Controller.mockMode
                ? Controller.runningApps.map(app => ({ id: 0, appId: app, title: app, active: false }))
                : LayerShell.windows, Controller.panelPins)
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.horizontal: ScrollBar { height: 3 }
            delegate: Rectangle {
                id: task
                required property var modelData
                width: Controller.panelTaskIcons ? 42 : root.width > 950 ? 126 : 92; height: 32; radius: 6
                color: modelData.active ? Qt.alpha(Theme.accent, .25) : taskMouse.containsMouse
                    ? (Controller.darkTheme ? "#4B4B4B" : "#D7D7D7")
                    : (Controller.darkTheme ? "#2B2B2B" : "#E4E4E4")
                Image {
                    visible: Controller.panelTaskIcons
                    anchors.centerIn: parent
                    width: 22; height: 22; sourceSize: Qt.size(36, 36)
                    source: "image://theme/" + encodeURIComponent(task.modelData.iconName)
                    fillMode: Image.PreserveAspectFit
                }
                Text {
                    anchors.fill: parent; anchors.margins: 9
                    anchors.rightMargin: closeTask.visible ? 29 : 9
                    visible: !Controller.panelTaskIcons
                    text: task.modelData.name
                    textFormat: Text.PlainText
                    color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 10
                    verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight
                }
                MouseArea {
                    id: taskMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: mouse => {
                        if (mouse.button === Qt.RightButton) {
                            Notifications.historyVisible = false
                            const center = task.mapToItem(root, task.width / 2, 0).x
                            Controller.openTaskMenu(Object.assign({}, task.modelData, {
                                anchor: Math.max(0, Math.min(1, center / root.width))
                            }))
                        } else if (task.modelData.id) {
                            if (!LayerShell.activateWindow(task.modelData.id)) Controller.focusRunningApp(task.modelData.appId)
                        } else if (task.modelData.desktopId) Applications.launchDesktopId(task.modelData.desktopId)
                    }
                }
                IconButton {
                    id: closeTask; compact: true; label: "×"; width: 25; height: 26
                    anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                    visible: !Controller.panelTaskIcons && !!task.modelData.id && (taskMouse.containsMouse || closeHover.hovered)
                    accessibleName: qsTr("Close window")
                    HoverHandler { id: closeHover }
                    onClicked: LayerShell.closeWindow(task.modelData.id)
                }
                ToolTip.visible: taskMouse.containsMouse && !closeHover.hovered && Controller.panelFlyout !== "task"
                ToolTip.delay: 650
                ToolTip.text: task.modelData.title || task.modelData.name
            }
        }
        Text {
            visible: root.width > 1060 && Controller.panelStyle === "detailed"
            text: "CPU " + Math.round(SystemMonitor.cpuUsage) + "%  ·  RAM " + Math.round(SystemMonitor.memoryUsage) + "%"
            color: Theme.muted(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 10
            TapHandler { onTapped: Controller.toggleStatusCard() }
        }
        Rectangle {
            Layout.preferredWidth: tray.implicitWidth + 10
            Layout.preferredHeight: 36
            radius: 8
            color: Controller.darkTheme ? "#252525" : "#3A3A3A"
            RowLayout {
                id: tray
                anchors.centerIn: parent
                spacing: 4
                IconButton { visible: Controller.panelAppearance.compactTray; compact: true; iconName: "tray-expand"; iconColor: "white"; active: Controller.panelFlyout === "tray"; accessibleName: qsTr("Sistem tepsisi"); onClicked: root.openFlyout("tray") }
                IconButton { objectName: "panelWifi"; visible: !Controller.panelAppearance.compactTray; compact: true; iconName: Controller.wifiEnabled ? "wifi-panel" : "wifi-panel-off"; iconColor: "white"; accessibleName: qsTr("Wi-Fi"); active: Controller.panelFlyout === "wifi"; onClicked: root.openFlyout("wifi") }
                IconButton { objectName: "panelBluetooth"; visible: !Controller.panelAppearance.compactTray; compact: true; iconName: "bluetooth"; iconColor: "white"; accessibleName: qsTr("Bluetooth"); active: Controller.panelFlyout === "bluetooth"; onClicked: root.openFlyout("bluetooth") }
                IconButton { visible: !Controller.panelAppearance.compactTray; compact: true; iconName: "bell"; iconColor: "white"; active: Notifications.historyVisible; accessibleName: qsTr("Notifications"); onClicked: { Controller.closePanelFlyout(); Controller.quickSettingsVisible = false; Notifications.toggleHistory() } }
                Row {
                    visible: DesktopServices.batteryAvailable; spacing: 4
                    Layout.alignment: Qt.AlignVCenter
                    SystemIcon { width: 17; height: 17; name: DesktopServices.pluggedIn ? "bolt" : "battery"; color: "white" }
                    Text { anchors.verticalCenter: parent.verticalCenter; text: DesktopServices.batteryPercent + "%"; color: "white"; font.family: Theme.fontFamily; font.pixelSize: 10 }
                }
                Button {
                    id: clockButton
                    objectName: "panelClock"
                    Accessible.name: qsTr("Date and time")
                    padding: 5
                    contentItem: Column {
                        spacing: 1
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: Controller.clockText; color: "white"; font.family: Theme.fontFamily; font.pixelSize: 12; font.weight: Font.DemiBold }
                        Text { visible: root.width > 600; anchors.horizontalCenter: parent.horizontalCenter; text: Controller.dateText; color: "#E0E0E0"; font.family: Theme.fontFamily; font.pixelSize: 9 }
                    }
                    background: Rectangle { radius: 6; color: Controller.panelFlyout === "clock" ? Theme.accentStrong : clockButton.hovered || clockButton.visualFocus ? "#545454" : "transparent" }
                    onClicked: root.openFlyout("clock")
                }
                IconButton { objectName: "panelQuickSettings"; compact: true; iconName: "sliders"; iconColor: "white"; accessibleName: qsTr("Quick settings"); active: Controller.quickSettingsVisible; onClicked: { Notifications.historyVisible = false; Controller.toggleQuickSettings() } }
            }
        }
    }
}
