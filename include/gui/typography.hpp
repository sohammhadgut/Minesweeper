#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <limits>
#include <string>
#include <tuple>

#if defined(MINESWEEPER_HAS_SFML)
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Text.hpp>
#endif

namespace gui::typography {
enum class HAlign { Left, Center, Right };
enum class VAlign { Top, Center, Bottom };

struct TextLineMetrics {
    float left_bearing = 0.0F;
    float ink_width = 0.0F;
    float ink_height = 0.0F;
    float ascent = 0.0F;
    float descent = 0.0F;
};

struct TextPlacement {
    float x = 0.0F;
    float baseline_y = 0.0F;
    bool fits = true;
};

[[nodiscard]] inline float textBaselineOffset(float ascent, float descent,
                                               float box_height) noexcept {
    const float line_height = ascent + descent;
    return (box_height - line_height) * 0.5F + ascent;
}

[[nodiscard]] inline TextPlacement place_text(const TextLineMetrics& metrics,
                                               float box_left, float box_top,
                                               float box_width, float box_height,
                                               HAlign horizontal, VAlign vertical,
                                               float padding = 0.0F) noexcept {
    float x = box_left + padding - metrics.left_bearing;
    if (horizontal == HAlign::Center) {
        x = box_left + (box_width - metrics.ink_width) * 0.5F - metrics.left_bearing;
    } else if (horizontal == HAlign::Right) {
        x = box_left + box_width - padding -
            (metrics.left_bearing + metrics.ink_width);
    }
    const float line_height = metrics.ascent + metrics.descent;
    float baseline = box_top + textBaselineOffset(metrics.ascent, metrics.descent, box_height);
    if (vertical == VAlign::Top) baseline = box_top + padding + metrics.ascent;
    if (vertical == VAlign::Bottom) baseline = box_top + box_height - padding - metrics.descent;
    return {std::round(x), std::round(baseline),
            line_height <= box_height - 2.0F * padding &&
            metrics.ink_height <= line_height + 1.0F &&
            metrics.ink_width <= box_width - 2.0F * padding};
}

#if defined(MINESWEEPER_HAS_SFML)
[[nodiscard]] inline TextLineMetrics textLineMetrics(const sf::Font& font,
                                                     unsigned int character_size) {
    using Key = std::tuple<const sf::Font*, std::string, unsigned int>;
    static std::map<Key, TextLineMetrics> cache;
    const Key key{&font, font.getInfo().family, character_size};
    const auto found = cache.find(key);
    if (found != cache.end()) return found->second;
    const sf::FloatRect cap = font.getGlyph(U'H', character_size, false).bounds;
    const sf::FloatRect descender = font.getGlyph(U'g', character_size, false).bounds;
    const float ascent = std::max(1.0F, -cap.top);
    const float descent = std::max(1.0F, descender.top + descender.height);
    const TextLineMetrics metrics{0.0F, 0.0F, 0.0F, ascent, descent};
    cache.emplace(key, metrics);
    return metrics;
}

[[nodiscard]] inline float textBaselineOffset(const sf::Font& font,
                                              unsigned int character_size) {
    const TextLineMetrics metrics = textLineMetrics(font, character_size);
    return metrics.ascent;
}

[[nodiscard]] inline float textBaselineOffset(const sf::Font& font,
                                              unsigned int character_size,
                                              float box_height) {
    const TextLineMetrics metrics = textLineMetrics(font, character_size);
    return textBaselineOffset(metrics.ascent, metrics.descent, box_height);
}

[[nodiscard]] inline bool placeText(sf::Text& text, const sf::FloatRect& box,
                                    HAlign horizontal = HAlign::Left,
                                    VAlign vertical = VAlign::Center,
                                    float padding = 0.0F,
                                    float baseline_override = std::numeric_limits<float>::quiet_NaN()) {
    const sf::Font* font = text.getFont();
    if (font == nullptr) return false;
    const sf::FloatRect ink = text.getLocalBounds();
    TextLineMetrics metrics = textLineMetrics(*font, text.getCharacterSize());
    metrics.left_bearing = ink.left;
    metrics.ink_width = ink.width;
    metrics.ink_height = ink.height;
    const TextPlacement placement = place_text(metrics, box.left, box.top,
        box.width, box.height, horizontal, vertical, padding);
    const float baseline = std::isfinite(baseline_override)
        ? std::round(baseline_override) : placement.baseline_y;
    text.setPosition(placement.x, baseline - static_cast<float>(text.getCharacterSize()));
    return placement.fits;
}
#endif

inline constexpr bool BOARD_DIGITS_USE_SCRIPT = false;
inline constexpr float script_font_size_multiplier = 1.10F;
inline constexpr unsigned int title = 56U;
inline constexpr unsigned int heading = 40U;
inline constexpr unsigned int hud_counter = 34U;
inline constexpr unsigned int button = 28U;
inline constexpr unsigned int dropdown_item = 26U;
inline constexpr unsigned int body = 24U;
inline constexpr unsigned int small_label = 20U;
}  // namespace gui::typography
