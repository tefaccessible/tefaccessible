#include "speech_ring.h"
#include <Arduino.h>
#include <esp_heap_caps.h>

// ESP32 instruction RAM requires aligned 32-bit INTEGER accesses. Each unchanged
// signed 16-bit audio sample occupies one volatile 32-bit slot. No float, byte,
// halfword, memset or memcpy may touch this allocation.
static volatile uint32_t *words = nullptr;
static int16_t *fallback = nullptr;

bool speechRingReserve() {
  if (words || fallback) return true;
  words = static_cast<uint32_t *>(heap_caps_malloc(
      SPEECH_RING_SAMPLES * sizeof(uint32_t),
      MALLOC_CAP_EXEC | MALLOC_CAP_32BIT | MALLOC_CAP_INTERNAL));
  if (!words) {
    // Same 8 KB DRAM footprint and sample representation as the original ring.
    fallback = static_cast<int16_t *>(heap_caps_malloc(
        SPEECH_RING_SAMPLES * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  }
  return words || fallback;
}

void speechRingLog() {
  Serial.printf("[speech-memory] Ring: %s, 4096 samples; internal8=%u largest=%u\n",
                words ? "IRAM (aligned 32-bit slots; 8192 DRAM bytes recovered)" :
                fallback ? "original DRAM fallback" : "allocation failed",
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}

void speechRingWrite(uint32_t index, int16_t sample) {
  index %= SPEECH_RING_SAMPLES;
  if (words) words[index] = static_cast<uint16_t>(sample);
  else if (fallback) fallback[index] = sample;
}

int16_t speechRingRead(uint32_t index) {
  index %= SPEECH_RING_SAMPLES;
  if (words) return static_cast<int16_t>(static_cast<uint16_t>(words[index]));
  return fallback ? fallback[index] : 0;
}
