// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Fidan.Shell

GlassPanel {
    id: root
    implicitWidth: 320
    implicitHeight: Math.min(maximumHeight, settingsColumn.implicitHeight + 28)
    property real maximumHeight: 620
    property bool mixerExpanded: false
    raised: true
    radius: 17
    clip: true

    property string pendingPowerAction: ""

    component QuickAction: Button {
        id: action
        property string glyph
        property bool selected: false
        implicitHeight: 42
        leftPadding: 10; rightPadding: 10
        opacity: enabled ? 1 : .45
        background: Rectangle {
            radius: 8
            color: action.selected ? Qt.alpha(Theme.accent, .18) : action.hovered || action.visualFocus
                ? (Controller.darkTheme ? "#363636" : "#E0E0E0") : (Controller.darkTheme ? "#272727" : "#F1F1F1")
            border.width: 1
            border.color: action.visualFocus ? Theme.accent : Theme.border(Controller.darkTheme)
        }
        contentItem: RowLayout {
            spacing: 8
            SystemIcon { Layout.preferredWidth: 18; Layout.preferredHeight: 18; name: action.glyph; color: Theme.text(Controller.darkTheme) }
            Text { Layout.fillWidth: true; text: action.text; color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 12; font.weight: Font.DemiBold; elide: Text.ElideRight }
        }
    }

    component ToggleTile: Rectangle {
        id: tile
        property string iconName: ""
        property string title: ""
        property string subtitle: ""
        property bool checked: false
        property bool available: true
        signal clicked
        width: 141
        height: 62
        radius: 11
        opacity: available ? 1.0 : 0.46
        color: checked ? Qt.alpha(Theme.accent, Controller.darkTheme ? .28 : .2) : Controller.darkTheme
            ? (tileMouse.containsMouse ? "#363636" : "#272727")
            : (tileMouse.containsMouse ? "#DCDCDC" : "#E6E6E6")
        border.width: 1
        border.color: checked ? Qt.alpha(Theme.accent, .55) : Theme.border(Controller.darkTheme)

        Row {
            anchors.fill: parent
            anchors.margins: 9
            spacing: 9
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 34; height: 34; radius: 9
                color: tile.checked ? Theme.accentStrong : (Controller.darkTheme ? "#3A3A3A" : "#D5D5D5")
                SystemIcon { anchors.centerIn: parent; width: 19; height: 19; name: tile.iconName; color: tile.checked ? "white" : Theme.text(Controller.darkTheme) }
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                width: 78
                spacing: 3
                Text { width: parent.width; text: tile.title; elide: Text.ElideRight; color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 11; font.weight: Font.DemiBold }
                Text { width: parent.width; text: tile.subtitle; elide: Text.ElideRight; color: Theme.muted(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 9 }
            }
        }
        MouseArea { id: tileMouse; anchors.fill: parent; enabled: tile.available; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: tile.clicked() }
        Behavior on color { ColorAnimation { duration: Theme.motionFast } }
    }

    component SettingSlider: Row {
        id: setting
        property string iconName: ""
        property real settingValue: 50
        property bool muted: false
        signal moved(real value)
        signal iconClicked
        width: 292
        height: 34
        spacing: 7

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 28; height: 28; radius: 7
            color: sliderIconMouse.containsMouse ? Controller.themeColor("#34433E", Controller.themeMode, Controller.darkTheme) : "transparent"
            SystemIcon { anchors.centerIn: parent; width: 17; height: 17; name: setting.iconName; color: setting.muted ? Theme.muted(Controller.darkTheme) : Theme.text(Controller.darkTheme) }
            MouseArea { id: sliderIconMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: setting.iconClicked() }
        }
        Slider {
            id: slider
            anchors.verticalCenter: parent.verticalCenter
            width: 218
            from: setting.iconName === "sun" ? 1 : 0
            to: 100
            value: setting.settingValue
            onMoved: setting.moved(value)
            background: Rectangle {
                x: slider.leftPadding
                y: slider.topPadding + slider.availableHeight / 2 - height / 2
                width: slider.availableWidth
                height: 6
                radius: 3
                color: Controller.darkTheme ? Controller.themeColor("#394640", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#CDDAD2", Controller.themeMode, Controller.darkTheme)
                Rectangle { width: slider.visualPosition * parent.width; height: parent.height; radius: 3; color: setting.muted ? Controller.themeColor("#718079", Controller.themeMode, Controller.darkTheme) : Theme.accent }
            }
            handle: Rectangle {
                x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
                y: slider.topPadding + slider.availableHeight / 2 - height / 2
                width: 15; height: 15; radius: 8
                color: setting.muted ? Controller.themeColor("#A0ACA6", Controller.themeMode, Controller.darkTheme) : Theme.accent
                border.width: 2
                border.color: Controller.themeColor("#DDFBE5", Controller.themeMode, Controller.darkTheme)
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            width: 32
            horizontalAlignment: Text.AlignRight
            text: Math.round(setting.settingValue) + "%"
            color: Theme.muted(Controller.darkTheme)
            font.family: Theme.fontFamily
            font.pixelSize: 9
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: settingsColumn.implicitHeight + 28
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
    Column {
        id: settingsColumn
        x: 14; y: 14
        width: parent.width - 28
        spacing: 10

        Row {
            width: parent.width
            height: 28
            Text { width: parent.width - closeButton.width; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Quick Settings"); color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 13; font.weight: Font.Bold }
            IconButton { id: closeButton; compact: true; label: "×"; accessibleName: qsTr("Close"); onClicked: Controller.quickSettingsVisible = false }
        }

        Grid {
            columns: 2
            spacing: 10
            ToggleTile { iconName: "wifi"; title: qsTr("Wi-Fi"); available: Controller.wifiAvailable; subtitle: !available ? qsTr("Unavailable") : checked ? qsTr("On") : qsTr("Off"); checked: Controller.wifiEnabled; onClicked: Controller.toggleWifi() }
            ToggleTile { iconName: "bluetooth"; title: qsTr("Bluetooth"); available: Controller.bluetoothAvailable; subtitle: !available ? qsTr("Unavailable") : checked ? qsTr("On") : qsTr("Off"); checked: Controller.bluetoothEnabled; onClicked: Controller.toggleBluetooth() }
            ToggleTile { iconName: "moon"; title: qsTr("Dark Mode"); subtitle: checked ? qsTr("On") : qsTr("Off"); checked: Controller.darkTheme; onClicked: Controller.darkTheme = !Controller.darkTheme }
            ToggleTile {
                iconName: "power-profile"
                title: qsTr("Power Mode")
                available: Controller.powerProfilesAvailable
                subtitle: available ? Controller.powerProfile : qsTr("Unavailable")
                checked: available
                onClicked: Controller.cyclePowerProfile()
            }
        }

        Rectangle { width: parent.width; height: 1; color: Theme.border(Controller.darkTheme); opacity: 0.7 }

        SettingSlider {
            visible: Controller.brightnessAvailable
            iconName: "sun"
            settingValue: Controller.brightness
            onMoved: value => Controller.brightness = Math.round(value)
        }
        SettingSlider {
            visible: Controller.audioAvailable
            iconName: "volume"
            muted: Controller.volumeMuted
            settingValue: Controller.volumeMuted ? 0 : Controller.volume
            onMoved: value => Controller.volume = Math.round(value)
            onIconClicked: Controller.toggleVolumeMute()
        }

        Row {
            width: parent.width; height: 32
            visible: DesktopServices.microphoneAvailable
            spacing: 8
            IconButton {
                objectName: "microphoneToggle"
                compact: true; iconName: DesktopServices.microphoneMuted ? "microphone-muted" : "microphone"
                active: !DesktopServices.microphoneMuted
                accessibleName: qsTr("Toggle microphone mute")
                onClicked: DesktopServices.toggleMicrophoneMute()
            }
            Text { anchors.verticalCenter: parent.verticalCenter; text: DesktopServices.microphoneMuted ? qsTr("Microphone off") : qsTr("Microphone on"); color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 11 }
        }
        QuickAction {
            objectName: "audioMixerToggle"
            width: parent.width
            visible: Controller.audioAvailable
            glyph: "sliders"
            selected: root.mixerExpanded
            text: root.mixerExpanded ? qsTr("Hide audio mixer") : qsTr("Outputs and application volume")
            onClicked: { root.mixerExpanded = !root.mixerExpanded; if (root.mixerExpanded) DesktopServices.refreshAudio() }
        }
        AudioMixer { width: parent.width; visible: root.mixerExpanded }
        QuickAction {
            width: parent.width
            glyph: "camera-frame"
            text: qsTr("Take a screenshot")
            onClicked: { Controller.quickSettingsVisible = false; DesktopServices.screenshotVisible = true }
        }

        Loader {
            width: parent.width
            visible: active
            active: DesktopServices.media.playing === true
            sourceComponent: Component { MediaCard {} }
        }

        Row {
            width: parent.width; height: 30; spacing: 7
            visible: DesktopServices.batteryAvailable
            SystemIcon { anchors.verticalCenter: parent.verticalCenter; width: 18; height: 18; name: DesktopServices.pluggedIn ? "bolt" : "battery"; color: DesktopServices.batteryPercent <= 20 && !DesktopServices.pluggedIn ? Controller.themeColor("#EBA165", Controller.themeMode, Controller.darkTheme) : Theme.accent }
            Text { anchors.verticalCenter: parent.verticalCenter; text: DesktopServices.batteryPercent + "% · " + (DesktopServices.charging ? qsTr("Charging") : DesktopServices.pluggedIn ? qsTr("External power") : qsTr("On battery")); color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 11 }
        }
        Rectangle { width: parent.width; height: 1; color: Theme.border(Controller.darkTheme); opacity: 0.7 }

        Row {
            width: parent.width
            spacing: 8
            Repeater {
                model: [
                    { title: qsTr("Lock"), icon: "lock", action: "lock" },
                    { title: qsTr("Restart"), icon: "restart", action: "restart" },
                    { title: qsTr("Shut Down"), icon: "power", action: "shutdown" }
                ]
                Rectangle {
                    required property var modelData
                    property bool available: modelData.action === "lock" ? Controller.lockAvailable : Controller.powerActionsAvailable
                    width: (parent.width - 16) / 3
                    height: 62
                    radius: 10
                    color: Controller.darkTheme
                        ? (actionMouse.containsMouse ? "#404040" : "#292929")
                        : (actionMouse.containsMouse ? "#DCDCDC" : "#E6E6E6")
                    border.width: 1
                    border.color: Theme.border(Controller.darkTheme)
                    opacity: available ? 1.0 : 0.42
                    Column {
                        anchors.centerIn: parent
                        spacing: 6
                        SystemIcon { anchors.horizontalCenter: parent.horizontalCenter; width: 18; height: 18; name: modelData.icon; color: Theme.text(Controller.darkTheme) }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.title; color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 10 }
                    }
                    MouseArea {
                        id: actionMouse
                        anchors.fill: parent
                        enabled: parent.available
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (modelData.action === "lock") {
                                Controller.lockSession()
                            } else {
                                root.pendingPowerAction = modelData.action
                            }
                        }
                    }
                }
            }
        }
    }

    }

    Rectangle {
        anchors.fill: parent
        visible: root.pendingPowerAction.length > 0
        z: 20
        radius: root.radius
        color: Controller.darkTheme ? "#F2191919" : "#FAF8F8F8"

        Column {
            anchors.centerIn: parent
            width: parent.width - 46
            spacing: 14
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 54; height: 54; radius: 16
                color: Controller.darkTheme ? "#303030" : "#E7E7E7"
                SystemIcon { anchors.centerIn: parent; width: 27; height: 27; name: root.pendingPowerAction === "restart" ? "restart" : "power"; color: Theme.accent }
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: root.pendingPowerAction === "restart" ? qsTr("Restart this device?") : qsTr("Shut down this device?")
                color: Theme.text(Controller.darkTheme)
                font.family: Theme.fontFamily
                font.pixelSize: 16
                font.weight: Font.Bold
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: qsTr("Save your work before continuing.")
                color: Theme.muted(Controller.darkTheme)
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 10
                Rectangle {
                    width: 105; height: 36; radius: 8; color: Controller.darkTheme ? (cancelMouse.containsMouse ? Controller.themeColor("#35443F", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#26332F", Controller.themeMode, Controller.darkTheme)) : (cancelMouse.containsMouse ? Controller.themeColor("#D3E4DA", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#E1EBE6", Controller.themeMode, Controller.darkTheme)); border.width: 1; border.color: Theme.border(Controller.darkTheme)
                    Text { anchors.centerIn: parent; text: qsTr("Cancel"); color: Theme.text(Controller.darkTheme); font.family: Theme.fontFamily; font.pixelSize: 10 }
                    MouseArea { id: cancelMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.pendingPowerAction = "" }
                }
                Rectangle {
                    width: 105; height: 36; radius: 8; color: confirmMouse.containsMouse ? Controller.themeColor("#D85A5A", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#B84343", Controller.themeMode, Controller.darkTheme)
                    Text { anchors.centerIn: parent; text: root.pendingPowerAction === "restart" ? qsTr("Restart") : qsTr("Shut Down"); color: "white"; font.family: Theme.fontFamily; font.pixelSize: 10; font.weight: Font.DemiBold }
                    MouseArea {
                        id: confirmMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            const action = root.pendingPowerAction
                            root.pendingPowerAction = ""
                            if (Controller.mockMode) {
                                Notifications.Notify("Project Fidan", 0, "", action === "restart" ? qsTr("Restart requested") : qsTr("Shutdown requested"), qsTr("The real device will perform this action."), [], {}, 3500)
                            }
                            Controller.requestPowerAction(action)
                            Controller.quickSettingsVisible = false
                        }
                    }
                }
            }
        }
    }
}
