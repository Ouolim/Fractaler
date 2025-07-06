#include <SDL3/SDL.h>

#include "SDLInterface.h"
#include "constants.h"
#include <cstdint>
#include "coloring.h"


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
 * Renders given payload to screen. Uses SDL textures to write only once.
 * @param x x coordinate of top left corner of payload
 * @param y y coordinate of top left corner of payload
 * @param payload array of escape iterations of pixels
 */
void renderPayload(const size_t x, const size_t y, const payload &p,const  ColoringInfo& colors_context) {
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

            auto color = colors_context.escape_color(p[idx], MAX_ITERATIONS);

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
