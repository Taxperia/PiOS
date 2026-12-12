// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

Item {
    id: root
    property string selectedCategory: "System"
    property string feedback: ""
    readonly property color foreground: Controller.darkTheme?Controller.themeColor("#F2F7F4", Controller.themeMode, Controller.darkTheme):Controller.themeColor("#18261F", Controller.themeMode, Controller.darkTheme)
    readonly property var categories: [
        {id:"System",name:qsTr("Sistem"),icon:"computer-symbolic"},{id:"Display",name:qsTr("Ekran"),icon:"video-display-symbolic"},
        {id:"Network",name:qsTr("Ağ ve internet"),icon:"network-workgroup-symbolic"},{id:"Bluetooth",name:"Bluetooth",icon:"bluetooth-symbolic"},
        {id:"Sound",name:qsTr("Ses"),icon:"audio-volume-high-symbolic"},{id:"Power",name:qsTr("Güç ve oturum"),icon:"system-shutdown-symbolic"},
        {id:"Storage",name:qsTr("Depolama"),icon:"drive-harddisk-symbolic"},{id:"Keyboard & Mouse",name:qsTr("Klavye ve fare"),icon:"input-keyboard-symbolic"},
        {id:"Personalization",name:qsTr("Kişiselleştirme"),icon:"preferences-desktop-wallpaper-symbolic"},{id:"Applications",name:qsTr("Uygulamalar"),icon:"view-app-grid-symbolic"},
        {id:"Privacy",name:qsTr("Gizlilik"),icon:"changes-prevent-symbolic"},{id:"About",name:qsTr("Hakkında"),icon:"help-about-symbolic"}
    ]
    property var navigationHistory: []
    readonly property string baseCategory: selectedCategory.split("/")[0]
    readonly property var pageTitles: ({"System/date":qsTr("Tarih ve saat"),"System/region":qsTr("Dil ve bölge"),"System/users":qsTr("Kullanıcılar"),"System/backup":qsTr("Yedekleme"),"System/advanced":qsTr("Gelişmiş ayarlar"),"System/storageTools":qsTr("Depolama araçları"),"System/licenses":qsTr("Lisanslar"),"Network/Wi-Fi":"Wi-Fi","Network/Ethernet":"Ethernet","Network/VPN":"VPN","Network/Advanced":qsTr("Gelişmiş ağ ayarları"),"Applications/Installed":qsTr("Yüklü uygulamalar"),"Applications/Defaults":qsTr("Varsayılan uygulamalar"),"Privacy/Encryption":qsTr("Cihaz şifrelemesi"),"Privacy/Permissions":qsTr("Uygulama izinleri"),"Privacy/Data":qsTr("Konum, hesap ve veriler"),"Privacy/Credentials":qsTr("Parolalar ve geçiş anahtarları")})
    function titleFor(page) { if(page.startsWith("Applications/Detail/")) return qsTr("Uygulama ayrıntıları"); if(page === "Personalization/Taskbar") return qsTr("Görev çubuğu"); const entry=categories.find(function(item){return item.id===page}); return pageTitles[page] || (entry ? entry.name : page) }
    readonly property var categoryColors: ["#456CE0", "#674BD2", "#207CBB", "#435BDC", "#CD5274", "#B96924", "#5C62BB", "#227A8B", "#AD4FAB", "#D15555", "#566BC3", "#657299"]
    function navigate(page) { if(page===selectedCategory) return; navigationHistory=navigationHistory.concat([selectedCategory]); selectedCategory=page }
    function goBack() { if(navigationHistory.length) { const history=navigationHistory.slice(); selectedCategory=history.pop(); navigationHistory=history } else if(selectedCategory.includes("/")) selectedCategory=baseCategory }
    Shortcut { sequence:"Alt+Left"; onActivated:root.goBack() }
    onSelectedCategoryChanged: { feedback=""; if(scroll.contentItem) scroll.contentItem.contentY=0 }
    Connections { target:Controller; function onActionFailed(message){ root.feedback=message } }
    FileDialog { id:wallpaperPicker; property bool lockScreen:false; title:lockScreen?qsTr("Kilit ekranı duvar kâğıdı"):qsTr("Duvar kâğıdı seç"); nameFilters:[qsTr("Resimler (*.png *.jpg *.jpeg *.webp *.svg)")]; onAccepted: { if(lockScreen) Controller.lockWallpaperUrl=selectedFile.toString(); else Controller.wallpaperUrl=selectedFile.toString() } }
    Rectangle {
        id:sidebar; anchors.left:parent.left; anchors.top:parent.top; anchors.bottom:parent.bottom; width:Math.min(200,root.width*0.27); color:Controller.darkTheme?Controller.themeColor("#111E1C", Controller.themeMode, Controller.darkTheme):Controller.themeColor("#E4EEE8", Controller.themeMode, Controller.darkTheme)
        ColumnLayout {
            anchors.fill:parent; anchors.margins:10; spacing:8
            TextField { id:search; objectName:"settingsSearch"; Layout.fillWidth:true; Layout.preferredHeight:35; placeholderText:qsTr("Ayarlarda ara…"); color:root.foreground; placeholderTextColor:Controller.darkTheme?Controller.themeColor("#9FB6B3", Controller.themeMode, Controller.darkTheme):Controller.themeColor("#586B60", Controller.themeMode, Controller.darkTheme); font.pixelSize:11; background:Rectangle { radius:7; color:Controller.darkTheme?Controller.themeColor("#1B302B", Controller.themeMode, Controller.darkTheme):Controller.themeColor("#F5FAF7", Controller.themeMode, Controller.darkTheme); border.width:1; border.color:Controller.darkTheme?Controller.themeColor("#3B5650", Controller.themeMode, Controller.darkTheme):Controller.themeColor("#BDCEC4", Controller.themeMode, Controller.darkTheme) } }
            ListView {
                Layout.fillWidth:true; Layout.fillHeight:true; spacing:3; clip:true
                model:root.categories.filter(function(page){return page.name.toLowerCase().includes(search.text.toLowerCase()) || page.id.toLowerCase().includes(search.text.toLowerCase())})
                ScrollBar.vertical:ScrollBar {}
                delegate:Rectangle {
                    id: category; required property var modelData; required property int index; width:ListView.view.width; height:40; radius:9
                    readonly property color tint: root.categoryColors[root.categories.findIndex(entry => entry.id === modelData.id)] || "#456CE0"
                    color:root.baseCategory===modelData.id?Qt.alpha(Controller.accentColor,0.3):(hover.containsMouse?(Controller.darkTheme?Controller.themeColor("#243C35", Controller.themeMode, Controller.darkTheme):Controller.themeColor("#D5E7DB", Controller.themeMode, Controller.darkTheme)):"transparent")
                    Rectangle {
                        anchors.left: parent.left; anchors.leftMargin: 9; anchors.verticalCenter: parent.verticalCenter; width: 27; height: 27; radius: 8
                        gradient: Gradient { GradientStop { position: 0; color: Qt.lighter(category.tint, 1.18) } GradientStop { position: 1; color: Qt.darker(category.tint, 1.12) } }
                        Image { anchors.centerIn: parent; width: 16; height: 16; sourceSize: Qt.size(26, 26); source: "image://theme/" + category.modelData.icon + "?color=FFFFFF" }
                    }
                    Text { anchors.fill:parent; anchors.leftMargin:46; anchors.rightMargin:6; verticalAlignment:Text.AlignVCenter; text:modelData.name; color:root.foreground; font.family:"Inter"; font.pixelSize:11; elide:Text.ElideRight }
                    MouseArea { id:hover; anchors.fill:parent; hoverEnabled:true; cursorShape:Qt.PointingHandCursor; onClicked:root.navigate(modelData.id) }
                }
            }
            SettingsControls.Caption { text:Product.name+" "+Product.version; font.pixelSize:9 }
        }
    }
    Rectangle {
        anchors.left:sidebar.right; anchors.right:parent.right; anchors.top:parent.top; anchors.bottom:parent.bottom; color:Controller.darkTheme?Controller.themeColor("#0B1818", Controller.themeMode, Controller.darkTheme):Controller.themeColor("#EFF5F1", Controller.themeMode, Controller.darkTheme)
        SettingsScrollView {
            id:scroll; objectName:"settingsScroll"; anchors.fill:parent; anchors.margins:12; contentHeight:body.implicitHeight
            ColumnLayout {
                id:body; width:scroll.availableWidth; height:implicitHeight; spacing:12
                RowLayout {
                    Layout.fillWidth:true; spacing:12
                    SettingsControls.Button { objectName:"settingsBack"; text:"‹"; visible:root.navigationHistory.length>0 || root.selectedCategory.includes("/"); Accessible.name:qsTr("Geri"); onClicked:root.goBack() }
                    ColumnLayout { Layout.fillWidth:true; SettingsControls.Caption { visible:root.selectedCategory.includes("/"); text:root.titleFor(root.baseCategory)+"  ›" } SettingsControls.Title { text:root.titleFor(root.selectedCategory); font.pixelSize:24; font.weight:Font.Bold } }
                }
                SettingsControls.Caption { visible:Controller.mockMode; text:qsTr("Tasarım önizlemesi · sistem kontrolleri benzetimdir") }
                SettingsControls.Caption { visible:root.feedback.length>0; text:root.feedback; color:Controller.darkTheme?Controller.themeColor("#FFB3A3", Controller.themeMode, Controller.darkTheme):Controller.themeColor("#A43138", Controller.themeMode, Controller.darkTheme) }
                Loader {
                    id:pageLoader; objectName:"settingsPageLoader"; Layout.fillWidth:true; Layout.preferredHeight:item?item.implicitHeight:0
                    sourceComponent:root.baseCategory==="Display"?display:root.baseCategory==="Personalization"?personalization:root.selectedCategory==="Network/Wi-Fi"?network:root.baseCategory==="Network"?networkSettings:["System","Storage","About"].includes(root.baseCategory)?system:["Sound","Bluetooth","Power","Keyboard & Mouse"].includes(root.baseCategory)?devices:root.baseCategory==="Applications"?applications:root.baseCategory==="Privacy"?privacy:other
                }
            }
        }
    }
    Component { id:display; DisplayPage { onChooseWallpaper:{ wallpaperPicker.lockScreen=false; wallpaperPicker.open() } } }
    Component { id:personalization; PersonalizationPage { taskbarPage: root.selectedCategory === "Personalization/Taskbar"; onNavigate: page => root.navigate(page); onChooseWallpaper: function(lockScreen){ wallpaperPicker.lockScreen=lockScreen; wallpaperPicker.open() } } }
    Component { id:network; NetworkPage {} }
    Component { id:networkSettings; NetworkSettings { page:root.selectedCategory; onNavigate:page=>root.navigate(page) } }
    Component { id:devices; DeviceSettings { page:root.selectedCategory } }
    Component { id:applications; ApplicationsSettings { page:root.selectedCategory; onNavigate:page=>root.navigate(page) } }
    Component { id:privacy; PrivacySettings { page:root.selectedCategory; onNavigate:page=>root.navigate(page) } }
    Component { id:system; SystemPages { category:root.selectedCategory; onNavigate:page=>root.navigate(page) } }
    Component { id:other; OtherSettingsPage { category:root.selectedCategory } }
}
