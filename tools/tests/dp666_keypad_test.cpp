#include "../../src/dp666_keypad.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <vector>

using Key = DP666Keypad;
using Context = Key::Context;

struct Rig {
  Key decoder;
  uint16_t idle;
  uint32_t now = 100;
  Context context;
  bool locked = false;
  std::vector<int> events;

  explicit Rig(uint16_t rest, Context mode = Context::Disabled) : idle(rest), context(mode) {
    decoder.learnIdle(idle);
    sample(0);
  }
  void sample(uint16_t down, unsigned ms = 25) {
    now += ms;
    int event = decoder.poll(idle ^ down, context, locked, now);
    if (event != Key::None) events.push_back(event);
  }
  void stable(uint16_t down) { sample(down); sample(down); }
  void tap(uint16_t down) { stable(down); stable(0); }
  void hold(uint16_t down, unsigned ms) {
    stable(down);
    for (unsigned elapsed = 0; elapsed < ms; elapsed += 25) sample(down);
  }
  void expect(std::initializer_list<int> want) {
    if (events != std::vector<int>(want)) {
      std::fprintf(stderr, "expected:");
      for (int n : want) std::fprintf(stderr, " %d", n);
      std::fprintf(stderr, "\nactual:");
      for (int n : events) std::fprintf(stderr, " %d", n);
      std::fprintf(stderr, "\n");
      std::abort();
    }
    events.clear();
  }
};

static constexpr uint16_t DX = 1u << 2;
static constexpr uint16_t ENTER = 1u << 7;
static constexpr uint16_t ZERO = 1u << 5;
static constexpr uint16_t ONE = 1u << 11;
static constexpr uint16_t TWO = 1u << 0;
static constexpr uint16_t THREE = 1u << 1;

static void electrical(uint16_t idle) {
  Rig r(idle);
  static constexpr int values[12] = {2,3,-1,5,6,0,9,13,8,7,4,1};
  for (unsigned pin = 0; pin < 12; ++pin) {
    r.tap(1u << pin);
    if (values[pin] != -1) r.expect({values[pin]});
    else r.expect({});
  }
  r.tap(0xF000);                     // unconnected pins cannot enter digits
  r.expect({});
  r.sample(ONE, 1); r.sample(0, 1); r.stable(0);
  r.expect({});                       // transient
  r.stable(ONE); r.stable(ONE | TWO); r.stable(TWO);
  r.stable(TWO | THREE); r.stable(THREE); r.stable(0);
  r.expect({1,2,3});                   // rollover, without repetitions
  r.context = Context::Backspace;
  r.tap(DX);
  r.expect({Key::Backspace});
  r.hold(DX, 800); r.stable(0);       // a long DX in edit mode still deletes just one digit
  r.expect({Key::Backspace});
  r.stable(DX); r.context = Context::Disabled; r.stable(0);
  r.expect({});                       // context changed before release
  r.context = Context::Backspace;
  r.stable(DX); r.stable(DX | ONE); r.stable(ONE); r.stable(0);
  r.expect({1});                     // DX overlapping a digit is not a deletion
}

static void reader(uint16_t idle) {
  Rig r(idle, Context::Reader);
  r.tap(ONE); r.expect({1});
  r.hold(ONE, 650); r.stable(0); r.expect({201});
  r.hold(ENTER, 650); r.stable(0); r.expect({213});
  r.hold(ZERO, 650); r.stable(0); r.expect({200});
  r.tap(DX); r.expect({Key::Next});
  r.hold(DX, 650); r.stable(0); r.expect({Key::Summary});
  r.stable(ONE); r.stable(ONE | TWO); r.stable(TWO);
  r.context = Context::Backspace;      // dispatcher consumed first confirmed digit
  r.stable(TWO | THREE); r.stable(THREE); r.stable(0);
  r.expect({1,2,3});
  r.hold(ENTER, 650); r.stable(0); r.expect({13}); // edit mode never repeats speech
  r.hold(ONE, 650); r.stable(0); r.expect({1});   // edit mode never recalls a preset
  r.context = Context::Disabled;
  r.hold(ZERO, 650); r.stable(0); r.expect({0});  // speech disabled
}

static void chords(uint16_t idle) {
  Rig r(idle, Context::Reader);
  r.stable(DX); r.stable(DX | ZERO); r.stable(ZERO); r.stable(0);
  r.expect({Key::Stop});
  r.stable(ZERO); r.stable(DX | ZERO); r.stable(DX); r.stable(0);
  r.expect({Key::Stop});
  r.hold(DX | ENTER, 1050); r.stable(ENTER); r.stable(0);
  r.expect({Key::HelpToggle});
  r.hold(DX | ENTER, 400); r.stable(DX); r.stable(0);
  r.expect({});
  r.hold(DX | ENTER, 400); r.hold(ENTER, 900); r.stable(0);
  r.expect({});                      // hold threshold is for BOTH keys
  r.context = Context::Help;
  r.hold(ONE, 650); r.expect({}); r.stable(0); r.expect({201});
  r.hold(DX, 650); r.stable(0); r.expect({Key::Summary});
  r.stable(ENTER); r.hold(DX | ENTER, 1050); r.stable(DX); r.stable(0);
  r.expect({Key::HelpToggle});
  r.context = Context::Reader;
  r.stable(DX | ZERO); r.stable(DX | ZERO | TWO); r.stable(0);
  r.expect({});                       // unrelated key cancels an ambiguous chord
  r.context = Context::Backspace;
  r.hold(DX | ENTER, 1100); r.stable(0);
  r.expect({13});                     // editing wins over both speech chords
  r.hold(DX | ZERO, 300); r.stable(0);
  r.expect({0});
}

static void guards(uint16_t idle) {
  Rig r(idle, Context::Reader);
  assert(!r.decoder.anyPressed(idle));
  assert(!r.decoder.anyPressed(idle ^ 0xF000));
  assert(r.decoder.anyPressed(idle ^ ONE));
  r.context = Context::Backspace;
  r.stable(DX);
  r.decoder.cancelSample(); r.stable(0); r.expect({});
  r.tap(DX); r.expect({Key::Backspace});
  r.context = Context::Reader;
  r.stable(ONE);
  r.decoder.cancelSample();
  r.stable(ONE); r.stable(0); r.expect({});
  r.tap(ONE); r.expect({1});
  r.stable(TWO); r.locked = true; r.stable(TWO);
  r.expect({});
  r.stable(0);
  r.tap(THREE); r.expect({Key::Locked});
  r.stable(ONE); r.expect({Key::Locked});
  r.locked = false; r.stable(ONE); r.stable(0);
  r.expect({});
  r.tap(ONE); r.expect({1});
  r.context = Context::Disabled;
  r.hold(TWO, 2200); r.expect({2});
  r.stable(TWO | THREE); r.stable(TWO); r.stable(0);
  r.expect({3});                     // a stuck key does not block the rest
  r.tap(TWO); r.expect({2});           // recovered line works again
  r.now = UINT32_MAX - 50; r.tap(ONE); r.expect({1}); // unsigned timer rollover
  // Polarity is learned from the available samples; a held-at-boot line
  // is electrically ambiguous until it stays away for long enough.
  Rig recovered(idle ^ DX, Context::Disabled);
  recovered.hold(DX, 10200); recovered.expect({});
  recovered.idle ^= DX;
  recovered.context = Context::Backspace;
  recovered.tap(DX); recovered.expect({Key::Backspace});
  Rig releasedAtBoot(idle ^ ONE, Context::Reader);
  releasedAtBoot.hold(ONE, 10200); releasedAtBoot.expect({});
  releasedAtBoot.idle ^= ONE;
  releasedAtBoot.tap(ONE); releasedAtBoot.expect({1});
}

int main() {
  for (uint16_t idle : {0x0FFF, 0x0000, 0x0A55, 0xF5AA}) {
    electrical(idle);
    reader(idle);
    chords(idle);
    guards(idle);
  }
  for (uint16_t idle = 0; idle <= 0x0FFF; ++idle) {
    Rig r(idle, Context::Backspace);
    r.tap(ONE); r.tap(DX); r.tap(TWO); r.tap(ENTER);
    r.expect({1, Key::Backspace, 2, 13});
  }
  std::puts("DP-666 keypad: 16 scenario groups and all 4096 idle patterns passed.");
}
