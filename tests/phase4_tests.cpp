#include "engine/generator.hpp"
#include "services/scoreboard.hpp"
#include "services/settings.hpp"
#include "services/statistics.hpp"
#include "services/storage.hpp"
#include "services/themes.hpp"

#include <cassert>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

const std::string temp_path(const std::string& name) {
    return name;
}

std::vector<int> state_signature(const engine::Game& game) {
    std::vector<int> result{static_cast<int>(game.status()), game.flag_count()};
    for (int index = 0; index < static_cast<int>(game.board().cell_count()); ++index) {
        const engine::Cell& cell = game.board().cell(index);
        result.push_back(cell.mine ? 1 : 0);
        result.push_back(cell.revealed ? 1 : 0);
        result.push_back(cell.flagged ? 1 : 0);
        result.push_back(cell.adjacent_mines);
    }
    return result;
}

void test_guess_free_generation() {
    engine::GuessFreeOptions options;
    options.attempt_cap = 200U;
    options.budget_ms = 10000U;
    options.solution_cap = 5000U;
    const engine::GuessFreeResult result = engine::GuessFreeGenerator::generate(
        engine::difficulty_by_name("Easy"), 4040U, 4, 4, options);
    assert(result.attempts > 0U);
    assert(!result.notice.empty());
    assert(result.guess_free);
    assert(result.guesses == 0U);
    assert(!result.board.has_mine(result.board.index(4, 4)));
}

void test_save_load_replay_and_corruption() {
    engine::Game original(engine::difficulty_by_name("Easy"), 5050U);
    const int first = original.board().index(4, 4);
    assert(original.reveal(first).changed);
    int mine = -1;
    int safe = -1;
    for (int index = 0; index < static_cast<int>(original.board().cell_count()); ++index) {
        if (original.board().cell(index).mine && mine < 0) {
            mine = index;
        }
        if (!original.board().cell(index).mine && !original.board().cell(index).revealed && safe < 0) {
            safe = index;
        }
    }
    assert(mine >= 0 && safe >= 0);
    assert(original.toggle_flag(mine).changed);
    assert(original.reveal(safe).changed);

    const auto save_data = services::Storage::from_game(original);
    assert(save_data.has_value());
    const std::string serialized = services::Storage::serialize(*save_data);
    const auto parsed = services::Storage::deserialize(serialized);
    assert(parsed.has_value());
    assert(parsed->status == engine::GameStatus::Playing);
    const auto replayed = services::Storage::replay(*parsed);
    assert(replayed.has_value());
    assert(replayed->status() == engine::GameStatus::Playing);
    assert(state_signature(original) == state_signature(*replayed));
    assert(services::Storage::save(temp_path("phase4_save.txt"), *save_data));
    assert(services::Storage::load(temp_path("phase4_save.txt")).has_value());

    std::string corrupted = serialized;
    corrupted[corrupted.find("seed=") + 5U] = '9';
    assert(!services::Storage::deserialize(corrupted).has_value());
}

void test_maximum_flags_save_and_replay() {
    engine::Game game(engine::difficulty_by_name("Easy"), 5150U);
    assert(game.reveal(game.board().index(4, 4)).changed);
    int safe_candidate = -1;
    for (int index = 0; index < static_cast<int>(game.board().cell_count()); ++index) {
        const engine::Cell& cell = game.board().cell(index);
        if (!cell.revealed && !cell.mine && safe_candidate < 0) safe_candidate = index;
        if (!cell.revealed && cell.mine) assert(game.toggle_flag(index).changed);
    }
    assert(game.flag_count() == game.board().mine_count());
    assert(safe_candidate >= 0 && !game.toggle_flag(safe_candidate).changed);
    auto data = services::Storage::from_game(game);
    assert(data.has_value());
    const auto replayed = services::Storage::replay(*data);
    assert(replayed.has_value());
    assert(replayed->flag_count() == replayed->board().mine_count());
    assert(replayed->remaining_mines() == 0);
}

void test_finished_save_status_and_frozen_time() {
    engine::Game lost(engine::difficulty_by_name("Easy"), 5151U);
    assert(lost.reveal(lost.board().index(4, 4)).changed);
    int mine = -1;
    for (int index = 0; index < static_cast<int>(lost.board().cell_count()); ++index) {
        if (lost.board().cell(index).mine) {
            mine = index;
            break;
        }
    }
    assert(mine >= 0 && lost.reveal(mine).lost);
    auto lost_data = services::Storage::from_game(lost);
    assert(lost_data.has_value());
    lost_data->elapsed_ms = 4321U;
    const auto loaded_lost = services::Storage::deserialize(services::Storage::serialize(*lost_data));
    assert(loaded_lost.has_value());
    assert(loaded_lost->status == engine::GameStatus::Lost);
    assert(loaded_lost->elapsed_ms == 4321U);
    const auto replayed_lost = services::Storage::replay(*loaded_lost);
    assert(replayed_lost.has_value() && replayed_lost->status() == engine::GameStatus::Lost);

    engine::Game won(engine::difficulty_by_name("Easy"), 6161U);
    assert(won.reveal(won.board().index(4, 4)).changed);
    for (int index = 0; index < static_cast<int>(won.board().cell_count()) &&
                        won.status() == engine::GameStatus::Playing; ++index) {
        if (!won.board().cell(index).mine && !won.board().cell(index).revealed) {
            (void)won.reveal(index);
        }
    }
    assert(won.status() == engine::GameStatus::Won);
    auto won_data = services::Storage::from_game(won);
    assert(won_data.has_value());
    won_data->elapsed_ms = 7654U;
    const auto parsed_won = services::Storage::deserialize(services::Storage::serialize(*won_data));
    assert(parsed_won.has_value() && parsed_won->elapsed_ms == 7654U);
    const auto replayed_won = services::Storage::replay(*parsed_won);
    assert(replayed_won.has_value() && replayed_won->status() == engine::GameStatus::Won);
}

void test_extreme_save_migration_is_safe() {
    engine::Game game(engine::difficulty_by_name("Easy"), 10101U);
    assert(game.reveal(game.board().index(4, 4)).changed);
    auto data = services::Storage::from_game(game);
    assert(data.has_value());
    data->difficulty = "Extreme";
    const auto migrated = services::Storage::deserialize(services::Storage::serialize(*data));
    assert(migrated.has_value());
    assert(!services::Storage::replay(*migrated).has_value());
}

void test_scoreboard_and_stats() {
    services::Scoreboard scoreboard;
    scoreboard.record("Easy", {900U, 1U});
    scoreboard.record("Easy", {300U, 2U});
    scoreboard.record("Easy", {600U, 3U});
    scoreboard.record("Easy", {100U, 4U});
    const auto top = scoreboard.top_times("Easy");
    assert(top.size() == 4U);
    assert(top[0].time_ms == 100U && top[1].time_ms == 300U && top[2].time_ms == 600U);
    assert(scoreboard.save(temp_path("phase4_scores.txt")));
    services::Scoreboard loaded_scores;
    assert(loaded_scores.load(temp_path("phase4_scores.txt")));
    assert(loaded_scores.top_times("Easy") == top);

    services::StatisticsStore statistics;
    statistics.record("Easy", true, 900U);
    statistics.record("Easy", true, 500U);
    statistics.record("Easy", false, 0U);
    statistics.record("Easy", true, 700U);
    const services::Statistics easy = statistics.get("Easy");
    assert(easy.games_played == 4U && easy.wins == 3U);
    assert(easy.best_time_ms == 500U && easy.current_streak == 1U && easy.best_streak == 2U);
    assert(statistics.save(temp_path("phase4_stats.txt")));
    services::StatisticsStore loaded_stats;
    assert(loaded_stats.load(temp_path("phase4_stats.txt")));
    assert(loaded_stats.get("Easy").games_played == 4U);
}

void test_stats_and_scoreboard_reset_persistence() {
    services::StatisticsStore statistics;
    services::Scoreboard scoreboard;
    for (const engine::Difficulty& difficulty : engine::difficulty_presets()) {
        statistics.record(difficulty.name, true, 1000U);
        statistics.record(difficulty.name, false, 2000U);
        scoreboard.record(difficulty.name, {1000U, 17U});
    }
    statistics.reset();
    scoreboard.clear();
    const std::string stats_path = temp_path("phase4_reset_stats.txt");
    const std::string scores_path = temp_path("phase4_reset_scores.txt");
    assert(statistics.save(stats_path));
    assert(scoreboard.save(scores_path));
    services::StatisticsStore loaded_stats;
    services::Scoreboard loaded_scores;
    assert(loaded_stats.load(stats_path));
    assert(loaded_scores.load(scores_path));
    for (const engine::Difficulty& difficulty : engine::difficulty_presets()) {
        const services::Statistics value = loaded_stats.get(difficulty.name);
        assert(value.games_played == 0U && value.wins == 0U && value.best_time_ms == 0U);
        assert(value.current_streak == 0U && value.best_streak == 0U);
        assert(loaded_scores.top_times(difficulty.name).empty());
    }
    std::filesystem::remove(stats_path);
    std::filesystem::remove(scores_path);
}

void test_settings_and_themes() {
    services::SettingsStore settings;
    settings.set_hold_duration_ms(1);
    settings.set_default_zoom(99.0);
    assert(settings.get().hold_duration_ms == 150);
    assert(settings.get().default_zoom == 3.0);
    settings.set_theme("ocean");
    settings.set_animations(false);
    settings.set_swapped_clicks(true);
    settings.set_large_text(false);
    assert(settings.save(temp_path("phase4_settings.txt")));
    services::SettingsStore loaded;
    assert(loaded.load(temp_path("phase4_settings.txt")));
    assert(loaded.get().theme == "ocean" && !loaded.get().animations);
    assert(loaded.get().swapped_clicks);
    assert(!loaded.get().large_text);
    assert(loaded.get().text_size_level == 2);
    loaded.set_text_size_level(1);
    assert(loaded.save(temp_path("phase4_settings.txt")));
    services::SettingsStore loaded_small;
    assert(loaded_small.load(temp_path("phase4_settings.txt")));
    assert(loaded_small.get().text_size_level == 1 && !loaded_small.get().large_text);
    {
        std::ofstream legacy(temp_path("phase4_legacy_settings.txt"));
        legacy << "theme=light\ncolour_blind_numbers=1\ndifficulty=Extreme\nswapped_clicks=0\n";
    }
    services::SettingsStore legacy_settings;
    assert(legacy_settings.load(temp_path("phase4_legacy_settings.txt")));

    services::ThemeRegistry themes;
    assert(themes.names().size() == 6U);
    assert(themes.find("light") != nullptr && themes.find("dark") != nullptr);
    assert(themes.select("lavender"));
    assert(themes.current_name() == "lavender");
    assert(!themes.select("missing"));
}

void test_stats_v2_and_legacy_migration() {
    services::StatisticsStore stats;
    stats.record("Easy", true, 1200U, 10U);
    stats.record("Easy", false, 500U, 20U);
    stats.record("Easy", true, 2000U, 30U);
    stats.record("Custom", true, 900U, 40U);
    const auto easy = stats.get("Easy");
    assert(easy.games_played == 3U && easy.wins == 2U && easy.losses == 1U);
    assert(easy.current_streak == 1U && easy.best_streak == 1U);
    assert(easy.best_time_ms == 1200U && easy.total_win_time_ms == 3200U);
    assert(easy.total_time_played_ms == 3700U && easy.last_played_epoch_s == 30U);
    assert(stats.get("Custom").best_time_ms == 0U);
    const std::string v2_path = temp_path("phase4_stats_v2.txt");
    assert(stats.save(v2_path));
    services::StatisticsStore reloaded;
    assert(reloaded.load(v2_path));
    assert(reloaded.get("Easy").total_time_played_ms == 3700U);
    reloaded.reset();
    assert(reloaded.get("Easy").games_played == 0U);
    const std::string legacy_path = temp_path("phase4_stats_legacy.txt");
    {
        std::ofstream legacy(legacy_path);
        legacy << "Easy\t2\t1\t900\t0\t1\n"
               << "Extreme\t9\t8\t100\t0\t1\n";
    }
    assert(reloaded.load(legacy_path));
    const auto migrated = reloaded.get("Easy");
    assert(migrated.games_played == 2U && migrated.losses == 1U);
    assert(migrated.total_time_played_ms == 0U && migrated.last_played_epoch_s == 0U);
    assert(reloaded.get("Extreme").games_played == 0U);
}

}  // namespace

int main() {
    test_guess_free_generation();
    test_save_load_replay_and_corruption();
    test_maximum_flags_save_and_replay();
    test_finished_save_status_and_frozen_time();
    test_extreme_save_migration_is_safe();
    test_scoreboard_and_stats();
    test_stats_and_scoreboard_reset_persistence();
    test_settings_and_themes();
    test_stats_v2_and_legacy_migration();
    std::cout << "Phase 4 tests passed\n";
    return 0;
}
