#pragma once

#include <QIcon>

class QPainter;
struct Theme;

namespace Art {
enum class Symbol {
    Logo,
    Mine,
    Flag,
    Question,
    Clock,
    Restart,
    Globe,
    Palette,
    Smile,
    Surprised,
    Won,
    Lost
};

void draw(QPainter& painter, Symbol symbol, const QRectF& bounds, const Theme& theme);
QIcon icon(Symbol symbol, const Theme& theme);
} // namespace Art
