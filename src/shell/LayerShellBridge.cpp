// SPDX-License-Identifier: GPL-3.0-or-later
#include "LayerShellBridge.h"

#include <QMargins>
#include <QRegion>
#include <QScreen>
#include <QWindow>

#include <initializer_list>

#ifdef FIDAN_HAS_LAYER_SHELL
#include "WaylandToplevels.h"
#include <LayerShellQt/Window>
#endif

LayerShellBridge::LayerShellBridge(bool enabled, QObject *parent)
    : QObject(parent)
    , m_enabled(enabled)
{
#ifdef FIDAN_HAS_LAYER_SHELL
    if (m_enabled) {
        m_toplevels = new WaylandToplevels(this);
        connect(m_toplevels, &WaylandToplevels::coveredChanged, this, &LayerShellBridge::dockAutoHideChanged);
        connect(m_toplevels, &WaylandToplevels::windowsChanged, this, &LayerShellBridge::windowsChanged);
    }
#endif
}

QVariantList LayerShellBridge::windows() const
{
#ifdef FIDAN_HAS_LAYER_SHELL
    if (m_toplevels) return m_toplevels->windows();
#endif
    return {};
}

bool LayerShellBridge::activateWindow(uint id)
{
#ifdef FIDAN_HAS_LAYER_SHELL
    return m_toplevels && m_toplevels->activate(id);
#else
    Q_UNUSED(id)
    return false;
#endif
}

bool LayerShellBridge::closeWindow(uint id)
{
#ifdef FIDAN_HAS_LAYER_SHELL
    return m_toplevels && m_toplevels->close(id);
#else
    Q_UNUSED(id)
    return false;
#endif
}

bool LayerShellBridge::dockAutoHide() const
{
#ifdef FIDAN_HAS_LAYER_SHELL
    return m_toplevels && m_toplevels->covered();
#else
    return false;
#endif
}

bool LayerShellBridge::available() const
{
#ifdef FIDAN_HAS_LAYER_SHELL
    return m_enabled;
#else
    return false;
#endif
}

void LayerShellBridge::configure(QObject *windowObject, const QString &role)
{
    QWindow *window = qobject_cast<QWindow *>(windowObject);
    if (!window) {
        return;
    }

    if (!available()) {
        window->setFlags(window->flags() | Qt::FramelessWindowHint);
        return;
    }

#ifdef FIDAN_HAS_LAYER_SHELL
    using LayerWindow = LayerShellQt::Window;
    const auto anchors = [](std::initializer_list<LayerWindow::Anchor> values) {
        LayerWindow::Anchors result;
        for (const LayerWindow::Anchor value : values) {
            result.setFlag(value);
        }
        return result;
    };

    LayerWindow *surface = LayerWindow::get(window);
    surface->setScope(QStringLiteral("fidan-") + role);
    surface->setKeyboardInteractivity(LayerWindow::KeyboardInteractivityNone);

    if (role == QStringLiteral("startup")) {
        surface->setLayer(LayerWindow::LayerOverlay);
        surface->setAnchors(anchors({LayerWindow::AnchorTop, LayerWindow::AnchorBottom,
            LayerWindow::AnchorLeft, LayerWindow::AnchorRight}));
        surface->setExclusiveZone(-1);
        surface->setKeyboardInteractivity(LayerWindow::KeyboardInteractivityExclusive);
    } else if (role == QStringLiteral("background")) {
        surface->setLayer(LayerWindow::LayerBackground);
        surface->setAnchors(anchors({LayerWindow::AnchorTop, LayerWindow::AnchorBottom,
                                     LayerWindow::AnchorLeft, LayerWindow::AnchorRight}));
        surface->setExclusiveZone(-1);
        surface->setKeyboardInteractivity(LayerWindow::KeyboardInteractivityOnDemand);
    } else if (role == QStringLiteral("panel")) {
        surface->setLayer(LayerWindow::LayerTop);
        surface->setAnchors(anchors({LayerWindow::AnchorTop, LayerWindow::AnchorLeft,
                                     LayerWindow::AnchorRight}));
        surface->setExclusiveZone(window->height());
        connect(window, &QWindow::heightChanged, surface, [surface](int height) { surface->setExclusiveZone(height); });
    } else if (role == QStringLiteral("dock")) {
        positionDock(window, "left", false);
    } else if (role == QStringLiteral("quick-settings") || role == QStringLiteral("panel-flyout") || role == QStringLiteral("notification-center")) {
        surface->setLayer(LayerWindow::LayerOverlay);
        positionPanelFlyout(window, "top");
        surface->setKeyboardInteractivity(LayerWindow::KeyboardInteractivityOnDemand);
    } else if (role == QStringLiteral("screenshot")) {
        surface->setLayer(LayerWindow::LayerOverlay);
        surface->setAnchors(anchors({LayerWindow::AnchorBottom}));
        surface->setMargins(QMargins(0, 0, 0, 44));
        surface->setExclusiveZone(0);
        surface->setKeyboardInteractivity(LayerWindow::KeyboardInteractivityExclusive);
    } else if (role == QStringLiteral("volume-osd")) {
        surface->setLayer(LayerWindow::LayerOverlay);
        surface->setAnchors(anchors({LayerWindow::AnchorBottom}));
        surface->setMargins(QMargins(0, 0, 0, 44));
        surface->setExclusiveZone(0);
    } else if (role == QStringLiteral("notification")) {
        surface->setLayer(LayerWindow::LayerOverlay);
        surface->setAnchors(anchors({LayerWindow::AnchorBottom, LayerWindow::AnchorRight}));
        surface->setMargins(QMargins(0, 0, 18, 18));
        surface->setExclusiveZone(0);
    } else if (role == QStringLiteral("launcher") || role == QStringLiteral("welcome")) {
        surface->setLayer(LayerWindow::LayerOverlay);
        surface->setAnchors(LayerWindow::Anchors{});
        surface->setExclusiveZone(0);
        surface->setKeyboardInteractivity(LayerWindow::KeyboardInteractivityExclusive);
    }
#else
    Q_UNUSED(role)
#endif
}

void LayerShellBridge::positionPanel(QObject *object, const QString &position)
{
    auto *window = qobject_cast<QWindow *>(object); if (!window || !available()) return;
#ifdef FIDAN_HAS_LAYER_SHELL
    using LayerWindow = LayerShellQt::Window;
    auto *surface = LayerWindow::get(window);
    surface->setAnchors(LayerWindow::Anchors(LayerWindow::AnchorLeft) | LayerWindow::AnchorRight
        | (position == "bottom" ? LayerWindow::AnchorBottom : LayerWindow::AnchorTop));
    surface->setExclusiveZone(window->height());
#else
    Q_UNUSED(position)
#endif
}

void LayerShellBridge::positionPanelFlyout(QObject *object, const QString &position)
{
    auto *window = qobject_cast<QWindow *>(object); if (!window || !available()) return;
#ifdef FIDAN_HAS_LAYER_SHELL
    using LayerWindow = LayerShellQt::Window;
    auto *surface = LayerWindow::get(window);
    const bool bottom = position == "bottom";
    surface->setAnchors(LayerWindow::Anchors(LayerWindow::AnchorRight)
        | (bottom ? LayerWindow::AnchorBottom : LayerWindow::AnchorTop));
    surface->setMargins(bottom ? QMargins(0, 0, 12, 4) : QMargins(0, 4, 12, 0));
    // Zero follows the work area, which already excludes the panel itself.
    surface->setExclusiveZone(0);
#else
    Q_UNUSED(position)
#endif
}

void LayerShellBridge::positionTaskFlyout(QObject *object, const QString &position, double anchor, int panelHeight)
{
    auto *window = qobject_cast<QWindow *>(object);
    if (!window || !available() || !window->screen()) return;
#ifdef FIDAN_HAS_LAYER_SHELL
    using LayerWindow = LayerShellQt::Window;
    auto *surface = LayerWindow::get(window);
    const bool bottom = position == "bottom";
    const int availableWidth = window->screen()->geometry().width();
    const int x = qBound(8, qRound(availableWidth * anchor - window->width() / 2.0),
                         qMax(8, availableWidth - window->width() - 8));
    surface->setAnchors(LayerWindow::Anchors(LayerWindow::AnchorLeft)
        | (bottom ? LayerWindow::AnchorBottom : LayerWindow::AnchorTop));
    const int inset = panelHeight + 2;
    surface->setMargins(bottom ? QMargins(x, 0, 0, inset) : QMargins(x, inset, 0, 0));
    surface->setExclusiveZone(-1);
#else
    Q_UNUSED(position)
    Q_UNUSED(anchor)
    Q_UNUSED(panelHeight)
#endif
}

void LayerShellBridge::positionDock(QObject *object, const QString &position, bool autoHide)
{
    auto *window = qobject_cast<QWindow *>(object); if (!window || !available()) return;
#ifdef FIDAN_HAS_LAYER_SHELL
    using LayerWindow = LayerShellQt::Window;
    auto *surface = LayerWindow::get(window);
    const bool horizontal = position == "bottom";
    surface->setLayer(autoHide ? LayerWindow::LayerOverlay : LayerWindow::LayerTop);
    LayerWindow::Anchors anchors = horizontal ? LayerWindow::AnchorBottom
        : position == "right" ? LayerWindow::AnchorRight : LayerWindow::AnchorLeft;
    if (autoHide) anchors |= horizontal ? LayerWindow::Anchors(LayerWindow::AnchorLeft) | LayerWindow::AnchorRight
        : LayerWindow::Anchors(LayerWindow::AnchorTop) | LayerWindow::AnchorBottom;
    surface->setAnchors(anchors);
    surface->setMargins(QMargins());
    surface->setExclusiveZone(autoHide ? -1 : position == "bottom" ? window->height() : window->width());
#else
    Q_UNUSED(position)
    Q_UNUSED(autoHide)
#endif
}

void LayerShellBridge::setDockHitArea(QObject *object, const QString &position, bool autoHide, bool revealed, int span)
{
    auto *window = qobject_cast<QWindow *>(object);
    if (!window || !available()) return;
    constexpr int edge = 4;
    const int width = window->width();
    const int height = window->height();
    if (!autoHide) {
        window->setMask(QRegion());
        return;
    }
    const bool horizontal = position == "bottom";
    QRegion hitArea = horizontal ? QRegion(0, height - edge, width, edge)
        : QRegion(position == "right" ? width - edge : 0, 0, edge, height);
    if (revealed) hitArea += horizontal ? QRegion((width - span) / 2, 0, span, height)
        : QRegion(0, (height - span) / 2, width, span);
    window->setMask(hitArea);
}

