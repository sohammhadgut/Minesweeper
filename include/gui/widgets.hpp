#pragma once

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <vector>

#include "gui/screens.hpp"

#if defined(MINESWEEPER_HAS_SFML)
#include <SFML/Graphics/Shape.hpp>
#endif

namespace gui {

struct Point2 {
    float x = 0.0F;
    float y = 0.0F;
};

struct RoundedRectGeometry {
    float width = 0.0F;
    float height = 0.0F;
    float radius = 0.0F;
    std::vector<Point2> points;
};

struct TableLayout {
    std::vector<ScreenRect> columns;
    float row_height = 0.0F;
    float total_width = 0.0F;
    float column_gutter = 0.0F;
    bool text_fits = true;
};

[[nodiscard]] inline TableLayout build_table_layout(
    float left, float available_width,
    const std::vector<std::vector<float>>& measured_content_widths,
    float horizontal_padding, float min_gutter,
    float line_box_height, float vertical_padding) {
    TableLayout layout;
    if (measured_content_widths.empty()) return layout;
    const std::size_t column_count = measured_content_widths.size();
    layout.column_gutter = column_count > 1U ? min_gutter : 0.0F;
    const float gutters = layout.column_gutter * static_cast<float>(column_count - 1U);
    const float usable = std::max(0.0F, available_width - gutters);
    std::vector<float> widths;
    widths.reserve(column_count);
    float sum = 0.0F;
    for (const auto& content : measured_content_widths) {
        const float widest = content.empty() ? 0.0F :
            *std::max_element(content.begin(), content.end());
        const float width = widest + horizontal_padding * 2.0F;
        widths.push_back(width);
        sum += width;
    }
    const float scale = sum > usable && sum > 0.0F ? usable / sum : 1.0F;
    const float extra_per_column = sum < usable && column_count > 0U
        ? (usable - sum) / static_cast<float>(column_count) : 0.0F;
    float x = left;
    for (float width : widths) {
        const float scaled = width * scale + extra_per_column;
        layout.columns.push_back({x, 0.0F, scaled, 0.0F});
        if (scale < 1.0F && scaled < width) layout.text_fits = false;
        x += scaled + layout.column_gutter;
    }
    layout.total_width = x - left - layout.column_gutter;
    layout.row_height = std::max(1.0F, line_box_height + vertical_padding * 2.0F);
    return layout;
}

[[nodiscard]] inline RoundedRectGeometry rounded_rect_geometry(float width, float height,
                                                                float radius,
                                                                unsigned int segments = 8U) {
    RoundedRectGeometry geometry;
    geometry.width = std::max(0.0F, width);
    geometry.height = std::max(0.0F, height);
    geometry.radius = std::clamp(radius, 0.0F,
                                  std::min(geometry.width, geometry.height) * 0.5F);
    if (geometry.width == 0.0F || geometry.height == 0.0F) return geometry;
    if (geometry.radius == 0.0F) {
        geometry.points = {{0.0F, 0.0F}, {geometry.width, 0.0F},
                           {geometry.width, geometry.height}, {0.0F, geometry.height}};
        return geometry;
    }
    segments = std::max(8U, segments);
    geometry.points.reserve(static_cast<std::size_t>(segments + 1U) * 4U);
    const float radius_value = geometry.radius;
    const float centers[4][2]{{geometry.width - radius_value, radius_value},
                               {geometry.width - radius_value, geometry.height - radius_value},
                               {radius_value, geometry.height - radius_value},
                               {radius_value, radius_value}};
    const float starts[4]{-90.0F, 0.0F, 90.0F, 180.0F};
    constexpr float pi = 3.14159265358979323846F;
    for (unsigned int corner = 0U; corner < 4U; ++corner) {
        for (unsigned int step = 0U; step <= segments; ++step) {
            const float angle = (starts[corner] + 90.0F * static_cast<float>(step) /
                                 static_cast<float>(segments)) * pi / 180.0F;
            geometry.points.push_back({centers[corner][0] + std::cos(angle) * radius_value,
                                       centers[corner][1] + std::sin(angle) * radius_value});
        }
    }
    return geometry;
}

#if defined(MINESWEEPER_HAS_SFML)
class RoundedRect final : public sf::Shape {
public:
    RoundedRect(sf::Vector2f size, float radius, sf::Color fill,
                float outline_thickness = 0.0F,
                sf::Color outline = sf::Color::Transparent)
        : size_(size), radius_(radius) {
        geometry_ = rounded_rect_geometry(size_.x, size_.y, radius_);
        setFillColor(fill);
        setOutlineThickness(outline_thickness);
        setOutlineColor(outline);
        update();
    }

    void setSize(sf::Vector2f size) {
        size_ = size;
        geometry_ = rounded_rect_geometry(size_.x, size_.y, radius_);
        update();
    }
    void setRadius(float radius) {
        radius_ = radius;
        geometry_ = rounded_rect_geometry(size_.x, size_.y, radius_);
        update();
    }

    [[nodiscard]] sf::Vector2f getSize() const noexcept { return size_; }
    [[nodiscard]] float getRadius() const noexcept {
        return std::clamp(radius_, 0.0F, std::min(size_.x, size_.y) * 0.5F);
    }

private:
    sf::Vector2f size_;
    float radius_;
    RoundedRectGeometry geometry_;

    std::size_t getPointCount() const override {
        return geometry_.points.size();
    }
    sf::Vector2f getPoint(std::size_t index) const override {
        const Point2 point = geometry_.points[index];
        return {point.x, point.y};
    }
};
#endif

}  // namespace gui
