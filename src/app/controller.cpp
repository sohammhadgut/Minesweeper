#include "app/controller.hpp"
#include "engine/custom_difficulty.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <future>
#include <iostream>

namespace app {

Controller::Controller() {
    (void)settings_.load(settings_path_);
    (void)statistics_.load(statistics_path_);
    (void)scoreboard_.load(scoreboard_path_);
    update_theme_from_settings();
    input_.set_hold_duration_ms(settings_.get().hold_duration_ms);
    custom_columns_text_ = std::to_string(settings_.get().custom_columns);
    custom_rows_text_ = std::to_string(settings_.get().custom_rows);
    custom_mines_text_ = std::to_string(settings_.get().custom_mines);
    animations_.set_enabled(settings_.get().animations);
    camera_.set_viewport(1024.0F, 608.0F);
}

void Controller::new_game(engine::Difficulty difficulty, std::uint64_t seed) {
    animations_.clear();
    animation_frames_.clear();
    if (difficulty.name == "Custom") {
        difficulty.columns = settings_.get().custom_columns;
        difficulty.rows = settings_.get().custom_rows;
        difficulty.mines = settings_.get().custom_mines;
        if (!engine::valid_custom_difficulty(difficulty.columns, difficulty.rows, difficulty.mines)) {
            notice_ = "Custom board values are invalid.";
            return;
        }
        const std::size_t cells = static_cast<std::size_t>(difficulty.rows) *
                                  static_cast<std::size_t>(difficulty.columns);
        if (cells < 400U && !bypass_guess_free_once_) {
            engine::GuessFreeOptions options;
            options.attempt_cap = 100U;
            options.budget_ms = 10000U;
            const auto generated = engine::GuessFreeGenerator::generate(
                difficulty, seed, difficulty.rows / 2, difficulty.columns / 2, options);
            bypass_guess_free_once_ = true;
            new_game(difficulty, generated.board.seed());
            const gui::Vec2f first = camera_.world_to_screen(
                static_cast<float>(difficulty.columns / 2) + 0.5F,
                static_cast<float>(difficulty.rows / 2) + 0.5F);
            apply_game_click(gui::InputCommand{gui::InputCommandType::Reveal, first.x, first.y});
            notice_ = generated.notice;
            return;
        }
    }
    if (static_cast<std::size_t>(difficulty.rows) * static_cast<std::size_t>(difficulty.columns) >= 400U &&
        !bypass_guess_free_once_) {
        difficulty_ = std::move(difficulty);
        generation_pending_ = true;
        screen_ = Screen::Game;
        menu_open_ = false;
        game_result_recorded_ = false;
        game_.reset();
        notice_ = "Generating a guess-free board...";
        const int first_row = difficulty_.rows / 2;
        const int first_column = difficulty_.columns / 2;
        const engine::Difficulty requested_difficulty = difficulty_;
        generation_future_ = std::async(std::launch::async,
            [requested_difficulty, seed, first_row, first_column] {
                engine::GuessFreeOptions options;
                options.attempt_cap = 100U;
                options.budget_ms = 10000U;
                return engine::GuessFreeGenerator::generate(requested_difficulty, seed,
                                                              first_row, first_column, options);
            });
        camera_.set_board_size(difficulty_.rows, difficulty_.columns);
        camera_.fit_to_screen();
        return;
    }
    bypass_guess_free_once_ = false;
    generation_pending_ = false;
    difficulty_ = std::move(difficulty);
    game_ = std::make_unique<engine::Game>(difficulty_, seed);
    camera_.set_board_size(difficulty_.rows, difficulty_.columns);
    camera_.fit_to_screen();
    if (settings_.get().default_zoom > 0.0 && camera_.zoom() > 0.0F) {
        camera_.zoom_at(static_cast<float>(settings_.get().default_zoom) / camera_.zoom(),
                        {camera_.viewport_width() * 0.5F, camera_.viewport_height() * 0.5F});
    }
    screen_ = Screen::Game;
    menu_open_ = false;
    game_result_recorded_ = false;
    timer_started_ = false;
    timer_paused_ = false;
    accumulated_ms_ = 0U;
    last_persisted_elapsed_ms_ = 0U;
    timer_last_update_ms_ = clock_ms();
    notice_.clear();
    hint_index_.reset();
    explanation_.clear();
    solver_result_ = engine::SolverResult{};
    last_rank_ = 0U;
    mistake_index_ = -1;
    animations_.clear();
    animation_frames_.clear();
}

bool Controller::continue_game() {
    std::optional<services::SaveData> data;
    std::optional<engine::Game> restored;
    const auto& presets = engine::difficulty_presets();
    const auto current = std::find_if(presets.begin(), presets.end(), [this](const auto& item) {
        return item.name == difficulty_.name;
    });
    const std::size_t start = current == presets.end()
        ? 0U : static_cast<std::size_t>(current - presets.begin());
    for (std::size_t offset = 0U; offset < presets.size(); ++offset) {
        const std::size_t index = (start + offset) % presets.size();
        const engine::Difficulty& preset = presets[index];
        auto candidate = services::Storage::load("minesweeper." + preset.name + ".save");
        if (!candidate.has_value()) {
            continue;
        }
        auto replayed = services::Storage::replay(*candidate);
        if (!replayed.has_value() || replayed->status() != engine::GameStatus::Playing) {
            continue;
        }
        difficulty_ = preset;
        data = std::move(candidate);
        restored = std::move(replayed);
        break;
    }
    if (!data.has_value() || !restored.has_value()) {
        notice_ = "No in-progress saved game is available.";
        return false;
    }
    game_ = std::make_unique<engine::Game>(std::move(*restored));
    save_available_cache_.reset();
    game_result_recorded_ = false;
    difficulty_ = game_->board().difficulty();
    camera_.set_board_size(difficulty_.rows, difficulty_.columns);
    camera_.fit_to_screen();
    screen_ = Screen::Game;
    menu_open_ = false;
    timer_started_ = game_->first_click_done();
    timer_paused_ = game_->status() != engine::GameStatus::Playing;
    accumulated_ms_ = data->elapsed_ms;
    last_persisted_elapsed_ms_ = data->elapsed_ms;
    timer_last_update_ms_ = clock_ms();
    notice_ = "Saved game continued.";
    hint_index_.reset();
    explanation_.clear();
    last_rank_ = 0U;
    return true;
}

void Controller::handle(const gui::InputEvent& event) {
    redraw_requested_ = true;
    if (event.type == gui::InputEventType::MousePressed &&
        event.button == gui::MouseButton::Left) left_button_down_ = true;
    if (event.type == gui::InputEventType::MouseReleased &&
        event.button == gui::MouseButton::Left) left_button_down_ = false;
    if (custom_setup_open_ && custom_repeat_field_ >= 0) {
        const std::size_t field = static_cast<std::size_t>(custom_repeat_field_);
        const float width = camera_.viewport_width();
        const float height = camera_.viewport_height();
        const gui::ScreenRect repeat_button = custom_repeat_delta_ > 0
            ? gui::ScreenLayout::custom_plus(width, height, field)
            : gui::ScreenLayout::custom_minus(width, height, field);
        if (event.type == gui::InputEventType::MouseMoved) {
            if (!repeat_button.contains(event.x, event.y)) {
                custom_repeat_field_ = -1;
            } else {
                while (event.timestamp_ms >= custom_repeat_next_ms_) {
                    adjust_custom_field(field, custom_repeat_delta_);
                    custom_repeat_next_ms_ += 83U;
                }
            }
        } else if (event.type == gui::InputEventType::MouseReleased) {
            custom_repeat_field_ = -1;
            return;
        }
    }
    if (custom_setup_open_ && event.type == gui::InputEventType::MousePressed &&
        event.button == gui::MouseButton::Left) {
        for (std::size_t field = 0U; field < 3U; ++field) {
            const float width = camera_.viewport_width();
            const float height = camera_.viewport_height();
            if (gui::ScreenLayout::custom_minus(width, height, field).contains(event.x, event.y) ||
                gui::ScreenLayout::custom_plus(width, height, field).contains(event.x, event.y)) {
                custom_repeat_field_ = static_cast<int>(field);
                custom_repeat_delta_ = gui::ScreenLayout::custom_plus(width, height, field).contains(event.x, event.y)
                    ? 1 : -1;
                custom_repeat_next_ms_ = event.timestamp_ms + 400U;
                adjust_custom_field(field, custom_repeat_delta_);
                return;
            }
        }
    }
    if (custom_setup_open_ && custom_field_focus_ >= 0 &&
        event.type == gui::InputEventType::TextEntered) {
        if (event.character >= U'0' && event.character <= U'9') {
            std::string* field = custom_field_focus_ == 0 ? &custom_columns_text_
                               : custom_field_focus_ == 1 ? &custom_rows_text_
                                                         : &custom_mines_text_;
            if (field->size() < 3U) field->push_back(static_cast<char>(event.character));
            update_custom_value();
        }
        return;
    }
    if (custom_setup_open_ && custom_field_focus_ >= 0 &&
        event.type == gui::InputEventType::KeyPressed &&
        event.key == gui::Key::Backspace) {
        std::string* field = custom_field_focus_ == 0 ? &custom_columns_text_
                           : custom_field_focus_ == 1 ? &custom_rows_text_
                                                     : &custom_mines_text_;
        if (!field->empty()) field->pop_back();
        update_custom_value();
        return;
    }
    if (event.type == gui::InputEventType::MouseMoved ||
        event.type == gui::InputEventType::MousePressed ||
        event.type == gui::InputEventType::MouseReleased ||
        event.type == gui::InputEventType::MouseWheel) {
        cursor_x_ = event.x;
        cursor_y_ = event.y;
    }
    const gui::InputCommand command = input_.handle(event);
    apply(command);
}

void Controller::tick() {
    redraw_requested_ = true;
    update_timer();
    if (notice_expires_ms_ != 0U && clock_ms() >= notice_expires_ms_) {
        notice_.clear();
        notice_expires_ms_ = 0U;
    }
    if (game_ != nullptr && game_->status() == engine::GameStatus::Playing &&
        elapsed_ms() >= last_persisted_elapsed_ms_ + 1000U) {
        persist_game();
    }
    if (generation_pending_ && generation_future_.valid() &&
        generation_future_.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
        finish_guess_free_generation();
    }
    animation_frames_ = animations_.update(clock_ms());
}

void Controller::finish_guess_free_generation() {
    const engine::GuessFreeResult result = generation_future_.get();
    generation_pending_ = false;
    const engine::Difficulty generated_difficulty = difficulty_;
    const std::uint64_t generated_seed = result.board.seed();
    bypass_guess_free_once_ = true;
    new_game(generated_difficulty, generated_seed);
    const int row = generated_difficulty.rows / 2;
    const int column = generated_difficulty.columns / 2;
    const gui::Vec2f first_click = camera_.world_to_screen(static_cast<float>(column) + 0.5F,
                                                            static_cast<float>(row) + 0.5F);
    apply_game_click(gui::InputCommand{gui::InputCommandType::Reveal,
                                       first_click.x, first_click.y});
    notice_ = result.notice;
}

void Controller::resize(float width, float height) noexcept {
    window_height_ = height;
    camera_.set_viewport(width, std::max(100.0F, height - 112.0F));
}

void Controller::set_window_active(bool active) noexcept {
    update_timer();
    window_active_ = active;
    if (!active) {
        timer_paused_ = true;
        persist_game();
    } else if (timer_started_ && !menu_open_ && game_ != nullptr &&
               game_->status() == engine::GameStatus::Playing) {
        timer_paused_ = false;
    }
    timer_last_update_ms_ = clock_ms();
}

void Controller::apply(const gui::InputCommand& command) {
    if (command.type == gui::InputCommandType::None) {
        return;
    }
    if (custom_setup_open_) {
        if (command.type == gui::InputCommandType::Back) {
            if (custom_field_focus_ >= 0) {
                std::string* field = custom_field_focus_ == 0 ? &custom_columns_text_
                                   : custom_field_focus_ == 1 ? &custom_rows_text_
                                                             : &custom_mines_text_;
                *field = custom_previous_values_[static_cast<std::size_t>(custom_field_focus_)];
                update_custom_value();
                custom_field_focus_ = -1;
            } else {
                custom_setup_open_ = false;
                if (screen_ == Screen::Game && game_ != nullptr &&
                    game_->status() == engine::GameStatus::Playing) {
                    menu_open_ = false;
                    timer_paused_ = false;
                    timer_last_update_ms_ = clock_ms();
                }
            }
            return;
        }
        if (command.type == gui::InputCommandType::Enter ||
            command.type == gui::InputCommandType::Tab) {
            if (custom_field_focus_ >= 0) {
                const std::size_t field = static_cast<std::size_t>(custom_field_focus_);
                std::string* current = field == 0U ? &custom_columns_text_
                                     : field == 1U ? &custom_rows_text_ : &custom_mines_text_;
                if (current->empty()) *current = custom_previous_values_[field];
                update_custom_value();
                custom_previous_values_[field] = field == 0U ? custom_columns_text_
                    : field == 1U ? custom_rows_text_ : custom_mines_text_;
                custom_field_focus_ = command.type == gui::InputCommandType::Tab
                    ? (custom_field_focus_ + 1) % 3 : -1;
                if (command.type == gui::InputCommandType::Tab) {
                    const std::size_t next = static_cast<std::size_t>(custom_field_focus_);
                    std::string* next_value = next == 0U ? &custom_columns_text_
                                         : next == 1U ? &custom_rows_text_ : &custom_mines_text_;
                    custom_previous_values_[next] = *next_value;
                    next_value->clear();
                }
            }
            return;
        }
        if (command.type == gui::InputCommandType::Reveal) {
            const float width = camera_.viewport_width();
            const float height = camera_.viewport_height();
            for (std::size_t field = 0U; field < 3U; ++field) {
                if (gui::ScreenLayout::custom_field(width, height, field).contains(command.x, command.y)) {
                    if (custom_field_focus_ >= 0 &&
                        custom_field_focus_ != static_cast<int>(field)) {
                        const std::size_t previous = static_cast<std::size_t>(custom_field_focus_);
                        std::string* active = previous == 0U ? &custom_columns_text_
                                            : previous == 1U ? &custom_rows_text_ : &custom_mines_text_;
                        if (active->empty()) *active = custom_previous_values_[previous];
                        update_custom_value();
                        if (custom_values_valid()) {
                            custom_previous_values_[previous] = *active;
                        }
                    }
                    if (custom_field_focus_ < 0) {
                        custom_previous_values_[field] = field == 0U ? custom_columns_text_
                            : field == 1U ? custom_rows_text_ : custom_mines_text_;
                    }
                    custom_field_focus_ = static_cast<int>(field);
                    std::string* selected = field == 0U ? &custom_columns_text_
                                         : field == 1U ? &custom_rows_text_
                                                       : &custom_mines_text_;
                    selected->clear();
                    return;
                }
                if (gui::ScreenLayout::custom_minus(width, height, field).contains(command.x, command.y) ||
                    gui::ScreenLayout::custom_plus(width, height, field).contains(command.x, command.y)) {
                    const int delta = gui::ScreenLayout::custom_plus(width, height, field).contains(command.x, command.y)
                        ? 1 : -1;
                    adjust_custom_field(field, delta);
                    return;
                }
            }
            if (custom_field_focus_ >= 0) {
                const std::size_t focused = static_cast<std::size_t>(custom_field_focus_);
                std::string* active = focused == 0U ? &custom_columns_text_
                                    : focused == 1U ? &custom_rows_text_ : &custom_mines_text_;
                if (active->empty()) *active = custom_previous_values_[focused];
                update_custom_value();
                custom_previous_values_[focused] = *active;
                custom_field_focus_ = -1;
            }
            if (gui::ScreenLayout::custom_close(width, height).contains(command.x, command.y)) {
                custom_field_focus_ = -1;
                custom_setup_open_ = false;
                if (screen_ == Screen::Game && game_ != nullptr &&
                    game_->status() == engine::GameStatus::Playing) {
                    menu_open_ = false;
                    timer_paused_ = false;
                    timer_last_update_ms_ = clock_ms();
                }
                return;
            }
            if (gui::ScreenLayout::custom_reset(width, height).contains(command.x, command.y)) {
                settings_.set_custom_board(10, 10, 15);
                custom_columns_text_ = "10";
                custom_rows_text_ = "10";
                custom_mines_text_ = "15";
                (void)settings_.save(settings_path_);
                return;
            }
            if (gui::ScreenLayout::custom_start(width, height).contains(command.x, command.y) &&
                custom_values_valid()) {
                custom_setup_open_ = false;
                const engine::Difficulty custom{"Custom", settings_.get().custom_columns,
                                                settings_.get().custom_rows,
                                                settings_.get().custom_mines};
                (void)settings_.save(settings_path_);
                if (screen_ == Screen::Game && game_ != nullptr &&
                    game_->status() == engine::GameStatus::Playing) {
                    pending_difficulty_ = custom;
                    persist_game();
                    menu_open_ = true;
                } else {
                    menu_open_ = false;
                    new_game(custom, clock_ms());
                }
            }
        }
        return;
    }
    if (reset_confirmation_open_) {
        if (command.type == gui::InputCommandType::Back) {
            reset_confirmation_open_ = false;
        } else if (command.type == gui::InputCommandType::Enter) {
            reset_all_statistics();
        } else if (command.type == gui::InputCommandType::Reveal) {
            const float width = camera_.viewport_width();
            const float height = window_height_;
            if (gui::ScreenLayout::reset_cancel_button(width, height).contains(command.x, command.y)) {
                reset_confirmation_open_ = false;
            } else if (gui::ScreenLayout::reset_confirm_button(width, height).contains(command.x, command.y)) {
                reset_all_statistics();
            }
        }
        return;
    }
    if (pending_difficulty_.has_value()) {
        if (command.type == gui::InputCommandType::Back) {
            pending_difficulty_.reset();
        } else if (command.type == gui::InputCommandType::Enter) {
            persist_game();
            const engine::Difficulty selected = *pending_difficulty_;
            pending_difficulty_.reset();
            new_game(selected, clock_ms());
        } else if (command.type == gui::InputCommandType::Reveal) {
            const float width = camera_.viewport_width();
            const float height = window_height_;
            if (gui::ScreenLayout::difficulty_cancel_button(width, height).contains(command.x, command.y)) {
                pending_difficulty_.reset();
                if (game_ != nullptr && game_->status() == engine::GameStatus::Playing) {
                    menu_open_ = false;
                    timer_paused_ = false;
                    timer_last_update_ms_ = clock_ms();
                }
            } else if (gui::ScreenLayout::difficulty_confirm_button(width, height).contains(command.x, command.y)) {
                persist_game();
                const engine::Difficulty selected = *pending_difficulty_;
                pending_difficulty_.reset();
                new_game(selected, clock_ms());
            }
        }
        return;
    }
    if (command.type == gui::InputCommandType::ToggleDropdown) {
        if (screen_ == Screen::Home || screen_ == Screen::Game) {
            set_dropdown_open(!difficulty_dropdown_open_, "key V");
        }
        return;
    }
    if (difficulty_dropdown_open_) {
        if (command.type == gui::InputCommandType::Back) {
            set_dropdown_open(false, "Escape");
            return;
        }
        const std::size_t level_count = engine::difficulty_presets().size();
        if (command.type == gui::InputCommandType::Up || command.type == gui::InputCommandType::Down) {
            const std::size_t delta = command.type == gui::InputCommandType::Up
                ? level_count - 1U : 1U;
            dropdown_difficulty_index_ = (dropdown_difficulty_index_ + delta) % level_count;
            return;
        }
        if (command.type == gui::InputCommandType::Enter) {
            select_difficulty(dropdown_difficulty_index_);
            return;
        }
        if (command.type == gui::InputCommandType::Reveal || command.type == gui::InputCommandType::Flag) {
            if (command.type == gui::InputCommandType::Flag) {
                set_dropdown_open(false, "click outside");
                return;
            }
            const gui::DropdownLayout layout = gui::ScreenLayout::dropdown_layout(
                camera_.viewport_width(), window_height_, screen_ == Screen::Game, 350.0F, 36.0F,
                screen_ == Screen::Home && has_save());
            for (std::size_t index = 0U; index < level_count; ++index) {
                if (layout.items[index].contains(command.x, command.y)) {
                    select_difficulty(index);
                    return;
                }
            }
            set_dropdown_open(false, "click outside");
            return;
        }
        return;
    }
    if (command.type == gui::InputCommandType::Back) {
        generation_pending_ = false;
        animations_.clear();
        animation_frames_.clear();
        pause_timer();
        screen_ = Screen::Home;
        menu_open_ = true;
        set_dropdown_open(false, "menu");
        return;
    }
    if (command.type == gui::InputCommandType::ThemeNext) {
        next_theme();
        return;
    }
    if (command.type == gui::InputCommandType::ToggleAnimations) {
        toggle_animations();
        return;
    }
    if (command.type == gui::InputCommandType::ToggleClickMode) {
        if (screen_ == Screen::Game && !custom_setup_open_) toggle_click_mode();
        return;
    }
    if (command.type == gui::InputCommandType::ResetStats) {
        reset_confirmation_open_ = true;
        return;
    }
    if (command.type == gui::InputCommandType::NewGame) {
        new_game(difficulty_, clock_ms());
        return;
    }
    if ((screen_ == Screen::Home || screen_ == Screen::Game) &&
        (command.type == gui::InputCommandType::Down || command.type == gui::InputCommandType::Enter)) {
        set_dropdown_open(true, command.type == gui::InputCommandType::Down ? "key Down" : "key Enter");
        return;
    }
    if (screen_ == Screen::Home) {
        if (command.type == gui::InputCommandType::Reveal) {
            const gui::ScreenRect difficulty_button = gui::ScreenLayout::home_difficulty_button(
                camera_.viewport_width(), window_height_, has_save());
            if (difficulty_button.contains(command.x, command.y)) {
                const auto& presets = engine::difficulty_presets();
                const auto selected = std::find_if(presets.begin(), presets.end(), [this](const auto& value) {
                    return value.name == difficulty_.name;
                });
                dropdown_difficulty_index_ = selected == presets.end() ? 0U
                    : static_cast<std::size_t>(selected - presets.begin());
                set_dropdown_open(true, "click");
                return;
            }
            apply_home_click(command.x, command.y);
        }
        return;
    }
    if (screen_ == Screen::Settings) {
        if (command.type == gui::InputCommandType::Reveal &&
            gui::ScreenLayout::settings_reset_button(camera_.viewport_width(), window_height_)
                .contains(command.x, command.y)) {
            reset_confirmation_open_ = true;
        } else if (command.type == gui::InputCommandType::Reveal) {
            for (std::size_t index = 0U; index < 5U; ++index) {
                if (!gui::ScreenLayout::settings_pill(camera_.viewport_width(), window_height_, index)
                         .contains(command.x, command.y)) continue;
                const gui::ScreenRect pill = gui::ScreenLayout::settings_pill(
                    camera_.viewport_width(), window_height_, index);
                const int direction = command.x < pill.left + 44.0F ? -1
                    : command.x > pill.left + pill.width - 44.0F ? 1 : 0;
                if (index == 0U) {
                    direction < 0 ? previous_theme() : next_theme();
                } else if (index == 1U) {
                    update_hold_duration(direction == 0 ? 50 : direction * 50);
                } else if (index == 2U) {
                    toggle_animations();
                } else if (index == 3U) {
                    update_default_zoom(direction == 0 ? 0.1 : direction * 0.1);
                } else {
                    update_text_size(direction == 0 ? 1 : direction, direction == 0);
                }
                return;
            }
        } else if (command.type == gui::InputCommandType::Enter) {
            update_text_size(1, true);
        } else if (command.type == gui::InputCommandType::HoldIncrease) {
            update_hold_duration(50);
        } else if (command.type == gui::InputCommandType::HoldDecrease) {
            update_hold_duration(-50);
        } else if (command.type == gui::InputCommandType::DefaultZoomIncrease) {
            update_default_zoom(0.1);
        } else if (command.type == gui::InputCommandType::DefaultZoomDecrease) {
            update_default_zoom(-0.1);
        }
        return;
    }
    if (screen_ == Screen::Stats) {
        if (command.type == gui::InputCommandType::Left || command.type == gui::InputCommandType::Right) {
            if (stats_tab_ == 1) {
                const std::size_t count = engine::difficulty_presets().size();
                stats_difficulty_index_ = (stats_difficulty_index_ + count +
                    (command.type == gui::InputCommandType::Left ? count - 1U : 1U)) % count;
            } else {
                stats_tab_ = command.type == gui::InputCommandType::Left ? 0 : 1;
            }
        } else if (command.type == gui::InputCommandType::Reveal &&
                   gui::ScreenLayout::stats_tab(camera_.viewport_width(), 0U).contains(command.x, command.y)) {
            stats_tab_ = 0;
        } else if (command.type == gui::InputCommandType::Reveal &&
                   gui::ScreenLayout::stats_tab(camera_.viewport_width(), 1U).contains(command.x, command.y)) {
            stats_tab_ = 1;
        } else if (command.type == gui::InputCommandType::Reveal && stats_tab_ == 1 &&
                   gui::ScreenLayout::stats_level_previous(camera_.viewport_width()).contains(command.x, command.y)) {
            const std::size_t count = engine::difficulty_presets().size();
            stats_difficulty_index_ = (stats_difficulty_index_ + count - 1U) % count;
        } else if (command.type == gui::InputCommandType::Reveal && stats_tab_ == 1 &&
                   gui::ScreenLayout::stats_level_next(camera_.viewport_width()).contains(command.x, command.y)) {
            stats_difficulty_index_ = (stats_difficulty_index_ + 1U) % engine::difficulty_presets().size();
        } else if (command.type == gui::InputCommandType::Reveal &&
            gui::ScreenLayout::reset_stats_button(camera_.viewport_width(), window_height_).contains(command.x, command.y)) {
            reset_confirmation_open_ = true;
        }
        return;
    }
    if (screen_ != Screen::Game || game_ == nullptr) {
        return;
    }
    const gui::ScreenRect mode_pill = gui::ScreenLayout::mode_pill(
        camera_.viewport_width(), window_height_);
    if (command.type == gui::InputCommandType::Reveal && mode_pill.contains(command.x, command.y)) {
        const float split = mode_pill.left + mode_pill.width * 0.5F;
        if (command.x < mode_pill.left + mode_pill.width * 0.08F || command.x > mode_pill.left + mode_pill.width * 0.92F) {
            toggle_click_mode();
        } else {
            settings_.set_swapped_clicks(command.x >= split);
            (void)settings_.save(settings_path_);
        }
        return;
    }
    if (command.type == gui::InputCommandType::Pan) {
        camera_.pan(command.delta_x, command.delta_y);
        return;
    }
    if (command.type == gui::InputCommandType::Zoom) {
        camera_.zoom_at(command.zoom_factor, {command.x, command.y});
        return;
    }
    if (command.type == gui::InputCommandType::Fit) {
        camera_.fit_to_screen();
        return;
    }
    if (command.type == gui::InputCommandType::Hint) {
        request_hint();
        return;
    }
    if (command.type == gui::InputCommandType::Reveal &&
        gui::ScreenLayout::fit_button(camera_.viewport_width()).contains(command.x, command.y)) {
        camera_.fit_to_screen();
        return;
    }
    if (command.type == gui::InputCommandType::Reveal &&
        gui::ScreenLayout::difficulty_button(camera_.viewport_width(), true).contains(command.x, command.y)) {
        const auto& presets = engine::difficulty_presets();
        const auto selected = std::find_if(presets.begin(), presets.end(), [this](const auto& value) {
            return value.name == difficulty_.name;
        });
        dropdown_difficulty_index_ = selected == presets.end() ? 0U
            : static_cast<std::size_t>(selected - presets.begin());
        set_dropdown_open(true, "click");
        return;
    }
    if (command.type == gui::InputCommandType::Reveal || command.type == gui::InputCommandType::Flag ||
        command.type == gui::InputCommandType::Chord) {
        apply_game_click(command);
    }
}

void Controller::open_custom_setup() {
    custom_setup_open_ = true;
    custom_field_focus_ = -1;
    custom_validation_message_.clear();
    custom_columns_text_ = std::to_string(settings_.get().custom_columns);
    custom_rows_text_ = std::to_string(settings_.get().custom_rows);
    custom_mines_text_ = std::to_string(settings_.get().custom_mines);
    custom_previous_values_ = {custom_columns_text_, custom_rows_text_, custom_mines_text_};
    if (screen_ == Screen::Game) {
        pause_timer();
        menu_open_ = true;
    }
}

void Controller::update_custom_value() {
    try {
        const int columns = std::stoi(custom_columns_text_);
        const int rows = std::stoi(custom_rows_text_);
        const int mines = std::stoi(custom_mines_text_);
        if (!engine::valid_custom_dimensions(columns, rows)) {
            custom_validation_message_ = "Columns must be 5-50 and rows must be 5-30.";
            return;
        }
        const int maximum = engine::custom_mine_limit(columns, rows);
        if (mines > maximum) {
            custom_mines_text_ = std::to_string(maximum);
            custom_validation_message_ = "Mines limited to " + std::to_string(maximum) +
                " for a " + std::to_string(columns) + "x" + std::to_string(rows) + " board.";
            settings_.set_custom_board(columns, rows, maximum);
        } else if (mines >= 1) {
            settings_.set_custom_board(columns, rows, mines);
            custom_validation_message_.clear();
        } else {
            custom_validation_message_ = "Mines must be at least 1.";
        }
        (void)settings_.save(settings_path_);
    } catch (...) {
        custom_validation_message_ = "Enter valid numeric values for all fields.";
    }
}

void Controller::adjust_custom_field(std::size_t field, int delta) {
    const int value = field == 0U ? settings_.get().custom_columns
                     : field == 1U ? settings_.get().custom_rows
                                   : settings_.get().custom_mines;
    const int changed = field == 0U ? std::clamp(value + delta, 5, 50)
                       : field == 1U ? std::clamp(value + delta, 5, 30)
                                     : std::clamp(value + delta, 1,
                                         engine::custom_mine_limit(settings_.get().custom_columns,
                                                                   settings_.get().custom_rows));
    if (field == 0U) custom_columns_text_ = std::to_string(changed);
    else if (field == 1U) custom_rows_text_ = std::to_string(changed);
    else custom_mines_text_ = std::to_string(changed);
    custom_field_focus_ = -1;
    update_custom_value();
}

bool Controller::custom_values_valid() const noexcept {
    try {
        return engine::valid_custom_difficulty(std::stoi(custom_columns_text_),
                                               std::stoi(custom_rows_text_),
                                               std::stoi(custom_mines_text_));
    } catch (...) {
        return false;
    }
}

void Controller::apply_home_click(float x, float y) {
    const gui::HomeAction action = gui::ScreenLayout::home_hit(
        x, y, camera_.viewport_width(), window_height_, has_save());
    switch (action) {
    case gui::HomeAction::None:
        break;
    case gui::HomeAction::Continue:
        (void)continue_game();
        break;
    case gui::HomeAction::NewGame:
        new_game(difficulty_, clock_ms());
        break;
    case gui::HomeAction::Difficulty: {
        const auto& presets = engine::difficulty_presets();
        const auto iterator = std::find_if(presets.begin(), presets.end(),
                                           [this](const engine::Difficulty& value) {
                                               return value.name == difficulty_.name;
                                           });
        const std::size_t next = iterator == presets.end()
                                     ? 0U
                                     : static_cast<std::size_t>(iterator - presets.begin() + 1);
        difficulty_ = presets[next % presets.size()];
        notice_ = "Difficulty: " + difficulty_.name;
        break;
    }
    case gui::HomeAction::Stats:
        pause_timer();
        animations_.clear();
        animation_frames_.clear();
        screen_ = Screen::Stats;
        menu_open_ = true;
        break;
    case gui::HomeAction::Settings:
        pause_timer();
        animations_.clear();
        animation_frames_.clear();
        screen_ = Screen::Settings;
        menu_open_ = true;
        break;
    }
}

void Controller::apply_game_click(const gui::InputCommand& command) {
    const int index = camera_.cell_at({command.x, command.y});
    if (index < 0) {
        return;
    }
    update_timer();
    engine::ActionResult result;
    const bool reveal_action = command.type == gui::InputCommandType::Chord ||
        (command.type == gui::InputCommandType::Reveal && !settings_.get().swapped_clicks) ||
        (command.type == gui::InputCommandType::Flag && command.secondary_action &&
         settings_.get().swapped_clicks);
    if (!reveal_action) {
        result = game_->toggle_flag(index);
    } else if (command.type == gui::InputCommandType::Chord || game_->board().cell(index).revealed) {
        result = game_->chord(index);
    } else {
        result = game_->reveal(index);
    }
    if (!result.changed) {
        if (!reveal_action && !game_->board().cell(index).flagged &&
            game_->status() == engine::GameStatus::Playing && game_->remaining_mines() == 0) {
            notice_ = "All flags used";
            notice_expires_ms_ = clock_ms() + 1000U;
        }
        return;
    }
    if (result.mistake_index >= 0) {
        mistake_index_ = result.mistake_index;
    }
    hint_index_.reset();
    explanation_.clear();
    start_timer_if_needed();
    const std::uint64_t animation_time = clock_ms();
    if (!reveal_action) {
        animations_.enqueue_flag_pop(index, animation_time);
    }
    if (!result.revealed.empty()) {
        animations_.enqueue_ripple(result.revealed, animation_time);
    }
    if (result.lost) {
        notice_ = "Mine triggered. The mistake is highlighted.";
        if (result.mistake_index >= 0) {
            animations_.enqueue_explosion(game_->board(), result.mistake_index, animation_time);
        }
        pause_timer();
    } else if (result.won) {
        notice_ = "Board cleared.";
        animations_.enqueue_win_wave(game_->board(), animation_time);
        pause_timer();
    }
    if ((result.won || result.lost) && !game_result_recorded_) {
        game_result_recorded_ = true;
        const std::uint64_t final_time = elapsed_ms();
        const auto now = std::chrono::system_clock::now().time_since_epoch();
        const auto epoch_seconds = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::seconds>(now).count());
        statistics_.record(difficulty_.name, result.won, final_time, epoch_seconds);
        if (result.won && difficulty_.name != "Custom") {
            scoreboard_.record(difficulty_.name, {final_time, game_->seed(), epoch_seconds});
            last_rank_ = scoreboard_.rank(difficulty_.name, {final_time, game_->seed(), epoch_seconds});
        }
        persist_services();
    }
    persist_game();
}

void Controller::start_timer_if_needed() {
    if (!timer_started_ && game_ != nullptr && game_->first_click_done()) {
        timer_started_ = true;
        timer_paused_ = game_->status() != engine::GameStatus::Playing;
        timer_last_update_ms_ = clock_ms();
    }
}

void Controller::pause_timer() noexcept {
    update_timer();
    timer_paused_ = true;
    persist_game();
}

void Controller::update_timer() noexcept {
    const std::uint64_t now = clock_ms();
    if (timer_started_ && !timer_paused_ && window_active_ && !menu_open_ &&
        screen_ == Screen::Game && game_ != nullptr &&
        game_->status() == engine::GameStatus::Playing && now >= timer_last_update_ms_) {
        accumulated_ms_ += now - timer_last_update_ms_;
    }
    timer_last_update_ms_ = now;
}

void Controller::persist_game() {
    if (game_ == nullptr || !game_->first_click_done()) {
        return;
    }
    auto data = services::Storage::from_game(*game_);
    if (!data.has_value()) {
        notice_ = "Move applied, but autosave failed.";
        return;
    }
    data->elapsed_ms = elapsed_ms();
    if (!services::Storage::save(save_path(), *data)) {
        notice_ = "Move applied, but autosave failed.";
    } else {
        last_persisted_elapsed_ms_ = data->elapsed_ms;
        save_available_cache_.reset();
    }
}

std::uint64_t Controller::clock_ms() const noexcept {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
}

std::uint64_t Controller::elapsed_ms() const noexcept {
    return accumulated_ms_;
}

bool Controller::has_save() const {
    if (save_available_cache_.has_value()) {
        return *save_available_cache_;
    }
    for (const engine::Difficulty& preset : engine::difficulty_presets()) {
        const auto data = services::Storage::load("minesweeper." + preset.name + ".save");
        if (data.has_value()) {
            const auto replayed = services::Storage::replay(*data);
            if (replayed.has_value() && replayed->status() == engine::GameStatus::Playing) {
                save_available_cache_ = true;
                return true;
            }
        }
    }
    save_available_cache_ = false;
    return false;
}

void Controller::update_theme_from_settings() {
    if (!themes_.select(settings_.get().theme)) {
        settings_.set_theme("light");
        (void)themes_.select("light");
    }
}

void Controller::request_hint() {
    if (game_ == nullptr || !game_->first_click_done() ||
        game_->status() != engine::GameStatus::Playing) {
        notice_ = "A hint is available after the first click.";
        return;
    }
    solver_result_ = engine::Solver::analyse(game_->board(), engine::SolverLevel::Frontier);
    hint_index_ = engine::Solver::hint(game_->board(), engine::SolverLevel::Frontier);
    if (!hint_index_.has_value()) {
        explanation_ = "No provably safe cell is available at the current logic level.";
        notice_ = explanation_;
        return;
    }
    explanation_.clear();
    for (const engine::SolverExplanation& explanation : solver_result_.explanations) {
        if (std::find(explanation.affected_cells.begin(), explanation.affected_cells.end(),
                      *hint_index_) != explanation.affected_cells.end()) {
            explanation_ = explanation.text;
            break;
        }
    }
    notice_ = explanation_.empty() ? "A safe cell is highlighted." : explanation_;
}

void Controller::next_theme() {
    const std::vector<std::string> names = themes_.names();
    if (names.empty()) {
        return;
    }
    const auto iterator = std::find(names.begin(), names.end(), themes_.current_name());
    const std::size_t current = iterator == names.end()
                                    ? 0U
                                    : static_cast<std::size_t>(iterator - names.begin());
    const std::string& next = names[(current + 1U) % names.size()];
    settings_.set_theme(next);
    (void)settings_.save(settings_path_);
    (void)themes_.select(next);
    animations_.enqueue_theme_crossfade(clock_ms());
    notice_ = "Theme: " + next;
}

void Controller::previous_theme() {
    const std::vector<std::string> names = themes_.names();
    if (names.empty()) return;
    const auto iterator = std::find(names.begin(), names.end(), themes_.current_name());
    const std::size_t current = iterator == names.end()
        ? 0U : static_cast<std::size_t>(iterator - names.begin());
    const std::string& previous = names[(current + names.size() - 1U) % names.size()];
    settings_.set_theme(previous);
    (void)settings_.save(settings_path_);
    (void)themes_.select(previous);
    animations_.enqueue_theme_crossfade(clock_ms());
    notice_ = "Theme: " + previous;
}

void Controller::toggle_animations() {
    settings_.set_animations(!settings_.get().animations);
    (void)settings_.save(settings_path_);
    animations_.set_enabled(settings_.get().animations);
    notice_ = settings_.get().animations ? "Animations enabled." : "Animations disabled.";
}

void Controller::update_hold_duration(int delta_ms) {
    settings_.set_hold_duration_ms(settings_.get().hold_duration_ms + delta_ms);
    input_.set_hold_duration_ms(settings_.get().hold_duration_ms);
    (void)settings_.save(settings_path_);
    notice_ = "Hold duration: " + std::to_string(settings_.get().hold_duration_ms) + " ms";
}

void Controller::update_default_zoom(double delta) {
    const double old_zoom = settings_.get().default_zoom;
    settings_.set_default_zoom(old_zoom + delta);
    const double new_zoom = settings_.get().default_zoom;
    if (game_ != nullptr && camera_.zoom() > 0.0F && old_zoom > 0.0) {
        camera_.zoom_at(static_cast<float>(new_zoom / old_zoom),
            {camera_.viewport_width() * 0.5F, camera_.viewport_height() * 0.5F});
    }
    (void)settings_.save(settings_path_);
    notice_ = "Default zoom: " + std::to_string(new_zoom).substr(0U, 4U) + "x";
}

void Controller::update_text_size(int delta, bool wrap) {
    int next = settings_.get().text_size_level + delta;
    if (wrap) next = (next - 1 + 3) % 3 + 1;
    settings_.set_text_size_level(next);
    (void)settings_.save(settings_path_);
    static const char* names[]{"Small", "Medium", "Large"};
    notice_ = std::string("Text size: ") + names[settings_.get().text_size_level - 1];
}

void Controller::set_dropdown_open(bool open, const char* via) {
    if (difficulty_dropdown_open_ == open) return;
    difficulty_dropdown_open_ = open;
    redraw_requested_ = true;
    if (open) {
        const auto& levels = engine::difficulty_presets();
        const auto current = std::find_if(levels.begin(), levels.end(), [this](const auto& level) {
            return level.name == difficulty_.name;
        });
        dropdown_difficulty_index_ = current == levels.end() ? 0U
            : static_cast<std::size_t>(current - levels.begin());
        std::cout << "Dropdown opened via " << via << '\n';
    } else {
        std::cout << "Dropdown closed via " << via << '\n';
    }
}

void Controller::select_difficulty(std::size_t index) {
    const auto& presets = engine::difficulty_presets();
    if (index >= presets.size()) {
        return;
    }
    set_dropdown_open(false, "selection");
    const engine::Difficulty selected = presets[index];
    if (selected.name == "Custom") {
        open_custom_setup();
        return;
    }
    if (selected.name == difficulty_.name) {
        return;
    }
    if (screen_ == Screen::Game && game_ != nullptr &&
        game_->status() == engine::GameStatus::Playing) {
        pending_difficulty_ = selected;
        persist_game();
        return;
    }
    if (screen_ == Screen::Game) {
        new_game(selected, clock_ms());
    } else {
        difficulty_ = selected;
        notice_ = "Difficulty: " + difficulty_.name;
    }
}

void Controller::toggle_click_mode() {
    settings_.set_swapped_clicks(!settings_.get().swapped_clicks);
    (void)settings_.save(settings_path_);
    notice_ = settings_.get().swapped_clicks
        ? "Left click flags; right click reveals."
        : "Left click reveals; right click flags.";
}

void Controller::reset_all_statistics() {
    statistics_.reset();
    scoreboard_.clear();
    persist_services();
    reset_confirmation_open_ = false;
    notice_ = "Statistics and top times reset.";
}

void Controller::persist_services() {
    (void)statistics_.save(statistics_path_);
    (void)scoreboard_.save(scoreboard_path_);
}

services::Statistics Controller::statistics() const {
    return statistics_.get(difficulty_.name);
}

services::Statistics Controller::statistics(const std::string& difficulty) const {
    return statistics_.get(difficulty);
}

std::vector<services::ScoreEntry> Controller::top_times(std::size_t limit) const {
    return scoreboard_.top_times(difficulty_.name, limit);
}

std::vector<services::ScoreEntry> Controller::top_times_for(
    const std::string& difficulty, std::size_t limit) const {
    return scoreboard_.top_times(difficulty, limit);
}

std::string Controller::save_path() const {
    return "minesweeper." + difficulty_.name + ".save";
}

}  // namespace app
