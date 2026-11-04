#pragma once

#include "ds/sparse_matrix.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace engine {

enum class MineStorageKind { Dense, Sparse };

struct Difficulty {
    std::string name;
    int columns = 0;
    int rows = 0;
    int mines = 0;
};

[[nodiscard]] const std::vector<Difficulty>& difficulty_presets();
[[nodiscard]] const Difficulty& difficulty_by_name(const std::string& name);

struct Cell {
    bool mine = false;
    bool revealed = false;
    bool flagged = false;
    std::uint8_t adjacent_mines = 0U;
};

/**
 * Purpose: represent the playable rectangular Minesweeper board using a flat
 * row-major array and a selectable dense or sparse mine store.
 * Invariants: cells_.size() == rows * columns; neighbours_ has exactly one
 * list per cell; mine_count_ equals the number of mines in the selected store;
 * mine storage and each Cell::mine agree after generation/reset.
 * Public complexity: construction/reset/first_click_safe are O(rows*columns),
 * cell/index/coordinates/adjacent_mines are O(1), and neighbours returns a
 * precomputed list in O(1); mine lookup is O(1) dense or O(log m) sparse.
 * Space is O(rows*columns + m), where m is the mine count.
 * Syllabus units: Units 2 and 6 (flat 2D array, sparse matrix, grid graph).
 */
class Board {
public:
    Board(Difficulty difficulty, MineStorageKind storage_kind = MineStorageKind::Dense);

    void reset(std::uint64_t seed);
    void first_click_safe(int clicked_row, int clicked_column);

    [[nodiscard]] int rows() const noexcept { return difficulty_.rows; }
    [[nodiscard]] int columns() const noexcept { return difficulty_.columns; }
    [[nodiscard]] int mine_count() const noexcept { return difficulty_.mines; }
    [[nodiscard]] std::uint64_t seed() const noexcept { return seed_; }
    [[nodiscard]] MineStorageKind storage_kind() const noexcept { return storage_kind_; }
    [[nodiscard]] std::size_t cell_count() const noexcept { return cells_.size(); }
    [[nodiscard]] std::size_t stored_mine_count() const noexcept { return stored_mines_; }

    [[nodiscard]] int index(int row, int column) const noexcept;
    [[nodiscard]] std::pair<int, int> coordinates(int index) const noexcept;
    [[nodiscard]] bool in_bounds(int row, int column) const noexcept;
    [[nodiscard]] const std::vector<int>& neighbours(int index) const noexcept { return neighbours_[index]; }
    [[nodiscard]] const Cell& cell(int index) const noexcept { return cells_[static_cast<std::size_t>(index)]; }
    [[nodiscard]] Cell& cell(int index) noexcept { return cells_[static_cast<std::size_t>(index)]; }
    [[nodiscard]] bool has_mine(int index) const noexcept;
    [[nodiscard]] std::uint8_t adjacent_mines(int index) const noexcept {
        return cells_[static_cast<std::size_t>(index)].adjacent_mines;
    }

    [[nodiscard]] const Difficulty& difficulty() const noexcept { return difficulty_; }

private:
    Difficulty difficulty_;
    MineStorageKind storage_kind_;
    std::uint64_t seed_ = 0U;
    std::vector<Cell> cells_;
    std::vector<std::vector<int>> neighbours_;
    std::vector<std::uint8_t> dense_mines_;
    ds::SparseMatrix<std::uint8_t> sparse_mines_;
    std::size_t stored_mines_ = 0U;

    void build_neighbours();
    void clear_state();
    void place_mines_excluding(int clicked_row, int clicked_column);
    void recompute_adjacent_counts();
    [[nodiscard]] bool excluded_by_first_click(int index, int clicked_index) const noexcept;
};

}  // namespace engine
