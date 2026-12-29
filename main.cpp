// The Terminal version: does all three jobs with 1, 2, 4 and 8 workers, and prints what each one cost.
#include "contest.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

int main(int count, char** words) {
  bool table = count == 2 && !std::strcmp(words[1], "--csv");
  if (count > 1 && !table) {
    std::fprintf(stderr, "Does three jobs with 1, 2, 4 and 8 workers, and measures each one.\n\n"
                         "  shipwright        for people\n  shipwright --csv  for spreadsheets\n");
    return 2;
  }
  unsigned cores = std::thread::hardware_concurrency();
  if (table) std::printf("job,workers,clock_milliseconds,processor_milliseconds,energy_millijoules,steady_within_percent,fewest_planks,most_planks,rounds,cores\n");
  else std::printf("This computer has %u cores. Each number is the middle one of %d rounds.\n", cores, Contest::ROUNDS);
  Contest contest;
  for (const Job& job : JOBS) {
    contest.start(job, {1, 2, 4, 8});
    while (contest.stage() == Contest::MEASURING) contest.work();
    if (contest.stage() == Contest::NO_MEMORY) { std::fprintf(stderr, "Not enough memory. Close some apps and try again.\n"); return 1; }
    if (contest.stage() != Contest::DONE) { std::fprintf(stderr, "Couldn't measure %s.\n", job.name); return 1; }
    if (!table) std::printf("\n%-11s       clock  processor     energy  steady   planks each\n", job.name);
    for (int crew = 0; crew < 4; crew++) {
      const Cost& cost = contest.cost(crew);
      int workers = contest.workers(crew), laid[CREW] = {};
      for (const Plank& p : cost.log.planks) laid[p.worker]++;
      int fewest = *std::min_element(laid, laid + workers), most = *std::max_element(laid, laid + workers);
      std::string energy;  // blank means this computer doesn't share it
      if (contest.energy()) energy = std::to_string(cost.joules * 1000);
      if (table)
        std::printf("%s,%d,%.4f,%.4f,%s,%.1f,%d,%d,%d,%u\n", job.name, workers, cost.passed * 1000, cost.busy * 1000, energy.c_str(), cost.spread * 100, fewest, most, Contest::ROUNDS, cores);
      else
        std::printf("%d worker%s  %8.1f ms %7.1f ms %10.10s %6.1f%%   %d to %d\n", workers, workers > 1 ? "s" : " ", cost.passed * 1000, cost.busy * 1000, energy.empty() ? "-" : (energy.substr(0, energy.find('.') + 2) + " mJ").c_str(), cost.spread * 100, fewest, most);
    }
  }
  // Did everything really get written? On a full disk, printing fails without a word unless someone asks.
  if (std::fflush(stdout) == 0 && !std::ferror(stdout)) return 0;
  std::fprintf(stderr, "Couldn't save the report.\n");
  return 1;
}
