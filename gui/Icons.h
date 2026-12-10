#pragma once
#include <QColor>
#include <QIcon>
#include <QPixmap>

class QWidget;

namespace Icons {

enum class Name {
    Calendar,
    People,
    Command,
    Save,
    Moon,
    Contrast,
    ReduceMotion,
    More,
    Plus,
    Search,
    Edit,
    Delete,
    Check,
    Clock,
    Pin,
    Close,
    Alert
};

enum class Illustration {
    NoEvents,
    NoAttendees,
    NoMatches,
    NoSelection,
    Unavailable
};

// Renders a monoline 1.5px SVG icon at `logicalSize` scaled for `dpr`, recolored to `color`.
QPixmap pixmap(Name name, int logicalSize, const QColor& color, bool filled = false, qreal dpr = 1.0);
QIcon icon(Name name, int logicalSize, const QColor& color, bool filled = false);
QIcon themeIcon(Name name, int logicalSize, const char* colorRole = "text-2", bool filled = false);

// Renders a 96x96 two-tone spot illustration from theme tokens (falls back to plain icon in High Contrast).
QPixmap illustration(Illustration kind, int logicalSize = 96, qreal dpr = 1.0);

}  // namespace Icons
