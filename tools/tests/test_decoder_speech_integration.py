#!/usr/bin/env python3
"""Exercise the actual decoder/speech interlock with host-side hardware stubs."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
ino = (root / "TEF6686_ESP32.ino").read_text()
cw = (root / "src/cw.cpp").read_text()
speech = (root / "src/speech.cpp").read_text()
gui = (root / "src/gui.cpp").read_text()
storage = (root / "src/settings_storage.h").read_text()


def section(source, start, end):
    a = source.index(start)
    return source[a:source.index(end, a)]


# The same predicate drives the original decoder lifecycle and the interlock.
assert "const bool mainScreen = CWMainScreen();" in cw
assert "if (!CWShouldDecode(mainScreen)) {" in cw
assert "return CWShouldDecode(CWMainScreen());" in cw
assert "CWDecode();" not in speech  # Never stop or restart a decoder for speech.
assert "speechDecodedAuto" not in ino + gui
assert "speechDecodedService" not in ino
assert "CWSpeech" not in cw
assert "EE_SPEECH_DECODED" in storage and "EE_SPEECH_DECODED" not in ino
assert "SPEECH DETAIL 3;" in ino
assert "detailPage[] = {1004, 1014, 1015};" in gui
# The opening announcement must see the UI transition before it is queued.
assert "menu = true;\n            BuildMenu();" in ino
# The decoder has intentionally not been moved ahead of any services.
assert ino.index("  speechService();", ino.index("void loop() {")) < ino.index("  CWDecode();")

stubs = r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
using byte = uint8_t;
using String = std::string;
enum : byte { BAND_FM=0, BAND_GAP=1, BAND_MW=2 };
enum : byte { DEMOD_AM, DEMOD_USB, DEMOD_LSB, DEMOD_CW, DEMOD_RTTY, DEMOD_PSK };
static byte band=BAND_MW, mode=DEMOD_AM;
static byte Demod() { return mode; }
static struct { bool filter=true; bool hasToneFilter() { return filter; } } radio;
static bool spectrum, menu, BWtune, freqkeypadtune, freqBandPicker, screenmute, afscreen, rdsstatscreen, seek;
static bool SpectrumCovers() { return spectrum; }
static volatile bool sampling=false;
static bool enabled=true, voiceReleased=false, synthBusy=false;
static uint32_t wantId=0, renderedId=0, renderId=0, ringHead=0, ringTail=0, now=0;
static constexpr unsigned RATE=11025;
static bool renderWanted() { return renderId == wantId; }
static unsigned ringFill() { return ringHead-ringTail; }
struct SpeechText { uint32_t id; char s[384]; };
static SpeechText queued;
static int queue;
static int *textQueue=&queue;
static unsigned enqueues=0, playbacks=0, waits=0, formats=0;
static String earlyText, lastText;
#define DBG(...) ((void)0)
static size_t test_strlcpy(char *dst, const char *src, size_t n) {
  const size_t len=std::strlen(src);
  if(n) { std::strncpy(dst,src,n-1); dst[n-1]=0; }
  return len;
}
static String forSpeech(const String& t) { ++formats; return t; }
#define strlcpy test_strlcpy
static void xQueueOverwrite(int* dest, const SpeechText* val) {
  ++enqueues; *dest=1; queued=*val;
}
static unsigned uxQueueMessagesWaiting(int* q) { return *q; }
static uint32_t millis() { return now; }
static void synthesize() {
  if(queue) {
    queue=0;
    if(queued.id==wantId) {
      renderId=renderedId=queued.id;
      ringHead+=RATE/4;
    }
  }
}
static void delay(unsigned d) { ++waits; now+=d; synthesize(); }
static void Tuner_Lock() { ++playbacks; }
void speechService();
bool speechBusy();
void speechStop();
'''

# Execute the real production admission paths up to the hardware bus lock.
# Everything after the lock is hardware-dependent and intentionally stubbed.
parts = [
    section(ino, "bool CWActive() {", "bool SSBActive() {"),
    section(cw, "static bool CWMainScreen() {", "void CWDecode() {"),
    section(speech, "void speak(const String &text) {", "bool speechEnabled() {"),
    section(speech, "void speechService() {", "  Tuner_Lock();")
        + "  Tuner_Lock(); ringTail=ringHead; renderedId=wantId;\n}\n",
]

tests = r'''
static void clearUi() {
  spectrum=menu=BWtune=freqkeypadtune=freqBandPicker=screenmute=afscreen=rdsstatscreen=seek=false;
}
int main() {
  // All decoder modes, unavailable tone filters, FM, and every native pause
  // condition. The predicate must not depend on sampling having started.
  for(byte m : {DEMOD_AM,DEMOD_USB,DEMOD_LSB,DEMOD_CW,DEMOD_RTTY,DEMOD_PSK}) {
    for(byte b : {BAND_FM,BAND_MW}) {
      for(bool filter : {false,true}) {
        for(unsigned mask=0; mask<512; ++mask) {
          mode=m; band=b; radio.filter=filter;
          spectrum=mask&1; menu=mask&2; BWtune=mask&4; freqkeypadtune=mask&8;
          freqBandPicker=mask&16; screenmute=mask&32; afscreen=mask&64;
          rdsstatscreen=mask&128; seek=mask&256;
          const bool expected=(m>=DEMOD_CW && b==BAND_MW && filter && mask==0);
          assert(CWDecoderNeedsTuner()==expected);
          for(bool active : {false,true}) {
            sampling=active;
            assert(CWDecoderSampling()==active);
            assert(CWDecoderNeedsTuner()==expected);
          }
        }
      }
    }
  }
  clearUi(); radio.filter=true; band=BAND_MW; sampling=false; mode=DEMOD_AM;

  speak("Normal AM");
  assert(queue && enqueues==1 && formats==1);
  synthesize(); speechService();
  assert(playbacks==1 && ringFill()==0 && lastText=="Normal AM");

  // Enter each decoder before it has taken its first sample. Even manual
  // repeat/synchronous speech must neither enqueue nor wait.
  for(byte m : {DEMOD_CW,DEMOD_RTTY,DEMOD_PSK}) {
    mode=m;
    const auto e=enqueues, f=formats, p=playbacks, w=waits;
    speak("Frequency"); speechRepeat(); speechSayNow("Switching off");
    speechService();
    assert(enqueues==e && formats==f && playbacks==p && waits==w);
    assert(lastText=="Normal AM" && !queue);
    sampling=true;
    speak("Battery"); speechService();
    assert(enqueues==e && playbacks==p && waits==w && sampling);

    // Opening a menu allows a label to be queued, but the playback must
    // wait for the existing sampler to stop in the real main loop.
    menu=true;
    speak("Menu");
    assert(enqueues==e+1 && queue && sampling);
    synthesize();
    assert(ringFill()>0);
    speechService(); speechSayNow("Blocking call");
    assert(playbacks==p && waits==w && sampling && ringFill()>0);
    sampling=false; speechService();
    assert(playbacks==p+1 && ringFill()==0 && lastText=="Menu");

    // A phrase queued in a selector must be cancelled before the next
    // decoder starts, even if a synth task has not rendered it yet.
    speak("Menu value");
    const auto oldId=queued.id;
    menu=false;
    speechService();
    assert(wantId!=oldId && playbacks==p+1 && waits==w && !sampling);
    synthesize(); speechService();
    assert(!queue && ringFill()==0 && playbacks==p+1);

    // Cancel already-generated audio and any late samples from a stale
    // rendering job. The sampler flag must not be changed by speech.
    BWtune=true; speak("Bandwidth"); synthesize();
    assert(ringFill()>0);
    BWtune=false; sampling=true; synthBusy=true;
    speechService();
    assert(!renderWanted() && ringFill()==0 && sampling && playbacks==p+1);
    ++ringHead; speechService();
    assert(ringFill()==0 && sampling && playbacks==p+1);
    synthBusy=false;
    mode=DEMOD_AM; sampling=false; speechService();
    speak("Normal AM"); synthesize(); speechService();
    assert(playbacks==p+2);
  }

  // A synth task can take the queue item before setting synthBusy.
  speak("Dequeued");
  const auto latentId=queued.id;
  queue=0;
  assert(!speechBusy());
  mode=DEMOD_PSK; speechService();
  assert(wantId!=latentId);

  // Ordinary synchronous speech and speech when no tone filter is available
  // still work. No decoder activation means no waiting for a sampler.
  radio.filter=false;
  const auto p=playbacks;
  speechSayNow("No tone filter");
  assert(playbacks==p+1 && ringFill()==0);
  std::cout << "Decoder speech interlock tests passed\n";
}
'''

with tempfile.TemporaryDirectory() as temp:
    temp = Path(temp)
    cpp = temp / "decoder_speech.cpp"
    cpp.write_text(stubs + "\n".join(parts) + tests)
    out = temp / "decoder_speech"
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++11", "-O2",
                    "-Wall", "-Wextra", "-Werror", "-DTEF_SPEECH",
                    "-fsanitize=undefined", "-fno-sanitize-recover=all",
                    str(cpp), "-o", str(out)], check=True)
    subprocess.run([str(out)], check=True)
