#pragma once

#include "engine/board.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace engine {

/**
 * Purpose: create deterministic boards with a safe first-click neighbourhood.
 * Invariants: returned board has the requested dimensions, exactly the
 * requested mine count, and a safe first-click neighbourhood.
 * Public complexity: generate is O(rows*columns + m) time and O(rows*columns)
 * space for the board and shuffle workspace.
 * Syllabus unit: Unit 1 (randomized generation and reproducibility).
 */
class Generator {
public:
    [[nodiscard]] static Board generate(const Difficulty& difficulty,
                                        std::uint64_t seed,
                                        int first_click_row,
                                        int first_click_column,
                                        MineStorageKind storage_kind = MineStorageKind::Dense);
};

struct GuessFreeOptions {
    std::size_t attempt_cap = 100U;
    std::uint64_t budget_ms = 5000U;
    std::size_t solution_cap = 50000U;
};

struct GuessFreeResult {
    Board board;
    bool guess_free = false;
    bool fallback_used = false;
    std::size_t attempts = 0U;
    std::size_t guesses = 0U;
    std::uint64_t elapsed_ms = 0U;
    std::string notice;
};

/**
 * Purpose: repeatedly generate and logically verify boards until one can be
 * solved without guessing, with deterministic attempt seeds and a time cap.
 * Invariants: a successful result has guess_free=true and zero guesses; a
 * fallback result is still a valid first-click-safe board and explains why it
 * was returned; the returned board is untouched by the verification copy.
 * Public complexity: each verification costs O(K * A), where K is the number
 * of logical solver rounds and A is the solver analysis cost; generation uses
 * O(V) board space plus solver workspace. Attempts stop at the cap or budget.
 * Syllabus units: Units 1, 5, and 6 (randomized search and backtracking).
 */
class GuessFreeGenerator {
public:
    [[nodiscard]] static GuessFreeResult generate(const Difficulty& difficulty,
                                                  std::uint64_t seed,
                                                  int first_click_row,
                                                  int first_click_column,
                                                  const GuessFreeOptions& options = {},
                                                  MineStorageKind storage_kind = MineStorageKind::Dense);
};

}  // namespace engine
