#include "coloring.h"
#include <cmath>
#include <random>

ColoringInfo::ColoringInfo()
    : hue_offset_(180.0), saturation_(0.5), value_(1.0) {}

RGB convert(color_t color) {
    return {
        static_cast<uint8_t>((color >> 16) & 0xFF), // Red
        static_cast<uint8_t>((color >> 8) & 0xFF),  // Green
        static_cast<uint8_t>(color & 0xFF)          // Blue
    };
}

void ColoringInfo::randomize() {
    static std::random_device rd;
    static std::mt19937 gen(rd());

    std::uniform_real_distribution<> hue_dist(0.0, 360.0);
    std::uniform_real_distribution<> sat_dist(0.0, 1.0);
    std::uniform_real_distribution<> val_dist(0.0, 1.0);

    hue_offset_ = hue_dist(gen);
    saturation_ = sat_dist(gen);
    value_ = val_dist(gen);
}

RGB ColoringInfo::escape_color(uint32_t iter, uint32_t max_iterations) const {
    if (iter == max_iterations) {
        return {0, 0, 0}; // Black
    }

    float t = static_cast<float>(iter) / static_cast<float>(max_iterations);
    float hue = fmodf(static_cast<float>(hue_offset_) + t * 360.0f, 360.0f);

    float c = static_cast<float>(value_ * saturation_);
    float x = c * (1.0f - fabsf(fmodf(hue / 60.0f, 2.0f) - 1.0f));
    float m = static_cast<float>(value_) - c;

    float r1, g1, b1;

    if (hue < 60.0f) {
        r1 = c; g1 = x; b1 = 0;
    } else if (hue < 120.0f) {
        r1 = x; g1 = c; b1 = 0;
    } else if (hue < 180.0f) {
        r1 = 0; g1 = c; b1 = x;
    } else if (hue < 240.0f) {
        r1 = 0; g1 = x; b1 = c;
    } else if (hue < 300.0f) {
        r1 = x; g1 = 0; b1 = c;
    } else {
        r1 = c; g1 = 0; b1 = x;
    }

    uint8_t r = static_cast<uint8_t>((r1 + m) * 255.0f);
    uint8_t g = static_cast<uint8_t>((g1 + m) * 255.0f);
    uint8_t b = static_cast<uint8_t>((b1 + m) * 255.0f);

    return convert((r << 16) | (g << 8) | b);
}