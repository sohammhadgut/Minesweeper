#include "engine/board.hpp"
#include "engine/rng.hpp"
#include "engine/custom_difficulty.hpp"

#include <algorithm>
#include <stdexcept>

namespace engine {

namespace {

[[nodiscard]] std::size_t cell_count_for(const Difficulty& difficulty) {
    if (difficulty.rows <= 0 || difficulty.columns <= 0) {
        return 0U;
    }
    return static_cast<std::size_t>(difficulty.rows) * static_cast<std::size_t>(difficulty.columns);
}

}  // namespace

const std::vector<Difficulty>& difficulty_presets() {
    static const std::vector<Difficulty> presets{
        {"Easy", 9, 9, 10},
        {"Medium", 16, 16, 40},
        {"Hard", 30, 16, 99},
        {"Expert", 30, 20, 120},
        {"Custom", 10, 10, 15},
    };
    return presets;
}

const Difficulty& difficulty_by_name(const std::string& name) {
    const auto& presets = difficulty_presets();
    const auto iterator = std::find_if(presets.begin(), presets.end(),
                                       [&name](const Difficulty& difficulty) {
                                           return difficulty.name == name;
                                       });
    if (iterator == presets.end()) {
        throw std::invalid_argument("unknown difficulty: " + name);
    }
    return *iterator;
}

Board::Board(Difficulty difficulty, MineStorageKind storage_kind)
    : difficulty_(std::move(difficulty)),
      storage_kind_(storage_kind),
      cells_(cell_count_for(difficulty_)),
      neighbours_(cells_.size()),
      dense_mines_(storage_kind == MineStorageKind::Dense ? cells_.size() : 0U),
      sparse_mines_(difficulty_.rows, difficulty_.columns) {
    if (difficulty_.rows <= 0 || difficulty_.columns <= 0 || difficulty_.mines < 0) {
        throw std::invalid_argument("board dimensions and mine count must be positive");
    }
    if (difficulty_.mines >= difficulty_.rows * difficulty_.columns) {
        throw std::invalid_argument("board must have at least one non-mine cell");
    }
    if (difficulty_.name == "Custom" &&
        !valid_custom_difficulty(difficulty_.columns, difficulty_.rows, difficulty_.mines)) {
        throw std::invalid_argument("custom board dimensions or mine count are outside their limits");
    }
    build_neighbours();
}

void Board::reset(std::uint64_t seed) {
    seed_ = seed;
    clear_state();
}

void Board::first_click_safe(int clicked_row, int clicked_column) {
    if (!in_bounds(clicked_row, clicked_column)) {
        throw std::out_of_range("first click is outside the board");
    }
    clear_state();
    place_mines_excluding(clicked_row, clicked_column);
    recompute_adjacent_counts();
}

int Board::index(int row, int column) const noexcept {
    return row * difficulty_.columns + column;
}

std::pair<int, int> Board::coordinates(int cell_index) const noexcept {
    return {cell_index / difficulty_.columns, cell_index % difficulty_.columns};
}

bool Board::in_bounds(int row, int column) const noexcept {
    return row >= 0 && row < difficulty_.rows && column >= 0 && column < difficulty_.columns;
}

bool Board::has_mine(int cell_index) const noexcept {
    if (storage_kind_ == MineStorageKind::Dense) {
        return dense_mines_[static_cast<std::size_t>(cell_index)] != 0U;
    }
    return sparse_mines_.contains(cell_index / columns(), cell_index % columns());
}

void Board::build_neighbours() {
    for (int row = 0; row < rows(); ++row) {
        for (int column = 0; column < columns(); ++column) {
            const int current = index(row, column);
            auto& list = neighbours_[static_cast<std::size_t>(current)];
            list.reserve(8U);
            for (int row_delta = -1; row_delta <= 1; ++row_delta) {
                for (int column_delta = -1; column_delta <= 1; ++column_delta) {
                    if (row_delta == 0 && column_delta == 0) {
                        continue;
                    }
                    const int neighbour_row = row + row_delta;
                    const int neighbour_column = column + column_delta;
                    if (in_bounds(neighbour_row, neighbour_column)) {
                        list.push_back(index(neighbour_row, neighbour_column));
                    }
                }
            }
        }
    }
}

void Board::clear_state() {
    for (Cell& cell_value : cells_) {
        cell_value = Cell{};
    }
    std::fill(dense_mines_.begin(), dense_mines_.end(), 0U);
    sparse_mines_.clear();
    stored_mines_ = 0U;
}

void Board::place_mines_excluding(int clicked_row, int clicked_column) {
    const int clicked_index = index(clicked_row, clicked_column);
    std::vector<int> candidates;
    candidates.reserve(cells_.size());
    for (int cell_index = 0; cell_index < static_cast<int>(cells_.size()); ++cell_index) {
        if (!excluded_by_first_click(cell_index, clicked_index)) {
            candidates.push_back(cell_index);
        }
    }
    if (difficulty_.mines > static_cast<int>(candidates.size())) {
        throw std::invalid_argument("too many mines for a safe first-click neighbourhood");
    }

    Random random(seed_);
    for (std::size_t i = candidates.size(); i > 1U; --i) {
        const int swap_index = random.uniform_int(0, static_cast<int>(i - 1U));
        std::swap(candidates[i - 1U], candidates[static_cast<std::size_t>(swap_index)]);
    }
    for (int mine_number = 0; mine_number < difficulty_.mines; ++mine_number) {
        const int mine_index = candidates[static_cast<std::size_t>(mine_number)];
        cells_[static_cast<std::size_t>(mine_index)].mine = true;
        if (storage_kind_ == MineStorageKind::Dense) {
            dense_mines_[static_cast<std::size_t>(mine_index)] = 1U;
        } else {
            const auto [row, column] = coordinates(mine_index);
            sparse_mines_.set(row, column, 1U);
        }
        ++stored_mines_;
    }
}

void Board::recompute_adjacent_counts() {
    for (int cell_index = 0; cell_index < static_cast<int>(cells_.size()); ++cell_index) {
        std::uint8_t count = 0U;
        for (const int neighbour : neighbours_[static_cast<std::size_t>(cell_index)]) {
            if (has_mine(neighbour)) {
                ++count;
            }
        }
        cells_[static_cast<std::size_t>(cell_index)].adjacent_mines = count;
    }
}

bool Board::excluded_by_first_click(int cell_index, int clicked_index) const noexcept {
    if (cell_index == clicked_index) {
        return true;
    }
    const auto& clicked_neighbours = neighbours_[static_cast<std::size_t>(clicked_index)];
    return std::find(clicked_neighbours.begin(), clicked_neighbours.end(), cell_index) != clicked_neighbours.end();
}

}  // namespace engine
