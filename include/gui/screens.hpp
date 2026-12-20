#pragma once

#include <string>
#include <functional>
#include <vector>

namespace gui {

struct ScreenRect {
    float left = 0.0F;
    float top = 0.0F;
    float width = 0.0F;
    float height = 0.0F;

    [[nodiscard]] bool contains(float x, float y) const noexcept {
        return x >= left && x <= left + width && y >= top && y <= top + height;
    }
};

enum class HomeAction { None, Continue, NewGame, Difficulty, Stats, Settings };

struct HomeButton {
    HomeAction action = HomeAction::None;
    ScreenRect rect;
    std::string label;
};

struct HintChip {
    ScreenRect rect;
    ScreenRect key_rect;
    ScreenRect action_rect;
    std::string key;
    std::string action;
    std::size_t row = 0U;
    float baseline_offset = 0.0F;
};

struct DropdownLayout {
    ScreenRect container;
    std::vector<ScreenRect> items;
    bool opens_up = false;
};

[[nodiscard]] std::string custom_density_label(int columns, int rows, int mines);

/**
 * Purpose: provide deterministic, uncluttered layout rectangles for home and
 * game HUD controls without importing a graphics library.
 * Invariants: generated buttons do not overlap vertically and every game HUD
 * control is inside the viewport.
 * Public complexity: layout creation and hit testing are O(1) for home and
 * O(1) for the fixed HUD control set; storage is O(1).
 * Syllabus unit: Unit 2 (coordinate representation).
 */
class ScreenLayout {
public:
    [[nodiscard]] static std::vector<HomeButton> home_buttons(float width, bool has_save,
                                                              float height = 720.0F);
    [[nodiscard]] static HomeAction home_hit(float x, float y, float width, float height,
                                              bool has_save);
    [[nodiscard]] static ScreenRect fit_button(float width) noexcept;
    [[nodiscard]] static ScreenRect difficulty_button(float width, bool in_game) noexcept;
    [[nodiscard]] static ScreenRect home_difficulty_button(float width, float height,
                                                           bool has_save) noexcept;
    [[nodiscard]] static ScreenRect difficulty_option(float width, bool in_game,
        std::size_t index, float height = 720.0F, bool has_save = false) noexcept;
    [[nodiscard]] static float dropdown_row_height(float viewport_height,
                                                    int text_size_level) noexcept;
    [[nodiscard]] static DropdownLayout dropdown_layout(float width, float height,
        bool in_game, float measured_item_width, float row_height, bool has_save = false);
    [[nodiscard]] static ScreenRect settings_pill(float width, float height,
                                                  std::size_t index) noexcept;
    [[nodiscard]] static ScreenRect settings_reset_button(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect settings_return_label(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect text_size_button(float width,
                                                      float height = 720.0F) noexcept;
    [[nodiscard]] static ScreenRect mode_pill(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect custom_panel(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect custom_label(float width, float height, std::size_t index) noexcept;
    [[nodiscard]] static ScreenRect custom_field(float width, float height, std::size_t index) noexcept;
    [[nodiscard]] static ScreenRect custom_minus(float width, float height, std::size_t index) noexcept;
    [[nodiscard]] static ScreenRect custom_plus(float width, float height, std::size_t index) noexcept;
    [[nodiscard]] static ScreenRect custom_start(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect custom_reset(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect custom_close(float width, float height) noexcept;
    [[nodiscard]] static std::vector<HintChip> hint_chips(float width, float height, bool in_game,
        const std::function<float(const std::string&, bool)>& measure = {});
    [[nodiscard]] static ScreenRect stats_tab(float width, std::size_t index) noexcept;
    [[nodiscard]] static ScreenRect stats_level_previous(float width) noexcept;
    [[nodiscard]] static ScreenRect stats_level_next(float width) noexcept;
    [[nodiscard]] static ScreenRect reset_stats_button(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect reset_cancel_button(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect reset_confirm_button(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect difficulty_cancel_button(float width, float height) noexcept;
    [[nodiscard]] static ScreenRect difficulty_confirm_button(float width, float height) noexcept;
};

}  // namespace gui
