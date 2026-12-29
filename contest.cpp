// The fair way of measuring. It comes from Lamplighter, but here the two sides are crews of different sizes.
// Why five rounds and the middle one: other programs can interrupt us at any time. An average would be pulled
// up by one bad round, but the middle one ignores it.
#include "contest.h"
#include <algorithm>
#include <exception>

void Contest::start(const Job& next, const std::vector<int>& sizes) {
  job = &next;
  crews = sizes;
  taken = 0;
  try { stock(yard, job->side); }
  catch (const std::exception&) { finish(NO_MEMORY); return; }  // the computer couldn't spare it
  rounds.assign(crews.size(), {});
  costs.assign(crews.size(), Cost());
  now = MEASURING;
}

void Contest::stop() { taken = 0; finish(WAITING); }

void Contest::finish(Stage next) {
  now = next;
  stock(yard, 0);
}

void Contest::work() {
  if (now != MEASURING) return;
  // The crews take turns, and a different one goes first each round, in case going first helps: 0 1, 1 0, 0 1...
  int count = (int)crews.size(), which = (taken + taken / count) % count;
  // A chip speeds up when it's busy, and uses more power when it does. So get this many cores up to speed first, or
  // whoever goes after a rest would look slower and thriftier than they are.
  if (warm > 0 && !warm_up(crews[which], warm)) { finish(FAILED); return; }

  Reading before = meter();
  Log log = build_ship(*job, yard, crews[which]);
  Reading used = meter().since(before);
  bool sensible = log.everyone_came && used.ok && used.passed > 0 && used.busy >= 0 && used.joules >= 0;
  rounds[which].push_back({used, log});
  const Log& first = (rounds[0].empty() ? rounds[which] : rounds[0])[0].log;
  if (!sensible || log.answer != first.answer) { finish(FAILED); return; }  // a different answer means it wasn't the same job
  if (++taken < all_turns()) return;

  has_energy = true;
  for (int c = 0; c < count; c++) {
    std::vector<Round>& all = rounds[c];
    auto middle = [&](double Reading::*part) {
      std::sort(all.begin(), all.end(), [&](const Round& a, const Round& b) { return a.used.*part < b.used.*part; });
      return all[ROUNDS / 2].used.*part;
    };
    costs[c].joules = middle(&Reading::joules);
    costs[c].busy = middle(&Reading::busy);
    costs[c].passed = middle(&Reading::passed);  // this goes last, so the rounds stay sorted by the clock
    costs[c].spread = (all.back().used.passed - all.front().used.passed) / 2 / costs[c].passed;
    costs[c].log = all[ROUNDS / 2].log;
    for (const Round& r : all) has_energy = has_energy && r.used.has_energy;
  }
  finish(DONE);
}

double Contest::times() const { return now == DONE ? costs[1 - faster()].passed / costs[faster()].passed : 0; }

double Contest::energy_times() const {
  return now == DONE && has_energy && costs[0].joules > 0 ? costs[1].joules / costs[0].joules : 0;
}

int Contest::planks_at_finish(int crew) const {
  if (now != DONE) return 0;
  double end = 0;
  for (const Plank& p : costs[faster()].log.planks) end = std::max(end, p.done);
  return (int)std::count_if(costs[crew].log.planks, costs[crew].log.planks + PLANKS, [&](const Plank& p) { return p.done <= end; });
}
