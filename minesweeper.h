#pragma once

#include "board.h"
#include <array>
#include <cstddef>
#include <stdint.h>

enum class Action : uint8_t { LeftClick, RightClick, MiddleClick, Count };

enum class GameState : uint8_t { Ready, Active, Won, Lost, Count };

class Minesweeper {
public:
    enum class Difficulty : uint8_t { Easy, Normal, Hard, Custom, Count };

private:
    struct BoardConfig {
        uint8_t cntRows_;
        uint8_t cntCols_;
        uint16_t cntMines_;
    };

    static constexpr std::array<BoardConfig, static_cast<std::size_t>(Difficulty::Custom)> configs_{
        {{9, 9, 10}, {16, 16, 40}, {16, 30, 99}}};

    using Transition = std::array<Cellstate, static_cast<std::size_t>(Cellstate::Count)>;

    // Hidden Flagged Questioned Revealed
    static constexpr std::array<Transition, 2> transition_{
        Transition{
            Cellstate::Revealed,
            Cellstate::Flagged,
            Cellstate::Revealed,
            Cellstate::Revealed,
        },
        Transition{
            Cellstate::Flagged,
            Cellstate::Questioned,
            Cellstate::Hidden,
            Cellstate::Revealed,
        },
    };

    Difficulty difficulty_;
    Board board_;
    GameState gameState_;

    [[nodiscard]] const Transition& getTransition(Action act) const;
    [[nodiscard]] Cellstate nextCellState(uint16_t idx, Action act) const;

    void setGameState(GameState state);

    Minesweeper(Difficulty d, const BoardConfig& config);

    void chord(uint16_t idx);
    void revealCell(uint16_t idx);

public:
    explicit Minesweeper(Difficulty d);

    explicit Minesweeper(uint8_t r, uint8_t c, uint16_t m);

    void start();
    [[nodiscard]] const Board& getBoard() const;
    [[nodiscard]] GameState getGameState() const;
    [[nodiscard]] Cellstate currentCellState(uint16_t idx) const;
    void click(uint16_t idx, Action act);

    [[nodiscard]] bool isWon() const;
};
