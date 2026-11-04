#pragma once

#include "engine/board.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace engine {

enum class SolverLevel { Counting = 1, Subset = 2, Frontier = 3 };

struct CellProbability {
    int index = -1;
    std::size_t mine_solutions = 0U;
    std::size_t total_solutions = 0U;
    double mine_probability = 0.0;
};

struct SolverExplanation {
    std::string text;
    int source_index = -1;
    std::vector<int> affected_cells;
};

struct SolverStats {
    std::size_t constraints = 0U;
    std::size_t level1_steps = 0U;
    std::size_t level2_steps = 0U;
    std::size_t frontier_components = 0U;
    std::size_t frontier_cells = 0U;
    std::size_t solutions = 0U;
    std::size_t recursion_nodes = 0U;
    std::size_t safe_deductions = 0U;
    std::size_t mine_deductions = 0U;
    bool enumeration_capped = false;
};

struct SolverResult {
    SolverLevel level = SolverLevel::Counting;
    std::vector<int> safe_cells;
    std::vector<int> mine_cells;
    std::vector<CellProbability> probabilities;
    std::vector<SolverExplanation> explanations;
    SolverStats stats;
    bool solved_by_logic = false;
};

/**
 * Purpose: deduce safe cells and mines from revealed numbers and user flags
 * without reading the hidden mine bits; it supplies hints and explanations.
 * Invariants: every deduction follows from the visible constraint equations;
 * Level 1 uses counting, Level 2 adds subset subtraction, and Level 3 adds
 * exact enumeration of independent frontier components.
 * Public complexity: analyse at Levels 1 and 2 is O(I^2 * V) in the worst
 * case for I visible constraints and V cells; Level 3 is O(C * (2^F + E))
 * before its solution/node cap, where C is components, F is frontier width,
 * and E is constraint work. hint performs analyse plus O(S) selection and
 * uses O(V + F + cap) space. The default enumeration cap is 50,000 solutions.
 * Syllabus units: Units 1, 3, 5, and 6.
 */
class Solver {
public:
    [[nodiscard]] static SolverResult analyse(const Board& board,
                                              SolverLevel level,
                                              std::size_t solution_cap = 50000U);

    [[nodiscard]] static std::optional<int> hint(const Board& board,
                                                  SolverLevel level,
                                                  std::size_t solution_cap = 50000U);
};

}  // namespace engine
