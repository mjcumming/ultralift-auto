#pragma once

#include <cstdint>

namespace ultralift {
// Dock button gestures (ADR-022). Left to right the box is
// Stop (red), Lower, Ready, Lift (white).
//
// A press runs from the first button down to the last button up.
//   one move button, released before kHoldMs   -> Tap: run that move
//   the two outside buttons, held kHoldMs      -> LockHold (once)
//   anything else                              -> Other: no move
// Stop does not wait for any of this. Its press calls request_stop directly.
//
// A move button held past kHoldMs is not a tap: it is more likely half of a
// lock hold whose other button did not register.
static const std::uint8_t kBtnLift = 1, kBtnReady = 2, kBtnStop = 4, kBtnLower = 8;
static const std::uint8_t kLockPair = kBtnStop | kBtnLift;
static const std::uint32_t kHoldMs = 3000;

enum class Gesture : std::uint8_t { None, Tap, LockHold, Other };

struct DockButtons {
  bool ready = false;          // false until every button has been seen up
  bool used = false;           // this press already produced its result
  std::uint8_t seen = 0;       // every button that was down during this press
  std::uint32_t first_ms = 0;  // first button down
  std::uint32_t pair_ms = 0;   // both outside buttons down since
  bool pair_on = false;
};

struct GestureResult {
  Gesture kind;
  std::uint8_t buttons;
};

inline GestureResult dock_gesture(DockButtons &b, std::uint8_t down, std::uint32_t now) {
  if (!b.ready) {              // a button stuck or misread at power-up is not a press
    if (down == 0) b.ready = true;
    return {Gesture::None, 0};
  }
  if (down != 0) {
    if (b.seen == 0) b.first_ms = now;
    b.seen |= down;
    const bool pair = down == kLockPair && b.seen == kLockPair;
    if (pair && !b.pair_on) b.pair_ms = now;
    b.pair_on = pair;
    if (pair && !b.used && now - b.pair_ms >= kHoldMs) {
      b.used = true;
      return {Gesture::LockHold, kLockPair};
    }
    return {Gesture::None, 0};
  }
  if (b.seen == 0) return {Gesture::None, 0};
  const std::uint8_t seen = b.seen;
  const bool used = b.used;
  const bool quick = now - b.first_ms < kHoldMs;
  b = DockButtons{};
  b.ready = true;
  if (used) return {Gesture::None, 0};
  const bool one_move = seen == kBtnLift || seen == kBtnReady || seen == kBtnLower;
  return {one_move && quick ? Gesture::Tap : Gesture::Other, seen};
}
}  // namespace ultralift
