#include "engine/flood.hpp"
#include "engine/generator.hpp"
#include "engine/solver.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>

namespace {

void expose_first_region(engine::Board& board, std::uint64_t seed) {
    const int row = static_cast<int>(seed % static_cast<std::uint64_t>(board.rows()));
    const int column = static_cast<int>((seed * 3U) % static_cast<std::uint64_t>(board.columns()));
    board.reset(seed);
    board.first_click_safe(row, column);
    (void)engine::FloodFill::reveal(board, board.index(row, column));
}

void assert_sound(const engine::Board& board, const engine::SolverResult& result) {
    for (const int safe : result.safe_cells) {
        assert(!board.has_mine(safe));
    }
    for (const int mine : result.mine_cells) {
        assert(board.has_mine(mine));
    }
    for (const engine::CellProbability& probability : result.probabilities) {
        assert(probability.total_solutions > 0U);
        assert(probability.mine_solutions <= probability.total_solutions);
        assert(probability.mine_probability >= 0.0);
        assert(probability.mine_probability <= 1.0);
    }
}

void test_soundness_all_levels() {
    for (const engine::Difficulty& difficulty : engine::difficulty_presets()) {
        for (int board_number = 0; board_number < 1000; ++board_number) {
            const std::uint64_t seed = static_cast<std::uint64_t>(board_number) +
                                       static_cast<std::uint64_t>(difficulty.rows * 1000);
            engine::Board board = engine::Generator::generate(
                difficulty, seed, 0, 0, engine::MineStorageKind::Dense);
            expose_first_region(board, seed);
            for (const engine::SolverLevel level : {engine::SolverLevel::Counting,
                                                    engine::SolverLevel::Subset,
                                                    engine::SolverLevel::Frontier}) {
                const engine::SolverResult result = engine::Solver::analyse(board, level, 5000U);
                assert_sound(board, result);
                if (!result.safe_cells.empty()) {
                    const auto hint = engine::Solver::hint(board, level, 5000U);
                    assert(hint.has_value());
                    assert(!board.has_mine(*hint));
                }
            }
        }
    }
}

void test_counting_and_explanation() {
    engine::Board board = engine::Generator::generate(
        engine::difficulty_by_name("Easy"), 9090U, 4, 4, engine::MineStorageKind::Dense);
    (void)engine::FloodFill::reveal(board, board.index(4, 4));
    const engine::SolverResult result = engine::Solver::analyse(board, engine::SolverLevel::Counting);
    assert(result.stats.constraints > 0U);
    for (const engine::SolverExplanation& explanation : result.explanations) {
        assert(!explanation.text.empty());
        assert(!explanation.affected_cells.empty());
    }
}

void test_level_three_probabilities() {
    engine::Board board = engine::Generator::generate(
        engine::difficulty_by_name("Medium"), 1212U, 8, 8, engine::MineStorageKind::Dense);
    (void)engine::FloodFill::reveal(board, board.index(8, 8));
    const engine::SolverResult result = engine::Solver::analyse(board, engine::SolverLevel::Frontier, 50000U);
    assert_sound(board, result);
    assert(result.stats.frontier_cells >= result.probabilities.size());
}

}  // namespace

int main() {
    test_soundness_all_levels();
    test_counting_and_explanation();
    test_level_three_probabilities();
    std::cout << "Phase 3 tests passed\n";
    return 0;
}
