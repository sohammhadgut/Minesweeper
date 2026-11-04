#include "services/statistics.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace services {

void StatisticsStore::record(const std::string& difficulty,
                             bool won,
                             std::uint64_t time_ms,
                             std::uint64_t epoch_seconds) {
    Statistics* statistics = values_.find(difficulty);
    if (statistics == nullptr) {
        values_.insert_or_assign(difficulty, Statistics{});
        statistics = values_.find(difficulty);
    }
    ++statistics->games_played;
    statistics->total_time_played_ms += time_ms;
    statistics->last_played_epoch_s = epoch_seconds;
    if (won) {
        ++statistics->wins;
        statistics->total_win_time_ms += time_ms;
        ++statistics->current_streak;
        statistics->best_streak = std::max(statistics->best_streak, statistics->current_streak);
        if (difficulty != "Custom" &&
            (statistics->best_time_ms == 0U || time_ms < statistics->best_time_ms)) {
            statistics->best_time_ms = time_ms;
        }
    } else {
        ++statistics->losses;
        statistics->current_streak = 0U;
    }
}

Statistics StatisticsStore::get(const std::string& difficulty) const {
    const Statistics* statistics = values_.find(difficulty);
    return statistics == nullptr ? Statistics{} : *statistics;
}

void StatisticsStore::reset() noexcept {
    values_.clear();
}

bool StatisticsStore::save(const std::string& path) const {
    std::ofstream output(path, std::ios::trunc);
    if (!output) {
        return false;
    }
    output << "DS2003_STATS_V2\n";
    values_.for_each([&output](const std::string& difficulty, const Statistics& statistics) {
        output << difficulty << '\t' << statistics.games_played << '\t' << statistics.wins << '\t'
               << statistics.losses << '\t' << statistics.best_time_ms << '\t'
               << statistics.total_win_time_ms << '\t' << statistics.total_time_played_ms << '\t'
               << statistics.current_streak << '\t' << statistics.best_streak << '\t'
               << statistics.last_played_epoch_s << '\n';
    });
    return static_cast<bool>(output);
}

bool StatisticsStore::load(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    reset();
    std::string line;
    if (!std::getline(input, line)) return true;
    const bool version_two = line == "DS2003_STATS_V2";
    if (version_two && !std::getline(input, line)) return true;
    bool have_line = true;
    while (have_line) {
        std::istringstream fields(line);
        std::string difficulty;
        Statistics statistics;
        bool valid = std::getline(fields, difficulty, '\t') &&
                     static_cast<bool>(fields >> statistics.games_played) && fields.get() == '\t' &&
                     static_cast<bool>(fields >> statistics.wins) && fields.get() == '\t';
        if (valid && version_two) {
            valid = static_cast<bool>(fields >> statistics.losses) && fields.get() == '\t' &&
                    static_cast<bool>(fields >> statistics.best_time_ms) && fields.get() == '\t' &&
                    static_cast<bool>(fields >> statistics.total_win_time_ms) && fields.get() == '\t' &&
                    static_cast<bool>(fields >> statistics.total_time_played_ms) && fields.get() == '\t' &&
                    static_cast<bool>(fields >> statistics.current_streak) && fields.get() == '\t' &&
                    static_cast<bool>(fields >> statistics.best_streak) && fields.get() == '\t' &&
                    static_cast<bool>(fields >> statistics.last_played_epoch_s);
        } else if (valid) {
            valid = static_cast<bool>(fields >> statistics.best_time_ms) && fields.get() == '\t' &&
                    static_cast<bool>(fields >> statistics.current_streak) && fields.get() == '\t' &&
                    static_cast<bool>(fields >> statistics.best_streak);
        }
        if (!valid || statistics.wins > statistics.games_played ||
            (version_two && statistics.losses > statistics.games_played)) {
            reset();
            return false;
        }
        if (!version_two) statistics.losses = statistics.games_played - statistics.wins;
        if (difficulty != "Extreme") {
            if (difficulty == "Custom") statistics.best_time_ms = 0U;
            values_.insert_or_assign(difficulty, statistics);
        }
        have_line = static_cast<bool>(std::getline(input, line));
    }
    return !input.bad();
}

}  // namespace services
