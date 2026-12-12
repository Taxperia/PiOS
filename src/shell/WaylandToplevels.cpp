// SPDX-License-Identifier: GPL-3.0-or-later
#include "WaylandToplevels.h"
#include "foreign-toplevel-client.h"

#include <QSocketNotifier>
#include <algorithm>
#include <cstring>
#include <utility>

namespace {
constexpr unsigned Active = 1 << ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED;
constexpr unsigned Covered = (1 << ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_MAXIMIZED)
    | (1 << ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_FULLSCREEN);
constexpr unsigned Minimized = 1 << ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_MINIMIZED;
}

WaylandToplevels::WaylandToplevels(QObject *parent) : QObject(parent)
{
    m_display = wl_display_connect(nullptr);
    if (!m_display) return;

    static const wl_registry_listener registryListener{
        [](void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
            auto *self = static_cast<WaylandToplevels *>(data);
            if (!self->m_seat && std::strcmp(interface, wl_seat_interface.name) == 0) {
                self->m_seat = static_cast<wl_seat *>(wl_registry_bind(registry, name, &wl_seat_interface, 1));
                static const wl_seat_listener seatListener{[](void *, wl_seat *, uint32_t) {}, nullptr};
                wl_seat_add_listener(self->m_seat, &seatListener, self);
            }
            if (self->m_manager || std::strcmp(interface, zwlr_foreign_toplevel_manager_v1_interface.name) != 0) return;
            self->m_manager = static_cast<zwlr_foreign_toplevel_manager_v1 *>(wl_registry_bind(
                registry, name, &zwlr_foreign_toplevel_manager_v1_interface, std::min(version, 2u)));
            static const zwlr_foreign_toplevel_manager_v1_listener managerListener{
                [](void *data, zwlr_foreign_toplevel_manager_v1 *, zwlr_foreign_toplevel_handle_v1 *window) {
                    static_cast<WaylandToplevels *>(data)->watch(window);
                },
                [](void *data, zwlr_foreign_toplevel_manager_v1 *manager) {
                    auto *self = static_cast<WaylandToplevels *>(data);
                    zwlr_foreign_toplevel_manager_v1_destroy(manager);
                    self->m_manager = nullptr;
                }
            };
            zwlr_foreign_toplevel_manager_v1_add_listener(self->m_manager, &managerListener, self);
        },
        [](void *, wl_registry *, uint32_t) {}
    };
    m_registry = wl_display_get_registry(m_display);
    wl_registry_add_listener(m_registry, &registryListener, this);
    wl_display_flush(m_display);
    auto *notifier = new QSocketNotifier(wl_display_get_fd(m_display), QSocketNotifier::Read, this);
    connect(notifier, &QSocketNotifier::activated, this, [this, notifier] {
        if (wl_display_dispatch(m_display) < 0) {
            notifier->setEnabled(false);
            for (auto *window : m_windows.keys()) wl_proxy_destroy(reinterpret_cast<wl_proxy *>(window));
            m_windows.clear();
        } else {
            wl_display_flush(m_display);
        }
        updateCovered();
    });
}

WaylandToplevels::~WaylandToplevels()
{
    if (!m_display) return;
    for (auto *window : m_windows.keys()) wl_proxy_destroy(reinterpret_cast<wl_proxy *>(window));
    if (m_manager) zwlr_foreign_toplevel_manager_v1_destroy(m_manager);
    if (m_seat) wl_seat_destroy(m_seat);
    wl_registry_destroy(m_registry);
    wl_display_disconnect(m_display);
}

void WaylandToplevels::watch(zwlr_foreign_toplevel_handle_v1 *window)
{
    m_windows.insert(window, State{0, 0, ++m_nextId, {}, {}});
    static const zwlr_foreign_toplevel_handle_v1_listener listener{
        [](void *data, zwlr_foreign_toplevel_handle_v1 *window, const char *title) {
            static_cast<WaylandToplevels *>(data)->m_windows[window].title = QString::fromUtf8(title);
        },
        [](void *data, zwlr_foreign_toplevel_handle_v1 *window, const char *appId) {
            static_cast<WaylandToplevels *>(data)->m_windows[window].appId = QString::fromUtf8(appId);
        },
        [](void *, zwlr_foreign_toplevel_handle_v1 *, wl_output *) {},
        [](void *, zwlr_foreign_toplevel_handle_v1 *, wl_output *) {},
        [](void *data, zwlr_foreign_toplevel_handle_v1 *window, wl_array *values) {
            unsigned flags = 0;
            const auto *states = static_cast<const uint32_t *>(values->data);
            for (size_t i = 0; i < values->size / sizeof(uint32_t); ++i) {
                if (states[i] <= ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_FULLSCREEN) flags |= 1u << states[i];
            }
            static_cast<WaylandToplevels *>(data)->m_windows[window].pending = flags;
        },
        [](void *data, zwlr_foreign_toplevel_handle_v1 *window) {
            auto &state = static_cast<WaylandToplevels *>(data)->m_windows[window];
            state.committed = state.pending;
        },
        [](void *data, zwlr_foreign_toplevel_handle_v1 *window) {
            static_cast<WaylandToplevels *>(data)->m_windows.remove(window);
            zwlr_foreign_toplevel_handle_v1_destroy(window);
        },
        nullptr // The parent event was added in version 3.
    };
    zwlr_foreign_toplevel_handle_v1_add_listener(window, &listener, this);
}

void WaylandToplevels::updateCovered()
{
    QVariantList windows;
    for (const auto &state : std::as_const(m_windows)) {
        if (state.appId.isEmpty() && state.title.isEmpty()) continue;
        windows.append(QVariantMap{{"id", state.id}, {"appId", state.appId}, {"title", state.title},
                                  {"active", bool(state.committed & Active)}});
    }
    std::sort(windows.begin(), windows.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value("id").toUInt() < b.toMap().value("id").toUInt();
    });
    if (windows != m_windowList) {
        m_windowList = std::move(windows);
        emit windowsChanged();
    }
    const bool covered = std::any_of(m_windows.cbegin(), m_windows.cend(), [](const State &value) {
        return (value.committed & Active) && (value.committed & Covered) && !(value.committed & Minimized);
    });
    if (covered == m_covered) return;
    m_covered = covered;
    emit coveredChanged();
}

bool WaylandToplevels::activate(uint id)
{
    if (!m_seat) return false;
    for (auto window = m_windows.cbegin(); window != m_windows.cend(); ++window) {
        if (window.value().id != id) continue;
        zwlr_foreign_toplevel_handle_v1_activate(window.key(), m_seat);
        return wl_display_flush(m_display) >= 0;
    }
    return false;
}

bool WaylandToplevels::close(uint id)
{
    for (auto window = m_windows.cbegin(); window != m_windows.cend(); ++window) {
        if (window.value().id != id) continue;
        zwlr_foreign_toplevel_handle_v1_close(window.key());
        return wl_display_flush(m_display) >= 0;
    }
    return false;
}
