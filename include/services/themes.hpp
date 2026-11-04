#pragma once

#include "ds/hash_map.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace services {

struct Color {
    std::uint8_t red = 0U;
    std::uint8_t green = 0U;
    std::uint8_t blue = 0U;
    std::uint8_t alpha = 255U;
};

struct Palette {
    Color background;
    Color surface;
    Color tile_hidden;
    Color tile_revealed;
    Color text;
    Color mine;
    Color flag;
    Color accent;
    std::array<Color, 8> numbers{};
};

/**
 * Purpose: provide six named palettes through the required hand-written hash
 * map, including light, dark, and four colour themes.
 * Invariants: every built-in name maps to a complete palette; current_name is
 * always one of the registered names after successful selection.
 * Public complexity: construction is O(T), palette lookup and selection are
 * average O(1), names is O(T), and storage is O(T), where T is theme count.
 * Syllabus unit: Unit 6.
 */
class ThemeRegistry {
public:
    ThemeRegistry();

    [[nodiscard]] const Palette* find(const std::string& name) const noexcept;
    [[nodiscard]] bool select(const std::string& name) noexcept;
    [[nodiscard]] const Palette& current() const noexcept;
    [[nodiscard]] const std::string& current_name() const noexcept { return current_name_; }
    [[nodiscard]] std::vector<std::string> names() const;

private:
    ds::HashMap<std::string, Palette> palettes_;
    std::string current_name_ = "light";
};

}  // namespace services
