#include <complex>
#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

constexpr size_t SCREEN_WIDTH = 1080;
constexpr size_t SCREEN_HEIGHT = 1080;
constexpr size_t MAX_ITERATIONS = 200;

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;

using val_t = std::complex<double>;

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

void close() {
	SDL_DestroyWindow(window);
	window = nullptr;
	SDL_DestroyRenderer(renderer);
	renderer = nullptr;
	SDL_Quit();
}

uint32_t escapeIteration(const val_t number) {
	using namespace std::complex_literals;
	uint32_t iterations = 0;
	val_t z(0,0);

	while (iterations++ < MAX_ITERATIONS) {
		z = z*z + number;
		if (abs(z) >= 2)
			break;
	}
	return iterations;
}

val_t pixelToNumber(const int x, const int y) {
	using namespace std::complex_literals;
	val_t r((x - static_cast<double>(SCREEN_WIDTH)/2) / SCREEN_WIDTH*2,(y - static_cast<double>(SCREEN_HEIGHT)/2) / SCREEN_HEIGHT*2);
	return r;
}

int main(int argc, char *args[]) {
	// TEST
//	std::cout << "0, 0" << pixelToNumber(0,0) <<std::endl;
//	std::cout << SCREEN_WIDTH/2 << " " << SCREEN_HEIGHT/2 << pixelToNumber(SCREEN_WIDTH/2,SCREEN_HEIGHT/2) <<std::endl;
//	std::cout << SCREEN_WIDTH << " " << SCREEN_HEIGHT << pixelToNumber(SCREEN_WIDTH,SCREEN_HEIGHT) <<std::endl;
//	return 0;


	if (!init()) {
		SDL_Log("Failed to initialize!\n");
		close();
		return 1;
	}

	SDL_Event e;
	bool running = true;

	// main loop
	while (running) {
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_EVENT_QUIT) running = false;
		}
		SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

		for (size_t x = 0; x < SCREEN_WIDTH; ++x) {
			for (size_t y = 0; y < SCREEN_HEIGHT; ++y) {
				auto iteration = escapeIteration(pixelToNumber(x,y));
				if (iteration <= MAX_ITERATIONS)
					SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
				else
					SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

				SDL_RenderPoint(renderer, x, y);
				SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);

			}
			SDL_RenderPresent(renderer);

		}
		// update what we drew
	}
	close();

	return 0;
}
