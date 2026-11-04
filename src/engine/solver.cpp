#include "engine/solver.hpp"

#include "ds/min_heap.hpp"
#include "ds/queue.hpp"
#include "ds/stack.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <utility>

namespace engine {

namespace {

struct Constraint {
    int source_index = -1;
    std::vector<int> cells;
    int required_mines = 0;
};

struct ConstraintSet {
    std::vector<Constraint> constraints;
    bool consistent = true;
};

struct KnownCells {
    std::vector<bool> safe;
    std::vector<bool> mines;
};

struct FrontierChoice {
    int priority = 0;
    int index = -1;
};

struct FrontierChoiceCompare {
    bool operator()(const FrontierChoice& first, const FrontierChoice& second) const noexcept {
        if (first.priority != second.priority) {
            return first.priority < second.priority;
        }
        return first.index < second.index;
    }
};

struct ComponentResult {
    std::vector<int> cells;
    std::vector<std::size_t> mine_counts;
    std::size_t solutions = 0U;
    std::size_t recursion_nodes = 0U;
    bool capped = false;
};

[[nodiscard]] bool contains_sorted(const std::vector<int>& values, int value) {
    return std::binary_search(values.begin(), values.end(), value);
}

[[nodiscard]] bool is_strict_subset(const std::vector<int>& subset,
                                    const std::vector<int>& superset) {
    return subset.size() < superset.size() &&
           std::includes(superset.begin(), superset.end(), subset.begin(), subset.end());
}

[[nodiscard]] std::string coordinate_text(const Board& board, int index) {
    const auto [row, column] = board.coordinates(index);
    std::ostringstream output;
    output << '(' << row + 1 << ',' << column + 1 << ')';
    return output.str();
}

[[nodiscard]] ConstraintSet build_constraints(const Board& board, const KnownCells& known) {
    ConstraintSet result;
    for (int source = 0; source < static_cast<int>(board.cell_count()); ++source) {
        const Cell& source_cell = board.cell(source);
        if (!source_cell.revealed || source_cell.mine) {
            continue;
        }
        Constraint constraint;
        constraint.source_index = source;
        constraint.required_mines = static_cast<int>(source_cell.adjacent_mines);
        for (const int neighbour : board.neighbours(source)) {
            const Cell& neighbour_cell = board.cell(neighbour);
            if (neighbour_cell.flagged || known.mines[static_cast<std::size_t>(neighbour)]) {
                --constraint.required_mines;
            } else if (!neighbour_cell.revealed && !known.safe[static_cast<std::size_t>(neighbour)]) {
                constraint.cells.push_back(neighbour);
            }
        }
        std::sort(constraint.cells.begin(), constraint.cells.end());
        constraint.cells.erase(std::unique(constraint.cells.begin(), constraint.cells.end()),
                               constraint.cells.end());
        if (constraint.required_mines < 0 ||
            constraint.required_mines > static_cast<int>(constraint.cells.size())) {
            result.consistent = false;
            continue;
        }
        if (!constraint.cells.empty()) {
            result.constraints.push_back(std::move(constraint));
        }
    }
    return result;
}

void add_explanation(SolverResult& result,
                     const Board& board,
                     int source,
                     const std::vector<int>& cells,
                     bool mines,
                     const std::string& prefix = "") {
    if (cells.empty()) {
        return;
    }
    const int value = static_cast<int>(board.adjacent_mines(source));
    std::ostringstream text;
    if (!prefix.empty()) {
        text << prefix;
    } else {
        text << value << " at " << coordinate_text(board, source) << " has " << cells.size()
             << " hidden neighbours, so all are " << (mines ? "mines." : "safe.");
    }
    result.explanations.push_back(SolverExplanation{text.str(), source, cells});
}

bool add_safe(KnownCells& known,
              SolverResult& result,
              const Board& board,
              int source,
              int cell,
              bool make_explanation = true) {
    const std::size_t position = static_cast<std::size_t>(cell);
    if (known.mines[position]) {
        return false;
    }
    if (known.safe[position]) {
        return false;
    }
    known.safe[position] = true;
    result.safe_cells.push_back(cell);
    ++result.stats.safe_deductions;
    if (make_explanation) {
        add_explanation(result, board, source, std::vector<int>{cell}, false);
    }
    return true;
}

bool add_mine(KnownCells& known,
              SolverResult& result,
              const Board& board,
              int source,
              int cell,
              bool make_explanation = true) {
    const std::size_t position = static_cast<std::size_t>(cell);
    if (known.safe[position]) {
        return false;
    }
    if (known.mines[position]) {
        return false;
    }
    known.mines[position] = true;
    result.mine_cells.push_back(cell);
    ++result.stats.mine_deductions;
    if (make_explanation) {
        add_explanation(result, board, source, std::vector<int>{cell}, true);
    }
    return true;
}

bool apply_counting(const Board& board, KnownCells& known, SolverResult& result) {
    bool changed_any = false;
    while (true) {
        const ConstraintSet constraint_set = build_constraints(board, known);
        result.stats.constraints = std::max(result.stats.constraints, constraint_set.constraints.size());
        if (!constraint_set.consistent) {
            return changed_any;
        }
        bool changed = false;
        for (const Constraint& constraint : constraint_set.constraints) {
            std::vector<int> newly_deduced;
            if (constraint.required_mines == 0) {
                for (const int cell : constraint.cells) {
                    if (add_safe(known, result, board, constraint.source_index, cell, false)) {
                        newly_deduced.push_back(cell);
                    }
                }
                if (!newly_deduced.empty()) {
                    add_explanation(result, board, constraint.source_index, newly_deduced, false);
                }
            } else if (constraint.required_mines == static_cast<int>(constraint.cells.size())) {
                for (const int cell : constraint.cells) {
                    if (add_mine(known, result, board, constraint.source_index, cell, false)) {
                        newly_deduced.push_back(cell);
                    }
                }
                if (!newly_deduced.empty()) {
                    add_explanation(result, board, constraint.source_index, newly_deduced, true);
                }
            }
            changed = !newly_deduced.empty() || changed;
        }
        if (!changed) {
            return changed_any;
        }
        changed_any = true;
        ++result.stats.level1_steps;
    }
}

bool apply_subset(const Board& board, KnownCells& known, SolverResult& result) {
    bool changed_any = false;
    while (true) {
        const ConstraintSet constraint_set = build_constraints(board, known);
        result.stats.constraints = std::max(result.stats.constraints, constraint_set.constraints.size());
        if (!constraint_set.consistent) {
            return changed_any;
        }
        bool changed = false;
        for (std::size_t first = 0U; first < constraint_set.constraints.size(); ++first) {
            for (std::size_t second = 0U; second < constraint_set.constraints.size(); ++second) {
                if (first == second) {
                    continue;
                }
                const Constraint& subset = constraint_set.constraints[first];
                const Constraint& superset = constraint_set.constraints[second];
                if (!is_strict_subset(subset.cells, superset.cells)) {
                    continue;
                }
                std::vector<int> difference;
                std::set_difference(superset.cells.begin(), superset.cells.end(),
                                    subset.cells.begin(), subset.cells.end(),
                                    std::back_inserter(difference));
                const int required = superset.required_mines - subset.required_mines;
                if (required < 0 || required > static_cast<int>(difference.size())) {
                    continue;
                }
                std::vector<int> newly_deduced;
                if (required == 0) {
                    for (const int cell : difference) {
                        if (add_safe(known, result, board, superset.source_index, cell, false)) {
                            newly_deduced.push_back(cell);
                        }
                    }
                } else if (required == static_cast<int>(difference.size())) {
                    for (const int cell : difference) {
                        if (add_mine(known, result, board, superset.source_index, cell, false)) {
                            newly_deduced.push_back(cell);
                        }
                    }
                }
                if (!newly_deduced.empty()) {
                    std::ostringstream prefix;
                    prefix << "The hidden neighbours of " << coordinate_text(board, subset.source_index)
                           << " are a subset of those at " << coordinate_text(board, superset.source_index)
                           << "; the remaining " << newly_deduced.size() << " cells are all "
                           << (required == 0 ? "safe." : "mines.");
                    result.explanations.push_back(
                        SolverExplanation{prefix.str(), superset.source_index, newly_deduced});
                    changed = true;
                }
            }
        }
        if (!changed) {
            return changed_any;
        }
        changed_any = true;
        ++result.stats.level2_steps;
        (void)apply_counting(board, known, result);
    }
}

[[nodiscard]] std::vector<int> unique_frontier(const std::vector<Constraint>& constraints) {
    std::vector<int> cells;
    for (const Constraint& constraint : constraints) {
        cells.insert(cells.end(), constraint.cells.begin(), constraint.cells.end());
    }
    std::sort(cells.begin(), cells.end());
    cells.erase(std::unique(cells.begin(), cells.end()), cells.end());
    return cells;
}

[[nodiscard]] std::vector<std::vector<int>> find_components(
    const std::vector<int>& frontier,
    const std::vector<Constraint>& constraints) {
    std::map<int, int> positions;
    for (int position = 0; position < static_cast<int>(frontier.size()); ++position) {
        positions[frontier[static_cast<std::size_t>(position)]] = position;
    }
    std::vector<std::vector<int>> adjacency(frontier.size());
    for (const Constraint& constraint : constraints) {
        for (std::size_t first = 0U; first < constraint.cells.size(); ++first) {
            for (std::size_t second = first + 1U; second < constraint.cells.size(); ++second) {
                const int left = positions.at(constraint.cells[first]);
                const int right = positions.at(constraint.cells[second]);
                adjacency[static_cast<std::size_t>(left)].push_back(right);
                adjacency[static_cast<std::size_t>(right)].push_back(left);
            }
        }
    }
    for (auto& neighbours : adjacency) {
        std::sort(neighbours.begin(), neighbours.end());
        neighbours.erase(std::unique(neighbours.begin(), neighbours.end()), neighbours.end());
    }

    std::vector<bool> visited(frontier.size(), false);
    std::vector<std::vector<int>> components;
    for (int start = 0; start < static_cast<int>(frontier.size()); ++start) {
        if (visited[static_cast<std::size_t>(start)]) {
            continue;
        }
        ds::CircularQueue<int> work;
        std::vector<int> component;
        work.push(start);
        visited[static_cast<std::size_t>(start)] = true;
        while (!work.empty()) {
            const int current = work.front();
            work.pop();
            component.push_back(frontier[static_cast<std::size_t>(current)]);
            for (const int neighbour : adjacency[static_cast<std::size_t>(current)]) {
                if (!visited[static_cast<std::size_t>(neighbour)]) {
                    visited[static_cast<std::size_t>(neighbour)] = true;
                    work.push(neighbour);
                }
            }
        }
        std::sort(component.begin(), component.end());
        components.push_back(std::move(component));
    }
    return components;
}

class ComponentEnumerator {
public:
    ComponentEnumerator(std::vector<int> cells,
                         std::vector<Constraint> constraints,
                         std::size_t solution_cap)
        : cells_(std::move(cells)), constraints_(std::move(constraints)),
          solution_cap_(solution_cap), assignment_(cells_.size(), -1),
          mine_counts_(cells_.size(), 0U) {
        std::map<int, int> positions;
        for (int position = 0; position < static_cast<int>(cells_.size()); ++position) {
            positions[cells_[static_cast<std::size_t>(position)]] = position;
        }
        for (Constraint& constraint : constraints_) {
            for (int& cell : constraint.cells) {
                cell = positions.at(cell);
            }
        }
        ds::MinHeap<FrontierChoice, FrontierChoiceCompare> choices;
        std::vector<int> degree(cells_.size(), 0);
        for (const Constraint& constraint : constraints_) {
            for (const int cell : constraint.cells) {
                ++degree[static_cast<std::size_t>(cell)];
            }
        }
        for (int index = 0; index < static_cast<int>(cells_.size()); ++index) {
            choices.push(FrontierChoice{-degree[static_cast<std::size_t>(index)], index});
        }
        while (!choices.empty()) {
            order_.push_back(choices.top().index);
            choices.pop();
        }
    }

    [[nodiscard]] ComponentResult run() {
        recurse(0U);
        return ComponentResult{cells_, mine_counts_, solutions_, recursion_nodes_, capped_};
    }

private:
    std::vector<int> cells_;
    std::vector<Constraint> constraints_;
    std::size_t solution_cap_;
    std::vector<int> assignment_;
    std::vector<std::size_t> mine_counts_;
    std::vector<int> order_;
    ds::Stack<int> decisions_;
    std::size_t solutions_ = 0U;
    std::size_t recursion_nodes_ = 0U;
    bool capped_ = false;

    [[nodiscard]] bool partial_consistent() const {
        for (const Constraint& constraint : constraints_) {
            int assigned_mines = 0;
            int unknown = 0;
            for (const int cell : constraint.cells) {
                const int value = assignment_[static_cast<std::size_t>(cell)];
                if (value < 0) {
                    ++unknown;
                } else if (value == 1) {
                    ++assigned_mines;
                }
            }
            if (assigned_mines > constraint.required_mines ||
                assigned_mines + unknown < constraint.required_mines) {
                return false;
            }
        }
        return true;
    }

    void recurse(std::size_t position) {
        if (capped_) {
            return;
        }
        ++recursion_nodes_;
        if (!partial_consistent()) {
            return;
        }
        if (position == order_.size()) {
            ++solutions_;
            for (std::size_t index = 0U; index < assignment_.size(); ++index) {
                if (assignment_[index] == 1) {
                    ++mine_counts_[index];
                }
            }
            if (solutions_ >= solution_cap_) {
                capped_ = true;
            }
            return;
        }
        const int variable = order_[position];
        decisions_.push(variable);
        assignment_[static_cast<std::size_t>(variable)] = 0;
        recurse(position + 1U);
        assignment_[static_cast<std::size_t>(variable)] = 1;
        recurse(position + 1U);
        assignment_[static_cast<std::size_t>(variable)] = -1;
        decisions_.pop();
    }
};

void sort_and_unique(std::vector<int>& cells) {
    std::sort(cells.begin(), cells.end());
    cells.erase(std::unique(cells.begin(), cells.end()), cells.end());
}

}  // namespace

SolverResult Solver::analyse(const Board& board, SolverLevel level, std::size_t solution_cap) {
    SolverResult result;
    result.level = level;
    KnownCells known{std::vector<bool>(board.cell_count(), false),
                     std::vector<bool>(board.cell_count(), false)};
    (void)apply_counting(board, known, result);
    if (level >= SolverLevel::Subset) {
        (void)apply_subset(board, known, result);
    }

    if (level >= SolverLevel::Frontier) {
        const ConstraintSet constraint_set = build_constraints(board, known);
        result.stats.constraints = std::max(result.stats.constraints, constraint_set.constraints.size());
        if (constraint_set.consistent) {
            const std::vector<int> frontier = unique_frontier(constraint_set.constraints);
            const std::vector<std::vector<int>> components = find_components(frontier, constraint_set.constraints);
            result.stats.frontier_components = components.size();
            result.stats.frontier_cells = frontier.size();
            std::vector<int> level3_safe;
            std::vector<int> level3_mines;
            std::vector<CellProbability> level3_probabilities;
            bool capped = false;
            for (const std::vector<int>& component : components) {
                std::vector<Constraint> local_constraints;
                for (const Constraint& constraint : constraint_set.constraints) {
                    if (!constraint.cells.empty() && contains_sorted(component, constraint.cells.front())) {
                        local_constraints.push_back(constraint);
                    }
                }
                ComponentEnumerator enumerator(component, std::move(local_constraints), solution_cap);
                const ComponentResult component_result = enumerator.run();
                result.stats.solutions += component_result.solutions;
                result.stats.recursion_nodes += component_result.recursion_nodes;
                if (component_result.capped || component_result.solutions == 0U) {
                    capped = true;
                    continue;
                }
                for (std::size_t position = 0U; position < component_result.cells.size(); ++position) {
                    const int cell = component_result.cells[position];
                    const std::size_t mine_count = component_result.mine_counts[position];
                    level3_probabilities.push_back(
                        CellProbability{cell, mine_count, component_result.solutions,
                                        static_cast<double>(mine_count) /
                                            static_cast<double>(component_result.solutions)});
                    if (mine_count == 0U) {
                        level3_safe.push_back(cell);
                    } else if (mine_count == component_result.solutions) {
                        level3_mines.push_back(cell);
                    }
                }
            }
            if (capped) {
                result.stats.enumeration_capped = true;
            } else {
                for (const int cell : level3_safe) {
                    if (add_safe(known, result, board, cell, cell, false)) {
                        result.explanations.push_back(SolverExplanation{
                            "Frontier enumeration found " + coordinate_text(board, cell) +
                                " safe in every consistent assignment.",
                            cell, {cell}});
                    }
                }
                for (const int cell : level3_mines) {
                    if (add_mine(known, result, board, cell, cell, false)) {
                        result.explanations.push_back(SolverExplanation{
                            "Frontier enumeration found " + coordinate_text(board, cell) +
                                " a mine in every consistent assignment.",
                            cell, {cell}});
                    }
                }
                result.probabilities = std::move(level3_probabilities);
            }
        }
    }

    sort_and_unique(result.safe_cells);
    sort_and_unique(result.mine_cells);
    std::sort(result.probabilities.begin(), result.probabilities.end(),
              [](const CellProbability& first, const CellProbability& second) {
                  return first.index < second.index;
              });
    std::size_t unresolved = 0U;
    for (int index = 0; index < static_cast<int>(board.cell_count()); ++index) {
        const Cell& cell = board.cell(index);
        if (!cell.revealed && !cell.flagged &&
            !contains_sorted(result.safe_cells, index) &&
            !contains_sorted(result.mine_cells, index)) {
            ++unresolved;
        }
    }
    result.solved_by_logic = unresolved == 0U;
    return result;
}

std::optional<int> Solver::hint(const Board& board, SolverLevel level, std::size_t solution_cap) {
    const SolverResult result = analyse(board, level, solution_cap);
    if (result.safe_cells.empty()) {
        return std::nullopt;
    }
    return result.safe_cells.front();
}

}  // namespace engine
