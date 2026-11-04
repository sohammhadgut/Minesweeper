#pragma once

#include <algorithm>
#include <cmath>

namespace gui {

struct Vec2f {
    float x = 0.0F;
    float y = 0.0F;
};

struct RectI {
    int left = 0;
    int top = 0;
    int right = -1;
    int bottom = -1;
};

/**
 * Purpose: map board cells to screen coordinates with zoom, free pan, clamping,
 * fit-to-screen, and visible-tile culling.
 * Invariants: zoom is positive, pan is clamped so the board cannot disappear
 * beyond the viewport, and visible ranges stay inside board dimensions.
 * Public complexity: coordinate conversion, pan, zoom, clamp, and cell
 * rectangles are O(1); visible_range is O(1); storage is O(1).
 * Syllabus units: Units 2 and 6 (coordinate arithmetic and culling).
 */
class Camera {
public:
    Camera(int rows, int columns, float tile_size = 32.0F, float viewport_width = 800.0F,
           float viewport_height = 600.0F);

    void set_board_size(int rows, int columns) noexcept;
    void set_viewport(float width, float height) noexcept;
    void set_tile_size(float tile_size) noexcept;
    void pan(float delta_x, float delta_y) noexcept;
    void zoom_at(float factor, Vec2f screen_anchor) noexcept;
    void fit_to_screen() noexcept;
    void clamp() noexcept;

    [[nodiscard]] Vec2f world_to_screen(float world_x, float world_y) const noexcept;
    [[nodiscard]] Vec2f screen_to_world(Vec2f screen) const noexcept;
    [[nodiscard]] int cell_at(Vec2f screen) const noexcept;
    [[nodiscard]] RectI visible_range() const noexcept;
    [[nodiscard]] RectI cell_rect(int row, int column) const noexcept;
    [[nodiscard]] bool cell_visible(int row, int column) const noexcept;

    [[nodiscard]] int rows() const noexcept { return rows_; }
    [[nodiscard]] int columns() const noexcept { return columns_; }
    [[nodiscard]] float zoom() const noexcept { return zoom_; }
    [[nodiscard]] float tile_size() const noexcept { return tile_size_; }
    [[nodiscard]] Vec2f pan_offset() const noexcept { return pan_; }
    [[nodiscard]] float viewport_width() const noexcept { return viewport_width_; }
    [[nodiscard]] float viewport_height() const noexcept { return viewport_height_; }

private:
    int rows_;
    int columns_;
    float tile_size_;
    float viewport_width_;
    float viewport_height_;
    float zoom_ = 1.0F;
    Vec2f pan_{};
};

}  // namespace gui
