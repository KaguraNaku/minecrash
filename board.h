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
    uint16_t cntRevealed_{};
    uint16_t cntFlags_{};
    std::vector<bool> mines_;
    static constexpr auto bits_ = std::bit_width(static_cast<unsigned>(Cellstate::Count) - 1u);
    SuperBoolVector<bits_> cellStates_;

public:
    explicit Board(uint8_t r, uint8_t c, uint16_t m);
    [[nodiscard]] static constexpr bool isValidConfig(uint8_t r, uint8_t c, uint16_t m) {
        return r > 1 && c > 1 && m > 0 && m < (r - 1) * (c - 1);
    }
    [[nodiscard]] uint8_t getRows() const;
    [[nodiscard]] uint8_t getCols() const;
    [[nodiscard]] uint16_t getMineCount() const;
    [[nodiscard]] std::inplace_vector<uint16_t, 8> getDetonatedMines(uint16_t idx) const;
    [[nodiscard]] uint16_t getRevealedCount() const;
    [[nodiscard]] uint16_t getFlagCount() const;
    [[nodiscard]] int getMineCounter() const;
    [[nodiscard]] Cellstate getCellstate(uint16_t idx) const;
    void setCellstate(uint16_t idx, Cellstate state);
    [[nodiscard]] std::pair<uint8_t, uint8_t> toCoordinate(uint16_t idx) const;
    [[nodiscard]] uint16_t toIndex(uint8_t row, uint8_t col) const;
    void placeMines();
    [[nodiscard]] std::pair<uint8_t, std::inplace_vector<uint16_t, 8>>
    getNeighbors(uint16_t idx) const;
    void resetCellStates();
    [[nodiscard]] bool isMine(uint16_t idx) const;
    [[nodiscard]] bool isRevealed(uint16_t idx) const;
    [[nodiscard]] bool isFlagged(uint16_t idx) const;
};
