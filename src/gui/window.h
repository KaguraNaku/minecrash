#pragma once

#include "app/custom_board.h"
#include "minesweeper.h"
#include <QWidget>

class Languages;
class Minefield;
class QAction;
class QButtonGroup;
class QLabel;
class QMenu;
class QPushButton;
class QScrollArea;
struct Theme;
struct ThemeInfo;

class Window : public QWidget {
    Q_OBJECT

public:
    Window(const Minesweeper& game, const Languages& languages, const Theme& theme);
    void setThemeChoices(const QList<ThemeInfo>& themes, const QString& themeId,
                         const QList<ThemeInfo>& music, const QString& musicPreference);
    void applyTheme();
    void showThemeError();
    void showMusicError();
    [[nodiscard]] bool retryStart(const QString& reason);
    void showDifficulty(Minesweeper::Difficulty difficulty);
    void showTime(qint64 seconds);
    void resetView();
    void refreshCell(uint16_t index);
    void refreshBoard(uint16_t activatedCell);

signals:
    void languageRequested(const QString& id);
    void themeMenuRequested();
    void themeRequested(const QString& id);
    void musicRequested(const QString& id);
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
    QLabel* logo_;
    QLabel* flag_;
    QLabel* clock_;
    QLabel* title_;
    QLabel* dimensions_;
    QLabel* remaining_;
    QLabel* time_;
    QLabel* status_;
    QPushButton* face_;
    QPushButton* help_;
    QPushButton* themeButton_;
    QMenu* musicMenu_;
    QPushButton* language_;
    QPushButton* again_;
    QAction* followSystem_ = nullptr;
};
