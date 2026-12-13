#pragma once

#include <cmath>
#include <cstdint>

namespace ultralift {
// What is on the bunks, and how high Lift should take it (ADR-021).
//
// Field raises, re-read on the October 2026 calibration (58.5° of arm = 100%):
//   Cobalt 0.37 %/s · Crestliner 0.55 %/s · empty 2.17 %/s
// The rate is the first kLoadWindowPct of climb over the time since the
// command, valve travel included.
//
// The Cobalt climbs slowly only until about 40%. From 40 to 50% it runs at
// 1.4 %/s, which reads as an empty lift. A verdict is therefore allowed only
// on a raise that starts at or below kLoadStartMaxPct, so the window closes
// before that fast phase. Ready is about 13%.
static const float kLoadWindowPct = 15.0f;
static const float kLoadStartMaxPct = 22.0f;

enum class Load : std::uint8_t { Unknown, Cobalt, Mid, Light };

inline bool load_window_allowed(float start_pct) {
  return std::isfinite(start_pct) && start_pct <= kLoadStartMaxPct;
}

inline Load classify_load(float rate, float cobalt_max, float light_min) {
  if (!std::isfinite(rate) || rate <= 0.0f) return Load::Unknown;
  if (rate <= cobalt_max) return Load::Cobalt;   // wins if the sliders cross
  if (rate >= light_min) return Load::Light;
  return Load::Mid;
}

// Height the rate is measured on. With both IMUs good it is the average of
// the two sides, so holding one side back to level does not look like a
// faster or slower lift. basis changes when a sensor comes or goes; a window
// that started on another basis is void.
inline int load_basis(bool both_trusted, int height_src) {
  return both_trusted ? 3 : height_src;
}
inline float load_height(int basis, float authority_pct, float stbd_pct, float port_pct) {
  return basis == 3 ? 0.5f * (stbd_pct + port_pct) : authority_pct;
}

struct LiftGeometry {
  float arm_in;     // pivot arm length
  float datum_in;   // bunk height at cal_down; negative = below water
  float cal_down;   // degrees
  float cal_up;
  float cal_max;    // empty ceiling; only read when max_done
  bool max_done;
};

// Bunk inches to percent of the Lowered..Lift span. NAN when off the arm.
inline float bunk_inches_to_pct(float inches, const LiftGeometry &g) {
  const float d2r = 3.14159265f / 180.0f;
  const float span = g.cal_up - g.cal_down;
  if (!std::isfinite(inches) || g.arm_in < 1.0f || !(std::fabs(span) >= 0.5f)) return NAN;
  const float s = std::sin(g.cal_down * d2r) - (inches - g.datum_in) / g.arm_in;
  if (!(s >= -1.0f && s <= 1.0f)) return NAN;
  return (std::asin(s) / d2r - g.cal_down) / span * 100.0f;
}

// Cobalt and Unknown park at the Cobalt target. Anything lighter parks at its
// own inch goal, never below the Cobalt target and never closer to the
// captured empty ceiling than Lift Target %. No ceiling capture, no high goal.
inline float lift_goal_pct(Load load, float target_pct, float mid_in, float light_in,
                           const LiftGeometry &g) {
  if (load != Load::Mid && load != Load::Light) return target_pct;
  if (!g.max_done) return target_pct;
  const float goal = bunk_inches_to_pct(load == Load::Mid ? mid_in : light_in, g);
  const float cap = (g.cal_max - g.cal_down) / (g.cal_up - g.cal_down) * target_pct;
  if (!std::isfinite(goal) || !std::isfinite(cap)) return target_pct;
  const float limited = goal < cap ? goal : cap;
  return limited > target_pct ? limited : target_pct;
}

// A raise that has stopped climbing. At Lift height or above, and level
// enough to park, that is as high as this load goes. Anywhere else it is
// still a fault: a heavy boat, a leak, or a hose off.
inline bool stall_is_ceiling(bool lift_mode, bool manual, bool at_lift, bool level_known,
                             float abs_err, float park_list_max) {
  return lift_mode && !manual && at_lift
      && (!level_known || (std::isfinite(abs_err) && abs_err <= park_list_max));
}
}  // namespace ultralift
