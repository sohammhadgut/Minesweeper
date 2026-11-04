#pragma once

#include "ds/bst.hpp"
#include "ds/hash_map.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace services {

struct ScoreEntry {
    std::uint64_t time_ms = 0U;
    std::uint64_t seed = 0U;
    std::uint64_t epoch_seconds = 0U;

    [[nodiscard]] bool operator==(const ScoreEntry& other) const noexcept {
        return time_ms == other.time_ms && seed == other.seed && epoch_seconds == other.epoch_seconds;
    }
};

struct ScoreKey {
    ScoreEntry entry;
    std::uint64_t order = 0U;

    [[nodiscard]] bool operator<(const ScoreKey& other) const noexcept {
        if (entry.time_ms != other.entry.time_ms) {
            return entry.time_ms < other.entry.time_ms;
        }
        return order < other.order;
    }
};

/**
 * Purpose: maintain a separate ordered top-time tree for each difficulty.
 * Invariants: each stored key has a unique insertion order, and in-order
 * traversal is ascending by time then insertion order.
 * Public complexity: record is O(h) expected tree height, top_times is
 * O(n + k) for n records and requested k, clear is O(n), and persistence is
 * O(n) time and space; storage is O(n) across all difficulties.
 * Syllabus unit: Unit 5, with Unit 6 hash-table indexing.
 */
class Scoreboard {
public:
    void record(const std::string& difficulty, ScoreEntry entry);
    [[nodiscard]] std::vector<ScoreEntry> top_times(const std::string& difficulty,
                                                     std::size_t limit = 10U) const;
    [[nodiscard]] std::size_t rank(const std::string& difficulty, ScoreEntry entry) const;
    [[nodiscard]] bool save(const std::string& path) const;
    [[nodiscard]] bool load(const std::string& path);
    void clear() noexcept;

private:
    ds::HashMap<std::string, ds::BinarySearchTree<ScoreKey>> trees_;
    std::uint64_t next_order_ = 0U;
};

}  // namespace services
