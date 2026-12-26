#pragma once
#include <stdint.h>

static constexpr uint32_t SPEECH_RING_SAMPLES = 4096;
bool speechRingReserve();
void speechRingLog();
void speechRingWrite(uint32_t index, int16_t sample);
int16_t speechRingRead(uint32_t index);
