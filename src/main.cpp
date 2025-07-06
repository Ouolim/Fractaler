#include <SDL3/SDL.h>
#include <cassert>
#include <fstream>
#include <iostream>
#include <thread>

#include "src/SDLInterface.h"
#include "src/coloring.h"
#include "src/constants.h"
#include "src/frameContainer.h"
#include "src/imageSerializer.h"
#include "src/job.h"
#include "src/layers.h"
#include "src/worker.h"

/**
 * Main loop of the running application
 *
 * In each run:
 *  - inserts computed jobs into FrameContainer accordingly
 *  - handles user input
 *  - draws fractal on screen
 */
void sdlMainLoop(WorkerContext &context, Layers &layers) {
  // initial position
  Point position = init_pos;
  double scale = init_scale;
  ColoringInfo colors_context{};
  BMPSerializer fileWriter{};

  bool running = true;
  while (running) {
    std::cout << "Jobs left in q: " << context.job_queue.size() << "\n";

    // process data from result_q
    {
      std::lock_guard<std::mutex> lock(context.result_mutex);
      while (!context.result_queue.empty()) {
        auto &[job, payload] = context.result_queue.front();

        for (auto const &layer : layers.get_layers())
          if (layer->getScale() == job.getScale()) {
            layer->emplace_job(job, payload);
            break;
          }

        context.result_queue.pop();
      }
    }

    SDL_Event e;
    // handle events
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT)
        running = false;

      if (e.type == SDL_EVENT_KEY_DOWN) {
        // shift left
        if (e.key.key == SDLK_A) {
          std::lock_guard<std::mutex> lock(context.job_mutex);
          layers.shift_left();
          position.setR(position.getR() - jobsize);
        }

        // shift right
        if (e.key.key == SDLK_D) {
          std::lock_guard<std::mutex> lock(context.job_mutex);
          layers.shift_right();
          context.job_cv.notify_all();
          position.setR(position.getR() + jobsize);
        }

        // shift up
        if (e.key.key == SDLK_W) {
          std::lock_guard<std::mutex> lock(context.job_mutex);
          layers.shift_up();
          position.setI(position.getI() + jobsize);
        }

        // shift down
        if (e.key.key == SDLK_S) {
          std::lock_guard<std::mutex> lock(context.job_mutex);
          layers.shift_down();
          position.setI(position.getI() - jobsize);
        }

        // zoom in
        if (e.key.key == SDLK_J) {
          std::lock_guard<std::mutex> lock(context.job_mutex);
          scale = scale * ZOOMING_FACTOR;
          layers.zoom_in(position);
        }

        // zoom out
        if (e.key.key == SDLK_K) {
          std::lock_guard<std::mutex> lock(context.job_mutex);
          scale /= ZOOMING_FACTOR;
          layers.zoom_out(position);
        }

        // print picture
        if (e.key.key == SDLK_P) {
          fileWriter.renderToFile(position, layers, colors_context);
        }

        if (e.key.key == SDLK_R) {
          colors_context.randomize();
        }
      }
    }

    // render visible payloads on screen
    {
      std::lock_guard<std::mutex> lock(context.result_mutex);

      // render on screen
      for (int real = -jobsize; real <= SCREEN_WIDTH; real += jobsize) {
        for (int imag = -jobsize; imag <= SCREEN_HEIGHT; imag += jobsize) {
          auto job =
              Job{{real + position.getR(), -imag + position.getI()}, scale};
          auto p = layers.get_layer()->get_payload(job);
          renderPayload(real, imag, p, colors_context);
        }
      }
    }

    SDL_RenderPresent(renderer);
    SDL_Delay(16); // hopefully ~60 FPS
  }
}

int main(int argc, char *args[]) {
  (void)argc;
  (void)args;

  if (!init()) {
    SDL_Log("Failed to initialize!\n");
    close();
    return 1;
  }

  // create jobs from frame buffers
  WorkerContext context;
  Layers layers{context};

  // Launch worker threads
  const size_t numThreads = std::thread::hardware_concurrency();
  std::vector<std::thread> workers;

  for (size_t i = 0; i < numThreads; ++i)
    workers.emplace_back(workerThread, std::ref(context));

  sdlMainLoop(context, layers);
  close();
  return 0;
}
