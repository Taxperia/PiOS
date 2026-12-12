// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Fidan.Shell

GlassPanel {
    id: root
    property string kind: Controller.panelFlyout
    readonly property bool dark: Controller.darkTheme
    readonly property color ink: Theme.text(dark)
    readonly property color muted: Theme.muted(dark)
    implicitWidth: 340
    implicitHeight: content.implicitHeight + 32
    raised: true
    radius: 16

    function settings(page) {
        Controller.closePanelFlyout()
        Controller.openSettingsPage(page)
    }

    component PanelText: Text {
        color: root.ink
        textFormat: Text.PlainText
        font.family: Theme.fontFamily
        font.pixelSize: 13
    }

    component PanelButton: Button {
        palette.button: Theme.raised(root.dark)
        palette.buttonText: root.ink
        palette.highlight: Theme.accentStrong
    }

    ColumnLayout {
        id: content
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        anchors.margins: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            PanelText {
                Layout.fillWidth: true
                text: root.kind === "wifi" ? qsTr("Wi-Fi") : root.kind === "bluetooth" ? qsTr("Bluetooth") : root.kind === "task" ? Controller.panelTask.name || "" : root.kind === "tray" ? qsTr("Sistem tepsisi") : root.kind === "workspaces" ? qsTr("Çalışma alanları") : qsTr("Date and time")
                elide: Text.ElideRight
                font.pixelSize: 17
                font.weight: Font.DemiBold
            }
            IconButton { compact: true; label: "×"; accessibleName: qsTr("Close"); onClicked: Controller.closePanelFlyout() }
        }

        Loader {
            Layout.fillWidth: true
            sourceComponent: ({wifi: wifi, bluetooth: bluetooth, clock: calendar, task: taskMenu, tray: trayMenu, workspaces: workspaces})[root.kind] ?? null
        }
    }

    Component {
        id: workspaces
        ColumnLayout {
            Repeater {
                model: 3
                PanelButton {
                    required property int index
                    Layout.fillWidth: true
                    highlighted: Controller.activeWorkspace === index + 1
                    text: qsTr("Masaüstü %1").arg(index + 1)
                    onClicked: { Controller.activateWorkspace(index + 1); Controller.closePanelFlyout() }
                }
            }
        }
    }

    Component {
        id: trayMenu
        ColumnLayout {
            PanelButton { Layout.fillWidth: true; text: qsTr("Wi-Fi"); onClicked: Controller.togglePanelFlyout("wifi") }
            PanelButton { Layout.fillWidth: true; text: qsTr("Bluetooth"); onClicked: Controller.togglePanelFlyout("bluetooth") }
            PanelButton { Layout.fillWidth: true; text: qsTr("Bildirimler"); onClicked: { Controller.closePanelFlyout(); Notifications.historyVisible = true } }
        }
    }

    Component {
        id: taskMenu
        ColumnLayout {
            readonly property var task: Controller.panelTask
            PanelButton {
                Layout.fillWidth: true; visible: !!parent.task.desktopId
                text: Controller.panelPins.includes(parent.task.desktopId) ? qsTr("Görev çubuğundan kaldır") : qsTr("Görev çubuğuna sabitle")
                onClicked: { Controller.togglePanelPin(parent.task.desktopId); Controller.closePanelFlyout() }
            }
            PanelButton {
                Layout.fillWidth: true; visible: !!parent.task.id; text: qsTr("Pencereyi kapat")
                onClicked: { LayerShell.closeWindow(parent.task.id); Controller.closePanelFlyout() }
            }
            PanelButton {
                Layout.fillWidth: true; visible: !!parent.task.id && !!parent.task.process; text: qsTr("Görevi sonlandır…")
                onClicked: { Controller.inspectTask(parent.task.process); Controller.closePanelFlyout() }
            }
        }
    }

    Component {
        id: wifi
        ColumnLayout {
            id: wifiMenu
            property string joining: ""
            spacing: 8
            Component.onCompleted: SettingsData.refreshNetwork(Controller.wifiEnabled)
            Connections {
                target: Controller
                function onConnectivityChanged() { SettingsData.refreshNetwork(Controller.wifiEnabled) }
            }
            Switch {
                text: qsTr("Wi-Fi")
                checked: Controller.wifiEnabled
                enabled: Controller.wifiAvailable
                palette.windowText: root.ink
                palette.highlight: Theme.accentStrong
                onToggled: {
                    wifiMenu.joining = ""
                    password.clear()
                    Controller.toggleWifi()
                }
            }
            PanelText {
                Layout.fillWidth: true
                visible: !Controller.wifiEnabled || !Controller.wifiAvailable || SettingsData.networks.length === 0
                text: !Controller.wifiAvailable ? qsTr("No Wi-Fi adapter found") : !Controller.wifiEnabled ? qsTr("Wi-Fi is off")
                    : SettingsData.networkBusy ? qsTr("Scanning for networks…") : qsTr("No nearby networks found")
                color: root.muted
                wrapMode: Text.WordWrap
            }
            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: visible ? Math.min(count, 4) * 38 : 0
                visible: Controller.wifiAvailable && Controller.wifiEnabled && count > 0
                clip: true
                model: SettingsData.networks
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                delegate: ItemDelegate {
                    id: network
                    required property var modelData
                    width: ListView.view.width - 8
                    height: 38
                    text: modelData.ssid
                    enabled: !SettingsData.networkBusy && !SettingsData.actionBusy
                    onClicked: {
                        wifiMenu.joining = ""
                        password.clear()
                        if (modelData.connected) SettingsData.disconnectNetwork()
                        else if (!modelData.security || modelData.security === "--") SettingsData.connectNetwork(modelData.ssid, "")
                        else {
                            wifiMenu.joining = modelData.ssid
                            password.forceActiveFocus()
                        }
                    }
                    background: Rectangle { radius: 7; color: parent.hovered ? Qt.alpha(Theme.accent, .16) : "transparent" }
                    contentItem: RowLayout {
                        PanelText { Layout.fillWidth: true; text: network.modelData.ssid; elide: Text.ElideRight }
                        PanelText { text: network.modelData.connected ? qsTr("Connected") : network.modelData.signal + "%"; color: root.muted; font.pixelSize: 11 }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                visible: wifiMenu.joining.length > 0
                TextField {
                    id: password
                    Layout.fillWidth: true
                    placeholderText: qsTr("Wi-Fi password")
                    echoMode: TextInput.Password
                    palette.text: root.ink
                    palette.base: Theme.raised(root.dark)
                    function join() {
                        if (!length || SettingsData.actionBusy || SettingsData.networkBusy) return
                        SettingsData.connectNetwork(wifiMenu.joining, text)
                        clear()
                        wifiMenu.joining = ""
                    }
                    onAccepted: join()
                }
                PanelButton { text: qsTr("Connect"); enabled: password.length > 0 && !SettingsData.actionBusy && !SettingsData.networkBusy; onClicked: password.join() }
            }
            PanelText {
                Layout.fillWidth: true
                visible: text.length > 0
                text: SettingsData.networkError
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                color: root.dark ? "#FFB3A3" : "#A43138"
            }
            RowLayout {
                Layout.fillWidth: true
                PanelButton { Layout.fillWidth: true; text: qsTr("Wi-Fi settings"); onClicked: root.settings("Network/Wi-Fi") }
                PanelButton { text: qsTr("Refresh"); enabled: Controller.wifiEnabled && !SettingsData.networkBusy; onClicked: SettingsData.refreshNetwork(true) }
            }
        }
    }

    Component {
        id: bluetooth
        ColumnLayout {
            Switch {
                text: qsTr("Bluetooth")
                checked: Controller.bluetoothEnabled
                enabled: Controller.bluetoothAvailable
                palette.windowText: root.ink
                palette.highlight: Theme.accentStrong
                onToggled: Controller.toggleBluetooth()
            }
            PanelText {
                Layout.fillWidth: true
                text: !Controller.bluetoothAvailable ? qsTr("No Bluetooth adapter found") : Controller.bluetoothEnabled ? qsTr("Bluetooth is on") : qsTr("Bluetooth is off")
                color: root.muted
                wrapMode: Text.WordWrap
            }
            PanelButton { Layout.fillWidth: true; text: qsTr("Pair and manage devices"); enabled: Controller.bluetoothEnabled; onClicked: { Controller.closePanelFlyout(); Controller.openSystemTool("bluetooth") } }
            PanelButton { Layout.fillWidth: true; text: qsTr("Bluetooth settings"); onClicked: root.settings("Bluetooth") }
        }
    }

    Component {
        id: calendar
        ColumnLayout {
            id: datePanel
            readonly property date today: {
                const clock = Controller.clockText
                return new Date()
            }
            property int monthOffset: 0
            readonly property date displayed: new Date(today.getFullYear(), today.getMonth() + monthOffset, 1)
            spacing: 8
            PanelText { text: Controller.clockText; font.pixelSize: 45; font.weight: Font.Light }
            PanelText { text: Qt.formatDate(datePanel.today, "dddd, d MMMM yyyy"); color: root.muted }
            RowLayout {
                Layout.fillWidth: true
                PanelText { Layout.fillWidth: true; text: Qt.formatDate(datePanel.displayed, "MMMM yyyy"); font.weight: Font.DemiBold }
                IconButton { compact: true; label: "‹"; accessibleName: qsTr("Previous month"); onClicked: datePanel.monthOffset-- }
                IconButton { compact: true; label: "›"; accessibleName: qsTr("Next month"); onClicked: datePanel.monthOffset++ }
            }
            DayOfWeekRow {
                Layout.fillWidth: true
                locale: Qt.locale()
                delegate: PanelText { required property string shortName; text: shortName; horizontalAlignment: Text.AlignHCenter; color: root.muted; font.pixelSize: 11 }
            }
            MonthGrid {
                Layout.fillWidth: true
                Layout.preferredHeight: 174
                locale: Qt.locale()
                month: datePanel.displayed.getMonth()
                year: datePanel.displayed.getFullYear()
                delegate: Item {
                    required property var model
                    Rectangle { anchors.centerIn: parent; width: 25; height: 25; radius: 7; color: Theme.accentStrong; visible: parent.model.today }
                    PanelText { anchors.centerIn: parent; text: parent.model.day; color: parent.model.today ? "white" : parent.model.month === datePanel.displayed.getMonth() ? root.ink : root.muted }
                }
            }
            PanelButton { Layout.fillWidth: true; text: qsTr("Date and time settings"); onClicked: root.settings("System/date") }
        }
    }
}
