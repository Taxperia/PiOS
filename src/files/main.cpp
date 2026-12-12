// SPDX-License-Identifier: GPL-3.0-or-later
#include "FilesModel.h"
#include "ThemeIconProvider.h"
#include "../common/AppStyle.h"
#include "../common/IconLookup.h"
#include "../common/UiCapture.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char **argv)
{
    qputenv("QT_WAYLAND_SHELL_INTEGRATION", "xdg-shell");
    QGuiApplication app(argc, argv);
    setPiOSApplicationIdentity(app, QStringLiteral("org.fidan.Files"));
    app.setApplicationName("fidan-files");
    app.setApplicationDisplayName("Fidan Files");
    QQuickStyle::setStyle("Basic");
    const QString target = app.arguments().value(1);
    const bool showTrash = target == QStringLiteral("--trash");
    FilesModel files(showTrash ? QString() : target);
    if (showTrash) files.openPlace(QStringLiteral("trash"));
    AppStyle style;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("UiStyle", &style);
    engine.addImageProvider("theme", new ThemeIconProvider);
    engine.rootContext()->setContextProperty("filesBackend", &files);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("Fidan.Files", "Files");
    scheduleUiCapture(app);
    return app.exec();
}

