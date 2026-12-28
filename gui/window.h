#pragma once

#include "app/custom_board.h"
#include "minesweeper.h"
#include <QWidget>

class Minefield;
class QButtonGroup;
class QLabel;
class QPushButton;
class QScrollArea;

class Window : public QWidget {
    Q_OBJECT

public:
    explicit Window(const Minesweeper& game);
    void showDifficulty(Minesweeper::Difficulty difficulty);
    void showTime(qint64 seconds);
    void resetView();
    void refresh();

signals:
    void restartRequested();
    void difficultyRequested(Minesweeper::Difficulty difficulty);
    void customRequested(CustomBoard config);
    void cellActivated(uint16_t index, Action action);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    using Difficulty = Minesweeper::Difficulty;

    void chooseDifficulty(int id);
    void chooseCustom();
    void showHelp();
    void fitContent();
    void updateFace(bool pressing);

    const Minesweeper& game_;
    Difficulty selected_ = Difficulty::Count;
    QWidget* content_;
    Minefield* field_;
    QScrollArea* scroll_;
    QButtonGroup* levels_;
    QLabel* dimensions_;
    QLabel* remaining_;
    QLabel* time_;
    QLabel* status_;
    QPushButton* face_;
};
