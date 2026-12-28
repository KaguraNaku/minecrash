#include "board.h"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <random>
#include <utility>

Board::Board(uint8_t r, uint8_t c, uint16_t m)
    : cntRows_(r), cntCols_(c), cntMines_(m), mines_(std::size_t{r} * c, false),
      cellStates_(mines_.size()) {
    assert(r > 1 && c > 1 && m > 0 && m < (r - 1) * (c - 1));
}

uint8_t Board::getRows() const { return cntRows_; }

uint8_t Board::getCols() const { return cntCols_; }

uint16_t Board::getMineCount() const { return std::ranges::count(mines_, true); }

uint16_t Board::getRevealedCount() const { return cntRevealed_; }

uint16_t Board::getFlagCount() const { return cntFlags_; }

int Board::getMineCounter() const { return getMineCount() - getFlagCount(); }

Cellstate Board::getCellstate(uint16_t idx) const {
    return static_cast<Cellstate>(cellStates_.get(idx));
}

void Board::setCellstate(uint16_t idx, Cellstate state) {
    const auto previous = getCellstate(idx);
    if (previous == state)
        return;

    if (previous == Cellstate::Revealed)
        --cntRevealed_;
    else if (previous == Cellstate::Flagged)
        --cntFlags_;

    cellStates_.set(idx, std::to_underlying(state));
    if (state == Cellstate::Revealed)
        ++cntRevealed_;
    else if (state == Cellstate::Flagged)
        ++cntFlags_;
}

std::pair<uint8_t, uint8_t> Board::toCoordinate(uint16_t idx) const {
    return {idx / cntCols_, idx % cntCols_};
}

uint16_t Board::toIndex(uint8_t row, uint8_t col) const { return row * cntCols_ + col; }

void Board::placeMines() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<uint16_t> dist(0, cntRows_ * cntCols_ - 1);
    uint16_t placed = 0;
    while (placed < cntMines_) {
        auto idx = dist(gen);
        if (!mines_[idx]) {
            mines_[idx] = true;
            placed++;
        }
    }
}

void Board::clearMines() { std::ranges::fill(mines_, false); }

std::pair<uint8_t, std::inplace_vector<uint16_t, 8>> Board::getNeighbors(uint16_t idx) const {
    const auto [row, col] = toCoordinate(idx);
    std::inplace_vector<uint16_t, 8> neighbors;
    uint8_t cntMines = 0;
    for (auto i = std::max(0, row - 1); i <= std::min(cntRows_ - 1, row + 1); i++) {
        for (auto j = std::max(0, col - 1); j <= std::min(cntCols_ - 1, col + 1); j++) {
            if (std::cmp_equal(i, row) && std::cmp_equal(j, col))
                continue;
            auto neighbor_idx = toIndex(i, j);
            neighbors.push_back(neighbor_idx);
            if (isMine(neighbor_idx))
                cntMines++;
        }
    }
    return {cntMines, neighbors};
}

void Board::reset() {
    clearMines();
    cellStates_.reset();
    cntRevealed_ = 0;
    cntFlags_ = 0;
}

bool Board::isMine(uint16_t idx) const { return mines_[idx]; }

bool Board::isRevealed(uint16_t idx) const { return getCellstate(idx) == Cellstate::Revealed; }

bool Board::isFlagged(uint16_t idx) const { return getCellstate(idx) == Cellstate::Flagged; }
