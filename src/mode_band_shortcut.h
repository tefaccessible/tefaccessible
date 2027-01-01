#pragma once
#include <stdint.h>

// MODE + BAND is a single gesture, with the original PE5PVB lock threshold
// (5428b3d) and the short speech shortcut from TEFAccessible e13d867.
namespace ModeBand {
enum : uint8_t { MODE = 1, BAND = 2, BOTH = MODE | BAND };
enum class Gesture : uint8_t { None, Consumed, Short, Long };
constexpr uint32_t lockMs = 1500, debounceMs = 20, graceMs = 150;

// A caller that acts immediately on a single key can give the other key a
// short opportunity to join it. A single tap is NOT a consumed gesture.
// The long action is performed at the threshold, so its cue tells a blind
// user when to release. Both keys must be released before a new action.
template<class ReadMask, class Clock, class Wait, class OnLong>
Gesture capture(ReadMask readMask, Clock clock, Wait wait, uint32_t grace, OnLong onLong) {
  uint8_t mask = readMask();
  const uint32_t first = clock();
  while (mask && mask != BOTH && uint32_t(clock() - first) < grace) {
    wait(5);
    mask = readMask();
  }
  if (mask != BOTH) return Gesture::None;

  const uint32_t start = clock();
  bool breaking = false;
  uint32_t breakAt = start;
  uint32_t held = 0;
  for (;;) {
    mask = readMask();
    const uint32_t now = clock();
    if (mask == BOTH) {
      breaking = false; // ignore brief contact glitches during a hold
      held = now - start;
      if (held >= lockMs) break;
    } else {
      if (!breaking) { breaking = true; breakAt = now; }
      if (uint32_t(now - breakAt) >= debounceMs) {
        held = breakAt - start; // classify using the first stable release edge
        break;
      }
    }
    wait(5);
  }
  const Gesture gesture = held >= lockMs ? Gesture::Long :
                          held >= debounceMs ? Gesture::Short : Gesture::Consumed;
  if (gesture == Gesture::Long) onLong();

  // The second finger may remain down. Require both lines to be released
  // stably, so bounce or staggered release cannot start another gesture.
  bool released = false;
  uint32_t releasedAt = clock();
  for (;;) {
    const uint32_t now = clock();
    if (readMask()) released = false;
    else if (!released) { released = true; releasedAt = now; }
    else if (uint32_t(now - releasedAt) >= debounceMs) break;
    wait(5);
  }
  return gesture;
}
}  // namespace ModeBand

// Shared firmware entry points, also used by views with their own key loop.
bool HandleModeBandShortcut(uint32_t grace);
void KeyLockInput();
