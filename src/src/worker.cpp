#include "worker.h"
#include <iostream>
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
[[noreturn]] void workerThread(WorkerContext& context) {
    #ifdef DEBUG
    std::cout << "Worker started" << std::endl;
    #endif

    while (true) {
        Job job{};
        {
            std::unique_lock<std::mutex> lock(context.job_mutex);
            context.job_cv.wait(lock, [&context] {return !context.job_queue.empty();});
            job = context.job_queue.front();
            context.job_queue.pop();
        }

        payload result{};

        const Point& topLeft = job.getTopLeft();
        double scale = job.getScale();
        long int base_r = topLeft.getR();
        long int base_i = topLeft.getI();

        for (int r = 0; r < jobsize; r++) {
            for (int i = 0; i < jobsize; i++) {
                result[r * jobsize + i] = escapeIteration((base_r + r) * scale, (base_i - i) * scale);
            }
        }


        {
            std::lock_guard<std::mutex> lock(context.result_mutex);
            context.result_queue.emplace(job, result);
        }
    }
}
