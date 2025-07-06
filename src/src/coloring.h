#ifndef COLORING_H
#define COLORING_H

#include "constants.h"
struct RGB {
    uint8_t r, g, b;
};

class ColoringInfo {
public:
    ColoringInfo();

    void randomize();
    /**
        * Converts escape iteration number to color, operates on
        hue, saturation and value which can be changed to get different colors
        * @param iter escape iteration of given pixel
        * @return converted color
    */
    RGB escape_color(uint32_t iter, uint32_t max_iterations) const;

private:
    double hue_offset_;
    double saturation_;
    double value_;
};

/**
 * Converts color in RRGGBBAA format to triplet of those numbers
 * @param color to be converted
 * @return converted color
 */
RGB convert(color_t color);

#endif //COLORING_H
