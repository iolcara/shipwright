// The workers, and the three jobs they can do.
// Why threads: a chip has several cores, and each core can only do one thing at a time. A program with a single
// thread leaves the other cores idle. "std::thread" starts another worker, and "join" waits until it has finished.
#include "crew.h"
#include "meter.h"
#include <system_error>
#include <thread>

// ---- The jobs ----

// Multiply two big tables of numbers. One plank is a few rows of the answer. No two workers write to the same row,
// so nobody ever has to wait for anybody.
static long long lay_plank(Yard& yard, int which) {
  int side = yard.side, rows = side / PLANKS;
  unsigned long long mark = which + 1;  // a fingerprint of the rows, so that one wrong number changes the answer
  for (int i = which * rows; i < (which + 1) * rows; i++) {
    int* row = &yard.c[(size_t)i * side];
    for (int j = 0; j < side; j++) row[j] = 0;
    // This order reads each table along its rows, which is the fast way. Furrows shows why.
    for (int k = 0; k < side; k++) {
      int by = yard.a[(size_t)i * side + k];
      const int* other = &yard.b[(size_t)k * side];
      for (int j = 0; j < side; j++) row[j] += by * other[j];
    }
    for (int j = 0; j < side; j++) mark = mark * 31 + row[j];
  }
  return (long long)(mark >> 8);  // leaves room to add up 48 of them
}

// Drive in 40,000 nails and count how many bends each one takes. The sums have no meaning. They're just honest work.
static const int NAILS = 40000;
static long long drive(int nail) {
  unsigned x = nail;
  for (int i = 0; i < 6; i++) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; x += 7; }
  return x & 15;
}

// Every nail goes onto one shared count, and only the worker holding the hammer may touch it.
static long long share_hammer(Yard& yard, int which) {
  for (int n = 0; n < NAILS; n++) {
    long long bends = drive(which * NAILS + n);
    std::lock_guard<std::mutex> hold(yard.hammer);  // waits for the hammer, and puts it down again at the closing brace
    yard.nails += bends;
  }
  return 0;  // it's already on the shared count
}

// The same nails, but each worker keeps count alone and reports once at the end. That's the only difference.
static long long own_hammer(Yard&, int which) {
  long long mine = 0;
  for (int n = 0; n < NAILS; n++) mine += drive(which * NAILS + n);
  return mine;
}

const Job JOBS[JOB_COUNT] = {
  {"THE PLANKS", 768, lay_plank},
  {"ONE HAMMER", 0, share_hammer},
  {"OWN HAMMERS", 0, own_hammer},
};

// ---- The crew ----

void stock(Yard& yard, int side) {
  yard.side = side;
  size_t count = (size_t)side * side;
  for (auto table : {&yard.a, &yard.b, &yard.c}) std::vector<int>(count).swap(*table);  // swapping gives the old memory back right away
  for (size_t i = 0; i < count; i++) { yard.a[i] = (int)(i * 7919 % 10); yard.b[i] = (int)(i * 104729 % 11); }  // any mixed-up numbers will do
}

// Starts this many workers, gives each one its number, and waits for them all. False if one couldn't be started.
template <class Work> static bool hire(int workers, Work work) {
  std::vector<std::thread> crew;
  crew.reserve(workers);
  // A computer can refuse to start a worker, for example when it's out of memory. Those who did start still have to be
  // waited for, or C++ ends the whole program.
  try { for (int me = 0; me < workers; me++) crew.emplace_back(work, me); }
  catch (const std::system_error&) {}
  for (std::thread& worker : crew) worker.join();
  return (int)crew.size() == workers;
}

Log build(const Job& job, Yard& yard, int workers) {
  Log log;
  yard.next = 0;
  yard.nails = 0;
  double began = clock_now();
  // Why a pile instead of handing out six planks each: some cores are faster than others. With a pile, a fast worker
  // simply comes back for more, and nobody stands around waiting for the slowest.
  log.everyone_came = hire(workers, [&](int me) {
    long long mine = 0;
    for (int which; (which = yard.next++) < PLANKS;) {
      mine += job.plank(yard, which);
      log.planks[which].worker = me;
      log.planks[which].done = clock_now() - began;
    }
    std::lock_guard<std::mutex> hold(yard.hammer);
    yard.nails += mine;
  });
  log.answer = yard.nails;
  return log;
}

bool warm_up(int workers, double seconds) {
  return hire(workers, [seconds](int) { for (double began = clock_now(); clock_now() - began < seconds;) {} });
}
