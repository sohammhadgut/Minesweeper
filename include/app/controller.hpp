#pragma once

#include "engine/game.hpp"
#include "engine/generator.hpp"
#include "engine/solver.hpp"
#include "gui/camera.hpp"
#include "gui/animation.hpp"
#include "gui/input.hpp"
#include "gui/screens.hpp"
#include "services/settings.hpp"
#include "services/scoreboard.hpp"
#include "services/storage.hpp"
#include "services/statistics.hpp"
#include "services/themes.hpp"

#include <cstdint>
#include <array>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace app {

enum class Screen { Home, Game, Stats, Settings };

/**
 * Purpose: connect GUI-independent input, camera, game, settings, themes, and
 * storage into one headless controller that a renderer or terminal can use.
 * Invariants: at most one active game exists; game screen has a matching camera
 * board size; timer pauses when inactive/menu screens are selected.
 * Public complexity: event dispatch is O(V) worst case for a game action,
 * camera operations are O(1), and save-on-move is O(M) file work; storage is
 * owned by the services layer and no GUI type enters this class.
 * Syllabus units: Units 2, 4, and 6.
 */
class Controller {
public:
    Controller();

    void new_game(engine::Difficulty difficulty, std::uint64_t seed);
    [[nodiscard]] bool continue_game();
    void handle(const gui::InputEvent& event);
    void tick();
    void resize(float width, float height) noexcept;
    void set_window_active(bool active) noexcept;

    [[nodiscard]] Screen screen() const noexcept { return screen_; }
    [[nodiscard]] const engine::Game* game() const noexcept { return game_.get(); }
    [[nodiscard]] engine::Game* game() noexcept { return game_.get(); }
    [[nodiscard]] const gui::Camera& camera() const noexcept { return camera_; }
    [[nodiscard]] gui::Camera& camera() noexcept { return camera_; }
    [[nodiscard]] const services::ThemeRegistry& themes() const noexcept { return themes_; }
    [[nodiscard]] services::ThemeRegistry& themes() noexcept { return themes_; }
    [[nodiscard]] const services::Settings& settings() const noexcept { return settings_.get(); }
    [[nodiscard]] bool flag_mode() const noexcept { return settings_.get().swapped_clicks; }
    [[nodiscard]] bool swapped_clicks() const noexcept { return settings_.get().swapped_clicks; }
    [[nodiscard]] bool has_save() const;
    [[nodiscard]] float window_height() const noexcept { return window_height_; }
    [[nodiscard]] float cursor_x() const noexcept { return cursor_x_; }
    [[nodiscard]] float cursor_y() const noexcept { return cursor_y_; }
    [[nodiscard]] bool left_button_down() const noexcept { return left_button_down_; }
    [[nodiscard]] bool is_generating() const noexcept { return generation_pending_; }
    [[nodiscard]] bool difficulty_dropdown_open() const noexcept { return difficulty_dropdown_open_; }
    [[nodiscard]] bool redraw_requested() const noexcept { return redraw_requested_; }
    bool take_redraw_request() noexcept {
        const bool requested = redraw_requested_;
        redraw_requested_ = false;
        return requested;
    }
    [[nodiscard]] std::size_t dropdown_difficulty_index() const noexcept { return dropdown_difficulty_index_; }
    [[nodiscard]] bool reset_confirmation_open() const noexcept { return reset_confirmation_open_; }
    [[nodiscard]] bool difficulty_confirmation_open() const noexcept { return pending_difficulty_.has_value(); }
    [[nodiscard]] bool custom_setup_open() const noexcept { return custom_setup_open_; }
    [[nodiscard]] int custom_field_focus() const noexcept { return custom_field_focus_; }
    [[nodiscard]] const std::string& custom_columns_text() const noexcept { return custom_columns_text_; }
    [[nodiscard]] const std::string& custom_rows_text() const noexcept { return custom_rows_text_; }
    [[nodiscard]] const std::string& custom_mines_text() const noexcept { return custom_mines_text_; }
    [[nodiscard]] bool custom_values_valid() const noexcept;
    [[nodiscard]] const std::string& custom_validation_message() const noexcept {
        return custom_validation_message_;
    }
    [[nodiscard]] const std::optional<engine::Difficulty>& pending_difficulty() const noexcept {
        return pending_difficulty_;
    }
    [[nodiscard]] std::uint64_t elapsed_ms() const noexcept;
    [[nodiscard]] const std::string& notice() const noexcept { return notice_; }
    [[nodiscard]] const engine::Difficulty& difficulty() const noexcept { return difficulty_; }
    [[nodiscard]] std::optional<int> hint_index() const noexcept { return hint_index_; }
    [[nodiscard]] const std::string& explanation() const noexcept { return explanation_; }
    [[nodiscard]] std::size_t last_rank() const noexcept { return last_rank_; }
    [[nodiscard]] int stats_tab() const noexcept { return stats_tab_; }
    [[nodiscard]] std::size_t stats_difficulty_index() const noexcept { return stats_difficulty_index_; }
    [[nodiscard]] int mistake_index() const noexcept { return mistake_index_; }
    [[nodiscard]] const engine::SolverStats& solver_stats() const noexcept { return solver_result_.stats; }
    [[nodiscard]] const std::vector<gui::AnimationFrame>& animation_frames() const noexcept {
        return animation_frames_;
    }
    [[nodiscard]] services::Statistics statistics() const;
    [[nodiscard]] services::Statistics statistics(const std::string& difficulty) const;
    [[nodiscard]] std::vector<services::ScoreEntry> top_times(std::size_t limit = 10U) const;
    [[nodiscard]] std::vector<services::ScoreEntry> top_times_for(
        const std::string& difficulty, std::size_t limit = 10U) const;

private:
    Screen screen_ = Screen::Home;
    engine::Difficulty difficulty_ = engine::difficulty_by_name("Easy");
    std::unique_ptr<engine::Game> game_;
    gui::Camera camera_{0, 0};
    gui::InputTracker input_;
    services::SettingsStore settings_;
    services::ThemeRegistry themes_;
    services::StatisticsStore statistics_;
    services::Scoreboard scoreboard_;
    gui::AnimationTimeline animations_;
    std::vector<gui::AnimationFrame> animation_frames_;
    engine::SolverResult solver_result_;
    std::optional<int> hint_index_;
    std::string explanation_;
    std::size_t last_rank_ = 0U;
    int mistake_index_ = -1;
    bool game_result_recorded_ = false;
    bool difficulty_dropdown_open_ = false;
    bool redraw_requested_ = true;
    bool custom_setup_open_ = false;
    int custom_field_focus_ = -1;
    std::array<std::string, 3> custom_previous_values_{"10", "10", "15"};
    int custom_repeat_field_ = -1;
    int custom_repeat_delta_ = 0;
    std::uint64_t custom_repeat_next_ms_ = 0U;
    std::string custom_columns_text_ = "10";
    std::string custom_rows_text_ = "10";
    std::string custom_mines_text_ = "15";
    std::string custom_validation_message_;
    std::size_t dropdown_difficulty_index_ = 0U;
    bool reset_confirmation_open_ = false;
    std::optional<engine::Difficulty> pending_difficulty_;
    mutable std::optional<bool> save_available_cache_;
    float cursor_x_ = 0.0F;
    float cursor_y_ = 0.0F;
    bool left_button_down_ = false;
    float window_height_ = 720.0F;
    bool window_active_ = true;
    bool menu_open_ = true;
    bool timer_started_ = false;
    bool timer_paused_ = false;
    bool generation_pending_ = false;
    bool bypass_guess_free_once_ = false;
    std::future<engine::GuessFreeResult> generation_future_;
    std::uint64_t accumulated_ms_ = 0U;
    std::uint64_t timer_last_update_ms_ = 0U;
    std::uint64_t last_persisted_elapsed_ms_ = 0U;
    std::string settings_path_ = "minesweeper.settings";
    std::string statistics_path_ = "minesweeper.statistics";
    std::string scoreboard_path_ = "minesweeper.scoreboard";
    std::string notice_;
    std::uint64_t notice_expires_ms_ = 0U;
    int stats_tab_ = 0;
    std::size_t stats_difficulty_index_ = 0U;

    void apply(const gui::InputCommand& command);
    void apply_home_click(float x, float y);
    void apply_game_click(const gui::InputCommand& command);
    void start_timer_if_needed();
    void pause_timer() noexcept;
    void update_timer() noexcept;
    void persist_game();
    void finish_guess_free_generation();
    void select_difficulty(std::size_t index);
    void set_dropdown_open(bool open);
    void sync_dropdown_index();
    void toggle_click_mode();
    void open_custom_setup();
    void close_custom_setup();
    [[nodiscard]] std::string* custom_field_text(std::size_t field) noexcept;
    void update_custom_value();
    void adjust_custom_field(std::size_t field, int delta);
    void reset_all_statistics();
    [[nodiscard]] std::uint64_t clock_ms() const noexcept;
    void update_theme_from_settings();
    void request_hint();
    void shift_theme(int delta);
    void next_theme();
    void previous_theme();
    void toggle_animations();
    void update_hold_duration(int delta_ms);
    void update_default_zoom(double delta);
    void update_text_size(int delta, bool wrap = false);
    void persist_services();
    [[nodiscard]] std::string save_path() const;
};

}  // namespace app
