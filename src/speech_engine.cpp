#include "speech_engine.h"
#ifdef TEF_SPEECH
#include <smallvoice.h>

// Our own synthesizer, lib/smallvoice. All its state is this one block; it uses no heap and no files.
static sv_voice voice;
static const sv_lang *const packs[SPEECH_LANGUAGE_COUNT] = {&sv_lang_en, &sv_lang_pl, &sv_lang_lt};   // in the order of SpeechLanguage

bool speechEngineBegin() {
  static_assert(SV_RATE_HZ == SPEECH_SAMPLE_RATE, "The synthesizer and the wave generator must run at the same rate");
  sv_init(&voice, packs[SPEECH_LANG_ENGLISH]);
  return true;
}

// Measured on a 42-word English text: 197 words per minute at 1; the slowest it goes is about 120. The other languages
// speak their sounds as fast at the same setting, which makes fewer words, as theirs are longer.
static float voiceRate(int wpm) {
  const float rate = wpm < 197 ? 1 - (197 - wpm) / 131.0f : 1 + (wpm - 197) / 183.0f;
  return constrain(rate, 0.4f, 6.0f);
}

void speechEngineSay(const char *text, const SpeechParameters &parameters, bool (*emit)(int16_t sample)) {
  sv_init(&voice, packs[parameters.language < SPEECH_LANGUAGE_COUNT ? parameters.language : SPEECH_LANG_ENGLISH]);   // nothing is left of a phrase that was cut off
  voice.rate = voiceRate(parameters.rate);
  voice.pitch *= powf(2.0f, (parameters.pitch - 50) / 62.5f);   // 50: its own 105 Hz; 0..100: 60..183 Hz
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
