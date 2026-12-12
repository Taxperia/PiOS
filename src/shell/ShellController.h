// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QColor>

class QTimer;
class QProcess;

class ShellController final : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.fidan.Shell1")
    Q_PROPERTY(QString wallpaperUrl READ wallpaperUrl WRITE setWallpaperUrl NOTIFY preferencesChanged)
    Q_PROPERTY(bool desktopIconsVisible READ desktopIconsVisible WRITE setDesktopIconsVisible NOTIFY preferencesChanged)
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled NOTIFY preferencesChanged)
    Q_PROPERTY(QString keyboardLayout READ keyboardLayout WRITE setKeyboardLayout NOTIFY preferencesChanged)
    Q_PROPERTY(QString systemSummary READ systemSummary CONSTANT)
    Q_PROPERTY(bool previewMode READ previewMode CONSTANT)
    Q_PROPERTY(bool mockMode READ mockMode CONSTANT)
    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY darkThemeChanged)
    Q_PROPERTY(QString themeMode READ themeMode WRITE setThemeMode NOTIFY preferencesChanged)
    Q_PROPERTY(QString accentColor READ accentColor WRITE setAccentColor NOTIFY preferencesChanged)
    Q_PROPERTY(QString dockPosition READ dockPosition WRITE setDockPosition NOTIFY preferencesChanged)
    Q_PROPERTY(int dockIconSize READ dockIconSize WRITE setDockIconSize NOTIFY preferencesChanged)
    Q_PROPERTY(QString lockWallpaperUrl READ lockWallpaperUrl WRITE setLockWallpaperUrl NOTIFY preferencesChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion WRITE setReducedMotion NOTIFY reducedMotionChanged)
    Q_PROPERTY(double interfaceScale READ interfaceScale WRITE setInterfaceScale NOTIFY interfaceScaleChanged)
    Q_PROPERTY(bool quickSettingsVisible READ quickSettingsVisible WRITE setQuickSettingsVisible NOTIFY quickSettingsVisibleChanged)
    Q_PROPERTY(QString panelFlyout READ panelFlyout NOTIFY panelFlyoutChanged)
    Q_PROPERTY(bool panelLauncherVisible READ panelLauncherVisible WRITE setPanelLauncherVisible NOTIFY preferencesChanged)
    Q_PROPERTY(bool panelTaskIcons READ panelTaskIcons WRITE setPanelTaskIcons NOTIFY preferencesChanged)
    Q_PROPERTY(QVariantMap panelAppearance READ panelAppearance NOTIFY preferencesChanged)
    Q_PROPERTY(QStringList panelPins READ panelPins NOTIFY preferencesChanged)
    Q_PROPERTY(QVariantMap panelTask READ panelTask NOTIFY panelTaskChanged)
    Q_PROPERTY(bool launcherVisible READ launcherVisible WRITE setLauncherVisible NOTIFY launcherVisibleChanged)
    Q_PROPERTY(bool settingsVisible READ settingsVisible NOTIFY settingsVisibleChanged)
    Q_PROPERTY(bool softwareCenterVisible READ softwareCenterVisible NOTIFY softwareCenterVisibleChanged)
    Q_PROPERTY(bool statusCardVisible READ statusCardVisible NOTIFY statusCardVisibleChanged)
    Q_PROPERTY(bool lockScreenVisible READ lockScreenVisible NOTIFY lockScreenVisibleChanged)
    Q_PROPERTY(bool firstBootVisible READ firstBootVisible NOTIFY firstBootVisibleChanged)
    Q_PROPERTY(bool setupSession READ setupSession CONSTANT)
    Q_PROPERTY(bool wifiAvailable READ wifiAvailable NOTIFY connectivityChanged)
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY connectivityChanged)
    Q_PROPERTY(bool bluetoothAvailable READ bluetoothAvailable NOTIFY connectivityChanged)
    Q_PROPERTY(bool bluetoothEnabled READ bluetoothEnabled NOTIFY connectivityChanged)
    Q_PROPERTY(bool audioAvailable READ audioAvailable NOTIFY audioAvailabilityChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool volumeMuted READ volumeMuted NOTIFY volumeMutedChanged)
    Q_PROPERTY(bool volumeOsdVisible READ volumeOsdVisible NOTIFY volumeOsdVisibleChanged)
    Q_PROPERTY(QString osdKind READ osdKind NOTIFY osdKindChanged)
    Q_PROPERTY(bool brightnessAvailable READ brightnessAvailable NOTIFY brightnessAvailabilityChanged)
    Q_PROPERTY(int brightness READ brightness WRITE setBrightness NOTIFY brightnessChanged)
    Q_PROPERTY(int activeWorkspace READ activeWorkspace NOTIFY activeWorkspaceChanged)
    Q_PROPERTY(bool powerProfilesAvailable READ powerProfilesAvailable CONSTANT)
    Q_PROPERTY(bool powerActionsAvailable READ powerActionsAvailable CONSTANT)
    Q_PROPERTY(bool suspendAvailable READ suspendAvailable CONSTANT)
    Q_PROPERTY(bool hibernateAvailable READ hibernateAvailable CONSTANT)
    Q_PROPERTY(bool lockAvailable READ lockAvailable CONSTANT)
    Q_PROPERTY(QString powerProfile READ powerProfile NOTIFY powerProfileChanged)
    Q_PROPERTY(QStringList pinnedApps READ pinnedApps CONSTANT)
    Q_PROPERTY(QStringList runningApps READ runningApps CONSTANT)
    Q_PROPERTY(QString clockText READ clockText NOTIFY clockChanged)
    Q_PROPERTY(QString dateText READ dateText NOTIFY clockChanged)
    Q_PROPERTY(int welcomeStep READ welcomeStep WRITE setWelcomeStep NOTIFY preferencesChanged)
    Q_PROPERTY(QString dateFormat READ dateFormat WRITE setDateFormat NOTIFY preferencesChanged)
    Q_PROPERTY(QString sessionLanguage READ sessionLanguage WRITE setSessionLanguage NOTIFY preferencesChanged)
    Q_PROPERTY(QString panelPosition READ panelPosition WRITE setPanelPosition NOTIFY preferencesChanged)
    Q_PROPERTY(QString panelStyle READ panelStyle WRITE setPanelStyle NOTIFY preferencesChanged)

public:
    explicit ShellController(bool previewMode, bool mockMode, QObject *parent = nullptr);

    QString wallpaperUrl() const { return m_wallpaperUrl; }
    void setWallpaperUrl(const QString &value);
    bool desktopIconsVisible() const { return m_desktopIconsVisible; }
    void setDesktopIconsVisible(bool value);
    bool notificationsEnabled() const { return m_notificationsEnabled; }
    void setNotificationsEnabled(bool value);
    QString keyboardLayout() const { return m_keyboardLayout; }
    void setKeyboardLayout(const QString &value);
    QString systemSummary() const;
    Q_INVOKABLE bool openSystemTool(const QString &tool);
    Q_INVOKABLE void openStorageCare(bool largeFiles);
    Q_INVOKABLE void openSettingsPage(const QString &page);
    bool previewMode() const { return m_previewMode; }
    bool mockMode() const { return m_mockMode; }
    bool darkTheme() const { return m_darkTheme; }
    void setDarkTheme(bool darkTheme);
    QString themeMode() const { return m_themeMode; }
    void setThemeMode(const QString &value);
    Q_INVOKABLE QColor themeColor(const QString &value,const QString &mode,bool dark) const;
    QString accentColor() const { return m_accentColor; }
    void setAccentColor(const QString &value);
    QString dockPosition() const { return m_dockPosition; }
    void setDockPosition(const QString &value);
    int dockIconSize() const { return m_dockIconSize; }
    void setDockIconSize(int value);
    QString lockWallpaperUrl() const { return m_lockWallpaperUrl; }
    void setLockWallpaperUrl(const QString &value);
    bool reducedMotion() const { return m_reducedMotion; }
    void setReducedMotion(bool reducedMotion);
    double interfaceScale() const { return m_interfaceScale; }
    void setInterfaceScale(double scale);
    bool quickSettingsVisible() const { return m_quickSettingsVisible; }
    void setQuickSettingsVisible(bool visible);
    QString panelFlyout() const { return m_panelFlyout; }
    bool panelLauncherVisible() const { return m_panelLauncherVisible; }
    void setPanelLauncherVisible(bool visible);
    bool panelTaskIcons() const { return m_panelTaskIcons; }
    void setPanelTaskIcons(bool icons);
    QVariantMap panelAppearance() const { return m_panelAppearance; }
    Q_INVOKABLE void setPanelOption(const QString &key, const QVariant &value);
    QStringList panelPins() const { return m_panelPins; }
    QVariantMap panelTask() const { return m_panelTask; }
    Q_INVOKABLE void togglePanelPin(const QString &desktopId);
    Q_INVOKABLE void openTaskMenu(const QVariantMap &task);
    Q_INVOKABLE void inspectTask(const QString &process);
    bool suspendAvailable() const { return m_suspendAvailable; }
    bool hibernateAvailable() const { return m_hibernateAvailable; }
    bool launcherVisible() const { return m_launcherVisible; }
    void setLauncherVisible(bool visible);
    bool settingsVisible() const { return m_settingsVisible; }
    bool softwareCenterVisible() const { return m_softwareCenterVisible; }
    bool statusCardVisible() const { return m_statusCardVisible; }
    bool lockScreenVisible() const { return m_lockScreenVisible; }
    bool firstBootVisible() const { return m_firstBootVisible; }
    bool setupSession() const { return qEnvironmentVariable("FIDAN_SETUP_SESSION")=="1" && qEnvironmentVariable("FIDAN_LEGACY_FIRSTBOOT_UI")!="1"; }
    bool wifiAvailable() const { return m_wifiAvailable; }
    bool wifiEnabled() const { return m_wifiEnabled; }
    bool bluetoothAvailable() const { return m_bluetoothAvailable; }
    bool bluetoothEnabled() const { return m_bluetoothEnabled; }
    bool audioAvailable() const { return m_audioAvailable; }
    int volume() const { return m_volume; }
    void setVolume(int volume);
    bool volumeMuted() const { return m_volumeMuted; }
    bool volumeOsdVisible() const { return m_volumeOsdVisible; }
    QString osdKind() const { return m_osdKind; }
    void showIndicator(const QString &kind);
    bool brightnessAvailable() const { return m_brightnessAvailable; }
    int brightness() const { return m_brightness; }
    void setBrightness(int brightness);
    int activeWorkspace() const { return m_activeWorkspace; }
    bool powerProfilesAvailable() const { return m_powerProfilesAvailable; }
    bool powerActionsAvailable() const { return m_powerActionsAvailable; }
    bool lockAvailable() const { return m_lockAvailable; }
    QString powerProfile() const { return m_powerProfile; }
    QStringList pinnedApps() const { return m_pinnedApps; }
    QStringList runningApps() const { return m_runningApps; }
    QString clockText() const;
    QString dateText() const;
    int welcomeStep() const { return m_welcomeStep; }
    void setWelcomeStep(int value);
    QString dateFormat() const { return m_dateFormat; }
    void setDateFormat(const QString &value);
    QString sessionLanguage() const { return m_sessionLanguage; }
    void setSessionLanguage(const QString &value);
    QString panelPosition() const { return m_panelPosition; }
    void setPanelPosition(const QString &value);
    QString panelStyle() const { return m_panelStyle; }
    void setPanelStyle(const QString &value);
    Q_INVOKABLE bool finishWelcome();
    Q_INVOKABLE void dismissWelcome() { if (m_firstBootVisible) { m_firstBootVisible = false; emit firstBootVisibleChanged(); } }

    Q_INVOKABLE void toggleQuickSettings();
    Q_INVOKABLE void togglePanelFlyout(const QString &name);
    Q_INVOKABLE void closePanelFlyout();
    Q_INVOKABLE void toggleLauncher();
    Q_INVOKABLE void openFileManager();
    Q_INVOKABLE void openTrash();
    Q_INVOKABLE void openSettings();
    Q_INVOKABLE void closeSettings();
    Q_INVOKABLE void openSoftwareCenter();
    Q_INVOKABLE void closeSoftwareCenter();
    Q_INVOKABLE void openTerminal();
    void updateTerminalAppearance();
    Q_INVOKABLE void openTaskManager();
    Q_INVOKABLE void toggleVolumeMute();
    Q_INVOKABLE void increaseVolume();
    Q_INVOKABLE void decreaseVolume();
    Q_INVOKABLE void increaseBrightness();
    Q_INVOKABLE void decreaseBrightness();
    Q_INVOKABLE QString createDesktopFolder();
    Q_INVOKABLE QString createDesktopFile();
    Q_INVOKABLE bool openDesktopTerminal();
    Q_INVOKABLE void toggleStatusCard();
    Q_INVOKABLE void showFirstBoot();
    Q_INVOKABLE void completeFirstBootPreview();
    Q_INVOKABLE void unlockPreview();
    Q_INVOKABLE void toggleWifi();
    Q_INVOKABLE void toggleBluetooth();
    Q_INVOKABLE void activateWorkspace(int workspace);
    Q_INVOKABLE void lockSession();
    Q_INVOKABLE void requestPowerAction(const QString &action);
    Q_INVOKABLE void cyclePowerProfile();
    Q_INVOKABLE bool launchPinned(const QString &desktopId);
    Q_INVOKABLE bool focusRunningApp(const QString &appId);
    Q_INVOKABLE QVariantList applicationChoices(const QString &mime) const;
    Q_INVOKABLE QString defaultApplication(const QString &mime) const;
    Q_INVOKABLE bool setDefaultApplication(const QString &mime, const QString &desktopId);

public slots:
    void IncreaseBrightness() { increaseBrightness(); }
    void DecreaseBrightness() { decreaseBrightness(); }
    void ToggleMicrophoneMute() { emit microphoneMuteRequested(); }
    void MediaAction(const QString &action) { emit mediaActionRequested(action); }
    void ShowScreenshotToolbar() { emit screenshotToolbarRequested(); }
    void CaptureScreenshot(const QString &mode) { emit screenshotCaptureRequested(mode); }
    void IncreaseVolume() { increaseVolume(); }
    void DecreaseVolume() { decreaseVolume(); }
    void ToggleVolumeMute() { toggleVolumeMute(); }
    void OpenFiles() { openFileManager(); }
    void ShowWelcome();
    void OpenSettingsPage(const QString &page) { openSettingsPage(page); }
    void OpenSoftwareCenter() { openSoftwareCenter(); }
    void OpenTaskManager() { openTaskManager(); }
    void ToggleLauncher() { toggleLauncher(); }
    void ToggleQuickSettings() { toggleQuickSettings(); }
    void SetWorkspace(int workspace) { activateWorkspace(workspace); }

signals:
    void osdKindChanged();
    void microphoneMuteRequested();
    void mediaActionRequested(const QString &action);
    void screenshotToolbarRequested();
    void screenshotCaptureRequested(const QString &mode);
    void preferencesChanged();
    void darkThemeChanged();
    void reducedMotionChanged();
    void interfaceScaleChanged();
    void quickSettingsVisibleChanged();
    void panelFlyoutChanged();
    void panelTaskChanged();
    void launcherVisibleChanged();
    void settingsVisibleChanged();
    void softwareCenterVisibleChanged();
    void statusCardVisibleChanged();
    void lockScreenVisibleChanged();
    void firstBootVisibleChanged();
    void connectivityChanged();
    void audioAvailabilityChanged();
    void brightnessAvailabilityChanged();
    void volumeChanged();
    void volumeMutedChanged();
    void volumeOsdVisibleChanged();
    void brightnessChanged();
    void activeWorkspaceChanged();
    void powerProfileChanged();
    void clockChanged();
    void actionFailed(const QString &message);

private:
    int m_welcomeStep = 0;
    QString m_dateFormat = QStringLiteral("locale");
    QString m_sessionLanguage;
    QString m_panelPosition = QStringLiteral("top");
    QString m_panelStyle = QStringLiteral("detailed");
    void showVolumeOsd();
    void saveSettings();
    void reloadPreferences();
    void refreshConnectivity();
    void refreshAudio();
    void refreshBrightness();
    bool setDbusProperty(const QString &service, const QString &path,
                         const QString &interface, const QString &property,
                         const QVariant &value);
    QString desktopPath() const;
    QString uniqueDesktopName(const QString &baseName, const QString &suffix) const;

    QString m_wallpaperUrl;
    QString m_keyboardLayout = QStringLiteral("us");
    bool m_desktopIconsVisible = true;
    bool m_notificationsEnabled = true;
    bool m_previewMode = false;
    bool m_mockMode = false;
    bool m_darkTheme = true;
    QString m_themeMode = QStringLiteral("dark");
    QString m_accentColor = QStringLiteral("#3d8bfd");
    QString m_dockPosition = QStringLiteral("left");
    QString m_lockWallpaperUrl;
    int m_dockIconSize = 24;
    bool m_reducedMotion = false;
    double m_interfaceScale = 1.25;
    bool m_quickSettingsVisible = false;
    QString m_panelFlyout;
    bool m_panelLauncherVisible = false;
    bool m_panelTaskIcons = false;
    QVariantMap m_panelAppearance{{"height", 50}, {"border", 1}, {"compactTray", false}, {"workspaceMenu", false}};
    QStringList m_panelPins;
    QVariantMap m_panelTask;
    bool m_launcherVisible = false;
    bool m_settingsVisible = false;
    bool m_softwareCenterVisible = false;
    bool m_statusCardVisible = false;
    bool m_lockScreenVisible = false;
    bool m_firstBootVisible = false;
    bool m_wifiAvailable = false;
    bool m_wifiEnabled = false;
    bool m_bluetoothAvailable = false;
    bool m_bluetoothEnabled = false;
    bool m_audioAvailable = false;
    int m_volume = 62;
    bool m_volumeMuted = false;
    bool m_volumeOsdVisible = false;
    QString m_osdKind = QStringLiteral("volume");
    bool m_brightnessAvailable = false;
    int m_brightness = 58;
    int m_activeWorkspace = 1;
    bool m_powerProfilesAvailable = false;
    bool m_powerActionsAvailable = false;
    bool m_suspendAvailable = false;
    bool m_hibernateAvailable = false;
    bool m_lockAvailable = false;
    QString m_powerProfile = QStringLiteral("balanced");
    QStringList m_pinnedApps;
    QStringList m_runningApps;
    QTimer *m_clockTimer = nullptr;
    QTimer *m_volumeOsdTimer = nullptr;
    QTimer *m_connectivityTimer = nullptr;
};
