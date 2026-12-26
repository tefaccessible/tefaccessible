#ifndef SPEECH_H
#define SPEECH_H
#include <Arduino.h>

#ifndef TEF_SPEECH
// Regular builds: the screen reader hooks in the shared code compile to nothing (arguments are not evaluated).
#define SPK(sprite) (sprite)
#define speak(...) ((void)0)
#define speechSayNow(...) ((void)0)
#define speechCaptureAdd(...) ((void)0)
#define speechStop() ((void)0)
#define speechTr(english) (english)
constexpr bool speechEnabled() { return false; }
struct SpeechCapture { explicit SpeechCapture(bool) {} };
#define speechCaptureClear() ((void)0)
inline unsigned speechStackLeft() { return 0; }
#else  // TEF_SPEECH

// Diagnostics on the serial port only with -DSPEECH_DEBUG (the port also carries XDR-GTK / RDS Spy data).
#ifdef SPEECH_DEBUG
#define DBG(...) Serial.printf(__VA_ARGS__)
#else
#define DBG(...) do {} while (0)
#endif

// Built-in screen reader voice for radios whose only ESP32-driven audio path is the TEF668x wave generator
// (the path of the audio cues), such as the DeepElec DP-666. eSpeak NG renders
// the text on core 0; the samples are played at 11025 per second through the offset field of the wave generator,
// written straight into the ESP32 I2C controller at 1 MHz. The radio audio pauses while the voice speaks.

extern bool speechHints;                 // optional UI button hints; warnings stay enabled
const char *speechTr(const char *english); // UI language: preserve data / protocol strings
void speechReserve();                       // first thing in setup(): eSpeak's own memory
void speechBegin(bool tef6687);
bool speechEngineSettled();
size_t speechArenaLowest();                   // diagnostics: least free voice arena so far
unsigned speechStackLeft();                   // diagnostics: least free synth task stack so far                 // the voice has started, or given up             // after identifying the tuner
void speechService();                       // from loop(): plays what has been rendered (blocks while speaking)
void speak(const String &text);             // the newest text replaces anything not yet spoken
void speechSayNow(const String &text);      // speaks and waits until it has been heard (before blocking work)
bool speechBusy();                          // something is queued, being rendered or playing
void speechStop();
void speechRepeat();                        // the last phrase again
String speechTakeEarly();                   // what was said before the engine started (boot messages)
void speechSetRestartMessage(const String &text);   // said after the next software restart
bool speechReleaseMemory();                 // voice off and its arena back to the heap, until the restart
bool speechEnabled();
void speechSetEnabled(bool on);
void speechSetRate(int wordsPerMinute);     // 80 - 900 (above 450: eSpeak at 400 + sonic)
int speechRate();
void speechSetVolume(int percent);           // 5 - 100
int speechVolume();
void speechRestoreVolume();
// eSpeak parameters, 0..100 in steps of 10; defaults: pitch 50, inflection 100.
void speechSetPitch(int value);
int speechPitch();
void speechSetRange(int value);
int speechRange();
void speechRestoreProsody();
enum SpeechVariant : byte { SPEECH_VOICE_DEFAULT, SPEECH_VOICE_F2, SPEECH_VOICE_MAX, SPEECH_VOICE_ROB, SPEECH_VOICE_ROBERT, SPEECH_VOICE_SANDRO };
enum SpeechLanguage : byte {
  SPEECH_LANG_ENGLISH, SPEECH_LANGUAGE_COUNT,     // speech build: English only, voice Max only
  SPEECH_LANG_POLISH = SPEECH_LANGUAGE_COUNT,      // removed from this build: never selected
  SPEECH_LANG_LITHUANIAN                           // removed from this build: never selected
};

// Menu language codes in EE_BYTE_LANGUAGE. English and Polish retain PE5PVB's codes.
constexpr byte menuLanguageCodes[] = {0, 1, 0x4C};   // this build: English (0) only
inline SpeechLanguage menuLanguageIndex(byte code) {
  (void)code;
  return SPEECH_LANG_ENGLISH;
}

void speechSetLanguage(SpeechLanguage language);
SpeechLanguage speechLanguage();
void speechSetVariant(SpeechVariant variant);
SpeechVariant speechVariant();
byte speechVariantCount();
static constexpr int speechVolumes[] = {
  5, 10, 15, 20, 25, 30, 35, 40, 45, 50,
  55, 60, 65, 70, 75, 80, 85, 90, 95, 100
};
static const byte SPEECH_VOLUME_COUNT = sizeof(speechVolumes) / sizeof(speechVolumes[0]);
byte speechVolumeIndex(int percent);

// Voice settings saved in the TEFAccessible EEPROM block.
static const int speechRates[] = {80, 100, 120, 140, 160, 180, 200, 220, 250, 280, 320, 360, 400, 450,
                                   500, 550, 600, 650, 700, 750, 800, 850, 900};   // above 450: sonic
static const byte SPEECH_RATE_COUNT = sizeof(speechRates) / sizeof(speechRates[0]);
byte speechRateIndex(int wpm);
void speechLoadSettings();       // at start-up, after EEPROM.begin()
void speechSaveSettings();
void speechSaveEnabled();
void speechSaveVoiceOnly();
int speechSavedRate();

// Called while speaking, about every 10 ms: true stops the voice (knob turned, button pressed).
extern bool (*speechAbortCheck)();
// Called about every 40 ms while the voice plays, with the I2C driver usable (1 MHz): keeps RDS coming in.
extern void (*speechMidPlay)();
void speechBusRelease();   // inside speechAbortCheck: lets Wire talk to another chip
void speechBusResume();

// ---- reading what the menus draw ---------------------------------------------------------------------------------
// A SpeechCapture in scope collects the text drawn through SPK(sprite).drawString(...); the outermost one speaks it
// when it goes out of scope. A SpeechCapture(false) inside one leaves out what is drawn in its scope (lines that are
// redrawn unselected). shortLine() reports the full text it shortened, so the voice says the whole label.
bool speechCapturing();                     // a SpeechCapture(true) is collecting
void speechCaptureAdd(const String &text);
void speechCaptureClear();
void speechNoteShortened(const String &full, const String &shown);

class SpeechCapture {
 public:
  explicit SpeechCapture(bool active);
  ~SpeechCapture();
 private:
  bool active, muting;
};

template <class S> struct SpeechSprite {
  S &s;
  template <class T, class... A> int16_t drawString(const T &text, A... args) {
    if (speechCapturing()) speechCaptureAdd(String(text));
    return s.drawString(text, args...);
  }
};
#define SPK(sprite) SpeechSprite<decltype(sprite)>{sprite}

#endif  // TEF_SPEECH
#endif
