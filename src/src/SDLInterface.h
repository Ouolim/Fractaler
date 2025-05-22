#ifndef SDLINTERFACE_H
#define SDLINTERFACE_H

#include "constants.h"

inline SDL_Window *window = nullptr;
inline SDL_Renderer *renderer = nullptr;

inline extern const float hue_offset = 180.0f;    // hue shift (degrees)
inline extern const float saturation = 0.5f;      // 0..1 saturation
inline extern const float value = 1.0f;           // 0..1 brightness

bool init();
void close();
color_t escape_color(const uint32_t iter);
void renderPayload(const size_t x, const size_t y, const payload &p);


#endif //SDLINTERFACE_H
