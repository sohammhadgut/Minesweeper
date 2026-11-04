#include "engine/flood.hpp"
#include "engine/game.hpp"
#include "engine/generator.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <map>
#include <queue>
#include <string>
#include <vector>

namespace {

void recursive_reference(engine::Board& board, int index, std::vector<int>& revealed) {
    if (index < 0 || index >= static_cast<int>(board.cell_count())) {
        return;
    }
    const engine::Cell& current = board.cell(index);
    if (current.mine || current.flagged || current.revealed) {
        return;
    }
    board.cell(index).revealed = true;
    revealed.push_back(index);
    if (current.adjacent_mines != 0U) {
        return;
    }
    for (const int neighbour : board.neighbours(index)) {
        recursive_reference(board, neighbour, revealed);
    }
}

std::vector<int> event_indices(const std::vector<engine::RevealEvent>& events) {
    std::vector<int> indices;
    indices.reserve(events.size());
    for (const engine::RevealEvent event : events) {
        indices.push_back(event.index);
    }
    std::sort(indices.begin(), indices.end());
    return indices;
}

void test_flood_fill_against_recursive_reference() {
    const engine::Difficulty& difficulty = engine::difficulty_by_name("Easy");
    for (std::uint64_t seed = 0U; seed < 1000U; ++seed) {
        const int row = static_cast<int>(seed % static_cast<std::uint64_t>(difficulty.rows));
        const int column = static_cast<int>((seed * 5U) % static_cast<std::uint64_t>(difficulty.columns));
        engine::Board breadth_first = engine::Generator::generate(
            difficulty, seed, row, column, engine::MineStorageKind::Dense);
        engine::Board recursive = breadth_first;
        const int start = breadth_first.index(row, column);

        const std::vector<engine::RevealEvent> events = engine::FloodFill::reveal(breadth_first, start);
        std::vector<int> reference;
        recursive_reference(recursive, start, reference);
        std::sort(reference.begin(), reference.end());
        assert(event_indices(events) == reference);

        std::map<int, std::size_t> expected_depth;
        std::queue<std::pair<int, std::size_t>> work;
        work.push({start, 0U});
        expected_depth[start] = 0U;
        while (!work.empty()) {
            const auto [index, depth] = work.front();
            work.pop();
            if (breadth_first.adjacent_mines(index) != 0U) {
                continue;
            }
            for (const int neighbour : breadth_first.neighbours(index)) {
                if (breadth_first.cell(neighbour).revealed && expected_depth.count(neighbour) == 0U) {
                    expected_depth[neighbour] = depth + 1U;
                    work.push({neighbour, depth + 1U});
                }
            }
        }
        for (const engine::RevealEvent event : events) {
            assert(expected_depth.at(event.index) == event.depth);
        }
    }
}

std::vector<int> fingerprint(const engine::Game& game) {
    std::vector<int> state;
    state.push_back(static_cast<int>(game.status()));
    state.push_back(game.first_click_done() ? 1 : 0);
    state.push_back(game.flag_count());
    for (int index = 0; index < static_cast<int>(game.board().cell_count()); ++index) {
        const engine::Cell& cell = game.board().cell(index);
        state.push_back(cell.mine ? 1 : 0);
        state.push_back(cell.revealed ? 1 : 0);
        state.push_back(cell.flagged ? 1 : 0);
        state.push_back(static_cast<int>(cell.adjacent_mines));
    }
    return state;
}

void test_undo_all_then_redo_all() {
    engine::Game game(engine::difficulty_by_name("Easy"), 77U);
    std::vector<std::vector<int>> states{fingerprint(game)};
    assert(!game.toggle_flag(0).changed);
    assert(game.reveal(game.board().index(4, 4)).changed);
    states.push_back(fingerprint(game));

    int mine = -1;
    int safe_hidden = -1;
    int second_mine = -1;
    for (int index = 0; index < static_cast<int>(game.board().cell_count()); ++index) {
        const engine::Cell& cell = game.board().cell(index);
        if (cell.mine && mine < 0) {
            mine = index;
        } else if (cell.mine && second_mine < 0) {
            second_mine = index;
        } else if (!cell.mine && !cell.revealed && safe_hidden < 0) {
            safe_hidden = index;
        }
    }
    assert(mine >= 0 && second_mine >= 0 && safe_hidden >= 0);
    assert(game.toggle_flag(mine).changed);
    states.push_back(fingerprint(game));
    assert(game.reveal(safe_hidden).changed);
    states.push_back(fingerprint(game));
    assert(game.toggle_flag(mine).changed);
    states.push_back(fingerprint(game));
    assert(game.toggle_flag(second_mine).changed);
    states.push_back(fingerprint(game));

    for (std::size_t i = states.size() - 1U; i > 0U; --i) {
        assert(game.undo());
        assert(fingerprint(game) == states[i - 1U]);
    }
    assert(!game.undo());
    for (std::size_t i = 1U; i < states.size(); ++i) {
        assert(game.redo());
        assert(fingerprint(game) == states[i]);
    }
    assert(!game.redo());
}

void test_loss_and_win_detection() {
    engine::Game losing_game(engine::difficulty_by_name("Easy"), 1001U);
    assert(losing_game.reveal(losing_game.board().index(0, 0)).changed);
    int mine = -1;
    for (int index = 0; index < static_cast<int>(losing_game.board().cell_count()); ++index) {
        if (losing_game.board().cell(index).mine) {
            mine = index;
            break;
        }
    }
    assert(mine >= 0);
    const engine::ActionResult loss = losing_game.reveal(mine);
    assert(loss.lost);
    assert(loss.mistake_index == mine);
    assert(losing_game.status() == engine::GameStatus::Lost);

    engine::Game winning_game(engine::difficulty_by_name("Easy"), 1002U);
    assert(winning_game.reveal(winning_game.board().index(0, 0)).changed);
    for (int index = 0; index < static_cast<int>(winning_game.board().cell_count()); ++index) {
        if (!winning_game.board().cell(index).mine && !winning_game.board().cell(index).revealed) {
            (void)winning_game.reveal(index);
        }
    }
    assert(winning_game.status() == engine::GameStatus::Won);
}

bool find_and_test_correct_chord() {
    const engine::Difficulty& difficulty = engine::difficulty_by_name("Easy");
    for (std::uint64_t seed = 0U; seed < 500U; ++seed) {
        engine::Game game(difficulty, seed);
        (void)game.reveal(game.board().index(0, 0));
        for (int index = 0; index < static_cast<int>(game.board().cell_count()); ++index) {
            const engine::Cell& cell = game.board().cell(index);
            if (!cell.revealed || cell.adjacent_mines == 0U) {
                continue;
            }
            std::vector<int> hidden_mines;
            for (const int neighbour : game.board().neighbours(index)) {
                if (game.board().cell(neighbour).mine && !game.board().cell(neighbour).flagged) {
                    hidden_mines.push_back(neighbour);
                }
            }
            if (hidden_mines.size() != cell.adjacent_mines) {
                continue;
            }
            for (const int mine : hidden_mines) {
                (void)game.toggle_flag(mine);
            }
            const engine::ActionResult result = game.chord(index);
            if (result.changed && !result.lost) {
                return true;
            }
        }
    }
    return false;
}

bool find_and_test_wrong_chord() {
    const engine::Difficulty& difficulty = engine::difficulty_by_name("Easy");
    for (std::uint64_t seed = 0U; seed < 500U; ++seed) {
        engine::Game game(difficulty, seed);
        (void)game.reveal(game.board().index(0, 0));
        for (int index = 0; index < static_cast<int>(game.board().cell_count()); ++index) {
            const engine::Cell& cell = game.board().cell(index);
            if (!cell.revealed || cell.adjacent_mines == 0U) {
                continue;
            }
            std::vector<int> safe_hidden;
            for (const int neighbour : game.board().neighbours(index)) {
                if (!game.board().cell(neighbour).mine && !game.board().cell(neighbour).revealed) {
                    safe_hidden.push_back(neighbour);
                }
            }
            if (safe_hidden.size() < cell.adjacent_mines) {
                continue;
            }
            for (std::size_t flag = 0U; flag < cell.adjacent_mines; ++flag) {
                (void)game.toggle_flag(safe_hidden[flag]);
            }
            const engine::ActionResult result = game.chord(index);
            if (result.lost && result.mistake_index >= 0) {
                return true;
            }
        }
    }
    return false;
}

void test_chording() {
    assert(find_and_test_correct_chord());
    assert(find_and_test_wrong_chord());
}

void test_flag_limit_all_difficulties() {
    std::uint64_t seed = 81000U;
    for (const engine::Difficulty& difficulty : engine::difficulty_presets()) {
        engine::Game game(difficulty, seed++);
        assert(game.reveal(game.board().index(difficulty.rows / 2,
                                              difficulty.columns / 2)).changed);
        int extra_safe = -1;
        std::vector<int> flagged;
        for (int index = 0; index < static_cast<int>(game.board().cell_count()); ++index) {
            const engine::Cell& cell = game.board().cell(index);
            if (!cell.revealed && !cell.mine && extra_safe < 0) {
                extra_safe = index;
            }
            if (!cell.revealed && cell.mine) {
                assert(game.toggle_flag(index).changed);
                flagged.push_back(index);
            }
        }
        assert(game.flag_count() == difficulty.mines);
        assert(game.remaining_mines() == 0);
        assert(extra_safe >= 0);
        assert(!game.toggle_flag(extra_safe).changed);
        assert(game.remaining_mines() >= 0);
        assert(game.toggle_flag(flagged.front()).changed);
        assert(game.remaining_mines() == 1);
        assert(game.toggle_flag(extra_safe).changed);
        assert(game.remaining_mines() == 0);
    }
}

}  // namespace

int main() {
    test_flood_fill_against_recursive_reference();
    test_undo_all_then_redo_all();
    test_loss_and_win_detection();
    test_chording();
    test_flag_limit_all_difficulties();
    std::cout << "Phase 2 tests passed\n";
    return 0;
}
