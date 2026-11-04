#pragma once

#include <cstdint>

namespace gui {

enum class MouseButton { Left, Right, Middle };
enum class Key {
    Unknown,
    Plus,
    Minus,
    Fit,
    ToggleClickMode,
    ToggleDropdown,
    Escape,
    Space,
    Hint,
    ThemeNext,
    ToggleAnimations,
    HoldIncrease,
    HoldDecrease,
    DefaultZoomIncrease,
    DefaultZoomDecrease,
    ResetStats,
    NewGame,
    Up,
    Down,
    Left,
    Right,
    Enter,
    Backspace,
    Tab
};
enum class InputEventType { MousePressed, MouseReleased, MouseMoved, MouseWheel, KeyPressed, KeyReleased, TextEntered };

struct InputEvent {
    InputEventType type = InputEventType::MouseMoved;
    MouseButton button = MouseButton::Left;
    Key key = Key::Unknown;
    float x = 0.0F;
    float y = 0.0F;
    float wheel_delta = 0.0F;
    std::uint64_t timestamp_ms = 0U;
    char32_t character = U'\0';
    bool repeated = false;
};

enum class InputCommandType {
    None,
    Reveal,
    Flag,
    Chord,
    Pan,
    Zoom,
    Fit,
    ToggleClickMode,
    ToggleDropdown,
    Hint,
    ThemeNext,
    ToggleAnimations,
    HoldIncrease,
    HoldDecrease,
    DefaultZoomIncrease,
    DefaultZoomDecrease,
    ResetStats,
    NewGame,
    Up,
    Down,
    Left,
    Right,
    Enter,
    Back,
    Tab
};

struct InputCommand {
    InputCommandType type = InputCommandType::None;
    float x = 0.0F;
    float y = 0.0F;
    float delta_x = 0.0F;
    float delta_y = 0.0F;
    float zoom_factor = 1.0F;
    bool secondary_action = false;
};

/**
 * Purpose: translate desktop mouse/key events into touch-like game commands,
 * including right-click flags, adjustable long-press flags, flag mode, and
 * pan/zoom gestures.
 * Invariants: a held left pointer is either a click candidate or a pan; a
 * moved pointer cannot also produce a click; press timestamps are monotonic.
 * Public complexity: handle is O(1) and uses O(1) state; hold duration is
 * clamped to 150..800 ms by set_hold_duration_ms.
 * Syllabus units: Units 2 and 4 (event state machine and timing).
 */
class InputTracker {
public:
    void set_hold_duration_ms(int milliseconds) noexcept;
    [[nodiscard]] int hold_duration_ms() const noexcept { return hold_duration_ms_; }
    [[nodiscard]] InputCommand handle(const InputEvent& event) noexcept;

private:
    int hold_duration_ms_ = 400;
    bool left_down_ = false;
    bool middle_down_ = false;
    bool space_down_ = false;
    bool dropdown_key_down_ = false;
    bool dragging_ = false;
    float last_x_ = 0.0F;
    float last_y_ = 0.0F;
    float press_x_ = 0.0F;
    float press_y_ = 0.0F;
    std::uint64_t press_time_ms_ = 0U;
};

}  // namespace gui
