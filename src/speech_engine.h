#ifndef SPEECH_ENGINE_H
#define SPEECH_ENGINE_H
#include "speech.h"
#ifdef TEF_SPEECH

// The place of the speech synthesizer. The screen reader (speech.cpp) hands over one phrase at a time on its own task
// on core 0 and plays what comes back through the tuner's wave generator. The synthesizer is our own, lib/smallvoice;
// it speaks English for now, Polish and Lithuanian are being prepared.

static const uint32_t SPEECH_SAMPLE_RATE = 11025;   // samples per second, mono, 16 bits

struct SpeechParameters {
  SpeechLanguage language;
  int rate;      // words per minute, see speechRates
  int pitch;     // 0..100, 50 is the voice's own
  int range;     // melody, 0..100
};

// Called once from speechBegin(). False: no synthesizer, the radio carries on without the voice.
bool speechEngineBegin();

// Renders UTF-8 text and gives every sample to emit(); emit() returns false when the phrase is no longer wanted.
void speechEngineSay(const char *text, const SpeechParameters &parameters, bool (*emit)(int16_t sample));

// Gives the synthesizer's own heap memory back, until the restart. False: it holds none, and goes on speaking.
bool speechEngineRelease();

#endif
#endif
