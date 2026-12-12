// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import Fidan.Shell

Window {
    id: window
    property bool configured: false
    readonly property bool autoHide: LayerShell.dockAutoHide
    readonly property bool revealed: !autoHide || edgeHover.hovered || Controller.launcherVisible
    readonly property real fitScale: Math.min(Controller.interfaceScale, dock.horizontal ? (Screen.width-40)/(dock.width+20) : (Screen.height-Theme.panelHeight*Controller.interfaceScale-28)/(dock.height+20))
    readonly property real dockWidth: (dock.width + 20) * fitScale
    readonly property real dockHeight: (dock.height + 20) * fitScale
    width: autoHide && dock.horizontal ? Screen.width : dockWidth
    height: autoHide && !dock.horizontal ? Screen.height : dockHeight
    color: "transparent"
    flags: Qt.FramelessWindowHint
    function position() {
        if (!configured) return
        LayerShell.positionDock(window, Controller.dockPosition, autoHide)
        updateHitArea()
    }
    function updateHitArea() {
        if (configured) LayerShell.setDockHitArea(window, Controller.dockPosition, autoHide, revealed, Math.ceil(dock.horizontal ? dockWidth : dockHeight))
    }
    Component.onCompleted: {
        LayerShell.configure(window, "dock")
        configured = true
        visible = !Controller.previewMode
        position()
    }
    onAutoHideChanged: position()
    onWidthChanged: position()
    onHeightChanged: position()
    onRevealedChanged: updateHitArea()
    onDockWidthChanged: updateHitArea()
    onDockHeightChanged: updateHitArea()
    Connections { target: Controller; function onPreferencesChanged() { window.position() } }
    Item {
        anchors.fill: parent
        clip: true
        HoverHandler { id: edgeHover }
        Dock {
            id: dock
            anchors.centerIn: parent
            scale: window.fitScale
            transform: Translate {
                x: window.revealed || dock.horizontal ? 0 : (Controller.dockPosition === "right" ? window.width : -window.width)
                y: window.revealed || !dock.horizontal ? 0 : window.height
                Behavior on x { NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic } }
                Behavior on y { NumberAnimation { duration: Theme.motionNormal; easing.type: Easing.OutCubic } }
            }
        }
    }
}

