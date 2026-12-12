// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Fidan.Shell

Window {
    id: window
    readonly property real popupScale: Math.min(Controller.interfaceScale,
        (Screen.height - 100) / content.height, (Screen.width - 24) / content.width)
    width: Math.round(content.width * popupScale)
    height: Math.round(content.height * popupScale)
    color: "transparent"
    flags: Qt.FramelessWindowHint

    Component.onCompleted: {
        LayerShell.configure(window, "panel-flyout")
        LayerShell.positionPanelFlyout(window, Controller.panelPosition)
        visible = !Controller.previewMode && Controller.panelFlyout.length > 0
    }
    Connections {
        target: Controller
        function onPanelFlyoutChanged() { window.visible = !Controller.previewMode && Controller.panelFlyout.length > 0 }
        function onPreferencesChanged() { LayerShell.positionPanelFlyout(window, Controller.panelPosition) }
    }
    Item {
        id: content
        width: flyout.implicitWidth + 16
        height: flyout.implicitHeight + 16
        anchors.centerIn: parent
        scale: window.popupScale
        PanelFlyout { id: flyout; anchors.fill: parent; anchors.margins: 8; kind: Controller.previewMode ? "" : Controller.panelFlyout }
        Shortcut { sequence: "Escape"; enabled: window.visible; onActivated: Controller.closePanelFlyout() }
    }
}
