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

constexpr int SCREEN_WIDTH = 512*2;
constexpr int SCREEN_HEIGHT = 512*2;
constexpr int MAX_ITERATIONS = 1000;

// dont change this, core functionality asserts this!
constexpr float ZOOMING_FACTOR = 0.5;
constexpr int jobsize = 256;

// How many screens should we predict to each direction
constexpr int prediction_size = 1;
constexpr int container_width = (SCREEN_WIDTH / jobsize) * (1 + 2*prediction_size);
constexpr int container_height = (SCREEN_HEIGHT / jobsize) * (1 + 2*prediction_size);

// how many jobs are there to each direction from center job
constexpr auto side_jobs_imag = ((SCREEN_HEIGHT * (1 + 2 * prediction_size))/jobsize) / 2;
constexpr auto side_jobs_real = ((SCREEN_WIDTH *  (1 + 2 * prediction_size))/jobsize) / 2;

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;

using val_t = std::complex<double>;
using payload = std::array<size_t, jobsize*jobsize>;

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
	if (std::norm(z) >= 4.0)
		break;
	}
	return iterations;
}

std::queue<Job> job_queue;
std::queue<std::pair<Job, payload>> result_queue;
std::mutex result_mutex;
std::mutex job_mutex;
std::condition_variable job_cv;

constexpr Point init_pos = {-512, 512};
constexpr double init_scale = 0.00125;


class FrameContainer {
public:
	std::vector<std::vector<payload>> frame_buffer;
    std::vector<bool> valid = std::vector<bool>(container_height * container_width);

	// position of top left corner in multiples of scale at the start of the program
	Point frame_pos = {-static_cast<long int>(prediction_size * SCREEN_WIDTH) + init_pos.r , init_pos.i + prediction_size * SCREEN_HEIGHT};

	int offset_r = 0;
	int offset_i = 0;
	double scale;

	explicit FrameContainer(const double scale=0): scale(scale) {
		frame_buffer.reserve(container_height);
		for (auto i = 0; i< container_width; ++i)
			frame_buffer.emplace_back(container_width);
	}

	void invalidate() {
		valid = std::vector<bool>(container_height * container_width);
	}

	void emplace_job(Job &job, const payload &payload) {
		assert(job.scale == scale);
		auto p = JobToIndex(job);
		//std::cout << "Emplace to index" << p-> second << " " << p->first << std::endl;
		// if in-bounds
		if (p) {
			valid[p-> second * container_height + p->first] = true;
			frame_buffer[p->second][p->first] = payload;
		}
	}

	payload get_payload(Job &job) const {
		auto p = JobToIndex(job);
		// job out of bounds should not be accessed
		assert(p);
		// if in-bounds
		if (valid[p->second*container_height + p-> first])
			return	frame_buffer[p->second][p->first];
		return {0};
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

	[[nodiscard]] std::vector<Job> jobs_inside() const {
		std::vector<Job> r{};
		r.reserve(container_height * container_width);
		for (int real = 0; real < container_width; ++real) {
			for (int imag = 0; imag < container_height; ++imag) {
				r.emplace_back(Job{frame_pos.r + real*jobsize, frame_pos.i - imag*jobsize, scale});
			}
		}
		return r;
	}

	// shift view window, creating new jobs in the new column (or row) in that direction
	std::vector<Job> shift_right(size_t amount=1) {
		std::vector<Job> r{};
		for (size_t i =0; i<amount;++i) {
			auto newJobrR = frame_pos.r + container_width * jobsize;
			frame_pos.r += jobsize;
			offset_r += 1;
			if (offset_r >= container_width)
				offset_r = 0;

			for (int imag = 0; imag < container_height; imag++)
				r.emplace_back(Job{newJobrR, frame_pos.i - imag * jobsize, scale});
		}
		return r;
	}

	std::vector<Job> shift_left(size_t amount=1) {
		std::vector<Job> r{};
		for (size_t i =0; i<amount;++i) {
			auto newJobrR = frame_pos.r - jobsize;
			frame_pos.r -= jobsize;
			offset_r -= 1;
			if (offset_r < 0)
				offset_r = container_width - 1;

			for (int imag = 0; imag < container_height; imag++)
				r.emplace_back(Job{newJobrR, frame_pos.i - imag * jobsize, scale});
		}
		return r;
	}

	std::vector<Job> shift_up(size_t amount=1) {
		std::vector<Job> r{};
		for (size_t i =0; i<amount;++i) {
			auto newJobrI = frame_pos.i + jobsize;
			frame_pos.i += jobsize;
			offset_i -= 1;
			if (offset_i <0)
				offset_i = container_height - 1;

			for (int real = 0; real < container_height; real++)
				r.emplace_back(Job{frame_pos.r + real * jobsize, newJobrI, scale});
		}
		return r;
	}

	std::vector<Job> shift_down(size_t amount=1) {
		std::vector<Job> r{};
		for (size_t i =0; i<amount;++i) {
			auto newJobrI = frame_pos.i - container_height * jobsize;
			frame_pos.i -= jobsize;
			offset_i += 1;
			if (offset_i >= container_height)
				offset_i = 0;

			for (int real = 0; real < container_height; real++)
				r.emplace_back(Job{frame_pos.r + real * jobsize, newJobrI, scale});
		}
		return r;
	}

private:
	[[nodiscard]] std::optional<std::pair<size_t, size_t>> JobToIndex(const Job &job) const {
		// out of saved bounds
		if (job.topLeft.r < frame_pos.r || (frame_pos.r + jobsize * (container_width) <= job.topLeft.r))
			return std::nullopt;
		if (job.topLeft.i > frame_pos.i || frame_pos.i - jobsize * container_height >= job.topLeft.i)
			return std::nullopt;

		// notice flipped signs in imag, because imaginary goes from positive to negative
		auto real = (job.topLeft.r - frame_pos.r) / jobsize + offset_r;
		auto imag = (frame_pos.i - job.topLeft.i) / jobsize + offset_i;

		return std::make_pair(fix_real(real), fix_imag(imag));

	}
};

static std::array<std::unique_ptr<FrameContainer>, 2*prediction_size + 1> layers;
int layer_index = prediction_size;
double leftmost_scale, rightmost_scale;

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
	static SDL_Texture *texture = SDL_CreateTexture(renderer,
		SDL_PIXELFORMAT_RGBA8888,
		SDL_TEXTUREACCESS_STREAMING,
		jobsize, jobsize);

	void *pixels;
	int pitch;
	if (SDL_LockTexture(texture, NULL, &pixels, &pitch) == false ) {
		SDL_Log("Failed to lock texture: %s", SDL_GetError());
		return;
	}

	auto *dst = static_cast<uint32_t *>(pixels);

	for (int i = 0; i < jobsize; ++i) {
		for (int j = 0; j < jobsize; ++j) {
			const size_t idx = i * jobsize + j;
			uint32_t color;

			if (i == 0 || j == 0) {
				color = 0xFF0000FF; // red border
			} else if (p[idx] == MAX_ITERATIONS) {
				color = 0x000000FF; // black
			} else {
				color = 0xFFFFFFFF; // white
			}

			dst[j * jobsize + i] = color;
		}
	}

	SDL_UnlockTexture(texture);

	const SDL_FRect dst_rect = { static_cast<float>(x), static_cast<float>(y),
								static_cast<float>(jobsize), static_cast<float>(jobsize)};

	SDL_RenderTexture(renderer, texture, NULL, &dst_rect);
}


void flush_jobs() {
	if (job_queue.size() > container_height*(prediction_size*2+1)){
		std::unique_lock<std::mutex> lock(job_mutex);
		std::vector<Job> buffer{};
		buffer.reserve(job_queue.size());
		while (!job_queue.empty()){
			auto job = job_queue.front();
			job_queue.pop();
			for (auto const &layer:layers)
				if (job.scale == layer->scale) {
					if (job.topLeft.r < layer->frame_pos.r || (layer->frame_pos.r + jobsize * (container_width) <= job.topLeft.r) ||
					(job.topLeft.i > layer->frame_pos.i || layer->frame_pos.i - jobsize * container_height >= job.topLeft.i)) {
						break;
					}
					buffer.emplace_back(job);
				}
		}

		for (auto job:buffer)
			job_queue.push(job);
	}

}

void sdlMainLoop(SDL_Renderer* renderer) {
	// initial position
	Point position = init_pos;
	double scale = init_scale;
	int offset = 0;

	bool running = true;
	while (running) {
		std::cout << job_queue.size() << "\n";

		// process data from result_q
		{
			std::lock_guard<std::mutex> lock(result_mutex);
			while (!result_queue.empty()) {
				auto [job, payload] = result_queue.front();
				result_queue.pop();

				for (auto const &layer:layers)
					if (layer->scale == job.scale) {
						layer->emplace_job(job, payload);
						break;
					}
			}
		}


		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_EVENT_QUIT)
				running = false;

			if (e.type == SDL_EVENT_KEY_DOWN) {
				if (e.key.key == SDLK_A) {
					std::lock_guard<std::mutex> lock(job_mutex);

					// we need to shift_left each subsequent FrameContainer by 2^distance from now
					// see docs for details, its same with other directions
					auto times = 1;
					for (int i = 0; i <= prediction_size; ++i) {
						for (auto r:layers[(layer_index + i)% (2*prediction_size + 1)]->shift_left(times))
							job_queue.push(r);
						times *= 2;
					}

					job_cv.notify_all();
					position.r -= jobsize;
				}
				if (e.key.key == SDLK_D) {
					std::lock_guard<std::mutex> lock(job_mutex);
					auto times = 1;
					for (int i = 0; i <= prediction_size; ++i) {
						for (auto r:layers[(layer_index + i) % (2*prediction_size + 1)]->shift_right(times))
							job_queue.push(r);
						times *= 2;
					}
					job_cv.notify_all();
					position.r += jobsize;
				}

				if (e.key.key == SDLK_W) {
					std::lock_guard<std::mutex> lock(job_mutex);

					auto times = 1;
					for (int i = 0; i <= prediction_size; ++i) {
						for (auto r:layers[(layer_index + i)% (2*prediction_size + 1)]->shift_up(times))
							job_queue.push(r);
						times *= 2;
					}
					job_cv.notify_all();
					position.i += jobsize;
				}

				if (e.key.key == SDLK_S) {
					std::lock_guard<std::mutex> lock(job_mutex);

					auto times = 1;
					for (int i = 0; i <= prediction_size; ++i) {
						for (auto r:layers[(layer_index + i)% (2*prediction_size + 1)]->shift_down(times))
							job_queue.push(r);
						times *= 2;
					}
					job_cv.notify_all();
					position.i -= jobsize;
				}

				// zoom in
				if (e.key.key == SDLK_J) {
					scale = scale * ZOOMING_FACTOR;
					auto newFreeIndex = layer_index - prediction_size;
					if (newFreeIndex < 0)
						newFreeIndex += layers.size();

					layer_index += 1;
					if (layer_index >= layers.size())
						layer_index = 0;

					rightmost_scale = rightmost_scale * ZOOMING_FACTOR;
					if (newFreeIndex == layers.size() - 1)
						leftmost_scale = layers[0]->scale;
					else
						leftmost_scale = layers[newFreeIndex + 1]->scale;

					auto center = position;
					center.i = center.i + (prediction_size * SCREEN_HEIGHT) - jobsize * side_jobs_imag;
					center.r = center.r - (prediction_size * SCREEN_WIDTH) + jobsize * side_jobs_real;
					layers[newFreeIndex]->scale = rightmost_scale;
					layers[newFreeIndex]->frame_pos.i = center.i * (2 << prediction_size) + jobsize * side_jobs_imag;
					layers[newFreeIndex]->frame_pos.r = center.r * (2 << prediction_size) - jobsize * side_jobs_imag;
					layers[newFreeIndex]->invalidate();
					std::cout << "New frame buffer at index" << newFreeIndex << "topleft:" << layers[newFreeIndex]->frame_pos << std::endl;
					for (auto job:layers[newFreeIndex]->jobs_inside())
						job_queue.push(job);
					job_cv.notify_all();

					position.i = layers[layer_index]->frame_pos.i - SCREEN_HEIGHT * prediction_size;
					position.r = layers[layer_index]->frame_pos.r + SCREEN_HEIGHT * prediction_size;
					std::cout << "J pressed, newFreeIndex:" << newFreeIndex << " rightmostcale = " << rightmost_scale << " leftmostcale = "<<leftmost_scale << std::endl;

				}

				// zoom out
				if (e.key.key == SDLK_K) {
					scale /= ZOOMING_FACTOR;

					auto newFreeIndex = layer_index + prediction_size;
					if (newFreeIndex >= layers.size())
						newFreeIndex -= layers.size();

					layer_index -= 1;
					if (layer_index < 0)
						layer_index = layers.size() - 1;
					leftmost_scale = leftmost_scale / ZOOMING_FACTOR;


					if (newFreeIndex == 0)
						rightmost_scale = layers.back()->scale;
					else
						rightmost_scale = layers[newFreeIndex - 1]->scale;
					auto center = position;
					center.i = center.i + (prediction_size * SCREEN_HEIGHT) - jobsize * side_jobs_imag;
					center.r = center.r - (prediction_size * SCREEN_WIDTH) + jobsize * side_jobs_real;
					layers[newFreeIndex]->scale = leftmost_scale;
					layers[newFreeIndex]->frame_pos.i = center.i / (2 << prediction_size) + jobsize * side_jobs_imag;
					layers[newFreeIndex]->frame_pos.r = center.r / (2 << prediction_size) - jobsize * side_jobs_imag;
					layers[newFreeIndex]->invalidate();

					for (auto job:layers[newFreeIndex]->jobs_inside())
						job_queue.push(job);
					job_cv.notify_all();
					position.i = layers[layer_index]->frame_pos.i - SCREEN_HEIGHT * prediction_size;
					position.r = layers[layer_index]->frame_pos.r + SCREEN_HEIGHT * prediction_size;

				}
			}
		}
		// render visible payloads on screen
		{
			 std::lock_guard<std::mutex> lock(result_mutex);

			// render on screen
			for (int real = -jobsize; real <= SCREEN_WIDTH; real += jobsize) {
				for (int imag = -jobsize; imag <= SCREEN_HEIGHT; imag += jobsize) {
					auto job = Job{{real + position.r, -imag + position.i}, scale};

					auto p = layers[layer_index]->get_payload(job);
					renderPayload(real, imag, p, offset);
				}
			}
		}

		SDL_RenderPresent(renderer);
		SDL_Delay(16); // ~60 FPS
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
	assert((SCREEN_HEIGHT / jobsize) %2 == 0);
	assert((SCREEN_WIDTH / jobsize) %2 == 0);
	assert(ZOOMING_FACTOR == 0.5);

	std::cout << "Lets start" << std::endl;

	for (auto & layer : layers) {
		layer = std::make_unique<FrameContainer>(FrameContainer());
	}
	std::cout << "Allocated" << std::endl;

	auto center = init_pos;
	center.i = center.i + (prediction_size * SCREEN_HEIGHT) - jobsize * side_jobs_imag;
	center.r = center.r - (prediction_size * SCREEN_WIDTH) + jobsize * side_jobs_real;
	std::cout << "Center" << center;
	auto scale = init_scale;

	for (int i = layer_index; i>=0; i--) {
		layers[i]->frame_pos.i = center.i + jobsize * side_jobs_imag;
		layers[i]->frame_pos.r = center.r - jobsize * side_jobs_real;
		layers[i]->scale = scale;

		scale /= ZOOMING_FACTOR;
		center.i /= 2;
		center.r /= 2;
	}

	leftmost_scale = layers[0]->scale;
	scale = init_scale;
	center = init_pos;
	center.i = center.i + (prediction_size * SCREEN_HEIGHT) - jobsize * side_jobs_imag;
	center.r = center.r - (prediction_size * SCREEN_WIDTH) + jobsize * side_jobs_real;
	for (size_t i = layer_index + 1; i < layers.size(); ++i) {
		std::cout << "Center" << center;

		scale *= ZOOMING_FACTOR;
		center.i *= 2;
		center.r *= 2;

		layers[i]->frame_pos.i = center.i + jobsize * side_jobs_imag;
		layers[i]->frame_pos.r = center.r - jobsize * side_jobs_real;
		layers[i]->scale = scale;

	}
	std::cout << layers[layer_index]->frame_pos << " <- looking at, next after zoom ->" << layers[layer_index + 1]->frame_pos;

	rightmost_scale = layers[layers.size()-1]->scale;
	std::cout << "Done populating with jobs" << std::endl;

	for (auto const &layer:layers)
		for (auto job:layer->jobs_inside())
			job_queue.push(job);
	std::cout << "Done populating with jobs" << std::endl;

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