// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtQuick.Window

ApplicationWindow {
    id: root
    width: Math.min(1120, Screen.width - 110); height: Math.min(740, Screen.height - 110)
    minimumWidth: 900; minimumHeight: 580
    x: Math.max(78, (Screen.width - width) / 2); y: Math.max(40, (Screen.height - height) / 2)
    visible: true; title: qsTr("PiProtect"); color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint
    font.family: "Inter"

    readonly property bool maximized: visibility === Window.Maximized
    readonly property color bg: UiStyle.dark ? "#151515" : "#F4F4F4"
    readonly property color panel: UiStyle.dark ? "#1E1E1E" : "#ffffff"
    readonly property color raised: UiStyle.dark ? "#242424" : "#F8F8F8"
    readonly property color line: UiStyle.dark ? "#3B3B3B" : "#DCDCDC"
    readonly property color ink: UiStyle.dark ? "#F1F1F1" : "#232323"
    readonly property color muted: UiStyle.dark ? "#ABABAB" : "#606060"
    readonly property color accent: UiStyle.accent
    readonly property color warn: UiStyle.dark ? "#f2c66d" : "#a86a00"
    readonly property color bad: UiStyle.dark ? "#ff8f98" : "#b52f3b"
    readonly property color blue: UiStyle.dark ? "#79b7ff" : "#246cc0"
    property string page: InitialPage
    property int threshold: 10
    property url scanDirectory: ""
    property bool startedScan: false
    property var selectedCleanup: ({})

    readonly property real memoryUsed: ProtectBackend.memoryTotal - ProtectBackend.memoryAvailable
    readonly property real memoryPercent: ProtectBackend.memoryTotal > 0 ? 100 * memoryUsed / ProtectBackend.memoryTotal : 0
    readonly property real diskPercent: ProtectBackend.diskTotal > 0 ? 100 * (ProtectBackend.diskTotal - ProtectBackend.diskFree) / ProtectBackend.diskTotal : 0

    function size(bytes) { return ProtectBackend.formatSize(bytes) }
    function stateColor(state) { return state === "ok" ? accent : state === "warn" ? warn : state === "bad" ? bad : blue }
    function stateSymbol(state) { return state === "ok" ? "✓" : state === "warn" ? "!" : state === "bad" ? "×" : "i" }
    function toggleMaximized() { if (maximized) showNormal(); else showMaximized() }
    function cleanupTotal() {
        let total = 0
        for (const item of ProtectBackend.cleanupItems) if (selectedCleanup[item.key] && item.size > 0) total += item.size
        return total
    }
    function selectedKeys() { return ProtectBackend.cleanupItems.filter(item => selectedCleanup[item.key]).map(item => item.key) }
    function resetSelection() {
        const selection = {}
        for (const item of ProtectBackend.cleanupItems) selection[item.key] = item.selected
        selectedCleanup = selection
    }
    function quickCare() { page = "storage"; ProtectBackend.analyzeCleanup() }
    FolderDialog {
        id: scanFolder
        title: qsTr("Taranacak klasörü seç")
        onAccepted: { root.scanDirectory = selectedFolder; root.startedScan = false }
    }

    Component.onCompleted: { ProtectBackend.checkProtection(); ProtectBackend.analyzeCleanup() }
    Connections { target: ProtectBackend; function onCleanupChanged() { root.resetSelection() } }

    component Label: Text { color: root.ink; font.family: "Inter"; font.pixelSize: 12; elide: Text.ElideRight }
    component Icon: Image {
        property string name
        source: "image://theme/" + name + "?theme=" + (UiStyle.dark ? "dark" : "light")
        sourceSize.width: 32; sourceSize.height: 32; fillMode: Image.PreserveAspectFit
    }
    component Action: Button {
        id: action
        property bool primary: false
        property bool danger: false
        implicitHeight: 34; implicitWidth: contentItem.implicitWidth + 26
        hoverEnabled: true
        background: Rectangle {
            radius: 8
            color: !action.enabled ? root.line : action.danger ? (UiStyle.dark ? "#4a292c" : "#ffe8e9") : action.primary ? root.accent : action.hovered ? (UiStyle.dark ? "#353535" : "#E9E9E9") : root.panel
            border.color: action.danger ? (UiStyle.dark ? "#744148" : "#efb7bd") : action.primary ? root.accent : root.line
        }
        contentItem: Text {
            text: action.text; color: !action.enabled ? root.muted : action.danger ? root.bad : action.primary ? (UiStyle.dark ? "#FFFFFF" : "white") : root.ink
            font.family: "Inter"; font.pixelSize: 11; font.weight: Font.Medium
            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        }
    }
    component WindowControl: Rectangle {
        id: control
        property string symbol
        property bool destructive: false
        signal invoked()
        width: 44; height: 42
        color: mouse.containsMouse ? (destructive ? "#bd3e4b" : root.line) : "transparent"
        Label { anchors.centerIn: parent; text: control.symbol; font.pixelSize: 17; color: control.destructive && mouse.containsMouse ? "white" : root.ink }
        MouseArea { id: mouse; anchors.fill: parent; hoverEnabled: true; onClicked: control.invoked() }
    }
    component Card: Rectangle { color: root.panel; radius: 14; border.color: root.line }
    component Ring: Canvas {
        id: ring
        property real value: 0
        property color tint: root.accent
        property string centerText
        property string caption
        width: 132; height: 132
        onValueChanged: requestPaint()
        onTintChanged: requestPaint()
        Connections { target: UiStyle; function onChanged() { ring.requestPaint() } }
        onPaint: {
            const ctx = getContext("2d"); ctx.reset(); ctx.lineWidth = 11; ctx.lineCap = "round"
            ctx.strokeStyle = root.line; ctx.beginPath(); ctx.arc(width/2, height/2, width/2 - 9, 0, 2*Math.PI); ctx.stroke()
            ctx.strokeStyle = ring.tint; ctx.beginPath()
            ctx.arc(width/2, height/2, width/2 - 9, -Math.PI/2, -Math.PI/2 + 2*Math.PI*Math.max(0, Math.min(100, ring.value))/100); ctx.stroke()
        }
        Column {
            anchors.centerIn: parent; spacing: 1
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: ring.centerText; font.pixelSize: 26; font.weight: Font.DemiBold; color: ring.tint }
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: ring.caption; font.pixelSize: 10; color: root.muted }
        }
    }
    component Bar: Rectangle {
        property real value: 0
        property color tint: root.accent
        height: 6; radius: 3; color: root.line
        Rectangle { width: parent.width * Math.max(0, Math.min(100, parent.value)) / 100; height: parent.height; radius: 3; color: parent.tint }
    }
    component Badge: Rectangle {
        id: badge
        property string level
        width: 26; height: 26; radius: 13
        color: Qt.rgba(root.stateColor(level).r, root.stateColor(level).g, root.stateColor(level).b, .16)
        Label { anchors.centerIn: parent; text: root.stateSymbol(badge.level); color: root.stateColor(badge.level); font.pixelSize: 13; font.weight: Font.Bold }
    }

    background: Rectangle { color: root.bg; radius: root.maximized ? 0 : 12; border.color: root.line }

    Item {
        id: titleBar; width: parent.width; height: 42
        MouseArea { anchors.fill: parent; anchors.rightMargin: 132; onPressed: root.startSystemMove(); onDoubleClicked: root.toggleMaximized() }
        Image { x: 16; anchors.verticalCenter: parent.verticalCenter; width: 19; height: 19; source: "image://theme/org.fidan.Protect"; sourceSize.width: 32; sourceSize.height: 32 }
        Label { x: 45; anchors.verticalCenter: parent.verticalCenter; text: "PiProtect"; font.pixelSize: 11; font.weight: Font.Medium }
        Row {
            anchors.right: parent.right
            WindowControl { symbol: "−"; onInvoked: root.showMinimized() }
            WindowControl { symbol: root.maximized ? "❐" : "□"; onInvoked: root.toggleMaximized() }
            WindowControl { symbol: "×"; destructive: true; onInvoked: root.close() }
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.line }
    }

    Rectangle {
        id: sidebar; width: 196; anchors.top: titleBar.bottom; anchors.bottom: parent.bottom; color: root.panel
        radius: root.maximized ? 0 : 12
        Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: root.line }
        Column {
            x: 12; y: 20; width: parent.width - 24; spacing: 6
            Label { x: 10; text: qsTr("BAKIM VE KORUMA"); color: root.muted; font.pixelSize: 9; font.letterSpacing: 1.2; height: 26 }
            Repeater {
                model: [
                    {key: "overview", label: qsTr("Genel bakış"), icon: "go-home-symbolic"},
                    {key: "memory", label: qsTr("Bellek (RAM)"), icon: "utilities-system-monitor-symbolic"},
                    {key: "storage", label: qsTr("Depolama temizliği"), icon: "edit-clear-all-symbolic"},
                    {key: "large", label: qsTr("Büyük dosyalar"), icon: "drive-harddisk-symbolic"},
                    {key: "protection", label: qsTr("Koruma"), icon: "security-high-symbolic"},
                    {key: "antivirus", label: qsTr("Virüs taraması"), icon: "dialog-warning-symbolic"}
                ]
                Rectangle {
                    id: nav; required property var modelData
                    objectName: "nav-" + modelData.key
                    width: parent.width; height: 42; radius: 9
                    color: root.page === modelData.key ? Qt.rgba(root.accent.r, root.accent.g, root.accent.b, .14) : navMouse.containsMouse ? root.line : "transparent"
                    Rectangle { x: 0; y: 12; width: 3; height: 18; radius: 2; color: root.accent; visible: root.page === nav.modelData.key }
                    Icon { x: 13; y: 12; width: 18; height: 18; name: nav.modelData.icon }
                    Label { x: 42; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 50; text: nav.modelData.label; font.weight: root.page === nav.modelData.key ? Font.DemiBold : Font.Normal }
                    Rectangle {
                        visible: nav.modelData.key === "antivirus"
                        anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                        width: soon.implicitWidth + 12; height: 18; radius: 9; color: root.line
                        Label { id: soon; anchors.centerIn: parent; text: qsTr("Yakında"); font.pixelSize: 9; color: root.muted }
                    }
                    MouseArea { id: navMouse; anchors.fill: parent; hoverEnabled: true; onClicked: root.page = nav.modelData.key }
                }
            }
        }
        Column {
            x: 22; width: parent.width - 42; anchors.bottom: parent.bottom; anchors.bottomMargin: 22; spacing: 6
            Label { text: qsTr("Koruma puanı"); font.pixelSize: 10; color: root.muted }
            Label { text: ProtectBackend.protectionScore < 0 ? "—" : ProtectBackend.protectionScore + "/100"; font.pixelSize: 20; font.weight: Font.Bold; color: ProtectBackend.protectionScore >= 80 ? root.accent : root.warn }
            Label { text: "PiOS"; font.pixelSize: 15; font.weight: Font.Bold; color: root.accent }
        }
    }

    ColumnLayout {
        anchors.left: sidebar.right; anchors.right: parent.right; anchors.top: titleBar.bottom; anchors.bottom: parent.bottom
        anchors.margins: 22; spacing: 14

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                spacing: 4
                Label {
                    text: ({overview: qsTr("Genel bakış"), memory: qsTr("Bellek"), storage: qsTr("Depolama temizliği"),
                            large: qsTr("Büyük dosyalar"), protection: qsTr("Koruma"), antivirus: qsTr("Virüs taraması")})[root.page]
                    font.pixelSize: 25; font.weight: Font.DemiBold
                }
                Label {
                    Layout.preferredWidth: 520
                    text: ({overview: qsTr("Bilgisayarının sağlığını tek bakışta gör."),
                            memory: qsTr("Belleği en çok kullanan programları gör ve gerekirse kapat."),
                            storage: qsTr("Gereksiz önbellek, günlük ve paket dosyalarını güvenle temizle."),
                            large: qsTr("Ev klasöründe en çok yer kaplayan dosyaları bul."),
                            protection: qsTr("Kötü amaçlı yazılımlara karşı korumanın durumunu denetle."),
                            antivirus: qsTr("Dosya taraması üzerinde çalışılıyor.")})[root.page]
                    color: root.muted; font.pixelSize: 11
                }
            }
            Item { Layout.fillWidth: true }
            Action { visible: root.page === "overview"; primary: true; text: qsTr("Hızlı bakım"); onClicked: root.quickCare() }
        }

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 34; radius: 8
            visible: ProtectBackend.errorText.length > 0 || ProtectBackend.statusText.length > 0
            color: ProtectBackend.errorText.length ? (UiStyle.dark ? "#3a2427" : "#fff0f1") : Qt.rgba(root.accent.r, root.accent.g, root.accent.b, .10)
            Label {
                anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12; verticalAlignment: Text.AlignVCenter
                text: ProtectBackend.errorText.length ? ProtectBackend.errorText : ProtectBackend.statusText
                color: ProtectBackend.errorText.length ? root.bad : root.ink; font.pixelSize: 11
            }
        }

        StackLayout {
            Layout.fillWidth: true; Layout.fillHeight: true
            currentIndex: ["overview", "memory", "storage", "large", "protection", "antivirus"].indexOf(root.page)

            // ------------------------------------------------ overview
            ScrollView {
                clip: true; contentWidth: availableWidth
                ColumnLayout {
                    width: parent.width; spacing: 14
                    RowLayout {
                        Layout.fillWidth: true; spacing: 14
                        Repeater {
                            model: [
                                {key: "memory", title: qsTr("Bellek"), value: root.memoryPercent, center: Math.round(root.memoryPercent) + "%",
                                 caption: root.size(root.memoryUsed) + " / " + root.size(ProtectBackend.memoryTotal)},
                                {key: "storage", title: qsTr("Depolama"), value: root.diskPercent, center: Math.round(root.diskPercent) + "%",
                                 caption: root.size(ProtectBackend.diskFree) + qsTr(" boş")},
                                {key: "protection", title: qsTr("Koruma"), value: Math.max(0, ProtectBackend.protectionScore), center: ProtectBackend.protectionScore < 0 ? "…" : String(ProtectBackend.protectionScore),
                                 caption: qsTr("puan")}
                            ]
                            Card {
                                id: summary; required property var modelData
                                Layout.fillWidth: true; Layout.preferredHeight: 210
                                Label { x: 18; y: 16; text: summary.modelData.title; font.pixelSize: 14; font.weight: Font.DemiBold }
                                Ring {
                                    anchors.horizontalCenter: parent.horizontalCenter; y: 44
                                    value: summary.modelData.value; centerText: summary.modelData.center; caption: summary.modelData.caption
                                    tint: summary.modelData.key === "protection" ? (ProtectBackend.protectionScore >= 80 ? root.accent : root.warn)
                                          : summary.modelData.value > 85 ? root.bad : summary.modelData.value > 70 ? root.warn : root.accent
                                }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.page = summary.modelData.key }
                            }
                        }
                    }
                    Card {
                        Layout.fillWidth: true; Layout.preferredHeight: overviewChecks.implicitHeight + 64
                        Label { x: 18; y: 16; text: qsTr("Öneriler"); font.pixelSize: 14; font.weight: Font.DemiBold }
                        Column {
                            id: overviewChecks; x: 18; y: 48; width: parent.width - 36; spacing: 8
                            Repeater {
                                model: ProtectBackend.protectionChecks.filter(item => item.state === "warn" || item.state === "bad")
                                Row {
                                    required property var modelData
                                    spacing: 10; width: overviewChecks.width
                                    Badge { level: modelData.state }
                                    Label { width: parent.width - 40; anchors.verticalCenter: parent.verticalCenter; text: modelData.title + " — " + modelData.detail; wrapMode: Text.WordWrap; maximumLineCount: 2 }
                                }
                            }
                            Label {
                                visible: ProtectBackend.protectionChecks.length > 0 && !ProtectBackend.protectionChecks.some(item => item.state === "warn" || item.state === "bad")
                                text: qsTr("Her şey yolunda görünüyor. Düzenli bakım için ayda bir Hızlı bakım çalıştırabilirsin.")
                                color: root.muted
                            }
                            Label { visible: ProtectBackend.checkingProtection; text: qsTr("Denetleniyor…"); color: root.muted }
                        }
                    }
                    Card {
                        Layout.fillWidth: true; Layout.preferredHeight: 76
                        RowLayout {
                            anchors.fill: parent; anchors.margins: 18; spacing: 12
                            ColumnLayout {
                                spacing: 3
                                Label { text: qsTr("Temizlenebilir alan"); font.pixelSize: 13; font.weight: Font.DemiBold }
                                Label { text: ProtectBackend.analyzing ? qsTr("Hesaplanıyor…") : qsTr("Seçili ögelerde yaklaşık %1").arg(root.size(root.cleanupTotal())); color: root.muted; font.pixelSize: 11 }
                            }
                            Item { Layout.fillWidth: true }
                            Action { text: qsTr("Gizlilik ayarları"); onClicked: ProtectBackend.openTool("privacy") }
                            Action { text: qsTr("Ayrıntılar"); onClicked: root.page = "storage" }
                        }
                    }
                }
            }

            // ------------------------------------------------ memory
            ColumnLayout {
                spacing: 14
                RowLayout {
                    Layout.fillWidth: true; spacing: 14
                    Card {
                        Layout.fillWidth: true; Layout.preferredHeight: 150
                        Ring { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 120; height: 120; value: root.memoryPercent; centerText: Math.round(root.memoryPercent) + "%"; caption: qsTr("kullanımda")
                               tint: root.memoryPercent > 85 ? root.bad : root.memoryPercent > 70 ? root.warn : root.accent }
                        Column {
                            x: 150; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 168; spacing: 7
                            Label { text: qsTr("Kullanılan: %1").arg(root.size(root.memoryUsed)) }
                            Label { text: qsTr("Kullanılabilir: %1").arg(root.size(ProtectBackend.memoryAvailable)) }
                            Label { text: qsTr("Önbellek: %1 (gerektiğinde otomatik boşalır)").arg(root.size(ProtectBackend.memoryCached)); color: root.muted; width: parent.width }
                            Label { text: qsTr("Takas: %1 / %2").arg(root.size(ProtectBackend.swapUsed)).arg(root.size(ProtectBackend.swapTotal)); color: root.muted }
                        }
                    }
                    Card {
                        Layout.preferredWidth: 300; Layout.preferredHeight: 150
                        Column {
                            anchors.fill: parent; anchors.margins: 16; spacing: 8
                            Label { text: qsTr("Belleği boşalt"); font.pixelSize: 14; font.weight: Font.DemiBold }
                            Label {
                                width: parent.width; wrapMode: Text.WordWrap; maximumLineCount: 3; color: root.muted; font.pixelSize: 10
                                text: qsTr("Linux boş belleği önbellek olarak kullanır; bu yavaşlık değildir. Gerçek kazanç için aşağıdan ağır programları kapat.")
                            }
                            Row {
                                spacing: 8
                                Action { text: qsTr("Önbelleği boşalt"); onClicked: ProtectBackend.dropCaches() }
                                Action { text: qsTr("Görev Yöneticisi"); onClicked: ProtectBackend.openTool("taskmanager") }
                            }
                        }
                    }
                }
                Card {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    Label { x: 18; y: 14; text: qsTr("En çok bellek kullanan programların"); font.pixelSize: 14; font.weight: Font.DemiBold }
                    ListView {
                        anchors.fill: parent; anchors.topMargin: 46; anchors.margins: 10; clip: true; spacing: 2
                        model: ProtectBackend.memoryProcesses
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width; height: 44; radius: 8
                            color: rowMouse.containsMouse ? root.raised : "transparent"
                            MouseArea { id: rowMouse; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }
                            Label { x: 10; anchors.verticalCenter: parent.verticalCenter; width: 220; text: modelData.name; font.weight: Font.Medium }
                            Bar { x: 240; anchors.verticalCenter: parent.verticalCenter; width: Math.max(60, parent.width - 520)
                                  value: ProtectBackend.memoryTotal > 0 ? 100 * modelData.rss / ProtectBackend.memoryTotal : 0; tint: root.blue }
                            Label { anchors.right: endButton.left; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; width: 90; horizontalAlignment: Text.AlignRight; text: root.size(modelData.rss) }
                            Action {
                                id: endButton; anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                                width: 110; danger: !modelData.protected; enabled: !modelData.protected
                                text: modelData.protected ? qsTr("Sistem") : qsTr("Kapat")
                                onClicked: ProtectBackend.endProcess(modelData.pid)
                            }
                        }
                    }
                }
            }

            // ------------------------------------------------ storage
            ColumnLayout {
                spacing: 14
                Card {
                    Layout.fillWidth: true; Layout.preferredHeight: 88
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 18; spacing: 16
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 6
                            Label { text: qsTr("Ev klasörü diski: %1 boş / %2").arg(root.size(ProtectBackend.diskFree)).arg(root.size(ProtectBackend.diskTotal)); font.weight: Font.Medium }
                            Bar { Layout.fillWidth: true; value: root.diskPercent; tint: root.diskPercent > 90 ? root.bad : root.diskPercent > 75 ? root.warn : root.accent }
                        }
                        Label { text: qsTr("Seçili: %1").arg(root.size(root.cleanupTotal())); font.pixelSize: 14; font.weight: Font.DemiBold; color: root.accent }
                        Action { text: qsTr("Yeniden hesapla"); enabled: !ProtectBackend.analyzing && !ProtectBackend.cleaning; onClicked: ProtectBackend.analyzeCleanup() }
                        Action { primary: true; text: ProtectBackend.cleaning ? qsTr("Temizleniyor…") : qsTr("Temizle"); enabled: !ProtectBackend.analyzing && !ProtectBackend.cleaning && root.selectedKeys().length > 0; onClicked: ProtectBackend.clean(root.selectedKeys()) }
                    }
                }
                Card {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    ListView {
                        anchors.fill: parent; anchors.margins: 10; clip: true; spacing: 4
                        model: ProtectBackend.cleanupItems
                        delegate: Rectangle {
                            id: cleanRow; required property var modelData
                            width: ListView.view.width; height: 62; radius: 9
                            color: root.selectedCleanup[modelData.key] ? Qt.rgba(root.accent.r, root.accent.g, root.accent.b, .08) : "transparent"
                            CheckBox {
                                id: tick; x: 6; anchors.verticalCenter: parent.verticalCenter
                                checked: !!root.selectedCleanup[cleanRow.modelData.key]
                                onToggled: { const next = Object.assign({}, root.selectedCleanup); next[cleanRow.modelData.key] = checked; root.selectedCleanup = next }
                            }
                            Column {
                                x: 50; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 220; spacing: 3
                                Row {
                                    spacing: 8
                                    Label { text: cleanRow.modelData.label; font.weight: Font.Medium }
                                    Rectangle {
                                        visible: cleanRow.modelData.admin; width: adminLabel.implicitWidth + 12; height: 17; radius: 8; color: root.line
                                        Label { id: adminLabel; anchors.centerIn: parent; text: qsTr("Yönetici"); font.pixelSize: 9; color: root.muted }
                                    }
                                }
                                Label { width: parent.width; text: cleanRow.modelData.detail; color: root.muted; font.pixelSize: 10 }
                            }
                            Label {
                                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                                text: ProtectBackend.analyzing ? "…" : root.size(cleanRow.modelData.size); font.pixelSize: 14; font.weight: Font.DemiBold
                            }
                        }
                    }
                }
            }

            // ------------------------------------------------ large files
            ColumnLayout {
                spacing: 14
                Card {
                    Layout.fillWidth: true; Layout.preferredHeight: 112
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 12; spacing: 4
                        RowLayout {
                            Layout.fillWidth: true
                            Label { Layout.fillWidth: true; text: root.scanDirectory.toString() ? decodeURI(root.scanDirectory.toString().replace(/^file:\/\//, "")) : qsTr("Ev klasörü"); elide: Text.ElideMiddle }
                            Action { text: qsTr("Ev klasörü"); enabled: !ProtectBackend.scanningLargeFiles && root.scanDirectory.toString() !== ""; onClicked: { root.scanDirectory = ""; root.startedScan = false } }
                            Action { text: qsTr("Klasör seç"); enabled: !ProtectBackend.scanningLargeFiles; onClicked: scanFolder.open() }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: qsTr("En küçük boyut") }
                            ComboBox {
                                id: sizeFilter
                                model: [1, 10, 50, 100, 500, 1024]; currentIndex: 1
                                enabled: !ProtectBackend.scanningLargeFiles
                                delegate: ItemDelegate { required property int modelData; width: sizeFilter.width; text: modelData >= 1024 ? "1 GB" : modelData + " MB" }
                                displayText: currentValue >= 1024 ? "1 GB" : currentValue + " MB"
                                onActivated: { root.threshold = currentValue; root.startedScan = false }
                            }
                            Item { Layout.fillWidth: true }
                            Label { visible: ProtectBackend.scanningLargeFiles; text: qsTr("%1 dosya incelendi").arg(ProtectBackend.scannedFiles); color: root.muted }
                            Action {
                                primary: !ProtectBackend.scanningLargeFiles
                                text: ProtectBackend.scanningLargeFiles ? qsTr("Durdur") : qsTr("Tara")
                                onClicked: {
                                    if (ProtectBackend.scanningLargeFiles) ProtectBackend.cancelLargeFileScan()
                                    else { root.startedScan = true; ProtectBackend.scanLargeFiles(root.threshold, root.scanDirectory) }
                                }
                            }
                        }
                    }
                }
                Card {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    Label {
                        anchors.centerIn: parent; visible: !root.startedScan || ProtectBackend.largeFiles.length === 0
                        text: ProtectBackend.scanningLargeFiles ? qsTr("Taranıyor…") : root.startedScan ? qsTr("Bu klasörde seçilen boyutta dosya bulunamadı.") : qsTr("Bir klasör ve boyut seçip Tara'ya bas.")
                        color: root.muted
                    }
                    ListView {
                        id: largeList
                        visible: root.startedScan && !ProtectBackend.scanningLargeFiles
                        anchors.fill: parent; anchors.margins: 10; clip: true; spacing: 2
                        model: ProtectBackend.largeFiles
                        ScrollBar.vertical: ScrollBar {}
                        delegate: Rectangle {
                            id: fileRow; required property var modelData
                            width: largeList.width - 12; height: 54; radius: 8
                            color: fileMouse.containsMouse ? root.raised : "transparent"
                            MouseArea { id: fileMouse; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }
                            Rectangle {
                                x: 8; anchors.verticalCenter: parent.verticalCenter; width: 34; height: 34; radius: 8
                                color: Qt.rgba(root.blue.r, root.blue.g, root.blue.b, .14)
                                Label {
                                    anchors.centerIn: parent; font.pixelSize: 9; font.weight: Font.Bold; color: root.blue
                                    text: ({video: "VİD", image: "IMG", archive: "ARŞ", disk: "İMJ", audio: "SES", other: "DSY"})[fileRow.modelData.kind]
                                }
                            }
                            Column {
                                x: 54; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 380; spacing: 2
                                Label { width: parent.width; text: fileRow.modelData.name; font.weight: Font.Medium }
                                Label { width: parent.width; text: fileRow.modelData.folder + " · " + fileRow.modelData.modified; color: root.muted; font.pixelSize: 10; elide: Text.ElideMiddle }
                            }
                            Label { anchors.right: actions.left; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: root.size(fileRow.modelData.size); font.weight: Font.DemiBold }
                            Row {
                                id: actions; anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter; spacing: 6
                                Action { text: qsTr("Klasörü aç"); onClicked: ProtectBackend.revealFile(fileRow.modelData.path) }
                                Action { visible: fileRow.modelData.canTrash; danger: true; text: qsTr("Çöpe taşı"); onClicked: { confirmTrash.path = fileRow.modelData.path; confirmTrash.name = fileRow.modelData.name; confirmTrash.open() } }
                            }
                        }
                    }
                }
            }

            // ------------------------------------------------ protection
            ColumnLayout {
                spacing: 14
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("PiOS; güvenilmeyen başlatıcıları çalıştırmaz, çekirdek sertleştirmesi uygular ve uygulamaları imzalı kaynaklardan kurar."); color: root.muted; font.pixelSize: 11; Layout.fillWidth: true; wrapMode: Text.WordWrap }
                    Action { text: ProtectBackend.checkingProtection ? qsTr("Denetleniyor…") : qsTr("Yeniden denetle"); enabled: !ProtectBackend.checkingProtection; onClicked: ProtectBackend.checkProtection() }
                }
                ScrollView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true; contentWidth: availableWidth
                    Column {
                        width: parent.width; spacing: 10
                        Repeater {
                            model: ProtectBackend.protectionChecks
                            Card {
                                id: checkCard; required property var modelData
                                property bool expanded: false
                                width: parent.width; height: 70 + (expanded ? itemsColumn.implicitHeight + 8 : 0)
                                Badge { x: 16; y: 22; level: checkCard.modelData.state }
                                Column {
                                    x: 56; y: 14; width: parent.width - 260; spacing: 3
                                    Label { text: checkCard.modelData.title; font.pixelSize: 13; font.weight: Font.DemiBold }
                                    Label { width: parent.width; text: checkCard.modelData.detail; color: root.muted; font.pixelSize: 10; wrapMode: Text.WordWrap; maximumLineCount: 2 }
                                }
                                Row {
                                    anchors.right: parent.right; anchors.rightMargin: 14; y: 18; spacing: 6
                                    Action { visible: checkCard.modelData.items.length > 0; text: checkCard.expanded ? qsTr("Gizle") : qsTr("Ayrıntılar (%1)").arg(checkCard.modelData.items.length); onClicked: checkCard.expanded = !checkCard.expanded }
                                    Action {
                                        visible: checkCard.modelData.action.length > 0 && checkCard.modelData.state !== "ok"
                                        text: ({store: qsTr("Mağaza"), settings: qsTr("Ayarlar"), flatseal: qsTr("İzinleri düzenle")})[checkCard.modelData.action] || ""
                                        onClicked: ProtectBackend.openTool(checkCard.modelData.action)
                                    }
                                }
                                Column {
                                    id: itemsColumn; visible: checkCard.expanded; x: 56; y: 70; width: parent.width - 80; spacing: 4
                                    Repeater {
                                        model: checkCard.modelData.items
                                        Label { required property string modelData; width: itemsColumn.width; text: "• " + modelData; font.pixelSize: 10; color: root.muted; elide: Text.ElideMiddle }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ------------------------------------------------ antivirus (planned)
            Item {
                Card {
                    anchors.centerIn: parent; width: Math.min(560, parent.width); height: 280
                    Column {
                        anchors.centerIn: parent; width: parent.width - 80; spacing: 12
                        Image { anchors.horizontalCenter: parent.horizontalCenter; width: 64; height: 64; source: "image://theme/org.fidan.Protect"; sourceSize.width: 128; sourceSize.height: 128 }
                        Label { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Virüs taraması yakında"); font.pixelSize: 18; font.weight: Font.DemiBold }
                        Label {
                            width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: root.muted
                            text: qsTr("Bir sonraki sürümde PiProtect, indirilen dosyaları ve seçtiğin klasörleri ClamAV imzalarıyla tarayacak. Şimdilik Koruma sayfası şüpheli başlatıcıları ve programları gösteriyor; istersen Mağaza'dan ClamTk kurabilirsin.")
                        }
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter; spacing: 8
                            Action { text: qsTr("Koruma durumunu gör"); primary: true; onClicked: root.page = "protection" }
                            Action { text: qsTr("Mağaza"); onClicked: ProtectBackend.openTool("store") }
                        }
                    }
                }
            }
        }
    }

    Dialog {
        id: confirmTrash
        property string path
        property string name
        modal: true; anchors.centerIn: parent; width: 420
        title: qsTr("Dosya çöpe taşınsın mı?")
        background: Rectangle { color: root.panel; radius: 12; border.color: root.line }
        header: Label { padding: 18; text: confirmTrash.title; font.pixelSize: 15; font.weight: Font.DemiBold }
        contentItem: Label { text: qsTr("%1 Çöp Kutusu'na taşınacak. Çöp Kutusu boşaltılana kadar geri alınabilir.").arg(confirmTrash.name); wrapMode: Text.WordWrap; color: root.muted }
        footer: Row {
            padding: 14; spacing: 8; layoutDirection: Qt.RightToLeft
            Action { danger: true; text: qsTr("Çöpe taşı"); onClicked: { ProtectBackend.trashFile(confirmTrash.path); confirmTrash.close() } }
            Action { text: qsTr("Vazgeç"); onClicked: confirmTrash.close() }
        }
    }
}
