#pragma once

#include "engine/game.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace services {

struct SaveData {
    std::string difficulty;
    std::uint64_t seed = 0U;
    std::uint64_t elapsed_ms = 0U;
    engine::GameStatus status = engine::GameStatus::Playing;
    bool status_present = false;
    int first_click_row = -1;
    int first_click_column = -1;
    std::vector<engine::Move> moves;
    std::uint64_t checksum = 0U;
};

/**
 * Purpose: save and restore a game using a readable offline format containing
 * difficulty, seed, first click, ordered move log, and an FNV-1a checksum.
 * Invariants: serialized data has one version header and checksum; loaded
 * data is returned only after syntax, checksum, and replay inputs are valid.
 * Public complexity: serialization/deserialization are O(M) time and space,
 * file save/load are O(M + file_size), and replay is O(M * V) in the worst
 * case because each move may flood a V-cell board; M is move count.
 * Syllabus units: Units 1, 4, and 6.
 */
class Storage {
public:
    [[nodiscard]] static std::optional<SaveData> from_game(const engine::Game& game);
    [[nodiscard]] static std::string serialize(const SaveData& data);
    [[nodiscard]] static std::optional<SaveData> deserialize(const std::string& text);
    [[nodiscard]] static bool save(const std::string& path, const SaveData& data);
    [[nodiscard]] static std::optional<SaveData> load(const std::string& path);
    [[nodiscard]] static std::optional<engine::Game> replay(const SaveData& data,
                                                             engine::MineStorageKind storage_kind =
                                                                 engine::MineStorageKind::Dense);

private:
    [[nodiscard]] static std::uint64_t checksum(const std::string& payload) noexcept;
};

}  // namespace services
