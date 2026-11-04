#include "engine/flood.hpp"
#include "engine/generator.hpp"
#include "engine/solver.hpp"
#include "services/benchmark.hpp"

#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>

namespace {

void test_benchmark_csv() {
    services::BenchmarkConfig config;
    config.games_per_difficulty = 1U;
    config.csv_path = "phase7_benchmark.csv";
    config.guess_free_attempt_cap = 1U;
    config.guess_free_budget_ms = 100U;
    const auto rows = services::BenchmarkRunner::run(config);
    assert(rows.size() + 1U == engine::difficulty_presets().size());
    for (const services::BenchmarkRow& row : rows) {
        assert(row.games == 1U);
        assert(row.wins <= row.games);
        assert(row.dense_memory_bytes > 0U);
        assert(row.sparse_memory_bytes > 0U);
    }
    std::ifstream csv(config.csv_path);
    assert(csv.good());
    std::size_t lines = 0U;
    std::string line;
    while (std::getline(csv, line)) {
        ++lines;
    }
    assert(lines == rows.size() + 1U);
}

void test_solver_and_generation_performance() {
    const engine::Difficulty& expert = engine::difficulty_by_name("Expert");
    engine::Board board = engine::Generator::generate(expert, 7777U, 0, 0);
    (void)engine::FloodFill::reveal(board, board.index(0, 0));
    const auto started = std::chrono::steady_clock::now();
    (void)engine::Solver::analyse(board, engine::SolverLevel::Counting);
    (void)engine::Solver::analyse(board, engine::SolverLevel::Subset);
    const auto finished = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(finished - started).count();
    assert(elapsed < 1000);

    engine::GuessFreeOptions options{2U, 5000U, 5000U};
    const auto hard_started = std::chrono::steady_clock::now();
    const engine::GuessFreeResult result = engine::GuessFreeGenerator::generate(
        engine::difficulty_by_name("Hard"), 8888U, 0, 0, options);
    const auto hard_finished = std::chrono::steady_clock::now();
    const auto hard_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        hard_finished - hard_started).count();
    assert(hard_elapsed < 5000 || result.fallback_used);
    assert(result.guess_free || result.fallback_used);
    assert(!result.notice.empty());
}

}  // namespace

int main() {
    test_benchmark_csv();
    test_solver_and_generation_performance();
    std::cout << "Phase 7 tests passed\n";
    return 0;
}
