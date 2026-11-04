#include "gui/camera.hpp"

namespace gui {

Camera::Camera(int rows, int columns, float tile_size, float viewport_width, float viewport_height)
    : rows_(rows), columns_(columns), tile_size_(tile_size),
      viewport_width_(viewport_width), viewport_height_(viewport_height) {
    fit_to_screen();
}

void Camera::set_board_size(int rows, int columns) noexcept {
    rows_ = std::max(0, rows);
    columns_ = std::max(0, columns);
    clamp();
}

void Camera::set_viewport(float width, float height) noexcept {
    viewport_width_ = std::max(1.0F, width);
    viewport_height_ = std::max(1.0F, height);
    clamp();
}

void Camera::set_tile_size(float tile_size) noexcept {
    tile_size_ = std::max(1.0F, tile_size);
    clamp();
}

void Camera::pan(float delta_x, float delta_y) noexcept {
    pan_.x += delta_x;
    pan_.y += delta_y;
    clamp();
}

void Camera::zoom_at(float factor, Vec2f screen_anchor) noexcept {
    if (factor <= 0.0F) {
        return;
    }
    const Vec2f world_before = screen_to_world(screen_anchor);
    zoom_ = std::clamp(zoom_ * factor, 0.25F, 4.0F);
    pan_.x = screen_anchor.x - world_before.x * tile_size_ * zoom_;
    pan_.y = screen_anchor.y - world_before.y * tile_size_ * zoom_;
    clamp();
}

void Camera::fit_to_screen() noexcept {
    const float board_width = static_cast<float>(columns_) * tile_size_;
    const float board_height = static_cast<float>(rows_) * tile_size_;
    if (board_width <= 0.0F || board_height <= 0.0F) {
        zoom_ = 1.0F;
        pan_ = {};
        return;
    }
    zoom_ = std::min(viewport_width_ / board_width, viewport_height_ / board_height);
    zoom_ = std::clamp(zoom_, 0.25F, 4.0F);
    pan_.x = (viewport_width_ - board_width * zoom_) * 0.5F;
    pan_.y = (viewport_height_ - board_height * zoom_) * 0.5F;
    clamp();
}

void Camera::clamp() noexcept {
    const float board_width = static_cast<float>(columns_) * tile_size_ * zoom_;
    const float board_height = static_cast<float>(rows_) * tile_size_ * zoom_;
    if (board_width <= viewport_width_) {
        pan_.x = (viewport_width_ - board_width) * 0.5F;
    } else {
        pan_.x = std::clamp(pan_.x, viewport_width_ - board_width, 0.0F);
    }
    if (board_height <= viewport_height_) {
        pan_.y = (viewport_height_ - board_height) * 0.5F;
    } else {
        pan_.y = std::clamp(pan_.y, viewport_height_ - board_height, 0.0F);
    }
}

Vec2f Camera::world_to_screen(float world_x, float world_y) const noexcept {
    return {pan_.x + world_x * tile_size_ * zoom_, pan_.y + world_y * tile_size_ * zoom_};
}

Vec2f Camera::screen_to_world(Vec2f screen) const noexcept {
    const float scale = tile_size_ * zoom_;
    return {(screen.x - pan_.x) / scale, (screen.y - pan_.y) / scale};
}

int Camera::cell_at(Vec2f screen) const noexcept {
    const Vec2f world = screen_to_world(screen);
    const int column = static_cast<int>(std::floor(world.x));
    const int row = static_cast<int>(std::floor(world.y));
    if (row < 0 || row >= rows_ || column < 0 || column >= columns_) {
        return -1;
    }
    return row * columns_ + column;
}

RectI Camera::visible_range() const noexcept {
    if (rows_ <= 0 || columns_ <= 0) {
        return {};
    }
    const int first = cell_at({0.0F, 0.0F});
    const int last = cell_at({viewport_width_ - 0.001F, viewport_height_ - 0.001F});
    const int first_row = first < 0 ? 0 : first / columns_;
    const int first_column = first < 0 ? 0 : first % columns_;
    const int last_row = last < 0 ? rows_ - 1 : last / columns_;
    const int last_column = last < 0 ? columns_ - 1 : last % columns_;
    return {std::clamp(first_column, 0, columns_ - 1), std::clamp(first_row, 0, rows_ - 1),
            std::clamp(last_column, 0, columns_ - 1), std::clamp(last_row, 0, rows_ - 1)};
}

RectI Camera::cell_rect(int row, int column) const noexcept {
    const Vec2f top_left = world_to_screen(static_cast<float>(column), static_cast<float>(row));
    const float size = tile_size_ * zoom_;
    return {static_cast<int>(std::floor(top_left.x)), static_cast<int>(std::floor(top_left.y)),
            static_cast<int>(std::ceil(top_left.x + size)) - 1,
            static_cast<int>(std::ceil(top_left.y + size)) - 1};
}

bool Camera::cell_visible(int row, int column) const noexcept {
    const RectI range = visible_range();
    return row >= range.top && row <= range.bottom && column >= range.left && column <= range.right;
}

}  // namespace gui
