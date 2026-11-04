#include "services/benchmark.hpp"

#include "ds/min_heap.hpp"
#include "engine/flood.hpp"
#include "engine/generator.hpp"
#include "engine/solver.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numeric>
#include <sstream>

namespace services {

namespace {

using Clock = std::chrono::steady_clock;

struct PlayResult {
    bool won = false;
    std::size_t guesses = 0U;
    std::size_t recursion_nodes = 0U;
    double elapsed_ms = 0.0;
};

struct GuessChoice {
    double probability = 1.0;
    int index = -1;

    [[nodiscard]] bool operator<(const GuessChoice& other) const noexcept {
        if (probability != other.probability) {
            return probability < other.probability;
        }
        return index < other.index;
    }
};

bool solved(const engine::Board& board) {
    for (int index = 0; index < static_cast<int>(board.cell_count()); ++index) {
        if (!board.cell(index).mine && !board.cell(index).revealed) {
            return false;
        }
    }
    return true;
}

PlayResult play_with_logic(const engine::Board& candidate) {
    const auto started = Clock::now();
    engine::Board board = candidate;
    const int first = board.index(0, 0);
    (void)engine::FloodFill::reveal(board, first);
    std::size_t guesses = 0U;
    std::size_t recursion_nodes = 0U;
    const std::size_t round_cap = board.cell_count() * 3U + 1U;

    for (std::size_t round = 0U; round < round_cap; ++round) {
        if (solved(board)) {
            break;
        }
        const engine::SolverResult analysis = engine::Solver::analyse(
            board, engine::SolverLevel::Frontier, 50000U);
        recursion_nodes += analysis.stats.recursion_nodes;
        bool progress = false;
        for (const int mine : analysis.mine_cells) {
            if (!board.cell(mine).revealed && !board.cell(mine).flagged) {
                board.cell(mine).flagged = true;
                progress = true;
            }
        }
        for (const int safe : analysis.safe_cells) {
            progress = !engine::FloodFill::reveal(board, safe).empty() || progress;
        }
        if (progress) {
            continue;
        }

        ds::MinHeap<GuessChoice> choices;
        for (const engine::CellProbability& probability : analysis.probabilities) {
            if (!board.cell(probability.index).revealed && !board.cell(probability.index).flagged) {
                choices.push({probability.mine_probability, probability.index});
            }
        }
        int guess = -1;
        if (!choices.empty()) {
            guess = choices.top().index;
        } else {
            for (int index = 0; index < static_cast<int>(board.cell_count()); ++index) {
                if (!board.cell(index).revealed && !board.cell(index).flagged) {
                    guess = index;
                    break;
                }
            }
        }
        if (guess < 0) {
            break;
        }
        ++guesses;
        if (board.has_mine(guess)) {
            break;
        }
        (void)engine::FloodFill::reveal(board, guess);
    }

    const auto finished = Clock::now();
    const double elapsed = static_cast<double>(
        std::chrono::duration_cast<std::chrono::microseconds>(finished - started).count()) / 1000.0;
    return {solved(board), guesses, recursion_nodes, elapsed};
}

std::size_t estimated_memory(const engine::Difficulty& difficulty, engine::MineStorageKind kind) {
    const std::size_t cells = static_cast<std::size_t>(difficulty.rows) *
                              static_cast<std::size_t>(difficulty.columns);
    const std::size_t neighbour_storage = cells * (sizeof(std::vector<int>) + 8U * sizeof(int));
    const std::size_t dense_storage = cells * sizeof(std::uint8_t);
    const std::size_t sparse_storage = static_cast<std::size_t>(difficulty.mines) *
                                       sizeof(ds::SparseMatrix<std::uint8_t>::Triplet);
    return cells * sizeof(engine::Cell) + neighbour_storage +
           (kind == engine::MineStorageKind::Dense ? dense_storage : sparse_storage);
}

double lookup_time_ns(const engine::Board& board, std::size_t repetitions) {
    volatile std::size_t sink = 0U;
    const auto started = Clock::now();
    for (std::size_t repeat = 0U; repeat < repetitions; ++repeat) {
        for (int index = 0; index < static_cast<int>(board.cell_count()); ++index) {
            sink += board.has_mine(index) ? 1U : 0U;
        }
    }
    const auto finished = Clock::now();
    (void)sink;
    const std::uint64_t nanoseconds = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(finished - started).count());
    const std::size_t operations = std::max<std::size_t>(1U, repetitions * board.cell_count());
    return static_cast<double>(nanoseconds) / static_cast<double>(operations);
}

}  // namespace

std::vector<BenchmarkRow> BenchmarkRunner::run(const BenchmarkConfig& config) {
    std::vector<BenchmarkRow> rows;
    const std::size_t games = std::max<std::size_t>(1U, config.games_per_difficulty);
    const std::size_t preset_count = engine::difficulty_presets().size() - 1U;
    const std::size_t difficulty_count = preset_count + (config.custom_difficulty.has_value() ? 1U : 0U);
    for (std::size_t difficulty_index = 0U; difficulty_index < difficulty_count; ++difficulty_index) {
        const engine::Difficulty& difficulty = difficulty_index == preset_count
            ? *config.custom_difficulty : engine::difficulty_presets()[difficulty_index];
        BenchmarkRow row;
        row.difficulty = difficulty.name;
        row.games = games;
        double play_time = 0.0;
        double guesses = 0.0;
        double recursion = 0.0;
        double normal_generation = 0.0;
        double guess_free_generation = 0.0;
        const std::uint64_t base_seed = config.seed + difficulty_index * 100000U;

        for (std::size_t game = 0U; game < games; ++game) {
            const std::uint64_t seed = base_seed + game;
            const auto normal_started = Clock::now();
            const engine::Board normal = engine::Generator::generate(
                difficulty, seed, 0, 0, engine::MineStorageKind::Dense);
            const auto normal_finished = Clock::now();
            normal_generation += static_cast<double>(
                std::chrono::duration_cast<std::chrono::microseconds>(normal_finished - normal_started).count()) /
                                1000.0;
            const PlayResult play = play_with_logic(normal);
            row.wins += play.won ? 1U : 0U;
            play_time += play.elapsed_ms;
            guesses += static_cast<double>(play.guesses);
            recursion += static_cast<double>(play.recursion_nodes);

            const engine::GuessFreeOptions options{config.guess_free_attempt_cap,
                                                   config.guess_free_budget_ms, 50000U};
            const auto guessfree_started = Clock::now();
            (void)engine::GuessFreeGenerator::generate(
                difficulty, seed, 0, 0, options, engine::MineStorageKind::Dense);
            const auto guessfree_finished = Clock::now();
            guess_free_generation += static_cast<double>(
                std::chrono::duration_cast<std::chrono::microseconds>(guessfree_finished - guessfree_started).count()) /
                                      1000.0;
        }

        const engine::Board dense = engine::Generator::generate(
            difficulty, base_seed, 0, 0, engine::MineStorageKind::Dense);
        const engine::Board sparse = engine::Generator::generate(
            difficulty, base_seed, 0, 0, engine::MineStorageKind::Sparse);
        row.win_rate = static_cast<double>(row.wins) / static_cast<double>(games);
        row.average_time_ms = play_time / static_cast<double>(games);
        row.average_guesses = guesses / static_cast<double>(games);
        row.average_level3_recursion = recursion / static_cast<double>(games);
        row.normal_generation_ms = normal_generation / static_cast<double>(games);
        row.guess_free_generation_ms = guess_free_generation / static_cast<double>(games);
        row.dense_memory_bytes = estimated_memory(difficulty, engine::MineStorageKind::Dense);
        row.sparse_memory_bytes = estimated_memory(difficulty, engine::MineStorageKind::Sparse);
        row.dense_lookup_ns = lookup_time_ns(dense, 100U);
        row.sparse_lookup_ns = lookup_time_ns(sparse, 100U);
        rows.push_back(row);
    }
    if (!config.csv_path.empty()) {
        (void)write_csv(config.csv_path, rows);
    }
    return rows;
}

bool BenchmarkRunner::write_csv(const std::string& path, const std::vector<BenchmarkRow>& rows) {
    std::ofstream output(path, std::ios::trunc);
    if (!output) {
        return false;
    }
    output << "difficulty,games,wins,win_rate,average_time_ms,average_guesses,"
              "average_level3_recursion,normal_generation_ms,guess_free_generation_ms,"
              "dense_memory_bytes,sparse_memory_bytes,dense_lookup_ns,sparse_lookup_ns\n";
    output << std::fixed << std::setprecision(3);
    for (const BenchmarkRow& row : rows) {
        output << row.difficulty << ',' << row.games << ',' << row.wins << ',' << row.win_rate << ','
               << row.average_time_ms << ',' << row.average_guesses << ','
               << row.average_level3_recursion << ',' << row.normal_generation_ms << ','
               << row.guess_free_generation_ms << ',' << row.dense_memory_bytes << ','
               << row.sparse_memory_bytes << ',' << row.dense_lookup_ns << ','
               << row.sparse_lookup_ns << '\n';
    }
    return static_cast<bool>(output);
}

}  // namespace services
