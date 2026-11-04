#include "app/controller.hpp"

#if defined(MINESWEEPER_HAS_SFML)

#include "gui/renderer.hpp"

#include <SFML/Graphics.hpp>

#include <chrono>
#include <string>

namespace {

std::uint64_t now_ms(const sf::Clock& clock) {
    return static_cast<std::uint64_t>(clock.getElapsedTime().asMilliseconds());
}

gui::Key key_from_sfml(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Add || key == sf::Keyboard::Equal) {
        return gui::Key::Plus;
    }
    if (key == sf::Keyboard::Subtract || key == sf::Keyboard::Hyphen) {
        return gui::Key::Minus;
    }
    if (key == sf::Keyboard::V) {
        return gui::Key::ToggleDropdown;
    }
    if (key == sf::Keyboard::H) {
        return gui::Key::Hint;
    }
    if (key == sf::Keyboard::N) {
        return gui::Key::NewGame;
    }
    if (key == sf::Keyboard::Num0 || key == sf::Keyboard::Numpad0) {
        return gui::Key::Fit;
    }
    if (key == sf::Keyboard::T) {
        return gui::Key::ThemeNext;
    }
    if (key == sf::Keyboard::A) {
        return gui::Key::ToggleAnimations;
    }
    if (key == sf::Keyboard::RBracket) {
        return gui::Key::HoldIncrease;
    }
    if (key == sf::Keyboard::LBracket) {
        return gui::Key::HoldDecrease;
    }
    if (key == sf::Keyboard::Period) {
        return gui::Key::DefaultZoomIncrease;
    }
    if (key == sf::Keyboard::Comma) {
        return gui::Key::DefaultZoomDecrease;
    }
    if (key == sf::Keyboard::X) {
        return gui::Key::ToggleClickMode;
    }
    if (key == sf::Keyboard::Up) {
        return gui::Key::Up;
    }
    if (key == sf::Keyboard::Down) {
        return gui::Key::Down;
    }
    if (key == sf::Keyboard::Left) {
        return gui::Key::Left;
    }
    if (key == sf::Keyboard::Right) {
        return gui::Key::Right;
    }
    if (key == sf::Keyboard::Return) {
        return gui::Key::Enter;
    }
    if (key == sf::Keyboard::BackSpace) {
        return gui::Key::Backspace;
    }
    if (key == sf::Keyboard::Tab) {
        return gui::Key::Tab;
    }
    if (key == sf::Keyboard::Escape) {
        return gui::Key::Escape;
    }
    if (key == sf::Keyboard::Space) {
        return gui::Key::Space;
    }
    return gui::Key::Unknown;
}

gui::MouseButton mouse_button(sf::Mouse::Button button) {
    if (button == sf::Mouse::Right) {
        return gui::MouseButton::Right;
    }
    if (button == sf::Mouse::Middle) {
        return gui::MouseButton::Middle;
    }
    return gui::MouseButton::Left;
}

}  // namespace

int main(int argc, char** argv) {
    const bool smoke_test = argc > 1 && std::string(argv[1]) == "--smoke-test";
    if (smoke_test) {
        app::Controller controller;
        return gui::Renderer::render_smoke_frame(controller) ? 0 : 1;
    }
    sf::RenderWindow window(sf::VideoMode(1024U, 720U), "Minesweeper",
                            sf::Style::Default);
    window.setVerticalSyncEnabled(true);
    app::Controller controller;
    controller.resize(1024.0F, 720.0F);
    gui::Renderer renderer(window);
    sf::Clock clock;

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                controller.set_window_active(false);
                window.close();
            } else if (event.type == sf::Event::Resized) {
                controller.resize(static_cast<float>(event.size.width),
                                  static_cast<float>(event.size.height));
                window.setView(sf::View(sf::FloatRect(0.0F, 0.0F,
                                                       static_cast<float>(event.size.width),
                                                       static_cast<float>(event.size.height))));
            } else if (event.type == sf::Event::LostFocus) {
                controller.set_window_active(false);
            } else if (event.type == sf::Event::GainedFocus) {
                controller.set_window_active(true);
            } else if (event.type == sf::Event::MouseButtonPressed ||
                       event.type == sf::Event::MouseButtonReleased) {
                controller.handle(gui::InputEvent{
                    event.type == sf::Event::MouseButtonPressed
                        ? gui::InputEventType::MousePressed
                        : gui::InputEventType::MouseReleased,
                    mouse_button(event.mouseButton.button), gui::Key::Unknown,
                    static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y),
                    0.0F, now_ms(clock)});
            } else if (event.type == sf::Event::MouseMoved) {
                controller.handle(gui::InputEvent{
                    gui::InputEventType::MouseMoved, gui::MouseButton::Left, gui::Key::Unknown,
                    static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y),
                    0.0F, now_ms(clock)});
            } else if (event.type == sf::Event::MouseWheelScrolled) {
                controller.handle(gui::InputEvent{
                    gui::InputEventType::MouseWheel, gui::MouseButton::Left, gui::Key::Unknown,
                    static_cast<float>(event.mouseWheelScroll.x), static_cast<float>(event.mouseWheelScroll.y),
                    event.mouseWheelScroll.delta, now_ms(clock)});
            } else if (event.type == sf::Event::TextEntered) {
                gui::InputEvent text_event;
                text_event.type = gui::InputEventType::TextEntered;
                text_event.character = static_cast<char32_t>(event.text.unicode);
                text_event.timestamp_ms = now_ms(clock);
                controller.handle(text_event);
            } else if (event.type == sf::Event::KeyPressed || event.type == sf::Event::KeyReleased) {
                controller.handle(gui::InputEvent{
                    event.type == sf::Event::KeyPressed
                        ? gui::InputEventType::KeyPressed
                        : gui::InputEventType::KeyReleased,
                    gui::MouseButton::Left, key_from_sfml(event.key.code), 0.0F, 0.0F,
                    0.0F, now_ms(clock)});
            }
        }
        controller.tick();
        renderer.draw(controller);
        window.display();
    }
    return 0;
}

#else

#include <iostream>
#include <iomanip>
#include <string>

namespace {

void print_terminal(const app::Controller& controller) {
    const engine::Game* game = controller.game();
    if (game == nullptr) {
        std::cout << "Home: type n to start a new Easy game, or q to quit.\n";
        return;
    }
    const engine::Board& board = game->board();
    std::cout << "\nCell numbers (use one with r or f; rows are shown top to bottom):\n";
    for (int row = 0; row < board.rows(); ++row) {
        for (int column = 0; column < board.columns(); ++column) {
            std::cout << std::setw(2) << board.index(row, column) << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "\nBoard (# hidden, F flagged):\n";
    for (int row = 0; row < game->board().rows(); ++row) {
        for (int column = 0; column < game->board().columns(); ++column) {
            const engine::Cell& cell = game->board().cell(game->board().index(row, column));
            if (cell.flagged) {
                std::cout << " F ";
            } else if (!cell.revealed) {
                std::cout << " # ";
            } else if (cell.mine) {
                std::cout << " * ";
            } else {
                std::cout << ' ' << static_cast<int>(cell.adjacent_mines) << ' ';
            }
        }
        std::cout << '\n';
    }
    std::cout << "Mines remaining: " << game->remaining_mines() << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--smoke-test") {
        return 0;
    }
    app::Controller controller;
    std::cout << "SFML was not found; using the offline terminal interface.\n";
    std::cout << "Commands: n = new game, r <cell number> = reveal, f <cell number> = flag, q = quit.\n";
    print_terminal(controller);
    std::string command;
    while (true) {
        std::cout << "Command> " << std::flush;
        if (!(std::cin >> command) || command == "q") {
            break;
        }
        if (command == "n") {
            controller.new_game(engine::difficulty_by_name("Easy"), 1U);
        } else if (command == "r" || command == "f") {
            int index = -1;
            if (!(std::cin >> index)) {
                std::cout << "Please enter a numeric cell number.\n";
                if (std::cin.eof()) {
                    break;
                }
                std::cin.clear();
                std::string invalid_input;
                std::cin >> invalid_input;
                continue;
            }
            if (controller.game() != nullptr) {
                const engine::Board& board = controller.game()->board();
                if (index < 0 || index >= static_cast<int>(board.cell_count())) {
                    std::cout << "Cell number must be between 0 and " << board.cell_count() - 1 << ".\n";
                } else if (command == "r") {
                    (void)controller.game()->reveal(index);
                } else {
                    (void)controller.game()->toggle_flag(index);
                }
            } else {
                std::cout << "Start a game first by typing n.\n";
            }
        } else {
            std::cout << "Unknown command. Use n, r <cell number>, f <cell number>, or q.\n";
        }
        print_terminal(controller);
    }
    std::cout << "Goodbye.\n";
    return 0;
}

#endif
