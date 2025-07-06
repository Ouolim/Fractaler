#ifndef LAYERS_H
#define LAYERS_H

#include <array>

#include "constants.h"
#include "frameContainer.h"
#include "worker.h"

class Layers {
public:
  explicit Layers(WorkerContext &context);

  Layers(const Layers &) = delete;
  Layers(Layers &&) = delete;

  Layers &operator=(const Layers &) = delete;
  Layers &operator=(Layers &&) = delete;

  std::array<std::unique_ptr<FrameContainer>, layer_n> &get_layers() {
    return layers;
  }

  FrameContainer *get_layer() const { return layers[layer_index].get(); }

  void shift_left();
  void shift_right();
  void shift_up();
  void shift_down();
  void zoom_in(Point &position);
  void zoom_out(Point &position);
  payload get_payload_on_layer(Job &job) const;

private:
  std::array<std::unique_ptr<FrameContainer>, layer_n> layers;
  size_t layer_index = prediction_size;
  double leftmost_scale = 0, rightmost_scale = 0;

  WorkerContext &context;
};

#endif // LAYERS_H
