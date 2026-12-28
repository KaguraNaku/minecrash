#include "custom_board.h"
#include "gui/art.h"
#include "gui/theme.h"
#include "gui/window.h"
#include "languages.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QTimer>
#include <cstdlib>
#include <stdexcept>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Languages languages;
    const Theme theme;
    QApplication::setStyle(theme.window.baseStyle);
    QApplication::setWindowIcon(Art::icon(Art::Symbol::Logo, theme));

    using Difficulty = Minesweeper::Difficulty;
    constexpr auto initial = Difficulty::Easy;
    Minesweeper game(initial);
    Window window(game, languages, theme);

    QElapsedTimer elapsed;
    QTimer clock;
    clock.setTimerType(Qt::PreciseTimer);
    const auto showTime = [&] { window.showTime(elapsed.elapsed() / 1000); };
    QObject::connect(&clock, &QTimer::timeout, &window, showTime);

    const auto restart = [&] {
        clock.stop();
        for (;;) {
            try {
                game.start();
                break;
            } catch (const std::runtime_error& error) {
                // Placement can fail partway through. Never resume a partial board.
                if (!window.retryStart(QString::fromLocal8Bit(error.what()))) {
                    app.exit(EXIT_FAILURE);
                    return false;
                }
            }
        }
        elapsed.start();
        clock.start(1000);
        showTime();
        window.resetView();
        return true;
    };
    const auto start = [&](Difficulty difficulty) {
        if (!restart())
            return false;
        window.showDifficulty(difficulty);
        return true;
    };

    QObject::connect(&window, &Window::languageRequested, &window,
                     [&](const QString& id) { languages.select(id); });
    QObject::connect(&window, &Window::restartRequested, &window, restart);
    QObject::connect(&window, &Window::difficultyRequested, &window, [&](Difficulty difficulty) {
        game = Minesweeper(difficulty);
        start(difficulty);
    });
    QObject::connect(&window, &Window::customRequested, &window, [&](CustomBoard config) {
        if (!config.valid())
            return;
        game = Minesweeper(static_cast<uint8_t>(config.rows), static_cast<uint8_t>(config.cols),
                           static_cast<uint16_t>(config.mines));
        start(Difficulty::Custom);
    });
    QObject::connect(&window, &Window::cellActivated, &window, [&](uint16_t index, Action action) {
        const auto& board = game.getBoard();
        const auto previousState = game.getGameState();
        const auto previousCell = board.getCellstate(index);
        const auto previousRevealed = board.getRevealedCount();
        game.click(index, action);
        const auto state = game.getGameState();
        if (clock.isActive() && state != GameState::Active) {
            clock.stop();
            showTime();
        }

        // A chord can open a neighbor without changing the clicked cell.
        const auto cell = board.getCellstate(index);
        const auto revealed = board.getRevealedCount() - previousRevealed;
        const int revealedHere = cell != previousCell && cell == Cellstate::Revealed ? 1 : 0;
        if (state != previousState || revealed != revealedHere)
            window.refreshBoard(index);
        else if (cell != previousCell)
            window.refreshCell(index);
    });

    if (!start(initial))
        return EXIT_FAILURE;
    window.show();
    return app.exec();
}
