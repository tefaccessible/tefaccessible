#pragma once
#include <stdint.h>

// Common PCA9555 decoder, based on PE5PVB 0744b5e (per-line rest levels)
// and TEFAccessible c6cd50b (overlapping keys and independent DX handling).
// P0..P11 only. The upper four lines do not belong to the keypad.
// Keep electrical input decoding independent from speech and the GUI.
class DP666Keypad {
 public:
  enum class Context : uint8_t { Disabled, Backspace, Reader, Help };
  enum Event : int { None = -1, Summary = 126, Backspace = 127, Next = 128,
                     Stop = 300, HelpToggle = 301, Locked = 302 };

  void learnIdle(uint16_t raw) {
    idle = raw & keyMask;
    initialized = true;
  }

  bool anyPressed(uint16_t raw) const {
    return initialized && ((raw ^ idle) & keyMask & ~ignored);
  }

  // A failed read is not a release. Drop unfinished actions and wait for
  // any lines that are still down on the next good sample to be released.
  void cancelSample() {
    recovering = true;
    clearActions();
  }

  int poll(uint16_t raw, Context context, bool locked, uint32_t now) {
    raw &= keyMask;
    if (!initialized) {
      learnIdle(raw);
      return None;
    }

    uint16_t away = raw ^ idle;
    ignored &= away;
    for (unsigned pin = 0; pin < 12; ++pin) {
      const uint16_t bit = 1u << pin;
      if (!(away & bit)) continue;
      if (!(previousAway & bit)) {
        awaySince[pin] = now;
      } else if (!(known & bit) && now - awaySince[pin] > 10000u) {
        // A key held during the initial sample can look like reversed
        // polarity. Only relearn a line whose polarity is not yet known.
        idle ^= bit;
        known |= bit;
        away &= ~bit;
        ignored &= ~bit;
        discard(bit);
      } else if (now - awaySince[pin] > 2000u) {
        ignored |= bit;
        discard(bit);                 // never synthesize a click on timeout
      }
    }
    previousAway = away;

    if (recovering || locked != wasLocked) {
      recovering = false;
      wasLocked = locked;
      candidate = confirmed = 0;
      ignored |= away;
      clearActions();
    }
    // When locked, consume the input without allowing a held key to escape
    // through the subsequent unlock.
    const uint16_t input = away & ~ignored;
    const uint16_t before = confirmed;
    for (unsigned pin = 0; pin < 12; ++pin) {
      const uint16_t bit = 1u << pin;
      if ((input ^ candidate) & bit) {
        candidate ^= bit;
        changedAt[pin] = now;
      } else if (((candidate ^ confirmed) & bit) && now - changedAt[pin] >= 20u) {
        confirmed ^= bit;
      }
    }
    const uint16_t newlyDown = confirmed & ~before;
    known |= before & ~confirmed & ~away; // only a debounced release confirms polarity
    if (locked) {
      clearActions();
      return newlyDown ? Locked : None;
    }

    const bool shortcuts = context == Context::Reader || context == Context::Help;
    const uint16_t digits = confirmed & ~dxMask;
    const uint16_t newDigits = newlyDown & ~dxMask;
    const bool dxDown = (confirmed & dxMask) != 0;

    // Recognize only the two existing speech chords, and only when the
    // input is not editing a frequency. Delay their individual key actions.
    if (chord) {
      if (!shortcuts || (confirmed & ~chord)) chordCancelled = true;
      if (before == chord && now - chordAt >= 1000u) chordLong = true;
      if (!(confirmed & chord)) {
        if (!chordCancelled && (chord == stopMask || chordLong))
          enqueue(chord == stopMask ? Stop : HelpToggle);
        chord = 0;
      }
      return pop();
    }
    if (shortcuts && (confirmed == stopMask || confirmed == helpMask) &&
        (newlyDown != 0) && (newDigits || pending == digits) &&
        !(alreadySent & digits)) {
      chord = confirmed;
      chordAt = now;
      chordLong = chordCancelled = false;
      pending = 0;
      dxArmed = Context::Disabled;
      return pop();
    }

    alreadySent &= digits;             // each physical digit counts once
    if (pending) {
      if (!(pending & digits) || newDigits) {
        // Flush the earlier digit before a later overlapping key. Holding
        // two ordinary keys must not cause a shortcut or discard a digit.
        const bool released = !(pending & digits);
        const bool longKey = released && !newDigits && shortcuts && !(before & dxMask) &&
                             now - pressedAt >= 600u;
        enqueue(longKey ? 200 + valueOf(pending) : valueOf(pending));
        alreadySent |= pending & digits;
        pending = 0;
      } else if (!shortcuts) {
        // The first digit may have entered frequency/preset editing while
        // the next is still held; do not make that next digit a shortcut.
        enqueue(valueOf(pending));
        alreadySent |= pending;
        pending = 0;
      } else if (digits == pending && !dxDown && now - pressedAt >= 600u) {
        // An unverified line may be a key released after being held at
        // boot. Defer its first long action until a real release.
        if (context != Context::Help && (known & pending)) {
          enqueue(200 + valueOf(pending));
          alreadySent |= pending;
          pending = 0;
        }
      }
    }
    if (newDigits && !(newDigits & (newDigits - 1))) {
      // If another digit was held, this is ordinary typing, not a long-key
      // shortcut. A simultaneous initial multi-digit press has no defined
      // order and is ignored, just as in PE5PVB.
      if (shortcuts && !(before & ~dxMask) && !dxDown) {
        pending = newDigits;
        pressedAt = now;
      } else {
        enqueue(valueOf(newDigits));
        alreadySent |= newDigits;
      }
    }

    // DX is deliberately independent of the digit scanner and can only
    // deliver a click after a debounced release in the same context.
    if ((newlyDown & dxMask) && !digits && !newDigits) {
      dxArmed = context;
      dxPressedAt = now;
    }
    if (digits || context != dxArmed) dxArmed = Context::Disabled;
    if ((before & dxMask) && !dxDown) {
      if (dxArmed == Context::Backspace) enqueue(Backspace);
      else if (dxArmed == Context::Reader || dxArmed == Context::Help)
        enqueue(now - dxPressedAt >= 600u ? Summary : Next);
      dxArmed = Context::Disabled;
    }
    return pop();
  }

 private:
  static constexpr uint16_t keyMask = 0x0FFF, dxMask = 0x0004;
  static constexpr uint16_t stopMask = 0x0024, helpMask = 0x0084;
  bool initialized = false, recovering = false, wasLocked = false;
  uint16_t idle = 0, ignored = 0, known = 0, previousAway = 0;
  uint16_t candidate = 0, confirmed = 0;
  uint32_t awaySince[12] = {}, changedAt[12] = {};
  uint16_t pending = 0, alreadySent = 0, chord = 0;
  uint32_t pressedAt = 0, dxPressedAt = 0, chordAt = 0;
  bool chordLong = false, chordCancelled = false;
  Context dxArmed = Context::Disabled;
  // At most an older overlapping digit and a new digit can be enqueued in
  // one sample. The consumer drains one event on every poll.
  int queue[4] = {};
  uint8_t readPos = 0, count = 0;

  void enqueue(int event) {
    if (count < 4) {
      queue[(readPos + count) % 4] = event;
      ++count;
    }
  }
  int pop() {
    if (!count) return None;
    int event = queue[readPos];
    readPos = (readPos + 1) % 4;
    --count;
    return event;
  }
  void clearActions() {
    pending = alreadySent = chord = 0;
    dxArmed = Context::Disabled;
    readPos = count = 0;
  }
  void discard(uint16_t bit) {
    if (pending & bit) pending = 0;
    if (bit == dxMask) dxArmed = Context::Disabled;
    if (chord & bit) chordCancelled = true;
  }
  static int valueOf(uint16_t key) {
    static constexpr int values[12] = {2, 3, 127, 5, 6, 0, 9, 13, 8, 7, 4, 1};
    unsigned pin = 0;
    while (!(key & (1u << pin))) ++pin;
    return values[pin];
  }
};
