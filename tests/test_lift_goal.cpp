#include "../lift_goal.h"

#include <cassert>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace ultralift;

static bool near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }

// Live captures, December 2026.
static const LiftGeometry STBD = {51.0f, -13.0f, 53.77258f, -4.724121f, -23.85681f, true};
static const LiftGeometry PORT = {51.0f, -13.0f, 53.80005f, -2.609253f, -22.99438f, true};

static float pct(float angle, const LiftGeometry &g) {
  return (angle - g.cal_down) / (g.cal_up - g.cal_down) * 100.0f;
}

// Replay a recorded raise through the same window the firmware uses.
static float replay(const std::string &file, int skip_rows = 0) {
  std::ifstream in(file);
  assert(in.good());
  std::string line;
  std::getline(in, line);
  float start = NAN;
  double t0 = 0;
  while (std::getline(in, line)) {
    std::vector<std::string> c;
    std::stringstream ss(line);
    for (std::string cell; std::getline(ss, cell, ',');) c.push_back(cell);
    if (c.size() < 6 || c[2].find("aising") == std::string::npos || c[4].empty() || c[5].empty()) continue;
    if (skip_rows-- > 0) continue;
    const double t = std::stod(c[1]);
    const float h = load_height(3, NAN, pct(std::stof(c[4]), STBD), pct(std::stof(c[5]), PORT));
    if (!std::isfinite(start)) { start = h; t0 = t; if (!load_window_allowed(start)) return NAN; }
    if (h - start >= kLoadWindowPct) return (h - start) / float(t - t0);
  }
  return NAN;
}

int main(int argc, char **argv) {
  const std::string dir = argc > 1 ? argv[1] : "field-data/";
  const float cobalt_max = 0.50f, light_min = 1.20f;

  const float cobalt = replay(dir + "loaded_raise_2026-07-19.csv");
  const float crest = replay(dir + "crestliner_fishhawk_raise_ready_to_lift_2026-08-06.csv");
  const float empty = replay(dir + "empty_raise_2026-07-19.csv");
  assert(near(cobalt, 0.36f, 0.03f));
  assert(near(crest, 0.54f, 0.03f));
  assert(empty > 2.0f);
  assert(classify_load(cobalt, cobalt_max, light_min) == Load::Cobalt);
  assert(classify_load(crest, cobalt_max, light_min) == Load::Mid);
  assert(classify_load(empty, cobalt_max, light_min) == Load::Light);
  // The August cutoff, on today's scale, calls the Crestliner a Cobalt.
  assert(classify_load(crest, 0.60f, light_min) == Load::Cobalt);

  // Resuming a Cobalt raise partway up gets no verdict.
  assert(!load_window_allowed(22.1f));
  assert(load_window_allowed(13.4f));
  assert(load_window_allowed(-2.0f));
  assert(!load_window_allowed(NAN));
  assert(std::isnan(replay(dir + "loaded_raise_2026-07-19.csv", 45)));
  assert(classify_load(NAN, cobalt_max, light_min) == Load::Unknown);
  assert(classify_load(0.0f, cobalt_max, light_min) == Load::Unknown);

  // Throttling one side moves the sides apart, not the average.
  assert(near(load_height(load_basis(true, 1), 20.0f, 18.0f, 22.0f), 20.0f, 0.001f));
  assert(near(load_height(load_basis(false, 2), 22.0f, 18.0f, 22.0f), 22.0f, 0.001f));
  assert(load_basis(true, 1) != load_basis(false, 1));

  // Inches. The Cobalt target is about 31 in, and 42 in is under the 44 in
  // the jet ski reached.
  assert(near(bunk_inches_to_pct(30.8f, STBD), 97.0f, 0.4f));
  assert(near(bunk_inches_to_pct(44.1f, STBD), 123.1f, 0.5f));
  assert(std::isnan(bunk_inches_to_pct(200.0f, STBD)));
  assert(std::isnan(bunk_inches_to_pct(NAN, STBD)));

  assert(lift_goal_pct(Load::Cobalt, 97.0f, 42.0f, 42.0f, STBD) == 97.0f);
  assert(lift_goal_pct(Load::Unknown, 97.0f, 42.0f, 42.0f, STBD) == 97.0f);
  const float high = lift_goal_pct(Load::Light, 97.0f, 36.0f, 42.0f, STBD);
  assert(high > 117.0f && high < 120.0f);
  const float mid = lift_goal_pct(Load::Mid, 97.0f, 36.0f, 42.0f, STBD);
  assert(mid > 97.0f && mid < high);
  // Never below the Cobalt target, never at the captured ceiling.
  assert(lift_goal_pct(Load::Light, 97.0f, 42.0f, 20.0f, STBD) == 97.0f);
  assert(near(lift_goal_pct(Load::Light, 97.0f, 42.0f, 48.5f, STBD), 128.7f, 0.2f));
  LiftGeometry none = STBD;
  none.max_done = false;
  assert(lift_goal_pct(Load::Light, 97.0f, 42.0f, 42.0f, none) == 97.0f);

  // Stopped climbing: a ceiling up top, a fault anywhere else.
  assert(stall_is_ceiling(true, false, true, true, 0.6f, 2.5f));
  assert(!stall_is_ceiling(true, false, false, true, 0.6f, 2.5f));
  assert(!stall_is_ceiling(true, false, true, true, 2.6f, 2.5f));
  assert(!stall_is_ceiling(true, false, true, true, NAN, 2.5f));
  assert(!stall_is_ceiling(true, true, true, true, 0.0f, 2.5f));
  assert(!stall_is_ceiling(false, false, true, true, 0.0f, 2.5f));
  assert(stall_is_ceiling(true, false, true, false, NAN, 2.5f));
}
