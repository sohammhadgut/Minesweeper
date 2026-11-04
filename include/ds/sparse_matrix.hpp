#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace ds {

/**
 * Purpose: store sparse matrix values as sorted (row, column, value) triplets;
 * the board uses it for sparse mine storage.
 * Invariants: dimensions are fixed, triplets are strictly sorted by row then
 * column, and zero/default values are omitted.
 * Public complexity: get/contains are O(log t), set is O(t) because insertion
 * may shift triplets, clear is O(1), and entries is O(t); storage is O(t),
 * where t is the number of stored non-default values.
 * Syllabus unit: Unit 2.
 */
template <typename T>
class SparseMatrix {
public:
    struct Triplet {
        int row = 0;
        int column = 0;
        T value{};
    };

    SparseMatrix() = default;
    SparseMatrix(int rows, int columns) : rows_(rows), columns_(columns) {}

    [[nodiscard]] int rows() const noexcept { return rows_; }
    [[nodiscard]] int columns() const noexcept { return columns_; }
    [[nodiscard]] std::size_t stored_count() const noexcept { return values_.size(); }

    void resize(int rows, int columns) {
        rows_ = rows;
        columns_ = columns;
        values_.clear();
    }

    [[nodiscard]] bool contains(int row, int column) const {
        return locate(row, column).first;
    }

    [[nodiscard]] T get(int row, int column) const {
        const auto location = locate(row, column);
        return location.first ? values_[location.second].value : T{};
    }

    void set(int row, int column, const T& value) {
        const auto location = locate(row, column);
        if (location.first) {
            if (value == T{}) {
                values_.erase(values_.begin() + static_cast<std::ptrdiff_t>(location.second));
            } else {
                values_[location.second].value = value;
            }
            return;
        }
        if (value != T{}) {
            values_.insert(values_.begin() + static_cast<std::ptrdiff_t>(location.second),
                           Triplet{row, column, value});
        }
    }

    void clear() noexcept { values_.clear(); }

    [[nodiscard]] const std::vector<Triplet>& entries() const noexcept { return values_; }

private:
    int rows_ = 0;
    int columns_ = 0;
    std::vector<Triplet> values_;

    [[nodiscard]] std::pair<bool, std::size_t> locate(int row, int column) const {
        const auto less = [](const Triplet& entry, const std::pair<int, int>& coordinate) {
            return entry.row < coordinate.first ||
                   (entry.row == coordinate.first && entry.column < coordinate.second);
        };
        const std::pair<int, int> coordinate{row, column};
        const auto iterator = std::lower_bound(values_.begin(), values_.end(), coordinate, less);
        const std::size_t position = static_cast<std::size_t>(iterator - values_.begin());
        const bool found = iterator != values_.end() && iterator->row == row && iterator->column == column;
        return {found, position};
    }
};

}  // namespace ds
