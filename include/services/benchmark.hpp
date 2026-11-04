#pragma once

#include "engine/board.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace services {

struct BenchmarkConfig {
    std::size_t games_per_difficulty = 3U;
    std::uint64_t seed = 7000U;
    std::string csv_path = "benchmark.csv";
    std::size_t guess_free_attempt_cap = 5U;
    std::uint64_t guess_free_budget_ms = 250U;
    std::optional<engine::Difficulty> custom_difficulty;
};

struct BenchmarkRow {
    std::string difficulty;
    std::size_t games = 0U;
    std::size_t wins = 0U;
    double win_rate = 0.0;
    double average_time_ms = 0.0;
    double average_guesses = 0.0;
    double average_level3_recursion = 0.0;
    double normal_generation_ms = 0.0;
    double guess_free_generation_ms = 0.0;
    std::size_t dense_memory_bytes = 0U;
    std::size_t sparse_memory_bytes = 0U;
    double dense_lookup_ns = 0.0;
    double sparse_lookup_ns = 0.0;
};

/**
 * Purpose: measure gameplay, solver, generation, and dense/sparse storage
 * behavior with deterministic seeds and write portable CSV results.
 * Invariants: each row corresponds to one official difficulty; wins <= games;
 * timing fields are nonnegative; benchmark play never mutates production save
 * files or GUI state.
 * Public complexity: run is O(D * G * (V + solver_work)) plus bounded
 * generation attempts; CSV output is O(D). Memory estimates are O(1), while
 * temporary boards use O(V), where D is difficulties and G is games each.
 * Syllabus units: Units 1, 2, 5, and 6.
 */
class BenchmarkRunner {
public:
    [[nodiscard]] static std::vector<BenchmarkRow> run(const BenchmarkConfig& config);
    [[nodiscard]] static bool write_csv(const std::string& path,
                                         const std::vector<BenchmarkRow>& rows);
};

}  // namespace services
