#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// A small sheet of pixels. Everything in the app is drawn on this.
// x counts from the left and y counts down from the top.
using Color = uint32_t;  // 0xRRGGBB

struct Canvas {
  const int W, H;
  std::vector<Color> pixels;
  Canvas(int wide, int tall) : W(wide), H(tall), pixels((size_t)wide * tall) {}

  void dot(int x, int y, Color c) {
    if (x >= 0 && y >= 0 && x < W && y < H) pixels[(size_t)y * W + x] = c;
  }
  void box(int x, int y, int w, int h, Color c);
  void oval(double x, double y, double across, double down, Color c);  // the middle, then half the width and height
  // A thick line with round ends that can get thinner along the way. Good for arms.
  void limb(double x0, double y0, double r0, double x1, double y1, double r1, Color c);
  // Capital letters, numbers and a few signs.
  void text(int x, int y, const std::string& words, Color c, int size = 1);
  void letter(int x, int y, char letter, Color c, int size = 1, bool upward = false);  // upward turns it to read from bottom to top
  static int text_width(const std::string& words, int size = 1) { return (int)words.size() * 6 * size - size; }
};
