#include "worker.h"
#include <iostream>
#include "job.h"
#include "constants.h"
#include <complex>


/**
 * Calculater the escape iteration of sequence of Mandelbrot set fractal. Could be
   swapped for any other fractal.
 * @param real real part of imaginary number
 * @param imag imaginary part of imaginary number
 * @return The escape iteration
 */
static uint32_t escapeIteration(const double real, const double imag) {
    using namespace std::complex_literals;
    uint32_t iterations = 0;
    val_t z(0,0);
    val_t c(real,imag);

    while (++iterations < MAX_ITERATIONS) {
        z = z*z + c;
        if (std::norm(z) >= 4.0)
            break;
    }
    return iterations;
}


/**
 * Worker thread that gets jobs, computes them and writes them back.
 * @return Never returns
 */
[[noreturn]] void workerThread() {
    #ifdef DEBUG
    std::cout << "Worker started" << std::endl;
    #endif

    while (true) {
        Job job{};
        {
            std::unique_lock<std::mutex> lock(job_mutex);
            job_cv.wait(lock, [] {return !job_queue.empty();});
            job = job_queue.front();
            job_queue.pop();
        }

        payload result{};

        for (int r = 0; r<jobsize;r++) {
            for (int i = 0; i<jobsize; i++) {
                result[r * jobsize + i] = escapeIteration((job.topLeft.r + r) * job.scale, (job.topLeft.i - i) * job.scale);
            }
        }

        {
            std::lock_guard<std::mutex> lock(result_mutex);
            result_queue.emplace(job, result);
        }
    }
}
