// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    id: root
    property string page: "Applications"
    readonly property var hub: SettingsData.desktop
    readonly property var apps: hub.state.applications || []
    readonly property var fileDefaults: [
        { label: qsTr("Web tarayıcısı"), hint: qsTr("HTTP ve HTTPS bağlantıları"), mime: "x-scheme-handler/http", icon: "web-browser-symbolic" },
        { label: qsTr("Metin düzenleyici"), hint: qsTr("Düz metin dosyaları"), mime: "text/plain", icon: "text-x-generic-symbolic" },
        { label: qsTr("Fotoğraf görüntüleyici"), hint: qsTr("PNG görselleri"), mime: "image/png", icon: "image-x-generic-symbolic" },
        { label: qsTr("Video oynatıcı"), hint: qsTr("MP4 videoları"), mime: "video/mp4", icon: "video-x-generic-symbolic" },
        { label: qsTr("Müzik oynatıcı"), hint: qsTr("MP3 ses dosyaları"), mime: "audio/mpeg", icon: "audio-x-generic-symbolic" }
    ]
    readonly property string selectedId: page.startsWith("Applications/Detail/") ? decodeURIComponent(page.slice(20)) : ""
    readonly property var selected: apps.find(function(app){return app.id === root.selectedId}) || ({})
    signal navigate(string page)
    implicitHeight: body.implicitHeight
    Component.onCompleted: hub.refresh()
    ColumnLayout {
        id: body; width: root.width; spacing: 12
        ColumnLayout {
            visible: root.page === "Applications"; Layout.fillWidth: true; spacing: 12
            SettingsControls.Link { objectName: "installedApps"; label: qsTr("Yüklü uygulamalar"); hint: qsTr("Bu kullanıcıya görünen Debian, yerel ve Flatpak uygulamaları"); value: String(root.apps.length); iconName: "view-app-grid-symbolic"; onTriggered: root.navigate("Applications/Installed") }
            SettingsControls.Link { label: qsTr("Varsayılan uygulamalar"); hint: qsTr("Dosyaları ve bağlantıları hangi uygulamanın açacağını seç"); iconName: "preferences-desktop-default-applications-symbolic"; onTriggered: root.navigate("Applications/Defaults") }
        }
        ColumnLayout {
            visible: root.page === "Applications/Installed"; Layout.fillWidth: true; spacing: 10
            RowLayout {
                Layout.fillWidth: true
                TextField {
                    id: search; objectName: "installedAppsSearch"; Layout.fillWidth: true; implicitHeight: 38
                    placeholderText: qsTr("Ad veya paket kimliğiyle ara…"); color: Controller.darkTheme ? Controller.themeColor("#F2F7F4", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#18261F", Controller.themeMode, Controller.darkTheme); placeholderTextColor: Controller.themeColor("#82998C", Controller.themeMode, Controller.darkTheme); selectByMouse: true
                    background: Rectangle { radius: 8; color: Controller.darkTheme ? Controller.themeColor("#102825", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#F4FAF6", Controller.themeMode, Controller.darkTheme); border.width: 1; border.color: search.activeFocus ? Controller.accentColor : (Controller.darkTheme ? Controller.themeColor("#426053", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#BDCEC4", Controller.themeMode, Controller.darkTheme)) }
                }
                SettingsControls.Button { text: hub.refreshing ? qsTr("Taranıyor…") : qsTr("Yenile"); enabled: !hub.refreshing; onClicked: hub.refresh() }
            }
            SettingsControls.Caption { text: qsTr("Başlatılabilen uygulamalar listelenir; kitaplık paketleri uygulama sayısına eklenmez.") }
            Repeater {
                model: root.apps.filter(function(app){return (app.name+" "+app.id+" "+(app.package || "")).toLowerCase().includes(search.text.toLowerCase())})
                delegate: SettingsControls.Link { required property var modelData; label: modelData.name; hint: modelData.source+" · "+modelData.version; value: modelData.sizeText || (modelData.size ? (modelData.size/1048576).toFixed(1)+" MB" : ""); iconName: encodeURIComponent(modelData.icon || "application-x-executable"); onTriggered: root.navigate("Applications/Detail/"+encodeURIComponent(modelData.id)) }
            }
            SettingsControls.Caption { visible: !root.apps.length; text: hub.refreshing ? qsTr("Uygulamalar okunuyor…") : qsTr("Bu kullanıcı için uygulama bulunamadı.") }
        }
        ColumnLayout {
            visible: root.page.startsWith("Applications/Detail/"); Layout.fillWidth: true; spacing: 12
            SettingsControls.Card {
                RowLayout { Layout.fillWidth: true; SettingsControls.Icon { name: encodeURIComponent(root.selected.icon || "application-x-executable"); Layout.preferredWidth: 48; Layout.preferredHeight: 48 } SettingsControls.Title { text: root.selected.name || qsTr("Uygulama artık mevcut değil") } }
                SettingsControls.InfoRow { label: qsTr("Sürüm"); value: root.selected.version || "—" }
                SettingsControls.InfoRow { label: qsTr("Kaynak"); value: root.selected.source || "—" }
                SettingsControls.InfoRow { label: qsTr("Paket / kimlik"); value: root.selected.package || root.selected.flatpak || root.selected.id || "—" }
                SettingsControls.InfoRow { label: qsTr("Kurulum kapsamı"); value: root.selected.installation || qsTr("Sistem veya yerel") }
                SettingsControls.InfoRow { label: qsTr("Paket boyutu"); value: root.selected.sizeText || (root.selected.size ? (root.selected.size/1048576).toFixed(1)+" MB" : qsTr("Raporlanmadı")) }
                SettingsControls.Caption { text: qsTr("Boyut bilgisi paket yöneticisinden gelir; kullanıcı dosyalarını ve ortak bağımlılıkları kapsamaz.") }
            }
            SettingsControls.Link { visible: (root.selected.flatpak || "").length>0; label: qsTr("Uygulama izinleri"); hint: qsTr("Flatpak erişimlerini ve portal kamera iznini yönet"); onTriggered: root.navigate("Privacy/Permissions") }
        }
        Loader {
            active: root.page === "Applications/Defaults"; visible: active
            Layout.fillWidth: true; Layout.preferredHeight: item ? item.implicitHeight : 0
            sourceComponent: Component {
                ColumnLayout {
                    spacing: 10
                    SettingsControls.Caption { text: qsTr("Dosyaları ve web bağlantılarını açmak için kullanılacak uygulamaları seç.") }
                    Repeater {
                        model: root.fileDefaults
                        delegate: SettingsControls.Card {
                            id: entry
                            required property var modelData
                            readonly property var choices: Controller.applicationChoices(modelData.mime)
                            property string currentDefault: Controller.defaultApplication(modelData.mime)
                            RowLayout {
                                Layout.fillWidth: true; spacing: 12
                                SettingsControls.Icon { name: entry.modelData.icon }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    SettingsControls.Title { text: entry.modelData.label }
                                    SettingsControls.Caption { text: entry.modelData.hint }
                                }
                                SettingsControls.Combo {
                                    Layout.fillWidth: false; Layout.preferredWidth: 200; Layout.minimumWidth: 105
                                    model: entry.choices.map(choice => choice.name)
                                    currentIndex: entry.choices.findIndex(choice => choice.id === entry.currentDefault)
                                    displayText: currentIndex >= 0 ? currentText : (entry.choices.length ? qsTr("Uygulama seç") : qsTr("Uygun uygulama yok"))
                                    enabled: entry.choices.length > 0
                                    onActivated: {
                                        const chosen = entry.choices[currentIndex].id
                                        if (Controller.setDefaultApplication(entry.modelData.mime, chosen))
                                            entry.currentDefault = chosen
                                        else
                                            currentIndex = entry.choices.findIndex(choice => choice.id === entry.currentDefault)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        SettingsControls.Caption { visible: hub.error.length>0; text: hub.error; color: Controller.darkTheme ? Controller.themeColor("#FFB3A3", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#A43138", Controller.themeMode, Controller.darkTheme) }
    }
}
