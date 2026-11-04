#include "ds/bst.hpp"
#include "ds/hash_map.hpp"
#include "ds/linked_list.hpp"
#include "ds/min_heap.hpp"
#include "ds/queue.hpp"
#include "ds/sparse_matrix.hpp"
#include "ds/stack.hpp"
#include "engine/board.hpp"
#include "engine/generator.hpp"
#include "engine/custom_difficulty.hpp"
#include "engine/rng.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void test_stack() {
    ds::Stack<int> actual;
    std::vector<int> expected;
    for (int value = 0; value < 1000; ++value) {
        actual.push(value);
        expected.push_back(value);
    }
    while (!expected.empty()) {
        assert(actual.top() == expected.back());
        actual.pop();
        expected.pop_back();
    }
    assert(actual.empty());
}

void test_queue() {
    ds::CircularQueue<int> actual;
    std::queue<int> expected;
    for (int value = 0; value < 1000; ++value) {
        actual.push(value);
        expected.push(value);
        if (value % 3 == 0) {
            assert(actual.front() == expected.front());
            actual.pop();
            expected.pop();
        }
    }
    while (!expected.empty()) {
        assert(actual.front() == expected.front());
        actual.pop();
        expected.pop();
    }
    assert(actual.empty());
}

void test_heap() {
    ds::MinHeap<int> actual;
    std::priority_queue<int, std::vector<int>, std::greater<int>> expected;
    const std::vector<int> values{9, 1, 8, 2, 7, 3, 6, 4, 5, 0, 3, 1};
    for (const int value : values) {
        actual.push(value);
        expected.push(value);
    }
    while (!expected.empty()) {
        assert(actual.top() == expected.top());
        actual.pop();
        expected.pop();
    }
}

void test_bst() {
    ds::BinarySearchTree<int> actual;
    std::set<int> expected;
    for (const int value : {5, 2, 8, 2, 1, 9, 4, 7, 5}) {
        actual.insert(value);
        expected.insert(value);
    }
    assert(actual.in_order() == std::vector<int>(expected.begin(), expected.end()));
    for (int value = 0; value < 11; ++value) {
        assert(actual.contains(value) == (expected.count(value) != 0U));
    }
}

void test_sparse_matrix() {
    ds::SparseMatrix<int> actual(4, 4);
    std::map<std::pair<int, int>, int> expected;
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            if ((row + column) % 3 == 0) {
                actual.set(row, column, row * 10 + column + 1);
                expected[{row, column}] = row * 10 + column + 1;
            }
        }
    }
    actual.set(1, 1, 0);
    expected.erase({1, 1});
    assert(actual.stored_count() == expected.size());
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            const auto iterator = expected.find({row, column});
            assert(actual.get(row, column) == (iterator == expected.end() ? 0 : iterator->second));
        }
    }
}

void test_linked_list() {
    ds::LinkedList<int> actual;
    std::vector<int> expected;
    for (int value = 0; value < 10; ++value) {
        actual.push_back(value);
        expected.push_back(value);
    }
    actual.push_front(-1);
    expected.insert(expected.begin(), -1);
    std::vector<int> observed;
    actual.for_each([&observed](int value) { observed.push_back(value); });
    assert(observed == expected);
    assert(actual.front() == expected.front());
    assert(actual.back() == expected.back());
}

void test_hash_map() {
    ds::HashMap<std::string, int> actual;
    std::map<std::string, int> expected;
    for (int value = 0; value < 200; ++value) {
        const std::string key = "key-" + std::to_string(value);
        actual.insert_or_assign(key, value);
        expected[key] = value;
    }
    actual.insert_or_assign("key-20", 999);
    expected["key-20"] = 999;
    for (const auto& [key, value] : expected) {
        assert(actual.find(key) != nullptr);
        assert(*actual.find(key) == value);
    }
    assert(actual.erase("key-20"));
    expected.erase("key-20");
    assert(!actual.contains("key-20"));
    assert(actual.size() == expected.size());
}

void test_rng() {
    engine::Random first(123456U);
    engine::Random second(123456U);
    for (int i = 0; i < 100; ++i) {
        assert(first.next_u32() == second.next_u32());
    }
}

int brute_force_adjacent(const engine::Board& board, int cell_index) {
    int count = 0;
    for (const int neighbour : board.neighbours(cell_index)) {
        if (board.has_mine(neighbour)) {
            ++count;
        }
    }
    return count;
}

void check_board_pair(const engine::Difficulty& difficulty, std::uint64_t seed, int row, int column) {
    const engine::Board dense = engine::Generator::generate(
        difficulty, seed, row, column, engine::MineStorageKind::Dense);
    const engine::Board sparse = engine::Generator::generate(
        difficulty, seed, row, column, engine::MineStorageKind::Sparse);
    assert(dense.stored_mine_count() == static_cast<std::size_t>(difficulty.mines));
    assert(sparse.stored_mine_count() == static_cast<std::size_t>(difficulty.mines));
    assert(dense.stored_mine_count() == sparse.stored_mine_count());
    for (int index = 0; index < static_cast<int>(dense.cell_count()); ++index) {
        assert(!dense.has_mine(dense.index(row, column)));
        assert(!sparse.has_mine(sparse.index(row, column)));
        for (const int neighbour : dense.neighbours(dense.index(row, column))) {
            assert(!dense.has_mine(neighbour));
            assert(!sparse.has_mine(neighbour));
        }
        assert(dense.has_mine(index) == sparse.has_mine(index));
        assert(dense.adjacent_mines(index) == sparse.adjacent_mines(index));
        assert(static_cast<int>(dense.adjacent_mines(index)) == brute_force_adjacent(dense, index));
        assert(static_cast<int>(sparse.adjacent_mines(index)) == brute_force_adjacent(sparse, index));
    }
}

void test_board_and_generator() {
    const auto& easy = engine::difficulty_by_name("Easy");
    for (std::uint64_t seed = 0U; seed < 10000U; ++seed) {
        const int row = static_cast<int>(seed % static_cast<std::uint64_t>(easy.rows));
        const int column = static_cast<int>((seed * 7U) % static_cast<std::uint64_t>(easy.columns));
        const engine::Board board = engine::Generator::generate(
            easy, seed, row, column, engine::MineStorageKind::Dense);
        const int clicked = board.index(row, column);
        assert(!board.has_mine(clicked));
        for (const int neighbour : board.neighbours(clicked)) {
            assert(!board.has_mine(neighbour));
        }
        assert(board.adjacent_mines(clicked) == 0U);
    }
    for (const auto& difficulty : engine::difficulty_presets()) {
        check_board_pair(difficulty, 987654321U, difficulty.rows / 2, difficulty.columns / 2);
    }
}

void test_invalid_inputs() {
    bool thrown = false;
    try {
        (void)engine::difficulty_by_name("missing");
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
    assert(engine::valid_custom_difficulty(5, 5, 1));
    assert(engine::custom_mine_limit(30, 15) == 112);
    assert(!engine::valid_custom_difficulty(4, 10, 1));
    assert(!engine::valid_custom_difficulty(30, 15, 113));
    thrown = false;
    try {
        (void)engine::Board(engine::Difficulty{"Custom", 5, 5, 7});
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
    thrown = false;
    try {
        (void)engine::Generator::generate(engine::Difficulty{"Tiny", 3, 3, 6}, 1U, 0, 0);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
}

}  // namespace

int main() {
    test_stack();
    test_queue();
    test_heap();
    test_bst();
    test_sparse_matrix();
    test_linked_list();
    test_hash_map();
    test_rng();
    test_board_and_generator();
    test_invalid_inputs();
    std::cout << "Phase 1 tests passed\n";
    return 0;
}
