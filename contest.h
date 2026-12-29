#pragma once
#include "crew.h"
#include "meter.h"
#include <vector>

// What one crew's work cost. Each number is the middle one of all the rounds, so one odd round can't spoil it.
struct Cost {
  double passed = 0, busy = 0, joules = 0;
  double spread = 0;  // how far apart the rounds were on the clock, as a part of the middle one. 0.01 is 1 percent.
  Log log;            // what happened in the round with the middle clock time
};

// Has crews of different sizes do the same job, taking turns, for a few rounds.
class Contest {
 public:
  enum Stage { WAITING, MEASURING, DONE, FAILED, NO_MEMORY };

  // The meter and the work are handed in, so tests can pretend that any amount was used.
  explicit Contest(Reading (*meter)() = read_meter, Log (*work)(const Job&, Yard&, int) = build, double warm = 0.03)
      : meter(meter), build_ship(work), warm(warm) {}

  void start(const Job& job, const std::vector<int>& crews = {1, CREW});  // how many workers each crew has
  void stop();
  void work();  // one turn: one crew does the whole job once

  static const int ROUNDS = 5;
  Stage stage() const { return now; }
  int turns() const { return taken; }
  int all_turns() const { return ROUNDS * (int)crews.size(); }
  int workers(int crew) const { return crews[crew]; }
  bool energy() const { return has_energy; }            // false if this computer doesn't share an energy count
  const Cost& cost(int crew) const { return costs[crew]; }
  size_t held() const { return yard.a.capacity() + yard.b.capacity() + yard.c.capacity(); }  // how many numbers are in memory right now

  // These compare the first two crews
  int faster() const { return costs[1].passed < costs[0].passed ? 1 : 0; }
  double times() const;         // how many times longer the slower one took
  double energy_times() const;  // the crew's energy, compared with one worker's. 0 if there's no energy count.
  int planks_at_finish(int crew) const;  // how many planks this crew had laid when the faster one laid its last

 private:
  void finish(Stage next);

  Reading (*meter)();
  Log (*build_ship)(const Job&, Yard&, int);
  double warm;
  const Job* job = nullptr;
  Yard yard;
  std::vector<int> crews;
  struct Round { Reading used; Log log; };
  std::vector<std::vector<Round>> rounds;  // one list for each crew
  std::vector<Cost> costs;
  bool has_energy = false;
  int taken = 0;
  Stage now = WAITING;
};
