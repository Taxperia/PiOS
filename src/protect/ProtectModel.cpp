// SPDX-License-Identifier: GPL-3.0-or-later
#include "ProtectModel.h"
#include "../common/DesktopLaunch.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QLocale>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTimer>
#include <QtConcurrentRun>
#include <algorithm>
#include <csignal>
#include <unistd.h>

namespace {
// Ending these would close the desktop session itself.
const QSet<QString> &protectedProcesses()
{
    static const QSet<QString> names{
        QStringLiteral("systemd"), QStringLiteral("labwc"), QStringLiteral("fidan-shell"),
        QStringLiteral("fidan-session"), QStringLiteral("fidan-protect"), QStringLiteral("dbus-daemon"),
        QStringLiteral("dbus-broker"), QStringLiteral("pipewire"), QStringLiteral("pipewire-pulse"),
        QStringLiteral("wireplumber"), QStringLiteral("Xwayland"), QStringLiteral("gtklock"),
        QStringLiteral("xdg-desktop-portal"), QStringLiteral("(sd-pam)")};
    return names;
}

QString readText(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.read(64 * 1024)) : QString();
}

int readSysctl(const QString &name)
{
    const QString value = readText(QStringLiteral("/proc/sys/") + QString(name).replace(QLatin1Char('.'), QLatin1Char('/'))).trimmed();
    bool ok = false; const int number = value.toInt(&ok);
    return ok ? number : -1;
}

QString runQuiet(const QString &program, const QStringList &arguments, int timeout = 4000)
{
    if (QStandardPaths::findExecutable(program).isEmpty()) return {};
    QProcess process;
    process.start(program, arguments);
    if (!process.waitForFinished(timeout)) { process.kill(); process.waitForFinished(); return {}; }
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}

QVariantMap check(const QString &key, const QString &title, const QString &state,
                  const QString &detail, const QStringList &items = {}, const QString &action = {})
{
    return {{QStringLiteral("key"), key}, {QStringLiteral("title"), title}, {QStringLiteral("state"), state},
            {QStringLiteral("detail"), detail}, {QStringLiteral("items"), items}, {QStringLiteral("action"), action}};
}

bool isExecutableProgram(const QFileInfo &file)
{
    if (!file.isFile() || !file.isExecutable() || file.isSymLink()) return false;
    QFile input(file.absoluteFilePath());
    if (!input.open(QIODevice::ReadOnly)) return false;
    const QByteArray head = input.read(4);
    return head == QByteArray("\x7f" "ELF", 4) || head.startsWith("#!");
}

QString fileKind(const QString &suffix)
{
    static const QSet<QString> video{"mp4", "mkv", "avi", "mov", "webm", "m4v", "mpg", "mpeg", "wmv"};
    static const QSet<QString> image{"jpg", "jpeg", "png", "webp", "gif", "tif", "tiff", "raw", "cr2", "nef", "dng", "heic"};
    static const QSet<QString> archive{"zip", "tar", "gz", "xz", "bz2", "zst", "7z", "rar", "deb", "tgz"};
    static const QSet<QString> disk{"iso", "img", "qcow2", "vdi", "vmdk", "raw"};
    static const QSet<QString> audio{"mp3", "flac", "wav", "ogg", "m4a", "opus", "aac"};
    const QString s = suffix.toLower();
    if (disk.contains(s)) return QStringLiteral("disk");
    if (video.contains(s)) return QStringLiteral("video");
    if (image.contains(s)) return QStringLiteral("image");
    if (archive.contains(s)) return QStringLiteral("archive");
    if (audio.contains(s)) return QStringLiteral("audio");
    return QStringLiteral("other");
}
}

ProtectModel::ProtectModel(QObject *parent)
    : QObject(parent)
{
    connect(&m_analysis, &QFutureWatcher<QVariantList>::finished, this, [this] {
        m_cleanupItems = m_analysis.result();
        emit cleanupChanged(); emit busyChanged();
        if (!m_cleaning) setStatus(tr("Temizlenebilir alan hesaplandı."));
    });
    m_scanTick.setInterval(300);
    connect(&m_scanTick, &QTimer::timeout, this, &ProtectModel::scanProgressChanged);
    connect(&m_largeScan, &QFutureWatcher<QVariantList>::finished, this, [this] {
        m_scanTick.stop(); emit scanProgressChanged();
        m_largeFiles = m_largeScan.result();
        emit largeFilesChanged(); emit busyChanged();
        setStatus(m_cancelScan->load() ? tr("Tarama durduruldu.")
                                       : tr("%1 dosya incelendi, %2 büyük dosya bulundu.").arg(m_scannedFiles.load()).arg(m_largeFiles.size()));
    });
    connect(&m_protection, &QFutureWatcher<QVariantList>::finished, this, [this] {
        m_checks = m_protection.result();
        m_checkingProtection = false;
        emit protectionChanged(); emit busyChanged();
        setStatus(tr("Koruma denetimi tamamlandı."));
    });
    connect(&m_userClean, &QFutureWatcher<bool>::finished, this, [this] {
        const bool ok = m_userClean.result();
        if (!ok) m_error = tr("Bazı dosyalar kullanımda olduğu için silinemedi.");
        if (m_pendingFlatpak) {
            m_pendingFlatpak = false;
            setStatus(tr("Kullanılmayan Flatpak bileşenleri kaldırılıyor…"), m_error);
            m_flatpak.start(QStringLiteral("flatpak"), {QStringLiteral("uninstall"), QStringLiteral("--user"),
                                                        QStringLiteral("--unused"), QStringLiteral("--noninteractive"), QStringLiteral("-y")});
            return;
        }
        if (!m_pendingPrivileged.isEmpty()) { runPrivileged(m_pendingPrivileged, tr("Temizlik tamamlandı.")); m_pendingPrivileged.clear(); return; }
        finishCleaning(tr("Temizlik tamamlandı."));
    });
    connect(&m_flatpak, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, [this](int code, QProcess::ExitStatus status) {
        if (code != 0 || status != QProcess::NormalExit) m_error = tr("Flatpak temizliği tamamlanamadı.");
        if (!m_pendingPrivileged.isEmpty()) { runPrivileged(m_pendingPrivileged, tr("Temizlik tamamlandı.")); m_pendingPrivileged.clear(); return; }
        finishCleaning(tr("Temizlik tamamlandı."));
    });
    connect(&m_flatpak, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;
        m_error = tr("Flatpak bulunamadı.");
        if (!m_pendingPrivileged.isEmpty()) { runPrivileged(m_pendingPrivileged, tr("Temizlik tamamlandı.")); m_pendingPrivileged.clear(); return; }
        finishCleaning(tr("Temizlik tamamlandı."));
    });
    connect(&m_privileged, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, [this](int code, QProcess::ExitStatus status) {
        const QString success = m_privileged.property("successText").toString();
        // pkexec returns 126 when the user cancels and 127 when not authorized.
        if (status != QProcess::NormalExit || code != 0)
            m_error = code == 126 || code == 127 ? tr("Yönetici onayı verilmedi; sistem temizliği atlandı.")
                                                 : tr("Sistem temizliği tamamlanamadı.");
        if (m_cleaning) finishCleaning(success);
        else { setStatus(code == 0 && status == QProcess::NormalExit ? success : QString(), m_error); refreshMemory(); emit busyChanged(); }
    });
    connect(&m_privileged, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;
        m_error = tr("Yetkilendirme hizmeti (pkexec) bulunamadı.");
        if (m_cleaning) finishCleaning(tr("Temizlik tamamlandı."));
        else { setStatus({}, m_error); emit busyChanged(); }
    });

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &ProtectModel::refreshMemory);
    timer->start(2000);
    refreshMemory();
    refreshDisk();
}

ProtectModel::~ProtectModel()
{
    m_cancelScan->store(true);
    m_analysis.waitForFinished(); m_largeScan.waitForFinished();
    m_protection.waitForFinished(); m_userClean.waitForFinished();
    for (QProcess *process : {&m_flatpak, &m_privileged})
        if (process->state() != QProcess::NotRunning) process->waitForFinished(-1);
}

int ProtectModel::protectionScore() const
{
    int points = 0, total = 0;
    for (const QVariant &value : m_checks) {
        const QString state = value.toMap().value(QStringLiteral("state")).toString();
        if (state == QStringLiteral("info")) continue;
        total += 2;
        points += state == QStringLiteral("ok") ? 2 : state == QStringLiteral("warn") ? 1 : 0;
    }
    return total ? qRound(100.0 * points / total) : -1;
}

void ProtectModel::setStatus(const QString &status, const QString &error)
{
    m_status = status; m_error = error;
    emit statusChanged();
}

QString ProtectModel::formatSize(qint64 bytes) const
{
    return bytes < 0 ? tr("bilinmiyor") : QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}

bool ProtectModel::insideHome(const QString &path)
{
    const QString home = QFileInfo(QDir::homePath()).canonicalFilePath();
    const QString canonical = QFileInfo(path).canonicalFilePath();
    return !home.isEmpty() && !canonical.isEmpty() && canonical.startsWith(home + QLatin1Char('/'));
}

// ---------------------------------------------------------------- memory

void ProtectModel::refreshMemory()
{
    const QString meminfo = readText(QStringLiteral("/proc/meminfo"));
    QHash<QString, qint64> values;
    for (const QString &line : meminfo.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const int colon = line.indexOf(QLatin1Char(':'));
        if (colon > 0) values.insert(line.left(colon), line.mid(colon + 1).trimmed().section(QLatin1Char(' '), 0, 0).toLongLong() * 1024);
    }
    m_memTotal = values.value(QStringLiteral("MemTotal"));
    m_memAvailable = values.value(QStringLiteral("MemAvailable"), values.value(QStringLiteral("MemFree")));
    m_memCached = values.value(QStringLiteral("Cached")) + values.value(QStringLiteral("Buffers")) + values.value(QStringLiteral("SReclaimable"));
    m_swapTotal = values.value(QStringLiteral("SwapTotal"));
    m_swapUsed = m_swapTotal - values.value(QStringLiteral("SwapFree"));

    struct Process { int pid; QString name; qint64 rss; };
    QList<Process> processes;
    const uint uid = getuid();
    const auto entries = QDir(QStringLiteral("/proc")).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool numeric = false; const int pid = entry.toInt(&numeric);
        if (!numeric) continue;
        const QString status = readText(QStringLiteral("/proc/%1/status").arg(pid));
        QString name; qint64 rss = 0; bool own = false;
        for (const QString &line : status.split(QLatin1Char('\n'))) {
            if (line.startsWith(QStringLiteral("Name:"))) name = line.mid(5).trimmed();
            else if (line.startsWith(QStringLiteral("Uid:"))) own = line.mid(4).trimmed().section(QLatin1Char('\t'), 0, 0).toUInt() == uid;
            else if (line.startsWith(QStringLiteral("VmRSS:"))) rss = line.mid(6).trimmed().section(QLatin1Char(' '), 0, 0).toLongLong() * 1024;
        }
        if (own && rss > 0) processes.append({pid, name, rss});
    }
    std::sort(processes.begin(), processes.end(), [](const Process &a, const Process &b) { return a.rss > b.rss; });
    m_processes.clear();
    for (int i = 0; i < processes.size() && i < 10; ++i) {
        const auto &process = processes.at(i);
        m_processes.append(QVariantMap{{QStringLiteral("pid"), process.pid}, {QStringLiteral("name"), process.name},
                                       {QStringLiteral("rss"), process.rss},
                                       {QStringLiteral("protected"), protectedProcesses().contains(process.name) || process.pid == getpid()}});
    }
    emit memoryChanged();
}

bool ProtectModel::endProcess(int pid)
{
    if (pid <= 1 || pid == getpid()) return false;
    const QString status = readText(QStringLiteral("/proc/%1/status").arg(pid));
    QString name; bool own = false;
    for (const QString &line : status.split(QLatin1Char('\n'))) {
        if (line.startsWith(QStringLiteral("Name:"))) name = line.mid(5).trimmed();
        else if (line.startsWith(QStringLiteral("Uid:"))) own = line.mid(4).trimmed().section(QLatin1Char('\t'), 0, 0).toUInt() == getuid();
    }
    if (!own || name.isEmpty() || protectedProcesses().contains(name)) {
        setStatus({}, tr("Bu işlem PiProtect tarafından sonlandırılamaz."));
        return false;
    }
    if (::kill(pid, SIGTERM) != 0) { setStatus({}, tr("%1 sonlandırılamadı.").arg(name)); return false; }
    setStatus(tr("%1 kapatılması istendi.").arg(name));
    QTimer::singleShot(600, this, &ProtectModel::refreshMemory);
    return true;
}

QString ProtectModel::helperPath() const
{
    const QString installed = QStringLiteral("/usr/libexec/fidan/protect-helper");
    return QFile::exists(installed) ? installed : QString();
}

void ProtectModel::runPrivileged(const QStringList &actions, const QString &successText)
{
    const QString helper = helperPath();
    if (helper.isEmpty()) {
        m_error = tr("Sistem yardımcısı kurulu değil; yönetici gerektiren temizlik atlandı.");
        if (m_cleaning) finishCleaning(successText); else setStatus({}, m_error);
        return;
    }
    m_privileged.setProperty("successText", successText);
    setStatus(tr("Yönetici onayı bekleniyor…"), m_error);
    m_privileged.start(QStringLiteral("pkexec"), QStringList{helper} + actions);
    emit busyChanged();
}

void ProtectModel::dropCaches()
{
    if (m_privileged.state() != QProcess::NotRunning || m_cleaning) return;
    m_error.clear();
    runPrivileged({QStringLiteral("drop-caches")}, tr("Sistem önbelleği boşaltıldı."));
}

// ---------------------------------------------------------------- cleanup

qint64 ProtectModel::directorySize(const QString &path, const QStringList &excluded)
{
    if (!QFileInfo(path).isDir()) return 0;
    qint64 total = 0;
    QDirIterator it(path, QDir::Files | QDir::Hidden | QDir::System | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next();
        bool skip = false;
        for (const QString &prefix : excluded) if (file.startsWith(prefix + QLatin1Char('/'))) { skip = true; break; }
        if (!skip) total += it.fileInfo().size();
    }
    return total;
}

bool ProtectModel::clearDirectoryContents(const QString &path, const QStringList &excluded)
{
    const QFileInfo root(path);
    if (!root.isDir() || root.isSymLink()) return true;
    bool ok = true;
    const auto children = QDir(path).entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
    for (const QFileInfo &child : children) {
        if (excluded.contains(child.absoluteFilePath())) continue;
        // removeRecursively() removes symbolic links themselves, never their targets.
        if (child.isDir() && !child.isSymLink()) ok = QDir(child.absoluteFilePath()).removeRecursively() && ok;
        else ok = QFile::remove(child.absoluteFilePath()) && ok;
    }
    return ok;
}

void ProtectModel::analyzeCleanup()
{
    if (m_analysis.isRunning() || m_cleaning) return;
    setStatus(tr("Temizlenebilir alan hesaplanıyor…"));
    m_analysis.setFuture(QtConcurrent::run([] {
        const QString home = QDir::homePath();
        const QString cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
        const QString thumbnails = cache + QStringLiteral("/thumbnails");
        const QString trash = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/Trash");
        QVariantList items;
        const auto add = [&items](const QString &key, const QString &label, const QString &detail, qint64 size, bool admin, bool selected) {
            items.append(QVariantMap{{QStringLiteral("key"), key}, {QStringLiteral("label"), label}, {QStringLiteral("detail"), detail},
                                     {QStringLiteral("size"), size}, {QStringLiteral("admin"), admin}, {QStringLiteral("selected"), selected}});
        };
        add(QStringLiteral("cache"), QObject::tr("Uygulama önbelleği"),
            QObject::tr("Uygulamaların yeniden oluşturabileceği geçici veriler. Açık uygulamaları önce kapat."),
            ProtectModel::directorySize(cache, {thumbnails, cache + QStringLiteral("/fidan")}), false, true);
        add(QStringLiteral("thumbnails"), QObject::tr("Küçük resimler"),
            QObject::tr("Dosya yöneticisinin önizleme resimleri; gerektiğinde yeniden oluşturulur."),
            ProtectModel::directorySize(thumbnails), false, true);
        add(QStringLiteral("trash"), QObject::tr("Çöp Kutusu"),
            QObject::tr("Çöpe taşınan dosyalar kalıcı olarak silinir."),
            ProtectModel::directorySize(trash), false, false);
        if (!QStandardPaths::findExecutable(QStringLiteral("flatpak")).isEmpty())
            add(QStringLiteral("flatpak"), QObject::tr("Kullanılmayan Flatpak bileşenleri"),
                QObject::tr("Hiçbir uygulamanın kullanmadığı çalışma zamanları ve eklentiler."), -1, false, true);
        qint64 debs = 0;
        for (const QFileInfo &file : QDir(QStringLiteral("/var/cache/apt/archives")).entryInfoList({QStringLiteral("*.deb")}, QDir::Files))
            debs += file.size();
        add(QStringLiteral("apt"), QObject::tr("Paket indirme önbelleği"),
            QObject::tr("Kurulumdan sonra saklanan .deb dosyaları. Yönetici onayı gerekir."), debs, true, true);
        const qint64 journal = ProtectModel::directorySize(QStringLiteral("/var/log/journal"));
        add(QStringLiteral("journal"), QObject::tr("Sistem günlükleri"),
            QObject::tr("Son 100 MB korunur, daha eski kayıtlar silinir. Yönetici onayı gerekir."),
            QFileInfo(QStringLiteral("/var/log/journal")).isDir() && journal == 0 ? -1 : qMax<qint64>(0, journal - 100LL * 1024 * 1024), true, false);
        qint64 rotated = 0;
        QDirIterator logs(QStringLiteral("/var/log"), QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
        static const QRegularExpression oldLog(QStringLiteral("\\.(gz|xz|old|[0-9]+)$"));
        while (logs.hasNext()) { const QString file = logs.next(); if (oldLog.match(file).hasMatch()) rotated += logs.fileInfo().size(); }
        add(QStringLiteral("oldlogs"), QObject::tr("Eski günlük arşivleri"),
            QObject::tr("Döndürülmüş ve sıkıştırılmış eski günlük dosyaları. Yönetici onayı gerekir."), rotated, true, false);
        Q_UNUSED(home);
        return items;
    }));
    emit busyChanged();
}

void ProtectModel::clean(const QStringList &keys)
{
    if (m_cleaning || m_analysis.isRunning() || keys.isEmpty()) return;
    m_cleaning = true; m_error.clear();
    emit busyChanged();
    m_pendingFlatpak = keys.contains(QStringLiteral("flatpak"));
    m_pendingPrivileged.clear();
    if (keys.contains(QStringLiteral("apt"))) m_pendingPrivileged << QStringLiteral("apt-clean");
    if (keys.contains(QStringLiteral("journal"))) m_pendingPrivileged << QStringLiteral("journal-vacuum");
    if (keys.contains(QStringLiteral("oldlogs"))) m_pendingPrivileged << QStringLiteral("old-logs");
    setStatus(tr("Temizleniyor…"));
    const bool cache = keys.contains(QStringLiteral("cache"));
    const bool thumbnails = keys.contains(QStringLiteral("thumbnails"));
    const bool trash = keys.contains(QStringLiteral("trash"));
    m_userClean.setFuture(QtConcurrent::run([cache, thumbnails, trash] {
        const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
        const QString thumbDir = cacheDir + QStringLiteral("/thumbnails");
        const QString trashDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/Trash");
        bool ok = true;
        // The home cache must stay a real directory inside the home folder.
        if (cache && ProtectModel::insideHome(cacheDir))
            ok = ProtectModel::clearDirectoryContents(cacheDir, {thumbDir, cacheDir + QStringLiteral("/fidan")}) && ok;
        if (thumbnails && ProtectModel::insideHome(thumbDir)) ok = ProtectModel::clearDirectoryContents(thumbDir) && ok;
        if (trash && ProtectModel::insideHome(trashDir)) {
            for (const QString &part : {QStringLiteral("/files"), QStringLiteral("/info"), QStringLiteral("/expunged")})
                ok = ProtectModel::clearDirectoryContents(trashDir + part) && ok;
        }
        return ok;
    }));
}

void ProtectModel::finishCleaning(const QString &text)
{
    m_cleaning = false;
    setStatus(text, m_error);
    emit busyChanged();
    refreshDisk();
    analyzeCleanup();
}

void ProtectModel::refreshDisk()
{
    const QStorageInfo storage(QDir::homePath());
    m_diskTotal = storage.bytesTotal();
    m_diskFree = storage.bytesAvailable();
    emit diskChanged();
}

// ---------------------------------------------------------------- large files

void ProtectModel::scanLargeFiles(int minimumMiB, const QUrl &directory)
{
    if (m_largeScan.isRunning()) return;
    const QFileInfo location(directory.isEmpty() ? QDir::homePath() : directory.toLocalFile());
    if (!location.isDir() || !location.isReadable()) {
        setStatus({}, tr("Tarama için okunabilir bir yerel klasör seç."));
        return;
    }
    const QString root = location.canonicalFilePath();
    m_cancelScan = std::make_shared<std::atomic_bool>(false);
    m_scannedFiles = 0;
    const qint64 minimum = qMax(1, minimumMiB) * 1024LL * 1024LL;
    auto cancel = m_cancelScan;
    auto *counter = &m_scannedFiles;
    setStatus(tr("%1 taranıyor…").arg(root));
    m_largeScan.setFuture(QtConcurrent::run([root, minimum, cancel, counter] {
        const QString home = QDir::homePath();
        // Flatpak's object store is managed by Flatpak; deleting from it breaks apps.
        const QStringList excluded{home + QStringLiteral("/.local/share/flatpak"),
                                   QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/Trash")};
        struct Found { QString path; qint64 size; QDateTime modified; QString suffix; };
        QList<Found> found;
        QStringList pending{root};
        while (!pending.isEmpty() && !cancel->load()) {
            const QString folder = pending.takeLast();
            if (std::any_of(excluded.cbegin(), excluded.cend(), [&folder](const QString &path) {
                    return folder == path || folder.startsWith(path + '/'); })) continue;
            QDirIterator files(folder, QDir::Files | QDir::Dirs | QDir::Hidden | QDir::NoSymLinks | QDir::NoDotAndDotDot | QDir::Readable);
            while (files.hasNext() && !cancel->load()) {
                const QFileInfo info = files.nextFileInfo();
                if (info.isDir()) { pending.append(info.filePath()); continue; }
                counter->fetch_add(1);
                if (info.size() >= minimum) found.append({info.filePath(), info.size(), info.lastModified(), info.suffix()});
            }
        }
        std::sort(found.begin(), found.end(), [](const Found &a, const Found &b) { return a.size > b.size; });
        QVariantList result;
        for (int i = 0; i < found.size() && i < 300; ++i) {
            const auto &file = found.at(i);
            const QFileInfo info(file.path);
            QString folder = info.absolutePath();
            if (folder == home || folder.startsWith(home + '/')) folder.replace(0, home.size(), QStringLiteral("~"));
            result.append(QVariantMap{{QStringLiteral("path"), file.path}, {QStringLiteral("name"), info.fileName()},
                                      {QStringLiteral("folder"), folder}, {QStringLiteral("size"), file.size},
                                      {QStringLiteral("modified"), QLocale().toString(file.modified.date(), QLocale::ShortFormat)},
                                      {QStringLiteral("kind"), fileKind(file.suffix)}, {QStringLiteral("canTrash"), insideHome(file.path)}});
        }
        return result;
    }));
    m_scanTick.start();
    emit busyChanged();
}

void ProtectModel::cancelLargeFileScan() { m_cancelScan->store(true); }

bool ProtectModel::trashFile(const QString &path)
{
    const QFileInfo info(path);
    if (!info.isFile() || info.isSymLink() || !insideHome(path)) {
        setStatus({}, tr("Yalnızca ev klasöründeki dosyalar çöpe taşınabilir."));
        return false;
    }
    if (!QFile::moveToTrash(path)) { setStatus({}, tr("%1 çöpe taşınamadı.").arg(info.fileName())); return false; }
    for (int i = 0; i < m_largeFiles.size(); ++i)
        if (m_largeFiles.at(i).toMap().value(QStringLiteral("path")).toString() == path) { m_largeFiles.removeAt(i); break; }
    emit largeFilesChanged();
    refreshDisk();
    setStatus(tr("%1 çöpe taşındı. Alanı geri kazanmak için Çöp Kutusu'nu boşalt.").arg(info.fileName()));
    return true;
}

bool ProtectModel::revealFile(const QString &path)
{
    const QString folder = QFileInfo(path).absolutePath();
    return startDesktopProcess(QStringLiteral("fidan-files"), {folder})
        || startDesktopProcess(QStringLiteral("pcmanfm-qt"), {folder});
}

// ---------------------------------------------------------------- protection

void ProtectModel::checkProtection()
{
    if (m_checkingProtection) return;
    m_checkingProtection = true;
    emit busyChanged();
    setStatus(tr("Koruma durumu denetleniyor…"));
    m_protection.setFuture(QtConcurrent::run([] {
        QVariantList checks;

        // 1. Kernel hardening (data/sysctl/90-fidan-hardening.conf).
        const QList<QPair<QString, int>> kernel{
            {QStringLiteral("kernel.kptr_restrict"), 1}, {QStringLiteral("kernel.dmesg_restrict"), 1},
            {QStringLiteral("kernel.yama.ptrace_scope"), 1}, {QStringLiteral("kernel.unprivileged_bpf_disabled"), 1},
            {QStringLiteral("fs.protected_symlinks"), 1}, {QStringLiteral("fs.protected_hardlinks"), 1},
            {QStringLiteral("fs.protected_regular"), 1}, {QStringLiteral("fs.suid_dumpable"), 0}};
        QStringList weak; int strong = 0;
        for (const auto &[name, minimum] : kernel) {
            const int value = readSysctl(name);
            const bool ok = minimum == 0 ? value == 0 : value >= minimum;
            if (ok) ++strong; else weak << QStringLiteral("%1 = %2").arg(name, value < 0 ? QStringLiteral("?") : QString::number(value));
        }
        checks.append(check(QStringLiteral("kernel"), QObject::tr("Çekirdek sertleştirme"),
                            weak.isEmpty() ? QStringLiteral("ok") : QStringLiteral("warn"),
                            QObject::tr("%1/%2 çekirdek koruması etkin.").arg(strong).arg(kernel.size()), weak));

        // 2. Launchers and programs that arrived from outside.
        QStringList risky;
        const QStringList places{QStandardPaths::writableLocation(QStandardPaths::DesktopLocation),
                                 QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)};
        for (const QString &place : places) {
            if (place.isEmpty()) continue;
            QDirIterator it(place, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
            int seen = 0;
            while (it.hasNext() && ++seen < 20000) {
                const QString path = it.next();
                const QFileInfo info = it.fileInfo();
                if (info.suffix().compare(QStringLiteral("desktop"), Qt::CaseInsensitive) == 0) {
                    if (info.isExecutable() && !isTrustedDesktopLauncher(info)) risky << QObject::tr("Güvenilmeyen başlatıcı: %1").arg(path);
                } else if (isExecutableProgram(info)) risky << QObject::tr("Çalıştırılabilir dosya: %1").arg(path);
            }
        }
        checks.append(check(QStringLiteral("downloads"), QObject::tr("İndirilen programlar ve başlatıcılar"),
                            risky.isEmpty() ? QStringLiteral("ok") : QStringLiteral("warn"),
                            risky.isEmpty() ? QObject::tr("Masaüstü ve İndirilenler'de çalıştırılabilir yabancı dosya yok.")
                                            : QObject::tr("%1 dosya çalıştırılmadan önce incelenmeli. Güvenmediğin dosyaları çalıştırma.").arg(risky.size()),
                            risky.mid(0, 50)));

        // 3. Autostart entries: a common place for unwanted programs to persist.
        QStringList autostart;
        const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        for (const QFileInfo &file : QDir(config + QStringLiteral("/autostart")).entryInfoList({QStringLiteral("*.desktop")}, QDir::Files))
            autostart << file.fileName();
        for (const QFileInfo &file : QDir(config + QStringLiteral("/systemd/user")).entryInfoList({QStringLiteral("*.service"), QStringLiteral("*.timer")}, QDir::Files))
            autostart << QObject::tr("systemd: %1").arg(file.fileName());
        checks.append(check(QStringLiteral("autostart"), QObject::tr("Oturumla başlayan programlar"), QStringLiteral("info"),
                            autostart.isEmpty() ? QObject::tr("Kullanıcı tarafından eklenmiş otomatik başlatma yok.")
                                                : QObject::tr("%1 öge oturum açılınca çalışıyor. Tanımadıklarını kaldır.").arg(autostart.size()),
                            autostart));

        // 4. Flatpak sandbox permissions.
        QStringList broad;
        const QString list = runQuiet(QStringLiteral("flatpak"), {QStringLiteral("list"), QStringLiteral("--app"), QStringLiteral("--columns=application")});
        for (const QString &id : list.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QString permissions = runQuiet(QStringLiteral("flatpak"), {QStringLiteral("info"), QStringLiteral("--show-permissions"), id.trimmed()});
            QStringList reasons;
            for (const QString &line : permissions.split(QLatin1Char('\n'))) {
                if (line.startsWith(QStringLiteral("filesystems="))) {
                    const QStringList fs = line.mid(12).split(QLatin1Char(';'), Qt::SkipEmptyParts);
                    if (fs.contains(QStringLiteral("host")) || fs.contains(QStringLiteral("host:rw"))) reasons << QObject::tr("tüm dosya sistemi");
                    else if (fs.contains(QStringLiteral("home")) || fs.contains(QStringLiteral("home:rw"))) reasons << QObject::tr("tüm ev klasörü");
                } else if (line.startsWith(QStringLiteral("devices=")) && line.contains(QStringLiteral("all"))) reasons << QObject::tr("tüm cihazlar");
            }
            if (!reasons.isEmpty()) broad << QStringLiteral("%1 — %2").arg(id.trimmed(), reasons.join(QStringLiteral(", ")));
        }
        if (!list.isEmpty())
            checks.append(check(QStringLiteral("flatpak"), QObject::tr("Uygulama izinleri (Flatpak)"),
                                broad.isEmpty() ? QStringLiteral("ok") : QStringLiteral("info"),
                                broad.isEmpty() ? QObject::tr("Kurulu Flatpak uygulamaları dar izinlerle çalışıyor.")
                                                : QObject::tr("%1 uygulama geniş erişime sahip. Gerekmiyorsa Flatseal ile kısıtla.").arg(broad.size()),
                                broad, QStringLiteral("flatseal")));

        // 5. Updates.
        const QString updates = runQuiet(QStringLiteral("systemctl"), {QStringLiteral("is-enabled"), QStringLiteral("fidan-auto-update.timer")});
        checks.append(check(QStringLiteral("updates"), QObject::tr("Otomatik güvenlik güncellemeleri"),
                            updates == QStringLiteral("enabled") ? QStringLiteral("ok") : QStringLiteral("warn"),
                            updates == QStringLiteral("enabled") ? QObject::tr("PiOS güncellemeleri 6 saatte bir denetleniyor.")
                                                                 : QObject::tr("Otomatik güncellemeler kapalı. Ayarlar → Sistem'den açabilirsin."),
                            {}, QStringLiteral("settings")));

        // 6. Remote access.
        const QString ssh = runQuiet(QStringLiteral("systemctl"), {QStringLiteral("is-active"), QStringLiteral("ssh")});
        checks.append(check(QStringLiteral("ssh"), QObject::tr("Uzaktan erişim (SSH)"),
                            ssh == QStringLiteral("active") ? QStringLiteral("warn") : QStringLiteral("ok"),
                            ssh == QStringLiteral("active") ? QObject::tr("SSH açık. Kullanmıyorsan Ayarlar'dan kapat; açıksa güçlü parola kullan.")
                                                            : QObject::tr("SSH kapalı; ağdan oturum açılamaz."),
                            {}, QStringLiteral("settings")));

        // 7. Firewall.
        const bool ufw = QFile::exists(QStringLiteral("/usr/sbin/ufw"));
        const bool enabled = ufw && readText(QStringLiteral("/etc/ufw/ufw.conf")).contains(QRegularExpression(QStringLiteral("(?m)^ENABLED=yes")));
        checks.append(check(QStringLiteral("firewall"), QObject::tr("Güvenlik duvarı"),
                            enabled ? QStringLiteral("ok") : QStringLiteral("info"),
                            enabled ? QObject::tr("UFW güvenlik duvarı etkin.")
                                    : ufw ? QObject::tr("UFW kurulu ama kapalı. Gufw ile açabilirsin.")
                                          : QObject::tr("Güvenlik duvarı kurulu değil. PiOS varsayılan olarak dışa açık servis çalıştırmaz; istersen Mağaza'dan Gufw kur."),
                            {}, QStringLiteral("store")));

        // 8. Virus scanning (planned).
        checks.append(check(QStringLiteral("antivirus"), QObject::tr("Virüs taraması"), QStringLiteral("info"),
                            QObject::tr("PiProtect virüs taraması yakında geliyor.")));
        return checks;
    }));
    emit busyChanged();
}

bool ProtectModel::openTool(const QString &tool)
{
    if (tool == QStringLiteral("store")) return startDesktopProcess(QStringLiteral("fidan-store"));
    if (tool == QStringLiteral("settings")) return startDesktopProcess(QStringLiteral("fidan-settings"));
    if (tool == QStringLiteral("privacy")) return startDesktopProcess(QStringLiteral("fidan-settings"), {"--page", "Privacy"});
    if (tool == QStringLiteral("taskmanager")) return startDesktopProcess(QStringLiteral("fidan-task-manager"));
    if (tool == QStringLiteral("flatseal")) {
        if (!runQuiet(QStringLiteral("flatpak"), {QStringLiteral("info"), QStringLiteral("com.github.tchx84.Flatseal")}).isEmpty())
            return startDesktopProcess(QStringLiteral("flatpak"), {QStringLiteral("run"), QStringLiteral("com.github.tchx84.Flatseal")});
        return startDesktopProcess(QStringLiteral("fidan-store"));
    }
    return false;
}
