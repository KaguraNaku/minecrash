#pragma once

#include <QIcon>

class QPainter;

namespace Art {
enum class Symbol { Logo, Mine, Flag, Clock, Restart, Globe, Smile, Surprised, Won, Lost };

void draw(QPainter& painter, Symbol symbol, const QRectF& bounds);
QIcon icon(Symbol symbol);
} // namespace Art
