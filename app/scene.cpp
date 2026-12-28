// The port at sunset, the two ships, and the crews that build them.
#include "scene.h"
#include "art.h"
#include <algorithm>
#include <cmath>

static const Color WOOD = 0xa8713e, WOOD_DARK = 0x93602f, RIB = 0x6b4428, TRIM = 0x2f6f78, SEA = 0x3d7f8a, RED = 0xb8433a, POLE = 0xc99a55;

// ---- The port. None of this ever changes. ----

static void shed(Canvas& c, int x, int y, int w, int h, int doors) {
  c.box(x - 1, y - 1, w + 2, h + 2, DARK);
  c.box(x, y, w, h / 2, 0x8c9aa2);
  for (int i = 0; i < w; i += 3) c.box(x + i, y, 1, h / 2, 0x9fb0b8);
  c.box(x, y + h / 2, w, h - h / 2, 0x7a8890);
  c.box(x, y + h / 2, w, 1, CREAM);
  int each = (w - 8) / doors, top = y + h / 2 + 5, tall = h - h / 2 - 5;
  for (int i = 0; i < doors; i++) {
    c.box(x + 6 + i * each, top, each - 5, tall, 0x59656e);
    for (int j = 0; j < tall; j += 3) c.box(x + 6 + i * each, top + j, each - 5, 1, 0x4a555d);
  }
}

// A little racing boat that flies above the water on thin legs
static void racer(Canvas& c, int x, int y, Color sail, Color stripe) {
  for (int i = 0; i < 16; i++) c.box(x - i / 5, y - i, i < 12 ? 2 + i / 4 : 5 - (i - 10) / 2, 1, i % 6 < 3 ? sail : stripe);
  c.box(x - 6, y + 1, 13, 1, DARK);
  c.dot(x - 2, y + 3, DARK); c.dot(x + 3, y + 3, DARK);
  c.box(x - 16, y + 4, 9, 1, 0xd8ece8);
}

// The ship they came home in. It won't sail again.
static void old_ship(Canvas& c, int x, int y) {
  for (int i = 0; i <= 30; i++) {
    double u = std::abs(i / 15.0 - 1);
    for (int j = (int)(y - 7 - 5 * u * u * u); j <= y - 5 * u * u * u * u; j++) c.dot(x + i, j, scatter(i / 4 + j * 3) % 5 == 0 ? SEA : 0x6e5a48);
  }
  c.box(x + 15, y - 22, 1, 16, 0x5a463a); c.box(x + 10, y - 19, 8, 1, 0x5a463a);
  c.box(x + 11, y - 18, 3, 5, 0xb9ab8c); c.box(x + 16, y - 18, 2, 3, 0xb9ab8c);
}

static void water(Canvas& c, int from, int to, Color light) {
  for (int y = from; y < to; y++)
    for (int x = 0; x < c.W; x++) c.dot(x, y, y % 2 && scatter(x / 6 + y * 53) % 21 == 0 ? 0xa8d8d0 : dither(x, y, double(y - from) / (to - from)) ? light : SEA);
}

static Canvas draw_port() {
  Canvas c(Scene::WIDTH, Scene::HEIGHT);
  for (int y = 0; y < 40; y++) for (int x = 0; x < c.W; x++) c.dot(x, y, dither(x, y, y / 40.0) ? 0xf0cf9a : 0xe39f6e);
  c.oval(330, 38, 13, 13, 0xfff0c0);
  water(c, 38, 71, 0x4f949a);
  for (int y = 39; y < 70; y++) for (int x = 300; x < 360; x++) if (std::abs(x - 330) < 4 + (y - 38) / 3 && scatter(x / 3 + y * 7) % 3 == 0) c.dot(x, y, 0xffe6b0);
  old_ship(c, 176, 62);
  racer(c, 238, 52, 0x2f7a4a, 0xe8b64a);
  racer(c, 268, 58, RED, CREAM);
  for (int y = 70; y < 176; y++) for (int x = 0; x < c.W; x++) c.dot(x, y, dither(x, y, 0.15 + scatter(x / 9 + y / 5 * 131) % 100 / 200.0) ? 0xb0a78e : 0xa59b82);  // gravel
  c.box(0, 70, c.W, 1, 0xe8d9a8); c.box(0, 71, c.W, 1, 0x6e6552);
  shed(c, 6, 44, 74, 38, 3); shed(c, 86, 52, 48, 28, 2); shed(c, 392, 40, 82, 42, 3);
  // The crane
  c.box(360, 20, 3, 62, DARK); c.box(374, 20, 3, 62, DARK); c.box(360, 46, 17, 2, BRONZE);
  c.box(304, 17, 92, 4, BRONZE); c.box(304, 21, 92, 1, DARK);
  c.box(314, 21, 1, 14, DARK); c.box(305, 35, 19, 3, WOOD); c.box(305, 38, 19, 1, DARK);
  water(c, 176, Scene::HEIGHT, 0x58a0a2);
  c.box(0, 176, c.W, 1, 0xe8d9a8);
  return c;
}

// ---- The ships ----

static const int LEFT[2] = {22, 264}, LONG = 190, BASE = 150, ROWS = 6, ACROSS = PLANKS / ROWS;

// The curve of the top edge and of the bottom. "along" goes from 0 at the back to 1 at the front.
static double top_edge(double along) { double u = 2 * along - 1; return BASE - 40 - 20 * std::pow(std::abs(u), 3.2) - (u > 0 ? 6 * u * u : 0); }
static double bottom(double along) { return BASE - 30 * std::pow(std::abs(2 * along - 1), 6); }

static const Look& look_of(const Ship& ship, int worker) { return LOOKS[ship.workers == 1 ? 1 : worker % 8]; }

static void draw_sail(Canvas& c, int x) {
  shape(c, RIB, {{(double)x, BASE - 40.0, 1.6, (double)x, BASE - 104.0, 1.1}});
  for (int i = -33; i <= 33; i++) {
    int sag = (int)std::lround(2.5 * std::cos(i / 33.0 * 1.57));
    for (int j = 0; j < 38; j++) c.dot(x + i, BASE - 98 + sag + j, j == 0 || j == 37 || std::abs(i) == 33 ? DARK : (i + 33) / 10 % 2 ? RED : CREAM);
  }
  shape(c, RIB, {{x - 36.0, BASE - 99.0, 1, x + 36.0, BASE - 99.0, 1}});
}

static void draw_hull(Canvas& c, const Ship& ship, int left) {
  auto at = [&](double along) { return left + along * LONG; };
  for (int i = 0; i < 9; i++) { c.box((int)at(0.08 + i * 0.105) - 3, BASE + 1, 8, 9, RIB); c.box((int)at(0.08 + i * 0.105) - 3, BASE + 1, 8, 1, DARK); }
  for (int i = 0; i < 2; i++) c.box(left + 10, BASE + 10 + i * 3, LONG - 18, 2, i ? 0x7a5a38 : RIB);
  if (ship.done) draw_sail(c, (int)at(0.5));

  for (int x = 0; x <= LONG; x++) {
    double along = double(x) / LONG, top = top_edge(along), low = bottom(along);
    int across = std::min(ACROSS - 1, (int)(along * ACROSS));
    for (int y = (int)top; y <= low; y++) {
      double up = std::max(0.0, (low - y) / (low - top) * ROWS);
      int row = std::min(ROWS - 1, (int)up), plank = row * ACROSS + across;
      if (ship.laid[plank] >= 0) {
        bool seam = up - row < 0.13 || along * ACROSS - across < 0.05;
        Color wood = ship.laid[plank] < 4 ? 0xf0c878 : dither(left + x, y, row % 2 ? 0.75 : 0.15) ? WOOD : WOOD_DARK;  // a new plank shines for a moment
        c.dot(left + x, y, seam ? RIB : wood);
      } else if (x % 13 < 3) c.dot(left + x, y, x % 13 ? RIB : DARK);
    }
    Color rail = ship.done ? TRIM : RIB;
    c.box(left + x, (int)low, 1, 2, DARK);
    c.dot(left + x, (int)top, DARK); c.box(left + x, (int)top + 1, 1, 2, rail);
  }
  // Two pegs in every plank, in the color of the tunic of whoever laid it
  for (int i = 0; i < PLANKS; i++) {
    if (ship.laid[i] < 0) continue;
    for (double part : {0.3, 0.7}) {
      double along = (i % ACROSS + part) / ACROSS, low = bottom(along), top = top_edge(along);
      c.box((int)at(along), (int)(low - (i / ACROSS + 0.5) / ROWS * (low - top)), 2, 1, look_of(ship, ship.by[i]).tunic);
    }
  }
  Color ends = ship.done ? TRIM : RIB;
  double back = top_edge(0), front = top_edge(1);
  shape(c, ends, {{at(0) + 1, back + 2, 2, at(0) - 4, back - 12, 1.4}, {at(0) - 4, back - 12, 1.4, at(0) + 4, back - 18, 1}});
  shape(c, ends, {{at(1) - 1, front + 2, 2, at(1) + 4, front - 10, 1.2}});
  if (ship.done) { c.oval(at(0.93), top_edge(0.93) + 10, 4, 3, CREAM); c.oval(at(0.93), top_edge(0.93) + 10, 1.7, 1.9, DARK); }
  else {  // the scaffold comes down when the ship is finished
    for (int i = 0; i < 5; i++) c.box((int)at(0.1 + i * 0.2), BASE - 34, 1, 44, POLE);
    c.box((int)at(0.08), BASE - 17, (int)(LONG * 0.84), 2, POLE); c.box((int)at(0.08), BASE - 15, (int)(LONG * 0.84), 1, DARK);
  }
}

// The pile of planks that nobody has taken yet
static void draw_pile(Canvas& c, const Ship& ship, int x) {
  int left = (int)std::count_if(ship.laid, ship.laid + PLANKS, [](int age) { return age < 0; });
  for (int i = 0; i < (left + 7) / 8; i++) { c.box(x + i % 2, 168 - i * 3, 22, 2, i % 2 ? WOOD_DARK : WOOD); c.box(x + i % 2, 170 - i * 3, 22, 1, DARK); }
}

static void draw_worker(Canvas& c, const Ship& ship, int which, int x, int y, int frame) {
  const Look& look = look_of(ship, which);
  Ship::Doing doing = ship.doing[which];
  Pose pose;
  pose.facing = which % 2 ? -1 : 1;
  pose.cheering = doing == Ship::CHEERING;
  if (pose.cheering) y -= (frame / 4 + which) % 2;
  draw_person(c, {(double)x, (double)y}, 0.82, look, pose);
  if (doing != Ship::HAMMERING) return;
  bool raised = (frame + which * 3) / 4 % 2 == 0;
  double hand_x = x + pose.facing * (raised ? 5 : 8), hand_y = y - (raised ? 20 : 15), head_x = hand_x + pose.facing * (raised ? 1 : 4), head_y = hand_y - (raised ? 5 : 1);
  shape(c, look.skin, {{x + pose.facing * 1.5, y - 13.0, 1, hand_x, hand_y, 0.8}});
  shape(c, 0x8a5a34, {{hand_x, hand_y, 0.5, head_x, head_y, 0.5}}, 0.4);
  if (raised) c.box((int)head_x - 2, (int)head_y - 1, 5, 3, 0x5a6068); else c.box((int)head_x - 1, (int)head_y - 2, 3, 5, 0x5a6068);
}

void draw_scene(Canvas& canvas, const Scene& scene) {
  static const Canvas port = draw_port();  // drawn once and kept, because it never changes
  std::copy(port.pixels.begin(), port.pixels.end(), canvas.pixels.begin());
  for (int i : {0, 1}) {
    const Ship& ship = scene.ships[i];
    draw_hull(canvas, ship, LEFT[i]);
    draw_pile(canvas, ship, i ? 242 : 213);
    for (int w = 0; w < ship.workers; w++) {
      int x = LEFT[i] + (ship.workers == 1 ? 60 : 16 + w * 23);
      draw_worker(canvas, ship, w, x, 169 + w % 2 * 4, scene.frame);
    }
  }
}
