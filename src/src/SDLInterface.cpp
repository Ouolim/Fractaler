#include <SDL3/SDL.h>

#include "SDLInterface.h"
#include "constants.h"
#include <cstdint>

/**
 * Converts color in RRGGBBAA format to triplet of those numbers
 * @param color to be converted
 * @return converted color
 */
RGB convert(color_t color) {
    RGB rgb;
    rgb.r = (color >> 24) & 0xFF;
    rgb.g = (color >> 16) & 0xFF;
    rgb.b = (color >> 8) & 0xFF;
    return rgb;
}

/**
 * Initializes renderer and window for SDL to draw to
 */
bool init() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    if (!SDL_CreateWindowAndRenderer("Fractaler", SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer)) {
        SDL_Log("Window/renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    return true;
}

/**
 * Destroys renderer and window
 */
void close() {
    SDL_DestroyWindow(window);
    window = nullptr;
    SDL_DestroyRenderer(renderer);
    renderer = nullptr;
    SDL_Quit();
}

/**
* Converts escape iteration number to color, operates on
    hue, saturation and value which can be changed to get different colors
 * @param iter escape iteration of given pixel
 * @return converted color
 */
RGB escape_color(const uint32_t iter){
    if (iter == MAX_ITERATIONS) {
        return {0,0,0}; // black
    }

    const auto t = (float)iter / (float)MAX_ITERATIONS;
    const auto hue = fmodf(hue_offset + t * 360.0f, 360.0f);

    const auto c = value * saturation;
    const auto x = c * (1.0f - fabsf(fmodf(hue / 60.0f, 2.0f) - 1.0f));
    const auto m = value - c;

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

    auto r = static_cast<uint8_t>((r1 + m) * 255.0f);
    auto g = static_cast<uint8_t>((g1 + m) * 255.0f);
    auto b = static_cast<uint8_t>((b1 + m) * 255.0f);

    return convert((r << 16) | (g << 8) | b);
}

/**
 * Renders given payload to screen. Uses SDL textures to write only once.
 * @param x x coordinate of top left corner of payload
 * @param y y coordinate of top left corner of payload
 * @param payload array of escape iterations of pixels
 */
void renderPayload(const size_t x, const size_t y, const payload &p) {
    static SDL_Texture *texture = SDL_CreateTexture(renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        jobsize, jobsize);

    void *pixels;
    int pitch;
    if (SDL_LockTexture(texture, nullptr, &pixels, &pitch) == false ) {
        SDL_Log("Failed to lock texture: %s", SDL_GetError());
        return;
    }

    auto *dst = static_cast <color_t*>(pixels);
    for (int i = 0; i < jobsize; ++i) {
        for (int j = 0; j < jobsize; ++j) {
            const size_t idx = i * jobsize + j;

            auto color = escape_color(p[idx]);

            #ifdef DEBUG
            if (i == 0 || j == 0) {
                color = {255,0,0}; // red border
            }
            #endif

            dst[j * jobsize + i] = color.r << 24 | color.g << 16 | color.b << 8 | 0xFF;
        }
    }

    SDL_UnlockTexture(texture);
    const SDL_FRect dst_rect = {static_cast<float>(x), static_cast<float>(y),
                                static_cast<float>(jobsize), static_cast<float>(jobsize)};

    SDL_RenderTexture(renderer, texture, nullptr, &dst_rect);
}
