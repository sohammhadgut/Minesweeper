#include "engine/generator.hpp"

#include "engine/flood.hpp"
#include "engine/solver.hpp"

#include <algorithm>
#include <chrono>

namespace engine {

Board Generator::generate(const Difficulty& difficulty,
                          std::uint64_t seed,
                          int first_click_row,
                          int first_click_column,
                          MineStorageKind storage_kind) {
    Board board(difficulty, storage_kind);
    board.reset(seed);
    board.first_click_safe(first_click_row, first_click_column);
    return board;
}

namespace {

bool logically_solves(const Board& candidate,
                      int first_click_row,
                      int first_click_column,
                      std::size_t solution_cap) {
    Board simulation = candidate;
    const int first_click = simulation.index(first_click_row, first_click_column);
    (void)FloodFill::reveal(simulation, first_click);
    const std::size_t maximum_rounds = simulation.cell_count() * 2U + 1U;
    for (std::size_t round = 0U; round < maximum_rounds; ++round) {
        bool all_safe_revealed = true;
        for (int index = 0; index < static_cast<int>(simulation.cell_count()); ++index) {
            if (!simulation.cell(index).mine && !simulation.cell(index).revealed) {
                all_safe_revealed = false;
                break;
            }
        }
        if (all_safe_revealed) {
            return true;
        }

        const SolverResult result = Solver::analyse(
            simulation, SolverLevel::Frontier, solution_cap);
        if (result.safe_cells.empty() && result.mine_cells.empty()) {
            return false;
        }
        bool progress = false;
        for (const int mine : result.mine_cells) {
            Cell& cell = simulation.cell(mine);
            if (!cell.revealed && !cell.flagged) {
                cell.flagged = true;
                progress = true;
            }
        }
        for (const int safe : result.safe_cells) {
            const std::vector<RevealEvent> revealed = FloodFill::reveal(simulation, safe);
            progress = !revealed.empty() || progress;
        }
        if (!progress) {
            return false;
        }
    }
    return false;
}

}  // namespace

GuessFreeResult GuessFreeGenerator::generate(const Difficulty& difficulty,
                                             std::uint64_t seed,
                                             int first_click_row,
                                             int first_click_column,
                                             const GuessFreeOptions& options,
                                             MineStorageKind storage_kind) {
    const auto started = std::chrono::steady_clock::now();
    const std::size_t attempts_allowed = std::max<std::size_t>(1U, options.attempt_cap);
    Board latest = Generator::generate(
        difficulty, seed, first_click_row, first_click_column, storage_kind);
    GuessFreeResult result{latest, false, false, 0U, 0U, 0U, {}};

    for (std::size_t attempt = 0U; attempt < attempts_allowed; ++attempt) {
        if (attempt > 0U) {
            const auto now = std::chrono::steady_clock::now();
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - started).count();
            if (static_cast<std::uint64_t>(elapsed) >= options.budget_ms) {
                break;
            }
            const std::uint64_t attempt_seed = seed +
                static_cast<std::uint64_t>(attempt) * 0x9E3779B97F4A7C15ULL;
            latest = Generator::generate(
                difficulty, attempt_seed, first_click_row, first_click_column, storage_kind);
        }
        ++result.attempts;
        if (logically_solves(latest, first_click_row, first_click_column, options.solution_cap)) {
            const auto finished = std::chrono::steady_clock::now();
            result.board = latest;
            result.guess_free = true;
            result.elapsed_ms = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(finished - started).count());
            result.notice = "Generated and verified a guess-free board.";
            return result;
        }
    }

    const auto finished = std::chrono::steady_clock::now();
    result.board = latest;
    result.fallback_used = true;
    result.elapsed_ms = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(finished - started).count());
    result.notice = "No guess-free board was found within the configured budget; "
                    "using a deterministic first-click-safe fallback board.";
    return result;
}

}  // namespace engine
