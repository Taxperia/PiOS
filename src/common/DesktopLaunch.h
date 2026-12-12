// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QSettings>
#include <QUrl>

// LayerShellQt changes the shell process environment. Never pass its surface
// role to a desktop application: applications must use xdg-toplevel windows.
inline QProcessEnvironment desktopProcessEnvironment()
{
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("QT_WAYLAND_SHELL_INTEGRATION"), QStringLiteral("xdg-shell"));
    environment.remove(QStringLiteral("QT_WAYLAND_DISABLE_WINDOWDECORATION"));
    return environment;
}

inline bool startDesktopProcess(const QString &program, const QStringList &arguments = {},
                                const QString &workingDirectory = {})
{
    QString executable = QStandardPaths::findExecutable(program);
    if (executable.isEmpty() && program.startsWith(QStringLiteral("fidan-"))) {
        const QDir binaries(QCoreApplication::applicationDirPath());
        const QString component = program == QStringLiteral("fidan-task-manager") ? QStringLiteral("taskmanager") : program.mid(6);
        const QString sibling = binaries.filePath(QStringLiteral("../") + component + QLatin1Char('/') + program);
        if (QFileInfo(sibling).isExecutable()) executable = sibling;
    }
    if (executable.isEmpty()) executable = program;
    QProcess process;
    process.setProcessEnvironment(desktopProcessEnvironment());
    process.setProgram(executable);
    process.setArguments(arguments);
    if (!workingDirectory.isEmpty()) process.setWorkingDirectory(workingDirectory);
    return process.startDetached();
}

// Launcher trust is bound to the file's content. Archive extraction keeps the
// execute bit, so an executable .desktop file from a download or a USB stick
// is not trusted by its permissions alone: it must be byte-identical to an
// installed application entry or explicitly trusted by the user.
inline QString desktopLauncherTrustStore()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/fidan/trusted-launchers");
}

inline QByteArray desktopLauncherDigest(const QString &path)
{
    QFile file(path);
    // Desktop entries are small text files; refuse to hash arbitrary blobs.
    if (!file.open(QIODevice::ReadOnly) || file.size() > 256 * 1024) return {};
    return QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha256).toHex();
}

inline bool installedLauncherMatches(const QFileInfo &file, const QByteArray &digest)
{
    QStringList directories = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    directories << QDir::home().filePath(QStringLiteral(".local/share/flatpak/exports/share/applications"))
                << QStringLiteral("/var/lib/flatpak/exports/share/applications");
    const QString self = file.canonicalFilePath();
    for (const QString &directory : directories) {
        const QFileInfo candidate(QDir(directory).filePath(file.fileName()));
        if (!candidate.isFile() || candidate.canonicalFilePath() == self) continue;
        if (desktopLauncherDigest(candidate.absoluteFilePath()) == digest) return true;
    }
    return false;
}

inline bool desktopLauncherDigestTrusted(const QByteArray &digest)
{
    if (digest.isEmpty()) return false;
    QFile store(desktopLauncherTrustStore());
    if (!store.open(QIODevice::ReadOnly)) return false;
    while (!store.atEnd()) if (store.readLine().trimmed() == digest) return true;
    return false;
}

inline bool trustDesktopLauncher(const QString &path)
{
    const QFileInfo file(path);
    if (!file.isFile() || file.isSymbolicLink()) return false;
    const QByteArray digest = desktopLauncherDigest(file.absoluteFilePath());
    if (digest.isEmpty()) return false;
    if (desktopLauncherDigestTrusted(digest)) return true;
    const QString storePath = desktopLauncherTrustStore();
    if (!QDir().mkpath(QFileInfo(storePath).absolutePath())) return false;
    QFile store(storePath);
    if (!store.open(QIODevice::WriteOnly | QIODevice::Append)) return false;
    store.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return store.write(digest + '\n') == digest.size() + 1;
}

inline bool isTrustedDesktopLauncher(const QFileInfo &file)
{
    if (!file.isFile() || file.isSymbolicLink() || !file.isExecutable()
        || file.permissions().testFlag(QFileDevice::WriteGroup)
        || file.permissions().testFlag(QFileDevice::WriteOther)) return false;
    const QByteArray digest = desktopLauncherDigest(file.absoluteFilePath());
    return desktopLauncherDigestTrusted(digest) || (!digest.isEmpty() && installedLauncherMatches(file, digest));
}

// Start an application entry from an installed applications directory. Only
// call this for system or Flatpak export directories, never for user files.
inline bool launchInstalledDesktopEntry(const QString &path)
{
    QSettings desktop(path, QSettings::IniFormat);
    desktop.beginGroup(QStringLiteral("Desktop Entry"));
    if (desktop.value(QStringLiteral("Type")).toString() != QStringLiteral("Application")) return false;
    QString command = desktop.value(QStringLiteral("Exec")).toString();
    command.remove(QRegularExpression(QStringLiteral("\\s+%[fFuUdDnNickvm]")));
    command.remove(QRegularExpression(QStringLiteral("%[fFuUdDnNickvm]")));
    QStringList parts = QProcess::splitCommand(command.trimmed());
    if (parts.isEmpty()) return false;
    const QString program = parts.takeFirst();
    return startDesktopProcess(program, parts);
}

inline bool launchDesktopShortcut(const QString &path)
{
    if (!isTrustedDesktopLauncher(QFileInfo(path))) return false;
    QSettings desktop(path, QSettings::IniFormat);
    desktop.beginGroup(QStringLiteral("Desktop Entry"));
    if (desktop.value(QStringLiteral("Type")).toString() != QStringLiteral("Application")) return false;
    QString command = desktop.value(QStringLiteral("Exec")).toString();
    command.remove(QRegularExpression(QStringLiteral("\\s+%[fFuUdDnNickvm]")));
    command.remove(QRegularExpression(QStringLiteral("%[fFuUdDnNickvm]")));
    QStringList parts = QProcess::splitCommand(command.trimmed());
    if (parts.isEmpty()) return false;
    const QString program = parts.takeFirst();
    return startDesktopProcess(program, parts);
}

// Text documents have a shipped editor even when the host has no MIME launcher.
// Keep the path as a single argument, including spaces and non-ASCII names.
inline bool openDesktopFile(const QString &path)
{
    const QFileInfo file(path);
    if (!file.exists() || !file.isFile() || !file.isReadable()) return false;
    const QString absolutePath = file.absoluteFilePath();
    const auto mime = QMimeDatabase().mimeTypeForFile(absolutePath, QMimeDatabase::MatchExtension);
    // Do not delegate untrusted launchers to a MIME handler that may execute them.
    if (file.suffix().compare(QStringLiteral("desktop"), Qt::CaseInsensitive) == 0
        || mime.inherits(QStringLiteral("application/x-desktop"))) {
        if (isTrustedDesktopLauncher(file)) return launchDesktopShortcut(absolutePath);
        return startDesktopProcess(QStringLiteral("featherpad"), {absolutePath});
    }
    // Honor the user's MIME choice. The shipped editor is only a fallback
    // when the profile has no registered text handler.
    QProcess query;
    query.start(QStringLiteral("xdg-mime"), {QStringLiteral("query"), QStringLiteral("default"), mime.name()});
    const bool configured = query.waitForFinished(500) && !query.readAllStandardOutput().trimmed().isEmpty();
    if (configured) return startDesktopProcess(QStringLiteral("xdg-open"), {absolutePath});
    if (!configured && (mime.inherits(QStringLiteral("text/plain")) || mime.name().startsWith(QStringLiteral("text/")))
        && startDesktopProcess(QStringLiteral("featherpad"), {absolutePath})) return true;
    return QDesktopServices::openUrl(QUrl::fromLocalFile(absolutePath));
}
