#!/usr/bin/env python3
"""Exercise the actual keypad context selection and dispatch from the .ino.

This is a host test with hardware/GUI stubs, NOT an ESP32 firmware build.
Run with Python 3 and a C++11 compiler (CXX defaults to g++).
"""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / "TEF6686_ESP32.ino").read_text(encoding="utf-8")
start = source.index("static bool DirectFrequencyEntryActive() {")
end = source.index("void ShowNum(int val, int color, int colorSmooth)", start)
get_num = source[start:end]
start = source.index("    if (num != DP666Keypad::None && keylock) {", source.index("// Read the keypad on interrupt"))
end = source.index("\n  }\n\n  if (screensaverset", start)
dispatch = source[start:end]

stubs = r'''
#include "src/dp666_keypad.h"
#include <cassert>
#include <cstdint>
#include <vector>
#include <initializer_list>
#include <iostream>

static DP666Keypad keypad;
static uint16_t raw;
static uint32_t clockMs;
static uint32_t keypadtimer;
static uint32_t millis() { return clockMs; }
static bool readKeypadInputs(uint16_t &out) { out = raw; return true; }
static bool speech = false, speechKeyHelp = false;
static bool speechEnabled() {
#ifdef TEF_SPEECH
  return speech;
#else
  return false;
#endif
}
static constexpr int TUNE_MEM = 1;
static int freq_in = 0, tunemode = 0, freqPickerCount = 3, freqPickerSel = 0;
static bool memorystore = false, scandxmode = false, screenmute = false, keylock = false;
static bool screensavertriggered = false, batteryWarningActive = false, BWtune = false;
static bool freqkeypadtune = false, freqBandPicker = false, menu = false;
static bool advancedRDS = false, rdsstatscreen = false, afscreen = false;
static bool REVERSE = true;

static std::vector<int> calls;
static void WakeToSleep(bool) { screensavertriggered = false; calls.push_back(900); }
static void KeyLockFlash() { calls.push_back(901); }
static void NumpadProcess(int n) { calls.push_back(n); if (n == 13) freq_in = 0; else freq_in = freq_in * 10 + n; }
static void NumpadBackspace() { if (freq_in) { freq_in /= 10; calls.push_back(127); } }
static void FreqInputBackspace() { calls.push_back(1127); freq_in /= 10; }
static void FreqInputNumber(int n) { calls.push_back(1000 + n); }
static void FreqPickerConfirm() { calls.push_back(1100 + freqPickerSel); }
#ifdef TEF_SPEECH
static void speechStop() { calls.push_back(300); }
static const char* speechTr(const char *s) { return s; }
static void speak(const char*) { calls.push_back(301); }
static void speechHelpKey(int key) { calls.push_back(2000 + key); }
static void speechReaderStep(int step) { calls.push_back(step == 1 ? 128 : 129); }
static void speechWhereAmI() { calls.push_back(126); }
static void speechRecallMemory(int n) { calls.push_back(200 + n); }
static void speechSleepTimerStep() { calls.push_back(200); }
static void speechRepeat() { calls.push_back(213); }
#endif
'''
test = r'''
static constexpr uint16_t idle = 0x0A55;
static constexpr uint16_t one = 1 << 11, two = 1 << 0, three = 1 << 1;
static constexpr uint16_t dx = 1 << 2, enter = 1 << 7, zero = 1 << 5;
static void sample(uint16_t mask) {
  raw = idle ^ mask; clockMs += 25; dispatch(GetNum());
}
static void stable(uint16_t mask) { sample(mask); sample(mask); }
static void tap(uint16_t mask) { stable(mask); stable(0); }
static void hold(uint16_t mask, unsigned ms) {
  stable(mask); for (unsigned elapsed = 0; elapsed < ms; elapsed += 25) sample(mask);
}
static void expect(std::initializer_list<int> want) {
  if (calls != std::vector<int>(want)) {
    std::cerr << "Unexpected dispatch:";
    for (auto v : calls) std::cerr << ' ' << v;
    std::cerr << '\n'; std::abort();
  }
  calls.clear();
}
static void reset(bool enabled) {
  keypad = DP666Keypad{}; keypad.learnIdle(idle); raw = idle; clockMs = 100;
  speech = enabled; speechKeyHelp = false;
  freq_in = 0; keylock = false; freqkeypadtune = false; freqBandPicker = false;
  calls.clear(); stable(0);
}
static void basic(bool enabled) {
  reset(enabled);
  // Overlap first digit with the second, then type normally as the real
  // dispatcher changes freq_in and consequently changes the input context.
  stable(one); stable(one | two); stable(two); stable(two | three); stable(three); stable(0);
  expect({1, 2, 3});
  assert(freq_in == 123);
  tap(dx); expect({127}); assert(freq_in == 12);
  hold(enter, 650); stable(0); expect({13}); assert(freq_in == 0);
  freqkeypadtune = true;
  hold(one, 650); stable(0); expect({1001});
  tap(dx); expect({1127});
  hold(enter, 650); stable(0); expect({1013});
  freqkeypadtune = false; freqBandPicker = true;
  tap(two); expect({1101});
  tap(enter); expect({1101});
}
int main() {
  basic(false);                        // standard firmware or speech runtime off
#ifdef TEF_SPEECH
  basic(true);
  reset(true);
  tap(dx); expect({128});              // reader only when speech is enabled
  hold(dx, 650); stable(0); expect({126});
  hold(one, 650); stable(0); expect({201});
  stable(dx | zero); stable(0); expect({300});
  hold(dx | enter, 1050); stable(0); expect({301}); assert(speechKeyHelp);
  tap(two); expect({2002});
  hold(dx | enter, 1050); stable(0); expect({301}); assert(!speechKeyHelp);
#endif
  reset(false); keylock = true; stable(0); stable(one); expect({901});
  keylock = false; stable(one); stable(0); expect({}); tap(one); expect({1});
  std::cout << "Keypad context and dispatch passed\n";
}
'''

with tempfile.TemporaryDirectory() as temp:
    temp = Path(temp)
    cpp = temp / "dp666_integration.cpp"
    cpp.write_text(stubs + get_num + "\nstatic void dispatch(int num) {\n" + dispatch + "\n}\n" + test)
    for name, flags in [("standard", []), ("speech", ["-DTEF_SPEECH"])]:
        binary = temp / ("test_" + name)
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++11", "-O2",
                        "-Wall", "-Wextra", "-Werror", "-I", str(root),
                        *flags, str(cpp), "-o", str(binary)], check=True)
        print(name + ":", flush=True)
        subprocess.run([str(binary)], check=True)
