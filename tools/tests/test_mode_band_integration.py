#!/usr/bin/env python3
"""Exercise the shared chord and actual firmware input paths on the host.

GPIO, timing, audio and display are stubbed. Not an ESP32 firmware build.
"""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
ino = (root / "TEF6686_ESP32.ino").read_text(encoding="utf-8")
spectrum = (root / "src/spectrum.cpp").read_text(encoding="utf-8")
logo = (root / "src/slideshow.cpp").read_text(encoding="utf-8")


def extract(source, start, end):
    a = source.index(start)
    return source[a:source.index(end, a)]


stubs = r'''
#include "src/mode_band_shortcut.h"
#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <utility>
#include <vector>
#include <cstring>

static constexpr int MODEBUTTON = 1, BANDBUTTON = 2, BWBUTTON = 4, ROTARY_BUTTON = 8, LOW = 0;
static constexpr int M = MODEBUTTON, B = BANDBUTTON, W = BWBUTTON, R = ROTARY_BUTTON, MB = M | B;
static uint32_t elapsed, epoch;
static std::vector<std::pair<uint32_t, int>> events;
static uint32_t millis() { return epoch + elapsed; }
static void delay(uint32_t n) { elapsed += n; assert(elapsed < 20000); }
static int mask() {
  int value = 0;
  for (auto e : events) { if (elapsed < e.first) break; value = e.second; }
  return value;
}
static int ReadButton(int pin) { return (mask() & pin) ? LOW : 1; }

static bool keylock, memorystore, speechKeyHelp, speech, screenmute, advancedRDS,
  afscreen, rdsstatscreen, menu, BWtune, freqkeypadtune, freqBandPicker,
  spectrumvisible, swgrid, logoView, screensavertriggered, batteryWarningActive,
  touch_detect, firstTouchHandled, touchrepeat;
static int rotary, rotaryclicks, rotarycounter, redraws, flashes, toggles, cancellations, selector;
static uint32_t tottimer, screensavertimer;
static std::vector<std::pair<bool, uint32_t>> cues;
static std::vector<const char*> phrases;
static constexpr bool REVERSE = true;
struct Keypad { void cancelSample() { ++cancellations; } } keypad;
static bool SpectrumControlsActive() { return spectrumvisible || swgrid; }
static void ShowTuneMode() { ++redraws; }
static void cueConfirm() { cues.push_back({true, elapsed}); }
static void cueBack() { cues.push_back({false, elapsed}); }
static void KeyLockFlash() { ++flashes; delay(200); }
static void BatteryWarningDismiss() { batteryWarningActive = false; }
static void WakeToSleep(bool) { screensavertriggered = false; }
static void LogoClose() { logoView = false; }
static void BWSelectorOpen() { ++selector; }
#ifdef TEF_SPEECH
static const char* speechTr(const char *s) { return s; }
static void speak(const char *s) { phrases.push_back(s); }
static void toggleSpeechShortcut() { speech = !speech; ++toggles; }
static bool spectrumSpeechPending;
#else
#define speak(...) ((void)0)
#endif
#define LONG_PRESS 1000
'''

test = r'''
static void timeline(std::initializer_list<std::pair<uint32_t, int>> e, uint32_t start = 0) {
  events = e; elapsed = 0; epoch = start;
}
static void reset(bool enabled = true) {
  timeline({});
  keylock = memorystore = speechKeyHelp = false; speech = enabled;
  screenmute = advancedRDS = afscreen = rdsstatscreen = menu = BWtune =
    freqkeypadtune = freqBandPicker = spectrumvisible = swgrid = logoView =
    screensavertriggered = batteryWarningActive = touch_detect = firstTouchHandled = touchrepeat = false;
  rotary = rotaryclicks = rotarycounter = redraws = flashes = toggles = cancellations = selector = 0;
  held = 0; heldSince = 0; ignoreKeys = touchPlot = touchFreq = false;
#ifdef TEF_SPEECH
  spectrumSpeechPending = false;
#endif
  cues.clear(); phrases.clear(); ResetModeBandInput();
}
static void gesture(std::initializer_list<std::pair<uint32_t, int>> e, ModeBand::Gesture want,
                    uint32_t grace = 0, uint32_t longAt = 1500, uint32_t start = 0) {
  timeline(e, start);
  std::vector<uint32_t> calls;
  auto got = ModeBand::capture([] { return uint8_t(mask() & MB); }, millis, delay, grace,
                               [&] { calls.push_back(elapsed); });
  assert(got == want);
  if (want == ModeBand::Gesture::Long) assert(calls == std::vector<uint32_t>{longAt});
  else assert(calls.empty());
  if (got != ModeBand::Gesture::None) assert(mask() == 0);
}
static void core() {
  using G = ModeBand::Gesture;
  gesture({}, G::None, 150);
  gesture({{0,M},{50,0}}, G::None, 150);
  gesture({{0,B},{200,0}}, G::None, 150);
  gesture({{0,MB},{100,0}}, G::Short);
  gesture({{0,M},{100,MB},{250,0}}, G::Short, 150);
  gesture({{0,B},{100,MB},{250,0}}, G::Short, 150);
  gesture({{0,MB},{1495,0}}, G::Short);
  gesture({{0,MB},{1500,0}}, G::Long, 0, 1520);
  gesture({{0,MB},{1505,0}}, G::Long);
  gesture({{0,MB},{300,B},{3000,0}}, G::Short);
  gesture({{0,MB},{10,0}}, G::Consumed);
  gesture({{0,MB},{700,M},{710,MB},{1600,0}}, G::Long);
  gesture({{0,MB},{80,0},{105,MB},{115,0}}, G::Short);
  gesture({{0,MB},{1600,0}}, G::Long, 0, 1500, UINT32_MAX-400);
  gesture({{0,M},{100,MB},{1800,B},{1900,0}}, G::Long, 150, 1600);
}
static void expectShort(bool enabled, bool locked) {
  assert(keylock == locked && cues.empty());
#ifdef TEF_SPEECH
  assert(speech != enabled && toggles == 1 && !speechKeyHelp);
#else
  assert(speech == enabled && toggles == 0);
#endif
}
static void expectLong(bool enabled, bool locked, uint32_t at) {
  assert(keylock == locked && speech == enabled && toggles == 0 && !speechKeyHelp);
  assert(cues.size() == 1 && cues[0].first == locked && cues[0].second == at);
  assert(cancellations == 2 && !rotary && !rotaryclicks && !rotarycounter && !memorystore);
#ifdef TEF_SPEECH
  assert(phrases.size() == 1 && !std::strcmp(phrases[0], locked ? "Keys locked" : "Keys unlocked"));
#endif
}
static void mainInput() {
  for (bool enabled : {false,true}) {
    reset(enabled); speechKeyHelp = true;
    timeline({{0,MB},{120,0}}); assert(HandleModeBandShortcut(0)); expectShort(enabled,false);
    reset(enabled); keylock = true;
    timeline({{0,MB},{120,0}}); KeyLockInput(); expectShort(enabled,true);
    reset(enabled); memorystore = speechKeyHelp = touch_detect = firstTouchHandled = touchrepeat = true;
    rotary = rotaryclicks = rotarycounter = 1;
    timeline({{0,MB},{1800,0}}); assert(HandleModeBandShortcut(0)); expectLong(enabled,true,1500);
    assert(redraws == 1 && !touch_detect && !firstTouchHandled && !touchrepeat);
    reset(enabled); keylock = true;
    timeline({{0,B},{250,MB},{1950,0}}); KeyLockInput(); expectLong(enabled,false,1750);
    reset(enabled); keylock = true;
    timeline({{0,M},{30,0}}); KeyLockInput(); assert(keylock && flashes == 1 && !toggles);
    reset(enabled); keylock = true; rotary = 1;
    KeyLockInput(); assert(keylock && flashes == 1 && !rotary);
  }
  reset(); timeline({{0,M},{40,0}}); assert(!PrepareModeBandInput() && modeTap && !bandTap && modeHeldMs == 40);
  reset(); timeline({{0,B},{35,0}}); assert(!PrepareModeBandInput() && bandTap && !modeTap && bandHeldMs == 35);
  reset(); timeline({{0,M},{1200,0}}); assert(!PrepareModeBandInput() && !modeTap && modeHeldMs == 150);
  for (int first : {M,B}) {
    reset(); timeline({{0,first | W},{100,0}}); assert(!PrepareModeBandInput() && elapsed == 0 && mask() == (first | W));
  }
  reset(); timeline({{0,M},{100,MB},{250,0}}); assert(PrepareModeBandInput() && !modeTap && !bandTap); expectShort(true,false);
  reset(); timeline({{0,M},{300,MB},{2000,0}}); assert(!PrepareModeBandInput()); delay(150);
  assert(HandleModeBandShortcut(0)); expectLong(true,true,1800);
}
static void views() {
  reset(); spectrumvisible = true;
  timeline({{0,B},{250,MB},{550,0}});
  assert(Poll() == KEY_NONE && held == 2); delay(100);
  assert(Poll() == KEY_NONE && !held); expectShort(true,false);
  assert(Poll() == KEY_NONE); // No spurious BAND event on release.
  reset(); spectrumvisible = true;
  timeline({{0,M},{50,0}}); assert(Poll() == KEY_BACK);
  reset(); spectrumvisible = true;
  timeline({{0,B},{50,0}}); assert(Poll() == KEY_NONE); assert(Poll() == KEY_BAND);
  reset(); spectrumvisible = true;
  timeline({{0,B},{1100,0}}); assert(Poll() == KEY_NONE); delay(950); assert(Poll() == KEY_HOLDBAND);
  reset(); spectrumvisible = true;
  timeline({{0,MB},{1800,0}}); assert(Poll() == KEY_NONE); expectLong(true,true,1500);
  assert(!redraws && !held); rotary = 1; assert(Poll() == KEY_NONE && !rotary && keylock);
  timeline({{0,MB},{1700,0}}); assert(Poll() == KEY_NONE && !keylock && !redraws);
  reset(); swgrid = true;
  timeline({{0,MB},{1800,0}}); assert(Poll() == KEY_NONE); expectLong(true,true,1500); assert(!redraws);
  reset(); logoView = true;
  timeline({{0,MB},{100,0}}); assert(LogoLoop() && logoView); expectShort(true,false);
  reset(); logoView = true;
  timeline({{0,MB},{1800,0}}); assert(LogoLoop() && logoView); expectLong(true,true,1500); assert(!redraws);
  timeline({{0,M},{120,0}}); assert(LogoLoop() && logoView && keylock);
  timeline({{0,MB},{1800,0}}); assert(LogoLoop() && logoView && !keylock && !redraws);
  timeline({{0,M},{80,0}}); assert(LogoLoop() && !logoView);
  reset(); logoView = true;
  timeline({{0,W},{50,0}}); assert(LogoLoop() && !logoView && selector == 1);
}
int main() {
  core(); mainInput(); views();
  std::cout << "Gesture, main input, spectrum/grid and logo tests passed\n";
}
'''

parts = [
    extract(ino, "static bool modeTap = ", "static bool DXReaderActive();"),
    extract(ino, "static bool PrepareModeBandInput() {", "void loop() {"),
    extract(ino, "static void ClearLockedInputs() {", "void showAutoSquelch("),
    # Touch hardware is not part of the test; use actual button dispatch.
    extract(spectrum, "enum SpectrumKey {", "static unsigned long touchAt;"),
    extract(spectrum, "static int Buttons() {", "static bool TouchRead("),
    extract(spectrum, "static void WaitForRelease() {", "static void TuneStep("),
    logo[logo.index("bool LogoLoop() {"):],
]
with tempfile.TemporaryDirectory() as temp:
    temp = Path(temp)
    cpp = temp / "mode_band.cpp"
    cpp.write_text(stubs + "\n".join(parts) + test)
    for name, flags in [("standard", []), ("speech", ["-DTEF_SPEECH"])]:
        out = temp / name
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++11", "-O2",
                        "-Wall", "-Wextra", "-Werror", "-I", str(root),
                        *flags, str(cpp), "-o", str(out)], check=True)
        print(name + ":", flush=True)
        subprocess.run([str(out)], check=True)
