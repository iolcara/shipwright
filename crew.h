#pragma once
#include <atomic>
#include <mutex>
#include <vector>

const int PLANKS = 48;  // every job is cut into this many pieces, and each piece is one plank on the ship
const int CREW = 8;     // how many workers the big crew has, whatever computer this is

// What really happened to one plank. The app replays these, so nothing in the picture is made up.
struct Plank {
  double done = 0;   // seconds after the work began
  int worker = -1;   // who laid it, counting from 0
};
struct Log {
  Plank planks[PLANKS];
  bool everyone_came = true;  // false if the computer wouldn't start one of the workers
  long long answer = 0;  // what the work came to. However many workers there were, it has to be the same.
};

// Everything the workers share. A program's workers are called threads, and they all see the same memory.
struct Yard {
  int side = 0;                 // how big the tables of numbers are
  std::vector<int> a, b, c;     // The Planks fills in table c from tables a and b
  std::atomic<int> next{0};     // the next plank on the pile. "Atomic" means two workers can never take the same one.
  std::mutex hammer;            // only one worker can hold it at a time. Everyone else has to wait.
  long long nails = 0;          // how many nails are in. Only touch this while holding the hammer.
};

// Why a list of jobs: to add a job, you add one line to JOBS in crew.cpp. "plank" holds a function, the way a callback does in JavaScript.
struct Job {
  const char* name;
  int side;                                 // how big the tables need to be, or 0 for none
  long long (*plank)(Yard& yard, int which);  // does one plank's worth of work, and returns what it came to
};
const int JOB_COUNT = 3;
extern const Job JOBS[JOB_COUNT];

void stock(Yard& yard, int side);                      // fills the tables with numbers. 0 empties them and gives the memory back.
Log build(const Job& job, Yard& yard, int workers);    // the whole job, really done by this many workers at once
bool warm_up(int workers, double seconds);             // keeps that many workers busy with nothing useful. False if one couldn't be started.
