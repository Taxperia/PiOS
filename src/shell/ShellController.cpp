// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShellController.h"
#include "../common/Appearance.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QLocale>
#include <QProcess>
#include "../common/DesktopLaunch.h"
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QSysInfo>
#include <QMap>
#include <QUrl>
#include <QMimeDatabase>
#include <QSet>
#include <QColor>
#include <QTime>

#include <algorithm>

namespace {
bool supportedDefault(const QString &mime) {
    return QStringList{QStringLiteral("x-scheme-handler/http"), QStringLiteral("text/plain"),
        QStringLiteral("image/png"), QStringLiteral("video/mp4"), QStringLiteral("audio/mpeg")}.contains(mime);
}
QString settingsPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
        + QStringLiteral("/fidan/shell.conf");
}

QString defaultKeyboardLayout()
{
    const QStringList supported{"us", "tr", "de", "gb"};
    const QString environment = qEnvironmentVariable("XKB_DEFAULT_LAYOUT");
    if (supported.contains(environment)) return environment;
    QFile keyboard("/etc/default/keyboard");
    if (keyboard.open(QIODevice::ReadOnly)) {
        const auto match = QRegularExpression(QStringLiteral("(?:^|\\n)XKBLAYOUT=\"?([a-z]+)\"?(?:\\n|$)")).match(QString::fromUtf8(keyboard.readAll()));
        if (match.hasMatch() && supported.contains(match.captured(1))) return match.captured(1);
    }
    return QStringLiteral("us");
}

}

QVariantList ShellController::applicationChoices(const QString &mime) const
{
    if (!supportedDefault(mime)) return {};
    QVariantList result;
    QSet<QString> seen;
    QStringList roots = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    roots.prepend(QDir::homePath() + QStringLiteral("/.local/share/flatpak/exports/share/applications"));
    roots.append(QStringLiteral("/var/lib/flatpak/exports/share/applications"));
    for (const auto &root : roots) for (const auto &file : QDir(root).entryInfoList({QStringLiteral("*.desktop")}, QDir::Files, QDir::Name)) {
        const QString id = file.fileName();
        if (seen.contains(id)) continue;
        seen.insert(id);
        // Desktop entries use semicolon lists; QSettings treats unquoted
        // semicolons as INI comments and would lose all but the first MIME.
        QFile entry(file.absoluteFilePath());
        if (!entry.open(QIODevice::ReadOnly)) continue;
        QHash<QString, QString> desktop;
        bool group = false;
        for (const auto &bytes : entry.readAll().split('\n')) {
            const QString line = QString::fromUtf8(bytes).trimmed();
            if (line.startsWith(QLatin1Char('['))) { group = line == QStringLiteral("[Desktop Entry]"); continue; }
            const int separator = line.indexOf(QLatin1Char('='));
            if (group && separator > 0) desktop.insert(line.left(separator), line.mid(separator + 1));
        }
        if (desktop.value(QStringLiteral("Hidden")) == QStringLiteral("true") || desktop.value(QStringLiteral("NoDisplay")) == QStringLiteral("true")) continue;
        const QStringList types = desktop.value(QStringLiteral("MimeType")).split(QLatin1Char(';'));
        bool matches = types.contains(mime);
        for (const auto &type : types) if (!type.isEmpty() && QMimeDatabase().mimeTypeForName(mime).inherits(type)) matches = true;
        if (!matches) continue;
        const QString name = desktop.value(QStringLiteral("Name"));
        if (!name.isEmpty()) result.append(QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("name"), name}});
    }
    return result;
}

QString ShellController::defaultApplication(const QString &mime) const
{
    if (!supportedDefault(mime)) return {};
    QProcess query;
    query.start(QStringLiteral("xdg-mime"), {QStringLiteral("query"), QStringLiteral("default"), mime});
    if (!query.waitForFinished(1000)) { query.kill(); query.waitForFinished(1000); return {}; }
    if (query.exitCode() != 0) return {};
    return QString::fromUtf8(query.readAllStandardOutput()).trimmed();
}

bool ShellController::setDefaultApplication(const QString &mime, const QString &desktopId)
{
    bool valid = false;
    for (const auto &choice : applicationChoices(mime)) if (choice.toMap().value(QStringLiteral("id")).toString() == desktopId) valid = true;
    if (!valid) { emit actionFailed(tr("Choose an installed application that supports this file type.")); return false; }
    QStringList types{mime};
    if (mime == QStringLiteral("x-scheme-handler/http")) types.append(QStringLiteral("x-scheme-handler/https"));
    QProcess update;
    for (const auto &type : types) {
        update.start(QStringLiteral("xdg-mime"), {QStringLiteral("default"), desktopId, type});
        if (!update.waitForFinished(1500) || update.exitCode() != 0) {
            if (update.state() != QProcess::NotRunning) { update.kill(); update.waitForFinished(1000); }
            emit actionFailed(tr("The default application could not be changed.")); return false;
        }
    }
    return true;
}

ShellController::ShellController(bool previewMode, bool mockMode, QObject *parent)
    : QObject(parent)
    , m_previewMode(previewMode)
    , m_mockMode(mockMode)
    , m_pinnedApps({QStringLiteral("pcmanfm-qt.desktop"), QStringLiteral("qterminal.desktop"),
                    QStringLiteral("chromium.desktop"), QStringLiteral("featherpad.desktop")})
    , m_clockTimer(new QTimer(this))
    , m_volumeOsdTimer(new QTimer(this))
    , m_connectivityTimer(new QTimer(this))
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    m_powerProfilesAvailable = !QStandardPaths::findExecutable(QStringLiteral("powerprofilesctl")).isEmpty();
    m_lockAvailable = m_previewMode
        || !QStandardPaths::findExecutable(QStringLiteral("fidan-lock")).isEmpty()
        || !QStandardPaths::findExecutable(QStringLiteral("gtklock")).isEmpty();
    m_wifiAvailable = m_mockMode;
    m_wifiEnabled = m_mockMode;
    m_bluetoothAvailable = m_mockMode;
    m_audioAvailable = m_mockMode;
    m_powerActionsAvailable = m_mockMode;
    m_suspendAvailable = m_mockMode;
    if (!m_mockMode) {
        QDBusInterface login(QStringLiteral("org.freedesktop.login1"),
                             QStringLiteral("/org/freedesktop/login1"),
                             QStringLiteral("org.freedesktop.login1.Manager"),
                             QDBusConnection::systemBus());
        if (login.isValid()) {
            const QDBusReply<QString> canReboot = login.call(QStringLiteral("CanReboot"));
            const QDBusReply<QString> canPowerOff = login.call(QStringLiteral("CanPowerOff"));
            const auto allowed = [](const QDBusReply<QString> &reply) {
                return reply.isValid()
                    && (reply.value() == QStringLiteral("yes")
                        || reply.value() == QStringLiteral("challenge"));
            };
            m_powerActionsAvailable = allowed(canReboot) && allowed(canPowerOff);
            m_suspendAvailable = allowed(login.call(QStringLiteral("CanSuspend")));
            const QDBusReply<QString> canHibernate = login.call(QStringLiteral("CanHibernate"));
            m_hibernateAvailable = canHibernate.isValid() && canHibernate.value() == QStringLiteral("yes");
        }
    }
    m_darkTheme = settings.value(QStringLiteral("appearance/darkTheme"), true).toBool();
    m_reducedMotion = settings.value(QStringLiteral("accessibility/reducedMotion"), false).toBool();
    m_interfaceScale = std::clamp(settings.value(QStringLiteral("appearance/interfaceScale"), 1.25).toDouble(),
                                  1.0, 1.5);
    m_volume = settings.value(QStringLiteral("audio/volume"), 62).toInt();
    m_brightness = settings.value(QStringLiteral("display/brightness"), 58).toInt();
    m_brightnessAvailable = m_mockMode;
    m_firstBootVisible = m_previewMode
        && !settings.value(QStringLiteral("preview/firstBootSeen"), false).toBool()
        && !qEnvironmentVariableIsSet("FIDAN_SKIP_FIRSTBOOT");
    if (!m_previewMode && !m_mockMode && !qEnvironmentVariableIsSet("FIDAN_SKIP_FIRSTBOOT"))
        m_firstBootVisible = !settings.value("welcome/completed", false).toBool();
    if (setupSession()) m_firstBootVisible=true;
    m_quickSettingsVisible = m_previewMode && qEnvironmentVariableIsSet("FIDAN_PREVIEW_QUICK_SETTINGS");
    m_settingsVisible = m_previewMode && qEnvironmentVariableIsSet("FIDAN_PREVIEW_SETTINGS");
    m_softwareCenterVisible = m_previewMode && qEnvironmentVariableIsSet("FIDAN_PREVIEW_SOFTWARE");
    const QStringList pins = settings.value(QStringLiteral("dock/pinnedApps")).toStringList();
    if (!pins.isEmpty()) {
        m_pinnedApps = pins;
    }

    reloadPreferences();
    m_volumeOsdTimer->setSingleShot(true);
    m_volumeOsdTimer->setInterval(2000);
    connect(m_volumeOsdTimer, &QTimer::timeout, this, [this] {
        m_volumeOsdVisible = false;
        emit volumeOsdVisibleChanged();
    });
    m_clockTimer->setInterval(1000);
    connect(m_clockTimer, &QTimer::timeout, this, &ShellController::clockChanged);
    m_clockTimer->start();

    m_connectivityTimer->setInterval(5000);
    connect(m_connectivityTimer, &QTimer::timeout, this, &ShellController::refreshConnectivity);
    m_connectivityTimer->start();
    refreshConnectivity();
    refreshAudio();
    refreshBrightness();

    auto *preferencesTimer = new QTimer(this);
    connect(preferencesTimer, &QTimer::timeout, this, &ShellController::reloadPreferences);
    preferencesTimer->start(2500);
    if (m_mockMode) m_runningApps = {QStringLiteral("qterminal"), QStringLiteral("chromium")};
}

void ShellController::setDarkTheme(bool darkTheme)
{
    setThemeMode(darkTheme ? QStringLiteral("dark") : QStringLiteral("light"));
}

void ShellController::setThemeMode(const QString &value) {
    if (!QStringList{"light", "dark", "auto"}.contains(value)) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("appearance/themeMode", value);settings.setValue("appearance/themeSchema",2); settings.sync(); reloadPreferences();
}
QColor ShellController::themeColor(const QString &value,const QString &mode,bool dark) const {
    const QColor accent(m_accentColor);
    if (FidanAppearance::isLegacyAccent(value)) return dark ? accent : accent.darker(130);
    if (FidanAppearance::isLegacyAccentShade(value)) return dark ? accent.darker(220) : accent.lighter(170);
    return FidanAppearance::color(value,mode,dark);
}
void ShellController::setAccentColor(const QString &value) {
    const QColor color(value);
    if (!color.isValid() || color.alpha() != 255 || FidanAppearance::green(color)) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("appearance/accentColor", color.name()); settings.sync(); reloadPreferences();
}
void ShellController::setDockPosition(const QString &value) {
    if (!QStringList{"left", "bottom", "right"}.contains(value)) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("dock/position", value); settings.sync(); reloadPreferences();
}
void ShellController::setDockIconSize(int value) {
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("dock/iconSize", std::clamp(value, 20, 48)); settings.sync(); reloadPreferences();
}
void ShellController::setLockWallpaperUrl(const QString &value) {
    if (!value.isEmpty() && (!QUrl(value).isLocalFile() || !QFileInfo(QUrl(value).toLocalFile()).isFile() || !QFileInfo(QUrl(value).toLocalFile()).isReadable())) {
        emit actionFailed(tr("The lock screen wallpaper cannot be read.")); return;
    }
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("appearance/lockWallpaper", value); settings.sync(); reloadPreferences();
}

void ShellController::setReducedMotion(bool reducedMotion)
{
    if (m_reducedMotion == reducedMotion) {
        return;
    }
    m_reducedMotion = reducedMotion;
    saveSettings();
    emit reducedMotionChanged();
}

void ShellController::setInterfaceScale(double scale)
{
    const double bounded = std::clamp(scale, 1.0, 1.5);
    if (qFuzzyCompare(m_interfaceScale, bounded)) {
        return;
    }
    m_interfaceScale = bounded;
    saveSettings();
    emit interfaceScaleChanged();
}

void ShellController::setQuickSettingsVisible(bool visible)
{
    if (m_quickSettingsVisible == visible) {
        return;
    }
    m_quickSettingsVisible = visible;
    if (visible) {
        closePanelFlyout();
        setLauncherVisible(false);
        if (m_statusCardVisible) {
            m_statusCardVisible = false;
            emit statusCardVisibleChanged();
        }
    }
    emit quickSettingsVisibleChanged();
}

void ShellController::setLauncherVisible(bool visible)
{
    if (m_launcherVisible == visible) {
        return;
    }
    m_launcherVisible = visible;
    if (visible) {
        setQuickSettingsVisible(false);
        closePanelFlyout();
        if (m_statusCardVisible) {
            m_statusCardVisible = false;
            emit statusCardVisibleChanged();
        }
    }
    emit launcherVisibleChanged();
}

void ShellController::setVolume(int volume)
{
    if (!m_audioAvailable) {
        emit actionFailed(tr("Audio output is unavailable."));
        return;
    }
    const int bounded = std::clamp(volume, 0, 100);
    if (m_volumeMuted && bounded > 0) {
        m_volumeMuted = false;
        emit volumeMutedChanged();
        if (!m_mockMode) {
            startDesktopProcess(QStringLiteral("pactl"),
                                    {QStringLiteral("set-sink-mute"),
                                     QStringLiteral("@DEFAULT_SINK@"), QStringLiteral("0")});
        }
    }
    showVolumeOsd();
    if (m_volume == bounded) {
        return;
    }
    m_volume = bounded;
    saveSettings();
    emit volumeChanged();
    if (!m_mockMode) {
        startDesktopProcess(QStringLiteral("pactl"),
                                {QStringLiteral("set-sink-volume"), QStringLiteral("@DEFAULT_SINK@"),
                                 QString::number(m_volume) + QLatin1Char('%')});
    }
}

void ShellController::toggleVolumeMute()
{
    if (!m_audioAvailable) {
        emit actionFailed(tr("Audio output is unavailable."));
        return;
    }
    m_volumeMuted = !m_volumeMuted;
    emit volumeMutedChanged();
    showVolumeOsd();
    if (!m_mockMode) {
        startDesktopProcess(QStringLiteral("pactl"),
                                {QStringLiteral("set-sink-mute"),
                                 QStringLiteral("@DEFAULT_SINK@"),
                                 m_volumeMuted ? QStringLiteral("1") : QStringLiteral("0")});
    }
}

void ShellController::increaseVolume()
{
    setVolume(m_volume + 5);
}

void ShellController::decreaseVolume()
{
    setVolume(m_volume - 5);
}

void ShellController::showVolumeOsd()
{
    showIndicator(QStringLiteral("volume"));
}

void ShellController::showIndicator(const QString &kind)
{
    if (!QStringList{"volume", "brightness", "microphone"}.contains(kind)) return;
    if (m_osdKind != kind) { m_osdKind = kind; emit osdKindChanged(); }
    if (!m_volumeOsdVisible) {
        m_volumeOsdVisible = true;
        emit volumeOsdVisibleChanged();
    }
    m_volumeOsdTimer->start();
}

void ShellController::setBrightness(int brightness)
{
    const int bounded = std::clamp(brightness, 1, 100);
    if (!m_brightnessAvailable) {
        emit actionFailed(tr("Display brightness is unavailable."));
        return;
    }
    showIndicator(QStringLiteral("brightness"));
    if (m_brightness == bounded) return;
    m_brightness = bounded;
    saveSettings();
    emit brightnessChanged();
    if (!m_mockMode) {
        startDesktopProcess(QStringLiteral("brightnessctl"),
                                {QStringLiteral("set"), QString::number(m_brightness) + QLatin1Char('%')});
    }
}

void ShellController::increaseBrightness() { setBrightness(m_brightness + 5); }
void ShellController::decreaseBrightness() { setBrightness(m_brightness - 5); }

QString ShellController::clockText() const
{
    return QLocale().toString(QDateTime::currentDateTime().time(), QStringLiteral("HH:mm"));
}

QString ShellController::dateText() const
{
    if (m_dateFormat == "iso") return QDate::currentDate().toString("yyyy-MM-dd");
    if (m_dateFormat == "day-first") return QDate::currentDate().toString("dd.MM.yyyy");
    return QLocale().toString(QDate::currentDate(), QStringLiteral("ddd d MMM"));
}

void ShellController::setWelcomeStep(int value)
{
    if (value < 0 || value > 5) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("welcome/step", value); settings.sync(); reloadPreferences();
}
void ShellController::setDateFormat(const QString &value)
{
    if (!QStringList{"locale", "iso", "day-first"}.contains(value)) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("region/dateFormat", value); settings.sync(); reloadPreferences();
}
void ShellController::setSessionLanguage(const QString &value)
{
    if (!QStringList{"tr_TR.UTF-8", "en_US.UTF-8"}.contains(value)) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("region/language", value); settings.sync(); reloadPreferences();
}
void ShellController::setPanelPosition(const QString &value)
{
    if (!QStringList{"top", "bottom"}.contains(value)) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("panel/position", value); settings.sync(); reloadPreferences();
}
void ShellController::setPanelStyle(const QString &value)
{
    if (!QStringList{"detailed", "compact"}.contains(value)) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("panel/style", value); settings.sync(); reloadPreferences();
}
void ShellController::setPanelLauncherVisible(bool visible)
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("panel/launcherVisible", visible);
    settings.sync();
    reloadPreferences();
}

void ShellController::setPanelTaskIcons(bool icons)
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("panel/taskIcons", icons);
    settings.sync();
    reloadPreferences();
}

void ShellController::setPanelOption(const QString &key, const QVariant &value)
{
    QVariant option;
    if (key == "height") option = std::clamp(value.toInt(), 38, 66);
    else if (key == "border") option = std::clamp(value.toInt(), 0, 2);
    else if (key == "compactTray" || key == "workspaceMenu") option = value.toBool();
    else return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("panel/" + key, option);
    settings.sync();
    reloadPreferences();
}

void ShellController::togglePanelPin(const QString &desktopId)
{
    if (desktopId.isEmpty() || !desktopId.endsWith(".desktop")) return;
    auto pins = m_panelPins;
    if (pins.contains(desktopId)) pins.removeAll(desktopId);
    else pins.append(desktopId);
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("panel/pinnedApps", pins);
    settings.sync();
    reloadPreferences();
}

void ShellController::openTaskMenu(const QVariantMap &task)
{
    m_panelTask = task;
    emit panelTaskChanged();
    if (m_panelFlyout != "task") togglePanelFlyout("task");
}

void ShellController::inspectTask(const QString &process)
{
    if (m_mockMode) return;
    if (!startDesktopProcess(QStringLiteral("fidan-task-manager"), {"--search", process}))
        emit actionFailed(tr("Task Manager is unavailable."));
}

void ShellController::togglePanelFlyout(const QString &name)
{
    if (!QStringList{"wifi", "bluetooth", "clock", "task", "tray", "workspaces"}.contains(name)) return;
    if (m_panelFlyout == name) {
        closePanelFlyout();
        return;
    }
    setQuickSettingsVisible(false);
    setLauncherVisible(false);
    m_panelFlyout = name;
    emit panelFlyoutChanged();
}

void ShellController::closePanelFlyout()
{
    if (m_panelFlyout.isEmpty()) return;
    m_panelFlyout.clear();
    emit panelFlyoutChanged();
}

bool ShellController::finishWelcome()
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue("welcome/completed", true); settings.sync();
    if (settings.status() != QSettings::NoError) {
        emit actionFailed(tr("The welcome preferences could not be saved.")); return false;
    }
    m_firstBootVisible = false; emit firstBootVisibleChanged();
    return true;
}

void ShellController::toggleQuickSettings()
{
    setQuickSettingsVisible(!m_quickSettingsVisible);
}

void ShellController::toggleLauncher()
{
    setLauncherVisible(!m_launcherVisible);
}

void ShellController::openFileManager()
{
    setLauncherVisible(false);
    if (!startDesktopProcess(QStringLiteral("fidan-files"))
        && !startDesktopProcess(QStringLiteral("pcmanfm-qt"))) {
        emit actionFailed(tr("File Manager is unavailable."));
    }
}

void ShellController::openTrash()
{
    if (!startDesktopProcess(QStringLiteral("fidan-files"), {QStringLiteral("--trash")}))
        emit actionFailed(tr("Could not open the Trash."));
}

void ShellController::openSettings()
{
    if (m_previewMode && m_mockMode) {
        if (!m_settingsVisible) {
            m_settingsVisible = true;
            emit settingsVisibleChanged();
        }
        setLauncherVisible(false);
        setQuickSettingsVisible(false);
        return;
    }
    const QStringList candidates = {QStringLiteral("fidan-settings"),
                                    QStringLiteral("rpd-preferences"),
                                    QStringLiteral("lxqt-config")};
    for (const QString &candidate : candidates) {
        if (startDesktopProcess(candidate)) {
            return;
        }
    }
    emit actionFailed(tr("System settings are unavailable."));
}

void ShellController::closeSettings()
{
    if (m_settingsVisible) {
        m_settingsVisible = false;
        emit settingsVisibleChanged();
    }
}

void ShellController::openSoftwareCenter()
{
    if (m_previewMode && m_mockMode) {
        if (!m_softwareCenterVisible) {
            m_softwareCenterVisible = true;
            emit softwareCenterVisibleChanged();
        }
        setLauncherVisible(false);
        setQuickSettingsVisible(false);
        return;
    }

    const QStringList candidates = {QStringLiteral("fidan-store"),
                                    QStringLiteral("gnome-software"),
                                    QStringLiteral("plasma-discover")};
    for (const QString &candidate : candidates) {
        if (startDesktopProcess(candidate)) {
            return;
        }
    }
    emit actionFailed(tr("Software Center is unavailable."));
}

void ShellController::closeSoftwareCenter()
{
    if (m_softwareCenterVisible) {
        m_softwareCenterVisible = false;
        emit softwareCenterVisibleChanged();
    }
}

void ShellController::updateTerminalAppearance()
{
    // Keep QTerminal's look in step with the desktop theme. Older PiOS
    // profiles also get the current font and layout defaults once.
    // QSettings maps top-level keys to QTerminal's [General] section; a
    // "General/" prefix would write a separate "[%General]" group instead.
    if (!m_mockMode) {
        const QString directory = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
            + QStringLiteral("/qterminal.org");
        QSettings terminal(directory + QStringLiteral("/qterminal.ini"), QSettings::IniFormat);
        const int version = terminal.value(QStringLiteral("Fidan/ConfigVersion")).toInt();
        if (version < 4) {
            terminal.remove(QStringLiteral("General"));
            terminal.setValue(QStringLiteral("fontFamily"), QStringLiteral("DejaVu Sans Mono"));
            terminal.setValue(QStringLiteral("fontSize"), 11);
            terminal.setValue(QStringLiteral("HideTabBarWithOneTab"), true);
            terminal.setValue(QStringLiteral("MenuVisible"), false);
            terminal.setValue(QStringLiteral("TerminalMargin"), 10);
            terminal.setValue(QStringLiteral("TerminalTransparency"), 0);
        }
        if (version < 5) {
            terminal.setValue(QStringLiteral("AskOnExit"), false);
            terminal.setValue(QStringLiteral("highlightCurrentTerminal"), false);
            terminal.setValue(QStringLiteral("Fidan/ConfigVersion"), 5);
        }
        terminal.setValue(QStringLiteral("colorScheme"),
                          m_darkTheme ? QStringLiteral("PiOS-Dark") : QStringLiteral("PiOS-Light"));
        terminal.sync();
        QFile::copy(QStringLiteral(":/fidan/terminal/scrollbar.qss"), directory + QStringLiteral("/style.qss"));
        const QString schemes = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
            + QStringLiteral("/qterminal/color-schemes");
        if (QFile::exists(QStringLiteral(":/fidan/terminal/PiOS-Dark.colorscheme")) && QDir().mkpath(schemes)) {
            for (const auto &scheme : {QStringLiteral("PiOS-Dark.colorscheme"), QStringLiteral("PiOS-Light.colorscheme")})
                QFile::copy(QStringLiteral(":/fidan/terminal/") + scheme, schemes + '/' + scheme);
        }
    }
}

void ShellController::openTerminal()
{
    updateTerminalAppearance();
    if (!startDesktopProcess(QStringLiteral("qterminal"))) {
        emit actionFailed(tr("Terminal is unavailable."));
    }
}

void ShellController::openTaskManager()
{
    if (!startDesktopProcess(QStringLiteral("fidan-task-manager"))) {
        emit actionFailed(tr("Task Manager is unavailable."));
    }
}

QString ShellController::desktopPath() const
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    if (path.isEmpty()) {
        path = QDir::home().filePath(QStringLiteral("Desktop"));
    }
    return path;
}

QString ShellController::uniqueDesktopName(const QString &baseName, const QString &suffix) const
{
    const QDir desktop(desktopPath());
    QString name = baseName + suffix;
    for (int number = 2; desktop.exists(name); ++number) {
        name = QStringLiteral("%1 %2%3").arg(baseName).arg(number).arg(suffix);
    }
    return name;
}

QString ShellController::createDesktopFolder()
{
    const QString name = uniqueDesktopName(tr("New Folder"), QString());
    if (m_mockMode) {
        return name;
    }

    QDir desktop(desktopPath());
    if ((!desktop.exists() && !QDir().mkpath(desktop.absolutePath())) || !desktop.mkdir(name)) {
        emit actionFailed(tr("The desktop folder could not be created."));
        return {};
    }
    return name;
}

QString ShellController::createDesktopFile()
{
    const QString name = uniqueDesktopName(tr("New File"), QStringLiteral(".txt"));
    if (m_mockMode) {
        return name;
    }

    QDir desktop(desktopPath());
    if (!desktop.exists() && !QDir().mkpath(desktop.absolutePath())) {
        emit actionFailed(tr("The desktop directory is unavailable."));
        return {};
    }
    QFile file(desktop.filePath(name));
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        emit actionFailed(tr("The desktop file could not be created."));
        return {};
    }
    return name;
}

bool ShellController::openDesktopTerminal()
{
    if (QStandardPaths::findExecutable(QStringLiteral("qterminal")).isEmpty()) {
        emit actionFailed(tr("Terminal is unavailable."));
        return false;
    }
    return startDesktopProcess(QStringLiteral("qterminal"),
                                   {QStringLiteral("--workdir"), desktopPath()});
}

void ShellController::toggleStatusCard()
{
    m_statusCardVisible = !m_statusCardVisible;
    if (m_statusCardVisible) {
        setQuickSettingsVisible(false);
    }
    emit statusCardVisibleChanged();
}

void ShellController::showFirstBoot()
{
    if (!m_previewMode) {
        QDBusInterface shell("org.fidan.Shell", "/Shell", "org.fidan.Shell1", QDBusConnection::sessionBus());
        shell.asyncCall("ShowWelcome"); return;
    }
    if (!m_firstBootVisible) {
        m_firstBootVisible = true;
        setLauncherVisible(false);
        emit firstBootVisibleChanged();
    }
}

void ShellController::ShowWelcome()
{
    if (m_firstBootVisible) return;
    QSettings settings(settingsPath(), QSettings::IniFormat);
    if (settings.value("welcome/completed", false).toBool()) setWelcomeStep(0);
    m_firstBootVisible = true; setLauncherVisible(false); emit firstBootVisibleChanged();
}

void ShellController::completeFirstBootPreview()
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("preview/firstBootSeen"), true);
    if (m_firstBootVisible) {
        m_firstBootVisible = false;
        emit firstBootVisibleChanged();
        lockSession();
    }
}

void ShellController::unlockPreview()
{
    if (m_lockScreenVisible) {
        m_lockScreenVisible = false;
        emit lockScreenVisibleChanged();
    }
}

void ShellController::toggleWifi()
{
    if (m_mockMode) {
        m_wifiEnabled = !m_wifiEnabled;
        emit connectivityChanged();
        return;
    }
    if (!m_wifiAvailable) {
        emit actionFailed(tr("Wi-Fi hardware is unavailable."));
        return;
    }
    if (setDbusProperty(QStringLiteral("org.freedesktop.NetworkManager"),
                        QStringLiteral("/org/freedesktop/NetworkManager"),
                        QStringLiteral("org.freedesktop.NetworkManager"),
                        QStringLiteral("WirelessEnabled"), !m_wifiEnabled)) {
        m_wifiEnabled = !m_wifiEnabled;
        emit connectivityChanged();
    }
}

void ShellController::toggleBluetooth()
{
    if (m_mockMode) {
        m_bluetoothEnabled = !m_bluetoothEnabled;
        emit connectivityChanged();
        return;
    }
    if (!m_bluetoothAvailable) {
        emit actionFailed(tr("Bluetooth adapter is unavailable."));
        return;
    }

    // Raspberry Pi OS exposes its built-in controller as hci0. BlueZ returns a
    // normal D-Bus error when the controller is absent.
    const QString adapterPath = QStringLiteral("/org/bluez/hci0");
    if (!setDbusProperty(QStringLiteral("org.bluez"), adapterPath,
                            QStringLiteral("org.bluez.Adapter1"), QStringLiteral("Powered"),
                            !m_bluetoothEnabled)) {
        emit actionFailed(tr("Bluetooth adapter is unavailable."));
        return;
    }
    m_bluetoothEnabled = !m_bluetoothEnabled;
    emit connectivityChanged();
}

void ShellController::activateWorkspace(int workspace)
{
    if (workspace < 1 || workspace > 3 || workspace == m_activeWorkspace) {
        return;
    }
    m_activeWorkspace = workspace;
    emit activeWorkspaceChanged();
    if (!m_mockMode) {
        startDesktopProcess(QStringLiteral("fidan-workspace"), {QString::number(workspace)});
    }
}

void ShellController::lockSession()
{
    closePanelFlyout();
    if (m_previewMode) {
        if (!m_lockScreenVisible) {
            m_lockScreenVisible = true;
            setQuickSettingsVisible(false);
            setLauncherVisible(false);
            emit lockScreenVisibleChanged();
        }
        return;
    }
    if (!startDesktopProcess(QStringLiteral("fidan-lock"))) {
        startDesktopProcess(QStringLiteral("loginctl"), {QStringLiteral("lock-session")});
    }
}

void ShellController::requestPowerAction(const QString &action)
{
    if (action == "lock") { lockSession(); return; }
    if (m_mockMode) {
        return;
    }
    if (action == QStringLiteral("logout")) {
        auto *session = new QProcess(this);
        connect(session, &QProcess::finished, this, [this, session](int code, QProcess::ExitStatus status) {
            if (code != 0 || status != QProcess::NormalExit)
                emit actionFailed(tr("The current session could not be signed out."));
            session->deleteLater();
        });
        connect(session, &QProcess::errorOccurred, this, [this, session](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                emit actionFailed(tr("The current session could not be signed out."));
                session->deleteLater();
            }
        });
        session->start(QStringLiteral("labwc"), {QStringLiteral("--exit")});
        return;
    }
    const QHash<QString, QString> methods{{"restart", "Reboot"}, {"shutdown", "PowerOff"}, {"suspend", "Suspend"}, {"hibernate", "Hibernate"}};
    const QString method = methods.value(action);
    if (method.isEmpty()) {
        emit actionFailed(tr("Unknown power action."));
        return;
    }

    QDBusInterface login(QStringLiteral("org.freedesktop.login1"),
                         QStringLiteral("/org/freedesktop/login1"),
                         QStringLiteral("org.freedesktop.login1.Manager"),
                         QDBusConnection::systemBus());
    if (action == "hibernate") {
        const QDBusReply<QString> available = login.call(QStringLiteral("CanHibernate"));
        if (!available.isValid() || available.value() != "yes") {
            emit actionFailed(tr("Bu sistemde hazırda bekletme kullanılamıyor."));
            return;
        }
    }
    auto *request = new QDBusPendingCallWatcher(login.asyncCall(method, false), this);
    connect(request, &QDBusPendingCallWatcher::finished, this, [this, request] {
        if (request->isError()) emit actionFailed(request->error().message());
        request->deleteLater();
    });
}

bool ShellController::launchPinned(const QString &desktopId)
{
    QStringList roots = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    roots.append(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                 + QStringLiteral("/flatpak/exports/share/applications"));
    roots.append(QStringLiteral("/var/lib/flatpak/exports/share/applications"));
    QStringList ids { desktopId };
    if (desktopId == QStringLiteral("vlc.desktop"))
        ids.append(QStringLiteral("org.videolan.VLC.desktop"));
    for (const QString &root : roots) {
        for (const QString &id : ids) {
            const QString path = QDir(root).filePath(id);
            if (QFileInfo::exists(path)) {
                // gtk-launch is not part of the image; parse the entry ourselves.
                if (launchInstalledDesktopEntry(path)) return true;
                emit actionFailed(tr("This application could not be started."));
                return false;
            }
        }
    }
    emit actionFailed(tr("This application is not installed. Open Fidan Store to install it."));
    return false;
}

bool ShellController::focusRunningApp(const QString &appId)
{
    if (appId.isEmpty() || m_mockMode) {
        return m_mockMode;
    }
    const bool started = startDesktopProcess(QStringLiteral("wlrctl"),
        {QStringLiteral("toplevel"), QStringLiteral("focus"), QStringLiteral("app_id:") + appId});
    if (!started) emit actionFailed(tr("The window could not be restored."));
    return started;
}

void ShellController::cyclePowerProfile()
{
    if (!m_powerProfilesAvailable) {
        return;
    }
    if (m_powerProfile == QStringLiteral("power-saver")) {
        m_powerProfile = QStringLiteral("balanced");
    } else if (m_powerProfile == QStringLiteral("balanced")) {
        m_powerProfile = QStringLiteral("performance");
    } else {
        m_powerProfile = QStringLiteral("power-saver");
    }
    if (!m_mockMode) {
        startDesktopProcess(QStringLiteral("powerprofilesctl"), {QStringLiteral("set"), m_powerProfile});
    }
    emit powerProfileChanged();
}

void ShellController::saveSettings()
{
    QDir().mkpath(QFileInfo(settingsPath()).absolutePath());
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("appearance/darkTheme"), m_darkTheme);
    settings.setValue(QStringLiteral("accessibility/reducedMotion"), m_reducedMotion);
    settings.setValue(QStringLiteral("appearance/interfaceScale"), m_interfaceScale);
    settings.setValue(QStringLiteral("audio/volume"), m_volume);
    settings.setValue(QStringLiteral("display/brightness"), m_brightness);
    settings.setValue(QStringLiteral("dock/pinnedApps"), m_pinnedApps);
    settings.setValue(QStringLiteral("appearance/wallpaper"), m_wallpaperUrl);
    settings.setValue(QStringLiteral("desktop/showIcons"), m_desktopIconsVisible);
    settings.setValue(QStringLiteral("privacy/notifications"), m_notificationsEnabled);
    settings.setValue(QStringLiteral("input/keyboardLayout"), m_keyboardLayout);
}

void ShellController::refreshConnectivity()
{
    if (m_mockMode) {
        return;
    }
    QDBusInterface manager(QStringLiteral("org.freedesktop.NetworkManager"),
                           QStringLiteral("/org/freedesktop/NetworkManager"),
                           QStringLiteral("org.freedesktop.NetworkManager"),
                           QDBusConnection::systemBus());
    bool wifiAvailable = false;
    if (manager.isValid()) {
        const QDBusReply<QList<QDBusObjectPath>> devices = manager.call(QStringLiteral("GetDevices"));
        if (devices.isValid()) {
            for (const QDBusObjectPath &path : devices.value()) {
                QDBusInterface device(QStringLiteral("org.freedesktop.NetworkManager"), path.path(),
                                      QStringLiteral("org.freedesktop.NetworkManager.Device"),
                                      QDBusConnection::systemBus());
                // NetworkManager DeviceType 2 is a Wi-Fi adapter. The global
                // radio flag alone is also true on hosts with only Ethernet.
                if (device.isValid() && device.property("DeviceType").toUInt() == 2) {
                    wifiAvailable = true;
                    break;
                }
            }
        }
    }
    if (m_wifiAvailable != wifiAvailable) {
        m_wifiAvailable = wifiAvailable;
        emit connectivityChanged();
    }
    if (wifiAvailable) {
        const bool enabled = manager.property("WirelessEnabled").toBool();
        if (m_wifiEnabled != enabled) {
            m_wifiEnabled = enabled;
            emit connectivityChanged();
        }
    } else if (m_wifiEnabled) {
        m_wifiEnabled = false;
        emit connectivityChanged();
    }

    QDBusInterface bluezProperties(QStringLiteral("org.bluez"),
                                   QStringLiteral("/org/bluez/hci0"),
                                   QStringLiteral("org.freedesktop.DBus.Properties"),
                                   QDBusConnection::systemBus());
    bool bluetoothAvailable = false;
    if (bluezProperties.isValid()) {
        const QDBusReply<QDBusVariant> powered = bluezProperties.call(
            QStringLiteral("Get"), QStringLiteral("org.bluez.Adapter1"),
            QStringLiteral("Powered"));
        if (powered.isValid()) {
            bluetoothAvailable = true;
            const bool enabled = powered.value().variant().toBool();
            if (m_bluetoothEnabled != enabled) {
                m_bluetoothEnabled = enabled;
                emit connectivityChanged();
            }
        }
    }
    if (m_bluetoothAvailable != bluetoothAvailable) {
        m_bluetoothAvailable = bluetoothAvailable;
        emit connectivityChanged();
    }
    if (!bluetoothAvailable && m_bluetoothEnabled) {
        m_bluetoothEnabled = false;
        emit connectivityChanged();
    }
    refreshAudio();
    refreshBrightness();
}

void ShellController::refreshAudio()
{
    if (m_mockMode || QStandardPaths::findExecutable(QStringLiteral("pactl")).isEmpty()) {
        return;
    }

    QProcess infoProcess;
    infoProcess.start(QStringLiteral("pactl"), {QStringLiteral("info")});
    const bool available = infoProcess.waitForFinished(700) && infoProcess.exitCode() == 0;
    if (m_audioAvailable != available) {
        m_audioAvailable = available;
        emit audioAvailabilityChanged();
    }
    if (!available) {
        return;
    }

    QProcess volumeProcess;
    volumeProcess.start(QStringLiteral("pactl"),
                        {QStringLiteral("get-sink-volume"), QStringLiteral("@DEFAULT_SINK@")});
    if (volumeProcess.waitForFinished(700)) {
        const QString output = QString::fromUtf8(volumeProcess.readAllStandardOutput());
        const QRegularExpressionMatch match = QRegularExpression(QStringLiteral("(\\d+)%")).match(output);
        if (match.hasMatch()) {
            const int currentVolume = std::clamp(match.captured(1).toInt(), 0, 100);
            if (m_volume != currentVolume) {
                m_volume = currentVolume;
                emit volumeChanged();
            }
        }
    }

    QProcess muteProcess;
    muteProcess.start(QStringLiteral("pactl"),
                      {QStringLiteral("get-sink-mute"), QStringLiteral("@DEFAULT_SINK@")});
    if (muteProcess.waitForFinished(700)) {
        const bool muted = QString::fromUtf8(muteProcess.readAllStandardOutput())
                               .contains(QStringLiteral("yes"), Qt::CaseInsensitive);
        if (m_volumeMuted != muted) {
            m_volumeMuted = muted;
            emit volumeMutedChanged();
        }
    }
}

void ShellController::refreshBrightness()
{
    if (m_mockMode) {
        return;
    }
    if (QStandardPaths::findExecutable(QStringLiteral("brightnessctl")).isEmpty()) {
        if (m_brightnessAvailable) {
            m_brightnessAvailable = false;
            emit brightnessAvailabilityChanged();
        }
        return;
    }
    QProcess process;
    process.start(QStringLiteral("brightnessctl"), {QStringLiteral("-m")});
    if (!process.waitForFinished(700) || process.exitCode() != 0) {
        if (m_brightnessAvailable) {
            m_brightnessAvailable = false;
            emit brightnessAvailabilityChanged();
        }
        return;
    }
    const QStringList fields = QString::fromUtf8(process.readAllStandardOutput())
                                   .trimmed().split(QLatin1Char(','));
    if (fields.size() < 5) {
        return;
    }
    if (!m_brightnessAvailable) {
        m_brightnessAvailable = true;
        emit brightnessAvailabilityChanged();
    }
    QString percentage = fields.at(3).trimmed();
    percentage.remove(QLatin1Char('%'));
    const int currentBrightness = std::clamp(percentage.toInt(), 1, 100);
    if (m_brightness != currentBrightness) {
        m_brightness = currentBrightness;
        emit brightnessChanged();
    }
}

bool ShellController::setDbusProperty(const QString &service, const QString &path,
                                      const QString &interface, const QString &property,
                                      const QVariant &value)
{
    QDBusInterface properties(service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
                              QDBusConnection::systemBus());
    const QDBusMessage reply = properties.call(QStringLiteral("Set"), interface, property,
                                                QVariant::fromValue(QDBusVariant(value)));
    if (reply.type() == QDBusMessage::ErrorMessage) {
        emit actionFailed(reply.errorMessage());
        return false;
    }
    return true;
}


void ShellController::reloadPreferences()
{
    QSettings settings(settingsPath(), QSettings::IniFormat);
    const int welcome = std::clamp(settings.value("welcome/step", 0).toInt(), 0, 5);
    QString date = settings.value("region/dateFormat", "locale").toString();
    if (!QStringList{"locale", "iso", "day-first"}.contains(date)) date = "locale";
    QString language = settings.value("region/language").toString();
    if (!QStringList{"tr_TR.UTF-8", "en_US.UTF-8"}.contains(language)) language = QLocale::system().language() == QLocale::Turkish ? "tr_TR.UTF-8" : "en_US.UTF-8";
    QString panel = settings.value("panel/position", "top").toString();
    if (!QStringList{"top", "bottom"}.contains(panel)) panel = "top";
    QString style = settings.value("panel/style", "detailed").toString();
    if (!QStringList{"detailed", "compact"}.contains(style)) style = "detailed";
    const bool launcher = settings.value("panel/launcherVisible", false).toBool();
    const bool taskIcons = settings.value("panel/taskIcons", false).toBool();
    const QStringList pins = settings.value("panel/pinnedApps").toStringList();
    const QVariantMap panelAppearance{{"height", std::clamp(settings.value("panel/height", 50).toInt(), 38, 66)},
        {"border", std::clamp(settings.value("panel/border", 1).toInt(), 0, 2)},
        {"compactTray", settings.value("panel/compactTray", false).toBool()},
        {"workspaceMenu", settings.value("panel/workspaceMenu", false).toBool()}};
    if (m_welcomeStep != welcome || m_dateFormat != date || m_sessionLanguage != language || m_panelPosition != panel || m_panelStyle != style || m_panelLauncherVisible != launcher || m_panelTaskIcons != taskIcons || m_panelPins != pins || m_panelAppearance != panelAppearance) {
        m_welcomeStep = welcome; m_dateFormat = date; m_sessionLanguage = language; m_panelPosition = panel; m_panelStyle = style;
        m_panelLauncherVisible = launcher;
        m_panelTaskIcons = taskIcons;
        m_panelPins = pins;
        m_panelAppearance = panelAppearance;
        emit preferencesChanged(); emit clockChanged();
    }
    const QString mode=FidanAppearance::mode(settings);
    if(settings.value("appearance/themeSchema",0).toInt()<2){settings.setValue("appearance/themeMode",mode);settings.setValue("appearance/themeSchema",2);}
    const bool dark=FidanAppearance::dark(mode);
    const QString accent = FidanAppearance::accent(settings).name();
    if (FidanAppearance::green(QColor(settings.value("appearance/accentColor").toString())))
        settings.setValue("appearance/accentColor", accent);
    QString dock = settings.value("dock/position", "left").toString();
    if (!QStringList{"left", "bottom", "right"}.contains(dock)) dock = "left";
    const int iconSize = std::clamp(settings.value("dock/iconSize", 24).toInt(), 20, 48);
    const QString lockWallpaper = settings.value("appearance/lockWallpaper").toString();
    if (m_themeMode != mode || m_accentColor != accent || m_dockPosition != dock || m_dockIconSize != iconSize || m_lockWallpaperUrl != lockWallpaper) {
        m_themeMode = mode; m_accentColor = accent; m_dockPosition = dock; m_dockIconSize = iconSize; m_lockWallpaperUrl = lockWallpaper;
        emit preferencesChanged();
    }
    if (settings.value("appearance/darkTheme", true).toBool() != dark) settings.setValue("appearance/darkTheme", dark);
    const bool reduced = settings.value(QStringLiteral("accessibility/reducedMotion"), false).toBool();
    const double scale = std::clamp(settings.value(QStringLiteral("appearance/interfaceScale"), 1.25).toDouble(), 1.0, 1.5);
    if (m_darkTheme != dark) { m_darkTheme = dark; emit darkThemeChanged(); }
    if (m_reducedMotion != reduced) { m_reducedMotion = reduced; emit reducedMotionChanged(); }
    if (!qFuzzyCompare(m_interfaceScale, scale)) { m_interfaceScale = scale; emit interfaceScaleChanged(); }
    QString wallpaper = settings.value(QStringLiteral("appearance/wallpaper")).toString();
    if (settings.value("appearance/wallpaperSchema", 0).toInt() < 1) {
        const auto path = QUrl(wallpaper).toLocalFile();
        if (path == "/usr/share/backgrounds/fidan/fidan-mountain-dawn-4k.png"
            || path == QStringLiteral(FIDAN_SOURCE_DIR "/artwork/wallpapers/fidan-mountain-dawn-4k.png")) {
            wallpaper.clear();
            settings.setValue("appearance/wallpaper", wallpaper);
        }
        settings.setValue("appearance/wallpaperSchema", 1);
    }
    const bool icons = settings.value(QStringLiteral("desktop/showIcons"), true).toBool();
    const bool notifications = settings.value(QStringLiteral("privacy/notifications"), true).toBool();
    const QString keyboard = settings.value(QStringLiteral("input/keyboardLayout"), defaultKeyboardLayout()).toString();
    if (m_wallpaperUrl != wallpaper || m_desktopIconsVisible != icons || m_notificationsEnabled != notifications || m_keyboardLayout != keyboard) {
        m_wallpaperUrl = wallpaper; m_desktopIconsVisible = icons;
        m_notificationsEnabled = notifications; m_keyboardLayout = keyboard;
        emit preferencesChanged();
    }
}

void ShellController::setWallpaperUrl(const QString &value)
{
    if (value == m_wallpaperUrl) return;
    if (!value.isEmpty() && !QFileInfo(QUrl(value).toLocalFile()).isReadable()) {
        emit actionFailed(tr("The wallpaper file cannot be read.")); return;
    }
    m_wallpaperUrl = value; saveSettings(); emit preferencesChanged();
}
void ShellController::setDesktopIconsVisible(bool value) { if (m_desktopIconsVisible == value) return; m_desktopIconsVisible = value; saveSettings(); emit preferencesChanged(); }
void ShellController::setNotificationsEnabled(bool value) { if (m_notificationsEnabled == value) return; m_notificationsEnabled = value; saveSettings(); emit preferencesChanged(); }
void ShellController::setKeyboardLayout(const QString &value) {
    if (!QStringList{QStringLiteral("us"), QStringLiteral("tr"), QStringLiteral("de"), QStringLiteral("gb")}.contains(value) || m_keyboardLayout == value) return;
    m_keyboardLayout = value; saveSettings(); emit preferencesChanged();
}
QString ShellController::systemSummary() const {
    return QSysInfo::prettyProductName() + QStringLiteral(" · ") + QSysInfo::currentCpuArchitecture()
        + QStringLiteral(" · ") + QSysInfo::kernelVersion();
}
void ShellController::openStorageCare(bool largeFiles)
{
    if (m_mockMode) return;
    if (!startDesktopProcess(QStringLiteral("fidan-protect"),
                             {largeFiles ? QStringLiteral("--large") : QStringLiteral("--storage")}))
        emit actionFailed(tr("PiProtect could not be started."));
}

bool ShellController::openSystemTool(const QString &tool)
{
    const QMap<QString, QStringList> tools = {
        {QStringLiteral("network"), {QStringLiteral("nm-connection-editor")}},
        {QStringLiteral("bluetooth"), {QStringLiteral("blueman-manager")}},
        {QStringLiteral("sound"), {QStringLiteral("pavucontrol")}},
        {QStringLiteral("display"), {QStringLiteral("wdisplays")}},
        {QStringLiteral("input"), {QStringLiteral("rpd-preferences"), QStringLiteral("lxqt-config-input")}}
    };
    if (m_mockMode) { emit actionFailed(tr("System tools are available in the Debian session.")); return false; }
    for (const auto &program : tools.value(tool)) if (startDesktopProcess(program)) return true;
    emit actionFailed(tr("The %1 settings tool is not installed on this device.").arg(tool));
    return false;
}
void ShellController::openSettingsPage(const QString &page) {
    if (m_previewMode && m_mockMode) { openSettings(); return; }
    if (!startDesktopProcess(QStringLiteral("fidan-settings"), {QStringLiteral("--page"), page}))
        emit actionFailed(tr("System settings are unavailable."));
}
