#include "services/themes.hpp"

#include <algorithm>

namespace services {

namespace {

Palette make_palette(Color background,
                     Color surface,
                     Color hidden,
                     Color revealed,
                     Color text,
                     Color accent) {
    Palette palette{background, surface, hidden, revealed, text,
                    Color{210U, 60U, 60U, 255U}, accent, accent, {}};
    palette.numbers = {Color{45U, 95U, 190U, 255U}, Color{45U, 125U, 70U, 255U},
                       Color{190U, 55U, 55U, 255U}, Color{105U, 50U, 145U, 255U},
                       Color{175U, 80U, 35U, 255U}, Color{25U, 130U, 135U, 255U},
                       Color{45U, 45U, 45U, 255U}, Color{100U, 100U, 100U, 255U}};
    return palette;
}

}  // namespace

ThemeRegistry::ThemeRegistry() {
    palettes_.insert_or_assign("light", make_palette(
        {247U, 248U, 250U, 255U}, {255U, 255U, 255U, 255U}, {220U, 224U, 230U, 255U},
        {235U, 238U, 242U, 255U}, {35U, 39U, 45U, 255U}, {52U, 104U, 180U, 255U}));
    palettes_.insert_or_assign("dark", make_palette(
        {24U, 27U, 32U, 255U}, {35U, 39U, 46U, 255U}, {65U, 71U, 82U, 255U},
        {47U, 52U, 62U, 255U}, {235U, 238U, 242U, 255U}, {112U, 170U, 255U, 255U}));
    palettes_.insert_or_assign("ocean", make_palette(
        {225U, 244U, 248U, 255U}, {242U, 252U, 253U, 255U}, {145U, 207U, 218U, 255U},
        {205U, 235U, 240U, 255U}, {20U, 62U, 75U, 255U}, {20U, 135U, 170U, 255U}));
    palettes_.insert_or_assign("forest", make_palette(
        {231U, 241U, 231U, 255U}, {247U, 252U, 245U, 255U}, {157U, 197U, 151U, 255U},
        {214U, 232U, 207U, 255U}, {35U, 65U, 38U, 255U}, {55U, 135U, 75U, 255U}));
    palettes_.insert_or_assign("sunset", make_palette(
        {255U, 239U, 225U, 255U}, {255U, 249U, 241U, 255U}, {240U, 181U, 131U, 255U},
        {250U, 220U, 190U, 255U}, {85U, 45U, 30U, 255U}, {220U, 100U, 45U, 255U}));
    palettes_.insert_or_assign("lavender", make_palette(
        {241U, 235U, 249U, 255U}, {252U, 249U, 255U, 255U}, {194U, 174U, 220U, 255U},
        {226U, 216U, 240U, 255U}, {58U, 39U, 78U, 255U}, {125U, 82U, 180U, 255U}));
}

const Palette* ThemeRegistry::find(const std::string& name) const noexcept {
    return palettes_.find(name);
}

bool ThemeRegistry::select(const std::string& name) noexcept {
    if (!palettes_.contains(name)) {
        return false;
    }
    current_name_ = name;
    return true;
}

const Palette& ThemeRegistry::current() const noexcept {
    return *palettes_.find(current_name_);
}

std::vector<std::string> ThemeRegistry::names() const {
    std::vector<std::string> result;
    palettes_.for_each([&result](const std::string& name, const Palette&) { result.push_back(name); });
    std::sort(result.begin(), result.end());
    return result;
}

}  // namespace services
