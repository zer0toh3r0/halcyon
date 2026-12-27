#pragma once
#include "halcyon/Core.hpp"
namespace HAL {
// How fast the mouse turns the view, as the number shooters have always had for it: at 1 the view turns .022 degrees for one count of the mouse.
struct MouseSpeed {
  static constexpr float COUNTS = 2.5f, POINTS = 8.3f;  // usual for the counts of a mouse, and for the points of a pointer the system has already tamed
#ifdef __APPLE__
  static constexpr float USUAL = POINTS;
#else
  static constexpr float USUAL = COUNTS;
#endif
  static constexpr float LEAST = .1f, MOST = 20;
  static float turn(float s) { return s * (.022f * PI / 180); }  // radians for one count
  // Round numbers one or two in a hundred apart, by hundredths, so that they come back from the file as they were.
  static int notch(float s) { return s < 2 ? 1 : s < 5 ? 5 : s < 10 ? 10 : 20; }
  static float neat(float s) {
    const int n = notch(s);
    return clampf(roundf(s * 100 / n) * n / 100, LEAST, MOST);
  }
  static float step(float s, int d) { return neat(s + d * .01f * notch(d < 0 ? s - .001f : s)); }
  // Its place on a slider, 0 to 1: the same way along it is always the same change in the hand.
  static float place(float s) { return logf(s / LEAST) / logf(MOST / LEAST); }
  static float at(float u) { return neat(LEAST * powf(MOST / LEAST, u)); }
  // Up to version 1.2 there were five steps around a usual speed that was three times too fast for a mouse on a PC.
  static float ofStep(int i) {
    static const float g[] = {.5f, .75f, 1, 1.4f, 2};
    return neat(USUAL * g[i]);
  }
};

} // namespace HAL
