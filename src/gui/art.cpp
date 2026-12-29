#include "art.h"
#include "theme.h"
#include <QPainter>
#include <QPainterPath>

namespace {
using Art::Symbol;

void mine(QPainter& p, bool logo, const Theme& theme) {
    const auto& body = logo ? theme.accent : theme.ink;
    p.setPen(QPen(body, 2.6, Qt::SolidLine, Qt::RoundCap));
    p.translate(16, 16);
    for (int i = 0; i < 4; ++i) {
        p.drawLine(0, -14, 0, 14);
        p.rotate(45);
    }
    p.rotate(180);
    p.setPen(Qt::NoPen);
    p.setBrush(body);
    p.drawEllipse(QPointF(), 10.4, 10.4);
    p.setBrush(logo ? theme.ink : theme.icons.highlight);
    p.drawEllipse(QPointF(-3.5, -3.5), 2.5, 2.5);
}

void flag(QPainter& p, const Theme& theme) {
    p.setPen(QPen(theme.ink, 3.4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(17, 6, 17, 26);
    p.drawLine(10, 27, 24, 27);
    p.setPen(QPen(theme.icons.highlight, 2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(17, 6, 17, 25);
    p.drawLine(10, 26, 24, 26);
    p.setPen(Qt::NoPen);
    p.setBrush(theme.icons.flag);
    p.drawPolygon(QPolygonF{{18, 3}, {18, 18}, {2, 11}});
    p.setPen(QPen(theme.icons.flagEdge, 1.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(4, 11, 17, 4);
}

void palette(QPainter& p, const Theme& theme) {
    QPainterPath rim;
    rim.moveTo(16, 29);
    rim.cubicTo(8, 29, 3, 23, 3, 16);
    rim.cubicTo(3, 8, 9, 3, 17, 3);
    rim.cubicTo(24, 3, 29, 8, 29, 14);
    rim.cubicTo(29, 19, 26, 21, 22, 21);
    rim.lineTo(20, 21);
    rim.cubicTo(16, 21, 23, 29, 16, 29);
    p.setPen(QPen(theme.accent, 2.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(rim);
    p.setPen(Qt::NoPen);
    p.setBrush(theme.board.digits[1]);
    p.drawEllipse(QPointF(9.5, 17), 2.2, 2.2);
    p.setBrush(theme.accent);
    p.drawEllipse(QPointF(14, 10), 2.2, 2.2);
    p.setBrush(theme.icons.flag);
    p.drawEllipse(QPointF(22, 12), 2.2, 2.2);
}

void face(QPainter& p, Symbol symbol, const Theme& theme) {
    const auto& colors = theme.icons;
    p.setPen(Qt::NoPen);
    p.setBrush(colors.faceShadow);
    p.drawEllipse(QPointF(16, 17), 14.5, 14.5);
    QLinearGradient fill(0, 1, 0, 29);
    fill.setColorAt(0, colors.faceTop);
    fill.setColorAt(1, colors.faceBottom);
    p.setBrush(fill);
    p.drawEllipse(QPointF(16, 15.5), 14.5, 14.5);
    p.setBrush(colors.cheek);
    for (int x : {7, 25})
        p.drawEllipse(QPointF(x, 18), 2.5, 1.6);

    p.setBrush(colors.features);
    if (symbol == Symbol::Won) {
        p.setPen(QPen(theme.ink, 1.7, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(4, 11, 28, 11);
        p.setBrush(theme.ink);
        for (int x : {6, 18})
            p.drawRoundedRect(QRectF(x, 11, 8, 5.5), 2.1, 2.1);
    } else if (symbol == Symbol::Lost) {
        p.setPen(QPen(colors.features, 1.9, Qt::SolidLine, Qt::RoundCap));
        for (int x : {10, 22}) {
            p.drawLine(x - 2, 11, x + 2, 15);
            p.drawLine(x - 2, 15, x + 2, 11);
        }
    } else {
        for (int x : {10, 22})
            p.drawEllipse(QPointF(x, 13), 1.65, 2.65);
    }
    if (symbol == Symbol::Surprised) {
        p.drawEllipse(QPointF(16, 21), 2.8, 3.4);
    } else {
        QPainterPath mouth;
        if (symbol == Symbol::Lost) {
            mouth.moveTo(11, 23);
            mouth.quadTo(16, 17, 21, 23);
        } else {
            mouth.moveTo(10.5, 19.5);
            mouth.quadTo(16, 26.5, 21.5, 19.5);
        }
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(colors.features, 2, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(mouth);
    }
}
} // namespace

void Art::draw(QPainter& p, Symbol symbol, const QRectF& bounds, const Theme& theme) {
    const auto image = theme.artwork.constFind(symbol);
    if (image != theme.artwork.constEnd()) {
        image->paint(&p, bounds.toRect());
        return;
    }
    if (symbol == Symbol::Question) {
        p.setPen(theme.board.question);
        p.drawText(bounds, Qt::AlignCenter | Qt::TextDontClip, QStringLiteral("?"));
        return;
    }
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(bounds.topLeft());
    p.scale(bounds.width() / 32, bounds.height() / 32);
    switch (symbol) {
    case Symbol::Mine:
    case Symbol::Logo:
        mine(p, symbol == Symbol::Logo, theme);
        break;
    case Symbol::Flag:
        flag(p, theme);
        break;
    case Symbol::Clock:
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(theme.accent, 2.8, Qt::SolidLine, Qt::RoundCap));
        p.drawEllipse(QPointF(16, 16), 12.5, 12.5);
        p.drawPolyline(QPolygonF{{16, 8}, {16, 16}, {22, 19}});
        break;
    case Symbol::Restart:
        p.setPen(QPen(theme.accent, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawArc(QRectF(5, 5, 22, 22), 145 * 16, -292 * 16);
        p.drawPolyline(QPolygonF{{5, 4}, {5, 12}, {13, 12}});
        break;
    case Symbol::Globe:
        p.setPen(QPen(theme.accent, 2.2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(16, 16), 13, 13);
        p.drawEllipse(QPointF(16, 16), 5.5, 13);
        p.drawLine(3, 16, 29, 16);
        break;
    case Symbol::Palette:
        palette(p, theme);
        break;
    default:
        face(p, symbol, theme);
    }
    p.restore();
}

QIcon Art::icon(Symbol symbol, const Theme& theme) {
    const auto image = theme.artwork.constFind(symbol);
    if (image != theme.artwork.constEnd())
        return *image;
    QPixmap pixmap(128, 128);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    draw(painter, symbol, pixmap.rect(), theme);
    painter.end();
    return QIcon(pixmap);
}
