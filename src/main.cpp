#include <array>
#include <bitset>
#include <cassert>
#include <complex.h>
#include <complex>
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <queue>
#include <unordered_map>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

constexpr size_t SCREEN_WIDTH = 640*2;
constexpr size_t SCREEN_HEIGHT = 640*2;
constexpr size_t MAX_ITERATIONS = 200;
constexpr size_t jobsize =64;

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;


using val_t = std::complex<double>;
using payload = std::array<size_t, jobsize*jobsize>;


struct Point {
	// real and imaginary coordinates, in the form of multiples of scale
	long int r;
	long int i;
	bool operator==(const Point & other) const noexcept {
		return (this->r == other.r)  && (this->i  == other.i);
	}
};

std::ostream& operator<<(std::ostream& os, Point& point) {
	auto* rbits = reinterpret_cast<uint64_t*>(&point.r);
	auto* ibits = reinterpret_cast<uint64_t*>(&point.i);
	// Print each bit of the 64-bit representation of the double
	auto bit_r(*rbits);
	auto bit_i(*ibits);
	return os << "Point: real:" << bit_r<< " imag:" << bit_i << std::endl;
}

struct Job {
	Point topLeft;

	// size of one pixel on complex plane
	double scale;
	bool operator==(const Job & other) const noexcept {
		return this->topLeft == other.topLeft && this->scale == other.scale;
	}
};

std::ostream& operator<<(std::ostream& os, const Job& job) {
	return os << "Job: real:" << job.topLeft.r << " imag:" << job.topLeft.i << ", scale:" << job.scale << std::endl;
}

struct hasher {
	size_t operator()(const Job& t) const noexcept {
			return std::hash<double>()(t.scale) ^ (std::hash<long int>()(t.topLeft.r)
				<< 1 ^ (std::hash<long int>()(t.topLeft.i*  2)));
	}
};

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

uint32_t escapeIteration(const double real, const double imag) {
	using namespace std::complex_literals;
	uint32_t iterations = 0;
	val_t z(0,0);
	val_t c(real,imag);

	while (++iterations < MAX_ITERATIONS) {
		z = z*z + c;
		if (abs(z) >= 2)
			break;
	}
	return iterations;
}


std::unordered_map<Job, payload, hasher> result_map;
std::mutex result_mutex;
std::queue<Job> job_queue;
std::mutex job_mutex;
std::condition_variable job_cv;

// Worker thread
[[noreturn]] void workerThread() {
	std::cout << "Worker started" << std::endl;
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
			result_map.emplace(job, result);
		}

	}
}

void renderPayload(size_t x, size_t y, const payload p ) {
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	for (size_t i = 0; i<jobsize;i++) {
		for (size_t j = 0; j<jobsize; j++) {
			if (p[i*jobsize + j] == MAX_ITERATIONS)
				SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			else
				SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

			if (i==jobsize-1 || j == jobsize-1)
				SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
			SDL_RenderPoint(renderer, x+i, y+j);
		}

	}
}

void sdlMainLoop(SDL_Renderer* renderer) {


	Point position = {-1600, 800};
	double scale = 0.00125;

	bool running = true;
	while (running) {
		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_EVENT_QUIT)
				running = false;

			if (e.type == SDL_EVENT_KEY_DOWN) {
				std::cout << e.key.key << std::endl;
				if (e.key.key == SDLK_A) {
					position.r -= jobsize;
					std::cout << position;
				}
				if (e.key.key == SDLK_D) {
					position.r += jobsize;
					std::cout << position;

				}
			}
		}
		{
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderClear(renderer); // Clear the screen
			SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
			//std::lock_guard<std::mutex> lock(result_mutex);

			for (int real = 0; real < SCREEN_WIDTH; real += jobsize) {
				for (int imag = 0; imag<SCREEN_HEIGHT; imag += jobsize) {
					Job job = Job{{real + position.r, -imag + position.i}, scale};

					auto it = result_map.find(job);
					if (it != result_map.end()) {
						renderPayload(real, imag, it->second);
					}
				}
			}
		}

		SDL_RenderPresent(renderer);
		SDL_Delay(100); // ~60 FPS
	}
}


int main(int argc, char *args[]) {
	(void) argc;
	(void) args;
	if (!init()) {
		SDL_Log("Failed to initialize!\n");
		close();
		return 1;
	}

	//SDL_Event e;

	// populate the q with starting jobs
	assert(SCREEN_WIDTH%jobsize == 0);
	assert(SCREEN_HEIGHT % jobsize == 0);

	double default_scale = 0.00125;
	for (int i = 0; i < SCREEN_WIDTH; i += jobsize) {
		for (int j = 0; j < SCREEN_HEIGHT; j += jobsize) {
			auto job = Job{{-1600 + i, -j + 800}, default_scale};
			std::cout << "push" << job << std::endl;
			job_queue.push(job);
		}
	}


	// Launch worker threads
	const size_t numThreads = std::thread::hardware_concurrency();
	std::vector<std::thread> workers;

	for (size_t i = 0; i < 1; ++i)
		workers.emplace_back(workerThread);

	job_cv.notify_all();
	sdlMainLoop(renderer);

	close();
	return 0;
}
