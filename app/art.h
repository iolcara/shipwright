#pragma once
#include "canvas.h"
#include <initializer_list>

// The look every app shares: the colors, the dithering, the outlined shapes and the crew.
const Color DARK = 0x231c22, CREAM = 0xe2d3b0, BRONZE = 0xc08a3c;

struct Spot { double x, y; };

// Old games faked extra colors by checkering two of them. This decides which one a pixel gets.
bool dither(int x, int y, double amount);

// The same "random" number (0 to 65535) every time for the same input, so the picture never jumps around.
int scatter(int n);

// One stroke of a thick line: where it starts and ends, and how thick it is at each end
struct Stroke { double x0, y0, r0, x1, y1, r1; };

// Draws strokes as one shape with a dark edge around the outside.
void shape(Canvas& canvas, Color c, std::initializer_list<Stroke> strokes, double edge = 0.8);

enum Hat { NO_HAT, BAND, CAP, MITRE };
enum Clothes { TUNIC, ROBE, TROUSERS, SKIRT };
struct Look {
  Color skin, tunic, hair; bool beard; Hat hat;
  Clothes clothes = TUNIC;
  Color lower = 0;  // the trousers or skirt
  Color trim = 0;   // a collar and a stripe down the front of a robe. 0 is none.
};
extern const Look LOOKS[8];  // the crew: this table is all that tells them apart

struct Pose {
  int facing = 1;     // 1 for right and -1 for left
  double stride = 0;  // where they are in a running step. 1 is two full paces.
  bool running = false, cheering = false;
};

// Draws a person standing at "feet". At size 1 they're 24 pixels tall.
void draw_person(Canvas& canvas, Spot feet, double size, const Look& look, const Pose& pose);
