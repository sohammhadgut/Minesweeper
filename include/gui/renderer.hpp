#pragma once

#if defined(MINESWEEPER_HAS_SFML)

#include "gui/screens.hpp"
#include <SFML/Graphics.hpp>

#include <string>

namespace app {
class Controller;
}

namespace gui {

/**
 * Purpose: render the original minimal Minesweeper presentation when SFML is
 * available; it draws only visible board cells and delegates all rules to the
 * controller.
 * Invariants: renderer owns no game state and never mutates engine objects;
 * every frame uses the controller's current palette and camera.
 * Public complexity: home/HUD drawing is O(1), board drawing is O(V_visible),
 * and font/shape storage is O(1).
 * Syllabus units: Units 2 and 6 (culling and coordinate transforms).
 */
class Renderer {
public:
    explicit Renderer(sf::RenderTarget& target);
    void draw(const app::Controller& controller);
    [[nodiscard]] static bool render_smoke_frame(app::Controller& controller);

private:
    sf::RenderTarget& target_;
    sf::Font font_;
    sf::Font board_font_;
    bool font_loaded_ = false;
    bool board_font_loaded_ = false;
    float typography_scale_ = 1.0F;
    float cursor_x_ = -1.0F;
    float cursor_y_ = -1.0F;
    bool left_button_down_ = false;
    mutable sf::Clock mode_transition_clock_;
    sf::Clock custom_caret_clock_;
    mutable sf::Clock chevron_clock_;
    mutable bool mode_initialized_ = false;
    mutable bool previous_flag_mode_ = false;
    mutable bool previous_dropdown_open_ = false;

    void draw_home(const app::Controller& controller);
    void draw_game(const app::Controller& controller);
    void draw_stats(const app::Controller& controller);
    void draw_settings(const app::Controller& controller);
    void draw_mode_pill(const app::Controller& controller);
    void draw_hint_chips(const app::Controller& controller, bool in_game);
    void draw_overlays(const app::Controller& controller);
    void draw_button(const std::string& label, ScreenRect rect, sf::Color fill,
                     sf::Color outline, sf::Color text, unsigned int size = 13U);
    void draw_difficulty_combo(const std::string& label, ScreenRect rect,
                               bool open, sf::Color fill, sf::Color outline,
                               sf::Color text, unsigned int size,
                               bool animations = true);
    void draw_text(const std::string& text, float x, float y, unsigned int size,
                   sf::Color color, bool centered = false);
    void draw_text_compact(const std::string& text, float x, float y, unsigned int size,
                           sf::Color color, bool centered = false);
    void draw_text_right(const std::string& text, float x, float y, unsigned int size,
                         sf::Color color);
    void draw_board_digit(const std::string& text, float x, float y, unsigned int size,
                          sf::Color color);
};

}  // namespace gui

#endif
