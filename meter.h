#pragma once

// What a program has used so far. Take one reading before some work and one after, and subtract.
struct Reading {
  bool ok = false;          // false if this computer couldn't say
  bool has_energy = false;  // only Macs share an energy count
  double joules = 0;        // the Mac's own estimate, for the processor only: not the screen, memory or fans
  double busy = 0;          // seconds the processor spent on it
  double passed = 0;        // seconds on the clock. With several workers, "busy" can be the bigger one.
  // When this reading was asked for, and when it was ready. Taking one has a pause in it, which mustn't count as part of the work.
  double asked = 0, answered = 0;
  Reading since(const Reading& before) const;
};

// Reads the meter for this program.
Reading read_meter();

double clock_now();  // a steady clock, in seconds
