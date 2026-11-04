#include "gui/animation.hpp"

#include <algorithm>
#include <cmath>

namespace gui {

namespace {

constexpr std::uint64_t kRippleDelayMs = 35U;
constexpr std::uint64_t kRippleDurationMs = 180U;
constexpr std::uint64_t kFlagDurationMs = 180U;
constexpr std::uint64_t kExplosionDurationMs = 360U;
constexpr std::uint64_t kThemeDurationMs = 280U;

}  // namespace

void AnimationTimeline::set_enabled(bool enabled) noexcept {
    enabled_ = enabled;
    if (!enabled_) {
        clear();
    }
}

void AnimationTimeline::clear() noexcept {
    pending_.clear();
    active_.clear();
}

void AnimationTimeline::enqueue_ripple(const std::vector<engine::RevealEvent>& events,
                                       std::uint64_t now_ms) {
    if (!enabled_) {
        return;
    }
    for (const engine::RevealEvent& event : events) {
        enqueue(Cue{AnimationType::Ripple, event.index,
                    now_ms + event.depth * kRippleDelayMs, kRippleDurationMs});
    }
}

void AnimationTimeline::enqueue_flag_pop(int index, std::uint64_t now_ms) {
    if (enabled_) {
        enqueue(Cue{AnimationType::FlagPop, index, now_ms, kFlagDurationMs});
    }
}

void AnimationTimeline::enqueue_explosion(const engine::Board& board,
                                          int index,
                                          std::uint64_t now_ms) {
    if (!enabled_) {
        return;
    }
    const std::vector<int> order = detonation_order(board, index);
    for (std::size_t position = 0U; position < order.size(); ++position) {
        enqueue(Cue{AnimationType::Explosion, order[position],
                    now_ms + position * 20U, kExplosionDurationMs});
    }
}

void AnimationTimeline::enqueue_win_wave(const engine::Board& board, std::uint64_t now_ms) {
    if (!enabled_) {
        return;
    }
    std::vector<int> cells(board.cell_count());
    for (int index = 0; index < static_cast<int>(board.cell_count()); ++index) {
        cells[static_cast<std::size_t>(index)] = index;
    }
    std::sort(cells.begin(), cells.end(), [&board](int first, int second) {
        const auto first_coordinates = board.coordinates(first);
        const auto second_coordinates = board.coordinates(second);
        const int first_distance = first_coordinates.first + first_coordinates.second;
        const int second_distance = second_coordinates.first + second_coordinates.second;
        return first_distance == second_distance ? first < second : first_distance < second_distance;
    });
    int max_diagonal = 1;
    for (int cell = 0; cell < static_cast<int>(board.cell_count()); ++cell) {
        const auto [row, column] = board.coordinates(cell);
        max_diagonal = std::max(max_diagonal, row + column);
    }
    for (std::size_t order = 0U; order < cells.size(); ++order) {
        const auto [row, column] = board.coordinates(cells[order]);
        const std::uint64_t delay = static_cast<std::uint64_t>(row + column) * 36U /
                                    static_cast<std::uint64_t>(max_diagonal);
        enqueue(Cue{AnimationType::WinWave, cells[order],
                    now_ms + delay * 45U, 4000U});
    }
}

std::vector<int> AnimationTimeline::detonation_order(const engine::Board& board, int origin) {
    std::vector<int> order;
    if (origin < 0 || origin >= static_cast<int>(board.cell_count())) return order;
    std::vector<int> distance(board.cell_count(), -1);
    std::queue<int> pending;
    distance[static_cast<std::size_t>(origin)] = 0;
    pending.push(origin);
    while (!pending.empty()) {
        const int current = pending.front();
        pending.pop();
        if (board.cell(current).mine) order.push_back(current);
        for (const int neighbour : board.neighbours(current)) {
            int& next_distance = distance[static_cast<std::size_t>(neighbour)];
            if (next_distance < 0) {
                next_distance = distance[static_cast<std::size_t>(current)] + 1;
                pending.push(neighbour);
            }
        }
    }
    return order;
}

void AnimationTimeline::enqueue_theme_crossfade(std::uint64_t now_ms) {
    if (enabled_) {
        enqueue(Cue{AnimationType::ThemeCrossFade, -1, now_ms, kThemeDurationMs});
    }
}

std::vector<AnimationFrame> AnimationTimeline::update(std::uint64_t now_ms) {
    std::vector<AnimationFrame> frames;
    if (!enabled_) {
        return frames;
    }
    while (!pending_.empty() && pending_.front().start_ms <= now_ms) {
        active_.push_back(pending_.front());
        pending_.pop();
    }
    std::vector<Cue> remaining;
    remaining.reserve(active_.size());
    for (const Cue& cue : active_) {
        const std::uint64_t elapsed = now_ms >= cue.start_ms ? now_ms - cue.start_ms : 0U;
        if (elapsed <= cue.duration_ms) {
            frames.push_back(AnimationFrame{cue.type, cue.index,
                                            std::clamp(static_cast<float>(elapsed) /
                                                           static_cast<float>(cue.duration_ms),
                                                       0.0F, 1.0F)});
            remaining.push_back(cue);
        }
    }
    active_ = std::move(remaining);
    return frames;
}

void AnimationTimeline::enqueue(Cue cue) {
    pending_.push(std::move(cue));
}

}  // namespace gui
