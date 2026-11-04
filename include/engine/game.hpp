#pragma once

#include "ds/linked_list.hpp"
#include "engine/board.hpp"
#include "engine/flood.hpp"
#include "engine/history.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace engine {

enum class GameStatus { Ready, Playing, Won, Lost };
enum class MoveKind { Reveal, Flag, Chord };

struct Move {
    MoveKind kind = MoveKind::Reveal;
    int index = -1;
};

struct ActionResult {
    bool changed = false;
    bool won = false;
    bool lost = false;
    int mistake_index = -1;
    std::vector<RevealEvent> revealed;
};

struct GameSnapshot {
    GameSnapshot(const Board& board_value,
                 GameStatus status_value,
                 bool first_click_value,
                 const ds::LinkedList<Move>& move_log_value)
        : board(board_value),
          status(status_value),
          first_click_done(first_click_value),
          move_log(move_log_value) {}

    Board board;
    GameStatus status;
    bool first_click_done;
    ds::LinkedList<Move> move_log;
};

/**
 * Purpose: apply Phase 2 Minesweeper rules to a board without depending on a
 * GUI: first-click setup, reveal, flag, chording, win/loss, and history.
 * Invariants: a Playing game has generated mines; revealed cells are never
 * flagged; terminal games reject new moves; every changed move has one
 * snapshot in history and one entry in the linked move log.
 * Public complexity: first reveal is O(V + E), ordinary reveal/flood is
 * O(V + E), flag is O(1), chord is O(V + E) in the worst case, win checking
 * is O(V), and undo/redo cost O(S) for a snapshot of S cells. Storage is O(V)
 * for the board plus O(kV) for k retained history snapshots.
 * Syllabus units: Units 3, 4, and 6.
 */
class Game {
public:
    Game(Difficulty difficulty,
         std::uint64_t seed,
         MineStorageKind storage_kind = MineStorageKind::Dense);

    [[nodiscard]] ActionResult reveal(int index);
    [[nodiscard]] ActionResult toggle_flag(int index);
    [[nodiscard]] ActionResult chord(int index);

    [[nodiscard]] bool undo();
    [[nodiscard]] bool redo();
    [[nodiscard]] bool can_undo() const noexcept { return history_.can_undo(); }
    [[nodiscard]] bool can_redo() const noexcept { return history_.can_redo(); }

    [[nodiscard]] const Board& board() const noexcept { return board_; }
    [[nodiscard]] Board& board() noexcept { return board_; }
    [[nodiscard]] GameStatus status() const noexcept { return status_; }
    [[nodiscard]] std::uint64_t seed() const noexcept { return seed_; }
    [[nodiscard]] bool first_click_done() const noexcept { return first_click_done_; }
    [[nodiscard]] int flag_count() const noexcept;
    [[nodiscard]] int remaining_mines() const noexcept { return board_.mine_count() - flag_count(); }
    [[nodiscard]] const ds::LinkedList<Move>& move_log() const noexcept { return move_log_; }

private:
    Board board_;
    std::uint64_t seed_;
    GameStatus status_ = GameStatus::Ready;
    bool first_click_done_ = false;
    ds::LinkedList<Move> move_log_;
    History<GameSnapshot> history_;

    [[nodiscard]] GameSnapshot snapshot() const;
    void restore(GameSnapshot snapshot);
    void record_move(const GameSnapshot& before, MoveKind kind, int index);
    [[nodiscard]] bool valid_index(int index) const noexcept;
    [[nodiscard]] bool has_won() const;
    void finish_if_won(ActionResult& result);
};

}  // namespace engine
