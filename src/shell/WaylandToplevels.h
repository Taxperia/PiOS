// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QObject>
#include <QVariantList>

struct wl_display;
struct wl_registry;
struct wl_seat;
struct zwlr_foreign_toplevel_manager_v1;
struct zwlr_foreign_toplevel_handle_v1;

class WaylandToplevels final : public QObject
{
    Q_OBJECT

public:
    explicit WaylandToplevels(QObject *parent = nullptr);
    ~WaylandToplevels() override;
    bool covered() const { return m_covered; }
    QVariantList windows() const { return m_windowList; }
    bool activate(uint id);
    bool close(uint id);

signals:
    void coveredChanged();
    void windowsChanged();

private:
    struct State { unsigned pending = 0; unsigned committed = 0; uint id = 0; QString appId; QString title; };
    void watch(zwlr_foreign_toplevel_handle_v1 *window);
    void updateCovered();

    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    wl_seat *m_seat = nullptr;
    zwlr_foreign_toplevel_manager_v1 *m_manager = nullptr;
    QHash<zwlr_foreign_toplevel_handle_v1 *, State> m_windows;
    bool m_covered = false;
    uint m_nextId = 0;
    QVariantList m_windowList;
};
