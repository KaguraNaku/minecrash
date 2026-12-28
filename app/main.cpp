#include "custom_board.h"
#include "gui/art.h"
#include "gui/window.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QLibraryInfo>
#include <QLocale>
#include <QTimer>
#include <QTranslator>

namespace {
void installTranslations(QApplication& app, QTranslator& qt, QTranslator& game) {
    const auto load = [&](const QLocale& locale) {
        return game.load(locale, QStringLiteral("minesweeper"), QStringLiteral("_"),
                         QStringLiteral(":/i18n"));
    };
    const auto languages = QLocale::system().uiLanguages();
    for (const auto& tag : languages) {
        const QLocale locale(tag);
        // English is the source language, so it wins without an English catalog.
        if (locale.language() == QLocale::English || locale.language() == QLocale::C)
            break;

        // Prefer the requested region, then the same script (e.g. zh_HK → zh_TW).
        const QLocale sameScript(locale.language(), locale.script());
        if (!load(locale) && (locale == sameScript || !load(sameScript)))
            continue;

        if (qt.load(QLocale(game.language()), QStringLiteral("qtbase"), QStringLiteral("_"),
                    QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
            app.installTranslator(&qt);
        app.installTranslator(&game);
        break;
    }
}
} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QTranslator qtText;
    QTranslator gameText;
    installTranslations(app, qtText, gameText);
    QApplication::setStyle("Fusion");
    QApplication::setApplicationDisplayName(
        QCoreApplication::translate("Application", "Minesweeper"));
    QApplication::setWindowIcon(Art::icon(Art::Symbol::Logo));

    using Difficulty = Minesweeper::Difficulty;
    constexpr auto initial = Difficulty::Easy;
    Minesweeper game(initial);
    Window window(game);

    QElapsedTimer elapsed;
    QTimer clock;
    clock.setTimerType(Qt::PreciseTimer);
    const auto showTime = [&] { window.showTime(elapsed.elapsed() / 1000); };
    QObject::connect(&clock, &QTimer::timeout, &window, showTime);

    const auto restart = [&] {
        game.start();
        elapsed.start();
        clock.start(1000);
        showTime();
        window.resetView();
    };
    const auto start = [&](Difficulty difficulty) {
        restart();
        window.showDifficulty(difficulty);
    };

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
        game.click(index, action);
        if (clock.isActive() && game.getGameState() != GameState::Active) {
            clock.stop();
            showTime();
        }
        window.refresh();
    });

    start(initial);
    window.show();
    return app.exec();
}
