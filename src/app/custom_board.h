#pragma once

#include "board.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <ranges>
#include <utility>

struct CustomBoard {
    int rows;
    int cols;
    int mines;

    [[nodiscard]] constexpr bool valid() const {
        // QSpinBox values are ints. Reject overflow before converting to Board's types.
        return std::in_range<uint8_t>(rows) && std::in_range<uint8_t>(cols) &&
               std::in_range<uint16_t>(mines) &&
               Board::isValidConfig(static_cast<uint8_t>(rows), static_cast<uint8_t>(cols),
                                    static_cast<uint16_t>(mines));
    }

    // For fixed dimensions the valid positive mine counts form a prefix.
    // Query its endpoint for the display without duplicating Board's formula.
    static constexpr std::optional<int> maxMines(int rows, int cols) {
        const auto counts = std::views::iota(1, std::numeric_limits<uint16_t>::max() + 1);
        const auto end = std::ranges::partition_point(
            counts, [=](int count) { return CustomBoard{rows, cols, count}.valid(); });
        if (end == counts.begin())
            return std::nullopt;
        return *(end - 1);
    }
};
