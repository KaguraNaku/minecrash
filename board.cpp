#include "board.h"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <random>
#include <utility>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <stdexcept>
#include <string>
// bcrypt.h depends on Windows SDK types declared by windows.h.
// clang-format off
#include <windows.h>
#include <bcrypt.h>
// clang-format on
#elif defined(__APPLE__)
#include <stdlib.h>
#elif defined(__linux__)
#include <cerrno>
#include <sys/random.h>
#include <system_error>
#endif

namespace {
#if defined(_WIN32) || defined(__APPLE__) || defined(__linux__)
class SystemRandom {
public:
    using result_type = uint32_t;
    static constexpr result_type min() { return 0; }
    static constexpr result_type max() { return UINT32_MAX; }

    result_type operator()() const {
#if defined(_WIN32)
        result_type value;
        const NTSTATUS status = ::BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(&value),
                                                  sizeof(value), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        if (!BCRYPT_SUCCESS(status))
            throw std::runtime_error("BCryptGenRandom failed, NTSTATUS " + std::to_string(status));
        return value;
#elif defined(__APPLE__)
        return ::arc4random();
#else
        result_type value;
        if (::getentropy(&value, sizeof(value)) != 0)
            throw std::system_error(errno, std::generic_category(), "getentropy");
        return value;
#endif
    }
};
#else
using SystemRandom = std::random_device;
#endif
} // namespace

Board::Board(uint8_t r, uint8_t c, uint16_t m)
    : cntRows_(r), cntCols_(c), cntMines_(m), mines_(std::size_t{r} * c, false),
      cellStates_(mines_.size()) {
    assert(isValidConfig(r, c, m));
}

uint8_t Board::getRows() const { return cntRows_; }

uint8_t Board::getCols() const { return cntCols_; }

uint16_t Board::getMineCount() const { return cntMines_; }

std::inplace_vector<uint16_t, 8> Board::getDetonatedMines(uint16_t idx) const {
    auto [cntMines, neighbors] = getNeighbors(idx);
    std::erase_if(neighbors, [this](uint16_t i) { return !isMine(i) || isFlagged(i); });
    return neighbors;
}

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
    SystemRandom random;
    const auto cells = mines_.size();
    const bool sampleMines = cntMines_ <= cells / 2;
    const auto count = sampleMines ? cntMines_ : cells - cntMines_;
    std::ranges::fill(mines_, !sampleMines);

    // Floyd's algorithm: on a collision, select the newly added index instead.
    for (auto i = cells - count; i < cells; ++i) {
        const auto candidate = std::uniform_int_distribution<std::size_t>(0, i)(random);
        const auto selected = mines_[candidate] == sampleMines ? i : candidate;
        mines_[selected] = sampleMines;
    }
}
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

void Board::resetCellStates() {
    cellStates_.reset();
    cntRevealed_ = 0;
    cntFlags_ = 0;
}

bool Board::isMine(uint16_t idx) const { return mines_[idx]; }

bool Board::isRevealed(uint16_t idx) const { return getCellstate(idx) == Cellstate::Revealed; }

bool Board::isFlagged(uint16_t idx) const { return getCellstate(idx) == Cellstate::Flagged; }
