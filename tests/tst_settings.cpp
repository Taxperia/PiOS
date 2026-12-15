// SPDX-License-Identifier: GPL-3.0-or-later
#include "SettingsData.h"
#include "ShellController.h"
#include "ProductInfo.h"
#include "SystemMonitor.h"
#include "UpdateController.h"
#include "DisplayController.h"
#include "DesktopSettings.h"
#include "ThemeIconProvider.h"
#include <QtTest>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlComponent>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QSettings>
#include <QStorageInfo>
#include <QSysInfo>
#include <QWheelEvent>
#include <QFile>
#include <QImage>
#include <QTime>
#include <QTranslator>
#include <QFileInfo>
#include <QScopeGuard>
#include <QJsonDocument>
#include <QJsonArray>
#include <memory>

class SettingsTest final : public QObject {
    Q_OBJECT
    QTemporaryDir home;
    QByteArray originalPath;
    static void write(const QString &path, const QByteArray &bytes) {
        QFile file(path); QVERIFY(file.open(QIODevice::WriteOnly)); QCOMPARE(file.write(bytes), bytes.size());
    }
    static QQuickItem *visual(QQuickItem *item, const QString &name) {
        if(item->objectName()==name && item->isVisible()) return item;
        for(auto *child:item->childItems()) if(auto *found=visual(child,name)) return found;
        return nullptr;
    }
private slots:
    void initTestCase() {
        QVERIFY(home.isValid()); QStandardPaths::setTestModeEnabled(false);
        qputenv("XDG_CONFIG_HOME", home.path().toUtf8()); originalPath=qgetenv("PATH"); QQuickStyle::setStyle("Basic");
    }
    void cleanup() { qputenv("PATH", originalPath); QFile::remove(home.filePath("fidan/shell.conf")); }
    void appearancePersistsAcrossControllers() {
        ShellController first(true,true), second(true,true);
        first.setThemeMode("light"); first.setAccentColor("#2589ff"); first.setDockPosition("bottom"); first.setDockIconSize(40);
        QTRY_COMPARE_WITH_TIMEOUT(second.dockPosition(), "bottom", 5000);
        QCOMPARE(second.themeMode(), "light"); QVERIFY(!second.darkTheme()); QCOMPARE(second.accentColor(), "#2589ff"); QCOMPARE(second.dockIconSize(),40);
        first.setThemeMode("invalid"); first.setDockPosition("middle"); first.setAccentColor("transparent");
        QCOMPARE(first.themeMode(),"light"); QCOMPARE(first.dockPosition(),"bottom"); QCOMPARE(first.accentColor(),"#2589ff");
        first.setDockIconSize(1000); QCOMPARE(first.dockIconSize(),48);
        first.setThemeMode("auto"); QCOMPARE(first.themeMode(),"auto");
        QCOMPARE(first.darkTheme(),QTime::currentTime().hour()<8 || QTime::currentTime().hour()>=19);
        QImage image(40,20,QImage::Format_RGB32); image.fill(Qt::red); QVERIFY(image.save(home.filePath("lock photo.png")));
        first.setLockWallpaperUrl(QUrl::fromLocalFile(home.filePath("lock photo.png")).toString());
        QVERIFY(!first.lockWallpaperUrl().isEmpty()); const auto saved=first.lockWallpaperUrl(); first.setLockWallpaperUrl("https://invalid.example/photo.png"); QCOMPARE(first.lockWallpaperUrl(),saved);
    }
    void legacyGreenMigratesToNeutralDarkWithoutChangingAccent() {
        QVERIFY(QDir().mkpath(home.filePath("fidan")));
        QSettings legacy(home.filePath("fidan/shell.conf"),QSettings::IniFormat);
        legacy.setValue("appearance/themeMode","green");legacy.setValue("appearance/accentColor","#63de8a");legacy.sync();
        ShellController controller(true,true);QCOMPARE(controller.themeMode(),"dark");
        QCOMPARE(controller.accentColor(),"#3d8bfd");
        QQmlEngine engine;engine.rootContext()->setContextProperty("Controller",&controller);
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nRectangle {color:Controller.themeColor(\"#132A27\",Controller.themeMode,Controller.darkTheme)}",QUrl());
        std::unique_ptr<QObject> item(component.create());QVERIFY2(item,qPrintable(component.errorString()));
        const QColor black=item->property("color").value<QColor>();
        QCOMPARE(black.red(),black.green());QCOMPARE(black.green(),black.blue());QVERIFY(black.lightness()<40);
        controller.setAccentColor("#ed449a");QCOMPARE(controller.accentColor(),"#ed449a");
        QCOMPARE(controller.themeColor("#63DE8A","dark",true),QColor("#ed449a"));
        QCOMPARE(controller.themeColor("#D20D1714","dark",true).alpha(),255);
        controller.setThemeMode("green");QCOMPARE(controller.themeMode(),"dark");
        ShellController restored(true,true);QCOMPARE(restored.themeMode(),"dark");
    }
    void terminalProfileFollowsThemeInGeneralSection() {
        const QByteArray path=qgetenv("PATH");qputenv("PATH","/nonexistent");
        const auto restore=qScopeGuard([&]{qputenv("PATH",path);});
        QVERIFY(QDir().mkpath(home.filePath("qterminal.org")));
        const QString ini=home.filePath("qterminal.org/qterminal.ini");
        {QFile file(ini);QVERIFY(file.open(QIODevice::WriteOnly));file.write("[General]\ncolorScheme=DarkPastels\nfontFamily=Hack\n\n[%General]\ncolorScheme=Stale\n\n[Fidan]\nConfigVersion=3\n");}
        ShellController controller(true,false);controller.setThemeMode("dark");controller.openTerminal();
        QFile file(ini);QVERIFY(file.open(QIODevice::ReadOnly));const QString text=QString::fromUtf8(file.readAll());
        QVERIFY2(!text.contains("[%General]"),qPrintable(text));
        QSettings terminal(ini,QSettings::IniFormat);
        QCOMPARE(terminal.value("colorScheme").toString(),"PiOS-Dark");
        QCOMPARE(terminal.value("fontFamily").toString(),"DejaVu Sans Mono");
        QCOMPARE(terminal.value("Fidan/ConfigVersion").toInt(),5);
        QVERIFY(!terminal.value("AskOnExit", true).toBool());
        QVERIFY(!terminal.value("highlightCurrentTerminal", true).toBool());
        controller.setThemeMode("light");controller.openTerminal();terminal.sync();
        QCOMPARE(terminal.value("colorScheme").toString(),"PiOS-Light");
        controller.setThemeMode("dark");
    }
    void welcomeResumesAndKeepsUserPreferences() {
        qputenv("PATH", "/nonexistent"); // Read-only controller test; do not start desktop helper processes.
        ShellController first(false, false);
        QVERIFY(first.firstBootVisible());
        first.setWelcomeStep(3); first.setDateFormat("iso"); first.setSessionLanguage("tr_TR.UTF-8");
        first.setPanelPosition("bottom"); first.setPanelStyle("compact");
        first.setPanelOption("height", 62); first.setPanelOption("border", 2);
        first.setPanelOption("compactTray", true); first.setPanelOption("workspaceMenu", true);
        first.setWelcomeStep(99); first.setDateFormat("bad"); first.setSessionLanguage("en_US.UTF-8\nmalicious");
        first.setPanelPosition("side"); first.setPanelStyle("bad");
        ShellController resumed(false, false);
        QCOMPARE(resumed.welcomeStep(), 3); QCOMPARE(resumed.dateFormat(), "iso");
        QCOMPARE(resumed.sessionLanguage(), "tr_TR.UTF-8"); QCOMPARE(resumed.panelPosition(), "bottom"); QCOMPARE(resumed.panelStyle(), "compact");
        QCOMPARE(resumed.panelAppearance().value("height").toInt(), 62);
        QCOMPARE(resumed.panelAppearance().value("border").toInt(), 2);
        QVERIFY(resumed.panelAppearance().value("compactTray").toBool());
        QVERIFY(resumed.panelAppearance().value("workspaceMenu").toBool());
        QCOMPARE(resumed.dateText(), QDate::currentDate().toString("yyyy-MM-dd"));
        QVERIFY(resumed.finishWelcome()); QVERIFY(!resumed.firstBootVisible()); QVERIFY(!resumed.lockScreenVisible());
        ShellController completed(false, false); QVERIFY(!completed.firstBootVisible());
        completed.ShowWelcome(); QVERIFY(completed.firstBootVisible()); QCOMPARE(completed.welcomeStep(), 0);
        completed.dismissWelcome(); QVERIFY(!completed.firstBootVisible());
    }
    void welcomePagesRemainUsable_data() {
        QTest::addColumn<int>("width"); QTest::addColumn<int>("height");
        QTest::newRow("720p") << 900 << 650; QTest::newRow("small") << 600 << 500; QTest::newRow("light") << 900 << 650;
    }
    void welcomePagesRemainUsable() {
        QFETCH(int, width); QFETCH(int, height);
        QTranslator translator;
        const QString translation = qEnvironmentVariable("FIDAN_WELCOME_TRANSLATOR");
        if (!translation.isEmpty()) { QVERIFY(translator.load(translation)); QCoreApplication::installTranslator(&translator); }
        ShellController controller(true,true); SettingsData data(true); UpdateController updates;
        controller.setThemeMode(QByteArray(QTest::currentDataTag()) == "light" ? "light" : "dark");
        QQmlEngine engine; engine.rootContext()->setContextProperty("Controller", &controller);
        engine.rootContext()->setContextProperty("SettingsData", &data); engine.rootContext()->setContextProperty("Updates", &updates);
        QStringList warnings; connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors){ for (const auto &error: errors) warnings.append(error.toString()); });
        QQmlComponent component(&engine, QUrl::fromLocalFile(QString(FIDAN_SOURCE_DIR) + "/src/shell/qml/components/WelcomeWizard.qml"));
        std::unique_ptr<QObject> object(component.create()); QVERIFY2(object, qPrintable(component.errorString()));
        auto *item = qobject_cast<QQuickItem *>(object.get()); QVERIFY(item);
        QQuickWindow window; window.resize(width,height); item->setParentItem(window.contentItem()); item->setSize(QSizeF(width,height)); window.show();
        auto *next = object->findChild<QObject *>("welcomeNext"); auto *back = object->findChild<QObject *>("welcomeBack"); QVERIFY(next && back);
        for (int step = 0; step < 6; ++step) {
            QCOMPARE(controller.welcomeStep(), step); QTest::qWait(50);
            QVERIFY(next->property("enabled").toBool());
            const auto output = qEnvironmentVariable("FIDAN_WELCOME_CAPTURE_DIR");
            if (!output.isEmpty()) { QVERIFY(QDir().mkpath(output)); QVERIFY(window.grabWindow().save(output + QString("/welcome-%1-%2x%3%4.png").arg(step).arg(width).arg(height).arg(controller.darkTheme() ? "" : "-light"))); }
            QVERIFY(QMetaObject::invokeMethod(next, "clicked"));
        }
        QSettings saved(home.filePath("fidan/shell.conf"), QSettings::IniFormat); QVERIFY(saved.value("welcome/completed").toBool());
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n'))); window.close();
    }
    void systemAndStorageAreReal() {
        SettingsData data(true);
        QCOMPARE(data.info().value("architecture").toString(),QSysInfo::currentCpuArchitecture());
        QCOMPARE(data.info().value("kernel").toString(),QSysInfo::kernelVersion());
        QVERIFY(!data.info().value("cpu").toString().isEmpty()); QVERIFY(!data.volumes().isEmpty());
        const auto root=data.volumes().first().toMap(); QStorageInfo storage("/");
        QCOMPARE(root.value("mount").toString(),"/"); QCOMPARE(root.value("total").toLongLong(),storage.bytesTotal());
        QVERIFY(root.value("percent").toDouble()>=0 && root.value("percent").toDouble()<=100);
        QVERIFY(data.wallpapers().size()>=8);
        for(const auto &item:data.wallpapers()) QVERIFY(QFileInfo::exists(item.toMap().value("url").toUrl().toLocalFile()));
        QVERIFY(!data.toolAvailable("unknown-tool"));
    }
    void setupKeyboardSurvivesSavingOtherPreferences() {
        const auto previous = qgetenv("XKB_DEFAULT_LAYOUT");
        const auto restore = qScopeGuard([previous] { if (previous.isNull()) qunsetenv("XKB_DEFAULT_LAYOUT"); else qputenv("XKB_DEFAULT_LAYOUT",previous); });
        qputenv("XKB_DEFAULT_LAYOUT","tr");
        { ShellController controller(true,true); QCOMPARE(controller.keyboardLayout(),"tr"); controller.setNotificationsEnabled(false); }
        qputenv("XKB_DEFAULT_LAYOUT","us");
        ShellController nextSession(true,true); QCOMPARE(nextSession.keyboardLayout(),"tr");
    }
    void loadsAndNavigatesAllPages() {
        ShellController controller(true,true); SettingsData data(true); ProductInfo product; SystemMonitor monitor(true); UpdateController updates; DisplayController displays(true);
        QQmlApplicationEngine engine; QStringList warnings;
        connect(&engine,&QQmlApplicationEngine::warnings,this,[&](const QList<QQmlError> &errors){ for(const auto &e:errors) warnings.append(e.toString()); });
        engine.addImageProvider("theme",new ThemeIconProvider);
        auto *context=engine.rootContext(); context->setContextProperty("Controller",&controller); context->setContextProperty("SettingsData",&data); context->setContextProperty("Product",&product); context->setContextProperty("SystemMonitor",&monitor); context->setContextProperty("Updates",&updates); context->setContextProperty("Displays",&displays);
        engine.loadData("import QtQuick\nimport QtQuick.Controls\nimport \".\"\nApplicationWindow { width:1160; height:650; visible:true; SettingsContent { objectName:'settings'; anchors.fill:parent } }",QUrl::fromLocalFile(QStringLiteral(FIDAN_SOURCE_DIR "/src/common/qml/test-settings.qml")));
        QVERIFY2(!engine.rootObjects().isEmpty(),qPrintable(warnings.join('\n')));
        auto *window=qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window); window->requestActivate(); QTest::qWait(100);
        auto *settings=window->findChild<QQuickItem *>("settings"); QVERIFY(settings);
        const QStringList pages{"System","Personalization","Storage","Network","About","Bluetooth","Sound","Power","Keyboard & Mouse","Applications","Privacy","Display",
            "System/date","System/region","System/users","System/backup","System/advanced","System/storageTools","System/licenses",
            "Network/Wi-Fi","Network/Ethernet","Network/VPN","Network/Advanced","Applications/Installed","Applications/Defaults","Applications/Detail/missing.desktop",
            "Privacy/Encryption","Privacy/Permissions","Privacy/Data","Privacy/Credentials"};
        for(const auto &page:pages) {
            settings->setProperty("selectedCategory",page); QTest::qWait(80);
            auto *loader=window->findChild<QQuickItem *>("settingsPageLoader"); QVERIFY(loader); QCOMPARE(loader->property("status").toInt(),1);
            QVERIFY2(warnings.isEmpty(),qPrintable(page+": "+warnings.join('\n')));
            if (page == "Keyboard & Mouse") {
                auto *combo=visual(window->contentItem(),"keyboard-layout"); QVERIFY(combo);
                for(int selection : {1,0,2,0}) {
                    QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,combo->mapToScene(QPointF(combo->width()/2,combo->height()/2)).toPoint());
                    QTest::qWait(80);
                    auto *option=visual(window->contentItem(),QStringLiteral("keyboard-layout-option-%1").arg(selection)); QVERIFY(option);
                    QCOMPARE(option->property("text").toString(),QStringList({"English (US)","Türkçe","Deutsch","English (UK)"}).at(selection));
                    QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,option->mapToScene(QPointF(option->width()/2,option->height()/2)).toPoint());
                    QCOMPARE(controller.keyboardLayout(),QStringList({"us","tr","de","gb"}).at(selection));
                    QVERIFY(window->isVisible());
                }
            }
        }
        settings->setProperty("selectedCategory","Network"); QTest::qWait(80);
        auto *ethernet=visual(window->contentItem(),"networkEthernet"); QVERIFY(ethernet);
        QVERIFY(QMetaObject::invokeMethod(ethernet,"triggered"));
        QCOMPARE(settings->property("selectedCategory").toString(),QString("Network/Ethernet"));
        auto *back=visual(window->contentItem(),"settingsBack"); QVERIFY(back); QVERIFY(back->isVisible());
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,back->mapToScene(QPointF(back->width()/2,back->height()/2)).toPoint());
        QCOMPARE(settings->property("selectedCategory").toString(),QString("Network"));
        settings->setProperty("selectedCategory","Personalization"); QTest::qWait(50);
        auto *light=visual(window->contentItem(),"theme-light"); QVERIFY(light);
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,light->mapToScene(QPointF(light->width()/2,light->height()/2)).toPoint());
        QCOMPARE(controller.themeMode(),"light"); QVERIFY(!controller.darkTheme());
        for(const QString &mode:{QStringLiteral("dark")}) {
            auto *option=visual(window->contentItem(),"theme-"+mode);QVERIFY(option);
            QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,option->mapToScene(QPointF(option->width()/2,option->height()/2)).toPoint());
            QCOMPARE(controller.themeMode(),mode);QTest::qWait(80);
            const QString output=qEnvironmentVariable("FIDAN_THEME_CAPTURE_DIR");
            if(!output.isEmpty()){QVERIFY(QDir().mkpath(output));QVERIFY(window->grabWindow().save(output+"/settings-"+mode+".png"));}
        }
        controller.setThemeMode("light");
        for(const auto &page:pages) {
            settings->setProperty("selectedCategory",page); QTest::qWait(80);
            QVERIFY2(warnings.isEmpty(),qPrintable(page+": "+warnings.join('\n')));
        }
        settings->setProperty("selectedCategory","Personalization"); QTest::qWait(80);
        auto *scroll=window->findChild<QQuickItem *>("settingsScroll"); QVERIFY(scroll); auto *flick=scroll->property("contentItem").value<QQuickItem *>(); QVERIFY(flick);
        QWheelEvent wheel(QPointF(1000,450),QPointF(1000,450),QPoint(),QPoint(0,-120),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false); QCoreApplication::sendEvent(window,&wheel);
        QTRY_VERIFY(flick->property("contentY").toReal()>0);
        window->setWidth(780); window->setHeight(500); QTest::qWait(100); QVERIFY(scroll->property("contentHeight").toReal()>scroll->height());
        QVERIFY2(warnings.isEmpty(),qPrintable(warnings.join('\n'))); window->close();
    }
    void readsEscapedNetworksAndRetriesFailedConnection() {
        QTemporaryDir tools;
        const QByteArray program=R"PY(#!/usr/bin/python3
import pathlib,sys
p=pathlib.Path(__file__).parent
a=sys.argv[1:]
if 'status' in a: print('wlan0:wifi:connected:Home\\:5G')
elif 'permissions' in a:
    level='yes' if (p/'allow-scan').exists() else 'auth'
    print('org.freedesktop.NetworkManager.wifi.scan:'+level)
elif 'list' in a:
    (p/'scan-mode').write_text(a[-1])
    print('*:Home\\:5G:86:5180 MHz:WPA2:866 Mbit/s\n:Guest:40:2412 MHz:--:54 Mbit/s')
elif 'show' in a: print('GENERAL.DEVICE:wlan0\nGENERAL.TYPE:wifi\nGENERAL.CONNECTION:Home\\:5G\nIP4.ADDRESS[1]:192.168.1.42/24\nIP4.GATEWAY:192.168.1.1\nIP4.DNS[1]:1.1.1.1')
elif 'connect' in a:
    (p/'connect-args').write_text('\n'.join(a))
    (p/'connect-input').write_text(sys.stdin.read())
    if (p/'reject').exists(): print('Wrong password',file=sys.stderr);sys.exit(10)
)PY";
        write(tools.filePath("nmcli"),program); QVERIFY(QFile::setPermissions(tools.filePath("nmcli"),QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner));
        qputenv("PATH",tools.path().toUtf8()+":"+originalPath);
        SettingsData data; data.refreshNetwork(true); QTRY_VERIFY(!data.networkBusy());
        QVERIFY2(data.networkError().isEmpty(),qPrintable(data.networkError())); QVERIFY(data.wifiAvailable()); QCOMPARE(data.networks().size(),2);
        QFile scanMode(tools.filePath("scan-mode"));
        QVERIFY(scanMode.open(QIODevice::ReadOnly)); QCOMPARE(scanMode.readAll(), QByteArray("no")); scanMode.close();
        write(tools.filePath("allow-scan"), "1");
        data.refreshNetwork(true); QTRY_VERIFY(!data.networkBusy());
        QVERIFY(scanMode.open(QIODevice::ReadOnly)); QCOMPARE(scanMode.readAll(), QByteArray("yes")); scanMode.close();
        QCOMPARE(data.networks().first().toMap().value("ssid").toString(),"Home:5G"); QCOMPARE(data.connection().value("address").toString(),"192.168.1.42/24");
        write(tools.filePath("reject"),"1"); data.connectNetwork("Home:5G","bad password"); QTRY_VERIFY(!data.networkBusy()); QVERIFY(data.networkError().contains("Wrong password"));
        QFile::remove(tools.filePath("reject")); data.connectNetwork("Home:5G","correct password"); QTRY_VERIFY(!data.networkBusy()); QVERIFY(data.networkError().isEmpty()); QCOMPARE(data.networks().size(),2);
        QFile arguments(tools.filePath("connect-args")); QVERIFY(arguments.open(QIODevice::ReadOnly));
        const auto invocation=arguments.readAll(); QVERIFY(invocation.contains("--ask")); QVERIFY(!invocation.contains("password"));
        QFile input(tools.filePath("connect-input")); QVERIFY(input.open(QIODevice::ReadOnly)); QCOMPARE(input.readAll(),QByteArray("correct password\n"));
        data.connectNetwork("Home:5G","injected\nsecond-line"); QVERIFY(!data.networkBusy()); QVERIFY(!data.networkError().isEmpty());
        QCOMPARE(SettingsData::splitFields("a\\:b:c\\\\d"),QStringList({"a:b","c\\d"}));
    }
    void closingSettingsStopsPendingUpdateCheckSafely() {
        QTemporaryDir tools;
        write(tools.filePath("fidan-update"),"#!/usr/bin/python3\nimport pathlib,time\npathlib.Path(__file__).with_name('started').touch()\ntime.sleep(30)\n");
        QVERIFY(QFile::setPermissions(tools.filePath("fidan-update"),QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner));
        qputenv("PATH",tools.path().toUtf8()+":"+originalPath);
        auto updates=std::make_unique<UpdateController>();updates->check();
        QTRY_VERIFY(QFileInfo::exists(tools.filePath("started")));QVERIFY(updates->busy());
        QElapsedTimer timer;timer.start();updates.reset();QVERIFY(timer.elapsed()<2500);
    }
    void desktopServicesUseRealRecordsAndBoundedCommands() {
        QTemporaryDir tools; QVERIFY(tools.isValid());
        const auto oldData=qgetenv("XDG_DATA_HOME"),oldDirs=qgetenv("XDG_DATA_DIRS");
        const auto restore=qScopeGuard([&]{qputenv("XDG_DATA_HOME",oldData);qputenv("XDG_DATA_DIRS",oldDirs);qputenv("PATH",originalPath);});
        QVERIFY(QDir().mkpath(tools.filePath("applications")));
        write(tools.filePath("applications/fixture.desktop"),"[Desktop Entry]\nType=Application\nName=Fixture App\nExec=fixture\nIcon=application-x-executable\n");
        write(tools.filePath("applications/hidden.desktop"),"[Desktop Entry]\nType=Application\nName=Hidden\nExec=hidden\nNoDisplay=true\n");
        const QByteArray fake=R"PY(#!/usr/bin/python3
import json,pathlib,sys
p=pathlib.Path(__file__).parent
tool=pathlib.Path(sys.argv[0]).name
a=sys.argv[1:]
def output(value): print(json.dumps(value))
def action():
    (p/'action').write_text(json.dumps([tool,*a]))
    if (p/'reject').exists(): print('Fixture refused change',file=sys.stderr);sys.exit(1)
if tool=='pactl':
    if a==['get-default-sink']: print('speaker')
    elif a==['get-default-source']: print('mic')
    elif a[:2]==['--format=json','list']:
        v={'front-left':{'value':32768},'front-right':{'value':65536}}
        if a[2]=='sinks': output([dict(index=7,name='speaker',description='Speakers',volume=v,mute=False,state='RUNNING',ports={'headphones':{'description':'Headphones','availability':'available'},'unplugged':{'availability':'not available'}},active_port='headphones')])
        elif a[2]=='sources': output([dict(name='mic',description='Microphone',volume=v,mute=True,ports=[]),dict(name='speaker.monitor',volume=v)])
        else: output([dict(index=42,sink=7,mute=True,properties={'application.name':'Music'},volume=v)])
    else: action()
elif tool=='bluetoothctl':
    if a==['list']: print('Controller AA:BB:CC:DD:EE:FF Fixture Adapter [default]')
    elif a[:1]==['devices']:
        if a!=['devices','Connected']: print('Device 11:22:33:AA:BB:CC Fixture Headphones')
        if a==['devices']: print('Device 44:55:66:AA:BB:CC Fixture Keyboard')
    else: action()
elif tool=='nmcli':
    if 'CONNECTIVITY' in a: print('full')
    elif 'RUNNING' in a: print('running')
    elif a[-2:]==['connection','show']: print(r'Office\:VPN:1234:vpn:tun0'+'\nEthernet:5678:802-3-ethernet:eth0')
    else: action()
elif tool=='powerprofilesctl':
    if a==['list']: print('  power-saver:\n* balanced:')
    elif a==['get']: print('balanced')
    else: action()
elif tool=='dpkg-query':
    if a[0]=='-W': print('fixture\t2.0\t128\tinstalled\nlibrary\t1.0\t16\tinstalled')
    else: print('fixture: '+str(p/'applications/fixture.desktop'))
elif tool=='flatpak':
    if a[0]=='list': print('org.test.App\tSandbox App\t3.0\tuser\t10 MB')
    elif a[0]=='info': print('[Context]\nshared=network;\nsockets=pulseaudio;\ndevices=all;\nfilesystems=home;!host;')
    else: action()
elif tool=='lsblk': output({'blockdevices':[{'name':'disk','type':'disk','children':[{'name':'secure','type':'crypt','mountpoints':['/'],'fstype':'ext4'}]}]})
elif tool=='fidan-input': action()
)PY";
        for(const auto &name:{"pactl","bluetoothctl","nmcli","powerprofilesctl","dpkg-query","flatpak","lsblk","fidan-input"}) {
            write(tools.filePath(name),fake); QVERIFY(QFile::setPermissions(tools.filePath(name),QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner));
        }
        qputenv("PATH",tools.path().toUtf8()+":"+originalPath); qputenv("XDG_DATA_HOME",tools.path().toUtf8());qputenv("XDG_DATA_DIRS",tools.path().toUtf8());
        SettingsData data; auto &hub=*qobject_cast<DesktopSettings *>(data.desktop()); hub.refresh(); QTRY_VERIFY_WITH_TIMEOUT(!hub.refreshing(),15000);
        const auto state=hub.state();
        QCOMPARE(state.value("connectivity").toString(),QString("full"));
        QCOMPARE(state.value("outputs").toList().size(),1); QCOMPARE(state.value("inputs").toList().size(),1);
        QCOMPARE(state.value("outputs").toList()[0].toMap().value("volume").toInt(),75);
        QVERIFY(state.value("outputs").toList()[0].toMap().value("default").toBool());
        QVERIFY(state.value("inputs").toList()[0].toMap().value("muted").toBool());
        QVERIFY(state.value("streams").toList().first().toMap().value("muted").toBool());
        QVERIFY(state.value("bluetoothAdapter").toBool());
        QCOMPARE(state.value("bluetoothDevices").toList().size(), 2);
        QVERIFY(state.value("bluetoothDevices").toList().first().toMap().value("paired").toBool());
        QCOMPARE(state.value("vpns").toList().size(),1); QCOMPARE(state.value("vpns").toList()[0].toMap().value("name").toString(),QString("Office:VPN"));
        QCOMPARE(state.value("encryption").toString(),QString("encrypted"));
        QCOMPARE(state.value("applications").toList().size(),2);
        auto app=state.value("applications").toList()[0].toMap(); QCOMPARE(app.value("package").toString(),QString("fixture")); QCOMPARE(app.value("size").toLongLong(),131072);
        QCOMPARE(hub.permissions("org.test.App").value("network").toBool(),true);
        QCOMPARE(hub.permissions("org.test.App").value("filesystemSummary").toString(),QString("home"));
        {
            ShellController controller(true,true); ProductInfo product; SystemMonitor monitor(true); UpdateController updates; DisplayController displays(true);
            QQmlApplicationEngine engine; QStringList warnings;
            connect(&engine,&QQmlApplicationEngine::warnings,this,[&](const QList<QQmlError> &errors){for(const auto &e:errors)warnings.append(e.toString());});
            engine.addImageProvider("theme",new ThemeIconProvider);
            auto *context=engine.rootContext();context->setContextProperty("Controller",&controller);context->setContextProperty("SettingsData",&data);context->setContextProperty("Product",&product);context->setContextProperty("SystemMonitor",&monitor);context->setContextProperty("Updates",&updates);context->setContextProperty("Displays",&displays);
            engine.loadData("import QtQuick\nimport QtQuick.Controls\nimport \".\"\nApplicationWindow { width:1060; height:720; visible:true; SettingsContent { objectName:'settings'; anchors.fill:parent } }",QUrl::fromLocalFile(QStringLiteral(FIDAN_SOURCE_DIR "/src/common/qml/test-settings.qml")));
            QVERIFY2(!engine.rootObjects().isEmpty(),qPrintable(warnings.join('\n')));
            auto *window=qobject_cast<QQuickWindow *>(engine.rootObjects().first());auto *settings=window->findChild<QQuickItem *>("settings");QVERIFY(settings);
            for(const auto &page:{"Sound","Bluetooth","Power","Network","Network/VPN","Applications/Installed","Applications/Detail/fixture.desktop","Applications/Defaults","Privacy/Permissions","System/region","Storage","About","Display","Personalization/Taskbar"}) {
                settings->setProperty("selectedCategory",page);QTest::qWait(100);QVERIFY2(warnings.isEmpty(),qPrintable(QString(page)+": "+warnings.join('\n')));
                if(QString(page)=="Privacy/Permissions") {auto *selector=visual(window->contentItem(),"privacyAppSelector");QVERIFY(selector);QCOMPARE(selector->property("count").toInt(),1);}
            }
            if(qEnvironmentVariableIsSet("FIDAN_SETTINGS_TEST_CAPTURE")) {
                settings->setProperty("selectedCategory","Sound");QTest::qWait(100);QVERIFY(window->grabWindow().save(qEnvironmentVariable("FIDAN_SETTINGS_TEST_CAPTURE")));
            }
            window->close();
        }
        QTRY_VERIFY_WITH_TIMEOUT(!hub.refreshing(),15000);
        const auto invocation=[&] {QFile file(tools.filePath("action"));if(!file.open(QIODevice::ReadOnly))return QJsonArray();return QJsonDocument::fromJson(file.readAll()).array();};
        const auto wait=[&] {QTRY_VERIFY_WITH_TIMEOUT(!hub.busy() && !hub.refreshing(),15000);QVERIFY2(hub.error().isEmpty(),qPrintable(hub.error()));};
        hub.setAudioVolume("sink","speaker",40); wait(); QCOMPARE(invocation(),QJsonArray({"pactl","set-sink-volume","speaker","40%"}));
        const auto previous=invocation(); hub.setAudioVolume("sink","unknown",50); hub.setAudioVolume("sink","speaker",101); hub.setPowerProfile("performance"); hub.activateConnection("unknown",true); hub.setAudioPort("sink","speaker","unplugged"); hub.setFlatpakPermission("org.unknown.App","network",false); hub.setPortalPermission("org.test.App","unknown","yes");
        QCOMPARE(invocation(),previous);
        hub.setAudioDefault("source","mic");wait();QCOMPARE(invocation(),QJsonArray({"pactl","set-default-source","mic"}));
        hub.setAudioMute("source","mic",true);wait();QCOMPARE(invocation(),QJsonArray({"pactl","set-source-mute","mic","1"}));
        hub.setAudioPort("sink","speaker","headphones");wait();QCOMPARE(invocation(),QJsonArray({"pactl","set-sink-port","speaker","headphones"}));
        hub.setApplicationVolume(42,25);wait();QCOMPARE(invocation(),QJsonArray({"pactl","set-sink-input-volume","42","25%"}));
        hub.setApplicationMute(42, false);wait();QCOMPARE(invocation(),QJsonArray({"pactl","set-sink-input-mute","42","0"}));
        hub.moveApplicationAudio(42, "speaker");wait();QCOMPARE(invocation(),QJsonArray({"pactl","move-sink-input","42","speaker"}));
        hub.scanBluetooth();wait();QCOMPARE(invocation(),QJsonArray({"bluetoothctl","--timeout","8","scan","on"}));
        const auto scan = invocation();
        hub.manageBluetoothDevice("11:22:33:AA:BB:CC", "pair");
        QCOMPARE(invocation(), scan);
        hub.manageBluetoothDevice("44:55:66:AA:BB:CC", "pair");wait();
        QCOMPARE(invocation(),QJsonArray({"bluetoothctl","--timeout","15","pair","44:55:66:AA:BB:CC"}));
        hub.activateConnection("1234",true);wait();QCOMPARE(invocation(),QJsonArray({"nmcli","--wait","15","connection","up","uuid","1234"}));
        hub.setPowerProfile("power-saver");wait();QCOMPARE(invocation(),QJsonArray({"powerprofilesctl","set","power-saver"}));
        hub.setFlatpakPermission("org.test.App","network",false);wait();QCOMPARE(invocation(),QJsonArray({"flatpak","override","--user","--unshare=network","org.test.App"}));
        hub.setFlatpakPermission("org.test.App","files",false);wait();QCOMPARE(invocation(),QJsonArray({"flatpak","override","--user","--nofilesystem=host:reset","org.test.App"}));
        hub.setCameraPermission("org.test.App","no");wait();QCOMPARE(invocation(),QJsonArray({"flatpak","permission-set","devices","camera","org.test.App","no"}));
        hub.setPortalPermission("org.test.App","location","no");wait();QCOMPARE(invocation(),QJsonArray({"flatpak","permission-set","location","location","org.test.App","NONE","0"}));
        hub.setInput("repeatRate",37);wait();QCOMPARE(hub.input().value("repeatRate").toInt(),37);QCOMPARE(invocation(),QJsonArray({"fidan-input","apply"}));
        hub.setInput("repeatRate",0); QCOMPARE(hub.input().value("repeatRate").toInt(),37);
        write(tools.filePath("reject"),"1");hub.setAudioMute("source","mic",false);QTRY_VERIFY_WITH_TIMEOUT(!hub.busy()&&!hub.refreshing(),15000);QVERIFY(hub.error().contains("Fixture refused"));
    }
};
QTEST_MAIN(SettingsTest)
#include "tst_settings.moc"
