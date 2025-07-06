#include <cstdint>
#include <fstream>
#include <memory>
#include <vector>

#include "coloring.h"
#include "constants.h"
#include "imageSerializer.h"
#include "layers.h"

void BMPSerializer::renderToFile(const Point &position, Layers &layers,
                                 const ColoringInfo &color_context) {
  auto scale = layers.get_layer()->getScale();

  std::ofstream out("example_run.bmp", std::ios::binary);
  if (!out) {
    throw std::runtime_error("Failed to write BMP header");
  }
  writeHeader(out, SCREEN_WIDTH, SCREEN_HEIGHT);
  for (int joby = (SCREEN_HEIGHT / jobsize) - 1; joby >= 0; --joby) {
    // get all relevant payloads
    std::vector<payload> payloads;
    for (int jobx = 0; jobx < (SCREEN_WIDTH / jobsize); ++jobx) {
      Job job{position.getR() + jobx * jobsize,
              position.getI() - joby * jobsize, scale};
      payloads.emplace_back(layers.get_payload_on_layer(job));
    }
    // now loop through each payload and extract appropriate line
    const int rawRowSize = SCREEN_WIDTH * 3;
    const int paddedRowSize = ((rawRowSize + 3) / 4) * 4;
    const int paddingSize = paddedRowSize - rawRowSize;

    for (int line = jobsize - 1; line >= 0; --line) {
      for (auto payl : payloads) {
        for (int pixel = 0; pixel < jobsize; ++pixel) {
          auto [r, g, b] = color_context.escape_color(
              payl[pixel * jobsize + line], MAX_ITERATIONS);
          out.put(b);
          out.put(g);
          out.put(r);
        }
      }
      for (int pad = 0; pad < paddingSize; ++pad) {
        out.put(0);
      }
    }
  }
  out.close();
}

void BMPSerializer::writeHeader(std::ostream &out, uint32_t width,
                                uint32_t height) {
  // SOURCE: internet thread, BMP specification
  const int rowSize = ((width * 3 + 3) / 4) * 4;
  const int pixelDataSize = rowSize * height;
  const int fileSize = 14 + 40 + pixelDataSize;

  // --- FILE HEADER (14 bytes) ---
  out.put('B');
  out.put('M');

  // File size (4 bytes)
  out.write(reinterpret_cast<const char *>(&fileSize), 4);

  // Reserved (4 bytes)
  uint32_t reserved = 0;
  out.write(reinterpret_cast<const char *>(&reserved), 4);

  // Pixel data offset (4 bytes) = 14 (file header) + 40 (info header)
  uint32_t offset = 54;
  out.write(reinterpret_cast<const char *>(&offset), 4);

  // --- INFO HEADER (40 bytes) ---
  uint32_t infoHeaderSize = 40;
  out.write(reinterpret_cast<const char *>(&infoHeaderSize), 4);

  // Image width (4 bytes)
  out.write(reinterpret_cast<const char *>(&width), 4);

  // Image height (4 bytes) — positive = bottom-up
  out.write(reinterpret_cast<const char *>(&height), 4);

  // Planes (2 bytes) — must be 1
  uint16_t planes = 1;
  out.write(reinterpret_cast<const char *>(&planes), 2);

  // Bits per pixel (2 bytes) — 24 for RGB
  uint16_t bpp = 24;
  out.write(reinterpret_cast<const char *>(&bpp), 2);

  // Compression (4 bytes) — 0 = BI_RGB = no compression
  uint32_t compression = 0;
  out.write(reinterpret_cast<const char *>(&compression), 4);

  // Image size (4 bytes) — can be 0 for uncompressed BMPs
  out.write(reinterpret_cast<const char *>(&pixelDataSize), 4);

  // Horizontal resolution (4 bytes) — pixels per meter (2835 ≈ 72 DPI)
  uint32_t hres = 2835;
  out.write(reinterpret_cast<const char *>(&hres), 4);

  // Vertical resolution (4 bytes)
  uint32_t vres = 2835;
  out.write(reinterpret_cast<const char *>(&vres), 4);

  // Colors in palette (4 bytes) — 0 = default (2^bpp)
  uint32_t colors = 0;
  out.write(reinterpret_cast<const char *>(&colors), 4);

  // Important colors (4 bytes) — 0 = all
  uint32_t important = 0;
  out.write(reinterpret_cast<const char *>(&important), 4);
}