#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace services {

struct Settings {
    std::string theme = "light";
    int hold_duration_ms = 400;
    bool animations = true;
    double default_zoom = 1.0;
    bool swapped_clicks = false;
    bool large_text = true;
    int text_size_level = 3;
    int custom_columns = 10;
    int custom_rows = 10;
    int custom_mines = 15;
};

/**
 * Purpose: own validated user preferences that are shared by GUI and services.
 * Invariants: hold duration is 150..800 ms and default zoom is 0.5..3.0;
 * settings remain valid after load or reset.
 * Public complexity: getters/setters/reset are O(1), save/load are O(1) time
 * and space, excluding file I/O.
 * Syllabus unit: Unit 6 (key/value service boundary).
 */
class SettingsStore {
public:
    SettingsStore() = default;
    explicit SettingsStore(Settings settings) : settings_(std::move(settings)) { validate(); }

    [[nodiscard]] const Settings& get() const noexcept { return settings_; }
    void set_theme(std::string theme) { settings_.theme = std::move(theme); }
    void set_hold_duration_ms(int milliseconds) noexcept;
    void set_animations(bool enabled) noexcept { settings_.animations = enabled; }
    void set_default_zoom(double zoom) noexcept;
    void set_swapped_clicks(bool enabled) noexcept { settings_.swapped_clicks = enabled; }
    void set_large_text(bool enabled) noexcept { set_text_size_level(enabled ? 3 : 2); }
    void set_text_size_level(int level) noexcept;
    void set_custom_board(int columns, int rows, int mines) noexcept;
    void reset() noexcept { settings_ = Settings{}; }
    [[nodiscard]] bool save(const std::string& path) const;
    [[nodiscard]] bool load(const std::string& path);

private:
    Settings settings_;
    void validate() noexcept;
};

}  // namespace services
