#include "app/controller.hpp"
#include "gui/camera.hpp"
#include "gui/input.hpp"
#include "gui/screens.hpp"
#include "gui/widgets.hpp"
#include "gui/typography.hpp"
#include "services/storage.hpp"

#include <cassert>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <thread>

namespace {

void test_rounded_geometry_and_hint_chip_layout() {
    assert(gui::custom_density_label(10, 10, 15) == "100 cells, 15.0% mines");
    const gui::RoundedRectGeometry pill = gui::rounded_rect_geometry(120.0F, 40.0F, 50.0F);
    assert(pill.radius == 20.0F);
    assert(pill.points.size() == 36U);
    float min_x = pill.points.front().x;
    float max_x = min_x;
    float min_y = pill.points.front().y;
    float max_y = min_y;
    for (const gui::Point2 point : pill.points) {
        min_x = std::min(min_x, point.x);
        max_x = std::max(max_x, point.x);
        min_y = std::min(min_y, point.y);
        max_y = std::max(max_y, point.y);
    }
    assert(min_x == 0.0F && min_y == 0.0F);
    assert(max_x == 120.0F && max_y == 40.0F);
    const gui::RoundedRectGeometry square = gui::rounded_rect_geometry(20.0F, 12.0F, 0.0F);
    assert(square.radius == 0.0F && square.points.size() == 4U);

    for (const auto dimensions : {std::pair<float, float>{800.0F, 600.0F},
                                  {1000.0F, 720.0F}, {1400.0F, 900.0F}}) {
        const float width = dimensions.first;
        const float height = dimensions.second;
        const auto chips = gui::ScreenLayout::hint_chips(width, height, true);
        assert(chips.size() == 8U);
        for (const auto& chip : chips) {
            assert(chip.rect.left >= 0.0F);
            assert(chip.rect.left + chip.rect.width <= width);
            assert(chip.rect.top >= 0.0F);
            assert(chip.rect.top + chip.rect.height <= height);
            assert(chip.rect.top + chip.rect.height <= height - 112.0F);
            assert(chip.key_rect.left >= chip.rect.left);
            assert(chip.key_rect.left + chip.key_rect.width < chip.action_rect.left);
            assert(chip.action_rect.left + chip.action_rect.width <= chip.rect.left + chip.rect.width);
            assert(chip.key_rect.top + chip.key_rect.height <= chip.rect.top + chip.rect.height);
            assert(chip.action_rect.top + chip.action_rect.height <= chip.rect.top + chip.rect.height);
            assert(chip.key_rect.top + chip.key_rect.height * 0.5F ==
                   chip.action_rect.top + chip.action_rect.height * 0.5F);
        }
        for (std::size_t i = 0U; i < chips.size(); ++i) {
            for (std::size_t j = i + 1U; j < chips.size(); ++j) {
                if (chips[i].row != chips[j].row) continue;
                assert(chips[i].rect.left + chips[i].rect.width <= chips[j].rect.left ||
                       chips[j].rect.left + chips[j].rect.width <= chips[i].rect.left);
            }
        }
    }
    const auto wrapped = gui::ScreenLayout::hint_chips(500.0F, 600.0F, true);
    bool has_second_row = false;
    for (const auto& chip : wrapped) has_second_row = has_second_row || chip.row > 0U;
    assert(has_second_row);
}

void test_all_theme_widget_colors_are_initialized() {
    services::ThemeRegistry themes;
    for (const std::string& name : themes.names()) {
        const services::Palette* palette = themes.find(name);
        assert(palette != nullptr);
        const std::array<services::Color, 16> colors{
            palette->background, palette->surface, palette->tile_hidden,
            palette->tile_revealed, palette->text, palette->mine, palette->flag,
            palette->accent, palette->numbers[0], palette->numbers[1],
            palette->numbers[2], palette->numbers[3], palette->numbers[4],
            palette->numbers[5], palette->numbers[6], palette->numbers[7]};
        for (const services::Color color : colors) {
            assert(color.alpha == 255U);
            assert(color.red != 0U || color.green != 0U || color.blue != 0U);
        }
    }
}

void test_shared_text_placement_baselines_and_alignment() {
    const float box_top = 70.0F;
    const float box_height = 40.0F;
    const auto make_metrics = [](float ink_left, float width, float ink_height) {
        return gui::typography::TextLineMetrics{ink_left, width, ink_height, 15.0F, 5.0F};
    };
    const std::array<gui::typography::TextLineMetrics, 5> variants{
        make_metrics(1.0F, 8.0F, 12.0F), make_metrics(0.0F, 6.0F, 12.0F),
        make_metrics(1.0F, 116.0F, 14.0F), make_metrics(0.0F, 25.0F, 13.0F),
        make_metrics(0.0F, 21.0F, 15.0F)};
    float baseline = -1.0F;
    for (const auto& metrics : variants) {
        const auto placed = gui::typography::place_text(metrics, 10.0F, box_top,
            220.0F, box_height, gui::typography::HAlign::Center,
            gui::typography::VAlign::Center);
        if (baseline < 0.0F) baseline = placed.baseline_y;
        assert(placed.baseline_y == baseline);
    }
    for (const auto& metrics : variants) {
        const float padding = 9.0F;
        const auto placed = gui::typography::place_text(metrics, 10.0F, box_top,
            220.0F, box_height, gui::typography::HAlign::Right,
            gui::typography::VAlign::Center, padding);
        assert(placed.x + metrics.left_bearing + metrics.ink_width == 221.0F);
    }
    const auto too_tall = gui::typography::place_text(make_metrics(0.0F, 12.0F, 22.0F),
        0.0F, 0.0F, 40.0F, 16.0F, gui::typography::HAlign::Left,
        gui::typography::VAlign::Center);
    assert(!too_tall.fits);
}

void test_table_and_dropdown_layout_geometry() {
    const gui::TableLayout table = gui::build_table_layout(20.0F, 660.0F,
        {{34.0F, 45.0F}, {60.0F, 91.0F}, {110.0F, 145.0F}}, 8.0F, 24.0F,
        18.0F, 5.0F);
    assert(table.columns.size() == 3U);
    assert(table.row_height >= 28.0F);
    assert(table.columns[0].left == 20.0F);
    for (std::size_t index = 0U; index < table.columns.size(); ++index) {
        assert(table.columns[index].width >= 0.0F);
        if (index > 0U) {
            const float gap = table.columns[index].left -
                (table.columns[index - 1U].left + table.columns[index - 1U].width);
            assert(gap >= 24.0F);
        }
    }
    assert(table.columns[2].width >= 145.0F + 16.0F);
    for (const auto dims : {std::pair<float, float>{800.0F, 600.0F},
                            {1000.0F, 720.0F}, {1400.0F, 900.0F}}) {
        for (const bool in_game : {false, true}) {
            const gui::DropdownLayout dropdown = gui::ScreenLayout::dropdown_layout(
                dims.first, dims.second, in_game, 350.0F, 36.0F);
            assert(dropdown.items.size() == 5U);
            assert(dropdown.container.left >= 0.0F && dropdown.container.top >= 0.0F);
            assert(dropdown.container.left + dropdown.container.width <= dims.first);
            assert(dropdown.container.top + dropdown.container.height <= dims.second);
            for (const gui::ScreenRect item : dropdown.items) {
                assert(item.left >= dropdown.container.left);
                assert(item.top >= dropdown.container.top);
                assert(item.left + item.width <= dropdown.container.left + dropdown.container.width);
                assert(item.top + item.height <= dropdown.container.top + dropdown.container.height);
            }
        }
    }
}

void test_home_and_settings_layout_responsiveness() {
    for (const auto dims : {std::pair<float, float>{800.0F, 600.0F},
                            {1000.0F, 720.0F}, {1400.0F, 900.0F}}) {
        const float width = dims.first;
        const float height = dims.second;
        for (const bool has_save : {false, true}) {
            const auto buttons = gui::ScreenLayout::home_buttons(width, has_save, height);
            assert(buttons.size() == (has_save ? 4U : 3U));
            const float expected_width = std::clamp(width * 0.38F, 300.0F, 420.0F);
            for (std::size_t i = 0U; i < buttons.size(); ++i) {
                assert(buttons[i].rect.width == expected_width);
                assert(buttons[i].rect.height == 48.0F);
                assert(buttons[i].rect.left >= 0.0F);
                assert(buttons[i].rect.left + buttons[i].rect.width <= width);
                if (i > 0U) {
                    const float gap = buttons[i].rect.top -
                        (buttons[i - 1U].rect.top + buttons[i - 1U].rect.height);
                    assert(gap == 20.0F);
                }
            }
            const gui::ScreenRect combo = gui::ScreenLayout::home_difficulty_button(
                width, height, has_save);
            assert(combo.left == buttons.front().rect.left);
            assert(combo.width == expected_width);
            assert(combo.height == 48.0F);
            assert(combo.top == buttons.back().rect.top + buttons.back().rect.height + 20.0F);
            assert(combo.top + combo.height < height - 50.0F);
        }

        const float expected_pill_width = std::clamp(width * 0.46F, 340.0F, 500.0F);
        std::array<gui::ScreenRect, 5> pills{};
        for (std::size_t index = 0U; index < pills.size(); ++index) {
            pills[index] = gui::ScreenLayout::settings_pill(width, height, index);
            assert(pills[index].width == expected_pill_width);
            assert(pills[index].height == 42.0F);
            assert(pills[index].left >= 0.0F);
            assert(pills[index].left + pills[index].width <= width);
            if (index > 0U) {
                assert(pills[index].top - (pills[index - 1U].top + pills[index - 1U].height) == 14.0F);
            }
        }
        const gui::ScreenRect reset = gui::ScreenLayout::settings_reset_button(width, height);
        const gui::ScreenRect back = gui::ScreenLayout::settings_return_label(width, height);
        assert(pills.back().top + pills.back().height < reset.top);
        assert(back.top >= reset.top + reset.height + 20.0F);
        assert(back.top + back.height <= height);
    }
}

void test_custom_panel_layout_bounds() {
    for (const auto dimensions : {std::pair<float, float>{800.0F, 600.0F},
                                  {1000.0F, 720.0F}}) {
        const float width = dimensions.first;
        const float height = dimensions.second - 112.0F;
        const gui::ScreenRect panel = gui::ScreenLayout::custom_panel(width, height);
        const std::array<gui::ScreenRect, 11> pieces{
            gui::ScreenLayout::custom_label(width, height, 0U),
            gui::ScreenLayout::custom_field(width, height, 0U),
            gui::ScreenLayout::custom_minus(width, height, 0U),
            gui::ScreenLayout::custom_plus(width, height, 0U),
            gui::ScreenLayout::custom_label(width, height, 1U),
            gui::ScreenLayout::custom_field(width, height, 1U),
            gui::ScreenLayout::custom_label(width, height, 2U),
            gui::ScreenLayout::custom_field(width, height, 2U),
            gui::ScreenLayout::custom_reset(width, height),
            gui::ScreenLayout::custom_start(width, height),
            gui::ScreenLayout::custom_close(width, height)};
        for (const gui::ScreenRect rect : pieces) {
            assert(rect.left >= panel.left && rect.top >= panel.top);
            assert(rect.left + rect.width <= panel.left + panel.width);
            assert(rect.top + rect.height <= panel.top + panel.height);
        }
        for (std::size_t i = 0U; i < pieces.size(); ++i) {
            for (std::size_t j = i + 1U; j < pieces.size(); ++j) {
                const bool overlap = pieces[i].left < pieces[j].left + pieces[j].width &&
                    pieces[j].left < pieces[i].left + pieces[i].width &&
                    pieces[i].top < pieces[j].top + pieces[j].height &&
                    pieces[j].top < pieces[i].top + pieces[i].height;
                assert(!overlap);
            }
        }
    }
}

class ScopedWorkingDirectory {
public:
    explicit ScopedWorkingDirectory(const std::string& name)
        : original_(std::filesystem::current_path()),
          path_(std::filesystem::temp_directory_path() / name) {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
        std::filesystem::current_path(path_);
    }
    ~ScopedWorkingDirectory() {
        std::filesystem::current_path(original_);
        std::filesystem::remove_all(path_);
    }

private:
    std::filesystem::path original_;
    std::filesystem::path path_;
};

void send_key(app::Controller& controller, gui::Key key, std::uint64_t timestamp) {
    controller.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
                       key, 0.0F, 0.0F, 0.0F, timestamp});
}

void click_cell(app::Controller& controller, int index, std::uint64_t& timestamp,
                gui::MouseButton button = gui::MouseButton::Left) {
    const auto coordinates = controller.game()->board().coordinates(index);
    const gui::RectI rectangle = controller.camera().cell_rect(coordinates.first, coordinates.second);
    const float x = static_cast<float>(rectangle.left + rectangle.right) * 0.5F;
    const float y = static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F;
    controller.handle({gui::InputEventType::MousePressed, button, gui::Key::Unknown,
                       x, y, 0.0F, timestamp++});
    if (button == gui::MouseButton::Left) {
        controller.handle({gui::InputEventType::MouseReleased, button, gui::Key::Unknown,
                           x, y, 0.0F, timestamp++});
    }
}

int find_hidden_cell(const app::Controller& controller, bool safe_only) {
    const engine::Game& game = *controller.game();
    for (int index = 0; index < static_cast<int>(game.board().cell_count()); ++index) {
        const engine::Cell& cell = game.board().cell(index);
        if (!cell.revealed && !cell.flagged && (!safe_only || !cell.mine)) {
            return index;
        }
    }
    return -1;
}

void click_point(app::Controller& controller, float x, float y, std::uint64_t& timestamp) {
    controller.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                       gui::Key::Unknown, x, y, 0.0F, timestamp++});
    controller.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                       gui::Key::Unknown, x, y, 0.0F, timestamp++});
}

void test_camera_math() {
    gui::Camera camera(10, 20, 10.0F, 100.0F, 100.0F);
    camera.set_viewport(100.0F, 100.0F);
    camera.fit_to_screen();
    assert(camera.zoom() > 0.0F);
    assert(camera.cell_at(camera.world_to_screen(0.5F, 0.5F)) == 0);
    assert(camera.cell_at(camera.world_to_screen(19.5F, 9.5F)) == 199);
    camera.zoom_at(2.0F, {50.0F, 50.0F});
    camera.pan(-10000.0F, -10000.0F);
    const gui::Vec2f pan = camera.pan_offset();
    assert(pan.x <= 0.0F && pan.y <= 0.0F);
    assert(camera.cell_visible(0, 10));
    assert(camera.visible_range().left >= 0 && camera.visible_range().top >= 0);
    camera.fit_to_screen();
    assert(camera.cell_visible(9, 19));
}

void test_input_mapping() {
    gui::InputTracker tracker;
    tracker.set_hold_duration_ms(300);
    auto command = tracker.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                                   gui::Key::Unknown, 10.0F, 20.0F, 0.0F, 100U});
    assert(command.type == gui::InputCommandType::None);
    command = tracker.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                              gui::Key::Unknown, 10.0F, 20.0F, 0.0F, 200U});
    assert(command.type == gui::InputCommandType::Reveal);
    (void)tracker.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                          gui::Key::Unknown, 10.0F, 20.0F, 0.0F, 300U});
    command = tracker.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                              gui::Key::Unknown, 10.0F, 20.0F, 0.0F, 700U});
    assert(command.type == gui::InputCommandType::Flag);
    command = tracker.handle({gui::InputEventType::MousePressed, gui::MouseButton::Right,
                              gui::Key::Unknown, 10.0F, 20.0F, 0.0F, 800U});
    assert(command.type == gui::InputCommandType::Flag);
    command = tracker.handle({gui::InputEventType::MouseWheel, gui::MouseButton::Left,
                              gui::Key::Unknown, 10.0F, 20.0F, 1.0F, 900U});
    assert(command.type == gui::InputCommandType::None);
    command = tracker.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
                              gui::Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 1000U});
    assert(command.type == gui::InputCommandType::ToggleDropdown);
    command = tracker.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
                              gui::Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 1001U,
                              U'\0', true});
    assert(command.type == gui::InputCommandType::None);
    (void)tracker.handle({gui::InputEventType::KeyReleased, gui::MouseButton::Left,
                          gui::Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 1002U});
}

void test_headless_controller() {
    ScopedWorkingDirectory directory("ds2003_phase5_headless_controller");
    app::Controller controller;
    controller.new_game(engine::difficulty_by_name("Easy"), 6060U);
    assert(controller.screen() == app::Screen::Game);
    const gui::RectI rectangle = controller.camera().cell_rect(4, 4);
    const float x = static_cast<float>(rectangle.left + rectangle.right) * 0.5F;
    const float y = static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F;
    controller.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                       gui::Key::Unknown, x, y, 0.0F, 1000U});
    controller.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                       gui::Key::Unknown, x, y, 0.0F, 1050U});
    assert(controller.game()->first_click_done());
    assert(controller.elapsed_ms() >= 0U);
    controller.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
                       gui::Key::Fit, 0.0F, 0.0F, 0.0F, 1150U});
    controller.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
                       gui::Key::Escape, 0.0F, 0.0F, 0.0F, 1200U});
    assert(controller.screen() == app::Screen::Home);
}

void test_click_mode_mapping_and_settings_persistence() {
    ScopedWorkingDirectory directory("ds2003_phase5_click_modes");
    app::Controller controller;
    assert(!controller.swapped_clicks());
    controller.new_game(engine::difficulty_by_name("Easy"), 7771U);
    std::uint64_t timestamp = 100U;
    click_cell(controller, controller.game()->board().index(4, 4), timestamp);
    int target = find_hidden_cell(controller, true);
    assert(target >= 0);
    click_cell(controller, target, timestamp, gui::MouseButton::Right);
    assert(controller.game()->board().cell(target).flagged);

    send_key(controller, gui::Key::ToggleClickMode, timestamp++);
    assert(controller.swapped_clicks());
    controller.new_game(engine::difficulty_by_name("Easy"), 7771U);
    assert(controller.swapped_clicks());
    click_cell(controller, controller.game()->board().index(4, 4), timestamp,
               gui::MouseButton::Right);
    target = find_hidden_cell(controller, true);
    assert(target >= 0);
    click_cell(controller, target, timestamp);
    assert(controller.game()->board().cell(target).flagged);

    target = find_hidden_cell(controller, true);
    assert(target >= 0);
    click_cell(controller, target, timestamp, gui::MouseButton::Right);
    assert(controller.game()->board().cell(target).revealed);

    app::Controller reloaded;
    assert(reloaded.swapped_clicks());
    target = find_hidden_cell(controller, true);
    assert(target >= 0);
    const auto coordinates = controller.game()->board().coordinates(target);
    const gui::RectI rectangle = controller.camera().cell_rect(coordinates.first, coordinates.second);
    controller.handle({gui::InputEventType::MouseMoved, gui::MouseButton::Left,
                       gui::Key::Unknown,
                       static_cast<float>(rectangle.left + rectangle.right) * 0.5F,
                       static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F,
                       0.0F, timestamp++});
}

void test_removed_shortcut_key_mapping_is_inert() {
    ScopedWorkingDirectory directory("ds2003_phase5_removed_shortcut");
    app::Controller controller;
    controller.new_game(engine::difficulty_by_name("Easy"), 77221U);
    const int index = controller.game()->board().index(4, 4);
    const auto status_before = controller.game()->status();
    const auto settings_before = controller.settings();
    const app::Screen screen_before = controller.screen();
    const engine::Cell cell_before = controller.game()->board().cell(index);
    // The former physical F key now arrives as Unknown and is intentionally ignored.
    send_key(controller, gui::Key::Unknown, 10U);
    assert(controller.game()->status() == status_before);
    assert(controller.game()->board().cell(index).flagged == cell_before.flagged);
    assert(controller.game()->board().cell(index).revealed == cell_before.revealed);
    assert(controller.settings().swapped_clicks == settings_before.swapped_clicks);
    assert(controller.screen() == screen_before);
}

void test_chording_uses_reveal_button_in_both_modes() {
    for (const bool swapped : {false, true}) {
        ScopedWorkingDirectory directory(swapped ? "ds2003_phase5_swapped_chord"
                                                  : "ds2003_phase5_default_chord");
        app::Controller controller;
        controller.new_game(engine::difficulty_by_name("Easy"), swapped ? 8332U : 8331U);
        std::uint64_t timestamp = 100U;
        if (swapped) send_key(controller, gui::Key::ToggleClickMode, timestamp++);
        click_cell(controller, controller.game()->board().index(4, 4), timestamp,
                   swapped ? gui::MouseButton::Right : gui::MouseButton::Left);
        int anchor = -1;
        for (int index = 0; index < static_cast<int>(controller.game()->board().cell_count()); ++index) {
            const auto& cell = controller.game()->board().cell(index);
            if (cell.revealed && cell.adjacent_mines > 0U) {
                for (const int neighbour : controller.game()->board().neighbours(index)) {
                    if (!controller.game()->board().cell(neighbour).revealed &&
                        !controller.game()->board().cell(neighbour).mine) {
                        anchor = index;
                        break;
                    }
                }
            }
            if (anchor >= 0) break;
        }
        assert(anchor >= 0);
        for (const int neighbour : controller.game()->board().neighbours(anchor)) {
            if (controller.game()->board().cell(neighbour).mine) {
                click_cell(controller, neighbour, timestamp,
                           swapped ? gui::MouseButton::Left : gui::MouseButton::Right);
            }
        }
        click_cell(controller, anchor, timestamp,
                   swapped ? gui::MouseButton::Right : gui::MouseButton::Left);
        assert(controller.game()->status() != engine::GameStatus::Lost);
    }
}

void test_difficulty_dropdown_and_confirmation() {
    ScopedWorkingDirectory directory("ds2003_phase5_difficulty_dropdown");
    app::Controller controller;
    const gui::ScreenRect home_combo = gui::ScreenLayout::difficulty_button(1024.0F, false);
    const float home_x = home_combo.left + home_combo.width * 0.5F;
    const float home_y = home_combo.top + home_combo.height * 0.5F;
    controller.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                       gui::Key::Unknown, home_x, home_y, 0.0F, 10U});
    controller.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                       gui::Key::Unknown, home_x, home_y, 0.0F, 20U});
    assert(controller.difficulty_dropdown_open());
    send_key(controller, gui::Key::Down, 30U);
    send_key(controller, gui::Key::Down, 40U);
    send_key(controller, gui::Key::Enter, 50U);
    assert(controller.difficulty().name == "Hard");
    assert(!controller.difficulty_dropdown_open());

    controller.new_game(engine::difficulty_by_name("Easy"), 8111U);
    std::uint64_t timestamp = 100U;
    click_cell(controller, controller.game()->board().index(4, 4), timestamp);
    const gui::ScreenRect game_combo = gui::ScreenLayout::difficulty_button(1024.0F, true);
    const float game_x = game_combo.left + game_combo.width * 0.5F;
    const float game_y = game_combo.top + game_combo.height * 0.5F;
    controller.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                       gui::Key::Unknown, game_x, game_y, 0.0F, timestamp++});
    controller.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                       gui::Key::Unknown, game_x, game_y, 0.0F, timestamp++});
    const gui::ScreenRect medium_option = gui::ScreenLayout::difficulty_option(1024.0F, true, 1U);
    const float option_x = medium_option.left + medium_option.width * 0.5F;
    const float option_y = medium_option.top + medium_option.height * 0.5F;
    controller.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                       gui::Key::Unknown, option_x, option_y, 0.0F, timestamp++});
    controller.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                       gui::Key::Unknown, option_x, option_y, 0.0F, timestamp++});
    assert(controller.difficulty_confirmation_open());
    send_key(controller, gui::Key::Enter, timestamp++);
    assert(controller.game()->board().difficulty().name == "Medium");
}

void test_v_dropdown_key_lifecycle_and_modal_guards() {
    ScopedWorkingDirectory directory("ds2003_phase5_v_dropdown");
    app::Controller controller;
    const auto press_v = [&controller](std::uint64_t time, bool repeated = false) {
        controller.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
            gui::Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, time, U'\0', repeated});
        controller.handle({gui::InputEventType::KeyReleased, gui::MouseButton::Left,
            gui::Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, time + 1U});
    };
    press_v(1U);
    assert(controller.difficulty_dropdown_open());
    assert(controller.redraw_requested());
    press_v(2U, true);
    assert(controller.difficulty_dropdown_open());
    press_v(4U);
    assert(!controller.difficulty_dropdown_open());
    press_v(5U);
    send_key(controller, gui::Key::Escape, 6U);
    assert(!controller.difficulty_dropdown_open());

    controller.new_game(engine::difficulty_by_name("Easy"), 7U);
    press_v(8U);
    assert(controller.difficulty_dropdown_open());
    press_v(10U);
    assert(!controller.difficulty_dropdown_open());

    controller.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
        gui::Key::Escape, 0.0F, 0.0F, 0.0F, 11U});
    press_v(12U);
    const gui::ScreenRect custom = gui::ScreenLayout::difficulty_option(1024.0F, false, 4U);
    std::uint64_t timestamp = 13U;
    click_point(controller, custom.left + custom.width * 0.5F,
                custom.top + custom.height * 0.5F, timestamp);
    assert(controller.custom_setup_open());
    const bool still_custom = controller.custom_setup_open();
    press_v(20U);
    assert(controller.custom_setup_open() == still_custom);
    assert(!controller.difficulty_dropdown_open());

    controller.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
        gui::Key::Escape, 0.0F, 0.0F, 0.0F, 21U});
    controller.new_game(engine::difficulty_by_name("Easy"), 22U);
    std::uint64_t game_time = 23U;
    click_cell(controller, controller.game()->board().index(4, 4), game_time);
    press_v(30U);
    const gui::ScreenRect medium = gui::ScreenLayout::difficulty_option(1024.0F, true, 1U);
    click_point(controller, medium.left + medium.width * 0.5F,
        medium.top + medium.height * 0.5F, game_time);
    assert(controller.pending_difficulty().has_value());
    press_v(40U);
    assert(controller.pending_difficulty().has_value());
    assert(!controller.difficulty_dropdown_open());
}

void test_custom_setup_typed_fields_and_start() {
    ScopedWorkingDirectory directory("ds2003_phase5_custom_setup");
    app::Controller controller;
    std::uint64_t timestamp = 10U;
    const gui::ScreenRect combo = gui::ScreenLayout::difficulty_button(1024.0F, false);
    click_point(controller, combo.left + combo.width * 0.5F,
                combo.top + combo.height * 0.5F, timestamp);
    const gui::ScreenRect custom = gui::ScreenLayout::difficulty_option(1024.0F, false, 4U);
    click_point(controller, custom.left + custom.width * 0.5F,
                custom.top + custom.height * 0.5F, timestamp);
    assert(controller.custom_setup_open());
    const float height = controller.camera().viewport_height();
    const gui::ScreenRect repeat = gui::ScreenLayout::custom_plus(1024.0F, height, 0U);
    controller.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
        gui::Key::Unknown, repeat.left + repeat.width * 0.5F,
        repeat.top + repeat.height * 0.5F, 0.0F, 100U});
    assert(controller.settings().custom_columns == 11);
    controller.handle({gui::InputEventType::MouseMoved, gui::MouseButton::Left,
        gui::Key::Unknown, repeat.left + repeat.width * 0.5F,
        repeat.top + repeat.height * 0.5F, 0.0F, 500U});
    controller.handle({gui::InputEventType::MouseMoved, gui::MouseButton::Left,
        gui::Key::Unknown, repeat.left + repeat.width * 0.5F,
        repeat.top + repeat.height * 0.5F, 0.0F, 583U});
    assert(controller.settings().custom_columns == 13);
    controller.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
        gui::Key::Unknown, repeat.left + repeat.width * 0.5F,
        repeat.top + repeat.height * 0.5F, 0.0F, 600U});
    controller.handle({gui::InputEventType::MouseMoved, gui::MouseButton::Left,
        gui::Key::Unknown, repeat.left + repeat.width * 0.5F,
        repeat.top + repeat.height * 0.5F, 0.0F, 1600U});
    assert(controller.settings().custom_columns == 13);
    const auto replace_field = [&](std::size_t index, char digit) {
        const gui::ScreenRect field = gui::ScreenLayout::custom_field(1024.0F, height, index);
        click_point(controller, field.left + field.width * 0.5F,
                    field.top + field.height * 0.5F, timestamp);
        send_key(controller, gui::Key::Backspace, timestamp++);
        send_key(controller, gui::Key::Backspace, timestamp++);
        gui::InputEvent text;
        text.type = gui::InputEventType::TextEntered;
        text.character = static_cast<char32_t>(digit);
        text.timestamp_ms = timestamp++;
        controller.handle(text);
    };
    replace_field(0U, '4');
    assert(!controller.custom_values_valid());
    replace_field(0U, '5');
    replace_field(1U, '5');
    assert(controller.custom_values_valid());
    const gui::ScreenRect start = gui::ScreenLayout::custom_start(1024.0F, height);
    click_point(controller, start.left + start.width * 0.5F,
                start.top + start.height * 0.5F, timestamp);
    assert(controller.game() != nullptr);
    assert(controller.game()->board().difficulty().name == "Custom");
    assert(controller.game()->board().columns() == 5);
    assert(controller.game()->board().rows() == 5);
    assert(controller.game()->board().mine_count() == 6);
    assert(controller.game()->status() == engine::GameStatus::Ready);

    const gui::ScreenRect game_combo = gui::ScreenLayout::difficulty_button(1024.0F, true);
    click_point(controller, game_combo.left + game_combo.width * 0.5F,
                game_combo.top + game_combo.height * 0.5F, timestamp);
    const gui::ScreenRect custom_option = gui::ScreenLayout::difficulty_option(1024.0F, true, 4U);
    click_point(controller, custom_option.left + custom_option.width * 0.5F,
                custom_option.top + custom_option.height * 0.5F, timestamp);
    assert(controller.custom_setup_open());
    const gui::ScreenRect columns = gui::ScreenLayout::custom_field(1024.0F, height, 0U);
    click_point(controller, columns.left + columns.width * 0.5F,
                columns.top + columns.height * 0.5F, timestamp);
    gui::InputEvent typed;
    typed.type = gui::InputEventType::TextEntered;
    typed.character = U'8';
    typed.timestamp_ms = timestamp++;
    controller.handle(typed);
    assert(controller.settings().custom_columns == 8);
    send_key(controller, gui::Key::Escape, timestamp++);
    assert(controller.settings().custom_columns == 5);
    assert(controller.custom_setup_open());
    send_key(controller, gui::Key::Escape, timestamp++);
    assert(!controller.custom_setup_open());

    // Make a first move so the game is in progress and starting Custom prompts for confirmation.
    click_cell(controller, controller.game()->board().index(0, 0), timestamp);
    const bool in_progress = controller.game()->status() == engine::GameStatus::Playing;
    click_point(controller, game_combo.left + game_combo.width * 0.5F,
                game_combo.top + game_combo.height * 0.5F, timestamp);
    click_point(controller, custom_option.left + custom_option.width * 0.5F,
                custom_option.top + custom_option.height * 0.5F, timestamp);
    const gui::ScreenRect start_again = gui::ScreenLayout::custom_start(1024.0F, height);
    click_point(controller, start_again.left + start_again.width * 0.5F,
                start_again.top + start_again.height * 0.5F, timestamp);
    if (in_progress) {
        assert(controller.difficulty_confirmation_open());
        send_key(controller, gui::Key::Enter, timestamp++);
    }
    assert(controller.game()->board().difficulty().columns == 5);
    assert(controller.game()->board().difficulty().rows == 5);
}

void test_settings_pills_route_actions_through_controller() {
    ScopedWorkingDirectory directory("ds2003_phase5_settings_pills");
    app::Controller controller;
    std::uint64_t timestamp = 10U;
    const auto home = gui::ScreenLayout::home_buttons(1024.0F, false, 720.0F);
    const auto settings_button = std::find_if(home.begin(), home.end(), [](const auto& button) {
        return button.action == gui::HomeAction::Settings;
    });
    assert(settings_button != home.end());
    click_point(controller, settings_button->rect.left + settings_button->rect.width * 0.5F,
        settings_button->rect.top + settings_button->rect.height * 0.5F, timestamp);
    assert(controller.screen() == app::Screen::Settings);

    const std::string old_theme = controller.settings().theme;
    const int old_hold = controller.settings().hold_duration_ms;
    const bool old_animations = controller.settings().animations;
    const double old_zoom = controller.settings().default_zoom;
    const bool old_large_text = controller.settings().large_text;
    for (std::size_t index = 0U; index < 5U; ++index) {
        const gui::ScreenRect pill = gui::ScreenLayout::settings_pill(1024.0F, 720.0F, index);
        click_point(controller, pill.left + pill.width * 0.5F,
            pill.top + pill.height * 0.5F, timestamp);
    }
    assert(controller.settings().theme != old_theme);
    assert(controller.settings().hold_duration_ms == old_hold + 50);
    assert(controller.settings().animations != old_animations);
    assert(controller.settings().default_zoom > old_zoom);
    assert(controller.settings().large_text != old_large_text);
    assert(controller.settings().text_size_level == 1);
}

void test_default_zoom_arrows_change_live_camera_zoom() {
    ScopedWorkingDirectory directory("ds2003_phase5_default_zoom_live");
    app::Controller controller;
    controller.new_game(engine::difficulty_by_name("Easy"), 7643U);
    send_key(controller, gui::Key::Escape, 10U);
    const auto home = gui::ScreenLayout::home_buttons(
        controller.camera().viewport_width(), controller.has_save(), controller.window_height());
    const auto settings_button = std::find_if(home.begin(), home.end(), [](const auto& button) {
        return button.action == gui::HomeAction::Settings;
    });
    assert(settings_button != home.end());
    std::uint64_t timestamp = 20U;
    click_point(controller, settings_button->rect.left + settings_button->rect.width * 0.5F,
        settings_button->rect.top + settings_button->rect.height * 0.5F, timestamp);
    const gui::ScreenRect zoom_pill = gui::ScreenLayout::settings_pill(
        controller.camera().viewport_width(), controller.window_height(), 3U);
    const float old_camera_zoom = controller.camera().zoom();
    const double old_default_zoom = controller.settings().default_zoom;
    click_point(controller, zoom_pill.left + zoom_pill.width - 20.0F,
        zoom_pill.top + zoom_pill.height * 0.5F, timestamp);
    assert(controller.settings().default_zoom > old_default_zoom);
    assert(controller.camera().zoom() > old_camera_zoom);
    const float zoom_after_increase = controller.camera().zoom();
    click_point(controller, zoom_pill.left + 20.0F,
        zoom_pill.top + zoom_pill.height * 0.5F, timestamp);
    assert(controller.camera().zoom() < zoom_after_increase);
}

void test_reset_stats_confirmation_ui() {
    ScopedWorkingDirectory directory("ds2003_phase5_reset_confirmation");
    app::Controller controller;
    std::uint64_t timestamp = 10U;
    const auto home_buttons = gui::ScreenLayout::home_buttons(1024.0F, false);
    for (const gui::HomeButton& button : home_buttons) {
        if (button.action == gui::HomeAction::Stats) {
            click_point(controller, button.rect.left + button.rect.width * 0.5F,
                        button.rect.top + button.rect.height * 0.5F, timestamp);
            break;
        }
    }
    assert(controller.screen() == app::Screen::Stats);
    const gui::ScreenRect reset = gui::ScreenLayout::reset_stats_button(1024.0F, 720.0F);
    click_point(controller, reset.left + reset.width * 0.5F,
                reset.top + reset.height * 0.5F, timestamp);
    assert(controller.reset_confirmation_open());
    const gui::ScreenRect cancel = gui::ScreenLayout::reset_cancel_button(1024.0F, 720.0F);
    click_point(controller, cancel.left + cancel.width * 0.5F,
                cancel.top + cancel.height * 0.5F, timestamp);
    assert(!controller.reset_confirmation_open());

    click_point(controller, reset.left + reset.width * 0.5F,
                reset.top + reset.height * 0.5F, timestamp);
    const gui::ScreenRect confirm = gui::ScreenLayout::reset_confirm_button(1024.0F, 720.0F);
    click_point(controller, confirm.left + confirm.width * 0.5F,
                confirm.top + confirm.height * 0.5F, timestamp);
    assert(!controller.reset_confirmation_open());
    assert(controller.notice().find("reset") != std::string::npos);
}

void test_timer_terminal_freeze_and_resume() {
    ScopedWorkingDirectory directory("ds2003_phase5_timer");
    app::Controller controller;
    controller.new_game(engine::difficulty_by_name("Easy"), 9001U);
    controller.camera().zoom_at(0.7F, {512.0F, 360.0F});
    std::uint64_t timestamp = 100U;
    click_cell(controller, controller.game()->board().index(4, 4), timestamp);
    std::this_thread::sleep_for(std::chrono::milliseconds(35));
    controller.tick();
    assert(controller.elapsed_ms() > 0U);

    for (int index = 0; index < static_cast<int>(controller.game()->board().cell_count()) &&
                        controller.game()->status() == engine::GameStatus::Playing; ++index) {
        const engine::Cell& cell = controller.game()->board().cell(index);
        if (!cell.mine && !cell.revealed) {
            click_cell(controller, index, timestamp);
        }
    }
    assert(controller.game()->status() == engine::GameStatus::Won);
    const std::uint64_t win_time = controller.elapsed_ms();
    std::this_thread::sleep_for(std::chrono::milliseconds(35));
    controller.tick();
    assert(controller.elapsed_ms() == win_time);
    const auto won_save = services::Storage::load("minesweeper.Easy.save");
    assert(won_save.has_value() && won_save->status == engine::GameStatus::Won);
    assert(won_save->elapsed_ms == win_time);
    const std::uint64_t games_after_win = controller.statistics().games_played;
    click_cell(controller, controller.game()->board().index(4, 4), timestamp);
    assert(controller.statistics().games_played == games_after_win);
    app::Controller finished_reloaded;
    assert(!finished_reloaded.has_save());
    assert(!finished_reloaded.continue_game());

    controller.new_game(engine::difficulty_by_name("Easy"), 9002U);
    click_cell(controller, controller.game()->board().index(4, 4), timestamp);
    std::this_thread::sleep_for(std::chrono::milliseconds(35));
    controller.tick();
    int mine = -1;
    for (int index = 0; index < static_cast<int>(controller.game()->board().cell_count()); ++index) {
        if (controller.game()->board().cell(index).mine) {
            mine = index;
            break;
        }
    }
    assert(mine >= 0);
    click_cell(controller, mine, timestamp);
    assert(controller.game()->status() == engine::GameStatus::Lost);
    const std::uint64_t loss_time = controller.elapsed_ms();
    std::this_thread::sleep_for(std::chrono::milliseconds(35));
    controller.tick();
    assert(controller.elapsed_ms() == loss_time);
    const auto lost_save = services::Storage::load("minesweeper.Easy.save");
    assert(lost_save.has_value() && lost_save->status == engine::GameStatus::Lost);
    assert(lost_save->elapsed_ms == loss_time);
    const std::uint64_t games_after_loss = controller.statistics().games_played;
    click_cell(controller, mine, timestamp);
    assert(controller.statistics().games_played == games_after_loss);

    controller.new_game(engine::difficulty_by_name("Easy"), 9003U);
    click_cell(controller, controller.game()->board().index(4, 4), timestamp);
    std::this_thread::sleep_for(std::chrono::milliseconds(35));
    controller.tick();
    const int flag_target = find_hidden_cell(controller, true);
    assert(flag_target >= 0);
    click_cell(controller, flag_target, timestamp, gui::MouseButton::Right);
    const auto playing_save = services::Storage::load("minesweeper.Easy.save");
    assert(playing_save.has_value() && playing_save->status == engine::GameStatus::Playing);
    app::Controller resumed;
    assert(resumed.continue_game());
    assert(resumed.game()->status() == engine::GameStatus::Playing);
    assert(resumed.elapsed_ms() == playing_save->elapsed_ms);
    const std::uint64_t resumed_time = resumed.elapsed_ms();
    std::this_thread::sleep_for(std::chrono::milliseconds(35));
    resumed.tick();
    assert(resumed.elapsed_ms() > resumed_time);
}

}  // namespace

int main() {
    test_rounded_geometry_and_hint_chip_layout();
    test_shared_text_placement_baselines_and_alignment();
    test_all_theme_widget_colors_are_initialized();
    test_table_and_dropdown_layout_geometry();
    test_home_and_settings_layout_responsiveness();
    test_custom_panel_layout_bounds();
    test_camera_math();
    test_input_mapping();
    test_headless_controller();
    test_click_mode_mapping_and_settings_persistence();
    test_removed_shortcut_key_mapping_is_inert();
    test_chording_uses_reveal_button_in_both_modes();
    test_difficulty_dropdown_and_confirmation();
    test_v_dropdown_key_lifecycle_and_modal_guards();
    test_custom_setup_typed_fields_and_start();
    test_settings_pills_route_actions_through_controller();
    test_default_zoom_arrows_change_live_camera_zoom();
    test_reset_stats_confirmation_ui();
    test_timer_terminal_freeze_and_resume();
    std::cout << "Phase 5 tests passed\n";
    return 0;
}
