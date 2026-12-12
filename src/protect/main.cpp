// SPDX-License-Identifier: GPL-3.0-or-later
#include "ProtectModel.h"
#include "../common/AppStyle.h"
#include "../common/IconLookup.h"
#include "../common/ThemeIconProvider.h"
#include "../common/UiCapture.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    qputenv("QT_WAYLAND_SHELL_INTEGRATION", "xdg-shell");
    QGuiApplication app(argc, argv);
    setPiOSApplicationIdentity(app, QStringLiteral("org.fidan.Protect"));
    QGuiApplication::setApplicationName(QStringLiteral("fidan-protect"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("PiProtect"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    ProtectModel protect;
    AppStyle style;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("UiStyle"), &style);
    engine.rootContext()->setContextProperty(QStringLiteral("ProtectBackend"), &protect);
    QString page = QStringLiteral("overview");
    for (const QString &candidate : {QStringLiteral("memory"), QStringLiteral("storage"), QStringLiteral("large"), QStringLiteral("protection")})
        if (app.arguments().contains(QStringLiteral("--") + candidate)) page = candidate;
    engine.rootContext()->setContextProperty(QStringLiteral("InitialPage"), page);
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("Fidan.Protect"), QStringLiteral("Protect"));
    scheduleUiCapture(app);
    return app.exec();
}
