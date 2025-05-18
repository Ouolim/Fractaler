#include <array>
#include <bitset>
#include <cassert>
#include <complex>
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

constexpr int SCREEN_WIDTH = 640*2;
constexpr int SCREEN_HEIGHT = 640*2;
constexpr int MAX_ITERATIONS = 200;
constexpr int jobsize = 5;

// How many screens should we predict to each direction
constexpr int prediction_size = 1;
constexpr int container_width = (SCREEN_WIDTH / jobsize) * (1 + 2*prediction_size);
constexpr int container_height = (SCREEN_HEIGHT / jobsize) * (1 + 2*prediction_size);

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

constexpr Point init_pos = {-1600, 800};

constexpr double init_scale = 0.00125;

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

std::queue<Job> job_queue;
std::queue<std::pair<Job, payload>> result_queue;
std::mutex result_mutex;
std::mutex job_mutex;
std::condition_variable job_cv;
std::array<std::array<payload, container_width>, container_height> frame_buffer;

// position of top left corner in multiples of scale
Point frame_pos = {-static_cast<long int>(prediction_size * SCREEN_WIDTH) + init_pos.r , init_pos.i + prediction_size * SCREEN_HEIGHT};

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
			result_queue.emplace(job, result);
		}

	}
}

void renderPayload(size_t x, size_t y, const payload p, int offset=0) {
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	for (size_t i = 0; i<jobsize;i++) {
		for (size_t j = 0; j<jobsize; j++) {
			if (p[i*jobsize + j] == MAX_ITERATIONS)
				SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			else
				SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

			//if (i==jobsize-1 || j == jobsize-1)
			//	SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
			SDL_RenderPoint(renderer, x+i-offset, y+j);
		}

	}
}

void sdlMainLoop(SDL_Renderer* renderer) {
	// initial position
	Point position = init_pos;
	double scale = init_scale;
	int offset = 0;

	bool running = true;
	while (running) {

		// process data from result_q
		{
			std::lock_guard<std::mutex> lock(result_mutex);
			while (!result_queue.empty()) {
				auto [job, payload] = result_queue.front();
				result_queue.pop();
				job.topLeft.r -= frame_pos.r;
				job.topLeft.i = frame_pos.i - job.topLeft.i;

				job.topLeft.r /= jobsize;
				job.topLeft.i /= jobsize;
				std::cout << "inserted " << job;
				frame_buffer[job.topLeft.i][job.topLeft.r] = payload;
			}
		}


		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_EVENT_QUIT)
				running = false;

			if (e.type == SDL_EVENT_KEY_DOWN) {
				std::cout << e.key.key << std::endl;
				if (e.key.key == SDLK_A) {
					offset -= 1;
					if (offset <= -jobsize) {
						position.r -= jobsize;
						offset = 0;
					}
					position.r -= jobsize;
					std::cout << position;
				}
				if (e.key.key == SDLK_D) {
					offset += 1;
					if (offset >= jobsize) {
						position.r += jobsize;
						offset = 0;
					}
					std::cout << position;
				}

				if (e.key.key == SDLK_W) {
					position.i += jobsize;
					std::cout << position;
				}

				if (e.key.key == SDLK_S) {
					position.i -= jobsize;
					std::cout << position;
				}

			}
		}
		{
			//SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			//SDL_RenderClear(renderer); // Clear the screen
			//SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
			 std::lock_guard<std::mutex> lock(result_mutex);
			//auto j = Job{{position.r, position.i}, scale};
			auto j = Job{{static_cast<int>(jobsize) + position.r ,- static_cast<int>(jobsize)+ position.i}, scale};

			std::cout << "Top left job = " << j;
			std::cout << (frame_pos.i - j.topLeft.i) / jobsize << " " << (j.topLeft.r - frame_pos.r)/jobsize << " "<< std::endl;
			for (int real = -jobsize; real <= SCREEN_WIDTH; real += jobsize) {
				for (int imag = -jobsize; imag <= SCREEN_HEIGHT; imag += jobsize) {
					Job job = Job{{real + position.r, -imag + position.i}, scale};
					job.topLeft.i = frame_pos.i - job.topLeft.i;

					auto p = frame_buffer[(job.topLeft.i) / jobsize][(job.topLeft.r - frame_pos.r)/jobsize];
					renderPayload(real, imag, p, offset);
				}
			}
		}

		SDL_RenderPresent(renderer);
	//	SDL_Delay(60); // ~60 FPS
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

	// populate the q with starting jobs
	assert(SCREEN_WIDTH%jobsize == 0);
	assert(SCREEN_HEIGHT % jobsize == 0);

	for (int i = 0; i < SCREEN_WIDTH; i += jobsize) {
		for (int j = 0; j < SCREEN_HEIGHT; j += jobsize) {
			auto job = Job{{init_pos.r + i, -j + init_pos.i}, init_scale};
	//		std::cout << "push" << job << std::endl;
			job_queue.push(job);
		}
	}

	for (int real = 0; real < container_width*jobsize; real+=jobsize) {
		for (int imag = 0; imag < container_height*jobsize; imag+=jobsize) {
			auto job = Job{ frame_pos.r + real, -imag + frame_pos.i, init_scale};
	//		std::cout << "push" << job << std::endl;
			job_queue.push(job);
		}
	}


	// Launch worker threads
	const size_t numThreads = std::thread::hardware_concurrency();
	std::vector<std::thread> workers;

	for (size_t i = 0; i < numThreads; ++i)
		workers.emplace_back(workerThread);

	job_cv.notify_all();
	sdlMainLoop(renderer);

	close();
	return 0;
}
