// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QFutureWatcher>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantList>
#include <QUrl>
#include <atomic>
#include <memory>

// PiProtect backend: memory overview, storage cleanup, large-file finder and
// read-only protection checks. Every destructive action is limited to the
// user's own files, or goes through a fixed-action helper behind PolicyKit.
class ProtectModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qint64 memoryTotal READ memoryTotal NOTIFY memoryChanged)
    Q_PROPERTY(qint64 memoryAvailable READ memoryAvailable NOTIFY memoryChanged)
    Q_PROPERTY(qint64 memoryCached READ memoryCached NOTIFY memoryChanged)
    Q_PROPERTY(qint64 swapTotal READ swapTotal NOTIFY memoryChanged)
    Q_PROPERTY(qint64 swapUsed READ swapUsed NOTIFY memoryChanged)
    Q_PROPERTY(QVariantList memoryProcesses READ memoryProcesses NOTIFY memoryChanged)
    Q_PROPERTY(qint64 diskTotal READ diskTotal NOTIFY diskChanged)
    Q_PROPERTY(qint64 diskFree READ diskFree NOTIFY diskChanged)
    Q_PROPERTY(QVariantList cleanupItems READ cleanupItems NOTIFY cleanupChanged)
    Q_PROPERTY(bool analyzing READ analyzing NOTIFY busyChanged)
    Q_PROPERTY(bool cleaning READ cleaning NOTIFY busyChanged)
    Q_PROPERTY(QVariantList largeFiles READ largeFiles NOTIFY largeFilesChanged)
    Q_PROPERTY(bool scanningLargeFiles READ scanningLargeFiles NOTIFY busyChanged)
    Q_PROPERTY(int scannedFiles READ scannedFiles NOTIFY scanProgressChanged)
    Q_PROPERTY(QVariantList protectionChecks READ protectionChecks NOTIFY protectionChanged)
    Q_PROPERTY(bool checkingProtection READ checkingProtection NOTIFY busyChanged)
    Q_PROPERTY(int protectionScore READ protectionScore NOTIFY protectionChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY statusChanged)
public:
    explicit ProtectModel(QObject *parent = nullptr);
    ~ProtectModel() override;

    qint64 memoryTotal() const { return m_memTotal; }
    qint64 memoryAvailable() const { return m_memAvailable; }
    qint64 memoryCached() const { return m_memCached; }
    qint64 swapTotal() const { return m_swapTotal; }
    qint64 swapUsed() const { return m_swapUsed; }
    QVariantList memoryProcesses() const { return m_processes; }
    qint64 diskTotal() const { return m_diskTotal; }
    qint64 diskFree() const { return m_diskFree; }
    QVariantList cleanupItems() const { return m_cleanupItems; }
    bool analyzing() const { return m_analysis.isRunning(); }
    bool cleaning() const { return m_cleaning; }
    QVariantList largeFiles() const { return m_largeFiles; }
    bool scanningLargeFiles() const { return m_largeScan.isRunning(); }
    int scannedFiles() const { return m_scannedFiles.load(); }
    QVariantList protectionChecks() const { return m_checks; }
    // True until the results are stored, not just until the worker returns.
    bool checkingProtection() const { return m_checkingProtection; }
    int protectionScore() const;
    QString statusText() const { return m_status; }
    QString errorText() const { return m_error; }

    Q_INVOKABLE void refreshMemory();
    Q_INVOKABLE bool endProcess(int pid);
    Q_INVOKABLE void dropCaches();
    Q_INVOKABLE void analyzeCleanup();
    Q_INVOKABLE void clean(const QStringList &keys);
    Q_INVOKABLE void scanLargeFiles(int minimumMiB, const QUrl &directory = {});
    Q_INVOKABLE void cancelLargeFileScan();
    Q_INVOKABLE bool trashFile(const QString &path);
    Q_INVOKABLE bool revealFile(const QString &path);
    Q_INVOKABLE void checkProtection();
    Q_INVOKABLE bool openTool(const QString &tool);
    Q_INVOKABLE QString formatSize(qint64 bytes) const;

    // Exposed for tests.
    static qint64 directorySize(const QString &path, const QStringList &excluded = {});
    static bool clearDirectoryContents(const QString &path, const QStringList &excluded = {});
    static bool insideHome(const QString &path);

signals:
    void memoryChanged();
    void diskChanged();
    void cleanupChanged();
    void largeFilesChanged();
    void scanProgressChanged();
    void protectionChanged();
    void busyChanged();
    void statusChanged();

private:
    void setStatus(const QString &status, const QString &error = {});
    void refreshDisk();
    void runPrivileged(const QStringList &actions, const QString &successText);
    void finishCleaning(const QString &text);
    QString helperPath() const;

    qint64 m_memTotal = 0, m_memAvailable = 0, m_memCached = 0, m_swapTotal = 0, m_swapUsed = 0;
    qint64 m_diskTotal = 0, m_diskFree = 0;
    QVariantList m_processes, m_cleanupItems, m_largeFiles, m_checks;
    QFutureWatcher<QVariantList> m_analysis, m_largeScan, m_protection;
    bool m_checkingProtection = false;
    QFutureWatcher<bool> m_userClean;
    QProcess m_privileged, m_flatpak;
    QTimer m_scanTick;
    QStringList m_pendingPrivileged;
    bool m_pendingFlatpak = false;
    bool m_cleaning = false;
    std::shared_ptr<std::atomic_bool> m_cancelScan = std::make_shared<std::atomic_bool>(false);
    std::atomic_int m_scannedFiles{0};
    QString m_status, m_error;
};
