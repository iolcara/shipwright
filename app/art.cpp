// The dithering, the outlined shapes and the crew, shared by every app.
#include "art.h"
#include <algorithm>
#include <cmath>

static const double PI = 3.14159265358979;

// Old games faked extra colors by checkering two of them. This decides which one a pixel gets.
bool dither(int x, int y, double amount) {
  static const int grid[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  return amount * 16 > grid[y & 3][x & 3] + 0.5;
}

// The same "random" number every time for the same input, so the picture never jumps around.
// The big numbers have no meaning. They just stir the bits well.
int scatter(int n) { unsigned x = (unsigned)n * 2654435761u; x ^= x >> 15; x *= 2246822519u; return (x ^ x >> 13) & 0xFFFF; }

// Draws strokes as one shape with a dark edge around the outside. The edges all go first,
// so where two strokes meet, no line shows between them.
void shape(Canvas& canvas, Color c, std::initializer_list<Stroke> strokes, double edge) {
  for (const Stroke& k : strokes) canvas.limb(k.x0, k.y0, k.r0 + edge, k.x1, k.y1, k.r1 + edge, DARK);
  for (const Stroke& k : strokes) canvas.limb(k.x0, k.y0, k.r0, k.x1, k.y1, k.r1, c);
}

// ---- The people. There's one way to draw a person, and this table is all that tells them apart. ----

const Look LOOKS[8] = {
  {0xb87848, 0xa8482f, 0x3a2620, true, BAND},     // the sailor with the reel in Knots. He runs the rows.
  {0x925a38, 0x34686f, 0x8a5a34, true, CAP},      // the sailor with the rope in Knots. He runs the columns.
  {0xd9a878, 0xc79a4a, 0x6b4428, false, NO_HAT},  // the rest of the crew
  {0x6e4228, 0x8a9a5a, 0x1f1a1c, true, NO_HAT},
  {0xc98f60, 0x6f5a86, 0xb8743a, true, BAND},
  {0xb87848, 0xd8c79c, 0x2a2226, false, CAP},
  {0x84502f, 0xb5662f, 0x3a2620, false, BAND},
  {0xe0b48c, 0x4a6a8c, 0xd0a860, true, NO_HAT},
};

// Why one function for everyone: a fix or a new pose works for the whole town at once. Only the Look tells people apart.
// Draws a person standing at "feet". At size 1 they're 24 pixels tall.
void draw_person(Canvas& canvas, Spot feet, double size, const Look& look, const Pose& pose) {
  double swing = pose.running ? std::sin(pose.stride * 2 * PI) : 0, lean = pose.running ? 1.6 : 0;
  // at() turns "this far forward of the feet and this far up" into a place on the canvas, whichever way they face.
  // stroke() makes one thick line between two such places. Both scale with the person's size.
  auto at = [&](double forward, double up) { return Spot{feet.x + pose.facing * forward * size, feet.y - up * size}; };
  auto stroke = [&](Spot a, double r0, Spot b, double r1) { return Stroke{a.x, a.y, r0 * size, b.x, b.y, r1 * size}; };
  auto arm = [&](double side) {
    Spot hand = pose.cheering ? at(side * 5, 25) : pose.running ? at(lean + 4 * side * swing + 2, 12) : at(side * 3.6, 9);
    shape(canvas, look.skin, {stroke(at(lean + side * 2, 16), 1.2, hand, 1)});
  };
  canvas.oval(feet.x, feet.y, 5 * size, 1.4 * size, 0x4a5a34);  // shadow
  arm(-1);
  if (look.clothes != ROBE)
    for (int side : {-1, 1}) shape(canvas, look.clothes == TROUSERS ? look.lower : look.skin, {stroke(at(0, 8), 1.4, at(side * (1.8 + 3.4 * swing), 0.8 + std::max(0.0, side * swing) * 2), 1)});
  if (look.clothes == SKIRT) shape(canvas, look.lower, {stroke(at(0, 9.5), 2.8, at(0, 6.5), 3.8)});
  if (look.clothes == ROBE) shape(canvas, look.tunic, {stroke(at(lean, 15.5), 2.8, at(0, 3.2), 3.8)});
  else shape(canvas, look.tunic, {stroke(at(lean, 15.5), 2.8, at(0, look.clothes == TUNIC ? 8 : 10), 3.2)});
  if (look.clothes == TUNIC) canvas.limb(at(-2.6, 10.6).x, feet.y - 10.6 * size, 0.6, at(2.8, 10.6).x, feet.y - 10.6 * size, 0.6, 0x5a3426);  // belt
  if (look.trim) canvas.limb(at(lean, 17).x, feet.y - 17 * size, 0.7 * size, at(0, look.hat == MITRE ? 1 : 16).x, feet.y - (look.hat == MITRE ? 1 : 16) * size, 0.7 * size, look.trim);
  Spot head = at(lean, 20.5);
  shape(canvas, look.hair, {stroke(head, 2.9, at(lean - 0.6, 21.4), 2.7)});
  canvas.oval(head.x + pose.facing * size, head.y + 0.4 * size, 2 * size, 2.3 * size, look.skin);
  if (look.beard) canvas.oval(head.x + pose.facing * size, head.y + 2.2 * size, 2 * size, 1.4 * size, look.hair);
  if (look.hat == CAP) shape(canvas, BRONZE, {stroke(at(lean, 22.2), 2.4, at(lean - 0.4, 24.6), 0.8)}, 0.5);
  if (look.hat == BAND) canvas.limb(at(lean - 2.8, 21.4).x, at(0, 21.4).y, 0.6, at(lean + 2.8, 22).x, at(0, 22).y, 0.6, CREAM);
  if (look.hat == MITRE) {
    shape(canvas, CREAM, {stroke(at(lean, 23), 2.3, at(lean, 25), 2.1), stroke(at(lean, 25), 2.1, at(lean, 28.5), 0.4)}, 0.6);
    canvas.limb(at(lean, 22.5).x, at(0, 22.5).y, 0.6 * size, at(lean, 27.5).x, at(0, 27.5).y, 0.5 * size, BRONZE);
  }
  arm(1);
}
