#ifndef FRAMECONTAINER_H
#define FRAMECONTAINER_H

#include "constants.h"
#include "job.h"
#include <optional>
#include <vector>

// How many screens should we predict to each direction
constexpr static int container_width =
    (SCREEN_WIDTH / jobsize) * (1 + 2 * prediction_size);
constexpr static int container_height =
    (SCREEN_HEIGHT / jobsize) * (1 + 2 * prediction_size);

// how many jobs are there to each direction from center job
constexpr static auto side_jobs_imag =
    ((SCREEN_HEIGHT * (1 + 2 * prediction_size)) / jobsize) / 2;
constexpr static auto side_jobs_real =
    ((SCREEN_WIDTH * (1 + 2 * prediction_size)) / jobsize) / 2;

class FrameContainer {
public:
  explicit FrameContainer(const double scale = 0);

  // position of top left corner in multiples of scale at the start of the
  // program
  Point frame_pos;
  /**
   * Invalidates all jobs in a layer
   */
  void invalidate();

  /**
   * Places computed payload into the structure
   * @param job coordinates of the payload
   * @param payload computed pixels
   */
  void emplace_job(Job const &job, const payload &payload);

  /**
   * Returns appropriate payload from shifted coordinates
   * @param job coordinates of the payload
   * @return payload saved pixels
   */

  [[nodiscard]] payload get_payload(const Job &job) const;

  /**
   * Generates job inside this layer
   * @return jobs to be computed
   */
  [[nodiscard]] std::vector<Job> jobs_inside() const;

  /**
   * Shifts whole layer 1 job to the right, generated newly uncovered jobs
   * @param amount how many times should be shifted
   * @return jobs to be computed
   */
  std::vector<Job> shift_right(size_t amount);

  /**
   * Shifts whole layer 1 job to the left, generated newly uncovered jobs
   * @param amount how many times should be shifted
   * @return jobs to be computed
   */
  std::vector<Job> shift_left(size_t amount);

  /**
   * Shifts whole layer 1 job up, generated newly uncovered jobs
   * @param amount how many times should be shifted
   * @return jobs to be computed
   */
  std::vector<Job> shift_up(size_t amount);

  /**
   * Shifts whole layer 1 job down, generated newly uncovered jobs
   * @param amount how many times should be shifted
   * @return jobs to be computed
   */
  std::vector<Job> shift_down(size_t amount = 1);

  [[nodiscard]] double getScale() const;

  void setScale(double s);

private:
  int offset_r;
  int offset_i;
  double scale;
  std::vector<bool> valid =
      std::vector<bool>(container_height * container_width);
  std::vector<std::vector<payload>> frame_buffer;

  /**
   * Converts a Job's top-left coordinate to an index in the job container grid.
   * @param job The Job whose top-left position is to be mapped.
   * @return pair of numbers to index with, std::nullopt when out of bounds
   */
  [[nodiscard]] std::optional<std::pair<size_t, size_t>>
  JobToIndex(const Job &job) const;
};

#endif // FRAMECONTAINER_H
