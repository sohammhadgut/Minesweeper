#include "gui/input.hpp"

#include <algorithm>
#include <cmath>

namespace gui {

void InputTracker::set_hold_duration_ms(int milliseconds) noexcept {
    hold_duration_ms_ = std::clamp(milliseconds, 150, 800);
}

InputCommand InputTracker::handle(const InputEvent& event) noexcept {
    InputCommand command;
    command.x = event.x;
    command.y = event.y;
    switch (event.type) {
    case InputEventType::MousePressed:
        if (event.button == MouseButton::Left) {
            left_down_ = true;
            dragging_ = false;
            press_x_ = event.x;
            press_y_ = event.y;
            last_x_ = event.x;
            last_y_ = event.y;
            press_time_ms_ = event.timestamp_ms;
        } else if (event.button == MouseButton::Middle) {
            middle_down_ = true;
            last_x_ = event.x;
            last_y_ = event.y;
        } else if (event.button == MouseButton::Right) {
            command.type = InputCommandType::Flag;
            command.secondary_action = true;
        }
        break;
    case InputEventType::MouseReleased:
        if (event.button == MouseButton::Left) {
            const std::uint64_t duration = event.timestamp_ms >= press_time_ms_
                                               ? event.timestamp_ms - press_time_ms_
                                               : 0U;
            left_down_ = false;
            if (!dragging_) {
                command.type = duration >= static_cast<std::uint64_t>(hold_duration_ms_)
                                   ? InputCommandType::Flag
                                   : InputCommandType::Reveal;
                command.secondary_action = duration >= static_cast<std::uint64_t>(hold_duration_ms_);
            }
        } else if (event.button == MouseButton::Middle) {
            middle_down_ = false;
        }
        break;
    case InputEventType::MouseMoved:
        if (left_down_ || middle_down_) {
            const float delta_x = event.x - last_x_;
            const float delta_y = event.y - last_y_;
            if (std::fabs(event.x - press_x_) > 4.0F || std::fabs(event.y - press_y_) > 4.0F) {
                dragging_ = true;
            }
            if (middle_down_ || (left_down_ && space_down_)) {
                command.type = InputCommandType::Pan;
                command.delta_x = delta_x;
                command.delta_y = delta_y;
            }
            last_x_ = event.x;
            last_y_ = event.y;
        }
        break;
    case InputEventType::MouseWheel:
        // Scroll and trackpad gestures intentionally do not affect board zoom.
        break;
    case InputEventType::TextEntered:
        break;
    case InputEventType::KeyPressed:
        if (event.key == Key::Plus) {
            command.type = InputCommandType::Zoom;
            command.zoom_factor = 1.1F;
        } else if (event.key == Key::Minus) {
            command.type = InputCommandType::Zoom;
            command.zoom_factor = 0.9F;
        } else if (event.key == Key::Fit) {
            command.type = InputCommandType::Fit;
        } else if (event.key == Key::ToggleClickMode) {
            command.type = InputCommandType::ToggleClickMode;
        } else if (event.key == Key::ToggleDropdown) {
            if (!dropdown_key_down_ && !event.repeated) {
                command.type = InputCommandType::ToggleDropdown;
            }
            dropdown_key_down_ = true;
        } else if (event.key == Key::Hint) {
            command.type = InputCommandType::Hint;
        } else if (event.key == Key::ThemeNext) {
            command.type = InputCommandType::ThemeNext;
        } else if (event.key == Key::ToggleAnimations) {
            command.type = InputCommandType::ToggleAnimations;
        } else if (event.key == Key::HoldIncrease) {
            command.type = InputCommandType::HoldIncrease;
        } else if (event.key == Key::HoldDecrease) {
            command.type = InputCommandType::HoldDecrease;
        } else if (event.key == Key::DefaultZoomIncrease) {
            command.type = InputCommandType::DefaultZoomIncrease;
        } else if (event.key == Key::DefaultZoomDecrease) {
            command.type = InputCommandType::DefaultZoomDecrease;
        } else if (event.key == Key::ResetStats) {
            command.type = InputCommandType::ResetStats;
        } else if (event.key == Key::NewGame) {
            command.type = InputCommandType::NewGame;
        } else if (event.key == Key::Escape) {
            command.type = InputCommandType::Back;
        } else if (event.key == Key::Up) {
            command.type = InputCommandType::Up;
        } else if (event.key == Key::Down) {
            command.type = InputCommandType::Down;
        } else if (event.key == Key::Left) {
            command.type = InputCommandType::Left;
        } else if (event.key == Key::Right) {
            command.type = InputCommandType::Right;
        } else if (event.key == Key::Enter) {
            command.type = InputCommandType::Enter;
        } else if (event.key == Key::Tab) {
            command.type = InputCommandType::Tab;
        } else if (event.key == Key::Space) {
            space_down_ = true;
        }
        break;
    case InputEventType::KeyReleased:
        if (event.key == Key::Space) {
            space_down_ = false;
        }
        if (event.key == Key::ToggleDropdown) dropdown_key_down_ = false;
        break;
    }
    return command;
}

}  // namespace gui
