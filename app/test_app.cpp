// Uses the app the way a person would, without opening a window. A pretend meter and pretend work decide what happened.
#include "app.h"
#include <algorithm>
#include <iostream>

int failures = 0;

void check(bool passed, const char* name) {
  std::cout << (passed ? "PASS  " : "FAIL  ") << name << "\n";
  if (!passed) failures++;
}

static Reading total;
static double price[9], watts[9];  // by how many workers there are
static bool broken;
static Reading pretend_meter() { total.asked = total.answered = total.passed; return total; }
// Everyone lays planks in turn, evenly over the time. The last worker of a big crew is slow and only ever lays one.
static Log pretend_work(const Job&, Yard&, int workers) {
  total.passed += price[workers]; total.busy += price[workers] * workers; total.joules += price[workers] * watts[workers];
  Log log;
  for (int i = 0; i < PLANKS; i++) log.planks[i] = {price[workers] * (i + 1) / PLANKS, workers == 1 ? 0 : i == 7 ? 7 : i % 7};
  log.answer = broken ? workers : 7;
  return log;
}
// The work takes this many thousandths of a second, and the crew uses this many times the energy
static void measure(App& app, double alone, double crew, double energy = 1) {
  price[1] = alone / 1000; price[8] = crew / 1000; watts[1] = 1; watts[8] = energy * alone / crew;
  total = {true, true, 1, 1, 1};
  if (app.contest.stage() == Contest::MEASURING) app.type(' ');
  app.type(' ');
  for (int i = 0; i < 1000 && app.contest.stage() == Contest::MEASURING; i++) app.tick();
}
static int planks(const App& app, int ship) { int n = 0; for (int age : app.scene.ships[ship].laid) n += age >= 0; return n; }
static int count(const App& app, int ship, Ship::Doing what) {
  const Ship& s = app.scene.ships[ship];
  return (int)std::count(s.doing, s.doing + s.workers, what);
}

int main() {
  App app(pretend_meter, pretend_work, 0);
  Canvas canvas(App::W, App::H);
  check(!app.moving() && app.contest.stage() == Contest::WAITING && app.figure(0, 0) == "-" && app.headline() == "SHIPWRIGHT", "it waits for you, with an empty dashboard");
  check(app.scene.ships[0].workers == 1 && app.scene.ships[1].workers == 8 && planks(app, 0) + planks(app, 1) == 0, "one sailor on the left, eight on the right, and no planks yet");
  for (int key = 0; key < 256; key++) if (key != ' ' && !(key >= '1' && key <= '3')) app.type((char)key);
  app.click(-5, -5); app.click(9999, 9999); app.click(200, 100);
  check(app.contest.stage() == Contest::WAITING && app.job == 0 && !app.moving() && app.headline() == "SHIPWRIGHT", "other keys and clicks do nothing");
  app.type(' ');
  check(app.contest.stage() == Contest::MEASURING && app.moving() && app.headline() == "MEASURING", "Space starts it");
  app.type(' ');
  check(app.contest.stage() == Contest::WAITING && !app.moving(), "Space again stops it");
  int starts = 0, picks[3] = {};
  for (int x = 0; x < App::W; x++)
    for (int y = 0; y < App::H; y++) {
      app.click(x, y);
      starts += app.contest.stage() == Contest::MEASURING;
      if (app.job) picks[app.job]++;
      app.contest.stop(); app.type('1');
    }
  check(starts == 80 * 15, "every part of the START button works, and nothing else starts it");
  check(picks[1] == 96 * 15 && picks[2] == 96 * 15, "so do the buttons that pick a job");
  app.type('3'); bool third = app.job == 2; app.type('2');
  check(third && app.job == 1, "and the number keys pick the same jobs");
  app.type('1');

  // The picture only ever shows what really happened
  measure(app, 160, 40, 1.5);
  check(app.contest.stage() == Contest::DONE && app.moving() && planks(app, 0) == 0, "when the measuring is done, the replay begins with no planks");
  check(app.headline() == "THE CREW WINS" && app.note(0) == "4.0X AS FAST AS ALONE," && app.note(1) == "WITH 1.5X THE ENERGY.", "the words say who won, and what it cost");
  check(app.note(3) == "REPLAY, SLOWED 75 TIMES", "and how much slower than life the replay is");
  check(app.figure(0, 0) == "160.0" && app.figure(1, 0) == "40.00" && app.figure(1, 1) == "320.0", "clock and processor are right, in thousandths of a second");
  check(app.figure(0, 2) == "160.0" && app.figure(1, 2) == "240.0" && app.figure(1, 3) == "0.0", "so are energy and steadiness");
  check(app.figure(0, 4) == "48" && app.figure(1, 4) == "1 TO 7", "planks per worker comes from the recording");
  check(app.figure(0, 5) == "12 OF 48" && app.figure(1, 5) == "48 OF 48", "and so do the planks when the first ship was done");
  bool honest = true, steady = true;
  int frames = 0, crew_done = 0, idle = 0;
  while (app.moving() && frames < 5000) {
    int before[2] = {planks(app, 0), planks(app, 1)};
    app.tick(); frames++;
    double real = 0.160 * frames / App::SHOW;  // how far into the real work this frame is
    for (int ship : {0, 1}) {
      const Log& log = app.contest.cost(ship).log;
      for (int i = 0; i < PLANKS; i++) {
        bool there = app.scene.ships[ship].laid[i] >= 0;
        if (std::abs(log.planks[i].done - real) > 1e-6) honest = honest && there == (log.planks[i].done < real);
        if (there) honest = honest && app.scene.ships[ship].by[i] == log.planks[i].worker;
      }
      steady = steady && planks(app, ship) >= before[ship];
    }
    if (!crew_done && app.scene.ships[1].done) { crew_done = frames; honest = honest && planks(app, 0) == 12 && count(app, 1, Ship::CHEERING) == 8 && count(app, 0, Ship::HAMMERING) == 1; }
    if (frames == 20) idle = count(app, 1, Ship::RESTING);
  }
  check(honest && steady, "in every frame, the planks on each ship are the ones really laid by then, by whoever laid them");
  check(crew_done == 45, "the crew finishes a quarter of the way through, just as it did for real");
  check(idle == 1, "a worker with no more planks to lay stops hammering");
  check(frames == App::SHOW + App::CHEER && planks(app, 0) == 48 && app.scene.ships[0].done, "the slower ship gets finished too, and then it settles");
  check(count(app, 0, Ship::CHEERING) + count(app, 1, Ship::CHEERING) == 0, "with everyone resting");
  Canvas same(App::W, App::H);
  app.redraw(same);
  check(!app.redraw(same) && !app.moving(), "and then it draws nothing");
  app.type('r');
  check(app.moving() && planks(app, 1) == 0, "R plays the same recording again");
  while (app.moving()) app.tick();
  app.click(440, 208);
  check(app.moving() && planks(app, 1) == 0, "and so does the REPLAY button");
  for (int i = 0; i < 40; i++) app.tick();
  app.type('2');
  check(app.job == 1 && !app.moving() && app.contest.stage() == Contest::WAITING && planks(app, 0) + planks(app, 1) == 0 && app.figure(0, 0) == "-", "picking another job clears everything");

  // One hammer
  measure(app, 40, 160, 9);
  check(app.headline() == "ALONE WINS" && app.note(0) == "THE CREW TOOK 4.0X AS LONG," && app.note(1) == "WITH 9.0X THE ENERGY.", "a crew can lose, and the words say so");
  bool one = true;
  for (int i = 0; i < App::SHOW - 1; i++) {
    app.tick();
    int with_more = 0;  // how many workers still have a plank to finish
    for (int w = 0; w < 8; w++)
      for (int i = 0; i < PLANKS; i++) if (app.scene.ships[1].by[i] == w && app.scene.ships[1].laid[i] < 0) { with_more++; break; }
    one = one && count(app, 1, Ship::HAMMERING) == 1 && count(app, 1, Ship::WAITING) == with_more - 1;
  }
  check(one, "with one hammer, one worker swings it, and everyone with more to do waits");
  app.type('3');
  measure(app, 40, 10);
  for (int i = 0; i < 5; i++) app.tick();
  check(count(app, 1, Ship::HAMMERING) == 8, "with a hammer each, nobody waits");

  // Results that need careful words
  measure(app, 100, 100);
  check(app.headline() == "TOO CLOSE" && app.note(0) == "BOTH TOOK ABOUT AS LONG," && app.note(1) == "FOR ABOUT THE SAME ENERGY.", "a tie says so");
  measure(app, 100, 104);
  check(app.headline() == "TOO CLOSE", "so does a gap of 4 percent");
  measure(app, 120, 100);
  check(app.headline() == "THE CREW WINS" && app.note(0) == "1.2X AS FAST AS ALONE,", "but not a gap of 20 percent");
  measure(app, 100, 50, 0.5);
  check(app.note(1) == "WITH 0.50X THE ENERGY.", "a crew that saves energy gets the credit");
  bool fits = true;
  for (char key : {'1', '2', '3'}) {
    app.type(key);
    auto look = [&] { for (int i = 0; i < App::NOTES; i++) fits = fits && 8 + Canvas::text_width(app.note(i)) < 188; fits = fits && 8 + Canvas::text_width(app.headline(), 2) < 188; };
    look();
    for (double gap : {0.0001, 0.06, 0.5, 1.0, 1.5, 9.96, 99.96, 5000.0})
      for (double energy : {0.0001, 0.5, 1.0, 9.96, 99.96, 5000.0}) { measure(app, 1, gap, energy); look(); }
  }
  check(fits, "the words always fit beside the dashboard");
  app.type('1');
  price[1] = 0.1; price[8] = 0.05; total = {true, false, 0, 1, 1};
  app.type(' ');
  while (app.contest.stage() == Contest::MEASURING) { app.tick(); total.has_energy = false; }
  check(app.figure(0, 2) == "-" && app.note(1) == "NO ENERGY COUNT ON THIS ONE.", "a computer without an energy count says so, and shows no number");
  broken = true; measure(app, 100, 50); broken = false;
  check(app.headline() == "NO RESULT" && !app.moving() && planks(app, 1) == 0, "no picture and no numbers if the crews got different answers");
  static const Job HUGE_JOB = {"HUGE", 2000000000, JOBS[0].plank};  // no computer has room for this many numbers
  app.contest.start(HUGE_JOB);
  check(app.headline() == "NO RESULT" && app.note(0) == "NOT ENOUGH MEMORY. CLOSE" && app.note(1) == "SOME APPS AND TRY AGAIN.", "if there isn't enough memory, it says so, and what to do");
  check(!app.moving() && app.figure(0, 0) == "-" && 8 + Canvas::text_width(app.note(0)) < 188 && 8 + Canvas::text_width(app.note(1)) < 188 && 8 + Canvas::text_width(app.headline(), 2) < 188, "with no made-up numbers, and the words fit");

  // The dashboard as it's really drawn: every number under its own heading, with the faster crew's in gold
  for (double crew : {50.0, 200.0}) {
    measure(app, 100, crew);
    app.draw(canvas);
    bool right = true;
    for (int c : {0, 1})
      for (int row = 0; row < App::FIGURES; row++) {
        std::string words = app.figure(c, row);
        Canvas alone(App::W, App::H);
        int edge = c ? 472 : 404, left = edge - Canvas::text_width(words), y = 233 + row * 11;
        alone.text(left, y, words, 1);
        Color ink = c == (crew < 100 ? 1 : 0) && (row == 0 || row == 5) ? 0xe8b04a : 0xf2e6c8;
        for (int j = y; j < y + 7; j++) for (int i = left; i < edge; i++) right = right && (canvas.pixels[(size_t)j * App::W + i] == ink) == (alone.pixels[(size_t)j * App::W + i] == 1);
      }
    check(right, crew < 100 ? "the dashboard shows each number under the right heading, with the winner in gold" : "and it's still right when the crew loses");
  }

  // The picture itself: more planks means more wood
  Canvas bare(App::W, App::H), partly(App::W, App::H), full(App::W, App::H);
  Scene s; s.ships[0].workers = 1; s.ships[1].workers = 8;
  auto changed = [](const Canvas& a, const Canvas& b, int from, int to) { int n = 0; for (int y = 0; y < Scene::HEIGHT; y++) for (int x = from; x < to; x++) n += a.pixels[(size_t)y * App::W + x] != b.pixels[(size_t)y * App::W + x]; return n; };
  draw_scene(bare, s);
  bool all = true;
  for (int ship : {0, 1})
    for (int i = 0; i < PLANKS; i++) {
      Scene one_more = s; one_more.ships[ship].laid[i] = 99;
      draw_scene(partly, one_more);
      int here = changed(bare, partly, ship * 240, ship * 240 + 240), there = changed(bare, partly, 240 - ship * 240, 480 - ship * 240);
      all = all && here > 60 && there == 0;
    }
  check(all, "each of the 96 planks can be seen, on its own ship only");
  for (int& age : s.ships[1].laid) age = 99;
  draw_scene(partly, s); s.ships[1].done = true; draw_scene(full, s);
  check(changed(partly, full, 240, 480) > 1500 && changed(partly, full, 0, 240) == 0, "the sail goes up on a finished ship");
  s.ships[0].laid[5] = 0; s.ships[0].by[5] = 0; draw_scene(partly, s); s.ships[0].laid[5] = 99; draw_scene(full, s);
  check(changed(partly, full, 0, 240) > 60, "a new plank shines for a moment");

  // Hidden windows and Reduce motion
  measure(app, 160, 40);
  app.tick();
  app.visible = false;
  int before = app.scene.frame;
  for (int i = 0; i < 100; i++) app.tick();
  check(!app.moving() && app.scene.frame == before && !app.redraw(canvas), "while it's hidden, nothing moves or draws");
  app.visible = true;
  check(app.moving(), "and it carries on when it can be seen");
  App calm(pretend_meter, pretend_work, 0);
  calm.still = true;
  measure(calm, 160, 40);
  check(!calm.moving() && planks(calm, 0) == 12 && planks(calm, 1) == 48 && calm.scene.ships[1].done, "with Reduce motion, it shows the moment the first ship was finished");
  check(*std::max_element(calm.scene.ships[1].laid, calm.scene.ships[1].laid + PLANKS) >= 4, "and no plank shines, because nothing there is new");
  calm.type('r');
  check(!calm.moving() && planks(calm, 0) == 12, "and R doesn't make anything move");

  // Draw off every edge. A near miss must not land anywhere else, and a far miss must not crash.
  Canvas edges(App::W, App::H);
  edges.pixels.resize((size_t)App::W * (App::H + 1));  // a spare row, to catch dots just below the bottom
  const std::vector<Color> blank = edges.pixels;
  for (int i = 0; i < App::W; i++)
    for (int miss : {1, 1000000}) {
      edges.dot(-miss, i % App::H, 0xffffff); edges.dot(App::W - 1 + miss, i % App::H, 0xffffff);
      edges.dot(i, -miss, 0xffffff); edges.dot(i, App::H - 1 + miss, 0xffffff);
    }
  check(edges.pixels == blank, "nothing can be drawn past any edge");

  // The real thing, once: real threads, the real meter, and a replay of what they did
  App real(read_meter, build, 0);
  real.job = 2;
  real.type(' ');
  for (int i = 0; i < 1000 && real.contest.stage() == Contest::MEASURING; i++) real.tick();
  check(real.contest.stage() == Contest::DONE && real.moving(), "with real threads and the real meter, it measures and replays");
  int drawn = 0;
  while (real.moving() && drawn < 5000) { real.tick(); real.draw(canvas); drawn++; }
  check(planks(real, 0) == 48 && planks(real, 1) == 48, "and every real plank ends up on a ship");
  std::cout << "PASS  drew " << drawn << " pictures without crashing\n";
  return failures;  // 0 means success. Scripts stop on anything else.
}
