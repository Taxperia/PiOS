// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root; property string category: "System"; readonly property string sheet: category.includes("/") ? category.split("/")[1] : ""
    signal navigate(string page)
    implicitHeight: sheet.length ? detailBody.implicitHeight : layout.implicitHeight
    onVisibleChanged: if (visible) SettingsData.refreshSystem()
    Component.onCompleted: SettingsData.refreshSystem()
    onCategoryChanged: if (visible) SettingsData.refreshSystem()
    Timer { interval: 30000; repeat: true; running: root.visible; onTriggered: SettingsData.refreshSystem() }
    function showSheet(name) { SettingsData.refreshSystem(); root.navigate("System/"+name) }
    ColumnLayout {
        SettingsControls.Button { visible: root.category === "System"; text: qsTr("PiOS karşılama ekranını aç"); onClicked: Controller.showFirstBoot() }
        id: layout; width: root.width; spacing: 14; visible: !root.sheet.length
        SettingsControls.Caption { text: root.category === "System" ? qsTr("Cihazının temel ayarlarını yönet.") : root.category === "Storage" ? qsTr("Disk kullanımını ve depolama ayarlarını yönet.") : qsTr("Cihazın ve işletim sistemin hakkında bilgiler.") }
        GridLayout {
            visible: root.category === "System"; Layout.fillWidth: true; columns: root.width>=760 ? 2 : 1; columnSpacing: 16; rowSpacing: 14
            ColumnLayout {
                Layout.fillWidth: true; Layout.preferredWidth: root.width*0.62; Layout.alignment: Qt.AlignTop; spacing: 9
                SettingsControls.Link { label: qsTr("Tarih ve saat"); hint: qsTr("Saat dilimi ve otomatik senkronizasyon"); value: SettingsData.info.time+"\n"+SettingsData.info.timezone; iconName:"preferences-system-time-symbolic"; onTriggered: root.showSheet("date") }
                SettingsControls.Link { label: qsTr("Dil ve bölge"); hint: qsTr("Sistem dili, bölge ve klavye düzeni"); value: SettingsData.info.locale; iconName:"preferences-desktop-locale-symbolic"; onTriggered: root.showSheet("region") }
                SettingsControls.Link { label: qsTr("Güç ve oturum"); hint: qsTr("Güç profili, kilitleme ve kapatma"); value: Controller.powerProfilesAvailable ? Controller.powerProfile : qsTr("Destek durumu"); iconName:"system-shutdown-symbolic"; onTriggered: root.navigate("Power") }
                SettingsControls.Link { label: qsTr("Kullanıcılar"); hint: qsTr("Hesap bilgileri ve oturum seçenekleri"); value: SettingsData.info.user; iconName:"avatar-default-symbolic"; onTriggered: root.showSheet("users") }
                SettingsControls.Link { label: qsTr("Yedekleme"); hint: qsTr("Kişisel dosyalarını koru ve geri yükle"); value: SettingsData.toolAvailable("backup") ? qsTr("Yönet") : qsTr("Kurulum gerekli"); iconName:"document-save-symbolic"; onTriggered: root.showSheet("backup") }
                SettingsControls.Link { label: qsTr("Gelişmiş ayarlar"); hint: qsTr("Depolama, aygıtlar ve gizlilik"); iconName:"preferences-system-symbolic"; onTriggered: root.showSheet("advanced") }
                SettingsControls.Card { SettingsControls.Caption { text: qsTr("ⓘ  Görünüm ve kişisel tercihler otomatik kaydedilir.") } }
            }
            ColumnLayout {
                Layout.fillWidth: true; Layout.preferredWidth: root.width*0.38; Layout.alignment: Qt.AlignTop; spacing: 12
                MachineCard {}
                SettingsControls.Card {
                    SettingsControls.Title { text: qsTr("Sistem güncellemeleri") }
                    SettingsControls.Caption { text: Updates.statusText }
                    SettingsControls.Toggle { label: qsTr("Otomatik güncellemeler"); hint: qsTr("GitHub'daki imzalı PiOS paketlerini 6 saatte bir kontrol et ve kur. Oturumun açık kalır."); checked: Updates.automaticEnabled; enabled: !Updates.busy && !Controller.mockMode; onToggled: value => Updates.setAutomaticEnabled(value) }
                    SettingsControls.Button { Layout.fillWidth: true; text: Updates.busy ? qsTr("İşlem sürüyor…") : Updates.downloaded ? qsTr("Güncellemeyi kur") : Updates.updateAvailable && Updates.installable ? qsTr("Güncellemeyi indir") : qsTr("Güncellemeleri kontrol et"); primary: true; enabled: !Updates.busy && !Controller.mockMode; onClicked: Updates.downloaded ? Updates.install() : Updates.updateAvailable && Updates.installable ? Updates.download() : Updates.check() }
                    SettingsControls.Button { Layout.fillWidth: true; text: qsTr("Önceki PiOS sürümünü geri yükle…"); enabled: !Updates.busy && Updates.recoveryAvailable && !Controller.mockMode; onClicked: recoveryDialog.open() }
                    SettingsControls.Button { Layout.fillWidth: true; text: qsTr("Yarıda kalan kurulumu onar"); enabled: !Updates.busy && !Controller.mockMode; onClicked: Updates.repair() }
                }
                SettingsControls.Link { label: qsTr("Daha fazla bilgi"); hint: qsTr("Sürüm, lisanslar ve yardım"); iconName:"help-about-symbolic"; onTriggered: root.navigate("About") }
            }
        }
        ColumnLayout {
            visible: root.category === "Storage"; Layout.fillWidth: true; spacing: 12
            SettingsControls.Card {
                readonly property var disk: SettingsData.volumes.length ? SettingsData.volumes[0] : ({})
                id: diskCard
                RowLayout {
                    Layout.fillWidth: true; spacing: 14
                    SettingsControls.Icon { name:"drive-harddisk-symbolic"; Layout.preferredWidth: 38; Layout.preferredHeight: 38 }
                    ColumnLayout {
                        Layout.fillWidth: true
                        SettingsControls.Title { text: qsTr("Sistem diski") }
                        SettingsControls.Caption { text: diskCard.disk.totalText ? qsTr("%1 boş · %2 toplam").arg(diskCard.disk.freeText).arg(diskCard.disk.totalText) : qsTr("Depolama bilgisi alınamıyor") }
                    }
                    SettingsControls.Label { Layout.fillWidth: false; text: diskCard.disk.totalText ? Math.round(diskCard.disk.percent)+"%" : "—" }
                }
                UsageBar { percent: diskCard.disk.percent || 0 }
                SettingsControls.InfoRow { label: qsTr("Kullanılan alan"); value: diskCard.disk.usedText || "—" }
            }
            SettingsControls.Title { text: qsTr("Bölümler ve bağlı sürücüler") }
            SettingsControls.Card {
                Repeater {
                    model: SettingsData.volumes
                    delegate: ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true; spacing: 5
                        SettingsControls.InfoRow {
                            iconName: "drive-harddisk-symbolic"
                            label: modelData.mount + " · " + modelData.filesystem
                            value: qsTr("%1 boş · %2 toplam").arg(modelData.freeText).arg(modelData.totalText)
                        }
                        UsageBar { percent: modelData.percent; implicitHeight: 5 }
                    }
                }
                SettingsControls.Caption { visible: !SettingsData.volumes.length; text: qsTr("Bağlı sürücü bilgisi bulunamadı.") }
            }
            SettingsControls.Title { text: qsTr("Alan aç ve sürücüleri yönet") }
            SettingsControls.Link { label: qsTr("Büyük dosyaları bul"); hint: qsTr("Bir boyut eşiği seç ve PiProtect ile tara"); iconName: "system-search-symbolic"; onTriggered: Controller.openStorageCare(true) }
            SettingsControls.Link { label: qsTr("Depolamayı temizle"); hint: qsTr("Temizleyebileceğin önbellekleri ve geçici dosyaları incele"); iconName: "user-trash-symbolic"; onTriggered: Controller.openStorageCare(false) }
            SettingsControls.Link { label: qsTr("Diskleri yönet"); hint: SettingsData.toolAvailable("storage") ? qsTr("Bölümler, sürücü bilgileri ve disk sağlığı") : qsTr("GNOME Disks veya bölüm yöneticisi kurulu değil"); iconName:"drive-harddisk-symbolic"; onTriggered: { if (SettingsData.toolAvailable("storage")) SettingsData.openTool("storage"); else root.showSheet("storageTools") } }
            SettingsControls.Link { label: qsTr("Depolama analizi"); hint: SettingsData.toolAvailable("usage") ? qsTr("Alan kaplayan klasörleri incele") : qsTr("Disk Usage Analyzer veya Filelight kurulu değil"); iconName:"view-statistics-symbolic"; onTriggered: { if (SettingsData.toolAvailable("usage")) SettingsData.openTool("usage"); else root.showSheet("storageTools") } }
            SettingsControls.Button { text: qsTr("Bilgileri yenile"); onClicked: SettingsData.refreshSystem() }
        }
        GridLayout {
            visible: root.category === "About"; Layout.fillWidth: true; columns: root.width>=760 ? 2 : 1; columnSpacing: 16; rowSpacing: 14
            MachineCard { Layout.preferredWidth: root.width*0.7; Layout.alignment: Qt.AlignTop }
            SettingsControls.Card {
                Layout.preferredWidth: root.width*0.3; Layout.alignment: Qt.AlignTop
                Image { Layout.alignment: Qt.AlignHCenter; Layout.preferredWidth: 64; Layout.preferredHeight: 64; source: "image://theme/org.fidan.PiOS" }
                SettingsControls.Title { text: "PiOS"; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 22 }
                SettingsControls.Caption { text: Product.version+" · "+Product.channel; horizontalAlignment: Text.AlignHCenter }
                SettingsControls.Caption { text: qsTr("Özgür yazılım, açık kaynak."); horizontalAlignment: Text.AlignHCenter }
                SettingsControls.Button { Layout.fillWidth: true; text: qsTr("Lisanslar"); onClicked: root.navigate("System/licenses") }
                SettingsControls.Button { Layout.fillWidth: true; text: qsTr("Sistem güncellemeleri"); onClicked: root.navigate("System") }
                SettingsControls.Button { Layout.fillWidth: true; text: qsTr("Yardım ve kısayollar"); onClicked: SettingsData.openHelp() }
                SettingsControls.Caption { text: qsTr("Debian ve açık kaynak topluluğuyla geliştirildi."); horizontalAlignment: Text.AlignHCenter }
            }
        }
        SettingsControls.Caption { visible: SettingsData.actionError.length>0; text: SettingsData.actionError; color: Controller.darkTheme ? Controller.themeColor("#FFB3A3", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#A43138", Controller.themeMode, Controller.darkTheme) }
    }
    component UsageBar: Rectangle {
        id: meter
        property real percent: 0
        Layout.fillWidth: true; implicitHeight: 9; radius: height / 2
        color: Controller.darkTheme ? "#343b4b" : "#dce2ee"
        Accessible.role: Accessible.ProgressBar
        Accessible.name: qsTr("Kullanılan alan")
        Accessible.description: Math.round(percent) + "%"
        Rectangle {
            width: parent.width * Math.min(100, Math.max(0, meter.percent)) / 100
            height: parent.height; radius: parent.radius
            color: meter.percent >= 90 ? "#db9c51" : Controller.accentColor
        }
    }
    Dialog {
        id: recoveryDialog; anchors.centerIn: parent; width: Math.max(280, Math.min(420, root.width - 20)); modal: true
        implicitHeight: 300
        title: qsTr("Önceki PiOS paketleri geri yüklensin mi?")
        standardButtons: Dialog.Cancel | Dialog.Ok
        contentItem: Label { wrapMode: Text.WordWrap; text: qsTr("Çalışmalarını kaydet. Bu işlem son güncelleme öncesindeki PiOS paketlerini geri yükler; kişisel dosyaların ve Debian'ın diğer paketleri geri alınmaz.") }
        onAccepted: Updates.rollback()
    }
    ColumnLayout {
            id:detailBody; width:root.width; visible:root.sheet.length>0
            spacing: 13
            ColumnLayout {
                visible: root.sheet === "date"; Layout.fillWidth: true
                SettingsControls.Label { text: qsTr("Saat dilimini değiştir") }
                TextField { id: timezoneInput; Layout.fillWidth: true; text: SettingsData.info.timezone || "UTC"; placeholderText: "Europe/Istanbul"; maximumLength: 100; Accessible.name: qsTr("Saat dilimi") }
                SettingsControls.Button { text: qsTr("Uygula"); enabled: !SettingsData.actionBusy && !Controller.mockMode; onClicked: SettingsData.setTimezone(timezoneInput.text) }
            }
            SettingsControls.Card {
                visible: root.sheet === "region"; Layout.fillWidth: true
                SettingsControls.Title { text: qsTr("Görüntüleme dili") }
                SettingsControls.InfoRow { label: qsTr("Geçerli oturum"); value: SettingsData.info.locale }
                SettingsControls.Combo { model: ["Türkçe", "English"]; currentIndex: Controller.sessionLanguage.startsWith("tr") ? 0 : 1; onActivated: Controller.sessionLanguage = currentIndex === 0 ? "tr_TR.UTF-8" : "en_US.UTF-8" }
                SettingsControls.Caption { text: qsTr("Yeni dil sonraki masaüstü oturumunda uygulanır.") }
            }
            SettingsControls.Card {
                visible: root.sheet === "region"
                readonly property date today: new Date()
                id: formats
                SettingsControls.Title { text: qsTr("Bölge ve tarih biçimi") }
                SettingsControls.InfoRow { label: qsTr("Saat dilimi"); value: SettingsData.info.timezone }
                SettingsControls.Combo {
                    Accessible.name: qsTr("Görev çubuğunda tarih biçimi")
                    model: [qsTr("Sistem biçimi · %1").arg(Qt.formatDate(formats.today, Qt.locale().dateFormat(Locale.ShortFormat))),
                            Qt.formatDate(formats.today, "yyyy-MM-dd"), Qt.formatDate(formats.today, "dd.MM.yyyy")]
                    currentIndex: ["locale","iso","day-first"].indexOf(Controller.dateFormat)
                    onActivated: Controller.dateFormat = ["locale","iso","day-first"][currentIndex]
                }
                SettingsControls.Link { label: qsTr("Tarih ve saat ayarları"); iconName: "preferences-system-time-symbolic"; onTriggered: root.showSheet("date") }
            }
            SettingsControls.Card {
                visible: root.sheet === "region"
                SettingsControls.Title { text: qsTr("Klavye düzeni") }
                SettingsControls.Combo { property var layouts:["us","tr","de","gb"]; model:["English (US)","Türkçe","Deutsch","English (UK)"]; currentIndex:Math.max(0,layouts.indexOf(Controller.keyboardLayout)); onActivated:Controller.keyboardLayout=layouts[currentIndex] }
                SettingsControls.Caption { text: qsTr("Yeni düzen sonraki masaüstü oturumunda uygulanır.") }
            }
            ColumnLayout { visible: root.sheet === "date"; Layout.fillWidth: true; SettingsControls.InfoRow { label:qsTr("Yerel saat"); value: SettingsData.info.time } SettingsControls.InfoRow { label:qsTr("Saat dilimi"); value:SettingsData.info.timezone } SettingsControls.Toggle { label:qsTr("Otomatik saat eşitleme"); hint: SettingsData.info.ntpAvailable ? qsTr("Sistem yetkilendirmesi gerekebilir") : qsTr("Bu ortamda saat eşitleme hizmeti kullanılamıyor"); checked: SettingsData.info.ntpEnabled; enabled: SettingsData.info.ntpAvailable && !SettingsData.actionBusy; onToggled: value => SettingsData.setNtp(value) } }
            ColumnLayout { visible: root.sheet === "users"; Layout.fillWidth: true; SettingsControls.InfoRow { label:qsTr("Kullanıcı"); value:SettingsData.info.user } SettingsControls.InfoRow { label:qsTr("Ev klasörü"); value:SettingsData.info.home } SettingsControls.Caption { text: SettingsData.toolAvailable("users") ? qsTr("Hesap değişiklikleri yönetici yetkisi isteyebilir.") : qsTr("Bu sistemde grafik hesap yöneticisi kurulu değil.") } SettingsControls.Button { text:qsTr("Hesapları yönet"); enabled:SettingsData.toolAvailable("users"); onClicked:SettingsData.openTool("users") } }
            SettingsControls.Caption { visible: root.sheet === "backup" || root.sheet === "storageTools"; text: root.sheet === "backup" ? qsTr("Dosya yedeklerini yönetmek için Déjà Dup gibi bir yedekleme uygulaması kullanabilirsin. Burada otomatik yedekleme etkinleştirilmiş değildir.") : qsTr("Diskleri yönetmek için GNOME Disks, klasör boyutlarını incelemek için Disk Usage Analyzer kullanabilirsin. Bu araçlar ayrıca kurulur.") }
            SettingsControls.Button { visible:root.sheet === "backup" && SettingsData.toolAvailable("backup"); text:qsTr("Yedekleme ve geri yüklemeyi aç"); onClicked:SettingsData.openTool("backup") }
            SettingsControls.Button { visible:root.sheet === "storageTools" || (root.sheet === "backup" && !SettingsData.toolAvailable("backup")); text:qsTr("Uygulama mağazasını aç"); onClicked:Controller.openSoftwareCenter() }
            ColumnLayout { visible:root.sheet === "advanced"; Layout.fillWidth:true; SettingsControls.Button { text:qsTr("Depolama"); onClicked:{ root.navigate("Storage") } } SettingsControls.Button { text:qsTr("Klavye ve fare"); onClicked:{ root.navigate("Keyboard & Mouse") } } SettingsControls.Button { text:qsTr("Gizlilik"); onClicked:{ root.navigate("Privacy") } } SettingsControls.Button { text:qsTr("Görev yöneticisi"); onClicked:Controller.openTaskManager() } }
            SettingsControls.Caption { visible:SettingsData.actionError.length>0; text:SettingsData.actionError; color:Controller.themeColor("#EAA495", Controller.themeMode, Controller.darkTheme) }
            SettingsControls.Card { visible:root.sheet === "licenses"; SettingsControls.Title { text:"GNU GPL v3 · Project Fidan" } TextArea { Layout.fillWidth:true; implicitHeight:500; text:SettingsData.licenseText; readOnly:true; wrapMode:TextEdit.Wrap; selectByMouse:true; color:Controller.darkTheme ? Controller.themeColor("#F2F7F4", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#18261F", Controller.themeMode, Controller.darkTheme); background:Item {} } }
        }
}
