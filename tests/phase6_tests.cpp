#include "app/controller.hpp"
#include "gui/animation.hpp"
#include "engine/generator.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

namespace {

void test_animation_timeline() {
    gui::AnimationTimeline timeline;
    timeline.enqueue_ripple({engine::RevealEvent{1, 0U}, engine::RevealEvent{2, 2U}}, 100U);
    const auto first = timeline.update(100U);
    assert(first.size() == 1U && first.front().index == 1);
    const auto middle = timeline.update(220U);
    assert(!middle.empty());
    timeline.set_enabled(false);
    assert(timeline.update(1000U).empty());
    timeline.set_enabled(true);
    timeline.enqueue_theme_crossfade(10U);
    assert(!timeline.update(10U).empty());
}

void test_animation_sequences() {
    engine::Board board = engine::Generator::generate(
        engine::difficulty_by_name("Easy"), 8080U, 4, 4);
    gui::AnimationTimeline timeline;
    timeline.enqueue_explosion(board, board.index(4, 4), 0U);
    assert(!timeline.update(0U).empty());
    timeline.clear();
    int origin = -1;
    for (int index = 0; index < static_cast<int>(board.cell_count()); ++index) {
        if (board.cell(index).mine) { origin = index; break; }
    }
    assert(origin >= 0);
    const auto order = gui::AnimationTimeline::detonation_order(board, origin);
    assert(!order.empty() && order.front() == origin);
    int previous_distance = -1;
    const auto clicked = board.coordinates(origin);
    for (const int mine : order) {
        assert(board.cell(mine).mine);
        const auto point = board.coordinates(mine);
        const int distance = std::max(std::abs(point.first - clicked.first),
                                      std::abs(point.second - clicked.second));
        assert(distance >= previous_distance);
        previous_distance = distance;
    }
    timeline.enqueue_win_wave(board, 0U);
    assert(!timeline.update(0U).empty());
}

void send_key(app::Controller& controller, gui::Key key, std::uint64_t time) {
    controller.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
                       key, 0.0F, 0.0F, 0.0F, time});
}

void test_controller_phase6_controls() {
    app::Controller controller;
    controller.new_game(engine::difficulty_by_name("Easy"), 9091U);
    const gui::RectI rectangle = controller.camera().cell_rect(4, 4);
    const float x = static_cast<float>(rectangle.left + rectangle.right) * 0.5F;
    const float y = static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F;
    controller.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                       gui::Key::Unknown, x, y, 0.0F, 20U});
    controller.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                       gui::Key::Unknown, x, y, 0.0F, 30U});
    send_key(controller, gui::Key::Hint, 40U);
    controller.tick();
    const bool old_animation_setting = controller.settings().animations;
    send_key(controller, gui::Key::ToggleAnimations, 70U);
    assert(controller.settings().animations != old_animation_setting);
    const std::string old_theme = controller.themes().current_name();
    send_key(controller, gui::Key::ThemeNext, 80U);
    assert(controller.themes().current_name() != old_theme);
}

}  // namespace

int main() {
    test_animation_timeline();
    test_animation_sequences();
    test_controller_phase6_controls();
    std::cout << "Phase 6 tests passed\n";
    return 0;
}
