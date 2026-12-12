// SPDX-License-Identifier: GPL-3.0-or-later
#include "ProtectModel.h"
#include <QtTest>
#include <QDir>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTemporaryDir>
#include "AppStyle.h"
#include "ThemeIconProvider.h"

class ProtectTest final : public QObject {
    Q_OBJECT
    static void write(const QString &path, qint64 size) {
        QFile file(path); QVERIFY(file.open(QIODevice::WriteOnly)); QVERIFY(file.resize(size)); file.close();
    }
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void clearingNeverFollowsSymbolicLinks() {
        QTemporaryDir cache, outside; QVERIFY(cache.isValid() && outside.isValid());
        write(outside.filePath("precious.txt"), 10);
        QVERIFY(QDir().mkpath(cache.filePath("app/sub")));
        write(cache.filePath("app/sub/blob"), 4096);
        QVERIFY(QDir().mkpath(cache.filePath("keep")));
        write(cache.filePath("keep/file"), 2048);
        QVERIFY(QFile::link(outside.path(), cache.filePath("link-to-outside")));
        QVERIFY(QFile::link(outside.filePath("precious.txt"), cache.filePath("file-link")));
        QCOMPARE(ProtectModel::directorySize(cache.path()), 4096 + 2048);
        QCOMPARE(ProtectModel::directorySize(cache.path(), {cache.filePath("keep")}), 4096);
        QVERIFY(ProtectModel::clearDirectoryContents(cache.path(), {cache.filePath("keep")}));
        QVERIFY(QFile::exists(outside.filePath("precious.txt")));
        QVERIFY(QFile::exists(cache.filePath("keep/file")));
        QVERIFY(!QFileInfo::exists(cache.filePath("app")));
        QVERIFY(!QFileInfo(cache.filePath("link-to-outside")).isSymLink());
    }
    void trashingIsLimitedToHome() {
        QVERIFY(!ProtectModel::insideHome(QStringLiteral("/etc/passwd")));
        QVERIFY(!ProtectModel::insideHome(QDir::homePath()));
        ProtectModel model;
        QVERIFY(!model.trashFile(QStringLiteral("/etc/hostname")));
        QVERIFY(!model.endProcess(1));
        QVERIFY(!model.endProcess(int(QCoreApplication::applicationPid())));
    }
    void reportsMemoryAndProtectionChecks() {
        ProtectModel model;
        QVERIFY(model.memoryTotal() > 0);
        QVERIFY(model.memoryAvailable() <= model.memoryTotal());
        model.checkProtection();
        QTRY_VERIFY_WITH_TIMEOUT(!model.checkingProtection(), 20000);
        QStringList keys;
        for (const auto &value : model.protectionChecks()) keys << value.toMap().value("key").toString();
        QVERIFY(keys.contains("kernel")); QVERIFY(keys.contains("downloads")); QVERIFY(keys.contains("antivirus"));
        QVERIFY(model.protectionScore() >= 0 && model.protectionScore() <= 100);
    }
    void scansSelectedFolderRecursivelyAndKeepsExternalFilesReadOnly() {
        QTemporaryDir folder; QVERIFY(folder.isValid());
        QVERIFY(QDir().mkpath(folder.filePath("nested")));
        write(folder.filePath("nested/large.mkv"), 2 * 1024 * 1024);
        write(folder.filePath("little.txt"), 64);
        ProtectModel model;
        model.scanLargeFiles(1, QUrl::fromLocalFile(folder.path()));
        QTRY_VERIFY(!model.scanningLargeFiles());
        QTRY_COMPARE(model.largeFiles().size(), 1);
        const auto file = model.largeFiles().first().toMap();
        QCOMPARE(file.value("name").toString(), "large.mkv");
        QVERIFY(!file.value("canTrash").toBool());
    }
    void interfaceLoads() {
        QQuickStyle::setStyle("Basic");
        ProtectModel model; AppStyle style; QQmlApplicationEngine engine;
        // Any QML warning means a binding or handler is broken, as when the
        // backend name was shadowed by the Protect type itself.
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) { for (const auto &e : errors) warnings << e.toString(); });
        engine.rootContext()->setContextProperty("UiStyle", &style);
        engine.rootContext()->setContextProperty("ProtectBackend", &model);
        engine.rootContext()->setContextProperty("InitialPage", QStringLiteral("overview"));
        engine.addImageProvider("theme", new ThemeIconProvider);
        // Loading the file puts its own directory, and so the Protect type, in
        // scope, as the module does in fidan-protect.
        engine.load(QUrl::fromLocalFile(QStringLiteral(FIDAN_SOURCE_DIR "/src/protect/qml/Protect.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        for (const char *page : {"memory", "storage", "large", "protection", "antivirus"}) {
            QVERIFY(engine.rootObjects().first()->setProperty("page", QString::fromLatin1(page)));
            QTest::qWait(50);
        }
        QTRY_VERIFY_WITH_TIMEOUT(!model.checkingProtection(), 20000);
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
    }
};

QTEST_MAIN(ProtectTest)
#include "tst_protect.moc"
