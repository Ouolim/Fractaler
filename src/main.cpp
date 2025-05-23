#include <cassert>
#include <iostream>
#include <optional>
#include <fstream>
#include <thread>
#include <SDL3/SDL.h>

#include "src/SDLInterface.h"
#include "src/constants.h"
#include "src/worker.h"
#include "src/job.h"

// How many screens should we predict to each direction
constexpr int container_width = (SCREEN_WIDTH / jobsize) * (1 + 2*prediction_size);
constexpr int container_height = (SCREEN_HEIGHT / jobsize) * (1 + 2*prediction_size);

// how many jobs are there to each direction from center job
constexpr auto side_jobs_imag = ((SCREEN_HEIGHT * (1 + 2 * prediction_size))/jobsize) / 2;
constexpr auto side_jobs_real = ((SCREEN_WIDTH *  (1 + 2 * prediction_size))/jobsize) / 2;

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


	/**
	 * Invalidates all jobs in a layer
	 */
	void invalidate() {
		valid = std::vector<bool>(container_height * container_width);
	}

	/**
	 * Places coputed payload into the structure
	 * @param job coordinates of the payload
	 * @param payload computed pixels
	 */
	void emplace_job(Job const &job, const payload &payload) {
		assert(job.scale == scale);
		// if in-bounds
		if (auto p = JobToIndex(job)) {
			valid[p-> second * container_height + p->first] = true;
			frame_buffer[p->second][p->first] = payload;
		}
	}

	/**
	 * Returns appropriate payload from shifted coordinates
	 * @param job coordinates of the payload
	 * @return payload saved pixels
	 */
	[[nodiscard]] payload get_payload(const Job &job) const {
		auto p = JobToIndex(job);
		// job out of bounds should not be accessed
		assert(p);
		// if in-bounds
		if (valid[p->second*container_height + p-> first])
			return	frame_buffer[p->second][p->first];
		return {0};
	}

	/**
	* Implements looping list in real direction, fixes real index
	* @param real real index
	* @return fixed index
	*/

	static size_t fix_real(long int real) {
		assert(2*container_width > real);
		assert(-2*container_width < real);

		if (real >= container_width)
			real -= container_width;
		if (real < 0)
			real += container_width;
		return real;
	}

	/**
	* Implements looping list in imaginary direction, fixes imaginary index
	* @param imag imaginary index
	* @return fixed index
	*/
	static long int fix_imag(long int imag) {
		assert(2*container_height > imag);
		assert(-container_height < imag);

		if (imag >= container_height)
			imag -= container_height;
		if (imag < 0)
			imag += container_height;
		return imag;
	}

	/**
	* Generates job inside this layer
	* @return jobs to be computed
	*/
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

	/**
	* Shifts whole layer 1 job to the right, generated newly uncovered jobs
	* @param amount how many times should be shifted
	* @return jobs to be computed
	*/
	std::vector<Job> shift_right(size_t amount=1) {
		std::vector<Job> r{};
		for (size_t i =0; i<amount;++i) {
			const auto newJobrR = frame_pos.r + container_width * jobsize;
			frame_pos.r += jobsize;
			offset_r += 1;
			if (offset_r >= container_width)
				offset_r = 0;

			for (int imag = 0; imag < container_height; imag++)
				r.emplace_back(Job{newJobrR, frame_pos.i - imag * jobsize, scale});
		}
		return r;
	}

	/**
	* Shifts whole layer 1 job to the left, generated newly uncovered jobs
	* @param amount how many times should be shifted
	* @return jobs to be computed
	*/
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

	/**
	* Shifts whole layer 1 job up, generated newly uncovered jobs
	* @param amount how many times should be shifted
	* @return jobs to be computed
	*/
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

	/**
	* Shifts whole layer 1 job down, generated newly uncovered jobs
	* @param amount how many times should be shifted
	* @return jobs to be computed
	*/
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
	/**
	 * Converts a Job's top-left coordinate to an index in the job container grid.
	 * @param job The Job whose top-left position is to be mapped.
	 * @return pair of numbers to index withm std::nullopt when out of bounds
	 */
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
size_t layer_index = prediction_size;
double leftmost_scale, rightmost_scale;

/**
 * Helper function for generating header to BMP file
 * @param out reference to output
 */

static void writeBMPHeader(std::ofstream& out) {
	// SOURCE: internet thread, BMP specification
    const int rowSize = (SCREEN_WIDTH * 3);  // pad to multiple of 4
    const int pixelDataSize = rowSize * SCREEN_HEIGHT;
    const int fileSize = 14 + 40 + pixelDataSize;

    // --- FILE HEADER (14 bytes) ---
    out.put('B');
    out.put('M');

    // File size (4 bytes)
    out.write(reinterpret_cast<const char*>(&fileSize), 4);

    // Reserved (4 bytes)
    uint32_t reserved = 0;
    out.write(reinterpret_cast<const char*>(&reserved), 4);

    // Pixel data offset (4 bytes) = 14 (file header) + 40 (info header)
    uint32_t offset = 54;
    out.write(reinterpret_cast<const char*>(&offset), 4);

    // --- INFO HEADER (40 bytes) ---
    uint32_t infoHeaderSize = 40;
    out.write(reinterpret_cast<const char*>(&infoHeaderSize), 4);

    // Image width (4 bytes)
    out.write(reinterpret_cast<const char*>(&SCREEN_WIDTH), 4);

    // Image height (4 bytes) — positive = bottom-up
    out.write(reinterpret_cast<const char*>(&SCREEN_HEIGHT), 4);

    // Planes (2 bytes) — must be 1
    uint16_t planes = 1;
    out.write(reinterpret_cast<const char*>(&planes), 2);

    // Bits per pixel (2 bytes) — 24 for RGB
    uint16_t bpp = 24;
    out.write(reinterpret_cast<const char*>(&bpp), 2);

    // Compression (4 bytes) — 0 = BI_RGB = no compression
    uint32_t compression = 0;
    out.write(reinterpret_cast<const char*>(&compression), 4);

    // Image size (4 bytes) — can be 0 for uncompressed BMPs
    out.write(reinterpret_cast<const char*>(&pixelDataSize), 4);

    // Horizontal resolution (4 bytes) — pixels per meter (2835 ≈ 72 DPI)
    uint32_t hres = 2835;
    out.write(reinterpret_cast<const char*>(&hres), 4);

    // Vertical resolution (4 bytes)
    uint32_t vres = 2835;
    out.write(reinterpret_cast<const char*>(&vres), 4);

    // Colors in palette (4 bytes) — 0 = default (2^bpp)
    uint32_t colors = 0;
    out.write(reinterpret_cast<const char*>(&colors), 4);

    // Important colors (4 bytes) — 0 = all
    uint32_t important = 0;
    out.write(reinterpret_cast<const char*>(&important), 4);
}

/**
 * Writes currently visible screen to file named output.bmp
 * @param position Top left corner of current view
 * @param scale current scale
 */
void renderToFile(const Point &position, double scale) {
	std::ofstream out("example_run.bmp", std::ios::binary);
	writeBMPHeader(out);
	for (int joby = (SCREEN_HEIGHT / jobsize) - 1 ; joby >= 0; --joby) {
		// get all relevant payloads
		std::vector<payload> payloads;
		for (int jobx = 0; jobx < (SCREEN_WIDTH / jobsize); ++jobx) {
			Job job{position.r + jobx * jobsize, position.i - joby * jobsize, scale};
			payloads.emplace_back(layers[layer_index]->get_payload(job));
		}
		// now loop through each payload and extract appropriate line
		for (int line = jobsize - 1; line >= 0; --line) {
			for (auto payl:payloads) {
				for (int pixel = 0;pixel<jobsize;pixel++) {
					auto [r, g, b] = escape_color(payl[pixel * jobsize + line]);
					out.put(b);
					out.put(g);
					out.put(r);
				}
			}
		}
	}
	out.close();
}
/**
 * Main loop of the running application
 *
 * In each run:
 *  - inserts computed jobs into FrameContainer accordingly
 *  - handles user input
 *  - draws fractal on screen
 */
void sdlMainLoop() {
	// initial position
	Point position = init_pos;
	double scale = init_scale;

	bool running = true;
	while (running) {
		std::cout << "Jobs left in q: " << job_queue.size() << "\n";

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
		// handle events
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_EVENT_QUIT)
				running = false;

			if (e.type == SDL_EVENT_KEY_DOWN) {
				// shift left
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

				// shift right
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

				//shift up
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

				// shift down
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

					// new frame_container has freed and should be now the lowest
					auto newFreeIndex = layer_index - prediction_size;
					if (layer_index < prediction_size)
						newFreeIndex = (layer_index + layers.size()) - prediction_size;

					layer_index += 1;
					if (layer_index >= layers.size())
						layer_index = 0;

					rightmost_scale = rightmost_scale * ZOOMING_FACTOR;

					// we cant just divide leftmost_scale, because floats are not precise enough
					if (newFreeIndex == layers.size() - 1)
						leftmost_scale = layers[0]->scale;
					else
						leftmost_scale = layers[newFreeIndex + 1]->scale;

					// fix its position
					auto center = position;
					center.i = center.i + (prediction_size * SCREEN_HEIGHT) - jobsize * side_jobs_imag;
					center.r = center.r - (prediction_size * SCREEN_WIDTH) + jobsize * side_jobs_real;
					layers[newFreeIndex]->scale = rightmost_scale;
					layers[newFreeIndex]->frame_pos.i = center.i * (2 << prediction_size) + jobsize * side_jobs_imag;
					layers[newFreeIndex]->frame_pos.r = center.r * (2 << prediction_size) - jobsize * side_jobs_imag;
					layers[newFreeIndex]->invalidate();

					// ship new jobs from it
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

					if (layer_index == 0)
						layer_index = layers.size();
					layer_index -= 1;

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

				// print picture
				if (e.key.key == SDLK_P) {
					renderToFile(position, scale);
				}

				if (e.key.key == SDLK_R) {
					hue_offset = std::abs(std::sin(3.1415926 * hue_offset*hue_offset + 171.23333))*360;
					saturation = std::abs(std::sin(12.9898 * saturation*value + 78.233));
					value = std::abs(std::sin(12.9898 * value*saturation + 78.233));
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
					renderPayload(real, imag, p);
				}
			}
		}

		SDL_RenderPresent(renderer);
		SDL_Delay(16); // hopefully ~60 FPS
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
	// widht and height must be multiples of jobsize
	assert(SCREEN_WIDTH % jobsize == 0);
	assert(SCREEN_HEIGHT % jobsize == 0);

	// center of the screen must be on the boudary of jobs
	assert((SCREEN_HEIGHT / jobsize) %2 == 0);
	assert((SCREEN_WIDTH / jobsize) %2 == 0);

	// core functionality
	assert(ZOOMING_FACTOR == 0.5);

	// populate the q with starting jobs
	std::cout << "Lets start" << std::endl;
	for (auto & layer : layers) {
		layer = std::make_unique<FrameContainer>(FrameContainer());
	}

	// create centers of frame_buffers zoomed out
	auto center = init_pos;
	center.i = center.i + (prediction_size * SCREEN_HEIGHT) - jobsize * side_jobs_imag;
	center.r = center.r - (prediction_size * SCREEN_WIDTH) + jobsize * side_jobs_real;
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

	// create centers of frame_buffers zoomed in
	scale = init_scale;
	center = init_pos;
	center.i = center.i + (prediction_size * SCREEN_HEIGHT) - jobsize * side_jobs_imag;
	center.r = center.r - (prediction_size * SCREEN_WIDTH) + jobsize * side_jobs_real;
	for (size_t i = layer_index + 1; i < layers.size(); ++i) {
		scale *= ZOOMING_FACTOR;
		center.i *= 2;
		center.r *= 2;

		layers[i]->frame_pos.i = center.i + jobsize * side_jobs_imag;
		layers[i]->frame_pos.r = center.r - jobsize * side_jobs_real;
		layers[i]->scale = scale;

	}
	rightmost_scale = layers[layers.size()-1]->scale;

	// create jobs from frame buffers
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
	sdlMainLoop();
	close();
	return 0;
}