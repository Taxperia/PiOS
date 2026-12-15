// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QVariantList>

class WaylandToplevels;

class LayerShellBridge final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool dockAutoHide READ dockAutoHide NOTIFY dockAutoHideChanged)
    Q_PROPERTY(QVariantList windows READ windows NOTIFY windowsChanged)

public:
    explicit LayerShellBridge(bool enabled, QObject *parent = nullptr);
    bool available() const;
    bool dockAutoHide() const;
    QVariantList windows() const;
    Q_INVOKABLE bool activateWindow(uint id);
    Q_INVOKABLE bool closeWindow(uint id);

    Q_INVOKABLE void configure(QObject *windowObject, const QString &role);
    Q_INVOKABLE void positionDock(QObject *windowObject, const QString &position, bool autoHide);
    Q_INVOKABLE void setDockHitArea(QObject *windowObject, const QString &position, bool autoHide, bool revealed, int span);
    Q_INVOKABLE void positionPanel(QObject *windowObject, const QString &position);
    Q_INVOKABLE void positionPanelFlyout(QObject *windowObject, const QString &position);
    Q_INVOKABLE void positionTaskFlyout(QObject *windowObject, const QString &position, double anchor, int panelHeight);

signals:
    void dockAutoHideChanged();
    void windowsChanged();

private:
    bool m_enabled = false;
    WaylandToplevels *m_toplevels = nullptr;
};

