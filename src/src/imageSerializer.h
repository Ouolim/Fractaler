#ifndef FILEWRITER_H
#define FILEWRITER_H

#include "coloring.h"
#include "job.h"
#include "layers.h"
#include <iostream>

class ImageSerializer {
public:
  virtual ~ImageSerializer() = default;
  virtual void renderToFile(const Point &position, Layers &layers,
                            const ColoringInfo &color_context) = 0;

private:
  virtual void writeHeader(std::ostream &out, uint32_t width,
                           uint32_t height) = 0;
};

class BMPSerializer final : ImageSerializer {
public:
  void renderToFile(const Point &position, Layers &layers,
                    const ColoringInfo &color_context) override;

private:
  void writeHeader(std::ostream &out, uint32_t width, uint32_t height) override;
};

#endif // FILEWRITER_H
