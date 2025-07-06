#include "frameContainer.h"
#include "constants.h"
#include <cassert>
#include <vector>

/**
 * Implements looping list in real direction, fixes real index
 * @param real real index
 * @return fixed index
 */
static size_t fix_real(long int real) {
  assert(2 * container_width > real);
  assert(-2 * container_width < real);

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
  assert(2 * container_height > imag);
  assert(-container_height < imag);

  if (imag >= container_height)
    imag -= container_height;
  if (imag < 0)
    imag += container_height;
  return imag;
}

FrameContainer::FrameContainer(double scale)
    : offset_r(0), offset_i(0), scale(scale),
      valid(container_height * container_width, false),
      frame_buffer(container_height, std::vector<payload>(container_width)) {
  frame_pos = {-static_cast<long int>(prediction_size * SCREEN_WIDTH) +
                   init_pos.getR(),
               init_pos.getI() + prediction_size * SCREEN_HEIGHT};
}

void FrameContainer::invalidate() {
  std::fill(valid.begin(), valid.end(), false);
}

void FrameContainer::emplace_job(Job const &job, const payload &payload) {
  assert(job.getScale() == scale);
  // if in-bounds
  if (auto p = JobToIndex(job)) {
    valid[p->second * container_height + p->first] = true;
    frame_buffer[p->second][p->first] = payload;
  }
}

[[nodiscard]] payload FrameContainer::get_payload(const Job &job) const {
  auto p = JobToIndex(job);
  // job out of bounds should not be accessed
  assert(p);
  // if in-bounds
  if (valid[p->second * container_height + p->first])
    return frame_buffer[p->second][p->first];
  return {0};
}

[[nodiscard]] std::vector<Job> FrameContainer::jobs_inside() const {
  std::vector<Job> r{};
  r.reserve(container_height * container_width);
  for (int real = 0; real < container_width; ++real) {
    for (int imag = 0; imag < container_height; ++imag) {
      r.emplace_back(frame_pos.getR() + real * jobsize,
                     frame_pos.getI() - imag * jobsize, scale);
    }
  }
  return r;
}

std::vector<Job> FrameContainer::shift_right(size_t amount = 1) {
  std::vector<Job> r{};
  for (size_t i = 0; i < amount; ++i) {
    const auto newJobrR = frame_pos.getR() + container_width * jobsize;
    frame_pos.setR(frame_pos.getR() + jobsize);
    offset_r += 1;
    if (offset_r >= container_width)
      offset_r = 0;

    for (int imag = 0; imag < container_height; imag++)
      r.emplace_back(newJobrR, frame_pos.getI() - imag * jobsize, scale);
  }
  return r;
}

std::vector<Job> FrameContainer::shift_left(size_t amount) {
  std::vector<Job> r{};
  for (size_t i = 0; i < amount; ++i) {
    auto newJobrR = frame_pos.getR() - jobsize;
    frame_pos.setR(frame_pos.getR() - jobsize);
    offset_r -= 1;
    if (offset_r < 0)
      offset_r = container_width - 1;

    for (int imag = 0; imag < container_height; imag++)
      r.emplace_back(newJobrR, frame_pos.getI() - imag * jobsize, scale);
  }
  return r;
}

std::vector<Job> FrameContainer::shift_up(size_t amount) {
  std::vector<Job> r{};
  for (size_t i = 0; i < amount; ++i) {
    auto newJobrI = frame_pos.getI() + jobsize;
    frame_pos.setI(frame_pos.getI() + jobsize);
    offset_i -= 1;
    if (offset_i < 0)
      offset_i = container_height - 1;

    for (int real = 0; real < container_height; real++)
      r.emplace_back(frame_pos.getR() + real * jobsize, newJobrI, scale);
  }
  return r;
}

std::vector<Job> FrameContainer::shift_down(size_t amount) {
  std::vector<Job> r{};
  for (size_t i = 0; i < amount; ++i) {
    auto newJobrI = frame_pos.getI() - container_height * jobsize;
    frame_pos.setI(frame_pos.getI() - jobsize);
    offset_i += 1;
    if (offset_i >= container_height)
      offset_i = 0;

    for (int real = 0; real < container_height; real++)
      r.emplace_back(frame_pos.getR() + real * jobsize, newJobrI, scale);
  }
  return r;
}

[[nodiscard]] std::optional<std::pair<size_t, size_t>>
FrameContainer::JobToIndex(const Job &job) const {
  // out of saved bounds

  const Point &pos = job.getTopLeft();
  long int r = pos.getR();
  long int i = pos.getI();

  if (r < frame_pos.getR() ||
      (frame_pos.getR() + jobsize * container_width <= r))
    return std::nullopt;

  if (i > frame_pos.getI() ||
      frame_pos.getI() - jobsize * container_height >= i)
    return std::nullopt;

  // notice flipped signs in imag, because imaginary goes from positive to
  // negative
  auto real = (r - frame_pos.getR()) / jobsize + offset_r;
  auto imag = (frame_pos.getI() - i) / jobsize + offset_i;

  return std::make_pair(fix_real(real), fix_imag(imag));
}

[[nodiscard]] double FrameContainer::getScale() const { return scale; }

void FrameContainer::setScale(double s) { scale = s; }
