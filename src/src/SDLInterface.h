#ifndef SDLINTERFACE_H
#define SDLINTERFACE_H

#include "constants.h"

inline SDL_Window *window = nullptr;
inline SDL_Renderer *renderer = nullptr;

inline extern const float hue_offset = 180.0f;    // hue shift (degrees)
inline extern const float saturation = 0.5f;      // 0..1 saturation
inline extern const float value = 1.0f;           // 0..1 brightness

struct RGB {
    uint8_t r, g, b;
};

RGB convert(color_t color);
bool init();
void close();
RGB escape_color(uint32_t iter);
void renderPayload(size_t x, size_t y, const payload &p);


#endif //SDLINTERFACE_H
