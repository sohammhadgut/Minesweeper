#include "gui/renderer.hpp"
#include "gui/typography.hpp"
#include "gui/widgets.hpp"
#include "engine/custom_difficulty.hpp"

#include "app/controller.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <iostream>
#include <filesystem>
#include <cstdlib>

namespace gui {

namespace {

sf::Color color(const services::Color& value) {
    return {value.red, value.green, value.blue, value.alpha};
}

sf::Color contrast_text(const sf::Color& fill) {
    const float luminance = 0.2126F * static_cast<float>(fill.r) +
                            0.7152F * static_cast<float>(fill.g) +
                            0.0722F * static_cast<float>(fill.b);
    return luminance > 145.0F ? sf::Color(20U, 23U, 30U) : sf::Color::White;
}

void draw_round_rect(sf::RenderTarget& target, ScreenRect rect, sf::Color fill,
                     float radius, float outline_width = 0.0F,
                     sf::Color outline = sf::Color::Transparent) {
    RoundedRect shape({rect.width, rect.height}, radius, fill,
                      outline_width, outline);
    shape.setPosition(std::round(rect.left), std::round(rect.top));
    target.draw(shape);
}

const std::array<std::string, 9>& ui_font_paths() {
    static const std::array<std::string, 9> paths{
        "/System/Library/Fonts/Noteworthy.ttc",
        "/System/Library/Fonts/Supplemental/Bradley Hand Bold.ttf",
        "/System/Library/Fonts/Supplemental/Apple Chancery.ttf",
        "/System/Library/Fonts/Supplemental/SnellRoundhand.ttc",
        "/System/Library/Fonts/Avenir Next.ttc",
        "/System/Library/Fonts/Helvetica.ttc",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
    };
    return paths;
}

std::string time_text(std::uint64_t milliseconds) {
    const std::uint64_t seconds = milliseconds / 1000U;
    if (seconds >= 3600U) {
        return std::to_string(seconds / 3600U) + ":" +
               (seconds % 3600U / 60U < 10U ? "0" : "") +
               std::to_string(seconds % 3600U / 60U) + ":" +
               (seconds % 60U < 10U ? "0" : "") + std::to_string(seconds % 60U);
    }
    return std::to_string(seconds / 60U) + ":" +
           (seconds % 60U < 10U ? "0" : "") + std::to_string(seconds % 60U);
}

std::string date_text(std::uint64_t epoch_seconds) {
    if (epoch_seconds == 0U) return "-";
    const std::time_t value = static_cast<std::time_t>(epoch_seconds);
    std::tm* local = std::localtime(&value);
    if (local == nullptr) return "-";
    std::ostringstream output;
    output << std::put_time(local, "%Y-%m-%d %H:%M");
    return output.str();
}

std::string difficulty_label(const engine::Difficulty& difficulty) {
    return difficulty.name + " - " + std::to_string(difficulty.columns) + "x" +
           std::to_string(difficulty.rows) + ", " + std::to_string(difficulty.mines) + " mines";
}

std::string zoom_label(double zoom) {
    std::ostringstream output;
    output << std::fixed << std::setprecision(2) << zoom;
    std::string value = output.str();
    while (!value.empty() && value.back() == '0') value.pop_back();
    if (!value.empty() && value.back() == '.') value.pop_back();
    return value + "x";
}

}  // namespace

Renderer::Renderer(sf::RenderTarget& target) : target_(target) {
    for (const std::string& path : ui_font_paths()) {
        if (font_.loadFromFile(path)) {
            font_loaded_ = true;
            std::cout << "UI font: " << path << '\n';
            break;
        }
    }
    const std::array<std::string, 4> board_paths{
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/System/Library/Fonts/Avenir Next.ttc",
        "/System/Library/Fonts/Helvetica.ttc",
        "/System/Library/Fonts/Supplemental/Arial.ttf"};
    for (const std::string& path : board_paths) {
        if (board_font_.loadFromFile(path)) {
            board_font_loaded_ = true;
            break;
        }
    }
}

bool Renderer::render_smoke_frame(app::Controller& controller) {
    const char* terminal_program = std::getenv("TERM_PROGRAM");
    const bool desktop_terminal = terminal_program != nullptr && terminal_program[0] != '\0';
    if (std::getenv("MINESWEEPER_SMOKE_OPENGL") == nullptr &&
        std::getenv("DISPLAY") == nullptr && std::getenv("WAYLAND_DISPLAY") == nullptr &&
        !desktop_terminal) {
        controller.handle({InputEventType::KeyPressed, MouseButton::Left,
            Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 1U});
        controller.handle({InputEventType::KeyReleased, MouseButton::Left,
            Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 2U});
        controller.handle({InputEventType::KeyPressed, MouseButton::Left,
            Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 3U});
        controller.handle({InputEventType::KeyReleased, MouseButton::Left,
            Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 4U});
        controller.new_game(engine::difficulty_by_name("Easy"), 5U);
        controller.handle({InputEventType::KeyPressed, MouseButton::Left,
            Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 6U});
        controller.handle({InputEventType::KeyReleased, MouseButton::Left,
            Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 7U});
        controller.handle({InputEventType::KeyPressed, MouseButton::Left,
            Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 8U});
        controller.handle({InputEventType::KeyReleased, MouseButton::Left,
            Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 9U});
        std::cerr << "Smoke PNG rendering skipped: no graphics display is available. "
                     "Run from a desktop terminal or set MINESWEEPER_SMOKE_OPENGL=1 "
                     "from a desktop session to enable SFML rendering.\n";
        return true;
    }
    const std::filesystem::path old_path = std::filesystem::current_path();
    const std::filesystem::path data_path = old_path / "build" / "smoke" / "data";
    const std::filesystem::path output_path = old_path / "build" / "smoke";
    std::filesystem::create_directories(data_path);
    std::filesystem::create_directories(output_path);
    std::filesystem::current_path(data_path);
    bool success = true;
    for (const sf::Vector2u dimensions : {sf::Vector2u{800U, 600U}, sf::Vector2u{1000U, 720U}}) {
        app::Controller scene;
        scene.resize(static_cast<float>(dimensions.x), static_cast<float>(dimensions.y));
        const auto save = [&](const std::string& name) {
            sf::RenderTexture surface;
            if (!surface.create(dimensions.x, dimensions.y)) {
                std::cerr << "Smoke render unavailable for " << dimensions.x << "x"
                          << dimensions.y << " (RenderTexture creation failed)\n";
                success = false;
                return;
            }
            Renderer renderer(surface);
            renderer.draw(scene);
            surface.display();
            const auto file = output_path / (name + "_" + std::to_string(dimensions.x) + "x" +
                                              std::to_string(dimensions.y) + ".png");
            if (!surface.getTexture().copyToImage().saveToFile(file.string())) {
                std::cerr << "Smoke image could not be saved: " << file << '\n';
                success = false;
            } else {
                std::cout << "Rendered " << file << '\n';
            }
        };
        const auto key = [&scene](gui::Key value, std::uint64_t time) {
            scene.handle({gui::InputEventType::KeyPressed, gui::MouseButton::Left,
                          value, 0.0F, 0.0F, 0.0F, time});
        };
        const auto click = [&scene](ScreenRect rect, std::uint64_t time) {
            const float x = rect.left + rect.width * 0.5F;
            const float y = rect.top + rect.height * 0.5F;
            scene.handle({gui::InputEventType::MousePressed, gui::MouseButton::Left,
                gui::Key::Unknown, x, y, 0.0F, time});
            scene.handle({gui::InputEventType::MouseReleased, gui::MouseButton::Left,
                gui::Key::Unknown, x, y, 0.0F, time + 1U});
        };
        for (const HomeButton& button : ScreenLayout::home_buttons(
                 scene.camera().viewport_width(), scene.has_save(), dimensions.y)) {
            if (button.action == HomeAction::Settings) click(button.rect, 1U);
        }
        const ScreenRect smoke_text_size = ScreenLayout::text_size_button(
            scene.camera().viewport_width(), dimensions.y);
        while (scene.settings().text_size_level < 3) {
            click({smoke_text_size.left + smoke_text_size.width - 41.0F,
                   smoke_text_size.top + 6.0F, 34.0F, smoke_text_size.height - 12.0F}, 3U);
        }
        save("settings_pills");
        key(gui::Key::Escape, 5U);
        save("home_chips");
        key(gui::Key::ToggleDropdown, 10U);
        save("dropdown_home_open");
        scene.handle({gui::InputEventType::KeyReleased, gui::MouseButton::Left,
                      gui::Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 11U});
        key(gui::Key::Escape, 12U);
        scene.new_game(engine::difficulty_by_name("Easy"), 100U);
        save("game_chips");
        key(gui::Key::ToggleDropdown, 13U);
        save("dropdown_game_open");
        scene.handle({gui::InputEventType::KeyReleased, gui::MouseButton::Left,
                      gui::Key::ToggleDropdown, 0.0F, 0.0F, 0.0F, 14U});
        key(gui::Key::Escape, 15U);
        key(gui::Key::Escape, 16U);
        for (const HomeButton& button : ScreenLayout::home_buttons(
                 scene.camera().viewport_width(), scene.has_save(), dimensions.y)) {
            if (button.action == HomeAction::Stats) {
                click(button.rect, 16U);
                break;
            }
        }
        save("overview_table");
        const ScreenRect top_times = ScreenLayout::stats_tab(scene.camera().viewport_width(), 1U);
        click(top_times, 18U);
        save("top_times_table");
        key(gui::Key::Escape, 20U);
        key(gui::Key::ToggleDropdown, 21U);
        const ScreenRect custom = ScreenLayout::difficulty_option(
            scene.camera().viewport_width(), false, 4U, dimensions.y, scene.has_save());
        click(custom, 22U);
        save("custom_panel");
    }
    std::filesystem::current_path(old_path);
    return success;
}

void Renderer::draw(const app::Controller& controller) {
    cursor_x_ = controller.cursor_x();
    cursor_y_ = controller.cursor_y();
    left_button_down_ = controller.left_button_down();
    const float text_size_scale = controller.settings().text_size_level == 1 ? 0.78F
        : controller.settings().text_size_level == 2 ? 0.92F : 1.12F;
    typography_scale_ = controller.camera().viewport_height() / 720.0F * text_size_scale;
    target_.clear(color(controller.themes().current().background));
    switch (controller.screen()) {
    case app::Screen::Home:
        draw_home(controller);
        break;
    case app::Screen::Game:
        draw_game(controller);
        break;
    case app::Screen::Stats:
        draw_stats(controller);
        break;
    case app::Screen::Settings:
        draw_settings(controller);
        break;
    }

    if (controller.hint_index().has_value() && controller.game() != nullptr) {
        const int index = *controller.hint_index();
        const auto coordinates = controller.game()->board().coordinates(index);
        const RectI rectangle = controller.camera().cell_rect(coordinates.first, coordinates.second);
        sf::RectangleShape hint({static_cast<float>(rectangle.right - rectangle.left + 1),
                                 static_cast<float>(rectangle.bottom - rectangle.top + 1)});
        hint.setPosition(static_cast<float>(rectangle.left), static_cast<float>(rectangle.top));
        hint.setFillColor(sf::Color(255U, 220U, 80U, 75U));
        hint.setOutlineThickness(3.0F);
        hint.setOutlineColor(sf::Color(255U, 190U, 30U, 230U));
        target_.draw(hint);
    }
    if (!font_loaded_) {
        const float width = std::min(440.0F, controller.camera().viewport_width() - 24.0F);
        draw_round_rect(target_, {12.0F, 66.0F, width, 46.0F},
                        sf::Color(150U, 30U, 35U, 245U), 12.0F,
                        2.0F, sf::Color(255U, 190U, 170U));
        sf::RectangleShape mark({5.0F, 19.0F});
        mark.setPosition(27.0F, 76.0F);
        mark.setFillColor(sf::Color::White);
        target_.draw(mark);
        sf::CircleShape dot(3.0F);
        dot.setPosition(26.0F, 98.0F);
        dot.setFillColor(sf::Color::White);
        target_.draw(dot);
        const auto draw_glyph = [this](char character, float origin_x, float origin_y) {
            std::array<sf::Uint8, 7> rows{};
            switch (character) {
            case 'F': rows = {31, 16, 16, 30, 16, 16, 16}; break;
            case 'O': rows = {14, 17, 17, 17, 17, 17, 14}; break;
            case 'N': rows = {17, 25, 25, 21, 19, 19, 17}; break;
            case 'T': rows = {31, 4, 4, 4, 4, 4, 4}; break;
            case 'E': rows = {31, 16, 16, 30, 16, 16, 31}; break;
            case 'R': rows = {30, 17, 17, 30, 20, 18, 17}; break;
            case ' ': return;
            default: return;
            }
            for (std::size_t row = 0U; row < rows.size(); ++row) {
                for (unsigned int column = 0U; column < 5U; ++column) {
                    if ((rows[row] & static_cast<sf::Uint8>(1U << (4U - column))) != 0U) {
                        sf::RectangleShape pixel({2.0F, 2.0F});
                        pixel.setPosition(origin_x + static_cast<float>(column) * 3.0F,
                                          origin_y + static_cast<float>(row) * 3.0F);
                        pixel.setFillColor(sf::Color::White);
                        target_.draw(pixel);
                    }
                }
            }
        };
        const std::string error_label = "FONT ERROR";
        float glyph_x = 48.0F;
        for (const char character : error_label) {
            if (character == ' ') {
                glyph_x += 9.0F;
            } else {
                draw_glyph(character, glyph_x, 79.0F);
                glyph_x += 18.0F;
            }
        }
    }
    draw_overlays(controller);
}

void Renderer::draw_home(const app::Controller& controller) {
    const auto& palette = controller.themes().current();
    const sf::Vector2f size(controller.camera().viewport_width(), controller.window_height());
    const float title_y = size.y * 0.13F;
    draw_text("MINES", size.x * 0.5F, title_y, 42U, color(palette.text), true);
    draw_text("A quiet, reproducible Minesweeper", size.x * 0.5F, title_y + 32.0F, 16U,
              color(palette.text), true);
    for (const HomeButton& button : ScreenLayout::home_buttons(
             size.x, controller.has_save(), size.y)) {
        draw_button(button.label, button.rect, color(palette.surface),
                    color(palette.accent), color(palette.text), 17U);
    }
    const ScreenRect difficulty = ScreenLayout::home_difficulty_button(
        size.x, size.y, controller.has_save());
    draw_difficulty_combo(controller.difficulty_dropdown_open() ? "Select difficulty" : difficulty_label(controller.difficulty()),
        difficulty, controller.difficulty_dropdown_open(), color(palette.surface),
        color(palette.accent), color(palette.text), 14U, controller.settings().animations);
    draw_hint_chips(controller, false);
}

void Renderer::draw_game(const app::Controller& controller) {
    const auto& palette = controller.themes().current();
    const engine::Game* game = controller.game();
    if (game == nullptr) {
        if (controller.is_generating()) {
            const sf::Vector2f size(controller.camera().viewport_width(), controller.camera().viewport_height());
            draw_text("Generating a guess-free board...", size.x * 0.5F, size.y * 0.5F,
                      24U, color(palette.text), true);
        }
        return;
    }
    const RectI visible = controller.camera().visible_range();
    const float gap = std::max(1.0F, controller.camera().zoom());
    for (int row = visible.top; row <= visible.bottom; ++row) {
        for (int column = visible.left; column <= visible.right; ++column) {
            const int index = game->board().index(row, column);
            const engine::Cell& cell = game->board().cell(index);
            const RectI rectangle = controller.camera().cell_rect(row, column);
            const ScreenRect tile_rect{static_cast<float>(rectangle.left),
                static_cast<float>(rectangle.top),
                static_cast<float>(rectangle.right - rectangle.left + 1) - gap,
                static_cast<float>(rectangle.bottom - rectangle.top + 1) - gap};
            draw_round_rect(target_, tile_rect,
                color(cell.revealed ? palette.tile_revealed : palette.tile_hidden),
                std::min(tile_rect.width, tile_rect.height) * 0.08F,
                1.0F, color(palette.surface));

            if (cell.flagged && !cell.revealed) {
                const float tile_width = static_cast<float>(rectangle.right - rectangle.left + 1);
                const float tile_height = static_cast<float>(rectangle.bottom - rectangle.top + 1);
                sf::ConvexShape flag(3U);
                flag.setPoint(0U, {-tile_width * 0.20F, -tile_height * 0.20F});
                flag.setPoint(1U, {tile_width * 0.22F, -tile_height * 0.08F});
                flag.setPoint(2U, {-tile_width * 0.20F, tile_height * 0.04F});
                flag.setFillColor(color(palette.flag));
                flag.setPosition(std::round(static_cast<float>(rectangle.left + rectangle.right) * 0.5F),
                                 std::round(static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F));
                target_.draw(flag);
                if (game->status() == engine::GameStatus::Lost && !cell.mine) {
                    const float center_x = static_cast<float>(rectangle.left + rectangle.right) * 0.5F;
                    const float center_y = static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F;
                    for (const float angle : {-45.0F, 45.0F}) {
                        sf::RectangleShape cross({std::max(8.0F, tile_width * 0.58F), 3.0F});
                        cross.setOrigin(cross.getSize().x * 0.5F, 1.5F);
                        cross.setPosition(center_x, center_y);
                        cross.setRotation(angle);
                        cross.setFillColor(sf::Color(220U, 35U, 45U, 235U));
                        target_.draw(cross);
                    }
                }
            } else if (cell.revealed && cell.mine) {
                const float radius = std::max(3.0F, std::min(
                    static_cast<float>(rectangle.right - rectangle.left + 1),
                    static_cast<float>(rectangle.bottom - rectangle.top + 1)) * 0.22F);
                sf::CircleShape mine(radius);
                mine.setOrigin(radius, radius);
                mine.setFillColor(color(palette.mine));
                mine.setPosition(std::round(static_cast<float>(rectangle.left + rectangle.right) * 0.5F),
                                 std::round(static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F));
                target_.draw(mine);
            } else if (cell.revealed && cell.adjacent_mines > 0U && font_loaded_) {
                const std::size_t number = static_cast<std::size_t>(cell.adjacent_mines - 1U);
                const std::string digit = std::to_string(cell.adjacent_mines);
                const float center_x = static_cast<float>(rectangle.left + rectangle.right) * 0.5F;
                const float center_y = static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F;
                const unsigned int size = static_cast<unsigned int>(std::max(10.0F,
                    static_cast<float>(rectangle.right - rectangle.left + 1) * 0.52F));
                if constexpr (typography::BOARD_DIGITS_USE_SCRIPT) {
                    draw_text(digit, center_x, center_y, size, color(palette.numbers[number]), true);
                } else {
                    draw_board_digit(digit, center_x, center_y, size,
                                     color(palette.numbers[number]));
                }
            }
        }
    }

    for (const AnimationFrame& frame : controller.animation_frames()) {
        if (frame.type == AnimationType::ThemeCrossFade) {
            sf::RectangleShape fade({controller.camera().viewport_width(),
                                     controller.camera().viewport_height()});
            fade.setFillColor(sf::Color(255U, 255U, 255U,
                                        static_cast<sf::Uint8>(70.0F * (1.0F - frame.progress))));
            target_.draw(fade);
            continue;
        }
        if (frame.index < 0 || frame.index >= static_cast<int>(game->board().cell_count())) {
            continue;
        }
        const auto coordinates = game->board().coordinates(frame.index);
        const RectI rectangle = controller.camera().cell_rect(coordinates.first, coordinates.second);
        const float width = static_cast<float>(rectangle.right - rectangle.left + 1);
        const float height = static_cast<float>(rectangle.bottom - rectangle.top + 1);
        if (frame.type == AnimationType::FlagPop) {
            sf::CircleShape pop(std::max(2.0F, width * (0.12F + 0.12F * (1.0F - frame.progress))));
            pop.setFillColor(sf::Color(250U, 180U, 60U,
                                       static_cast<sf::Uint8>(220.0F * (1.0F - frame.progress))));
            pop.setPosition(static_cast<float>(rectangle.left) + width * 0.4F,
                            static_cast<float>(rectangle.top) + height * 0.4F);
            target_.draw(pop);
        } else {
            sf::RectangleShape overlay({width, height});
            overlay.setPosition(static_cast<float>(rectangle.left), static_cast<float>(rectangle.top));
            sf::Color overlay_color = frame.type == AnimationType::Explosion
                                           ? sf::Color(235U, 70U, 55U, 100U)
                                           : frame.type == AnimationType::WinWave
                                                 ? sf::Color(90U, 220U, 160U, 75U)
                                                 : sf::Color(120U, 190U, 255U, 65U);
            overlay_color.a = static_cast<sf::Uint8>(overlay_color.a * (1.0F - frame.progress));
            overlay.setFillColor(overlay_color);
            target_.draw(overlay);
        }
    }

    if (controller.mistake_index() >= 0) {
        const auto mistake = game->board().coordinates(controller.mistake_index());
        const RectI rectangle = controller.camera().cell_rect(mistake.first, mistake.second);
        const float center_x = static_cast<float>(rectangle.left + rectangle.right) * 0.5F;
        const float center_y = static_cast<float>(rectangle.top + rectangle.bottom) * 0.5F;
        const float size = std::max(5.0F, static_cast<float>(rectangle.right - rectangle.left + 1) * 0.48F);
        for (float angle : {-45.0F, 45.0F}) {
            sf::RectangleShape cross({size, std::max(2.0F, size * 0.14F)});
            cross.setOrigin(size * 0.5F, std::max(2.0F, size * 0.14F) * 0.5F);
            cross.setPosition(std::round(center_x), std::round(center_y));
            cross.setRotation(angle);
            cross.setFillColor(sf::Color(210U, 35U, 45U, 230U));
            target_.draw(cross);
        }
    }

    const float window_width = controller.camera().viewport_width();
    draw_round_rect(target_, {7.0F, 5.0F, std::max(0.0F, window_width - 14.0F), 52.0F},
                    color(palette.surface), 21.0F, 1.0F, color(palette.accent));
    if (font_loaded_) {
        const unsigned int hud_size = std::max(12U, static_cast<unsigned int>(std::lround(
            15.0F * typography_scale_ * typography::script_font_size_multiplier)));
        sf::Text mines_text("Mines " + std::to_string(game->remaining_mines()), font_, hud_size);
        mines_text.setFillColor(color(palette.text));
        (void)typography::placeText(mines_text, {12.0F, 5.0F, 70.0F, 52.0F},
                                    typography::HAlign::Center, typography::VAlign::Center);
        target_.draw(mines_text);

        sf::Text timer_text(time_text(controller.elapsed_ms()), font_, hud_size);
        timer_text.setFillColor(color(palette.text));
        (void)typography::placeText(timer_text, {90.0F, 5.0F, 62.0F, 52.0F},
                                    typography::HAlign::Center, typography::VAlign::Center);
        target_.draw(timer_text);
    }
    if (!controller.notice().empty()) {
        const float notice_x = ScreenLayout::difficulty_button(
            controller.camera().viewport_width(), true).left +
            ScreenLayout::difficulty_button(controller.camera().viewport_width(), true).width + 12.0F;
        const float remaining_width = ScreenLayout::fit_button(
            controller.camera().viewport_width()).left - notice_x - 8.0F;
        const std::size_t max_chars = remaining_width > 12.0F
            ? static_cast<std::size_t>(remaining_width / 6.0F) : 0U;
        if (max_chars > 0U) {
            draw_text(controller.notice().substr(0U, max_chars), notice_x, 29.0F, 10U,
                      color(palette.text));
        }
    }
    const ScreenRect fit = ScreenLayout::fit_button(controller.camera().viewport_width());
    const ScreenRect difficulty = ScreenLayout::difficulty_button(controller.camera().viewport_width(), true);
    draw_button("Fit (0)", fit, color(palette.tile_hidden), color(palette.accent), color(palette.text));
    draw_difficulty_combo(controller.difficulty_dropdown_open() ? "Select difficulty" : controller.difficulty().name,
        difficulty, controller.difficulty_dropdown_open(), color(palette.tile_hidden),
        color(palette.accent), color(palette.text), 12U, controller.settings().animations);
    draw_mode_pill(controller);
    if (!controller.explanation().empty()) {
        draw_text(controller.explanation(), 16.0F, controller.camera().viewport_height() - 28.0F,
                  12U, color(palette.text));
    }
    draw_hint_chips(controller, true);
    if (game->status() == engine::GameStatus::Won || game->status() == engine::GameStatus::Lost) {
        sf::Color panel_color = color(palette.surface);
        panel_color.a = 235U;
        const float panel_width = 360.0F;
        const float panel_height = 150.0F;
        const ScreenRect panel_rect{(controller.camera().viewport_width() - panel_width) * 0.5F,
                                    (controller.camera().viewport_height() - panel_height) * 0.5F,
                                    panel_width, panel_height};
        draw_round_rect(target_, panel_rect, panel_color, 22.0F,
                        2.0F, color(palette.accent));
        const bool won = game->status() == engine::GameStatus::Won;
        if (font_loaded_) {
            sf::Text banner(won ? "BOARD CLEARED" : "MINE FOUND", font_, 22U);
            banner.setFillColor(color(palette.text));
            (void)typography::placeText(banner,
                {panel_rect.left, panel_rect.top + 16.0F, panel_rect.width, 36.0F},
                typography::HAlign::Center, typography::VAlign::Center);
            target_.draw(banner);

            sf::Text elapsed("Time " + time_text(controller.elapsed_ms()), font_, 16U);
            elapsed.setFillColor(color(palette.text));
            (void)typography::placeText(elapsed,
                {panel_rect.left, panel_rect.top + 52.0F, panel_rect.width, 28.0F},
                typography::HAlign::Center, typography::VAlign::Center);
            target_.draw(elapsed);

            if (won && controller.last_rank() > 0U) {
                sf::Text rank("Rank " + std::to_string(controller.last_rank()), font_, 14U);
                rank.setFillColor(color(palette.text));
                (void)typography::placeText(rank,
                    {panel_rect.left, panel_rect.top + 78.0F, panel_rect.width, 24.0F},
                    typography::HAlign::Center, typography::VAlign::Center);
                target_.draw(rank);
            }

            sf::Text esc("Press Esc for home", font_, 13U);
            esc.setFillColor(color(palette.text));
            (void)typography::placeText(esc,
                {panel_rect.left, panel_rect.top + (won ? 104.0F : 90.0F), panel_rect.width, 24.0F},
                typography::HAlign::Center, typography::VAlign::Center);
            target_.draw(esc);
        }
    }
}

void Renderer::draw_stats(const app::Controller& controller) {
    const float width = controller.camera().viewport_width();
    const float height = controller.window_height();
    const auto& palette = controller.themes().current();
    draw_text("Statistics", width * 0.5F, 78.0F, typography::heading, color(palette.text), true);
    for (std::size_t tab = 0U; tab < 2U; ++tab) {
        const ScreenRect rect = ScreenLayout::stats_tab(width, tab);
        const bool active = controller.stats_tab() == static_cast<int>(tab);
        draw_button(tab == 0U ? "Overview" : "Top times", rect,
                    active ? color(palette.accent) : color(palette.surface),
                    color(palette.accent), active ? contrast_text(color(palette.accent)) : color(palette.text),
                    typography::small_label);
    }

    const auto& levels = engine::difficulty_presets();
    if (controller.stats_tab() == 0) {
        const std::array<std::string, 11> headings{
            "Level", "Plays", "Won", "Lost", "Win%", "Best", "Avg",
            "Streak", "Best", "Time", "Last"};
        const float table_left = 12.0F;
        const float table_width = width - 24.0F;
        const float table_top = std::max(180.0F, height * 0.28F);
        services::Statistics total{};
        std::uint64_t latest = 0U;
        for (const engine::Difficulty& level : levels) {
            const services::Statistics stats = controller.statistics(level.name);
            total.games_played += stats.games_played;
            total.wins += stats.wins;
            total.losses += stats.losses;
            total.total_win_time_ms += stats.total_win_time_ms;
            total.total_time_played_ms += stats.total_time_played_ms;
            total.best_streak = std::max(total.best_streak, stats.best_streak);
            total.best_time_ms = total.best_time_ms == 0U ? stats.best_time_ms
                : stats.best_time_ms == 0U ? total.best_time_ms
                : std::min(total.best_time_ms, stats.best_time_ms);
            latest = std::max(latest, stats.last_played_epoch_s);
        }
        total.current_streak = 0U;
        total.last_played_epoch_s = latest;

        std::vector<std::array<std::string, 11>> rows;
        for (std::size_t row = 0U; row <= levels.size(); ++row) {
            const bool is_total = row == levels.size();
            const services::Statistics stats = is_total ? total : controller.statistics(levels[row].name);
            const std::uint64_t played = stats.games_played;
            const double win_rate = played == 0U ? 0.0
                : 100.0 * static_cast<double>(stats.wins) / static_cast<double>(played);
            const std::uint64_t average = stats.wins == 0U ? 0U
                : stats.total_win_time_ms / stats.wins;
            rows.push_back({
                is_total ? "Total" : levels[row].name,
                std::to_string(played), std::to_string(stats.wins), std::to_string(stats.losses),
                std::to_string(static_cast<int>(win_rate)) + "%",
                stats.best_time_ms == 0U ? "-" : time_text(stats.best_time_ms),
                stats.wins == 0U ? "-" : time_text(average),
                is_total ? "-" : std::to_string(stats.current_streak),
                std::to_string(stats.best_streak), time_text(stats.total_time_played_ms),
                date_text(stats.last_played_epoch_s)});
        }
        const unsigned int text_size = std::max(10U, static_cast<unsigned int>(std::lround(
            11.0F * typography_scale_ * typography::script_font_size_multiplier)));
        std::vector<std::vector<float>> measured(headings.size());
        const auto measure = [this, text_size](const std::string& value) {
            if (!font_loaded_) return static_cast<float>(value.size()) * text_size * 0.55F;
            const sf::Text item(value, font_, text_size);
            return item.getLocalBounds().width;
        };
        for (std::size_t column = 0U; column < headings.size(); ++column) {
            measured[column].push_back(measure(headings[column]));
            for (const auto& row : rows) measured[column].push_back(measure(row[column]));
        }
        const float line_height = font_loaded_
            ? typography::textLineMetrics(font_, text_size).ascent +
              typography::textLineMetrics(font_, text_size).descent
            : static_cast<float>(text_size) * 1.25F;
        const TableLayout table = build_table_layout(table_left, table_width, measured,
            4.0F, 24.0F, line_height, 4.0F);
        const float row_height = table.row_height;
        draw_round_rect(target_, {table_left - 4.0F, table_top - 4.0F,
            table_width + 8.0F, row_height * static_cast<float>(rows.size() + 1U) + 8.0F},
            color(palette.surface), 12.0F, 1.0F, color(palette.accent));
        draw_round_rect(target_, {table_left, table_top, table_width, row_height},
                        color(palette.accent), 9.0F);
        const auto draw_cell = [this](const std::string& value, ScreenRect cell,
                                      typography::HAlign align, sf::Color fill,
                                      unsigned int size) {
            if (!font_loaded_) return;
            sf::Text label(value, font_, size);
            label.setFillColor(fill);
            const float shared_baseline = std::round(cell.top + typography::textBaselineOffset(font_, size, cell.height));
            (void)typography::placeText(label,
                {cell.left, cell.top, cell.width, cell.height}, align,
                typography::VAlign::Center, 4.0F, shared_baseline);
            target_.draw(label);
        };
        for (std::size_t column = 0U; column < headings.size(); ++column) {
            const ScreenRect cell{table.columns[column].left, table_top,
                                  table.columns[column].width, row_height};
            const auto align = (column == 0U || column == 10U)
                ? typography::HAlign::Left : typography::HAlign::Right;
            draw_cell(headings[column], cell, align, contrast_text(color(palette.accent)), text_size);
        }
        for (std::size_t row = 0U; row < rows.size(); ++row) {
            const bool is_total = row + 1U == rows.size();
            const float y = table_top + row_height * static_cast<float>(row + 1U);
            draw_round_rect(target_, {table_left, y, table_width, row_height},
                is_total ? color(palette.tile_revealed)
                    : (row % 2U == 0U ? color(palette.surface) : color(palette.background)),
                is_total ? 9.0F : 3.0F);
            if (is_total) {
                sf::RectangleShape border({table_width, 2.0F});
                border.setPosition(table_left, y);
                border.setFillColor(color(palette.accent));
                target_.draw(border);
            }
            for (std::size_t column = 0U; column < headings.size(); ++column) {
                const ScreenRect cell{table.columns[column].left, y,
                                      table.columns[column].width, row_height};
                const auto align = (column == 0U || column == 10U)
                    ? typography::HAlign::Left : typography::HAlign::Right;
                draw_cell(rows[row][column], cell, align, color(palette.text), text_size);
                if (column > 0U) {
                    sf::RectangleShape divider({1.0F, row_height});
                    divider.setPosition(table.columns[column].left, y);
                    divider.setFillColor(color(palette.accent));
                    target_.draw(divider);
                }
            }
        }
        const float legend_y = table_top + row_height * static_cast<float>(rows.size() + 1U) + 32.0F;
        draw_text_compact("Played = finished games; abandoned games are excluded. Avg win = total win time / wins.",
                          width * 0.5F, legend_y, 12U, color(palette.text), true);
        draw_text_compact("Time = finished elapsed time; Last played is local time. Times use mm:ss or h:mm:ss; - means empty.",
                          width * 0.5F, legend_y + 20.0F, 12U, color(palette.text), true);
    } else {
        const std::size_t selected = std::min(controller.stats_difficulty_index(), levels.size() - 1U);
        const engine::Difficulty& level = levels[selected];
        draw_button("<", ScreenLayout::stats_level_previous(width), color(palette.tile_hidden),
                    color(palette.accent), color(palette.text));
        draw_button(level.name + "  >", {width * 0.5F - 130.0F, 178.0F, 260.0F, 38.0F},
                    color(palette.surface), color(palette.accent), color(palette.text),
                    typography::small_label);
        draw_button(">", ScreenLayout::stats_level_next(width), color(palette.tile_hidden),
                    color(palette.accent), color(palette.text));
        if (level.name == "Custom") {
            draw_text_compact("Custom boards do not have comparable top times.", width * 0.5F,
                              250.0F, 15U, color(palette.text), true);
        } else {
            const float table_left = width * 0.06F;
            const float table_width = width * 0.88F;
            const float start_y = std::max(226.0F, height * 0.38F);
            const std::array<std::string, 3> columns{"Rank", "Time", "Date"};
            const auto scores = controller.top_times_for(level.name, 10U);
            std::vector<std::vector<float>> measured(3U);
            const unsigned int text_size = std::max(12U, static_cast<unsigned int>(std::lround(
                14.0F * typography_scale_ * typography::script_font_size_multiplier)));
            for (std::size_t column = 0U; column < columns.size(); ++column) {
                sf::Text header(columns[column], font_, text_size);
                measured[column].push_back(header.getLocalBounds().width);
            }
            if (font_loaded_) {
                sf::Text sample_date("2026-00-00 00:00", font_, text_size);
                measured[2].push_back(sample_date.getLocalBounds().width);
            }
            for (std::size_t row = 0U; row < scores.size(); ++row) {
                const std::array<std::string, 3> values{std::to_string(row + 1U),
                    time_text(scores[row].time_ms), date_text(scores[row].epoch_seconds)};
                for (std::size_t column = 0U; column < values.size(); ++column) {
                    sf::Text item(values[column], font_, text_size);
                    measured[column].push_back(item.getLocalBounds().width);
                }
            }
            const float line_height = typography::textLineMetrics(font_, text_size).ascent +
                                      typography::textLineMetrics(font_, text_size).descent;
            const TableLayout table = build_table_layout(table_left, table_width, measured,
                8.0F, 24.0F, line_height, 5.0F);
            const float row_height = table.row_height;
            const float header_height = row_height;
            const float reset_top = ScreenLayout::reset_stats_button(width, height).top;
            const float available_for_rows = reset_top - 16.0F - start_y - header_height - 8.0F;
            const std::size_t display_rows = std::min<std::size_t>(10U,
                static_cast<std::size_t>(std::max(5.0F, std::floor(available_for_rows / row_height))));
            draw_round_rect(target_, {table_left - 4.0F, start_y - 4.0F,
                table_width + 8.0F, header_height + row_height * static_cast<float>(display_rows) + 8.0F},
                color(palette.surface), 12.0F, 1.0F, color(palette.accent));
            draw_round_rect(target_, {table_left, start_y, table_width, header_height},
                            color(palette.accent), 9.0F);
            const float header_baseline = std::round(start_y + typography::textBaselineOffset(font_, text_size, header_height));
            for (std::size_t column = 0U; column < columns.size(); ++column) {
                const ScreenRect cell{table.columns[column].left, start_y,
                                      table.columns[column].width, header_height};
                sf::Text label(columns[column], font_, text_size);
                label.setFillColor(contrast_text(color(palette.accent)));
                const typography::HAlign align = column == 0U ? typography::HAlign::Center
                    : column == 1U ? typography::HAlign::Right : typography::HAlign::Left;
                (void)typography::placeText(label, {cell.left, cell.top, cell.width, cell.height},
                    align, typography::VAlign::Center, 8.0F, header_baseline);
                target_.draw(label);
            }
            for (std::size_t row = 0U; row < display_rows; ++row) {
                const float y = start_y + header_height + static_cast<float>(row) * row_height;
                draw_round_rect(target_, {table_left, y, table_width, row_height},
                    row % 2U == 0U ? color(palette.surface) : color(palette.background), 4.0F);
                const std::array<std::string, 3> values{
                    row < scores.size() ? std::to_string(row + 1U) : "-",
                    row < scores.size() ? time_text(scores[row].time_ms) : "-",
                    row < scores.size() ? date_text(scores[row].epoch_seconds) : "-"};
                const float row_baseline = std::round(y + typography::textBaselineOffset(font_, text_size, row_height));
                for (std::size_t column = 0U; column < values.size(); ++column) {
                    const ScreenRect cell{table.columns[column].left, y,
                                          table.columns[column].width, row_height};
                    sf::Text label(values[column], font_, text_size);
                    label.setFillColor(color(palette.text));
                    const typography::HAlign align = column == 0U ? typography::HAlign::Center
                        : column == 1U ? typography::HAlign::Right : typography::HAlign::Left;
                    (void)typography::placeText(label,
                        {cell.left, cell.top, cell.width, cell.height}, align,
                        typography::VAlign::Center, 8.0F, row_baseline);
                    target_.draw(label);
                }
            }
        }
    }
    draw_button("Reset Stats", ScreenLayout::reset_stats_button(width, height),
                color(palette.tile_hidden), color(palette.accent), color(palette.text), 15U);
    draw_text("Press Esc to return", width * 0.5F, height - 52.0F,
              14U, color(palette.text), true);
}

void Renderer::draw_settings(const app::Controller& controller) {
    const sf::Vector2f size(controller.camera().viewport_width(), controller.window_height());
    const auto& palette = controller.themes().current();
    const services::Settings& settings = controller.settings();
    draw_text("Settings", size.x * 0.5F, 100.0F, 32U, color(palette.text), true);
    std::string theme_name = settings.theme;
    if (!theme_name.empty()) {
        theme_name.front() = static_cast<char>(std::toupper(
            static_cast<unsigned char>(theme_name.front())));
    }
    static const std::array<const char*, 3> size_names{"Small", "Medium", "Large"};
    const std::array<std::string, 5> labels{
        "Theme: " + theme_name,
        "Hold duration: " + std::to_string(settings.hold_duration_ms) + " ms",
        std::string("Animations: ") + (settings.animations ? "On" : "Off"),
        "Default zoom: " + zoom_label(settings.default_zoom),
        "Text size: " + std::to_string(settings.text_size_level) + ". " +
            size_names[std::clamp(settings.text_size_level - 1, 0, 2)]};
    for (std::size_t index = 0U; index < labels.size(); ++index) {
        const ScreenRect pill = ScreenLayout::settings_pill(size.x, size.y, index);
        const sf::Color fill = color(palette.surface);
        const sf::Color outline = color(palette.accent);
        if (index == 2U) {
            draw_button(labels[index], pill, fill, outline, color(palette.text), 17U);
            continue;
        }
        draw_button("", pill, fill, outline, color(palette.text), 17U);
        const ScreenRect decrease{pill.left + 7.0F, pill.top + 6.0F, 34.0F, pill.height - 12.0F};
        const ScreenRect increase{pill.left + pill.width - 41.0F,
                                  pill.top + 6.0F, 34.0F, pill.height - 12.0F};
        draw_button("<", decrease, color(palette.background), outline, color(palette.text), 17U);
        draw_button(">", increase, color(palette.background), outline, color(palette.text), 17U);
        draw_text(labels[index], pill.left + pill.width * 0.5F,
                  pill.top + pill.height * 0.5F, 17U, color(palette.text), true);
    }
    draw_button("Reset Stats", ScreenLayout::settings_reset_button(size.x, size.y),
                color(palette.tile_hidden), color(palette.accent), color(palette.text), 15U);
    const ScreenRect return_label = ScreenLayout::settings_return_label(size.x, size.y);
    draw_text("Press Esc to return", size.x * 0.5F,
              return_label.top + return_label.height * 0.5F, 14U,
              color(palette.text), true);
}

void Renderer::draw_mode_pill(const app::Controller& controller) {
    const auto& palette = controller.themes().current();
    const ScreenRect pill = ScreenLayout::mode_pill(controller.camera().viewport_width(),
                                                     controller.window_height());
    const float radius = pill.height * 0.5F;
    const float segment_width = pill.width * 0.5F;
    const float left_center = pill.left + segment_width * 0.5F;
    const float right_center = pill.left + segment_width * 1.5F;
    const float center_y = pill.top + radius;
    const bool flag_mode = controller.swapped_clicks();
    if (!mode_initialized_) {
        previous_flag_mode_ = flag_mode;
        mode_initialized_ = true;
    } else if (previous_flag_mode_ != flag_mode) {
        previous_flag_mode_ = flag_mode;
        mode_transition_clock_.restart();
    }
    float progress = controller.settings().animations
        ? std::clamp(mode_transition_clock_.getElapsedTime().asSeconds() / 0.18F, 0.0F, 1.0F)
        : 1.0F;
    progress = 1.0F - (1.0F - progress) * (1.0F - progress);
    const float from_x = flag_mode ? left_center : right_center;
    const float target_x = flag_mode ? right_center : left_center;
    const float active_x = from_x + (target_x - from_x) * progress;

    draw_round_rect(target_, pill, color(palette.surface), radius, 2.0F,
                    color(palette.accent));
    sf::Color shadow(0U, 0U, 0U, 28U);
    draw_round_rect(target_, {pill.left + 2.0F, pill.top + 2.0F,
        pill.width - 4.0F, pill.height - 4.0F}, sf::Color::Transparent,
        (pill.height - 4.0F) * 0.5F, 1.0F, shadow);
    const ScreenRect thumb{active_x - segment_width * 0.5F + 3.0F, pill.top + 3.0F,
                           segment_width - 6.0F, pill.height - 6.0F};
    sf::Color glow = color(palette.accent);
    glow.a = 70U;
    draw_round_rect(target_, {thumb.left - 2.0F, thumb.top - 2.0F,
                              thumb.width + 4.0F, thumb.height + 4.0F}, glow,
                    (thumb.height + 4.0F) * 0.5F);
    draw_round_rect(target_, thumb, color(palette.surface), thumb.height * 0.5F,
                    2.0F, color(palette.accent));

    const float icon_scale = std::min(segment_width, pill.height) / 54.0F;
    const float icon_y = center_y - 7.0F * icon_scale;
    const auto draw_mine = [&](float cx, sf::Color icon_color) {
        sf::CircleShape mine(7.0F * icon_scale);
        mine.setOrigin(7.0F * icon_scale, 7.0F * icon_scale);
        mine.setPosition(cx, icon_y);
        mine.setFillColor(icon_color);
        target_.draw(mine);
        sf::RectangleShape fuse({7.0F * icon_scale, 2.0F * icon_scale});
        fuse.setOrigin(0.0F, icon_scale);
        fuse.setPosition(cx + 4.0F * icon_scale, icon_y - 6.0F * icon_scale);
        fuse.setRotation(-35.0F);
        fuse.setFillColor(icon_color);
        target_.draw(fuse);
        sf::CircleShape spark(1.8F * icon_scale);
        spark.setOrigin(1.8F * icon_scale, 1.8F * icon_scale);
        spark.setPosition(cx + 11.0F * icon_scale, icon_y - 11.0F * icon_scale);
        spark.setFillColor(icon_color);
        target_.draw(spark);
        sf::CircleShape highlight(1.5F * icon_scale);
        highlight.setPosition(cx - 3.0F * icon_scale, icon_y - 3.0F * icon_scale);
        highlight.setFillColor(color(palette.background));
        target_.draw(highlight);
    };
    const auto draw_flag = [&](float cx, sf::Color icon_color) {
        sf::RectangleShape pole({2.5F * icon_scale, 22.0F * icon_scale});
        pole.setOrigin(1.0F * icon_scale, 8.0F * icon_scale);
        pole.setPosition(cx - 6.0F * icon_scale, icon_y);
        pole.setFillColor(icon_color);
        target_.draw(pole);
        sf::ConvexShape pennant(5U);
        pennant.setPoint(0U, {cx - 5.0F * icon_scale, icon_y - 8.0F * icon_scale});
        pennant.setPoint(1U, {cx + 5.0F * icon_scale, icon_y - 6.0F * icon_scale});
        pennant.setPoint(2U, {cx + 3.0F * icon_scale, icon_y - 2.0F * icon_scale});
        pennant.setPoint(3U, {cx + 9.0F * icon_scale, icon_y + 1.0F * icon_scale});
        pennant.setPoint(4U, {cx - 5.0F * icon_scale, icon_y + 2.0F * icon_scale});
        pennant.setFillColor(icon_color);
        target_.draw(pennant);
        sf::RectangleShape base({12.0F * icon_scale, 2.0F * icon_scale});
        base.setOrigin(6.0F * icon_scale, 0.0F);
        base.setPosition(cx - 6.0F * icon_scale, icon_y + 10.0F * icon_scale);
        base.setFillColor(icon_color);
        target_.draw(base);
    };
    const sf::Color active_icon = color(palette.accent);
    const sf::Color inactive_icon = color(palette.text);
    draw_mine(left_center, flag_mode ? inactive_icon : active_icon);
    draw_flag(right_center, flag_mode ? active_icon : inactive_icon);
    const float label_height = 14.0F * icon_scale;
    const float label_top = pill.top + pill.height - label_height - 3.0F * icon_scale;
    if (font_loaded_) {
        sf::Text rev("Reveal", font_, 11U);
        rev.setFillColor(flag_mode ? color(palette.text) : color(palette.accent));
        (void)typography::placeText(rev, {pill.left, label_top, segment_width, label_height},
                                    typography::HAlign::Center, typography::VAlign::Center);
        target_.draw(rev);

        sf::Text flg("Flag", font_, 11U);
        flg.setFillColor(flag_mode ? color(palette.accent) : color(palette.text));
        (void)typography::placeText(flg, {pill.left + segment_width, label_top, segment_width, label_height},
                                    typography::HAlign::Center, typography::VAlign::Center);
        target_.draw(flg);
    }
}

void Renderer::draw_hint_chips(const app::Controller& controller, bool in_game) {
    const float width = controller.camera().viewport_width();
    const float height = controller.window_height();
    const auto& palette = controller.themes().current();
    const auto darken = [](sf::Color value) {
        value.r = static_cast<sf::Uint8>(value.r * 0.72F);
        value.g = static_cast<sf::Uint8>(value.g * 0.72F);
        value.b = static_cast<sf::Uint8>(value.b * 0.72F);
        return value;
    };
    const auto measure = [this](const std::string& value, bool key) {
        const unsigned int size = std::max(10U, static_cast<unsigned int>(std::lround(
            11.0F * typography_scale_ * (key ? 1.0F : typography::script_font_size_multiplier))));
        sf::Text text(value, key && board_font_loaded_ ? board_font_ : font_, size);
        return text.getLocalBounds().width;
    };
    for (const HintChip& chip : ScreenLayout::hint_chips(width, height, in_game, measure)) {
        draw_round_rect(target_, chip.rect, color(palette.surface),
                        chip.rect.height * 0.5F, 1.0F, color(palette.accent));
        draw_round_rect(target_, chip.key_rect, darken(color(palette.surface)),
                        chip.key_rect.height * 0.5F);
        const unsigned int action_size = std::max(10U, static_cast<unsigned int>(std::lround(
            11.0F * typography_scale_ * typography::script_font_size_multiplier)));
        sf::Text action(chip.action, font_, action_size);
        action.setFillColor(color(palette.text));
        (void)typography::placeText(action,
            {chip.action_rect.left, chip.action_rect.top,
             chip.action_rect.width, chip.action_rect.height},
            typography::HAlign::Left, typography::VAlign::Center, 0.0F);
        const float shared_baseline = action.getPosition().y + static_cast<float>(action.getCharacterSize());
        const unsigned int key_size = std::max(10U, static_cast<unsigned int>(std::lround(
            11.0F * typography_scale_)));
        sf::Text key(chip.key, board_font_loaded_ ? board_font_ : font_, key_size);
        key.setStyle(sf::Text::Bold);
        key.setFillColor(color(palette.text));
        (void)typography::placeText(key,
            {chip.key_rect.left, chip.key_rect.top,
             chip.key_rect.width, chip.key_rect.height},
            typography::HAlign::Center, typography::VAlign::Center, 0.0F, shared_baseline);
        target_.draw(action);
        target_.draw(key);
    }
}

void Renderer::draw_overlays(const app::Controller& controller) {
    const auto& palette = controller.themes().current();
    const float width = controller.camera().viewport_width();
    const float height = controller.window_height();
    if (controller.custom_setup_open()) {
        sf::RectangleShape shade({width, height});
        shade.setFillColor(sf::Color(0U, 0U, 0U, 165U));
        target_.draw(shade);
        const float content_height = controller.camera().viewport_height();
        const ScreenRect panel_rect = ScreenLayout::custom_panel(width, content_height);
        draw_round_rect(target_, panel_rect, color(palette.surface), 22.0F,
                        2.0F, color(palette.accent));
        draw_text("Custom board", width * 0.5F, panel_rect.top + 36.0F,
                  typography::heading, color(palette.text), true);
        draw_button("X", ScreenLayout::custom_close(width, content_height),
                    color(palette.tile_hidden), color(palette.accent), color(palette.text), 15U);
        const std::array<std::string, 3> labels{"Columns", "Rows", "Mines"};
        const std::array<std::string, 3> values{controller.custom_columns_text(),
                                               controller.custom_rows_text(),
                                               controller.custom_mines_text()};
        const int columns = controller.settings().custom_columns;
        const int rows = controller.settings().custom_rows;
        const int mines = controller.settings().custom_mines;
        const int maximum = engine::custom_mine_limit(columns, rows);
        for (std::size_t i = 0U; i < labels.size(); ++i) {
            const ScreenRect field = ScreenLayout::custom_field(width, content_height, i);
            const ScreenRect label = ScreenLayout::custom_label(width, content_height, i);
            draw_text(labels[i], label.left, label.top + label.height * 0.5F,
                      typography::small_label, color(palette.text));
            const ScreenRect minus = ScreenLayout::custom_minus(width, content_height, i);
            const ScreenRect plus = ScreenLayout::custom_plus(width, content_height, i);
            draw_button("-", minus, color(palette.tile_hidden), color(palette.accent), color(palette.text), 17U);
            const sf::Color fill = controller.custom_field_focus() == static_cast<int>(i)
                                       ? color(palette.tile_revealed) : color(palette.background);
            draw_round_rect(target_, field, fill, 10.0F, 1.5F,
                            controller.custom_field_focus() == static_cast<int>(i)
                                ? color(palette.accent) : color(palette.surface));
            draw_text_compact(values[i], field.left + field.width * 0.5F,
                              field.top + field.height * 0.5F, typography::body,
                              color(palette.text), true);
            if (font_loaded_ && controller.custom_field_focus() == static_cast<int>(i) &&
                custom_caret_clock_.getElapsedTime().asMilliseconds() % 1000 < 520) {
                sf::Text measure(values[i], font_, static_cast<unsigned int>(
                    std::max(10.0F, static_cast<float>(typography::body) * typography_scale_ *
                              typography::script_font_size_multiplier)));
                const float caret_x = field.left + field.width * 0.5F +
                                      measure.getLocalBounds().width * 0.5F + 3.0F;
                sf::RectangleShape caret({1.5F, field.height * 0.52F});
                caret.setOrigin(0.0F, field.height * 0.26F);
                caret.setPosition(caret_x, field.top + field.height * 0.5F);
                caret.setFillColor(color(palette.text));
                target_.draw(caret);
            }
            draw_button("+", plus, color(palette.tile_hidden), color(palette.accent), color(palette.text), 17U);
            const std::string range = i == 0U ? "5-50" : i == 1U ? "5-30" : "1-" + std::to_string(maximum);
            draw_text_compact(range, plus.left + plus.width + 8.0F,
                              plus.top + plus.height * 0.5F, 12U, color(palette.text));
        }
        if (controller.custom_values_valid()) {
            draw_text_compact(custom_density_label(columns, rows, mines),
                              width * 0.5F, panel_rect.top + 286.0F,
                              typography::small_label, color(palette.text), true);
        } else {
            draw_text("Mines must be 1-" + std::to_string(maximum) +
                          "; columns 5-50, rows 5-30",
                          width * 0.5F, panel_rect.top + 286.0F, 16U,
                      color(palette.text), true);
        }
        if (!controller.custom_validation_message().empty()) {
            draw_text_compact(controller.custom_validation_message(), width * 0.5F,
                              panel_rect.top + 316.0F, 12U,
                              sf::Color(210U, 88U, 50U), true);
        }
        draw_button("Reset to default", ScreenLayout::custom_reset(width, content_height),
                    color(palette.tile_hidden), color(palette.accent), color(palette.text),
                    typography::small_label);
        sf::Color disabled(100U, 100U, 100U);
        draw_button("Start", ScreenLayout::custom_start(width, content_height),
                    controller.custom_values_valid() ? color(palette.accent) : disabled,
                    controller.custom_values_valid() ? color(palette.accent) : disabled,
                    controller.custom_values_valid() ? contrast_text(color(palette.accent))
                                                     : sf::Color(205U, 205U, 205U),
                    typography::button);
        return;
    }
    if (controller.reset_confirmation_open() || controller.difficulty_confirmation_open()) {
        sf::RectangleShape shade({width, height});
        shade.setFillColor(sf::Color(0U, 0U, 0U, 150U));
        target_.draw(shade);
        const float panel_width = std::max(280.0F, std::min(620.0F, width - 32.0F));
        const float panel_height = 210.0F;
        const ScreenRect panel_rect{(width - panel_width) * 0.5F,
                                    (height - panel_height) * 0.5F,
                                    panel_width, panel_height};
        draw_round_rect(target_, panel_rect, color(palette.surface),
                        20.0F, 2.0F, color(palette.accent));
        if (controller.reset_confirmation_open()) {
            draw_text("Reset all stats and top times? This cannot be undone.",
                      width * 0.5F, height * 0.5F - 28.0F, 17U, color(palette.text), true);
            draw_button("Cancel", ScreenLayout::reset_cancel_button(width, height),
                        color(palette.tile_hidden), color(palette.accent), color(palette.text));
            draw_button("Reset", ScreenLayout::reset_confirm_button(width, height),
                        color(palette.accent), color(palette.accent), color(palette.text));
        } else if (controller.pending_difficulty().has_value()) {
            const engine::Difficulty& difficulty = *controller.pending_difficulty();
            const std::string target = difficulty.name == "Custom"
                ? "Custom " + std::to_string(difficulty.columns) + "x" +
                    std::to_string(difficulty.rows) + ", " + std::to_string(difficulty.mines) + " mines"
                : difficulty.name;
            draw_text("Start a new game on " + target + "?", width * 0.5F,
                      height * 0.5F - 48.0F, 18U, color(palette.text), true);
            draw_text_compact("Current progress is saved and can be continued from that level's slot.",
                      width * 0.5F, height * 0.5F - 16.0F, 14U, color(palette.text), true);
            draw_button("Cancel", ScreenLayout::difficulty_cancel_button(width, height),
                        color(palette.tile_hidden), color(palette.accent), color(palette.text));
            draw_button("Start New Game", ScreenLayout::difficulty_confirm_button(width, height),
                        color(palette.accent), color(palette.accent), color(palette.text), 12U);
        }
    }
    if (controller.difficulty_dropdown_open()) {
        const bool in_game = controller.screen() == app::Screen::Game;
        const unsigned int item_size = std::max(14U, static_cast<unsigned int>(std::lround(
            static_cast<float>(typography::dropdown_item) * typography_scale_ *
            typography::script_font_size_multiplier)));
        float measured_width = 0.0F;
        if (font_loaded_) {
            for (const engine::Difficulty& difficulty : engine::difficulty_presets()) {
                sf::Text item(difficulty_label(difficulty), font_, item_size);
                measured_width = std::max(measured_width, item.getLocalBounds().width);
            }
        }
        const float row_height = font_loaded_
            ? std::max(36.0F, typography::textLineMetrics(font_, item_size).ascent +
                              typography::textLineMetrics(font_, item_size).descent + 12.0F)
            : 36.0F;
        const auto layout = ScreenLayout::dropdown_layout(width, height, in_game,
            std::max(350.0F, measured_width), row_height,
            !in_game && controller.has_save());
        draw_round_rect(target_, {layout.container.left + 2.0F, layout.container.top + 3.0F,
            layout.container.width, layout.container.height}, sf::Color(0U, 0U, 0U, 60U), 12.0F);
        sf::Color opaque_surface = color(palette.surface);
        opaque_surface.a = 255U;
        draw_round_rect(target_, layout.container, opaque_surface, 12.0F,
                        1.5F, color(palette.accent));
        bool any_hovered = false;
        for (const ScreenRect& item : layout.items) {
            if (item.contains(cursor_x_, cursor_y_)) {
                any_hovered = true;
                break;
            }
        }
        for (std::size_t index = 0U; index < engine::difficulty_presets().size(); ++index) {
            const ScreenRect item = layout.items[index];
            const bool selected = index == controller.dropdown_difficulty_index();
            const bool hovered = item.contains(cursor_x_, cursor_y_);
            const bool active = any_hovered ? hovered : selected;
            if (active) {
                draw_round_rect(target_, {item.left + 2.0F, item.top + 2.0F,
                    item.width - 4.0F, item.height - 4.0F}, color(palette.accent), 8.0F);
            }
            if (font_loaded_) {
                sf::Text label(difficulty_label(engine::difficulty_presets()[index]), font_, item_size);
                label.setFillColor(active ? contrast_text(color(palette.accent)) : color(palette.text));
                (void)typography::placeText(label,
                    {item.left, item.top, item.width, item.height},
                    typography::HAlign::Left, typography::VAlign::Center, 8.0F);
                target_.draw(label);
            }
        }
    }
}

void Renderer::draw_button(const std::string& label, ScreenRect rect, sf::Color fill,
                           sf::Color outline, sf::Color text, unsigned int size) {
    const bool hovered = rect.contains(cursor_x_, cursor_y_);
    if (hovered) {
        const auto brighten = [](sf::Uint8 channel) {
            return static_cast<sf::Uint8>(std::min(255, static_cast<int>(channel) + 16));
        };
        fill.r = brighten(fill.r);
        fill.g = brighten(fill.g);
        fill.b = brighten(fill.b);
    }
    if (hovered && left_button_down_) {
        rect.width *= 0.97F;
        rect.height *= 0.97F;
        rect.left += (1.0F - 0.97F) * (rect.width / 0.97F) * 0.5F;
        rect.top += (1.0F - 0.97F) * (rect.height / 0.97F) * 0.5F;
    }
    draw_round_rect(target_, rect, fill, std::min(rect.width, rect.height) * 0.5F,
                    1.0F, outline);
    if (!font_loaded_) return;
    const float scale = std::clamp(static_cast<float>(target_.getSize().x) / 1024.0F, 0.65F, 1.4F);
    const unsigned int scaled_size = std::max(10U, static_cast<unsigned int>(std::lround(
        static_cast<float>(size) * scale * typography_scale_ * typography::script_font_size_multiplier)));
    sf::Text text_obj(label, font_, scaled_size);
    text_obj.setFillColor(text);
    (void)typography::placeText(text_obj, {rect.left, rect.top, rect.width, rect.height},
                                typography::HAlign::Center, typography::VAlign::Center);
    target_.draw(text_obj);
}

void Renderer::draw_difficulty_combo(const std::string& label, ScreenRect rect,
                                     bool open, sf::Color fill, sf::Color outline,
                                     sf::Color text_color, unsigned int size,
                                     bool animations) {
    draw_round_rect(target_, rect, fill, std::min(rect.width, rect.height) * 0.45F,
                    1.0F, outline);
    if (font_loaded_) {
        const unsigned int scaled_size = std::max(10U, static_cast<unsigned int>(
            std::lround(static_cast<float>(size) * typography_scale_ *
                        typography::script_font_size_multiplier)));
        std::string visible = label;
        sf::Text measured(visible, font_, scaled_size);
        const float available = std::max(0.0F, rect.width - 42.0F);
        while (measured.getLocalBounds().width > available && !visible.empty()) {
            visible.pop_back();
            measured.setString(visible.empty() ? std::string{} : visible + "...");
        }
        measured.setFillColor(text_color);
        (void)typography::placeText(measured,
            {rect.left, rect.top, rect.width - 28.0F, rect.height},
            typography::HAlign::Left, typography::VAlign::Center, 12.0F);
        target_.draw(measured);
    }
    if (open != previous_dropdown_open_) {
        previous_dropdown_open_ = open;
        chevron_clock_.restart();
    }
    const float cx = rect.left + rect.width - 16.0F;
    const float cy = rect.top + rect.height * 0.5F;
    float progress = 1.0F;
    if (animations) {
        progress = std::min(1.0F, chevron_clock_.getElapsedTime().asSeconds() / 0.16F);
    }
    // direction: +1.0F points down (closed), -1.0F points up (open)
    const float direction = open ? (1.0F - 2.0F * progress) : (-1.0F + 2.0F * progress);
    sf::ConvexShape chevron(6U);
    chevron.setPoint(0U, {cx - 5.0F, cy - 2.0F * direction});
    chevron.setPoint(1U, {cx, cy + 3.0F * direction});
    chevron.setPoint(2U, {cx + 5.0F, cy - 2.0F * direction});
    chevron.setPoint(3U, {cx + 5.0F, cy - 3.8F * direction});
    chevron.setPoint(4U, {cx, cy + 1.2F * direction});
    chevron.setPoint(5U, {cx - 5.0F, cy - 3.8F * direction});
    chevron.setFillColor(text_color);
    target_.draw(chevron);
}

void Renderer::draw_text(const std::string& text,
                         float x,
                         float y,
                         unsigned int size,
                         sf::Color text_color,
                         bool centered) {
    if (!font_loaded_) {
        return;
    }
    const unsigned int scaled_size = std::max(18U, static_cast<unsigned int>(
        std::lround(static_cast<float>(size) * typography_scale_ *
                    typography::script_font_size_multiplier)));
    sf::Text label(text, font_, scaled_size);
    label.setFillColor(text_color);
    const auto metrics = typography::textLineMetrics(font_, scaled_size);
    const float line_height = metrics.ascent + metrics.descent;
    const sf::FloatRect box(centered ? x - 4096.0F : x,
                            y - line_height * 0.5F,
                            centered ? 8192.0F : std::max(0.0F, target_.getSize().x - x),
                            line_height);
    (void)typography::placeText(label, box,
        centered ? typography::HAlign::Center : typography::HAlign::Left,
        typography::VAlign::Center);
    target_.draw(label);
}

void Renderer::draw_text_compact(const std::string& text,
                                 float x,
                                 float y,
                                 unsigned int size,
                                 sf::Color text_color,
                                 bool centered) {
    if (!font_loaded_) return;
    const unsigned int scaled_size = std::max(10U, static_cast<unsigned int>(
        std::lround(static_cast<float>(size) * typography_scale_ *
                    typography::script_font_size_multiplier)));
    sf::Text label(text, font_, scaled_size);
    label.setFillColor(text_color);
    const auto metrics = typography::textLineMetrics(font_, scaled_size);
    const float line_height = metrics.ascent + metrics.descent;
    const sf::FloatRect box(centered ? x - 4096.0F : x,
                            y - line_height * 0.5F,
                            centered ? 8192.0F : std::max(0.0F, target_.getSize().x - x),
                            line_height);
    (void)typography::placeText(label, box,
        centered ? typography::HAlign::Center : typography::HAlign::Left,
        typography::VAlign::Center);
    target_.draw(label);
}

void Renderer::draw_text_right(const std::string& text,
                               float x,
                               float y,
                               unsigned int size,
                               sf::Color text_color) {
    if (!font_loaded_) return;
    const unsigned int scaled_size = std::max(10U, static_cast<unsigned int>(
        std::lround(static_cast<float>(size) * typography_scale_ *
                    typography::script_font_size_multiplier)));
    sf::Text label(text, font_, scaled_size);
    label.setFillColor(text_color);
    const auto metrics = typography::textLineMetrics(font_, scaled_size);
    const float line_height = metrics.ascent + metrics.descent;
    (void)typography::placeText(label,
        sf::FloatRect(0.0F, y - line_height * 0.5F, x, line_height),
        typography::HAlign::Right, typography::VAlign::Center);
    target_.draw(label);
}

void Renderer::draw_board_digit(const std::string& text, float x, float y,
                                unsigned int size, sf::Color text_color) {
    if (!board_font_loaded_) return;
    const unsigned int scaled_size = std::max(10U, static_cast<unsigned int>(
        std::lround(static_cast<float>(size) * typography_scale_)));
    sf::Text label(text, board_font_, scaled_size);
    label.setStyle(sf::Text::Bold);
    label.setFillColor(text_color);
    const auto metrics = typography::textLineMetrics(board_font_, scaled_size);
    const float line_height = metrics.ascent + metrics.descent;
    (void)typography::placeText(label,
        sf::FloatRect(x - 32.0F, y - line_height * 0.5F, 64.0F, line_height),
        typography::HAlign::Center, typography::VAlign::Center);
    target_.draw(label);
}

}  // namespace gui
