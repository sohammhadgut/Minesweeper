#pragma once

#include "engine/board.hpp"

#include <cstddef>
#include <vector>

namespace engine {

struct RevealEvent {
    int index = -1;
    std::size_t depth = 0U;
};

/**
 * Purpose: reveal a safe connected region with breadth-first search and retain
 * each cell's shortest BFS distance from the starting cell for later ripple
 * animation.
 * Invariants: the queue contains discovered but unprocessed cells; each cell
 * is enqueued at most once; mines, flags, and already revealed cells are never
 * revealed by this operation.
 * Public complexity: reveal is O(V + E) time and O(V) space in the worst case,
 * where V is the board cell count and E is the examined 8-neighbour edges;
 * on a rectangular board E is O(V). Each returned event is produced once.
 * Syllabus units: Units 3 and 6 (BFS, circular queue, grid graph).
 */
class FloodFill {
public:
    [[nodiscard]] static std::vector<RevealEvent> reveal(Board& board, int start_index);
};

}  // namespace engine
