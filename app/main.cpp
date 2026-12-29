#include "appearance.h"
#include "custom_board.h"
#include "gui/window.h"
#include "languages.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QElapsedTimer>
#include <QTimer>
#include <cstdlib>
#include <stdexcept>

namespace {
struct Options {
    QString theme;
    QString music;
};

Options options() {
    QCommandLineParser parser;
    const QCommandLineOption theme("theme", "Use a visual theme by ID", "id");
    const QCommandLineOption music("music", "Select a music theme by ID or disable music with none",
                                   "id");
    parser.addOptions({theme, music});
    if (!parser.parse(QCoreApplication::arguments())) {
        qWarning() << parser.errorText();
        return {};
    }
    return {parser.value(theme), parser.value(music)};
}
} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Languages languages;
    const auto args = options();
    Appearance appearance(args.theme, args.music);
    auto& music = appearance.music();
    QApplication::setStyle(appearance.theme().window.baseStyle);

    using Difficulty = Minesweeper::Difficulty;
    constexpr auto initial = Difficulty::Easy;
    Minesweeper game(initial);
    Window window(game, languages, appearance.theme());

    QElapsedTimer elapsed;
    QTimer clock;
    clock.setTimerType(Qt::PreciseTimer);
    const auto showTime = [&] { window.showTime(elapsed.elapsed() / 1000); };
    QObject::connect(&clock, &QTimer::timeout, &window, showTime);

    const auto restart = [&] {
        clock.stop();
        music.resetRound();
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
    QObject::connect(&window, &Window::themeMenuRequested, &window, [&] {
        window.setThemeChoices(appearance.refreshThemes(), appearance.themeId(), music.choices(),
                               appearance.musicPreference());
    });
    QObject::connect(&window, &Window::themeRequested, &window, [&](const QString& id) {
        if (appearance.selectTheme(id))
            window.applyTheme();
        else
            window.showThemeError();
    });
    QObject::connect(&window, &Window::musicRequested, &window, [&](const QString& id) {
        if (!appearance.selectMusic(id))
            window.showMusicError();
    });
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
        // One input produces at most one sound, even on a flood or a chord.
        if (music.enabled() && previousState == GameState::Active) {
            if (state == GameState::Lost || revealed == 0) {
                music.play({MusicEvent::Kind::Click});
            } else if (action == Action::MiddleClick) {
                music.play({MusicEvent::Kind::Chord});
            } else {
                const auto number = board.getNeighbors(index).first;
                music.play({number ? MusicEvent::Kind::Number : MusicEvent::Kind::Zero, number});
            }
        }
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
