#include "services/settings.hpp"
#include "engine/custom_difficulty.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace services {

void SettingsStore::set_hold_duration_ms(int milliseconds) noexcept {
    settings_.hold_duration_ms = std::clamp(milliseconds, 150, 800);
}

void SettingsStore::set_default_zoom(double zoom) noexcept {
    settings_.default_zoom = std::clamp(zoom, 0.5, 3.0);
}

void SettingsStore::set_text_size_level(int level) noexcept {
    settings_.text_size_level = std::clamp(level, 1, 3);
    settings_.large_text = settings_.text_size_level == 3;
}

void SettingsStore::set_custom_board(int columns, int rows, int mines) noexcept {
    settings_.custom_columns = std::clamp(columns, 5, 50);
    settings_.custom_rows = std::clamp(rows, 5, 30);
    const int maximum = engine::custom_mine_limit(settings_.custom_columns, settings_.custom_rows);
    settings_.custom_mines = std::clamp(mines, 1, maximum);
}

bool SettingsStore::save(const std::string& path) const {
    std::ofstream output(path, std::ios::trunc);
    if (!output) {
        return false;
    }
    output << "theme=" << settings_.theme << '\n'
           << "hold_duration_ms=" << settings_.hold_duration_ms << '\n'
           << "animations=" << (settings_.animations ? 1 : 0) << '\n'
           << "default_zoom=" << settings_.default_zoom << '\n'
           << "swapped_clicks=" << (settings_.swapped_clicks ? 1 : 0) << '\n';
    output << "large_text=" << (settings_.text_size_level == 3 ? 1 : 0) << '\n'
           << "text_size_level=" << settings_.text_size_level << '\n';
    output << "custom_columns=" << settings_.custom_columns << '\n'
           << "custom_rows=" << settings_.custom_rows << '\n'
           << "custom_mines=" << settings_.custom_mines << '\n';
    return static_cast<bool>(output);
}

bool SettingsStore::load(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    Settings loaded;
    std::string line;
    while (std::getline(input, line)) {
        const std::size_t separator = line.find('=');
        if (separator == std::string::npos) {
            return false;
        }
        const std::string key = line.substr(0U, separator);
        const std::string value = line.substr(separator + 1U);
        std::istringstream parser(value);
        if (key == "theme") {
            loaded.theme = value;
        } else if (key == "difficulty" || key == "last_difficulty") {
            // Older builds stored the active level in preferences; current game slots own it.
        } else if (key == "hold_duration_ms") {
            if (!(parser >> loaded.hold_duration_ms)) {
                return false;
            }
        } else if (key == "animations") {
            int flag = 0;
            if (!(parser >> flag) || (flag != 0 && flag != 1)) {
                return false;
            }
            loaded.animations = flag != 0;
        } else if (key == "default_zoom") {
            if (!(parser >> loaded.default_zoom)) {
                return false;
            }
        } else if (key == "colour_blind_numbers") {
            // Legacy preference is intentionally ignored.
        } else if (key == "swapped_clicks") {
            int flag = 0;
            if (!(parser >> flag) || (flag != 0 && flag != 1)) {
                return false;
            }
            loaded.swapped_clicks = flag != 0;
        } else if (key == "large_text") {
            int flag = 0;
            if (!(parser >> flag) || (flag != 0 && flag != 1)) {
                return false;
            }
            loaded.large_text = flag != 0;
            loaded.text_size_level = flag != 0 ? 3 : 2;
        } else if (key == "text_size_level") {
            if (!(parser >> loaded.text_size_level)) return false;
        } else if (key == "custom_columns") {
            if (!(parser >> loaded.custom_columns)) return false;
        } else if (key == "custom_rows") {
            if (!(parser >> loaded.custom_rows)) return false;
        } else if (key == "custom_mines") {
            if (!(parser >> loaded.custom_mines)) return false;
        } else {
            return false;
        }
    }
    settings_ = loaded;
    validate();
    return !input.bad();
}

void SettingsStore::validate() noexcept {
    settings_.hold_duration_ms = std::clamp(settings_.hold_duration_ms, 150, 800);
    settings_.default_zoom = std::clamp(settings_.default_zoom, 0.5, 3.0);
    settings_.text_size_level = std::clamp(settings_.text_size_level, 1, 3);
    settings_.large_text = settings_.text_size_level == 3;
    settings_.custom_columns = std::clamp(settings_.custom_columns, 5, 50);
    settings_.custom_rows = std::clamp(settings_.custom_rows, 5, 30);
    const int custom_limit = engine::custom_mine_limit(settings_.custom_columns, settings_.custom_rows);
    settings_.custom_mines = std::clamp(settings_.custom_mines, 1, custom_limit);
    if (settings_.theme.empty()) {
        settings_.theme = "light";
    }
}

}  // namespace services
