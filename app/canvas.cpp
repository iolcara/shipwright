// The basic drawing tools: boxes, rounded shapes and letters.
#include "canvas.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// Each letter is 7 rows of 5 pixels. Each number's bits say which pixels are on.
static const char* LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:'-&,?";
static const unsigned char FONT[][7] = {
  {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
  {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16}, {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
  {14,4,4,4,4,4,14},      {7,2,2,2,2,18,12},      {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
  {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
  {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17}, {15,16,16,14,1,1,30},   {31,4,4,4,4,4,4},
  {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},  {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
  {17,17,10,4,4,4,4},     {31,1,2,4,8,16,31},
  {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},      {14,17,1,6,8,16,31},    {14,17,1,6,1,17,14},
  {2,6,10,18,31,2,2},     {31,16,30,1,1,17,14},   {6,8,16,30,17,17,14},   {31,1,2,4,8,8,8},
  {14,17,17,14,17,17,14}, {14,17,17,15,1,2,12},
  {0,0,0,0,0,12,12}, {0,12,12,0,12,12,0}, {4,4,8,0,0,0,0}, {0,0,0,14,0,0,0}, {8,20,20,8,21,18,13},
  {0,0,0,0,12,4,8}, {14,17,1,6,4,0,4},
};

void Canvas::box(int x, int y, int w, int h, Color c) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) dot(i, j, c);
}

void Canvas::oval(double x, double y, double across, double down, Color c) {
  for (int j = (int)std::floor(y - down); j <= y + down; j++)
    for (int i = (int)std::floor(x - across); i <= x + across; i++) {
      double dx = (i - x) / across, dy = (j - y) / down;
      if (dx*dx + dy*dy <= 1) dot(i, j, c);
    }
}

void Canvas::limb(double x0, double y0, double r0, double x1, double y1, double r1, Color c) {
  // Overlapping circles, less than a pixel apart
  int steps = 1 + 2 * (int)std::max(std::abs(x1 - x0), std::abs(y1 - y0));
  for (int i = 0; i <= steps; i++) {
    double t = double(i) / steps, r = r0 + (r1 - r0) * t;
    oval(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, r, r, c);
  }
}

void Canvas::letter(int x, int y, char which, Color c, int size, bool upward) {
  const char* found = std::strchr(LETTERS, which);  // letters that aren't in the font are left blank
  if (!found || !which) return;
  for (int row = 0; row < 7; row++)
    for (int col = 0; col < 5; col++)
      if (FONT[found - LETTERS][row] >> (4 - col) & 1) box(x + (upward ? row : col) * size, y + (upward ? 4 - col : row) * size, size, size, c);
}

void Canvas::text(int x, int y, const std::string& words, Color c, int size) {
  for (char which : words) { letter(x, y, which, c, size); x += 6 * size; }
}
