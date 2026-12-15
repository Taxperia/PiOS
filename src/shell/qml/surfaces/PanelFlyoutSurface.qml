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
    property bool configured: false

    function positionFlyout() {
        if (!configured) return
        if (Controller.panelFlyout === "task")
            LayerShell.positionTaskFlyout(window, Controller.panelPosition, Controller.panelTask.anchor ?? 0.5,
                Math.round(Theme.panelHeight * Controller.interfaceScale))
        else
            LayerShell.positionPanelFlyout(window, Controller.panelPosition)
    }

    Component.onCompleted: {
        LayerShell.configure(window, "panel-flyout")
        configured = true
        positionFlyout()
        visible = !Controller.previewMode && Controller.panelFlyout.length > 0
    }
    onWidthChanged: positionFlyout()
    Connections {
        target: Controller
        function onPanelFlyoutChanged() {
            window.positionFlyout()
            window.visible = !Controller.previewMode && Controller.panelFlyout.length > 0
        }
        function onPanelTaskChanged() { window.positionFlyout() }
        function onPreferencesChanged() { window.positionFlyout() }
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
