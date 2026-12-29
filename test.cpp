// Checks the crew, the measuring and the meter. A pretend meter decides what each turn seems to cost, so those checks don't depend on this computer.
#include "contest.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <iostream>
#include <set>
#include <thread>

int failures = 0;

void check(bool passed, const char* name) {
  std::cout << (passed ? "PASS  " : "FAIL  ") << name << "\n";
  if (!passed) failures++;
}
bool close(double a, double b) { return std::abs(a - b) < 1e-9; }

// ---- A pretend meter, and pretend work that costs whatever we say ----
static Reading total;
static double price[9], odd_round;  // by how many workers there are
static std::vector<int> order;      // which crews went, in turn
static double first_asked;          // the real time when the meter was first read
static bool lying, someone_missing;

static Reading pretend_meter() {
  if (!first_asked) first_asked = clock_now();
  Reading r = total;
  r.asked = total.passed; total.passed += 100; r.answered = total.passed;  // reading it takes 100 seconds, which must never show up in a result
  return r;
}
static Log pretend_work(const Job&, Yard&, int workers) {
  double took = price[workers] + (order.size() == 4 ? odd_round : 0);  // one turn in the middle can be disturbed
  total.passed += took; total.busy += took * workers; total.joules += took * 3;
  order.push_back(workers);
  Log log;
  for (int i = 0; i < PLANKS; i++) log.planks[i] = {took * (i + 1) / PLANKS, i % workers};
  log.everyone_came = !(someone_missing && order.size() == 3);
  log.answer = lying && order.size() == 3 ? 8 : 7;
  return log;
}
static void run(Contest& contest, double alone, double crew, double odd = 0) {
  price[1] = alone; price[8] = crew; odd_round = odd; order.clear();
  total = {true, true, 1, 1, 1};
  contest.start(JOBS[1]);
  for (int i = 0; i < 1000 && contest.stage() == Contest::MEASURING; i++) contest.work();
}

int main() {
  // ---- The real work, by real threads ----
  Yard yard;
  stock(yard, 96);
  bool whole = true, times_fit = true, laid = true;
  long long answers[3];
  std::vector<int> c;
  for (int j = 0; j < JOB_COUNT; j++)
    for (int workers : {1, 2, 8}) {
      double began = clock_now();
      Log log = build(JOBS[j], yard, workers);
      double took = clock_now() - began;
      if (workers == 1) answers[j] = log.answer;
      whole = whole && log.answer == answers[j] && log.answer != 0;
      for (const Plank& p : log.planks) { times_fit = times_fit && p.done > 0 && p.done <= took; laid = laid && p.worker >= 0 && p.worker < workers; }
      if (j == 0 && workers == 8) c = yard.c;
    }
  check(whole, "1, 2 and 8 workers all get the same answer, in every job");
  check(times_fit, "every plank was finished while the work was going on");
  check(laid, "and every plank was laid by someone in the crew");
  check(answers[1] == answers[2] && answers[1] != 0, "sharing a hammer and having your own drive in the same nails");
  bool right = c.size() == 96 * 96;
  for (int i = 0; right && i < 96; i++)
    for (int j = 0; j < 96; j++) {
      int sum = 0;
      for (int k = 0; k < 96; k++) sum += yard.a[i * 96 + k] * yard.b[k * 96 + j];
      right = right && c[i * 96 + j] == sum;
    }
  check(right, "eight workers fill in the whole table, and every number in it is right");
  yard.a.empty() ? void() : void(yard.a[5]++);
  check(build(JOBS[0], yard, 1).answer != answers[0], "one wrong number anywhere would change the answer");

  // Slow planks, so that every worker has time to take one
  static const Job SLOW = {"SLOW", 0, [](Yard&, int) -> long long { std::this_thread::sleep_for(std::chrono::milliseconds(5)); return 1; }};
  double began = clock_now();
  Log log = build(SLOW, yard, 8);
  double took = clock_now() - began;
  std::set<int> hands;
  for (const Plank& p : log.planks) hands.insert(p.worker);
  check(hands.size() == 8 && log.answer == PLANKS, "eight workers really do share the planks");
  check(took > 0.029 && took < 0.15, "and really work at the same time");
  static std::atomic<int> inside, most;
  static const Job WATCHED = {"WATCHED", 0, [](Yard& y, int) -> long long {
    std::lock_guard<std::mutex> hold(y.hammer);
    most = std::max<int>(most, ++inside);
    std::this_thread::sleep_for(std::chrono::microseconds(100));
    inside--;
    return 1; }};
  build(WATCHED, yard, 8);
  check(most == 1, "only one worker ever holds the hammer");
  stock(yard, 0);
  check(yard.a.capacity() + yard.b.capacity() + yard.c.capacity() == 0, "an empty yard holds no memory");
  Reading before = read_meter();
  warm_up(2, 0.05);
  Reading used = read_meter().since(before);
  check(used.passed >= 0.05 && used.passed < 5, "warming up lasts for as long as it's told");

  // ---- The measuring ----
  Contest contest(pretend_meter, pretend_work, 0);
  contest.work();
  check(contest.stage() == Contest::WAITING, "nothing happens before it starts");
  run(contest, 8, 2);
  check(contest.stage() == Contest::DONE && contest.turns() == 10 && order.size() == 10, "ten turns finish it");
  int firsts = 0, each = 0;
  for (size_t i = 0; i + 1 < order.size(); i += 2) { firsts += order[i] == 8; each += order[i] != order[i + 1]; }
  check(each == Contest::ROUNDS && (firsts == 2 || firsts == 3), "every round has both crews, and they take turns going first");
  check(close(contest.cost(0).passed, 8) && close(contest.cost(1).passed, 2) && close(contest.cost(1).busy, 16) && close(contest.cost(1).joules, 6), "each crew gets its own cost, for all its workers together");
  check(contest.faster() == 1 && close(contest.times(), 4) && close(contest.energy_times(), 0.25), "it says who was faster, and what that did to the energy");
  check(contest.planks_at_finish(0) == 12 && contest.planks_at_finish(1) == PLANKS, "when the crew finished, the one alone had laid a quarter");
  run(contest, 2, 8);
  check(contest.faster() == 0 && close(contest.times(), 4) && close(contest.energy_times(), 4) && contest.planks_at_finish(1) == 12, "a crew can lose too");
  run(contest, 8, 2, 500);
  check(close(contest.cost(0).passed, 8) && close(contest.cost(1).passed, 2), "one disturbed round doesn't change the result");
  check(contest.cost(0).spread + contest.cost(1).spread > 1, "but the spread shows that it happened");
  check(close(contest.cost(0).log.planks[PLANKS - 1].done, 8) && close(contest.cost(1).log.planks[PLANKS - 1].done, 2), "and the recording comes from the middle round, not the odd one");
  run(contest, 8, 2);
  check(contest.stage() == Contest::DONE && contest.cost(0).spread < 1e-9, "steady rounds have no spread");

  price[1] = 8; price[2] = 5; price[4] = 3; price[8] = 2; order.clear(); total = {true, true, 1, 1, 1};
  contest.start(JOBS[1], {1, 2, 4, 8});
  while (contest.stage() == Contest::MEASURING && order.size() < 100) contest.work();
  bool turns = order.size() == 20;
  for (size_t round = 0; turns && round < 5; round++) turns = std::set<int>(order.begin() + round * 4, order.begin() + round * 4 + 4).size() == 4;
  check(turns && order[0] != order[4] && order[4] != order[8], "four crews take turns the same way");
  check(close(contest.cost(1).passed, 5) && close(contest.cost(2).passed, 3) && contest.workers(2) == 4, "and each gets its own numbers");

  lying = true; run(contest, 8, 2); lying = false;
  check(contest.stage() == Contest::FAILED && contest.times() == 0, "no result if a single round came to a different answer");
  someone_missing = true; run(contest, 8, 2); someone_missing = false;
  check(contest.stage() == Contest::FAILED, "no result if a worker couldn't be started, even once");
  run(contest, 0, 0);
  check(contest.stage() == Contest::FAILED, "no result if the clock never moved");
  order.clear(); total = {false, true, 1, 1, 1}; price[1] = price[8] = 1;
  contest.start(JOBS[1]); contest.work();
  check(contest.stage() == Contest::FAILED, "no result if the meter can't be read");
  order.clear(); total = {true, true, 1, 1, 1}; price[1] = price[8] = -1;
  contest.start(JOBS[1]); contest.work();
  check(contest.stage() == Contest::FAILED, "no result if the meter runs backwards");
  order.clear(); total = {true, false, 0, 1, 1}; price[1] = 8; price[8] = 2;
  contest.start(JOBS[1]);
  while (contest.stage() == Contest::MEASURING && order.size() < 100) { contest.work(); total.has_energy = false; }
  check(contest.stage() == Contest::DONE && !contest.energy() && contest.energy_times() == 0 && close(contest.times(), 4), "without an energy count, it still knows who was faster");

  Contest warm(pretend_meter, pretend_work, 0.02);
  total = {true, true, 1, 1, 1}; order.clear();
  warm.start(JOBS[1]);
  first_asked = 0;
  began = clock_now();
  warm.work();
  check(first_asked - began >= 0.02, "the chip is warmed up before the meter is read");
  Contest real;
  real.start(JOBS[0]);
  check(real.held() >= 3 * 768 * 768, "the tables are in memory while it's measured");
  real.stop();
  check(real.held() == 0 && real.stage() == Contest::WAITING, "and they're given back when it stops");
  static const Job HUGE_JOB = {"HUGE", 2000000000, JOBS[0].plank};
  real.start(HUGE_JOB);
  check(real.stage() == Contest::NO_MEMORY && real.held() == 0, "if there isn't enough memory, it says so instead of crashing");
  real.start(JOBS[0]);
  check(real.stage() == Contest::MEASURING, "and it can try again");
  real.stop();

  // ---- The real meter ----
  before = read_meter();
  // C++ has a processor clock of its own. On a busy computer we may wait a long time for our turn, so work until it says we've had enough.
  std::clock_t from = std::clock();
  while (clock_now() - before.answered < 0.1 || std::clock() - from < 0.05 * CLOCKS_PER_SEC) {}
  used = read_meter().since(before);
  double other = double(std::clock() - from) / CLOCKS_PER_SEC;
  check(used.ok && std::abs(used.busy - other) < 0.02 && used.passed >= 0.1, "the real meter agrees with another processor clock");
  before = read_meter();
  check(read_meter().since(before).passed < 0.0009, "and its own pause, about a thousandth of a second, isn't counted");
  check(!used.has_energy || (used.joules > 0 && used.joules < 10), "and any energy it reports is a sensible amount");
  return failures;  // 0 means success. Scripts stop on anything else.
}
