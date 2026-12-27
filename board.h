#pragma once

#include "super_boolvector.h"
#include <bit>
#include <inplace_vector>
#include <stdint.h>
#include <utility>
#include <vector>

enum class Cellstate : uint8_t {
    Hidden = 0b00,
    Flagged = 0b01,
    Questioned = 0b10,
    Revealed = 0b11,
    Count
};
class Board {
private:
    uint8_t cntRows_;
    uint8_t cntCols_;
    uint16_t cntMines_;
    std::vector<bool> mines_;
    static constexpr auto bits_ = std::bit_width(static_cast<unsigned>(Cellstate::Count) - 1u);
    SuperBoolVector<bits_> cellStates_;

public:
    explicit Board(uint8_t r, uint8_t c, uint16_t m);
    uint8_t getRows() const;
    uint8_t getCols() const;
    uint16_t getMineCount() const;
    uint16_t getRevealedCount() const;
    uint16_t getFlagCount() const;
    int16_t getMineCounter() const;
    Cellstate getCellstate(uint16_t idx) const;
    void setCellstate(uint16_t idx, Cellstate state);
    std::pair<uint8_t, uint8_t> toCoordinate(uint16_t idx) const;
    uint16_t toIndex(uint8_t row, uint8_t col) const;
    void placeMines();
    void clearMines();
    std::pair<uint8_t, std::inplace_vector<uint16_t, 8>> getNeighbors(uint16_t idx) const;
    void reset();
    bool isMine(uint16_t idx) const;
    bool isRevealed(uint16_t idx) const;
    bool isFlagged(uint16_t idx) const;
};
