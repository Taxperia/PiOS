// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    id: root
    property string page: "Sound"
    readonly property var hub: SettingsData.desktop
    readonly property var state: hub.state
    implicitHeight: body.implicitHeight
    Component.onCompleted: hub.refresh()
    Timer { interval: 15000; repeat: true; running: root.visible; onTriggered: hub.refresh() }
    component AudioDevice: SettingsControls.Card {
        id: device
        property var record
        property string kind
        RowLayout { Layout.fillWidth: true; SettingsControls.Icon { name: device.kind === "sink" ? "audio-speakers-symbolic" : "audio-input-microphone-symbolic" } ColumnLayout { Layout.fillWidth: true; SettingsControls.Title { text: device.record.description } SettingsControls.Caption { text: device.record.default ? qsTr("Varsayılan aygıt") : device.record.name } } SettingsControls.Button { visible: !device.record.default; text: qsTr("Varsayılan yap"); enabled: !root.hub.busy && !Controller.mockMode; onClicked: root.hub.setAudioDefault(device.kind,device.record.name) } }
        RowLayout {
            Layout.fillWidth: true
            SettingsControls.Slider { id: volume; from: 0; to: 100; value: device.record.volume; enabled: !root.hub.busy && !Controller.mockMode; onMoved: if(!pressed) root.hub.setAudioVolume(device.kind,device.record.name,Math.round(value)); onPressedChanged: if(!pressed && !root.hub.busy) root.hub.setAudioVolume(device.kind,device.record.name,Math.round(value)) }
            SettingsControls.Label { Layout.fillWidth: false; text: Math.round(volume.value)+"%" }
            SettingsControls.Button { text: device.record.muted ? qsTr("Sesi aç") : qsTr("Sessize al"); enabled: !root.hub.busy && !Controller.mockMode; onClicked: root.hub.setAudioMute(device.kind,device.record.name,!device.record.muted) }
        }
        SettingsControls.Combo { property var ports: device.record.ports || []; visible: ports.length > 0; model: ports.map(function(port){ return port.description+(port.available ? "" : qsTr(" (bağlı değil)")) }); currentIndex: Math.max(0,ports.findIndex(function(port){return port.name === device.record.port})); enabled: !root.hub.busy && !Controller.mockMode; onActivated: if(ports[currentIndex].available) root.hub.setAudioPort(device.kind,device.record.name,ports[currentIndex].name) }
    }
    ColumnLayout {
        id: body; width: root.width; spacing: 14
        ColumnLayout {
            visible: root.page === "Sound"; Layout.fillWidth: true; spacing: 12
            SettingsControls.Segments { id: soundSection; labels: [qsTr("Hoparlör ve kulaklık"), qsTr("Mikrofon"), qsTr("Ses karıştırıcısı")] }
            Repeater {
                model: soundSection.currentIndex === 0 ? (root.state.outputs || []) : soundSection.currentIndex === 1 ? (root.state.inputs || []) : []
                delegate: AudioDevice { required property var modelData; record: modelData; kind: soundSection.currentIndex === 0 ? "sink" : "source" }
            }
            SettingsControls.Caption { visible: soundSection.currentIndex === 0 && !(root.state.outputs || []).length; text: hub.refreshing ? qsTr("Ses aygıtları okunuyor…") : qsTr("Kullanılabilir ses çıkışı bulunamadı.") }
            SettingsControls.Caption { visible: soundSection.currentIndex === 1 && !(root.state.inputs || []).length; text: hub.refreshing ? qsTr("Ses aygıtları okunuyor…") : qsTr("Kayıt için kullanılabilen mikrofon bulunamadı.") }
            Repeater {
                model: soundSection.currentIndex === 2 ? (root.state.streams || []) : []
                delegate: SettingsControls.Card {
                    id: stream
                    required property var modelData
                    readonly property var outputs: root.state.outputs || []
                    RowLayout {
                        Layout.fillWidth: true
                        SettingsControls.Icon { name: "audio-volume-high-symbolic" }
                        SettingsControls.Title { text: stream.modelData.name }
                        SettingsControls.Button {
                            text: stream.modelData.muted ? qsTr("Sesi aç") : qsTr("Sessize al")
                            enabled: !root.hub.busy && !Controller.mockMode
                            onClicked: root.hub.setApplicationMute(stream.modelData.id, !stream.modelData.muted)
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        SettingsControls.Slider {
                            id: level
                            Accessible.name: qsTr("Uygulama ses düzeyi")
                            from: 0; to: 100; value: stream.modelData.volume
                            enabled: !root.hub.busy && !Controller.mockMode
                            onMoved: if (!pressed) root.hub.setApplicationVolume(stream.modelData.id, Math.round(value))
                            onPressedChanged: if (!pressed && !root.hub.busy) root.hub.setApplicationVolume(stream.modelData.id, Math.round(value))
                        }
                        SettingsControls.Label { Layout.fillWidth: false; text: Math.round(level.value) + "%" }
                    }
                    SettingsControls.Combo {
                        Accessible.name: qsTr("Uygulama ses çıkışı")
                        model: stream.outputs.map(output => output.description)
                        currentIndex: stream.outputs.findIndex(output => output.index === stream.modelData.sink)
                        enabled: stream.outputs.length > 1 && !root.hub.busy && !Controller.mockMode
                        onActivated: root.hub.moveApplicationAudio(stream.modelData.id, stream.outputs[currentIndex].name)
                    }
                }
            }
            SettingsControls.Caption { visible: soundSection.currentIndex === 2 && !(root.state.streams || []).length; text: qsTr("Ses çalan uygulamalar burada görünür.") }
        }
        ColumnLayout {
            visible: root.page === "Bluetooth"; Layout.fillWidth: true; spacing: 12
            readonly property var devices: root.state.bluetoothDevices || []
            id: bluetoothPage
            SettingsControls.Card {
                SettingsControls.Toggle {
                    label: qsTr("Bluetooth")
                    hint: Controller.bluetoothAvailable ? qsTr("Kulaklık, klavye ve diğer kablosuz aygıtlar") : qsTr("Bluetooth bağdaştırıcısı bulunamadı.")
                    checked: Controller.bluetoothEnabled && Controller.bluetoothAvailable
                    enabled: Controller.bluetoothAvailable && !root.hub.busy
                    onToggled: Controller.toggleBluetooth()
                }
                SettingsControls.Button {
                    text: root.hub.busy ? qsTr("İşlem sürüyor…") : qsTr("Yakındaki aygıtları tara")
                    enabled: Controller.bluetoothEnabled && root.state.bluetoothAdapter && !root.hub.busy
                    onClicked: root.hub.scanBluetooth()
                }
            }
            Repeater {
                model: Controller.bluetoothEnabled ? bluetoothPage.devices : []
                delegate: SettingsControls.Card {
                    id: bluetooth
                    required property var modelData
                    RowLayout {
                        Layout.fillWidth: true
                        SettingsControls.Icon { name: "bluetooth-symbolic" }
                        ColumnLayout {
                            Layout.fillWidth: true
                            SettingsControls.Title { text: bluetooth.modelData.name; textFormat: Text.PlainText }
                            SettingsControls.Caption {
                                text: (bluetooth.modelData.connected ? qsTr("Bağlı") : bluetooth.modelData.paired ? qsTr("Eşleştirildi") : qsTr("Yakındaki aygıt"))
                                      + " · " + bluetooth.modelData.address
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        SettingsControls.Button {
                            text: bluetooth.modelData.connected ? qsTr("Bağlantıyı kes") : bluetooth.modelData.paired ? qsTr("Bağlan") : qsTr("Eşleştir")
                            enabled: !root.hub.busy
                            onClicked: root.hub.manageBluetoothDevice(bluetooth.modelData.address,
                                bluetooth.modelData.connected ? "disconnect" : bluetooth.modelData.paired ? "connect" : "pair")
                        }
                        SettingsControls.Button {
                            visible: bluetooth.modelData.paired
                            text: qsTr("Aygıtı unut…")
                            enabled: !root.hub.busy
                            onClicked: {
                                forget.address = bluetooth.modelData.address
                                forget.open()
                            }
                        }
                    }
                }
            }
            SettingsControls.Caption {
                visible: Controller.bluetoothEnabled && !bluetoothPage.devices.length
                text: qsTr("Bir aygıtı görünür yaptığında yakındaki aygıtları tara.")
            }
            SettingsControls.Link {
                label: qsTr("PIN ile eşleştirme")
                hint: qsTr("PIN veya eşleştirme onayı isteyen aygıtlar")
                iconName: "bluetooth-symbolic"
                enabled: Controller.bluetoothEnabled
                onTriggered: Controller.openSystemTool("bluetooth")
            }
        }
        ColumnLayout {
            visible: root.page === "Power"; Layout.fillWidth: true; spacing: 12
            SettingsControls.Card {
                SettingsControls.Title { text: qsTr("Güç modu") }
                SettingsControls.Caption { text: qsTr("Yalnızca bu cihazın sunduğu güç profilleri uygulanabilir.") }
                RowLayout {
                    Layout.fillWidth: true
                    Repeater {
                        model: [{id:"power-saver",name:qsTr("Enerji tasarrufu"),icon:"battery-low-symbolic"},{id:"balanced",name:qsTr("Dengeli"),icon:"battery-good-symbolic"},{id:"performance",name:qsTr("Yüksek performans"),icon:"power-profile-performance-symbolic"}]
                        delegate: SettingsControls.Option { required property var modelData; text: modelData.name; iconName: modelData.icon; selected: root.state.profile === modelData.id; enabled: (root.state.profiles || []).includes(modelData.id) && !root.hub.busy && !Controller.mockMode; onClicked: root.hub.setPowerProfile(modelData.id) }
                    }
                }
                SettingsControls.Caption { visible: !(root.state.profiles || []).length; text: qsTr("Güç profili hizmeti veya donanım desteği bulunamadı. WSL/sanal makinelerde bu normal olabilir.") }
            }
            Repeater { model: root.state.batteries || []; delegate: SettingsControls.Card { required property var modelData; SettingsControls.Title { text: qsTr("Pil · %1%").arg(modelData.capacity) } SettingsControls.Caption { text: modelData.name+" · "+modelData.status } } }
            OtherSettingsPage { category: "Power"; modernPower: true; Layout.fillWidth: true; Layout.preferredHeight: implicitHeight }
            SettingsControls.Card {
                SettingsControls.Title { text: qsTr("Tarayıcı oturumu") }
                SettingsControls.Caption { text: qsTr("Boşta kalınca çıkış varsayılan olarak kapalıdır. Süreyi tarayıcı masaüstündeki Oturum araçları bölümünden seçebilirsin.") }
            }
        }
        ColumnLayout {
            visible: root.page === "Keyboard & Mouse"; Layout.fillWidth: true; spacing: 12
            OtherSettingsPage { category: "Keyboard & Mouse"; Layout.fillWidth: true; Layout.preferredHeight: implicitHeight }
            SettingsControls.Card {
                SettingsControls.Title { text: qsTr("Fare ve dokunmatik yüzey") }
                SettingsControls.Toggle { label: qsTr("Birincil düğme sağda"); hint: qsTr("Sol el kullanımı"); checked: root.hub.input.leftHanded; enabled: !Controller.mockMode; onToggled: value => root.hub.setInput("leftHanded",value) }
                SettingsControls.Toggle { label: qsTr("Doğal kaydırma"); checked: root.hub.input.naturalScroll; enabled: !Controller.mockMode; onToggled: value => root.hub.setInput("naturalScroll",value) }
                SettingsControls.Toggle { label: qsTr("Dokunarak tıklama"); hint: qsTr("Dokunmatik yüzey destekliyorsa uygulanır"); checked: root.hub.input.tap; enabled: !Controller.mockMode; onToggled: value => root.hub.setInput("tap",value) }
                SettingsControls.Label { text: qsTr("İşaretçi hızı") }
                SettingsControls.Slider { from: -1; to: 1; stepSize: 0.05; value: root.hub.input.pointerSpeed; enabled: !Controller.mockMode; onMoved: if(!pressed) root.hub.setInput("pointerSpeed",value); onPressedChanged: if(!pressed) root.hub.setInput("pointerSpeed",value) }
            }
            SettingsControls.Card {
                SettingsControls.Title { text: qsTr("Tuş tekrarı") }
                SettingsControls.Label { text: qsTr("Tekrar hızı · %1 tuş/sn").arg(Math.round(rate.value)) }
                SettingsControls.Slider { id: rate; from: 1; to: 80; stepSize: 1; value: root.hub.input.repeatRate; enabled: !Controller.mockMode; onMoved: if(!pressed) root.hub.setInput("repeatRate",Math.round(value)); onPressedChanged: if(!pressed) root.hub.setInput("repeatRate",Math.round(value)) }
                SettingsControls.Label { text: qsTr("Tekrardan önce bekleme · %1 ms").arg(Math.round(delay.value)) }
                SettingsControls.Slider { id: delay; from: 200; to: 1500; stepSize: 50; value: root.hub.input.repeatDelay; enabled: !Controller.mockMode; onMoved: if(!pressed) root.hub.setInput("repeatDelay",Math.round(value)); onPressedChanged: if(!pressed) root.hub.setInput("repeatDelay",Math.round(value)) }
                SettingsControls.Caption { text: qsTr("Kişisel Labwc profiline kaydedilir. İç içe WSL oturumunda fare hızı gibi donanım davranışını Windows belirleyebilir.") }
            }
        }
        SettingsControls.Caption { visible: root.hub.error.length>0; text: root.hub.error; color: Controller.darkTheme ? Controller.themeColor("#FFB3A3", Controller.themeMode, Controller.darkTheme) : Controller.themeColor("#A43138", Controller.themeMode, Controller.darkTheme) }
    }
    Dialog {
        id: forget
        property string address
        parent: Overlay.overlay; anchors.centerIn: parent; modal: true
        title: qsTr("Bluetooth aygıtı unutulsun mu?")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: root.hub.manageBluetoothDevice(address, "remove")
    }
}
