#include "services/scoreboard.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace services {

void Scoreboard::record(const std::string& difficulty, ScoreEntry entry) {
    if (difficulty == "Custom" || difficulty == "Extreme") return;
    auto* tree = trees_.find(difficulty);
    if (tree == nullptr) {
        trees_.insert_or_assign(difficulty, ds::BinarySearchTree<ScoreKey>{});
        tree = trees_.find(difficulty);
    }
    tree->insert(ScoreKey{entry, next_order_++});
}

std::vector<ScoreEntry> Scoreboard::top_times(const std::string& difficulty, std::size_t limit) const {
    const auto* tree = trees_.find(difficulty);
    if (tree == nullptr || limit == 0U) {
        return {};
    }
    const std::vector<ScoreKey> ordered = tree->in_order();
    std::vector<ScoreEntry> result;
    const std::size_t count = std::min(limit, ordered.size());
    result.reserve(count);
    for (std::size_t index = 0U; index < count; ++index) {
        result.push_back(ordered[index].entry);
    }
    return result;
}

std::size_t Scoreboard::rank(const std::string& difficulty, ScoreEntry entry) const {
    const auto* tree = trees_.find(difficulty);
    if (tree == nullptr) {
        return 0U;
    }
    const std::vector<ScoreKey> ordered = tree->in_order();
    for (std::size_t index = 0U; index < ordered.size(); ++index) {
        if (ordered[index].entry == entry) {
            return index + 1U;
        }
    }
    return 0U;
}

bool Scoreboard::save(const std::string& path) const {
    std::ofstream output(path, std::ios::trunc);
    if (!output) {
        return false;
    }
    output << "DS2003_SCORES_V2\n";
    bool good = true;
    trees_.for_each([&output, &good](const std::string& difficulty,
                                     const ds::BinarySearchTree<ScoreKey>& tree) {
        for (const ScoreKey& key : tree.in_order()) {
            output << difficulty << '\t' << key.entry.time_ms << '\t'
                   << key.entry.seed << '\t' << key.entry.epoch_seconds << '\t'
                   << key.order << '\n';
        }
        good = good && static_cast<bool>(output);
    });
    return good;
}

bool Scoreboard::load(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    clear();
    std::string line;
    if (!std::getline(input, line)) return true;
    const bool version_two = line == "DS2003_SCORES_V2";
    bool have_line = !version_two;
    if (version_two) have_line = static_cast<bool>(std::getline(input, line));
    while (have_line) {
        std::istringstream fields(line);
        std::string difficulty;
        ScoreKey key;
        if (!std::getline(fields, difficulty, '\t') ||
            !(fields >> key.entry.time_ms) || fields.get() != '\t' ||
            !(fields >> key.entry.seed)) {
            clear();
            return false;
        }
        if (version_two && (fields.get() != '\t' || !(fields >> key.entry.epoch_seconds))) {
            clear();
            return false;
        }
        if (fields.get() != '\t' || !(fields >> key.order)) {
            clear();
            return false;
        }
        if (difficulty == "Extreme" || difficulty == "Custom") {
            have_line = static_cast<bool>(std::getline(input, line));
            continue;
        }
        auto* tree = trees_.find(difficulty);
        if (tree == nullptr) {
            trees_.insert_or_assign(difficulty, ds::BinarySearchTree<ScoreKey>{});
            tree = trees_.find(difficulty);
        }
        tree->insert(key);
        next_order_ = std::max(next_order_, key.order + 1U);
        have_line = static_cast<bool>(std::getline(input, line));
    }
    return !input.bad();
}

void Scoreboard::clear() noexcept {
    trees_.clear();
    next_order_ = 0U;
}

}  // namespace services
