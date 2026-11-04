#pragma once

#include "engine/board.hpp"
#include "engine/flood.hpp"
#include "ds/queue.hpp"

#include <cstddef>
#include <cstdint>
#include <queue>
#include <vector>

namespace gui {

enum class AnimationType { Ripple, FlagPop, Explosion, WinWave, ThemeCrossFade };

struct AnimationFrame {
    AnimationType type = AnimationType::Ripple;
    int index = -1;
    float progress = 0.0F;
};

/**
 * Purpose: schedule smooth, optional visual events without depending on SFML:
 * BFS ripple, flag pop, loss explosion, win wave, and theme cross-fade.
 * Invariants: pending cues are ordered by start time, active cues are within
 * their duration, and disabled timelines contain no cues.
 * Public complexity: enqueue_ripple is O(R), board waves are O(V log V),
 * update is O(P + A), where P/A are pending/active cues, and clear is O(A).
 * Storage is O(P + A). The circular queue is the animation event queue.
 * Syllabus units: Units 3, 4, and 6.
 */
class AnimationTimeline {
public:
    [[nodiscard]] static std::vector<int> detonation_order(const engine::Board& board, int origin);
    void set_enabled(bool enabled) noexcept;
    [[nodiscard]] bool enabled() const noexcept { return enabled_; }
    void clear() noexcept;
    void enqueue_ripple(const std::vector<engine::RevealEvent>& events, std::uint64_t now_ms);
    void enqueue_flag_pop(int index, std::uint64_t now_ms);
    void enqueue_explosion(const engine::Board& board, int index, std::uint64_t now_ms);
    void enqueue_win_wave(const engine::Board& board, std::uint64_t now_ms);
    void enqueue_theme_crossfade(std::uint64_t now_ms);
    [[nodiscard]] std::vector<AnimationFrame> update(std::uint64_t now_ms);

private:
    struct Cue {
        AnimationType type = AnimationType::Ripple;
        int index = -1;
        std::uint64_t start_ms = 0U;
        std::uint64_t duration_ms = 1U;
    };

    bool enabled_ = true;
    ds::CircularQueue<Cue> pending_;
    std::vector<Cue> active_;

    void enqueue(Cue cue);
};

}  // namespace gui
