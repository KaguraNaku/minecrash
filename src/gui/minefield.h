#pragma once

#include "minesweeper.h"
#include <QWidget>
#include <inplace_vector>
#include <optional>

struct Theme;

class Minefield : public QWidget {
    Q_OBJECT

public:
    Minefield(const Minesweeper& game, const Theme& theme);
    void reset();
    void updateCell(uint16_t index);
    void markLoss(uint16_t index);
    [[nodiscard]] std::optional<uint16_t> lossCell() const { return lossCell_; }

signals:
    void activated(uint16_t index, Action action);
    void pressing(bool down);
    void cursorMoved(QPoint center);

protected:
    void changeEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    void retranslate();
    [[nodiscard]] int cellSize() const;
    [[nodiscard]] QPoint origin() const;
    [[nodiscard]] QRect cellRect(int index) const;
    [[nodiscard]] int indexAt(QPoint point) const;
    void setHover(int index);
    void updateHighlight(int previous, int current);
    void cancelPress();
    void drawCell(QPainter& p, uint16_t index, const QRect& cell, bool down) const;

    const Minesweeper& game_;
    const Theme& theme_;
    std::optional<uint16_t> lossCell_;
    std::inplace_vector<uint16_t, 8> chordMines_;
    int hover_ = -1;
    int pressed_ = -1;
    Action action_ = Action::LeftClick;
    int cursor_ = 0;
    bool keyboard_ = false;
};
