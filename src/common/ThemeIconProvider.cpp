// SPDX-License-Identifier: GPL-3.0-or-later
#include "ThemeIconProvider.h"
#include "IconLookup.h"

#include <QIcon>
#include <QMutex>
#include <QMutexLocker>
#include <QPainter>
#include <QUrl>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

ThemeIconProvider::ThemeIconProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap)
{
    auto paths = QIcon::themeSearchPaths();
    for (const auto &directory : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)) {
        const QString path = directory + QStringLiteral("/icons");
        if (!paths.contains(path)) paths.append(path);
    }
    if (!paths.contains(QStringLiteral("/usr/share/icons"))) paths.append(QStringLiteral("/usr/share/icons"));
    QIcon::setThemeSearchPaths(paths);
    QIcon::setThemeName(QStringLiteral("Papirus-Dark"));
    QIcon::setFallbackThemeName(QStringLiteral("hicolor"));
}

QPixmap ThemeIconProvider::requestPixmap(const QString &id, QSize *size, const QSize &requestedSize)
{
    // Asynchronous Images call this from the pixmap reader thread while the GUI
    // thread may be in here too. Qt's icon theme loader is not thread-safe, so
    // concurrent QIcon::fromTheme calls crashed. Serialize every lookup.
    static QMutex lookupMutex;
    const QMutexLocker lock(&lookupMutex);
    const QString iconName = QUrl::fromPercentEncoding(id.section(QLatin1Char('?'), 0, 0).toUtf8());
    const bool dark = id.contains(QStringLiteral("theme=dark")) || (!id.contains(QStringLiteral("theme=light"))
        && QSettings(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
            + QStringLiteral("/fidan/shell.conf"), QSettings::IniFormat).value(QStringLiteral("appearance/darkTheme"), true).toBool());
    // Changing the theme name drops Qt's icon theme cache. Doing it on every
    // request crashed in QIcon::fromTheme while icons were being looked up.
    const QString theme = dark ? QStringLiteral("Papirus-Dark") : QStringLiteral("Papirus");
    if (QIcon::themeName() != theme) QIcon::setThemeName(theme);
    QIcon icon = lookupDesktopIcon(id.section(QLatin1Char('?'), 0, 0));
    if (icon.isNull()) icon = lookupDesktopIcon(iconName);
    if (icon.isNull()) icon = lookupDesktopIcon(QStringLiteral("application-x-executable"));
    const QSize target = requestedSize.isValid() ? requestedSize : QSize(64, 64);
    QPixmap pixmap = icon.pixmap(target);
    if (pixmap.isNull()) {
        pixmap = QPixmap(target);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(QStringLiteral("#4A4A4A")));
        painter.drawRoundedRect(pixmap.rect().adjusted(1, 1, -1, -1), target.width() / 5.0,
                                target.height() / 5.0);
        painter.setBrush(QColor(QStringLiteral("#F2F2F2")));
        const int unit = qMax(2, qMin(target.width(), target.height()) / 6);
        const int gap = qMax(2, unit / 2);
        const int left = (target.width() - unit * 2 - gap) / 2;
        const int top = (target.height() - unit * 2 - gap) / 2;
        for (int y = 0; y < 2; ++y) {
            for (int x = 0; x < 2; ++x) {
                painter.drawRoundedRect(QRect(left + x * (unit + gap), top + y * (unit + gap), unit, unit),
                                        unit / 4.0, unit / 4.0);
            }
        }
    }
    // Symbolic icons are monochrome: tint them with the theme text colour, or
    // with an explicit "color=RRGGBB" / "color=AARRGGBB" query value (QML's
    // colour string without '#').
    QColor tint(dark ? "#F2F2F2" : "#1F1F1F");
    for (const QString &part : id.section(QLatin1Char('?'), 1).split(QLatin1Char('&'), Qt::SkipEmptyParts)) {
        if (!part.startsWith(QStringLiteral("color="))) continue;
        const QString hex = QUrl::fromPercentEncoding(part.mid(6).toUtf8()).remove(QLatin1Char('#'));
        const QColor requested(QLatin1Char('#') + hex);
        if ((hex.size() == 6 || hex.size() == 8) && requested.isValid()) tint = requested;
    }
    if (iconName.endsWith(QStringLiteral("-symbolic")) && !pixmap.isNull()) {
        QPainter painter(&pixmap);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(pixmap.rect(), tint);
    }
    if (size) *size = pixmap.size();
    return pixmap;
}
