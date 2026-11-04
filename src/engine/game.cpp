#include "engine/game.hpp"

#include <utility>

namespace engine {

Game::Game(Difficulty difficulty, std::uint64_t seed, MineStorageKind storage_kind)
    : board_(std::move(difficulty), storage_kind), seed_(seed) {
    board_.reset(seed_);
}

ActionResult Game::reveal(int index) {
    ActionResult result;
    if (!valid_index(index) || status_ == GameStatus::Won || status_ == GameStatus::Lost) {
        return result;
    }
    if (board_.cell(index).flagged || board_.cell(index).revealed) {
        return result;
    }

    const GameSnapshot before = snapshot();
    if (!first_click_done_) {
        const auto [row, column] = board_.coordinates(index);
        board_.reset(seed_);
        board_.first_click_safe(row, column);
        first_click_done_ = true;
        status_ = GameStatus::Playing;
    }

    if (board_.has_mine(index)) {
        board_.cell(index).revealed = true;
        status_ = GameStatus::Lost;
        result.mistake_index = index;
        result.lost = true;
    } else {
        result.revealed = FloodFill::reveal(board_, index);
        finish_if_won(result);
    }
    result.changed = true;
    record_move(before, MoveKind::Reveal, index);
    return result;
}

ActionResult Game::toggle_flag(int index) {
    ActionResult result;
    if (!valid_index(index) || status_ == GameStatus::Ready ||
        status_ == GameStatus::Won || status_ == GameStatus::Lost || board_.cell(index).revealed) {
        return result;
    }
    if (!board_.cell(index).flagged && flag_count() >= board_.mine_count()) {
        return result;
    }
    const GameSnapshot before = snapshot();
    board_.cell(index).flagged = !board_.cell(index).flagged;
    result.changed = true;
    record_move(before, MoveKind::Flag, index);
    return result;
}

ActionResult Game::chord(int index) {
    ActionResult result;
    if (!valid_index(index) || status_ != GameStatus::Playing || !board_.cell(index).revealed) {
        return result;
    }

    const auto& neighbours = board_.neighbours(index);
    int flags = 0;
    for (const int neighbour : neighbours) {
        if (board_.cell(neighbour).flagged) {
            ++flags;
        }
    }
    if (flags != static_cast<int>(board_.adjacent_mines(index))) {
        return result;
    }

    const GameSnapshot before = snapshot();
    for (const int neighbour : neighbours) {
        const Cell& neighbour_cell = board_.cell(neighbour);
        if (neighbour_cell.flagged && !neighbour_cell.mine) {
            result.mistake_index = neighbour;
        }
        if (!neighbour_cell.flagged && neighbour_cell.mine && result.mistake_index < 0) {
            result.mistake_index = neighbour;
        }
    }
    if (result.mistake_index >= 0) {
        for (const int neighbour : neighbours) {
            if (board_.cell(neighbour).mine) {
                board_.cell(neighbour).revealed = true;
            }
        }
        status_ = GameStatus::Lost;
        result.changed = true;
        result.lost = true;
        record_move(before, MoveKind::Chord, index);
        return result;
    }

    for (const int neighbour : neighbours) {
        if (!board_.cell(neighbour).flagged && !board_.cell(neighbour).revealed) {
            const std::vector<RevealEvent> events = FloodFill::reveal(board_, neighbour);
            result.revealed.insert(result.revealed.end(), events.begin(), events.end());
        }
    }
    finish_if_won(result);
    if (result.revealed.empty() && !result.won) {
        return result;
    }
    result.changed = true;
    record_move(before, MoveKind::Chord, index);
    return result;
}

bool Game::undo() {
    const auto previous = history_.undo(snapshot());
    if (!previous.has_value()) {
        return false;
    }
    restore(std::move(*previous));
    return true;
}

bool Game::redo() {
    const auto next = history_.redo(snapshot());
    if (!next.has_value()) {
        return false;
    }
    restore(std::move(*next));
    return true;
}

int Game::flag_count() const noexcept {
    int count = 0;
    for (int index = 0; index < static_cast<int>(board_.cell_count()); ++index) {
        if (board_.cell(index).flagged) {
            ++count;
        }
    }
    return count;
}

GameSnapshot Game::snapshot() const {
    return GameSnapshot(board_, status_, first_click_done_, move_log_);
}

void Game::restore(GameSnapshot snapshot_value) {
    board_ = std::move(snapshot_value.board);
    status_ = snapshot_value.status;
    first_click_done_ = snapshot_value.first_click_done;
    move_log_ = std::move(snapshot_value.move_log);
}

void Game::record_move(const GameSnapshot& before, MoveKind kind, int index) {
    history_.record(before);
    move_log_.push_back(Move{kind, index});
}

bool Game::valid_index(int index) const noexcept {
    return index >= 0 && index < static_cast<int>(board_.cell_count());
}

bool Game::has_won() const {
    for (int index = 0; index < static_cast<int>(board_.cell_count()); ++index) {
        const Cell& cell = board_.cell(index);
        if (!cell.mine && !cell.revealed) {
            return false;
        }
    }
    return true;
}

void Game::finish_if_won(ActionResult& result) {
    if (has_won()) {
        status_ = GameStatus::Won;
        result.won = true;
    }
}

}  // namespace engine
