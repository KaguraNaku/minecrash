#include "minefield.h"
#include "art.h"
#include "theme.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QRegion>
#include <algorithm>

namespace {
constexpr int minCellSize = 20;

void drawCover(QPainter& p, QRectF tile, bool hover, bool down, const Theme::BoardStyle& style) {
    const auto& cover = hover ? style.hovered : style.covered;
    const qreal radius = tile.width() * style.cornerRatio;
    const qreal depth = down ? 0 : std::max(1.5, tile.height() * style.depthRatio);
    p.setPen(Qt::NoPen);
    p.setBrush(style.shadow);
    p.drawRoundedRect(tile, radius, radius);
    tile.adjust(0, 0, 0, -depth);
    QLinearGradient fill(tile.topLeft(), tile.bottomLeft());
    fill.setColorAt(0, cover.top);
    fill.setColorAt(1, cover.bottom);
    p.setPen(QPen(cover.border, 1));
    p.setBrush(down ? QBrush(style.pressed) : QBrush(fill));
    p.drawRoundedRect(tile.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
}
} // namespace

Minefield::Minefield(const Minesweeper& game, const Theme& theme) : game_(game), theme_(theme) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    retranslate();
    reset();
}

void Minefield::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        retranslate();
}

void Minefield::retranslate() {
    setAccessibleName(tr("Minesweeper board"));
    setAccessibleDescription(tr("Use the arrow keys to move, Space to reveal, F to mark, "
                                "and Enter to clear neighbors."));
}

void Minefield::reset() {
    lossCell_.reset();
    chordMines_.clear();
    pressed_ = -1;
    hover_ = -1;
    cursor_ = 0;
    keyboard_ = false;
    const auto& board = game_.getBoard();
    setMinimumSize(board.getCols() * minCellSize, board.getRows() * minCellSize);
    update();
}

int Minefield::cellSize() const {
    const auto& board = game_.getBoard();
    return std::max(1, std::min(width() / board.getCols(), height() / board.getRows()));
}

QPoint Minefield::origin() const {
    const auto& board = game_.getBoard();
    return {(width() - cellSize() * board.getCols()) / 2,
            (height() - cellSize() * board.getRows()) / 2};
}

QRect Minefield::cellRect(int index) const {
    const auto [row, col] = game_.getBoard().toCoordinate(index);
    const int side = cellSize();
    return {origin() + QPoint(col * side, row * side), QSize(side, side)};
}

void Minefield::updateCell(uint16_t index) { update(cellRect(index)); }

void Minefield::markLoss(uint16_t index) {
    lossCell_ = index;
    const auto& board = game_.getBoard();
    if (!board.isMine(index))
        chordMines_ = board.getDetonatedMines(index);
    emit cursorMoved(cellRect(index).center());
}

void Minefield::updateHighlight(int previous, int current) {
    if (previous >= 0 && previous != current)
        updateCell(previous);
    if (current >= 0)
        updateCell(current);
}

void Minefield::setHover(int index) {
    if (!keyboard_ && hover_ == index)
        return;
    updateHighlight(keyboard_ ? cursor_ : hover_, index);
    keyboard_ = false;
    hover_ = index;
}

int Minefield::indexAt(QPoint point) const {
    const auto& board = game_.getBoard();
    const QPoint pos = point - origin();
    const int side = cellSize();
    if (pos.x() < 0 || pos.y() < 0 || pos.x() >= board.getCols() * side ||
        pos.y() >= board.getRows() * side)
        return -1;
    return board.toIndex(pos.y() / side, pos.x() / side);
}

void Minefield::paintEvent(QPaintEvent* event) {
    const auto& board = game_.getBoard();
    const int side = cellSize();
    const auto start = origin();
    const QRect grid(start, QSize(board.getCols() * side, board.getRows() * side));

    // Keep disjoint updates separate, but draw each affected cell only once.
    QRegion dirtyCells;
    for (const auto& rect : event->region()) {
        const auto dirty = rect.intersected(grid).translated(-start);
        if (!dirty.isEmpty())
            dirtyCells += QRect(QPoint(dirty.left() / side, dirty.top() / side),
                                QPoint(dirty.right() / side, dirty.bottom() / side));
    }
    if (dirtyCells.isEmpty())
        return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QFont number = font();
    number.setWeight(theme_.board.digitWeight);
    number.setPixelSize(qRound(side * theme_.board.digitScale));
    p.setFont(number);
    const bool pressingCell = pressed_ >= 0 && pressed_ == hover_ && !keyboard_ &&
                              action_ == Action::LeftClick &&
                              game_.getGameState() == GameState::Active;
    for (const auto& area : dirtyCells) {
        for (int row = area.top(); row <= area.bottom(); ++row) {
            for (int col = area.left(); col <= area.right(); ++col) {
                const auto index = board.toIndex(row, col);
                const QRect cell(start + QPoint(col * side, row * side), QSize(side, side));
                drawCell(p, index, cell, pressingCell && index == pressed_);
            }
        }
    }

    // Keep the frame inside the grid even when the board fills the viewport.
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(theme_.board.frame, 1));
    p.drawRoundedRect(QRectF(grid).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
}

void Minefield::drawCell(QPainter& p, uint16_t index, const QRect& cell, bool down) const {
    const auto& board = game_.getBoard();
    const auto& style = theme_.board;
    const auto state = game_.getGameState();
    const auto value = board.getCellstate(index);
    const bool showMine = state == GameState::Lost && board.isMine(index);
    const bool highlighted = (state == GameState::Lost && lossCell_ == index) ||
                             (showMine && std::ranges::contains(chordMines_, index));
    const bool hover = !keyboard_ && hover_ == index && state == GameState::Active;
    const QRectF tile = QRectF(cell).adjusted(1, 1, -1, -1);
    const qreal inset = cell.width() * 0.14;
    const QRectF icon = QRectF(cell).adjusted(inset, inset, -inset, -inset);

    if (value == Cellstate::Revealed || (showMine && value != Cellstate::Flagged)) {
        if (highlighted) {
            const qreal stroke = std::clamp(cell.width() * 0.06, 1.5, 3.0);
            p.setPen(QPen(showMine ? style.lossBorder : style.loss, stroke));
            p.setBrush(showMine ? style.loss : style.revealed);
            p.drawRoundedRect(tile.adjusted(1, 1, -1, -1), 4, 4);
        } else {
            p.setPen(QPen(style.gridLine, 1));
            p.setBrush(showMine ? style.mine : hover ? style.revealedHover : style.revealed);
            p.drawRoundedRect(QRectF(cell).adjusted(0.5, 0.5, -0.5, -0.5), 2, 2);
        }
        if (showMine) {
            Art::draw(p, Art::Symbol::Mine, icon, theme_);
        } else if (const int count = board.getNeighbors(index).first) {
            p.setPen(style.digits[count]);
            p.drawText(cell, Qt::AlignCenter, QString::number(count));
        }
    } else {
        drawCover(p, tile, hover, down, style);
        const auto mark = icon.translated(0, -cell.width() * 0.04);
        if (value == Cellstate::Flagged) {
            Art::draw(p, Art::Symbol::Flag, mark, theme_);
            if (state == GameState::Lost && !showMine) {
                const auto cross = [&](const QColor& color, qreal width) {
                    p.setPen(QPen(color, cell.width() * width, Qt::SolidLine, Qt::RoundCap));
                    p.drawLine(icon.topLeft(), icon.bottomRight());
                    p.drawLine(icon.topRight(), icon.bottomLeft());
                };
                if (theme_.artwork.contains(Art::Symbol::Flag))
                    cross(theme_.ink, 0.14);
                cross(style.wrongFlag, 0.075);
            }
        } else if (value == Cellstate::Questioned) {
            Art::draw(p, Art::Symbol::Question, mark, theme_);
        }
    }
    if (!highlighted && keyboard_ && hasFocus() && index == cursor_) {
        p.setPen(QPen(style.focus, 2.5));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(tile.adjusted(1, 1, -1, -1), 4, 4);
    }
}

void Minefield::mousePressEvent(QMouseEvent* event) {
    const int index = indexAt(event->pos());
    if (index < 0)
        return;
    const bool wasPressing = pressed_ >= 0 && action_ != Action::RightClick;
    const bool wasDown = pressed_ == index && action_ == Action::LeftClick;
    if (event->button() == Qt::MiddleButton ||
        (event->buttons() & Qt::LeftButton && event->buttons() & Qt::RightButton))
        action_ = Action::MiddleClick;
    else if (event->button() == Qt::LeftButton)
        action_ = Action::LeftClick;
    else if (event->button() == Qt::RightButton)
        action_ = Action::RightClick;
    else
        return;
    setHover(index);
    cursor_ = pressed_ = index;
    if (wasDown != (action_ == Action::LeftClick))
        updateCell(index);
    const bool pressingNow = action_ != Action::RightClick;
    if (wasPressing != pressingNow)
        emit pressing(pressingNow);
}

void Minefield::mouseDoubleClickEvent(QMouseEvent* event) {
    mousePressEvent(event);
    if (pressed_ >= 0 && event->button() == Qt::LeftButton)
        action_ = Action::MiddleClick;
}

void Minefield::cancelPress() {
    if (pressed_ < 0)
        return;
    if (action_ == Action::LeftClick && pressed_ == hover_)
        updateCell(pressed_);
    pressed_ = -1;
    if (action_ != Action::RightClick)
        emit pressing(false);
}

void Minefield::mouseReleaseEvent(QMouseEvent* event) {
    const int index = pressed_;
    cancelPress();
    if (index >= 0 && index == indexAt(event->pos()))
        emit activated(index, action_);
}

void Minefield::mouseMoveEvent(QMouseEvent* event) { setHover(indexAt(event->pos())); }

void Minefield::leaveEvent(QEvent*) {
    if (!keyboard_ && hover_ >= 0)
        updateCell(hover_);
    hover_ = -1;
}

void Minefield::keyPressEvent(QKeyEvent* event) {
    const auto& board = game_.getBoard();
    auto [row, col] = board.toCoordinate(cursor_);
    switch (event->key()) {
    case Qt::Key_Left:
        col = std::max(0, col - 1);
        break;
    case Qt::Key_Right:
        col = std::min(board.getCols() - 1, col + 1);
        break;
    case Qt::Key_Up:
        row = std::max(0, row - 1);
        break;
    case Qt::Key_Down:
        row = std::min(board.getRows() - 1, row + 1);
        break;
    case Qt::Key_F:
    case Qt::Key_Space:
    case Qt::Key_Enter:
    case Qt::Key_Return:
        if (!event->isAutoRepeat()) {
            const Action action = event->key() == Qt::Key_F       ? Action::RightClick
                                  : event->key() == Qt::Key_Space ? Action::LeftClick
                                                                  : Action::MiddleClick;
            emit activated(cursor_, action);
        }
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    const int next = board.toIndex(row, col);
    if (!keyboard_ || next != cursor_)
        updateHighlight(keyboard_ ? cursor_ : hover_, next);
    keyboard_ = true;
    cursor_ = next;
    emit cursorMoved(cellRect(cursor_).center());
}

void Minefield::focusInEvent(QFocusEvent* event) {
    const int previous = keyboard_ ? cursor_ : hover_;
    keyboard_ = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason;
    updateHighlight(previous, keyboard_ ? cursor_ : hover_);
}

void Minefield::focusOutEvent(QFocusEvent*) {
    cancelPress();
    if (keyboard_)
        updateCell(cursor_);
}
