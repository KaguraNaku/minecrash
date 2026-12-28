#pragma once

#include <cstdint>
#include <limits>
#include <optional>

// Board's constructor exposes its precondition only as an assertion. Validate
// user input before narrowing it or constructing a board, including in Release.
struct CustomBoard {
    int rows;
    int cols;
    int mines;

    static constexpr int minSide = 2;
    static constexpr int maxSide = std::numeric_limits<std::uint8_t>::max();
    static constexpr int minMines = 1;

    static constexpr std::optional<int> maxMines(int rows, int cols) {
        if (rows < minSide || rows > maxSide || cols < minSide || cols > maxSide)
            return std::nullopt;
        const int maximum = (rows - 1) * (cols - 1) - 1;
        if (maximum < minMines)
            return std::nullopt;
        return maximum;
    }

    [[nodiscard]] constexpr bool valid() const {
        const auto maximum = maxMines(rows, cols);
        return maximum && mines >= minMines && mines <= *maximum;
    }
};
