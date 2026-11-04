#include "engine/flood.hpp"

#include "ds/queue.hpp"

#include <utility>

namespace engine {

std::vector<RevealEvent> FloodFill::reveal(Board& board, int start_index) {
    std::vector<RevealEvent> events;
    if (start_index < 0 || start_index >= static_cast<int>(board.cell_count())) {
        return events;
    }
    const Cell& start_cell = board.cell(start_index);
    if (start_cell.mine || start_cell.flagged || start_cell.revealed) {
        return events;
    }

    struct WorkItem {
        int index = -1;
        std::size_t depth = 0U;
    };
    ds::CircularQueue<WorkItem> work;
    std::vector<bool> discovered(board.cell_count(), false);
    work.push(WorkItem{start_index, 0U});
    discovered[static_cast<std::size_t>(start_index)] = true;

    while (!work.empty()) {
        const WorkItem current = work.front();
        work.pop();
        Cell& cell = board.cell(current.index);
        if (cell.mine || cell.flagged || cell.revealed) {
            continue;
        }
        cell.revealed = true;
        events.push_back(RevealEvent{current.index, current.depth});

        if (cell.adjacent_mines != 0U) {
            continue;
        }
        for (const int neighbour : board.neighbours(current.index)) {
            const std::size_t neighbour_position = static_cast<std::size_t>(neighbour);
            const Cell& neighbour_cell = board.cell(neighbour);
            if (!discovered[neighbour_position] && !neighbour_cell.mine &&
                !neighbour_cell.flagged && !neighbour_cell.revealed) {
                discovered[neighbour_position] = true;
                work.push(WorkItem{neighbour, current.depth + 1U});
            }
        }
    }
    return events;
}

}  // namespace engine
