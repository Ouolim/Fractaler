#ifndef CONSTANTS_H
#define CONSTANTS_H

#include "job.h"
#include <array>
#include <complex>
#include <cstdint>

// uncomment this to enable debug mode
// #define DEBUG

// changable configuration values
constexpr int MAX_ITERATIONS = 600;
constexpr int prediction_size = 1;
constexpr int jobsize = 256;
constexpr Point init_pos = {-512, 512};
constexpr double init_scale = 0.00125;

// both need to be and even multiple of jobsize
constexpr int SCREEN_WIDTH = 512 * 2;
constexpr int SCREEN_HEIGHT = SCREEN_WIDTH;

// dont change this, core functionality asserts this!
constexpr float ZOOMING_FACTOR = 0.5;
using payload = std::array<size_t, jobsize * jobsize>;
using val_t = std::complex<double>;
using color_t = uint32_t;

constexpr int layer_n = 2 * prediction_size + 1;

// widht and height must be multiples of jobsize
static_assert(SCREEN_WIDTH % jobsize == 0);
static_assert(SCREEN_HEIGHT % jobsize == 0);

// center of the screen must be on the boudary of jobs
static_assert((SCREEN_HEIGHT / jobsize) % 2 == 0);
static_assert((SCREEN_WIDTH / jobsize) % 2 == 0);

// core functionality
static_assert(ZOOMING_FACTOR == 0.5);

#endif // CONSTANTS_H
