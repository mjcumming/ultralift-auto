#include "../dock_buttons.h"

#include <cassert>
#include <initializer_list>

using namespace ultralift;

static DockButtons fresh() {
  DockButtons b;
  assert(dock_gesture(b, 0, 0).kind == Gesture::None);
  return b;
}

int main() {
  // A move runs on release, not on press.
  DockButtons b = fresh();
  assert(dock_gesture(b, kBtnLift, 100).kind == Gesture::None);
  GestureResult r = dock_gesture(b, 0, 300);
  assert(r.kind == Gesture::Tap && r.buttons == kBtnLift);
  assert(dock_gesture(b, 0, 350).kind == Gesture::None);

  // Fingers never land or leave together. Either order locks and never moves.
  for (std::uint8_t first : {kBtnLift, kBtnStop}) {
    b = fresh();
    dock_gesture(b, first, 1000);
    dock_gesture(b, kLockPair, 1400);
    assert(dock_gesture(b, kLockPair, 1400 + kHoldMs - 1).kind == Gesture::None);
    assert(dock_gesture(b, kLockPair, 1400 + kHoldMs).kind == Gesture::LockHold);
    assert(dock_gesture(b, kLockPair, 1400 + 3 * kHoldMs).kind == Gesture::None);  // once
    assert(dock_gesture(b, kBtnLift, 12000).kind == Gesture::None);
    assert(dock_gesture(b, 0, 12100).kind == Gesture::None);
    dock_gesture(b, kBtnReady, 13000);
    assert(dock_gesture(b, 0, 13100).kind == Gesture::Tap);
  }

  // Let go too soon: nothing moves.
  b = fresh();
  dock_gesture(b, kBtnLift, 0 + 10);
  dock_gesture(b, kLockPair, 60);
  dock_gesture(b, kBtnLift, 900);
  assert(dock_gesture(b, 0, 950).kind == Gesture::Other);

  // A break in the hold restarts it.
  b = fresh();
  dock_gesture(b, kLockPair, 1000);
  dock_gesture(b, kBtnStop, 3000);
  dock_gesture(b, kLockPair, 3100);
  assert(dock_gesture(b, kLockPair, 4100).kind == Gesture::None);
  assert(dock_gesture(b, kLockPair, 6100).kind == Gesture::LockHold);

  // A third button spoils it.
  b = fresh();
  dock_gesture(b, kLockPair | kBtnReady, 1000);
  assert(dock_gesture(b, kLockPair, 1100).kind == Gesture::None);
  assert(dock_gesture(b, kLockPair, 9000).kind == Gesture::None);
  assert(dock_gesture(b, 0, 9100).kind == Gesture::Other);

  // Lift then Stop then release: Stop already ran, Lift must not.
  b = fresh();
  dock_gesture(b, kBtnLift, 100);
  dock_gesture(b, kLockPair, 200);
  dock_gesture(b, kBtnStop, 250);
  assert(dock_gesture(b, 0, 300).kind == Gesture::Other);

  // Red on its own is Stop's business.
  b = fresh();
  dock_gesture(b, kBtnStop, 100);
  assert(dock_gesture(b, 0, 200).kind == Gesture::Other);

  // Half a lock hold with a dead red switch does not raise the lift.
  b = fresh();
  dock_gesture(b, kBtnLift, 100);
  assert(dock_gesture(b, 0, 100 + kHoldMs).kind == Gesture::Other);

  // Held down through power-up: wait for a clean release first.
  DockButtons boot;
  assert(dock_gesture(boot, kBtnLift, 50).kind == Gesture::None);
  assert(dock_gesture(boot, 0, 500).kind == Gesture::None);
  dock_gesture(boot, kBtnLower, 600);
  assert(dock_gesture(boot, 0, 700).kind == Gesture::Tap);

  // millis() wraps mid-hold.
  b = fresh();
  dock_gesture(b, kLockPair, 0xFFFFFFF0u);
  assert(dock_gesture(b, kLockPair, kHoldMs - 17).kind == Gesture::None);
  assert(dock_gesture(b, kLockPair, kHoldMs).kind == Gesture::LockHold);
}
