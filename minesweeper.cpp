#include "minesweeper.h"
#include "board.h"
#include <cassert>
#include <utility>
#include <vector>

const Minesweeper::Transition& Minesweeper::getTransition(Action act) const {
    assert(act != Action::Count && act != Action::MiddleClick);
    return transition_[std::to_underlying(act)];
}

Cellstate Minesweeper::nextCellState(uint16_t idx, Action act) const {
    return getTransition(act)[std::to_underlying(currentCellState(idx))];
}

void Minesweeper::setGameState(GameState state) { gameState_ = state; }

Minesweeper::Minesweeper(Difficulty d, const BoardConfig& config)
    : difficulty_(d), board_(config.cntRows_, config.cntCols_, config.cntMines_),
      gameState_(GameState::Ready) {}

void Minesweeper::chord(uint16_t idx) {
    if (!board_.isRevealed(idx))
        return;
    const auto [cntMines, neighbors] = board_.getNeighbors(idx);
    uint8_t cntFlags = 0;
    bool failure = false;
    for (auto neighbor : neighbors) {
        if (board_.isFlagged(neighbor)) {
            cntFlags++;
            if (!board_.isMine(neighbor))
                failure = true;
        }
    }
    if (cntMines && cntMines == cntFlags) {
        if (failure) {
            setGameState(GameState::Lost);
            return;
        }
        for (auto neighbor : neighbors) {
            revealCell(neighbor);
        }
    }
}

void Minesweeper::revealCell(uint16_t idx) {
    std::vector<uint16_t> stack;
    stack.reserve(8);
    auto push = [&](uint16_t i) {
        if (board_.isRevealed(i) || board_.isFlagged(i))
            return;
        board_.setCellstate(i, Cellstate::Revealed);
        stack.push_back(i);
    };
    push(idx);
    while (!stack.empty()) {
        const auto current = stack.back();
        stack.pop_back();
        const auto [cntMines, neighbors] = board_.getNeighbors(current);
        if (cntMines)
            continue;
        for (auto neighbor : neighbors)
            push(neighbor);
    }
}

Minesweeper::Minesweeper(Difficulty d) : Minesweeper(d, configs_.at(std::to_underlying(d))) {}

Minesweeper::Minesweeper(uint8_t r, uint8_t c, uint16_t m)
    : difficulty_(Difficulty::Custom), board_(r, c, m), gameState_(GameState::Ready) {}

void Minesweeper::start() {
    board_.resetCellStates();
    board_.placeMines();
    setGameState(GameState::Active);
}

const Board& Minesweeper::getBoard() const { return board_; }

GameState Minesweeper::getGameState() const { return gameState_; }

Cellstate Minesweeper::currentCellState(uint16_t idx) const { return board_.getCellstate(idx); }

void Minesweeper::click(uint16_t idx, Action act) {
    assert(idx < board_.getRows() * board_.getCols());
    assert(act != Action::Count);
    if (getGameState() != GameState::Active)
        return;
    if (act == Action::MiddleClick)
        chord(idx);
    else {
        auto nextState = nextCellState(idx, act);
        if (nextState == Cellstate::Revealed) {
            if (board_.isMine(idx)) {
                setGameState(GameState::Lost);
                return;
            }
            revealCell(idx);
        } else {
            board_.setCellstate(idx, nextState);
        }
    }
    if (isWon())
        setGameState(GameState::Won);
}

bool Minesweeper::isWon() const {
    const auto& b = board_;
    return b.getMineCount() + b.getRevealedCount() == b.getRows() * b.getCols();
}
