#include "art.h"
#include <QPainter>
#include <QPainterPath>

namespace {
using Art::Symbol;
const QColor ink(0x14213b);
const QColor mint(0x7ae5c6);
const QColor white(0xf1f6ff);

void mine(QPainter& p, bool logo) {
    const QColor body = logo ? mint : ink;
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
    p.setBrush(logo ? ink : white);
    p.drawEllipse(QPointF(-3.5, -3.5), 2.5, 2.5);
}

void flag(QPainter& p) {
    p.setPen(QPen(ink, 3.4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(17, 6, 17, 26);
    p.drawLine(10, 27, 24, 27);
    p.setPen(QPen(white, 2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(17, 6, 17, 25);
    p.drawLine(10, 26, 24, 26);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0xff737e));
    p.drawPolygon(QPolygonF{{18, 3}, {18, 18}, {2, 11}});
    p.setPen(QPen(QColor(0xffb3a6), 1.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(4, 11, 17, 4);
}

void face(QPainter& p, Symbol symbol) {
    const QColor brown(0x4b3028);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0xca7c32));
    p.drawEllipse(QPointF(16, 17), 14.5, 14.5);
    QLinearGradient gold(0, 1, 0, 29);
    gold.setColorAt(0, QColor(0xffe998));
    gold.setColorAt(1, QColor(0xffbc42));
    p.setBrush(gold);
    p.drawEllipse(QPointF(16, 15.5), 14.5, 14.5);
    p.setBrush(QColor(0xff9b52));
    for (int x : {7, 25})
        p.drawEllipse(QPointF(x, 18), 2.5, 1.6);

    p.setBrush(brown);
    if (symbol == Symbol::Won) {
        p.setPen(QPen(ink, 1.7, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(4, 11, 28, 11);
        p.setBrush(ink);
        for (int x : {6, 18})
            p.drawRoundedRect(QRectF(x, 11, 8, 5.5), 2.1, 2.1);
    } else if (symbol == Symbol::Lost) {
        p.setPen(QPen(brown, 1.9, Qt::SolidLine, Qt::RoundCap));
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
        p.setPen(QPen(brown, 2, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(mouth);
    }
}
} // namespace

void Art::draw(QPainter& p, Symbol symbol, const QRectF& bounds) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(bounds.topLeft());
    p.scale(bounds.width() / 32, bounds.height() / 32);
    switch (symbol) {
    case Symbol::Mine:
    case Symbol::Logo:
        mine(p, symbol == Symbol::Logo);
        break;
    case Symbol::Flag:
        flag(p);
        break;
    case Symbol::Clock:
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(mint, 2.8, Qt::SolidLine, Qt::RoundCap));
        p.drawEllipse(QPointF(16, 16), 12.5, 12.5);
        p.drawPolyline(QPolygonF{{16, 8}, {16, 16}, {22, 19}});
        break;
    case Symbol::Restart:
        p.setPen(QPen(mint, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawArc(QRectF(5, 5, 22, 22), 145 * 16, -292 * 16);
        p.drawPolyline(QPolygonF{{5, 4}, {5, 12}, {13, 12}});
        break;
    case Symbol::Globe:
        p.setPen(QPen(mint, 2.2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(16, 16), 13, 13);
        p.drawEllipse(QPointF(16, 16), 5.5, 13);
        p.drawLine(3, 16, 29, 16);
        break;
    default:
        face(p, symbol);
    }
    p.restore();
}

QIcon Art::icon(Symbol symbol) {
    QPixmap pixmap(128, 128);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    draw(painter, symbol, pixmap.rect());
    painter.end();
    return QIcon(pixmap);
}
