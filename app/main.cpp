#include "custom_board.h"
#include "gui/art.h"
#include "gui/window.h"
#include "languages.h"
#include "themes.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QElapsedTimer>
#include <QTimer>
#include <cstdlib>
#include <stdexcept>

namespace {
void reportThemeError(const ThemeError& error) {
    using enum ThemeError::Code;
    auto log = qWarning();
    switch (error.code) {
    case NotFound:
        log << "Theme not found";
        break;
    case ReadFailed:
        log << "Cannot read theme (64 KiB maximum)";
        break;
    case InvalidJson:
        log << "Invalid theme JSON";
        break;
    case InvalidField:
        log << "Invalid theme field";
        break;
    case UnsupportedVersion:
        log << "Unsupported theme format";
        break;
    case DuplicateId:
        log << "Duplicate theme ID";
        break;
    }
    if (!error.file.isEmpty())
        log << error.file;
    if (!error.field.isEmpty())
        log << error.field;
}

Theme startupTheme() {
    QCommandLineParser parser;
    const QCommandLineOption option(QStringLiteral("theme"), QStringLiteral("Use a theme by ID"),
                                    QStringLiteral("id"));
    parser.addOption(option);
    if (!parser.parse(QCoreApplication::arguments())) {
        qWarning() << parser.errorText();
        return {};
    }
    const auto id = parser.value(option);
    if (id.isEmpty())
        return {};

    Themes themes;
    for (const auto& error : themes.refresh())
        reportThemeError(error);
    const auto selected = themes.load(id);
    if (selected)
        return *selected;
    reportThemeError(selected.error());
    qWarning() << "Using the built-in theme instead of" << id;
    return {};
}
} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Languages languages;
    const Theme theme = startupTheme();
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
