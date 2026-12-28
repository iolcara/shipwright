#pragma once
#include "../crew.h"
#include "canvas.h"

// What one ship and its crew look like at one moment. app.cpp fills this in from what really happened.
struct Ship {
  enum Doing { RESTING, HAMMERING, WAITING, CHEERING };  // waiting is for the hammer, when there's only one
  int workers = 0;
  int laid[PLANKS];     // how many frames ago each plank went on, or -1 if it isn't there yet
  int by[PLANKS] = {};  // who laid it
  Doing doing[CREW] = {};
  bool done = false;    // the sail goes up
  Ship() { for (int& age : laid) age = -1; }
};

struct Scene {
  static const int WIDTH = 480, HEIGHT = 196;
  Ship ships[2];
  int frame = 0;
};

// Draws the port at sunset, both ships and their crews.
void draw_scene(Canvas& canvas, const Scene& scene);
