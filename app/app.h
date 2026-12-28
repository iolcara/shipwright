#pragma once
#include "../contest.h"
#include "canvas.h"
#include "scene.h"

// The whole app except the window: the buttons, the measuring, the replay and the dashboard
class App {
 public:
  static const int W = 480, H = 300;  // the size of the canvas

  // Tests hand in a pretend meter and pretend work. The real app uses the real ones.
  explicit App(Reading (*meter)() = read_meter, Log (*work)(const Job&, Yard&, int) = build, double warm = 0.03)
      : contest(meter, work, warm) { gather(); }

  void type(char letter);      // Space starts or stops, 1 to 3 pick a job, R plays it again
  void click(int x, int y);    // in canvas pixels
  void tick();                 // one frame: measure a little, or move the picture
  bool moving() const;         // is there anything left to do, with someone there to see it? If not, the window can stop its timer to save power.
  bool redraw(Canvas& canvas) const;  // draw only if the picture has changed. True if it did.
  void draw(Canvas& canvas) const;

  bool still = false;          // less movement, for people who ask their Mac for that
  bool visible = true;         // false while the window is minimized or fully covered
  Contest contest;
  Scene scene;
  int job = 0;                 // which of JOBS is chosen

  std::string headline() const;                // the big line
  std::string note(int line) const;            // the small lines under it
  std::string figure(int crew, int row) const;  // one number on the dashboard
  static const int NOTES = 4, FIGURES = 6;
  static constexpr int SHOW = 180, CHEER = 75;     // in frames, at 15 a second like an old game: 12 seconds of work, then 5 of cheering

 private:
  void press();
  void choose(int which);
  void replay();
  void gather();               // both crews in their places, before any work
  void picture(double when);   // sets the scene to this many real seconds after the work began
  double finish(int crew) const;  // when this crew laid its last plank
  bool busy() const { return contest.stage() == Contest::MEASURING; }

  int played = -1;             // frames of the replay so far, or -1 when it isn't playing
};
