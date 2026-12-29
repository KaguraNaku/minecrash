#pragma once

#include "app/custom_board.h"
#include "minesweeper.h"
#include <QWidget>

class Languages;
class Minefield;
class QAction;
class QButtonGroup;
class QLabel;
class QPushButton;
class QScrollArea;
struct Theme;

class Window : public QWidget {
    Q_OBJECT

public:
    Window(const Minesweeper& game, const Languages& languages, const Theme& theme);
    [[nodiscard]] bool retryStart(const QString& reason);
    void showDifficulty(Minesweeper::Difficulty difficulty);
    void showTime(qint64 seconds);
    void resetView();
    void refreshCell(uint16_t index);
    void refreshBoard(uint16_t activatedCell);

signals:
    void languageRequested(const QString& id);
    void restartRequested();
    void difficultyRequested(Minesweeper::Difficulty difficulty);
    void customRequested(CustomBoard config);
    void cellActivated(uint16_t index, Action action);

protected:
    void changeEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    using Difficulty = Minesweeper::Difficulty;

    void setupLanguageMenu(const Languages& languages);
    void retranslate();
    void updateDimensions();
    void chooseDifficulty(int id);
    void chooseCustom();
    void showHelp();
    void fitContent();
    void updateFace(bool pressing);
    void updateCounter();
    void updateIndicators();

    const Minesweeper& game_;
    const Theme& theme_;
    const QString systemLanguageName_;
    Difficulty selected_ = Difficulty::Count;
    QWidget* content_;
    Minefield* field_;
    QScrollArea* scroll_;
    QButtonGroup* levels_;
    QLabel* title_;
    QLabel* dimensions_;
    QLabel* remaining_;
    QLabel* time_;
    QLabel* status_;
    QPushButton* face_;
    QPushButton* help_;
    QPushButton* language_;
    QPushButton* again_;
    QAction* followSystem_ = nullptr;
};
