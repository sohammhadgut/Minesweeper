#include "services/storage.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>

namespace services {

namespace {

char move_code(engine::MoveKind kind) {
    switch (kind) {
    case engine::MoveKind::Reveal:
        return 'R';
    case engine::MoveKind::Flag:
        return 'F';
    case engine::MoveKind::Chord:
        return 'C';
    }
    return '?';
}

std::optional<engine::MoveKind> parse_move_code(char code) {
    if (code == 'R') {
        return engine::MoveKind::Reveal;
    }
    if (code == 'F') {
        return engine::MoveKind::Flag;
    }
    if (code == 'C') {
        return engine::MoveKind::Chord;
    }
    return std::nullopt;
}

const char* status_code(engine::GameStatus status) {
    switch (status) {
    case engine::GameStatus::Ready: return "READY";
    case engine::GameStatus::Playing: return "PLAYING";
    case engine::GameStatus::Won: return "WON";
    case engine::GameStatus::Lost: return "LOST";
    }
    return "PLAYING";
}

bool parse_status(const std::string& value, engine::GameStatus& status) {
    if (value == "READY") status = engine::GameStatus::Ready;
    else if (value == "PLAYING") status = engine::GameStatus::Playing;
    else if (value == "WON") status = engine::GameStatus::Won;
    else if (value == "LOST") status = engine::GameStatus::Lost;
    else return false;
    return true;
}

bool parse_integer(const std::string& text, std::int64_t& value) {
    try {
        std::size_t consumed = 0U;
        value = std::stoll(text, &consumed);
        return consumed == text.size();
    } catch (...) {
        return false;
    }
}

bool parse_unsigned(const std::string& text, std::uint64_t& value, int base = 10) {
    try {
        std::size_t consumed = 0U;
        value = std::stoull(text, &consumed, base);
        return consumed == text.size();
    } catch (...) {
        return false;
    }
}

std::string payload_for(const SaveData& data) {
    std::ostringstream output;
    output << "DS2003_SAVE_V2\n"
           << "difficulty=" << data.difficulty << '\n'
           << "seed=" << data.seed << '\n'
           << "elapsed_ms=" << data.elapsed_ms << '\n'
           << "status=" << status_code(data.status) << '\n'
           << "first_row=" << data.first_click_row << '\n'
           << "first_column=" << data.first_click_column << '\n'
           << "move_count=" << data.moves.size() << '\n';
    for (const engine::Move& move : data.moves) {
        output << "move=" << move_code(move.kind) << ',' << move.index << '\n';
    }
    return output.str();
}

}  // namespace

std::optional<SaveData> Storage::from_game(const engine::Game& game) {
    SaveData data;
    data.difficulty = game.board().difficulty().name;
    data.seed = game.seed();
    data.status = game.status();
    data.status_present = true;
    game.move_log().for_each([&data](const engine::Move& move) { data.moves.push_back(move); });
    if (data.moves.empty()) {
        return std::nullopt;
    }
    if (!data.moves.empty()) {
        const engine::Move& first = data.moves.front();
        if (first.kind != engine::MoveKind::Reveal || first.index < 0) {
            return std::nullopt;
        }
        const auto [row, column] = game.board().coordinates(first.index);
        data.first_click_row = row;
        data.first_click_column = column;
    }
    data.checksum = checksum(payload_for(data));
    return data;
}

std::string Storage::serialize(const SaveData& data) {
    SaveData copy = data;
    copy.checksum = checksum(payload_for(copy));
    std::ostringstream output;
    output << payload_for(copy) << "checksum=" << std::hex << std::setfill('0')
           << std::setw(16) << copy.checksum << '\n';
    return output.str();
}

std::optional<SaveData> Storage::deserialize(const std::string& text) {
    const std::string marker = "\nchecksum=";
    const std::size_t marker_position = text.rfind(marker);
    if (marker_position == std::string::npos || text.back() != '\n') {
        return std::nullopt;
    }
    const std::size_t checksum_start = marker_position + marker.size();
    const std::size_t checksum_end = text.size() - 1U;
    if (checksum_start >= checksum_end) {
        return std::nullopt;
    }
    const std::string payload = text.substr(0U, marker_position + 1U);
    std::uint64_t expected_checksum = 0U;
    if (!parse_unsigned(text.substr(checksum_start, checksum_end - checksum_start),
                        expected_checksum, 16) ||
        checksum(payload) != expected_checksum) {
        return std::nullopt;
    }

    SaveData data;
    std::istringstream input(payload);
    std::string line;
    std::size_t expected_moves = 0U;
    bool header = false;
    bool version_two = false;
    bool difficulty = false;
    bool seed = false;
    bool elapsed = false;
    bool first_row = false;
    bool first_column = false;
    bool move_count = false;
    while (std::getline(input, line)) {
        if (line == "DS2003_SAVE_V1" || line == "DS2003_SAVE_V2") {
            if (header) {
                return std::nullopt;
            }
            header = true;
            version_two = line == "DS2003_SAVE_V2";
        } else if (line.rfind("difficulty=", 0U) == 0U && !difficulty) {
            data.difficulty = line.substr(11U);
            difficulty = !data.difficulty.empty();
        } else if (line.rfind("seed=", 0U) == 0U && !seed) {
            seed = parse_unsigned(line.substr(5U), data.seed);
        } else if (line.rfind("elapsed_ms=", 0U) == 0U && !elapsed) {
            elapsed = parse_unsigned(line.substr(11U), data.elapsed_ms);
        } else if (line.rfind("status=", 0U) == 0U && !data.status_present) {
            data.status_present = parse_status(line.substr(7U), data.status);
            if (!data.status_present) return std::nullopt;
        } else if (line.rfind("first_row=", 0U) == 0U && !first_row) {
            std::int64_t value = 0;
            first_row = parse_integer(line.substr(10U), value) && value >= 0 && value <= 100000;
            data.first_click_row = static_cast<int>(value);
        } else if (line.rfind("first_column=", 0U) == 0U && !first_column) {
            std::int64_t value = 0;
            first_column = parse_integer(line.substr(13U), value) && value >= 0 && value <= 100000;
            data.first_click_column = static_cast<int>(value);
        } else if (line.rfind("move_count=", 0U) == 0U && !move_count) {
            std::uint64_t value = 0U;
            move_count = parse_unsigned(line.substr(11U), value) && value <= 1000000U;
            expected_moves = static_cast<std::size_t>(value);
        } else if (line.rfind("move=", 0U) == 0U) {
            const std::string move_text = line.substr(5U);
            if (move_text.size() < 3U || move_text[1] != ',') {
                return std::nullopt;
            }
            const auto kind = parse_move_code(move_text[0]);
            std::int64_t index = 0;
            if (!kind.has_value() || !parse_integer(move_text.substr(2U), index) ||
                index < 0 || index > 100000000) {
                return std::nullopt;
            }
            data.moves.push_back(engine::Move{*kind, static_cast<int>(index)});
        } else {
            return std::nullopt;
        }
    }
    if (!header || !difficulty || !seed || !elapsed || !first_row || !first_column || !move_count ||
        (version_two && !data.status_present) ||
        data.moves.size() != expected_moves || data.moves.empty()) {
        return std::nullopt;
    }
    if (data.moves.front().kind != engine::MoveKind::Reveal) {
        return std::nullopt;
    }
    data.checksum = expected_checksum;
    return data;
}

bool Storage::save(const std::string& path, const SaveData& data) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        return false;
    }
    output << serialize(data);
    return static_cast<bool>(output);
}

std::optional<SaveData> Storage::load(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return std::nullopt;
    }
    std::ostringstream text;
    text << input.rdbuf();
    return deserialize(text.str());
}

std::optional<engine::Game> Storage::replay(const SaveData& data, engine::MineStorageKind storage_kind) {
    try {
        const engine::Difficulty& difficulty = engine::difficulty_by_name(data.difficulty);
        if (data.moves.empty() || data.first_click_row < 0 || data.first_click_column < 0 ||
            !engine::Board(difficulty, storage_kind).in_bounds(data.first_click_row, data.first_click_column)) {
            return std::nullopt;
        }
        engine::Game game(difficulty, data.seed, storage_kind);
        const int expected_first = game.board().index(data.first_click_row, data.first_click_column);
        if (data.moves.front().kind != engine::MoveKind::Reveal ||
            data.moves.front().index != expected_first) {
            return std::nullopt;
        }
        for (const engine::Move& move : data.moves) {
            engine::ActionResult result;
            switch (move.kind) {
            case engine::MoveKind::Reveal:
                result = game.reveal(move.index);
                break;
            case engine::MoveKind::Flag:
                result = game.toggle_flag(move.index);
                break;
            case engine::MoveKind::Chord:
                result = game.chord(move.index);
                break;
            }
            if (!result.changed) {
                return std::nullopt;
            }
        }
        if (data.status_present && game.status() != data.status) {
            return std::nullopt;
        }
        return game;
    } catch (...) {
        return std::nullopt;
    }
}

std::uint64_t Storage::checksum(const std::string& payload) noexcept {
    std::uint64_t hash = 1469598103934665603ULL;
    for (const unsigned char character : payload) {
        hash ^= character;
        hash *= 1099511628211ULL;
    }
    return hash;
}

}  // namespace services
