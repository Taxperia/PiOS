// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Item {
    id: root
    property string name: "apps"
    property color color: "white"
    property real strokeWidth: 1.8
    property int wifiBars: 3

    implicitWidth: 22
    implicitHeight: 22

    // Papirus symbolic icons for the system glyphs; names without an entry
    // keep the drawn fallback below.
    readonly property var themeNames: ({
        "apps": "view-app-grid", "grid": "view-grid", "battery": "battery-good", "bell": "notifications",
        "bluetooth": "bluetooth-active", "chip": "cpu", "board": "cpu", "clipboard": "edit-paste",
        "code": "applications-development", "display": "video-display", "monitor": "video-display",
        "education": "applications-education", "file": "text-x-generic", "folder": "folder",
        "new-folder": "folder-new", "globe": "web-browser", "home": "go-home", "lock": "system-lock-screen", "logout": "system-log-out",
        "media": "applications-multimedia", "media-play": "media-playback-start", "play": "media-playback-start",
        "pause": "media-playback-pause", "next": "media-skip-forward", "previous": "media-skip-backward",
        "menu": "open-menu", "microphone": "audio-input-microphone",
        "microphone-muted": "microphone-sensitivity-muted", "moon": "weather-clear-night",
        "sun": "display-brightness", "music": "audio-x-generic", "palette": "preferences-desktop-theme",
        "personalize": "preferences-desktop-theme", "picture": "image-x-generic", "pin": "view-pin",
        "power": "system-shutdown", "restart": "system-reboot", "refresh": "view-refresh",
        "preferences": "preferences-other", "recent": "document-open-recent", "search": "system-search",
        "select": "edit-select-all", "settings": "emblem-system", "sort": "view-sort-ascending",
        "trash": "user-trash", "copy": "edit-copy", "cut": "edit-cut", "appearance": "preferences-desktop-wallpaper",
        "store": "system-software-install", "temperature": "sensors-temperature",
        "terminal": "utilities-terminal", "user": "avatar-default", "volume": "audio-volume-high",
        "volume-muted": "audio-volume-muted", "wifi": "network-wireless", "bolt": "battery-full",
        "window": "preferences-system"
    })
    readonly property string themeName: themeNames[name] !== undefined ? themeNames[name] + "-symbolic" : ""

    Image {
        anchors.fill: parent
        visible: root.themeName.length > 0
        source: visible ? "image://theme/" + root.themeName + "?color=" + root.color.toString().substring(1) : ""
        sourceSize: Qt.size(Math.max(16, Math.round(width * 2)), Math.max(16, Math.round(height * 2)))
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
    }

    Canvas {
        id: canvas
        visible: root.themeName.length === 0
        anchors.fill: parent
        antialiasing: true

        function line(ctx, points) {
            ctx.beginPath()
            ctx.moveTo(points[0][0], points[0][1])
            for (let i = 1; i < points.length; ++i)
                ctx.lineTo(points[i][0], points[i][1])
            ctx.stroke()
        }

        function roundedRect(ctx, x, y, w, h, r, fill) {
            ctx.beginPath()
            ctx.roundedRect(x, y, w, h, r, r)
            if (fill) ctx.fill(); else ctx.stroke()
        }

        onPaint: {
            const ctx = getContext("2d")
            const w = width
            const h = height
            const sx = w / 24
            const sy = h / 24
            ctx.reset()
            ctx.scale(sx, sy)
            ctx.strokeStyle = root.color
            ctx.fillStyle = root.color
            ctx.lineWidth = root.strokeWidth
            ctx.lineCap = "round"
            ctx.lineJoin = "round"

            if (root.name === "tray-expand") {
                line(ctx, [[5, 14], [12, 7], [19, 14]])
            } else if (root.name === "workspaces") {
                roundedRect(ctx, 3, 6, 12, 12, 2, false)
                line(ctx, [[9, 3], [21, 3], [21, 14], [18, 14]])
            } else if (root.name === "wifi-panel" || root.name === "wifi-panel-off") {
                for (const [index, radius] of [5, 9, 13].entries()) {
                    ctx.globalAlpha = index < root.wifiBars ? 1 : 0.27
                    ctx.beginPath(); ctx.arc(12, 18, radius, 1.24 * Math.PI, 1.76 * Math.PI); ctx.stroke()
                }
                ctx.globalAlpha = 1
                ctx.beginPath(); ctx.arc(12, 18, 1.35, 0, Math.PI * 2); ctx.fill()
                if (root.name === "wifi-panel-off") line(ctx, [[4, 3], [20, 19]])
            } else if (root.name === "close") {
                line(ctx, [[6, 6], [18, 18]])
                line(ctx, [[18, 6], [6, 18]])
            } else if (root.name === "sliders" || root.name === "power-profile") {
                const vertical = root.name === "power-profile"
                if (vertical) { ctx.translate(24, 0); ctx.rotate(Math.PI / 2) }
                for (const [y, x] of [[5, 8], [12, 16], [19, 10]]) {
                    line(ctx, [[3, y], [x - 3, y]]); line(ctx, [[x + 3, y], [21, y]])
                    ctx.beginPath(); ctx.arc(x, y, 2.3, 0, Math.PI * 2); ctx.stroke()
                }
            } else if (root.name === "camera-frame") {
                line(ctx, [[3, 8], [3, 4], [8, 4]]); line(ctx, [[16, 4], [21, 4], [21, 8]])
                line(ctx, [[3, 16], [3, 20], [8, 20]]); line(ctx, [[16, 20], [21, 20], [21, 16]])
                ctx.beginPath(); ctx.arc(12, 12, 3.4, 0, Math.PI * 2); ctx.stroke()
            } else if (root.name === "graphics") {
                roundedRect(ctx, 3, 4, 18, 16, 3, false)
                ctx.beginPath(); ctx.arc(8, 9, 1.35, 0, Math.PI * 2); ctx.fill()
                line(ctx, [[4, 17], [9, 13], [12, 15], [16, 10], [21, 15]])
            } else if (root.name === "user") {
                ctx.beginPath(); ctx.arc(12,8,4,0,Math.PI*2); ctx.fill()
                ctx.beginPath(); ctx.moveTo(4,22); ctx.bezierCurveTo(4,12,20,12,20,22); ctx.quadraticCurveTo(12,25,4,22); ctx.closePath(); ctx.fill()
            } else if (root.name === "code") {
                line(ctx,[[8,6],[3,12],[8,18]]); line(ctx,[[16,6],[21,12],[16,18]]); line(ctx,[[14,4],[10,20]])
            } else if (root.name === "education") {
                line(ctx,[[2,9],[12,4],[22,9],[12,14],[2,9]]); line(ctx,[[6,12],[6,18],[12,21],[18,18],[18,12]]); line(ctx,[[22,9],[22,17]])
            } else if (root.name === "palette") {
                ctx.beginPath(); ctx.moveTo(13,21); ctx.bezierCurveTo(1,23,0,8,7,4); ctx.bezierCurveTo(16,-1,25,8,20,14); ctx.bezierCurveTo(18,16,13,12,12,16); ctx.bezierCurveTo(11,18,16,19,13,21); ctx.stroke()
                for (const p of [[6,10],[10,6],[15,6],[19,10]]) { ctx.beginPath(); ctx.arc(p[0],p[1],1,0,Math.PI*2); ctx.fill() }
            } else if (root.name === "media") {
                roundedRect(ctx,4,4,16,16,3,false); line(ctx,[[10,8],[16,12],[10,16],[10,8]])
            } else if (root.name === "preferences") {
                for (const p of [[6,8],[12,16],[18,10]]) { line(ctx,[[3,p[0]],[21,p[0]]]); ctx.clearRect(p[1]-3,p[0]-3,6,6); ctx.beginPath(); ctx.arc(p[1],p[0],2,0,Math.PI*2); ctx.stroke() }
            } else if (root.name === "pin") {
                line(ctx,[[8,3],[17,3],[16,10],[20,14],[5,14],[9,10],[8,3]]); line(ctx,[[12,14],[12,22]])
            } else if (root.name === "recent") {
                ctx.beginPath(); ctx.arc(12,12,8,Math.PI*1.2,Math.PI*2.95); ctx.stroke(); line(ctx,[[3,3],[3,9],[9,9]]); line(ctx,[[12,7],[12,12],[16,14]])
            } else if (root.name === "home") {
                line(ctx, [[4,11],[12,4],[20,11]])
                ctx.beginPath(); ctx.moveTo(6.5,10); ctx.lineTo(6.5,20); ctx.lineTo(17.5,20); ctx.lineTo(17.5,10); ctx.stroke()
                roundedRect(ctx, 10,14,4,6,1,false)
            } else if (root.name === "terminal") {
                line(ctx, [[5,7],[10,12],[5,17]])
                line(ctx, [[12,17],[19,17]])
            } else if (root.name === "folder") {
                ctx.beginPath(); ctx.moveTo(3,7); ctx.lineTo(9,7); ctx.lineTo(11,9); ctx.lineTo(21,9); ctx.lineTo(20,19); ctx.lineTo(4,19); ctx.closePath(); ctx.fill()
                roundedRect(ctx,3,6,7,4,1,true)
            } else if (root.name === "new-folder") {
                ctx.beginPath(); ctx.moveTo(3,7); ctx.lineTo(9,7); ctx.lineTo(11,9); ctx.lineTo(21,9); ctx.lineTo(20,19); ctx.lineTo(4,19); ctx.closePath(); ctx.stroke()
                roundedRect(ctx,3,6,7,4,1,false); line(ctx,[[12,12],[12,17]]); line(ctx,[[9.5,14.5],[14.5,14.5]])
            } else if (root.name === "file") {
                ctx.beginPath(); ctx.moveTo(6,3); ctx.lineTo(14,3); ctx.lineTo(19,8); ctx.lineTo(19,21); ctx.lineTo(6,21); ctx.closePath(); ctx.stroke()
                line(ctx,[[14,3],[14,8],[19,8]])
            } else if (root.name === "clipboard") {
                roundedRect(ctx,5,6,14,15,2,false); roundedRect(ctx,9,3,6,5,2,false)
            } else if (root.name === "globe") {
                ctx.beginPath(); ctx.arc(12,12,8.5,0,Math.PI*2); ctx.stroke()
                ctx.beginPath(); ctx.ellipse(12,12,4,8.5,0,0,Math.PI*2); ctx.stroke()
                line(ctx, [[4,12],[20,12]])
            } else if (root.name === "store") {
                roundedRect(ctx,4,8,16,12,2,true)
                ctx.strokeStyle = root.color; ctx.fillStyle = "transparent"
                ctx.beginPath(); ctx.arc(12,8,4,Math.PI,Math.PI*2); ctx.stroke()
                ctx.fillStyle = "#EB4D62"; roundedRect(ctx,7,11,10,6,1,true)
            } else if (root.name === "play") {
                roundedRect(ctx,3,3,18,18,4,true)
                ctx.fillStyle = "white"; ctx.beginPath(); ctx.moveTo(10,8); ctx.lineTo(16,12); ctx.lineTo(10,16); ctx.closePath(); ctx.fill()
            } else if (root.name === "chip") {
                roundedRect(ctx,6,6,12,12,2,false); roundedRect(ctx,9,9,6,6,1,false)
                for (let i=0;i<4;i++) { line(ctx, [[8+i*3,3],[8+i*3,6]]); line(ctx, [[8+i*3,18],[8+i*3,21]]); line(ctx, [[3,8+i*3],[6,8+i*3]]); line(ctx, [[18,8+i*3],[21,8+i*3]]) }
            } else if (root.name === "apps" || root.name === "grid") {
                for (let y=0;y<3;y++) for (let x=0;x<3;x++) roundedRect(ctx,5+x*6,5+y*6,3,3,0.8,true)
            } else if (root.name === "search") {
                ctx.beginPath(); ctx.arc(10.5,10.5,5.5,0,Math.PI*2); ctx.stroke(); line(ctx, [[15,15],[20,20]])
            } else if (root.name === "picture") {
                roundedRect(ctx,3,4,18,16,2,false); ctx.beginPath(); ctx.arc(8,9,2,0,Math.PI*2); ctx.stroke()
                line(ctx,[[5,18],[10,13],[13,16],[16,12],[20,17]])
            } else if (root.name === "activity") {
                line(ctx, [[2,13], [7,13], [10,6], [14,18], [17,10], [19,13], [22,13]])
            } else if (root.name === "display" || root.name === "monitor") {
                roundedRect(ctx,3,4,18,13,2,false); line(ctx,[[12,17],[12,21]]); line(ctx,[[8,21],[16,21]])
            } else if (root.name === "sort") {
                ctx.beginPath(); ctx.arc(5,6,1.5,0,Math.PI*2); ctx.fill(); line(ctx,[[9,6],[20,6]])
                ctx.beginPath(); ctx.arc(5,12,1.5,0,Math.PI*2); ctx.fill(); line(ctx,[[9,12],[17,12]])
                ctx.beginPath(); ctx.arc(5,18,1.5,0,Math.PI*2); ctx.fill(); line(ctx,[[9,18],[20,18]])
            } else if (root.name === "refresh") {
                ctx.beginPath(); ctx.arc(12,12,8,0.25,Math.PI*1.55); ctx.stroke(); line(ctx,[[4,6],[4,12],[9,9]])
                ctx.beginPath(); ctx.arc(12,12,8,Math.PI*1.25,Math.PI*2.05); ctx.stroke(); line(ctx,[[20,18],[20,12],[15,15]])
            } else if (root.name === "personalize") {
                ctx.beginPath(); ctx.moveTo(5,19); ctx.quadraticCurveTo(7,11,18,5); ctx.quadraticCurveTo(17,15,9,18); ctx.closePath(); ctx.stroke()
                line(ctx,[[6,20],[13,12]])
            } else if (root.name === "wifi") {
                ctx.beginPath(); ctx.arc(12,18,1.5,0,Math.PI*2); ctx.fill()
                ctx.beginPath(); ctx.arc(12,18,6,Math.PI*1.2,Math.PI*1.8); ctx.stroke()
                ctx.beginPath(); ctx.arc(12,18,10,Math.PI*1.2,Math.PI*1.8); ctx.stroke()
            } else if (root.name === "bluetooth") {
                line(ctx, [[12,3],[17,8],[8,17],[12,21],[12,3],[17,8],[7,15]])
            } else if (root.name === "moon") {
                ctx.beginPath(); ctx.arc(11,11,8,0,Math.PI*2); ctx.fill()
                ctx.globalCompositeOperation = "destination-out"; ctx.beginPath(); ctx.arc(15,8,7,0,Math.PI*2); ctx.fill(); ctx.globalCompositeOperation = "source-over"
            } else if (root.name === "bolt") {
                ctx.beginPath(); ctx.moveTo(13,2); ctx.lineTo(5,14); ctx.lineTo(11,14); ctx.lineTo(9,22); ctx.lineTo(19,10); ctx.lineTo(13,10); ctx.closePath(); ctx.fill()
            } else if (root.name === "lock") {
                roundedRect(ctx,5,10,14,11,2,false); ctx.beginPath(); ctx.arc(12,10,4,Math.PI,Math.PI*2); ctx.stroke(); roundedRect(ctx,11,14,2,4,1,true)
            } else if (root.name === "restart") {
                ctx.beginPath(); ctx.arc(12,13,7,Math.PI*0.15,Math.PI*1.85); ctx.stroke(); line(ctx,[[5,7],[5,13],[10,10]])
            } else if (root.name === "power") {
                line(ctx,[[12,3],[12,12]]); ctx.beginPath(); ctx.arc(12,13,8,Math.PI*1.7,Math.PI*1.3); ctx.stroke()
            } else if (root.name === "volume" || root.name === "volume-muted") {
                ctx.beginPath(); ctx.moveTo(4,10); ctx.lineTo(8,10); ctx.lineTo(13,6); ctx.lineTo(13,18); ctx.lineTo(8,14); ctx.lineTo(4,14); ctx.closePath(); ctx.fill()
                if (root.name === "volume-muted") {
                    line(ctx, [[17,9],[22,15]]); line(ctx, [[22,9],[17,15]])
                } else {
                    ctx.beginPath(); ctx.arc(12,12,6,-0.7,0.7); ctx.stroke(); ctx.beginPath(); ctx.arc(12,12,9,-0.7,0.7); ctx.stroke()
                }
            } else if (root.name === "microphone" || root.name === "microphone-muted") {
                roundedRect(ctx,9,3,6,11,3,false)
                ctx.beginPath(); ctx.arc(12,12,6,0,Math.PI); ctx.stroke()
                line(ctx,[[6,12],[6,10]]); line(ctx,[[18,12],[18,10]]); line(ctx,[[12,18],[12,22]]); line(ctx,[[9,22],[15,22]])
                if (root.name === "microphone-muted") line(ctx,[[3,3],[21,21]])
            } else if (root.name === "battery") {
                roundedRect(ctx,3,6,17,12,2,false); roundedRect(ctx,20,9,2,6,1,true); roundedRect(ctx,6,9,9,6,1,true)
            } else if (root.name === "music") {
                line(ctx,[[9,17],[9,5],[19,3],[19,15]]); line(ctx,[[9,8],[19,6]])
                ctx.beginPath(); ctx.ellipse(6,18,3,2,0,0,Math.PI*2); ctx.fill()
                ctx.beginPath(); ctx.ellipse(16,16,3,2,0,0,Math.PI*2); ctx.fill()
            } else if (root.name === "media-play") {
                ctx.beginPath(); ctx.moveTo(7,4); ctx.lineTo(20,12); ctx.lineTo(7,20); ctx.closePath(); ctx.fill()
            } else if (root.name === "pause") {
                roundedRect(ctx,6,5,4,14,1,true); roundedRect(ctx,14,5,4,14,1,true)
            } else if (root.name === "previous" || root.name === "next") {
                if (root.name === "previous") { ctx.translate(24,0); ctx.scale(-1,1) }
                ctx.beginPath(); ctx.moveTo(5,5); ctx.lineTo(16,12); ctx.lineTo(5,19); ctx.closePath(); ctx.fill()
                roundedRect(ctx,17,5,3,14,1,true)
            } else if (root.name === "window") {
                roundedRect(ctx,3,4,18,16,2,false); line(ctx,[[3,9],[21,9]]); line(ctx,[[6,6],[8,6]])
            } else if (root.name === "select") {
                line(ctx,[[3,9],[3,3],[9,3]]); line(ctx,[[15,3],[21,3],[21,9]])
                line(ctx,[[21,15],[21,21],[15,21]]); line(ctx,[[9,21],[3,21],[3,15]])
            } else if (root.name === "sun") {
                ctx.beginPath(); ctx.arc(12,12,3.5,0,Math.PI*2); ctx.stroke()
                for (let i=0;i<8;i++) { const a=i*Math.PI/4; line(ctx,[[12+6*Math.cos(a),12+6*Math.sin(a)],[12+9*Math.cos(a),12+9*Math.sin(a)]]) }
            } else if (root.name === "bell") {
                ctx.beginPath(); ctx.moveTo(6,16); ctx.quadraticCurveTo(8,14,8,10); ctx.arc(12,10,4,Math.PI,0); ctx.quadraticCurveTo(16,14,18,16); ctx.closePath(); ctx.stroke(); line(ctx,[[10,19],[14,19]])
            } else if (root.name === "menu") {
                for (let i=0;i<4;i++) { const a=i*Math.PI/2; ctx.beginPath(); ctx.arc(12+5*Math.cos(a),12+5*Math.sin(a),2.6,0,Math.PI*2); ctx.fill() }
                ctx.beginPath(); ctx.arc(12,12,2.8,0,Math.PI*2); ctx.fill()
            } else if (root.name === "temperature") {
                roundedRect(ctx,10,3,4,13,2,false); ctx.beginPath(); ctx.arc(12,18,4,0,Math.PI*2); ctx.fill(); roundedRect(ctx,11,7,2,10,1,true)
            } else if (root.name === "settings") {
                ctx.beginPath(); ctx.arc(12,12,4,0,Math.PI*2); ctx.stroke()
                ctx.beginPath(); ctx.arc(12,12,8,0,Math.PI*2); ctx.stroke()
                for (let i=0;i<8;i++) { const a=i*Math.PI/4; line(ctx,[[12+8*Math.cos(a),12+8*Math.sin(a)],[12+10*Math.cos(a),12+10*Math.sin(a)]]) }
            } else if (root.name === "board") {
                roundedRect(ctx,3,5,18,14,2,true); ctx.fillStyle="#12271E"; roundedRect(ctx,7,8,7,7,1,true); ctx.fillStyle=root.color; roundedRect(ctx,16,7,3,3,0.5,true); roundedRect(ctx,16,12,3,2,0.5,true)
            } else {
                ctx.beginPath(); ctx.arc(12,12,7,0,Math.PI*2); ctx.stroke()
            }
        }

        Connections {
            target: root
            function onNameChanged() { canvas.requestPaint() }
            function onColorChanged() { canvas.requestPaint() }
            function onStrokeWidthChanged() { canvas.requestPaint() }
            function onWifiBarsChanged() { canvas.requestPaint() }
        }
    }
}
