// Measures a job with one worker and with a crew, then replays what really happened, slowed down. scene.cpp draws the picture.
#include "app.h"
#include <algorithm>
#include <cstdio>

// The panel's colors, as 0xRRGGBB
static const Color PANEL = 0x141a26, FRAME = 0xb48a4a, PAPER = 0xf2e6c8, QUIET = 0xa9b4b8, FAINT = 0x2c3644, ACCENT = 0xe8b04a, INK = 0x0e151d;

// A button on the canvas
struct Rect {
  int x, y, w, h;
  bool holds(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};
static const Rect TABS[JOB_COUNT] = {{8, 201, 96, 15}, {108, 201, 96, 15}, {208, 201, 96, 15}}, START = {312, 201, 80, 15}, REPLAY = {396, 201, 76, 15};

// What the panel says about each job before it starts
static const char* const ABOUT[JOB_COUNT][2] = {
  {"ONE BIG JOB, IN 48 PLANKS.", "TAKE THE NEXT ONE AND GO."},
  {"NEARLY 2 MILLION NAILS, AND", "ONE HAMMER TO SHARE."},
  {"THE SAME NAILS, BUT EVERYONE", "HAS A HAMMER."},
};

// ---- The buttons ----

void App::choose(int which) {
  if (which == job) return;
  contest.stop();
  job = which;
  gather();
}

void App::press() {
  bool was_busy = busy();
  gather();
  if (was_busy) contest.stop(); else contest.start(JOBS[job]);
}

void App::type(char letter) {
  if (letter == ' ') press();
  if (letter >= '1' && letter < '1' + JOB_COUNT) choose(letter - '1');
  if ((letter == 'r' || letter == 'R') && contest.stage() == Contest::DONE) replay();
}

void App::click(int x, int y) {
  for (int i = 0; i < JOB_COUNT; i++) if (TABS[i].holds(x, y)) choose(i);
  if (START.holds(x, y)) press();
  if (REPLAY.holds(x, y)) type('r');
}

// ---- The replay ----
// Nothing here is made up. The workers wrote down when each plank was finished and by whom, and this plays it back slowly.

void App::gather() {
  scene = Scene();
  scene.ships[0].workers = 1;
  scene.ships[1].workers = CREW;
  played = -1;
}

double App::finish(int crew) const {
  double last = 0;
  for (const Plank& p : contest.cost(crew).log.planks) last = std::max(last, p.done);
  return last;
}

void App::picture(double when) {
  for (int s : {0, 1}) {
    Ship& ship = scene.ships[s];
    const Log& log = contest.cost(s).log;
    int next = -1;  // the first plank that still isn't done
    bool more[CREW] = {};  // does this worker still have one to finish?
    for (int i = 0; i < PLANKS; i++) {
      const Plank& p = log.planks[i];
      ship.by[i] = p.worker;
      if (p.done <= when) { ship.laid[i]++; continue; }
      more[p.worker] = true;
      if (next < 0 || p.done < log.planks[next].done) next = i;
    }
    ship.done = next < 0;
    for (int w = 0; w < ship.workers; w++) {
      Ship::Doing& doing = ship.doing[w];
      if (ship.done) doing = Ship::CHEERING;
      else if (!more[w]) doing = Ship::RESTING;
      // With one hammer, it's drawn with whoever finishes the next plank. Really it changes hands far too fast to draw.
      else doing = job == 1 && log.planks[next].worker != w ? Ship::WAITING : Ship::HAMMERING;
    }
  }
}

void App::replay() {
  gather();
  if (still) {  // one picture instead: the moment the first ship is finished
    picture(finish(contest.faster()));
    for (Ship& ship : scene.ships) for (int& age : ship.laid) if (age >= 0) age = SHOW;  // none of these planks is new
    return;
  }
  played = 0;
}

bool App::moving() const { return visible && (busy() || played >= 0); }

void App::tick() {
  if (!visible) return;
  if (busy()) {
    // Why only one turn in each frame: the window stays responsive in between, so you can still press STOP.
    contest.work();
    if (contest.stage() == Contest::DONE) replay();
    return;
  }
  if (played < 0) return;
  played++;
  scene.frame++;
  // The slower ship takes the whole show, and the faster one takes its fair part of it.
  picture(std::max(finish(0), finish(1)) * std::min(played, SHOW) / SHOW);
  if (played < SHOW + CHEER) return;
  played = -1;
  for (Ship& ship : scene.ships) std::fill(ship.doing, ship.doing + CREW, Ship::RESTING);
}

// Draws on a spare sheet first, so the window only has to do its part when at least one pixel is different.
bool App::redraw(Canvas& canvas) const {
  static Canvas next(W, H);
  if (!visible) return false;
  draw(next);
  if (next.pixels == canvas.pixels) return false;
  canvas.pixels = next.pixels;
  return true;
}

// ---- The words and numbers ----

static std::string with(const char* pattern, double value) {
  char text[48];
  std::snprintf(text, sizeof text, pattern, value);
  return text;
}
// About three digits that matter, however big or small the number is
static std::string brief(double value) { return with(value < 0.1 ? "%.4f" : value < 1 ? "%.3f" : value < 100 ? "%.2f" : "%.1f", value); }
static std::string times(double value) { return with(value < 0.995 ? "%.2fX" : value < 9.95 ? "%.1fX" : "%.0fX", value); }

std::string App::headline() const {
  switch (contest.stage()) {
    case Contest::MEASURING: return "MEASURING";
    case Contest::NO_MEMORY:
    case Contest::FAILED: return "NO RESULT";
    case Contest::DONE: break;
    default: return "SHIPWRIGHT";
  }
  return contest.times() < 1.05 ? "TOO CLOSE" : contest.faster() ? "THE CREW WINS" : "ALONE WINS";
}

std::string App::note(int line) const {
  switch (contest.stage()) {
    case Contest::MEASURING:
      return line == 0 ? "TURN " + std::to_string(contest.turns() + 1) + " OF " + std::to_string(contest.all_turns()) : line == 1 ? "THE TWO CREWS TAKE TURNS, SO" : line == 2 ? "NEITHER SLOWS THE OTHER DOWN." : "";
    case Contest::FAILED: return line == 0 ? "THE MEASURING DIDN'T WORK." : line == 1 ? "PLEASE TRY AGAIN." : "";
    case Contest::NO_MEMORY: return line == 0 ? "NOT ENOUGH MEMORY. CLOSE" : line == 1 ? "SOME APPS AND TRY AGAIN." : "";
    case Contest::DONE: break;
    default: return line < 2 ? ABOUT[job][line] : line == 2 ? "WHO WILL FINISH FIRST?" : "";
  }
  double energy = contest.energy_times();
  bool tie = contest.times() < 1.05;
  if (line == 0) return tie ? "BOTH TOOK ABOUT AS LONG," : contest.faster() ? times(contest.times()) + " AS FAST AS ALONE," : "THE CREW TOOK " + times(contest.times()) + " AS LONG,";
  if (line == 1) return energy == 0 ? "NO ENERGY COUNT ON THIS ONE." : energy > 0.95 && energy < 1.05 ? "FOR ABOUT THE SAME ENERGY." : "WITH " + times(energy) + " THE ENERGY.";
  if (line == 2) return energy == 0 ? "" : "ENERGY IS THE MAC'S ESTIMATE.";
  return "REPLAY, SLOWED " + with("%.0f", SHOW / 15.0 / std::max(finish(0), finish(1))) + " TIMES";
}

static const char* const LABELS[App::FIGURES] = {"CLOCK, MILLISECONDS", "PROCESSOR, MILLISECONDS", "ENERGY, MILLIJOULES", "STEADY WITHIN, PERCENT", "PLANKS PER WORKER", "PLANKS AT FIRST FINISH"};

std::string App::figure(int crew, int row) const {
  if (contest.stage() != Contest::DONE || (row == 2 && !contest.energy())) return "-";
  const Cost& cost = contest.cost(crew);
  switch (row) {
    case 0: return brief(cost.passed * 1000);
    case 1: return brief(cost.busy * 1000);
    case 2: return brief(cost.joules * 1000);
    case 3: return with("%.1f", cost.spread * 100);
    case 4: {
      int laid[CREW] = {}, workers = contest.workers(crew);
      for (const Plank& p : cost.log.planks) laid[p.worker]++;
      int fewest = *std::min_element(laid, laid + workers), most = *std::max_element(laid, laid + workers);
      return fewest == most ? std::to_string(most) : std::to_string(fewest) + " TO " + std::to_string(most);
    }
    default: return std::to_string(contest.planks_at_finish(crew)) + " OF " + std::to_string(PLANKS);
  }
}

void App::draw(Canvas& canvas) const {
  draw_scene(canvas, scene);
  canvas.box(0, Scene::HEIGHT, W, H - Scene::HEIGHT, PANEL);
  canvas.box(0, Scene::HEIGHT, W, 1, FRAME);

  bool done = contest.stage() == Contest::DONE;
  auto button = [&](const Rect& r, const std::string& words, const char* key, bool on) {
    canvas.box(r.x, r.y, r.w, r.h, on ? FRAME : FAINT);
    canvas.text(r.x + 5, r.y + 4, words, on ? INK : QUIET);
    canvas.text(r.x + r.w - 5 - Canvas::text_width(key), r.y + 4, key, on ? 0x6b4a20 : 0x66737d);
  };
  static const char* const KEYS[JOB_COUNT] = {"1", "2", "3"};
  for (int i = 0; i < JOB_COUNT; i++) button(TABS[i], JOBS[i].name, KEYS[i], job == i);
  button(START, busy() ? "STOP" : done ? "AGAIN" : "START", "SPACE", true);
  if (done) button(REPLAY, "REPLAY", "R", false);

  canvas.text(8, 222, headline(), done ? ACCENT : PAPER, 2);
  for (int i = 0; i < NOTES; i++) canvas.text(8, 243 + i * 13, note(i), i < 2 ? PAPER : QUIET);

  // The dashboard: what was measured, for both crews
  canvas.box(190, 222, 1, 73, FAINT);
  auto right = [&](int edge, int y, const std::string& words, Color c) { canvas.text(edge - Canvas::text_width(words), y, words, c); };
  canvas.text(198, 222, "MIDDLE OF " + std::to_string(Contest::ROUNDS) + " ROUNDS", QUIET);
  for (int row = 0; row < FIGURES; row++) canvas.text(198, 233 + row * 11, LABELS[row], QUIET);
  for (int crew : {0, 1}) {
    int edge = crew ? 472 : 404;
    bool best = done && contest.times() >= 1.05 && crew == contest.faster();
    right(edge, 222, crew ? "CREW OF " + std::to_string(CREW) : "ALONE", PAPER);
    for (int row = 0; row < FIGURES; row++) right(edge, 233 + row * 11, figure(crew, row), best && (row == 0 || row == 5) ? ACCENT : PAPER);
  }
}
