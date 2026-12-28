// Asks the computer how much energy and processor time this program has used. It comes from Lamplighter.
// Every system keeps these counts in its own way, so this is the only file that knows about them.
// The #ifdef lines pick which code gets built: _WIN32 means Windows, and __APPLE__ means a Mac.
#include "meter.h"
#include <chrono>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/resource.h>
#include <sys/time.h>
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <libproc.h>
#endif

Reading Reading::since(const Reading& before) const {
  return {ok && before.ok, has_energy && before.has_energy, joules - before.joules, busy - before.busy, asked - before.answered};
}

// A steady clock. Unlike the time of day, it never jumps when someone changes the clock.
double clock_now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

#ifdef _WIN32

Reading read_meter() {
  double asked = clock_now();
  FILETIME began, ended, system, user;
  if (!GetProcessTimes(GetCurrentProcess(), &began, &ended, &system, &user)) return {};
  auto count = [](FILETIME t) { return t.dwHighDateTime * 4294967296.0 + t.dwLowDateTime; };  // in tenths of a microsecond
  return {true, false, 0, (count(system) + count(user)) / 1e7, 0, asked, clock_now()};
}

#else

static double in_seconds(const rusage& used) {
  return used.ru_utime.tv_sec + used.ru_stime.tv_sec + (used.ru_utime.tv_usec + used.ru_stime.tv_usec) / 1e6;
}

Reading read_meter() {
  Reading reading;
  reading.asked = clock_now();
  usleep(1000);  // the energy count is brought up to date when a program rests, so rest for a moment before reading it
  rusage used;
  reading.ok = getrusage(RUSAGE_SELF, &used) == 0;
  if (reading.ok) reading.busy = in_seconds(used);
#ifdef __APPLE__
  // The Mac counts energy in billionths of a joule for each program, all its workers together. Any program may ask about itself.
  rusage_info_v6 info = {};
  if (proc_pid_rusage(getpid(), RUSAGE_INFO_V6, (rusage_info_t*)&info) == 0 && info.ri_energy_nj > 0) {
    reading.has_energy = true;
    reading.joules = info.ri_energy_nj / 1e9;
  }
#endif
  reading.answered = clock_now();
  return reading;
}

#endif
