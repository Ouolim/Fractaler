#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <array>
#include <complex>
#include <queue>
#include <mutex>
#include <condition_variable>
#include "job.h"

// uncomment this to enable debug mode
//#define DEBUG

// changable configuration values
constexpr int MAX_ITERATIONS = 200;
constexpr int prediction_size = 1;
constexpr int jobsize = 256;

// both need to be and even multiple of jobsize
constexpr int SCREEN_WIDTH = 512*2;
constexpr int SCREEN_HEIGHT = SCREEN_WIDTH;


// dont change this, core functionality asserts this!
constexpr float ZOOMING_FACTOR = 0.5;
using payload = std::array<size_t, jobsize*jobsize>;
using val_t = std::complex<double>;
using color_t = uint32_t;

inline std::queue<Job> job_queue;
inline std::queue<std::pair<Job, payload>> result_queue;
inline std::mutex result_mutex;

inline std::mutex job_mutex;
inline std::condition_variable job_cv;

#endif //CONSTANTS_H
