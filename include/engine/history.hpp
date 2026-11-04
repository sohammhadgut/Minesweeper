#pragma once

#include "ds/stack.hpp"

#include <cstddef>
#include <optional>
#include <utility>

namespace engine {

/**
 * Purpose: provide two-stack undo/redo history for complete game snapshots.
 * Invariants: undo_ contains older states newest-first, redo_ contains states
 * undone most recently first, and recording a new state clears redo_.
 * Public complexity: record, undo, and redo are amortized O(1) stack work plus
 * the cost of copying or moving a State; can_undo/can_redo/size are O(1), and
 * clear is O(n). Storage is O(n) snapshots.
 * Syllabus unit: Unit 3.
 */
template <typename State>
class History {
public:
    void record(const State& state) {
        undo_.push(state);
        redo_.clear();
    }

    void record(State&& state) {
        undo_.push(std::move(state));
        redo_.clear();
    }

    [[nodiscard]] std::optional<State> undo(State current) {
        if (undo_.empty()) {
            return std::nullopt;
        }
        redo_.push(std::move(current));
        State previous = std::move(undo_.top());
        undo_.pop();
        return previous;
    }

    [[nodiscard]] std::optional<State> redo(State current) {
        if (redo_.empty()) {
            return std::nullopt;
        }
        undo_.push(std::move(current));
        State next = std::move(redo_.top());
        redo_.pop();
        return next;
    }

    [[nodiscard]] bool can_undo() const noexcept { return !undo_.empty(); }
    [[nodiscard]] bool can_redo() const noexcept { return !redo_.empty(); }
    [[nodiscard]] std::size_t undo_size() const noexcept { return undo_.size(); }
    [[nodiscard]] std::size_t redo_size() const noexcept { return redo_.size(); }

    void clear() noexcept {
        undo_.clear();
        redo_.clear();
    }

private:
    ds::Stack<State> undo_;
    ds::Stack<State> redo_;
};

}  // namespace engine
