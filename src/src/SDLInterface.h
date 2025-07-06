#ifndef SDLINTERFACE_H
#define SDLINTERFACE_H

#include "coloring.h"
#include "constants.h"

inline SDL_Window *window = nullptr;
inline SDL_Renderer *renderer = nullptr;

bool init();
void close();
void renderPayload(size_t x, size_t y, const payload &p,
                   const ColoringInfo &coloring_context);

#endif // SDLINTERFACE_H
