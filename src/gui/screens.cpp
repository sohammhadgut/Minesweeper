#include "gui/screens.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace gui {

std::string custom_density_label(int columns, int rows, int mines) {
    const int cells = std::max(0, columns) * std::max(0, rows);
    const float density = cells == 0 ? 0.0F
        : 100.0F * static_cast<float>(std::max(0, mines)) / static_cast<float>(cells);
    std::ostringstream output;
    output << cells << " cells, " << std::fixed << std::setprecision(1) << density << "% mines";
    return output.str();
}

std::vector<HomeButton> ScreenLayout::home_buttons(float width, bool has_save, float height) {
    const float button_width = std::clamp(width * 0.38F, 300.0F, 420.0F);
    const float left = (width - button_width) * 0.5F;
    constexpr float button_height = 48.0F;
    constexpr float gap = 20.0F;
    const float start = height * 0.13F + 72.0F;
    std::vector<HomeButton> buttons;
    if (has_save) {
        buttons.push_back({HomeAction::Continue, {left, start, button_width, button_height}, "Continue"});
    }
    const float offset = has_save ? button_height + gap : 0.0F;
    buttons.push_back({HomeAction::NewGame, {left, start + offset, button_width, button_height}, "New Game"});
    buttons.push_back({HomeAction::Stats, {left, start + offset + button_height + gap, button_width, button_height}, "Stats"});
    buttons.push_back({HomeAction::Settings, {left, start + offset + 2.0F * (button_height + gap), button_width, button_height}, "Settings"});
    return buttons;
}

HomeAction ScreenLayout::home_hit(float x, float y, float width, float height, bool has_save) {
    for (const HomeButton& button : home_buttons(width, has_save, height)) {
        if (button.rect.contains(x, y)) {
            return button.action;
        }
    }
    return HomeAction::None;
}

ScreenRect ScreenLayout::fit_button(float width) noexcept {
    return {width - 160.0F, 12.0F, 140.0F, 34.0F};
}

ScreenRect ScreenLayout::difficulty_button(float width, bool in_game) noexcept {
    const float scale = std::clamp(width / 1024.0F, 0.65F, 1.4F);
    return in_game ? ScreenRect{205.0F * scale, 12.0F * scale, 220.0F * scale, 34.0F * scale}
                   : home_difficulty_button(width, 720.0F, false);
}

ScreenRect ScreenLayout::home_difficulty_button(float width, float height,
                                                bool has_save) noexcept {
    const auto buttons = home_buttons(width, has_save, height);
    const float button_width = std::clamp(width * 0.38F, 300.0F, 420.0F);
    const float left = (width - button_width) * 0.5F;
    const float top = buttons.empty() ? height * 0.13F + 72.0F
        : buttons.back().rect.top + buttons.back().rect.height + 20.0F;
    return {left, top, button_width, 48.0F};
}

ScreenRect ScreenLayout::difficulty_option(float width, bool in_game, std::size_t index,
                                            float height, bool has_save) noexcept {
    const float viewport_height = std::max(100.0F, height - 112.0F);
    const DropdownLayout layout = dropdown_layout(width, height, in_game, 350.0F,
        dropdown_row_height(viewport_height, 2), has_save);
    return index < layout.items.size() ? layout.items[index] : ScreenRect{};
}

float ScreenLayout::dropdown_row_height(float viewport_height,
                                        int text_size_level) noexcept {
    const float text_scale = text_size_level == 1 ? 0.78F
        : text_size_level == 2 ? 0.92F : 1.12F;
    const float ui_scale = viewport_height / 720.0F * text_scale;
    const float item_size = std::max(14.0F, std::round(26.0F * ui_scale * 1.10F));
    return std::max(36.0F, item_size + 20.0F);
}

DropdownLayout ScreenLayout::dropdown_layout(float width, float height, bool in_game,
                                              float measured_item_width,
                                              float row_height, bool has_save) {
    DropdownLayout result;
    const ScreenRect anchor = in_game ? difficulty_button(width, true)
        : home_difficulty_button(width, height, has_save);
    constexpr float horizontal_padding = 9.0F;
    constexpr float vertical_padding = 7.0F;
    constexpr std::size_t item_count = 5U;
    const float list_width = std::min(width - 16.0F,
        std::max(anchor.width, measured_item_width + horizontal_padding * 2.0F + 18.0F));
    const float list_height = row_height * static_cast<float>(item_count) +
                              vertical_padding * 2.0F;
    const bool below_fits = anchor.top + anchor.height + list_height <= height - 8.0F;
    result.opens_up = !below_fits && anchor.top >= list_height + 8.0F;
    float left = std::clamp(anchor.left, 8.0F, std::max(8.0F, width - list_width - 8.0F));
    float top = result.opens_up ? anchor.top - list_height : anchor.top + anchor.height;
    top = std::clamp(top, 8.0F, std::max(8.0F, height - list_height - 8.0F));
    result.container = {left, top, list_width, list_height};
    for (std::size_t index = 0U; index < item_count; ++index) {
        result.items.push_back({left + horizontal_padding,
            top + vertical_padding + static_cast<float>(index) * row_height,
            list_width - 2.0F * horizontal_padding, row_height});
    }
    return result;
}

ScreenRect ScreenLayout::settings_pill(float width, float height, std::size_t index) noexcept {
    if (index >= 5U) return {};
    constexpr float pill_height = 42.0F;
    constexpr float gap = 14.0F;
    const float pill_width = std::clamp(width * 0.46F, 340.0F, 500.0F);
    const float left = (width - pill_width) * 0.5F;
    const float top = height * 0.20F + static_cast<float>(index) * (pill_height + gap);
    return {left, top, pill_width, pill_height};
}

ScreenRect ScreenLayout::settings_reset_button(float width, float height) noexcept {
    const ScreenRect last_pill = settings_pill(width, height, 4U);
    return {(width - 220.0F) * 0.5F, last_pill.top + last_pill.height + 24.0F,
            220.0F, 42.0F};
}

ScreenRect ScreenLayout::settings_return_label(float width, float height) noexcept {
    const ScreenRect reset = settings_reset_button(width, height);
    return {0.0F, reset.top + reset.height + 24.0F, width, 24.0F};
}

ScreenRect ScreenLayout::text_size_button(float width, float height) noexcept {
    return settings_pill(width, height, 4U);
}

ScreenRect ScreenLayout::mode_pill(float width, float height) noexcept {
    const float scale = std::clamp(height / 720.0F, 0.8F, 1.5F);
    const float pill_width = 180.0F * scale;
    const float pill_height = 66.0F * scale;
    return {(width - pill_width) * 0.5F, height - pill_height - 10.0F * scale,
            pill_width, pill_height};
}

ScreenRect ScreenLayout::custom_panel(float width, float height) noexcept {
    const float panel_width = std::max(360.0F, std::min(680.0F, width - 32.0F));
    const float panel_height = std::max(420.0F, std::min(500.0F, height - 24.0F));
    return {(width - panel_width) * 0.5F, (height - panel_height) * 0.5F,
            panel_width, panel_height};
}

ScreenRect ScreenLayout::custom_label(float width, float height, std::size_t index) noexcept {
    const ScreenRect panel = custom_panel(width, height);
    return {panel.left + 20.0F, panel.top + 96.0F + static_cast<float>(index) * 56.0F,
            92.0F, 38.0F};
}

ScreenRect ScreenLayout::custom_field(float width, float height, std::size_t index) noexcept {
    const ScreenRect panel = custom_panel(width, height);
    return {panel.left + 172.0F, panel.top + 96.0F + static_cast<float>(index) * 56.0F,
            108.0F, 38.0F};
}

ScreenRect ScreenLayout::custom_minus(float width, float height, std::size_t index) noexcept {
    const ScreenRect field = custom_field(width, height, index);
    return {field.left - 44.0F, field.top + 2.0F, 36.0F, 36.0F};
}

ScreenRect ScreenLayout::custom_plus(float width, float height, std::size_t index) noexcept {
    const ScreenRect field = custom_field(width, height, index);
    return {field.left + field.width + 8.0F, field.top + 2.0F, 36.0F, 36.0F};
}

ScreenRect ScreenLayout::custom_start(float width, float height) noexcept {
    const ScreenRect panel = custom_panel(width, height);
    return {panel.left + panel.width * 0.54F, panel.top + panel.height - 58.0F,
            panel.width * 0.40F, 40.0F};
}

ScreenRect ScreenLayout::custom_reset(float width, float height) noexcept {
    const ScreenRect panel = custom_panel(width, height);
    return {panel.left + panel.width * 0.06F, panel.top + panel.height - 58.0F,
            panel.width * 0.40F, 40.0F};
}

ScreenRect ScreenLayout::custom_close(float width, float height) noexcept {
    const ScreenRect panel = custom_panel(width, height);
    return {panel.left + panel.width - 40.0F, panel.top + 12.0F, 28.0F, 28.0F};
}

std::vector<HintChip> ScreenLayout::hint_chips(
    float width, float height, bool in_game,
    const std::function<float(const std::string&, bool)>& measure) {
    struct Label { std::string key; std::string action; float key_width; float action_width; float width; };
    const std::vector<std::pair<std::string, std::string>> text = in_game
        ? std::vector<std::pair<std::string, std::string>>{{"H", "Hint"}, {"N", "New"},
            {"X", "Mode"}, {"V", "Level"}, {"+/-", "Zoom"}, {"0", "Fit"},
            {"T", "Theme"}, {"Esc", "Menu"}}
        : std::vector<std::pair<std::string, std::string>>{{"N", "New game"}, {"V", "Level"},
            {"T", "Theme"}, {"Esc", "Menu"}};
    const auto measure_text = [&measure](const std::string& value, bool bold) {
        return measure ? measure(value, bold) : static_cast<float>(value.size()) * 8.0F;
    };
    constexpr float chip_height = 34.0F;
    constexpr float key_padding = 8.0F;
    constexpr float chip_padding = 8.0F;
    constexpr float inner_gap = 8.0F;
    std::vector<Label> labels;
    labels.reserve(text.size());
    for (const auto& [key, action] : text) {
        const float key_width = measure_text(key, true);
        const float action_width = measure_text(action, false);
        const float cap_width = std::max(chip_height - 8.0F, key_width + key_padding * 2.0F);
        labels.push_back({key, action, key_width, action_width,
            chip_padding + cap_width + inner_gap + action_width + chip_padding});
    }
    const float gap = 8.0F;
    const float margin = 16.0F;
    std::vector<std::vector<Label>> rows(1U);
    float current_width = 0.0F;
    for (const Label& label : labels) {
        const float needed = label.width + (rows.back().empty() ? 0.0F : gap);
        if (!rows.back().empty() && current_width + needed > width - margin * 2.0F) {
            rows.emplace_back();
            current_width = 0.0F;
        }
        rows.back().push_back(label);
        current_width += label.width + (rows.back().size() == 1U ? 0.0F : gap);
    }
    const float row_gap = 6.0F;
    const float bottom = height - (in_game ? 114.0F : 16.0F);
    std::vector<HintChip> result;
    for (std::size_t row = 0U; row < rows.size(); ++row) {
        float row_width = 0.0F;
        for (const Label& label : rows[row]) row_width += label.width;
        row_width += gap * static_cast<float>(rows[row].size() - 1U);
        float x = (width - row_width) * 0.5F;
        const float y = bottom - chip_height - static_cast<float>(rows.size() - row - 1U) *
                        (chip_height + row_gap);
        for (const Label& label : rows[row]) {
            const float cap_width = std::max(chip_height - 8.0F,
                label.key_width + key_padding * 2.0F);
            const ScreenRect chip{x, y, label.width, chip_height};
            const ScreenRect key{x + chip_padding, y + 4.0F, cap_width, chip_height - 8.0F};
            const ScreenRect action_box{key.left + key.width + inner_gap, y + 4.0F,
                label.action_width, chip_height - 8.0F};
            result.push_back({chip, key, action_box, label.key, label.action, row,
                              chip_height * 0.5F});
            x += label.width + gap;
        }
    }
    return result;
}

ScreenRect ScreenLayout::stats_tab(float width, std::size_t index) noexcept {
    const float tab_width = 210.0F;
    const float left = (width - 2.0F * tab_width - 10.0F) * 0.5F;
    return {left + static_cast<float>(index) * (tab_width + 10.0F), 126.0F, tab_width, 42.0F};
}

ScreenRect ScreenLayout::stats_level_previous(float width) noexcept {
    return {width * 0.5F - 180.0F, 178.0F, 44.0F, 38.0F};
}

ScreenRect ScreenLayout::stats_level_next(float width) noexcept {
    return {width * 0.5F + 136.0F, 178.0F, 44.0F, 38.0F};
}

ScreenRect ScreenLayout::reset_stats_button(float width, float height) noexcept {
    return {(width - 190.0F) * 0.5F, height - 105.0F, 190.0F, 40.0F};
}

ScreenRect ScreenLayout::reset_cancel_button(float width, float height) noexcept {
    return {width * 0.5F - 135.0F, height * 0.5F + 40.0F, 110.0F, 40.0F};
}

ScreenRect ScreenLayout::reset_confirm_button(float width, float height) noexcept {
    return {width * 0.5F + 25.0F, height * 0.5F + 40.0F, 110.0F, 40.0F};
}

ScreenRect ScreenLayout::difficulty_cancel_button(float width, float height) noexcept {
    return reset_cancel_button(width, height);
}

ScreenRect ScreenLayout::difficulty_confirm_button(float width, float height) noexcept {
    return reset_confirm_button(width, height);
}

}  // namespace gui
