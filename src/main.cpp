#include <array>
#include <bitset>
#include <cassert>
#include <complex>
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "point.h"

constexpr int SCREEN_WIDTH = 640*2;
constexpr int SCREEN_HEIGHT = 640*2;
constexpr int MAX_ITERATIONS = 200;
constexpr int jobsize = 64;

// How many screens should we predict to each direction
constexpr int prediction_size = 1;
constexpr int container_width = (SCREEN_WIDTH / jobsize) * (1 + 2*prediction_size);
constexpr int container_height = (SCREEN_HEIGHT / jobsize) * (1 + 2*prediction_size);

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;

using val_t = std::complex<double>;
using payload = std::array<size_t, jobsize*jobsize>;


constexpr Point init_pos = {-1600, 800};
constexpr double init_scale = 0.00125;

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

class FrameContainer {
public:
	std::array<std::array<payload, container_width>, container_height> frame_buffer{};
	// position of top left corner in multiples of scale
	Point frame_pos = {-static_cast<long int>(prediction_size * SCREEN_WIDTH) + init_pos.r , init_pos.i + prediction_size * SCREEN_HEIGHT};

	int offset_r = 0;
	int offset_i = 0;

	void emplace_job(Job &job, const payload &payload) {
		auto p = JobToIndex(job);
		std::cout << "Emplace to index" << p-> second << " " << p->first << std::endl;
		// if in-bounds
		if (p)
			frame_buffer[p->second][p->first] = payload;

	}

	payload get_payload(Job &job) const {
		auto p = JobToIndex(job);
		// job out of bounds should not be accessed
		assert(p);
		// if in-bounds
		return	frame_buffer[p->second][p->first];
	}

	// looping list
	static size_t fix_real(long int real) {
		assert(2*container_width > real);
		assert(-2*container_width < real);

		if (real >= container_width)
			real -= container_width;
		if (real < 0)
			real += container_width;
		return real;
	}

	static long int fix_imag(long int imag) {
		assert(2*container_height > imag);
		assert(-container_height < imag);

		if (imag >= container_height)
			imag -= container_height;
		if (imag < 0)
			imag += container_height;
		return imag;
	}

	// shift view window to the right, creating new jobs in the left column (but in reality on the right side of the picture)
	std::vector<Job> shift_right() {
		auto newJobrR = frame_pos.r + container_width * jobsize;
		// right column right next to the saved data
		frame_pos.r += jobsize;
		offset_r += 1;
		if (offset_r >= container_width)
			offset_r = 0;

		std::vector<Job> r{};
		for (int imag = 0; imag < container_height; imag++)
			// todo scale
			r.emplace_back(Job{newJobrR, frame_pos.i - imag * jobsize, init_scale});
		return r;
	}

	std::vector<Job> shift_left() {
		auto newJobrR = frame_pos.r - jobsize;
		frame_pos.r -= jobsize;
		offset_r -= 1;
		if (offset_r < 0)
			offset_r = container_width-1;

		std::vector<Job> r{};
		for (int imag = 0; imag < container_height; imag++)
			// todo scale
				r.emplace_back(Job{newJobrR, frame_pos.i - imag * jobsize, init_scale});
		return r;
	}

	std::vector<Job> shift_up() {
		auto newJobrI = frame_pos.i + jobsize;
		frame_pos.i += jobsize;
		offset_i -= 1;

		if (offset_i <0)
			offset_i = container_height - 1;
		std::vector<Job> r{};
		for (int real = 0; real < container_height; real++)
			// todo scale
			r.emplace_back(Job{frame_pos.r + real * jobsize, newJobrI, init_scale});
		return r;
	}

	std::vector<Job> shift_down() {
		auto newJobrI = frame_pos.i - container_height * jobsize;
		frame_pos.i -= jobsize;
		offset_i += 1;
		if (offset_i >= container_height)
			offset_i = 0;


		std::vector<Job> r{};
		for (int real = 0; real < container_height; real++)
			// todo scale
				r.emplace_back(Job{frame_pos.r + real * jobsize, newJobrI, init_scale});
		return r;
	}
private:
	[[nodiscard]] std::optional<std::pair<size_t, size_t>> JobToIndex(const Job &job) const {
		// out of saved bounds
		if (job.topLeft.r < frame_pos.r || (frame_pos.r + jobsize * (container_width) <= job.topLeft.r))
			return std::nullopt;
		if (job.topLeft.i > frame_pos.i || frame_pos.i - jobsize * container_height >= job.topLeft.i)
			return std::nullopt;

		auto real = (job.topLeft.r - frame_pos.r) / jobsize + offset_r;
		// notice flipped signs, because imaginary goes from positive to negative
		auto imag = (frame_pos.i - job.topLeft.i) / jobsize + offset_i;

		return std::make_pair(fix_real(real), fix_imag(imag));

	}
};

FrameContainer container;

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

void renderPayload(const size_t x, const size_t y, const payload &p, const int offset=0) {
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	for (int i = 0; i<jobsize;i++) {
		for (int j = 0; j<jobsize; j++) {
			if (p[i*jobsize + j] == MAX_ITERATIONS)
				SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			else
				SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

			if (i==jobsize-1 || j == jobsize-1)
				SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
			SDL_RenderPoint(renderer, i + x - offset, j + y);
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
				container.emplace_job(job, payload);
			}
		}


		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_EVENT_QUIT)
				running = false;

			if (e.type == SDL_EVENT_KEY_DOWN) {
				std::cout << e.key.key << std::endl;
				if (e.key.key == SDLK_A) {
					std::lock_guard<std::mutex> lock(job_mutex);
					for (auto r:container.shift_left()) {
						job_queue.push(r);
					}
					job_cv.notify_all();
					position.r -= jobsize;
					std::cout << position;
				}
				if (e.key.key == SDLK_D) {
					std::lock_guard<std::mutex> lock(job_mutex);
					for (auto r:container.shift_right()) {
						job_queue.push(r);
					}
					job_cv.notify_all();

					position.r += jobsize;
					std::cout << position;
				}

				if (e.key.key == SDLK_W) {
					std::lock_guard<std::mutex> lock(job_mutex);
					for (auto r:container.shift_up()) {
						job_queue.push(r);
					}
					job_cv.notify_all();
					position.i += jobsize;
					std::cout << position;
				}

				if (e.key.key == SDLK_S) {
					std::lock_guard<std::mutex> lock(job_mutex);
					for (auto r:container.shift_down()) {
						job_queue.push(r);
					}
					job_cv.notify_all();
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
			for (int real = -jobsize; real <= SCREEN_WIDTH; real += jobsize) {
				for (int imag = -jobsize; imag <= SCREEN_HEIGHT; imag += jobsize) {
					auto job = Job{{real + position.r, -imag + position.i}, scale};
					auto p = container.get_payload(job);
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
			auto job = Job{ container.frame_pos.r + real, -imag + container.frame_pos.i, init_scale};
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
