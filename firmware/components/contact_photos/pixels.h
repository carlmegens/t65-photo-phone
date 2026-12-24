// RGB565 image operations: rotate, scale and crop to a circle.
// No ESP code in here, so it can be tested on a PC.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace esphome::contact_photos {

// Blends two RGB565 colors; weight 0 = a, 32 = b.
inline uint16_t blend(uint16_t a, uint16_t b, uint32_t weight) {
  constexpr uint32_t MASK = 0x07E0F81F;  // green on top, red and blue below: room to calculate
  const uint32_t x = (a | static_cast<uint32_t>(a) << 16) & MASK;
  const uint32_t y = (b | static_cast<uint32_t>(b) << 16) & MASK;
  const uint32_t r = ((x * (32 - weight) + y * weight + 0x02008010) >> 5) & MASK;
  return static_cast<uint16_t>(r | r >> 16);
}

// A quarter turn counterclockwise, because the screen is mounted a quarter turn clockwise.
inline void rotate_ccw(const uint16_t *source, uint16_t *target, int n) {
  for (int y = 0; y < n; y++) {
    for (int x = 0; x < n; x++)
      target[(n - 1 - x) * n + y] = source[y * n + x];
  }
}

// Scales a square image from n to m pixels (bilinear). With round, everything outside
// the circle turns black, with a soft edge.
inline void scale(const uint16_t *source, int n, uint16_t *target, int m, bool round) {
  struct Spot {
    int a, b;
    uint32_t w;
  };
  auto spot = [n, m](int i) {
    const float p = std::clamp((i + 0.5f) * n / m - 0.5f, 0.0f, static_cast<float>(n - 1));
    const int a = static_cast<int>(p);
    return Spot{a, std::min(a + 1, n - 1), static_cast<uint32_t>((p - a) * 32 + 0.5f)};
  };
  std::vector<Spot> columns(m);
  for (int x = 0; x < m; x++)
    columns[x] = spot(x);
  const float radius = m / 2.0f;
  for (int y = 0; y < m; y++) {
    const Spot py = spot(y);
    const uint16_t *above = source + py.a * n, *below = source + py.b * n;
    const float dy = y + 0.5f - radius;
    for (int x = 0; x < m; x++) {
      uint32_t coverage = 32;
      if (round) {
        const float dx = x + 0.5f - radius, dist2 = dx * dx + dy * dy;
        if (dist2 >= (radius + 0.5f) * (radius + 0.5f)) {
          *target++ = 0;
          continue;
        }
        if (dist2 > (radius - 0.5f) * (radius - 0.5f))
          coverage = static_cast<uint32_t>((radius + 0.5f - std::sqrt(dist2)) * 32);
      }
      const Spot &px = columns[x];
      uint16_t color = blend(blend(above[px.a], above[px.b], px.w), blend(below[px.a], below[px.b], px.w), py.w);
      if (coverage < 32)
        color = blend(0, color, coverage);
      *target++ = color;
    }
  }
}

}  // namespace esphome::contact_photos
