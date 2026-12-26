#ifdef TEF_SPEECH   // TEFAccessible speech build only
// Built-in voice through the TEF668x wave generator offset (see speech.h).
//
// How it was found (DeepElec DP-666, 2026-11-28): the ESP32 has no audio output on that board and the TEF I2S
// input is wired to test points only, but Cmd_Set_WaveGen {mode, offset, ...} with a changing offset plays as audio.
// A 7-byte {mode, offset} command written straight into the I2C controller at 1 MHz takes about 86 us, so 11025
// samples per second fit (11671 measured); Arduino Wire reaches about 6300.
//
// eSpeak NG: espeak-ng/espeak-ng through pschatzmann/arduino-espeak-ng (GPLv3); voice data in speech_data.h.
#include "speech.h"
#include "speech_ring.h"
#include "speech_locale.h"
#include "settings_storage.h"
extern byte language;
extern const char *textUI(uint16_t number);
const char *speechTr(const char *english) {
  const SpeechLanguage menuLanguage = menuLanguageIndex(language);
  if (menuLanguage == SPEECH_LANG_ENGLISH) return english;
  for (const SpeechTranslation &t : speechTranslations)
    if (!strcmp(english, t.english))
      return menuLanguage == SPEECH_LANG_LITHUANIAN ? t.lithuanian : t.polish;
  return english;
}
#include <Wire.h>
#include <EEPROM.h>
#include <atomic>
#include "hal/i2c_ll.h"
#include "soc/i2c_struct.h"
#include "esp_cpu.h"
#include "esp_heap_caps.h"
#include "FileSystems.h"
#include "espeak.h"
#include "libespeak-ng/mem_alloc.h"
#include "speech_data.h"
#include "TEF668X.h"
#include "Tuner_Interface.h"

extern TEF6686 radio;

bool (*speechAbortCheck)() = nullptr;
void (*speechMidPlay)() = nullptr;

static const uint32_t RATE = 11025;   // samples per second to the TEF
static const int32_t PEAK = 24000;    // offset peak (owner's choice in the DP-666 tests)

static bool enabled = true;
static constexpr const char *englishVoices[] = {"en+max", "en+max", "en+max", "en+max", "en+max"};   // speech build: voice Max only
static constexpr const char *polishVoices[] = {"en+max", "en+max", "en+max", "en+max", "en+max", "en+max"};   // Polish removed
// The previous English ('E') and Polish ('P') settings keep their EEPROM encoding.
static constexpr byte voiceLanguageCodes[] = {'E', 'P', 'L'};
static SpeechLanguage selectedLanguage = SPEECH_LANG_ENGLISH;
static SpeechVariant englishVariant = SPEECH_VOICE_MAX, polishVariant = SPEECH_VOICE_SANDRO;
static std::atomic<const char *> wantedVoice{englishVoices[SPEECH_VOICE_MAX]};
static constexpr int MIN_SPEECH_VOLUME = speechVolumes[0];
static constexpr int MAX_SPEECH_VOLUME = speechVolumes[SPEECH_VOLUME_COUNT - 1];
static volatile int volumePct = MAX_SPEECH_VOLUME;  // speech level, applied to the samples
static int savedVolume = MAX_SPEECH_VOLUME;
static volatile bool engineFailed = false;
static volatile bool engineReady = false;
bool speechEngineSettled() { return engineReady || engineFailed; }
static volatile int wantedRate = 200, appliedRate = 0;
static volatile int wantedPitch = 50, wantedRange = 100;
static int appliedPitch = -1, appliedRange = -1;
static int savedPitch = 50, savedRange = 100;

// ---- TEF wave generator -----------------------------------------------------------------------------------------
struct WaveGenSignal {
  int16_t mode, amplitude, frequency;
};

struct SpeechWaveGenProfile {
  WaveGenSignal playback, idle;
};

static constexpr SpeechWaveGenProfile standardSpeechWaveGen{{0, -600, 20}, {0, 0, 0}};
// The TEF6687 Mini needs an active wave generator for offset playback.
// Keep its sine at low level and below the speech passband.
static constexpr SpeechWaveGenProfile tef6687SpeechWaveGen{{5, -300, 20}, {0, -300, 20}};
static const SpeechWaveGenProfile *speechWaveGen = &standardSpeechWaveGen;

static void fillCmd(uint8_t *b, int16_t offset, const WaveGenSignal &signal) {
  const int16_t v[6] = {signal.mode, offset, signal.amplitude, signal.frequency, signal.amplitude, signal.frequency};
  b[0] = TEF_AUDIO; b[1] = Cmd_Set_WaveGen; b[2] = 1;
  for (int i = 0; i < 6; i++) { b[3 + 2 * i] = (uint8_t)(v[i] >> 8); b[4 + 2 * i] = (uint8_t)v[i]; }
}

static uint8_t wireWrite(const uint8_t *b, uint8_t len) {
  Wire.beginTransmission(Tuner_GetAddress());
  Wire.write(b, len);
  return Wire.endTransmission();
}

static int16_t lastSample = 0;

static bool fastWrite(uint8_t addr, const uint8_t *b, uint8_t len) {
  i2c_dev_t *hw = &I2C0;
  i2c_ll_txfifo_rst(hw);
  i2c_ll_write_txfifo(hw, &addr, 1);
  i2c_ll_write_txfifo(hw, b, len);
  i2c_ll_hw_cmd_t c0 = {}, c1 = {}, c2 = {};
  c0.op_code = I2C_LL_CMD_RESTART;
  c1.op_code = I2C_LL_CMD_WRITE; c1.ack_en = 1; c1.byte_num = len + 1;
  c2.op_code = I2C_LL_CMD_STOP;
  i2c_ll_master_write_cmd_reg(hw, c0, 0);
  i2c_ll_master_write_cmd_reg(hw, c1, 1);
  i2c_ll_master_write_cmd_reg(hw, c2, 2);
  hw->int_clr.val = 0xffffffff;
  i2c_ll_start_trans(hw);
  uint32_t t0 = micros();
  for (;;) {
    uint32_t raw = hw->int_raw.val;
    if (raw & ((1u << 10) | (1u << 8) | (1u << 5))) return false;  // ack_err, time_out, arbitration_lost
    if (raw & (1u << 7)) return true;                                // trans_complete
    if (micros() - t0 > 2000) return false;
  }
}

static void setInput(int16_t source) { devTEF_Set_Cmd(TEF_AUDIO, Cmd_Set_Input, 5, source); }

// ---- ring buffer: core 0 writes, core 1 reads -------------------------------------------------------------------
static const uint32_t RB = 4096;    // 0.37 s: eSpeak renders 3-4 times faster than real time
// PCM samples use the LT IRAM ring, with aligned 32-bit accesses.
static volatile uint32_t ringHead = 0, ringTail = 0;
static volatile uint32_t wantId = 0, renderId = 0;   // the text that should be heard / the text being rendered
static volatile bool synthBusy = false;
static volatile uint32_t renderedId = 0;   // the last text eSpeak has finished

static inline uint32_t ringFill() { return ringHead - ringTail; }
static inline bool renderWanted() { return renderId == wantId; }

static void ringPush(int16_t s) {
  while (ringFill() >= RB - 1) {
    if (!renderWanted()) return;
    vTaskDelay(1);
  }
  if (!renderWanted()) return;
  speechRingWrite(ringHead, s);
  __sync_synchronize();
  ringHead = ringHead + 1;
}

// ---- eSpeak output: 22050 Hz -> 11025 Hz, high-passed and levelled ---------------------------------------------
class TefSink : public Print {
 public:
  TefSink() {
    const float omega = 2 * PI * 250.0f / 22050.0f;
    const float c = cosf(omega);
    const float alpha = sinf(omega) / sqrtf(2.0f);
    const float a0 = 1 + alpha;
    hpB0 = (1 + c) / (2 * a0);
    hpA1 = -2 * c / a0;
    hpA2 = (1 - alpha) / a0;

    const float fc = 4920.0f / 22050.0f;   // 63-tap windowed-sinc low-pass for the 2:1 decimation
    float sum = 0;
    for (int i = 0; i <= HALF; i++) {
      float n = i - HALF;
      float sinc = n == 0 ? 2 * fc : sinf(2 * PI * fc * n) / (PI * n);
      float win = 0.54f - 0.46f * cosf(2 * PI * i / (TAPS - 1));
      h[i] = sinc * win;
      sum += (i == HALF ? h[i] : 2 * h[i]);
    }
    for (float &v : h) v /= sum;
  }
  void reset() { haveLow = false; phase = 0; hpX = hpY = 0; env = 0; for (float &v : hist) v = 0; pos = 0; }
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t *buf, size_t len) override {
    if (!renderWanted()) return len;       // superseded: drop the rest of this text
    for (size_t i = 0; i < len; i++) {
      if (!haveLow) { low = buf[i]; haveLow = true; continue; }
      haveLow = false;
      sample((int16_t)(low | (buf[i] << 8)));
    }
    return len;
  }

 private:
  static const int TAPS = 63;
  static const int HALF = TAPS / 2;
  float h[HALF + 1], hist[TAPS] = {0};
  int pos = 0, phase = 0;
  uint8_t low = 0; bool haveLow = false;
  float hpB0, hpA1, hpA2;
  float hpX = 0, hpY = 0, env = 0;

  void sample(int16_t s) {
    float x = hpB0 * s;
    float y = x + hpX;   // 250 Hz Butterworth high-pass, 12 dB/oct
    hpX = hpY - 2 * x - hpA1 * y;
    hpY = x - hpA2 * y;
    hist[pos] = y; pos = (pos + 1) % TAPS;
    if (++phase & 1) return;               // every second output: 11025/s
    float acc = 0;
    int p = pos, q = pos == 0 ? TAPS - 1 : pos - 1;
    for (int i = 0; i < HALF; i++) {
      acc += h[i] * (hist[p] + hist[q]);
      if (++p == TAPS) p = 0;
      if (--q < 0) q = TAPS - 1;
    }
    acc += h[HALF] * hist[p];
    float a = fabsf(acc);                  // leveller: fast attack, slow release, then a hard ceiling
    env = a > env ? a : env * 0.9995f;
    float gain = PEAK * 0.85f / (env > 1500 ? env : 1500);
    if (gain > 6) gain = 6;
    int32_t o = (int32_t)(acc * gain);
    if (o > PEAK) o = PEAK; else if (o < -PEAK) o = -PEAK;
    o = o * volumePct / 100;
    ringPush((int16_t)o);
  }
};

static TefSink sink;
static file_systems::FileSystemMemory speechFs{"/mem"};
static ESpeakFiles espeak(sink, "/mem/data");
static QueueHandle_t textQueue = nullptr;
// One bounded queue item: enough for LT labels and all three decoded-text rows.
// Costs 184 more queue bytes and 184 more bytes on each caller/task stack.
struct SpeechText { uint32_t id; char s[384]; };

static const uint32_t MIN_BLOCK = 8192, MIN_FREE = 24576;

static const size_t ARENA_BYTES = 52 * 1024;   // measured on the radio: at most 45 KB used (lowest free 16 KB of 60); more spills to the heap
static uint8_t *arenaBuf = nullptr;

// At the very start of setup(), while the heap is still in one piece.
size_t speechArenaLowest() { return espeak_ArenaMinFree(); }

void speechReserve() {
  if (!speechRingReserve()) { engineFailed = true; return; }
  if (!arenaBuf) arenaBuf = (uint8_t *)heap_caps_malloc(ARENA_BYTES, MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
  DBG("[speech] arena %s (%u bytes)\n", arenaBuf ? "reserved" : "NOT reserved", (unsigned)ARENA_BYTES);
}

static void synthTask(void *) {
  DBG("[speech] task started on core %d\n", xPortGetCoreID());
  if (arenaBuf) espeak_SetArena(arenaBuf, ARENA_BYTES);
  for (const SpeechDataFile &f : speechDataFiles) speechFs.add(f.path, f.data, f.size);
  static const char emptyConfig[] = "\n";            // eSpeak looks for a config file; an empty one, no warning
  speechFs.add("/mem/data/config", emptyConfig, 1);
  DBG("[speech] %u data files added, calling begin\n", (unsigned)(sizeof speechDataFiles / sizeof speechDataFiles[0]));
  bool ok = espeak.begin(60);
  DBG("[speech] begin returned %d\n", ok);
  const char *appliedVoice = wantedVoice.load(std::memory_order_relaxed);
  ok = ok && espeak.setVoice(appliedVoice);
  DBG("[speech] eSpeak NG %s, free heap %u, largest block %u\n", ok ? "ready" : "FAILED", ESP.getFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  engineReady = ok;
  if (!ok) {                               // not enough memory: the radio carries on without the voice
    engineFailed = true;
    enabled = false;
    vTaskDelete(nullptr);
  }
  SpeechText t;
  for (;;) {
    if (xQueueReceive(textQueue, &t, portMAX_DELAY) != pdTRUE) continue;
    if (t.id != wantId) continue;
    // eSpeak asserts (and the radio restarts) when an allocation fails, so a phrase only starts with room for it
    // a phrase needs about 6.5 KB beyond what eSpeak keeps; the system heap is only the fallback
    if (espeak_ArenaFree() < 8192 && (heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < MIN_BLOCK || ESP.getFreeHeap() < MIN_FREE)) {
      DBG("[speech] skipped \"%s\": free heap %u, largest block %u\n", t.s, ESP.getFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
      continue;
    }
    const char *voice = wantedVoice.load(std::memory_order_relaxed);
    if (appliedVoice != voice) {             // a voice change resets the speech parameters
      if (!espeak.setVoice(voice)) {
        DBG("[speech] could not select %s\n", voice);
        renderedId = t.id;
        continue;
      }
      appliedVoice = voice;
      appliedRate = 0;
      appliedPitch = appliedRange = -1;
    }
    if (appliedRate != wantedRate) { espeak.setRate(wantedRate); appliedRate = wantedRate; }
    if (appliedPitch != wantedPitch) { espeak.setPitch(wantedPitch); appliedPitch = wantedPitch; }
    if (appliedRange != wantedRange) { espeak.setPitchRange(wantedRange); appliedRange = wantedRange; }
    renderId = t.id;
    sink.reset();
    synthBusy = true;
    uint32_t t0 = millis();
    espeak.say(t.s);
    renderedId = t.id;
    synthBusy = false;
    DBG("[speech] rendered \"%s\" in %lu ms; stack left %u, heap %u, arena free %u (lowest %u)\n", t.s, millis() - t0,
                  (unsigned)uxTaskGetStackHighWaterMark(nullptr), ESP.getFreeHeap(), (unsigned)espeak_ArenaFree(), (unsigned)espeak_ArenaMinFree());
  }
}

// ---- text clean-up for the voice --------------------------------------------------------------------------------
static String forSpeech(String t) {
  static const char *const swaps[][2] = {
    {"dB\xC2\xB5V", " dB microvolt"}, {"dBuV", " dB microvolt"}, {"dBf", " dB femtowatt"}, {"\xC2\xB5s", " microseconds"},
    {"dBμV", " dB microvolt"}, {"μs", " microseconds"}, {"WPM", " words per minute"}, {"MHz", " megahertz"}, {"kHz", " kilohertz"}, {"Hz", " hertz"}, {"%", " percent"}, {"...", " "},
    {"\n", ", "}, {">", " "}, {"<", " "}, {"&", " and "}, {"_", " "},
  };
  for (auto &s : swaps) t.replace(s[0], speechTr(s[1]));
  t.trim();
  return t;
}

static String lastText;                    // for "repeat"
static String earlyText;                   // said before speechBegin() (boot messages): kept for later
// Said after a restart the firmware did itself (kept in RTC memory, which a software reset leaves alone)
struct RestartMessage { uint32_t magic; char text[100]; };
static RTC_NOINIT_ATTR RestartMessage restartMessage;
static const uint32_t RESTART_MAGIC = 0x53504B31;   // "SPK1"
void speechSetRestartMessage(const String &text) {
  strlcpy(restartMessage.text, text.c_str(), sizeof restartMessage.text);
  restartMessage.magic = RESTART_MAGIC;
}
String speechTakeEarly() {
  String t = earlyText;
  earlyText = "";
  if (restartMessage.magic == RESTART_MAGIC) {
    restartMessage.text[sizeof restartMessage.text - 1] = 0;
    t += restartMessage.text;
    restartMessage.magic = 0;
  }
  return t;
}

static bool voiceReleased = false;          // speechReleaseMemory(): no voice until the restart
void speak(const String &text) {
  if (voiceReleased) return;
  if (!textQueue && enabled) { if (earlyText.length() < 200) earlyText += forSpeech(text) + ". "; return; }
  DBG("[speech] speak(\"%s\") enabled=%d queue=%d\n", text.c_str(), enabled, textQueue != nullptr);
  if (!enabled || !textQueue) return;
  String t = forSpeech(text);
  if (!t.length()) return;
  SpeechText item;
  item.id = wantId + 1;
  strlcpy(item.s, t.c_str(), sizeof item.s);
  if (t.length() >= sizeof item.s) {
    // A byte limit must never leave half a UTF-8 character.
    size_t end = sizeof item.s - 1;
    while (end && (static_cast<unsigned char>(t[end]) & 0xC0) == 0x80) --end;
    item.s[end] = 0;
  }
  lastText = t;
  wantId = item.id;                        // the rest of anything older is dropped
  ringTail = ringHead;
  xQueueOverwrite(textQueue, &item);
}

void speechSayNow(const String &text) {
  if (!enabled || !textQueue || voiceReleased) return;
  speak(text);
  const uint32_t id = wantId, t0 = millis();
  while (millis() - t0 < 6000 && wantId == id && !(renderedId == id && ringFill() == 0)) {
    speechService();
    delay(2);
  }
}

bool speechBusy() { return synthBusy || ringFill() > 0 || (textQueue && uxQueueMessagesWaiting(textQueue) > 0); }

void speechRepeat() { if (lastText.length()) { String t = lastText; speak(t); } }

void speechStop() { wantId = wantId + 1; ringTail = ringHead; }
bool speechEnabled() { return enabled; }
void speechSetEnabled(bool on) { enabled = on && !engineFailed; if (!on) speechStop(); }
void speechSetRate(int wpm) { wantedRate = constrain(wpm, 80, 900); }
int speechRate() { return wantedRate; }

static const uint32_t STACK_BYTES = 10240;   // measured on the radio: at most 5.3 KB used of 16 KB
static TaskHandle_t synthHandle = nullptr;
unsigned speechStackLeft() { return synthHandle ? (unsigned)uxTaskGetStackHighWaterMark(synthHandle) : 0; }

// 0xC0..0xFF encode stable IDs, three bits per language. Append new IDs here,
// independently of the order in the menu.
static const byte SPEECH_VARIANT_FORMAT = 0xC0;
static constexpr SpeechVariant storedVoiceIds[] = {
  SPEECH_VOICE_DEFAULT, SPEECH_VOICE_MAX, SPEECH_VOICE_SANDRO,
  SPEECH_VOICE_F2, SPEECH_VOICE_ROB, SPEECH_VOICE_ROBERT
};
static_assert(sizeof(storedVoiceIds) / sizeof(storedVoiceIds[0]) <= 8, "Voice IDs must fit in three bits");
static const byte ENGLISH_VARIANT_COUNT = sizeof(englishVoices) / sizeof(englishVoices[0]);
static const byte POLISH_VARIANT_COUNT = sizeof(polishVoices) / sizeof(polishVoices[0]);
static int savedRate = 200;

byte speechRateIndex(int wpm) {
  byte best = 0;
  for (byte i = 0; i < SPEECH_RATE_COUNT; i++) if (abs(speechRates[i] - wpm) < abs(speechRates[best] - wpm)) best = i;
  return best;
}
static byte storedVoiceId(SpeechVariant variant) {
  for (byte id = 0; id < sizeof(storedVoiceIds) / sizeof(storedVoiceIds[0]); ++id) {
    if (storedVoiceIds[id] == variant) return id;
  }
  return 0;
}

static void speechLoadVariants(byte value) {
  englishVariant = SPEECH_VOICE_MAX;
  polishVariant = SPEECH_VOICE_SANDRO;
  if ((value & SPEECH_VARIANT_FORMAT) == SPEECH_VARIANT_FORMAT) {
    const byte en = value & 7;
    const byte pl = (value >> 3) & 7;
    constexpr byte idCount = sizeof(storedVoiceIds) / sizeof(storedVoiceIds[0]);
    if (en < idCount && storedVoiceIds[en] < ENGLISH_VARIANT_COUNT) englishVariant = storedVoiceIds[en];
    if (pl < idCount && storedVoiceIds[pl] < POLISH_VARIANT_COUNT) polishVariant = storedVoiceIds[pl];
  } else if (value >= 0x80 && value <= 0x85) {
    // Both unversioned builds used these bytes. Prefer the v9 mapping.
    const byte pair = value - 0x80;
    englishVariant = storedVoiceIds[pair % 2];
    polishVariant = storedVoiceIds[pair / 2];
  } else if (value >= 0x86 && value <= 0x9D) {
    // The expanded English/Polish menu used five and six options.
    static constexpr SpeechVariant expandedOrder[] = {
      SPEECH_VOICE_DEFAULT, SPEECH_VOICE_F2, SPEECH_VOICE_MAX,
      SPEECH_VOICE_ROB, SPEECH_VOICE_ROBERT, SPEECH_VOICE_SANDRO
    };
    const byte pair = value - 0x80;
    englishVariant = expandedOrder[pair % 5];
    polishVariant = expandedOrder[pair / 5];
  }
}

void speechLoadSettings() {
  enabled = EEPROM.readByte(EE_SPEECH_ON) != 0x5A;
  byte idx = EEPROM.readByte(EE_SPEECH_RATE_IDX);
  int r = EEPROM.readByte(EE_SPEECH_RATE) * 2;
  if (idx < SPEECH_RATE_COUNT) savedRate = speechRates[idx];
  else savedRate = (r >= 80 && r <= 450) ? speechRates[speechRateIndex(r)] : 200;
  wantedRate = savedRate;
  const int v = EEPROM.readByte(EE_SPEECH_VOLUME);
  volumePct = (v >= MIN_SPEECH_VOLUME && v <= MAX_SPEECH_VOLUME)
                ? speechVolumes[speechVolumeIndex(v)] : MAX_SPEECH_VOLUME;
  savedVolume = volumePct;
  // Encoded indices distinguish our settings from erased / old games' bytes.
  byte pitch = EEPROM.readByte(EE_SPEECH_PITCH), range = EEPROM.readByte(EE_SPEECH_RANGE);
  wantedPitch = savedPitch = pitch >= 0x80 && pitch <= 0x8A ? (pitch - 0x80) * 10 : 50;
  wantedRange = savedRange = range >= 0x80 && range <= 0x8A ? (range - 0x80) * 10 : 100;
  speechLoadVariants(EEPROM.readByte(EE_SPEECH_VARIANTS));
  const byte voiceCode = EEPROM.readByte(EE_SPEECH_VOICE);
  SpeechLanguage voice = SPEECH_LANG_ENGLISH;
  for (byte i = 0; i < SPEECH_LANGUAGE_COUNT; ++i)
    if (voiceCode == voiceLanguageCodes[i]) voice = static_cast<SpeechLanguage>(i);
  speechSetLanguage(voice);
}
void speechSaveSettings() {
  savedRate = wantedRate;
  EEPROM.writeByte(EE_SPEECH_ON, enabled ? 0xA5 : 0x5A);
  EEPROM.writeByte(EE_SPEECH_RATE, savedRate > 510 ? 255 : savedRate / 2);
  EEPROM.writeByte(EE_SPEECH_RATE_IDX, speechRateIndex(savedRate));
  EEPROM.writeByte(EE_SPEECH_VOLUME, volumePct);
  EEPROM.writeByte(EE_SPEECH_VOICE, voiceLanguageCodes[selectedLanguage]);
  EEPROM.writeByte(EE_SPEECH_VARIANTS, SPEECH_VARIANT_FORMAT | (storedVoiceId(polishVariant) << 3) | storedVoiceId(englishVariant));
  savedVolume = volumePct;
  EEPROM.writeByte(EE_SPEECH_PITCH, 0x80 + wantedPitch / 10);
  EEPROM.writeByte(EE_SPEECH_RANGE, 0x80 + wantedRange / 10);
  savedPitch = wantedPitch;
  savedRange = wantedRange;
  EEPROM.commit();
}
void speechSaveVoiceOnly() { EEPROM.writeByte(EE_SPEECH_VOICE, voiceLanguageCodes[selectedLanguage]); EEPROM.commit(); }
void speechSaveEnabled() {
  EEPROM.writeByte(EE_SPEECH_ON, enabled ? 0xA5 : 0x5A);
  EEPROM.commit();
}
int speechSavedRate() { return savedRate; }
void speechSetVolume(int percent) { volumePct = constrain(percent, MIN_SPEECH_VOLUME, MAX_SPEECH_VOLUME); }
void speechRestoreVolume() { volumePct = savedVolume; }
int speechVolume() { return volumePct; }
void speechSetPitch(int value) { wantedPitch = ((constrain(value, 0, 100) + 5) / 10) * 10; }
int speechPitch() { return wantedPitch; }
void speechSetRange(int value) { wantedRange = ((constrain(value, 0, 100) + 5) / 10) * 10; }
int speechRange() { return wantedRange; }
void speechRestoreProsody() { wantedPitch = savedPitch; wantedRange = savedRange; }
void speechSetLanguage(SpeechLanguage language) {
  if (language >= SPEECH_LANGUAGE_COUNT) return;
  selectedLanguage = language;
  const char *voice = englishVoices[englishVariant];
  if (language == SPEECH_LANG_ENGLISH) voice = englishVoices[englishVariant];
  if (language == SPEECH_LANG_POLISH) voice = polishVoices[polishVariant];
  wantedVoice.store(voice, std::memory_order_relaxed);
}
SpeechLanguage speechLanguage() { return selectedLanguage; }
byte speechVariantCount() {
  return 1;                                     // speech build: Max only
  return selectedLanguage == SPEECH_LANG_POLISH ? POLISH_VARIANT_COUNT : ENGLISH_VARIANT_COUNT;
}
SpeechVariant speechVariant() {
  return SPEECH_VOICE_DEFAULT;                  // sole menu position (shown as Max)
  return selectedLanguage == SPEECH_LANG_POLISH ? polishVariant : englishVariant;
}
void speechSetVariant(SpeechVariant variant) {
  if (selectedLanguage == SPEECH_LANG_LITHUANIAN || variant >= speechVariantCount()) return;
  (selectedLanguage == SPEECH_LANG_POLISH ? polishVariant : englishVariant) = variant;
  speechSetLanguage(selectedLanguage);
}
byte speechVolumeIndex(int p) {
  byte best = 0;
  for (byte i = 0; i < SPEECH_VOLUME_COUNT; i++) if (abs(speechVolumes[i] - p) < abs(speechVolumes[best] - p)) best = i;
  return best;
}

// A job that needs more memory than is left with the voice and Wi-Fi (the EiBi schedule download): the synth task is
// stopped and eSpeak's arena given back to the heap, in one block. The voice comes back with the next restart.
bool speechReleaseMemory() {
  if (!synthHandle || !arenaBuf || voiceReleased) return false;
  speechStop();
  for (uint32_t t0 = millis(); synthBusy && millis() - t0 < 3000;) delay(5);
  if (synthBusy) return false;
  voiceReleased = true;
  vTaskSuspend(synthHandle);
  heap_caps_free(arenaBuf);
  arenaBuf = nullptr;
  Serial.printf("[speech] voice stopped for memory: heap free %u, largest %u\n", ESP.getFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  return true;
}

void speechBegin(bool tef6687) {
  if (textQueue) return;
  speechRingLog();
  speechWaveGen = tef6687 ? &tef6687SpeechWaveGen : &standardSpeechWaveGen;
  DBG("[speech] begin: free heap %u, largest block %u\n", ESP.getFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  textQueue = xQueueCreate(1, sizeof(SpeechText));
  static StackType_t stack[STACK_BYTES];  // reserved up front: the heap is fragmented once the display is running
  static StaticTask_t tcb;
  synthHandle = xTaskCreateStaticPinnedToCore(synthTask, "speech", STACK_BYTES, nullptr, 2, stack, &tcb, 0);
  if (!synthHandle) engineFailed = true;
  DBG("[speech] task create: %s, queue %s\n", synthHandle ? "ok" : "FAILED", textQueue ? "ok" : "FAILED");
}

static uint32_t savedIntEna = 0;
static bool playing = false;

// While the voice plays, the I2C driver is paused; these let the abort check read another chip (the keypad).
void speechBusRelease() {
  if (!playing) return;
  I2C0.int_clr.val = 0xffffffff;
  I2C0.int_ena.val = savedIntEna;
  Wire.setClock(400000);
}
void speechBusResume() {
  if (!playing) return;
  uint8_t b[15];
  Wire.setClock(1000000);
  fillCmd(b, lastSample, speechWaveGen->playback);
  wireWrite(b, 15);                        // programs the 1 MHz timing again, holding the current sample
  savedIntEna = I2C0.int_ena.val;
  I2C0.int_ena.val = 0;
}

// ---- playback on the loop core ----------------------------------------------------------------------------------
void speechService() {
  if (!enabled || !textQueue || voiceReleased) return;
  bool rendering = synthBusy && renderWanted();
  if (ringFill() == 0 && !rendering) return;

  uint32_t w0 = millis();                  // a little buffer first, so the first syllable does not stutter
  while (synthBusy && renderWanted() && ringFill() < RATE / 5 && millis() - w0 < 400) delay(1);
  if (ringFill() == 0) return;

  // v3.0.0 shares the tuner bus with tasks on core 0 (RDS2, CW tone sampler, ...) under Tuner_Lock(): the playback
  // drives the I2C controller directly, so it holds that lock for its whole length (recursive: speechMidPlay's RDS
  // reads take it again on this task)
  Tuner_Lock();
  const bool wasMuted = radio.mute;
  uint8_t b[15];
  Wire.setClock(1000000);
  fillCmd(b, 0, speechWaveGen->playback);
  wireWrite(b, 15);                        // programs the 1 MHz timing
  if (wasMuted) devTEF_Audio_Set_Mute(0);
  setInput(240);                           // wave generator to the audio output: the radio pauses
  playing = true;

  savedIntEna = I2C0.int_ena.val;
  I2C0.int_ena.val = 0;                    // the I2C driver's interrupts stay out of our transfers
  const uint8_t writeAddress = Tuner_GetAddress() << 1;
  const uint32_t period = getCpuFrequencyMhz() * 1000000UL / RATE;
  uint32_t next = esp_cpu_get_cycle_count(), n = 0;
  const uint32_t myId = wantId;
  for (;;) {
    if (wantId != myId) break;
    int16_t s = 0;
    if (ringFill()) { s = speechRingRead(ringTail); __sync_synchronize(); ringTail = ringTail + 1; }
    else if (!(synthBusy && renderWanted())) break;
    b[5] = (uint8_t)(s >> 8); b[6] = (uint8_t)s;
    lastSample = s;
    if (!fastWrite(writeAddress, b, 7)) fastWrite(writeAddress, b, 7);
    if ((++n & 127) == 0 && speechAbortCheck && speechAbortCheck()) { DBG("[speech] stopped by knob/button after %lu samples\n", (unsigned long)n); speechStop(); break; }
    if (speechMidPlay && n % 441 == 0) {           // ~40 ms: let the radio read RDS (the TEF keeps only the last group)
      I2C0.int_clr.val = 0xffffffff;
      I2C0.int_ena.val = savedIntEna;              // the driver needs its interrupts; the bus stays at 1 MHz
      speechMidPlay();
      savedIntEna = I2C0.int_ena.val;
      I2C0.int_ena.val = 0;
      next = esp_cpu_get_cycle_count();            // continue from here; no burst to catch up
    }
    next += period;
    while ((int32_t)(esp_cpu_get_cycle_count() - next) < 0) {}
  }
  I2C0.int_clr.val = 0xffffffff;
  I2C0.int_ena.val = savedIntEna;
  playing = false;
  lastSample = 0;

  b[5] = b[6] = 0; wireWrite(b, 15);
  fillCmd(b, 0, speechWaveGen->idle); wireWrite(b, 15);
  setInput(0);                             // back to the radio
  if (wasMuted) devTEF_Audio_Set_Mute(1);
  Wire.setClock(400000);
  Tuner_Unlock();
  DBG("[speech] played %lu samples, muted=%d\n", (unsigned long)n, wasMuted);
}

// ---- capture of what the menus draw -----------------------------------------------------------------------------
static String captureText, shortFull, shortShown;
static int captureDepth = 0, muteDepth = 0;

void speechCaptureClear() { captureText = ""; shortFull = ""; shortShown = ""; }
bool speechCapturing() { return captureDepth > 0 && muteDepth == 0; }

void speechNoteShortened(const String &full, const String &shown) { shortFull = full; shortShown = shown; }

static bool speechIsUsageHint(const String &text) {
  // Match known UI hints in either UI language; never filter arbitrary warning / RDS text.
  static const uint16_t hints[] = {32, 33, 184, 329, 333};
  for (uint16_t entry : hints) if (text == textUI(entry)) return true;
  return false;
}

void speechCaptureAdd(const String &text) {
  if (!speechCapturing()) return;
  String t = (shortShown.length() && text == shortShown) ? shortFull : text;
  t.trim();
  if (!t.length()) return;
  t = speechTr(t.c_str());
  if (!speechHints && speechIsUsageHint(t)) {
    if (t == textUI(32)) t = speechTr("Menu"); // keep a short indication when the menu opens
    else return;
  }
  if (captureText.length()) {
    if (captureText.endsWith(t)) return;   // drawn twice (shadow, highlight)
    captureText += ", ";
  }
  captureText += t;
}

SpeechCapture::SpeechCapture(bool on) : active(on && enabled), muting(!on && captureDepth > 0) {
  if (muting) { muteDepth++; return; }
  if (!active) return;
  if (captureDepth++ == 0) captureText = "";
}

SpeechCapture::~SpeechCapture() {
  if (muting) { muteDepth--; return; }
  if (!active) return;
  if (--captureDepth == 0 && captureText.length()) speak(captureText);
}
#endif  // TEF_SPEECH
