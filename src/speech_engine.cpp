#include "speech_engine.h"
#ifdef TEF_SPEECH
#include <smallvoice.h>
#include <lt_voice.h>

// Our own synthesizers, lib/smallvoice: one for English and Polish, one written for Lithuanian. Only one of them speaks
// at a time, so they share this block, which is all their state; they use no heap and no files.
static union {
  sv_voice voice;
  struct { lt_voice voice; lt_radio radio; } lt;
} state;

bool speechEngineBegin() {
  static_assert(SV_RATE_HZ == SPEECH_SAMPLE_RATE && LT_RADIO_RATE == SPEECH_SAMPLE_RATE, "The synthesizers and the wave generator must run at the same rate");
  return true;
}

// Measured on a 42-word English text: 197 words per minute at 1; the slowest it goes is about 120. The other languages
// speak their sounds as fast at the same setting, which makes fewer words, as theirs are longer.
static float voiceRate(int wpm) {
  const float rate = wpm < 197 ? 1 - (197 - wpm) / 131.0f : 1 + (wpm - 197) / 183.0f;
  return constrain(rate, 0.4f, 6.0f);
}

// The same for the Lithuanian voice: measured so that five menu texts last as long as with voiceRate().
static float lithuanianRate(int wpm) {
  static const struct { int wpm; float rate; } points[] = {{80, 0.58f}, {120, 0.59f}, {160, 0.78f}, {200, 0.96f}, {250, 1.2f},
    {320, 1.54f}, {400, 2.26f}, {500, 3.23f}, {600, 3.83f}, {750, 4.66f}, {900, 5.4f}};
  if (wpm <= points[0].wpm) return points[0].rate;
  for (size_t i = 1; i < sizeof points / sizeof points[0]; i++)
    if (wpm <= points[i].wpm)
      return points[i - 1].rate + (points[i].rate - points[i - 1].rate) * (wpm - points[i - 1].wpm) / (points[i].wpm - points[i - 1].wpm);
  return 5.4f;
}

static float voicePitch(int pitch) { return 105 * powf(2.0f, (pitch - 50) / 62.5f); }   // 50: its own 105 Hz; 0..100: 60..183 Hz

static void sayLithuanian(const char *text, const SpeechParameters &parameters, bool (*emit)(int16_t sample)) {
  lt_voice *voice = &state.lt.voice;
  lt_init(voice);                          // nothing is left of a phrase that was cut off
  lt_radio_init(&state.lt.radio);
  lt_set_rate(voice, lithuanianRate(parameters.rate));
  lt_set_pitch(voice, voicePitch(parameters.pitch));
  lt_set_range(voice, parameters.range / 100.0f);      // 100 is how the voice was made
  lt_speak(voice, text);
  int16_t samples[128];
  for (int n; (n = lt_radio_render(&state.lt.radio, voice, samples, 128)) > 0;)
    for (int i = 0; i < n; i++)
      if (!emit(samples[i])) return;
}

void speechEngineSay(const char *text, const SpeechParameters &parameters, bool (*emit)(int16_t sample)) {
  if (parameters.language == SPEECH_LANG_LITHUANIAN) { sayLithuanian(text, parameters, emit); return; }
  sv_voice &voice = state.voice;
  sv_init(&voice, parameters.language == SPEECH_LANG_POLISH ? &sv_lang_pl : &sv_lang_en);   // nothing is left of a phrase that was cut off
  voice.rate = voiceRate(parameters.rate);
  voice.pitch = voicePitch(parameters.pitch);
  voice.range = parameters.range / 100.0f * 1.5f;                // 100 is lively, about 70 is how the voice was made
  sv_speak(&voice, text);
  int16_t samples[128];
  for (size_t n; (n = sv_render(&voice, samples, 128)) != 0;)
    for (size_t i = 0; i < n; i++)
      if (!emit(samples[i])) return;
}

// It has no heap memory to give back.
bool speechEngineRelease() { return false; }

#endif
