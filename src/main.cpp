#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

constexpr int SCREEN_WIDTH = 1080;
constexpr int SCREEN_HEIGHT = 1080;

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;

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

int main(int argc, char *args[]) {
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

		SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0xFF);
		SDL_RenderClear(renderer);
		SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
		for (int x = 0; x < SCREEN_WIDTH; x += 3) {
			for (int y = 0; y < SCREEN_HEIGHT; y += 5) {
				SDL_RenderPoint(renderer, x, y);
			}
		}
		// update what we drew
		SDL_RenderPresent(renderer);
	}
	close();

	return 0;
}
