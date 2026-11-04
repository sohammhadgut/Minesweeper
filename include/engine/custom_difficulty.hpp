#pragma once

#include <algorithm>
#include <string>

namespace engine {

inline constexpr int kCustomMinColumns = 5;
inline constexpr int kCustomMaxColumns = 50;
inline constexpr int kCustomMinRows = 5;
inline constexpr int kCustomMaxRows = 30;
inline constexpr int kCustomMaxDensityPercent = 25;

[[nodiscard]] inline int custom_mine_limit(int columns, int rows) noexcept {
    const int cells = columns * rows;
    return std::max(0, std::min(cells - 9, cells * kCustomMaxDensityPercent / 100));
}

[[nodiscard]] inline bool valid_custom_dimensions(int columns, int rows) noexcept {
    return columns >= kCustomMinColumns && columns <= kCustomMaxColumns &&
           rows >= kCustomMinRows && rows <= kCustomMaxRows;
}

[[nodiscard]] inline bool valid_custom_difficulty(int columns, int rows, int mines) noexcept {
    return valid_custom_dimensions(columns, rows) && mines >= 1 &&
           mines <= custom_mine_limit(columns, rows);
}

}  // namespace engine
