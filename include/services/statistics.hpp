#pragma once

#include "ds/hash_map.hpp"

#include <cstdint>
#include <string>

namespace services {

struct Statistics {
    std::uint64_t games_played = 0U;
    std::uint64_t wins = 0U;
    std::uint64_t losses = 0U;
    std::uint64_t best_time_ms = 0U;
    std::uint64_t total_win_time_ms = 0U;
    std::uint64_t total_time_played_ms = 0U;
    std::uint64_t last_played_epoch_s = 0U;
    std::uint64_t current_streak = 0U;
    std::uint64_t best_streak = 0U;

    [[nodiscard]] double win_rate() const noexcept {
        return games_played == 0U ? 0.0 : static_cast<double>(wins) / static_cast<double>(games_played);
    }
};

/**
 * Purpose: persist per-difficulty games, wins, best time, and streak values.
 * Invariants: wins <= games_played, best streak >= current streak only after a
 * loss or reset, and best_time_ms is zero when no win exists.
 * Public complexity: record/get/reset are average O(1), save/load are O(D),
 * and storage is O(D), where D is difficulty count.
 * Syllabus unit: Unit 6.
 */
class StatisticsStore {
public:
    void record(const std::string& difficulty, bool won, std::uint64_t time_ms,
                std::uint64_t epoch_seconds = 0U);
    [[nodiscard]] Statistics get(const std::string& difficulty) const;
    void reset() noexcept;
    [[nodiscard]] bool save(const std::string& path) const;
    [[nodiscard]] bool load(const std::string& path);

private:
    ds::HashMap<std::string, Statistics> values_;
};

}  // namespace services
