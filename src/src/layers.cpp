#include <cassert>
#include <fstream>
#include <iostream>
#include <optional>
#include <thread>

#include "job.h"

#include "layers.h"

Layers::Layers(WorkerContext &context_) : context(context_) {
  // populate the q with starting jobs
  for (auto &layer : layers) {
    layer = std::make_unique<FrameContainer>(FrameContainer());
  }

  // create centers of frame_buffers zoomed out
  auto center = init_pos;
  center.setI(center.getI() + (prediction_size * SCREEN_HEIGHT) -
              jobsize * side_jobs_imag);
  center.setR(center.getR() - (prediction_size * SCREEN_WIDTH) +
              jobsize * side_jobs_real);
  auto scale = init_scale;

  for (int i = layer_index; i >= 0; i--) {
    layers[i]->frame_pos.setI(center.getI() + jobsize * side_jobs_imag);
    layers[i]->frame_pos.setR(center.getR() - jobsize * side_jobs_real);
    layers[i]->setScale(scale);

    scale /= ZOOMING_FACTOR;
    center.setI(center.getI() / 2);
    center.setR(center.getR() / 2);
  }
  leftmost_scale = layers[0]->getScale();

  // create centers of frame_buffers zoomed in
  scale = init_scale;
  center = init_pos;
  center.setI(center.getI() + (prediction_size * SCREEN_HEIGHT) -
              jobsize * side_jobs_imag);
  center.setR(center.getR() - (prediction_size * SCREEN_WIDTH) +
              jobsize * side_jobs_real);
  for (size_t i = layer_index + 1; i < layer_n; ++i) {
    scale *= ZOOMING_FACTOR;
    center.setI(center.getI() * 2);
    center.setR(center.getR() * 2);

    layers[i]->frame_pos.setI(center.getI() + jobsize * side_jobs_imag);
    layers[i]->frame_pos.setR(center.getR() - jobsize * side_jobs_real);
    layers[i]->setScale(scale);
  }

  rightmost_scale = layers[layer_n - 1]->getScale();

  std::lock_guard lock(context.job_mutex);
  for (auto const &layer : layers)
    for (auto job : layer->jobs_inside())
      context.job_queue.push(job);

  context.job_cv.notify_all();
  std::cout << "Done populating with jobs" << std::endl;
}

void Layers::shift_left() {
  // we need to shift_left each subsequent FrameContainer by 2^distance from now
  // see docs for details, its same with other directions
  auto times = 1;
  for (int i = 0; i <= prediction_size; ++i) {
    for (auto r : layers[(layer_index + i) % (layer_n)]->shift_left(times))
      context.job_queue.push(r);
    times *= 2;
  }
  context.job_cv.notify_all();
}

void Layers::shift_right() {
  auto times = 1;
  for (int i = 0; i <= prediction_size; ++i) {
    for (auto r : layers[(layer_index + i) % (layer_n)]->shift_right(times))
      context.job_queue.push(r);
    times *= 2;
  }
  context.job_cv.notify_all();
}

void Layers::shift_up() {
  auto times = 1;
  for (int i = 0; i <= prediction_size; ++i) {
    for (auto r : layers[(layer_index + i) % (layer_n)]->shift_up(times))
      context.job_queue.push(r);
    times *= 2;
  }
  context.job_cv.notify_all();
}

void Layers::shift_down() {
  auto times = 1;
  for (int i = 0; i <= prediction_size; ++i) {
    for (auto r : layers[(layer_index + i) % (layer_n)]->shift_down(times))
      context.job_queue.push(r);
    times *= 2;
  }
  context.job_cv.notify_all();
}

void Layers::zoom_in(Point &position) {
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
    leftmost_scale = layers[0]->getScale();
  else
    leftmost_scale = layers[newFreeIndex + 1]->getScale();

  // fix its position
  auto center = position;
  center.setI(center.getI() + (prediction_size * SCREEN_HEIGHT) -
              jobsize * side_jobs_imag);
  center.setR(center.getR() - (prediction_size * SCREEN_WIDTH) +
              jobsize * side_jobs_real);
  layers[newFreeIndex]->setScale(rightmost_scale);
  layers[newFreeIndex]->frame_pos.setI(center.getI() * (2 << prediction_size) +
                                       jobsize * side_jobs_imag);
  layers[newFreeIndex]->frame_pos.setR(center.getR() * (2 << prediction_size) -
                                       jobsize * side_jobs_imag);
  layers[newFreeIndex]->invalidate();

  // ship new jobs from it
  for (auto job : layers[newFreeIndex]->jobs_inside())
    context.job_queue.push(job);
  context.job_cv.notify_all();

  position.setI(layers[layer_index]->frame_pos.getI() -
                SCREEN_HEIGHT * prediction_size);
  position.setR(layers[layer_index]->frame_pos.getR() +
                SCREEN_HEIGHT * prediction_size);
  std::cout << "J pressed, newFreeIndex:" << newFreeIndex
            << " rightmostcale = " << rightmost_scale
            << " leftmostcale = " << leftmost_scale << std::endl;
}

void Layers::zoom_out(Point &position) {
  auto newFreeIndex = layer_index + prediction_size;
  if (newFreeIndex >= layers.size())
    newFreeIndex -= layers.size();

  if (layer_index == 0)
    layer_index = layers.size();
  layer_index -= 1;

  leftmost_scale = leftmost_scale / ZOOMING_FACTOR;

  if (newFreeIndex == 0)
    rightmost_scale = layers.back()->getScale();
  else
    rightmost_scale = layers[newFreeIndex - 1]->getScale();
  auto center = position;
  center.setI(center.getI() + (prediction_size * SCREEN_HEIGHT) -
              jobsize * side_jobs_imag);
  center.setR(center.getR() - (prediction_size * SCREEN_WIDTH) +
              jobsize * side_jobs_real);
  layers[newFreeIndex]->setScale(leftmost_scale);
  layers[newFreeIndex]->frame_pos.setI(center.getI() / (2 << prediction_size) +
                                       jobsize * side_jobs_imag);
  layers[newFreeIndex]->frame_pos.setR(center.getR() / (2 << prediction_size) -
                                       jobsize * side_jobs_imag);
  layers[newFreeIndex]->invalidate();

  for (auto job : layers[newFreeIndex]->jobs_inside())
    context.job_queue.push(job);
  context.job_cv.notify_all();
  position.setI(layers[layer_index]->frame_pos.getI() -
                SCREEN_HEIGHT * prediction_size);
  position.setR(layers[layer_index]->frame_pos.getR() +
                SCREEN_HEIGHT * prediction_size);
}

payload Layers::get_payload_on_layer(Job &job) const {
  return layers[layer_index]->get_payload(job);
};
