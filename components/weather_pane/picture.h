#pragma once
// One weather picture, drawn once to the size it has on the tile. LVGL then only copies it.
#include "images.h"
#include "esphome/components/smart_display/plugin_api.h"
#include <algorithm>

namespace esphome::weather_pane {

class Picture {
 public:
  // The size an image gets within a room, its shape kept.
  static void fit(const Image &image, int room_w, int room_h, int &w, int &h) {
    w = room_w;
    h = room_w * image.height / image.width;
    if (h > room_h) {
      h = room_h;
      w = room_h * image.width / image.height;
    }
    w = std::max(1, w);
    h = std::max(1, h);
  }

  // Every pixel is the mean of the image's pixels under it, so a small picture stays smooth.
  const lv_image_dsc_t *draw(const Image &image, int w, int h, bool light) {
    const uint32_t full = light ? 190 : 255;  // white clouds are light grey on a light card
    pixels_.resize(static_cast<size_t>(w) * h * 4);
    uint8_t *out = pixels_.data();
    for (int y = 0; y < h; ++y) {
      const int y1 = y * image.height / h, y2 = std::max(y1 + 1, ((y + 1) * image.height + h - 1) / h);
      for (int x = 0; x < w; ++x, out += 4) {
        const int x1 = x * image.width / w, x2 = std::max(x1 + 1, ((x + 1) * image.width + w - 1) / w);
        uint32_t sum[4] = {};
        for (int v = y1; v < y2; ++v)
          for (int u = x1; u < x2; ++u) {
            const uint8_t *c = image.palette + 4 * image.pixels[v * image.width + u];
            for (int i = 0; i < 4; ++i) sum[i] += c[i];
          }
        const uint32_t cover = sum[3], count = (y2 - y1) * (x2 - x1);
        // The palette's colours carry their opacity already; LVGL wants them without it.
        for (int i = 0; i < 3; ++i) out[2 - i] = cover ? std::min<uint32_t>(255, sum[i] * full / cover) : 0;
        out[3] = cover / count;
      }
    }
    image_ = {};
    image_.header.magic = LV_IMAGE_HEADER_MAGIC;
    image_.header.cf = LV_COLOR_FORMAT_ARGB8888;
    image_.header.w = w;
    image_.header.h = h;
    image_.header.stride = w * 4;
    image_.data = pixels_.data();
    image_.data_size = pixels_.size();
    return &image_;
  }

 private:
  tessera::List<uint8_t> pixels_;  // PSRAM
  lv_image_dsc_t image_{};
};

}  // namespace esphome::weather_pane
