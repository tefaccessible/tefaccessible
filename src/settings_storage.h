#pragma once

// Keep this layout fixed across hardware builds. PE5PVB's EEPROM ends at 2435
// without Air Band or 2440 with it. These addresses belong to TEFAccessible.
enum : int {
  EE_TEFA_SETTINGS_START = 2720,   // above v3.0.0 EE_TOTAL_CNT (2719): no collision with squelch/EONTA/air/TEFBros/RDSQuiz
  EE_SPEECH_ON = EE_TEFA_SETTINGS_START,
  EE_SPEECH_RATE,
  EE_AM_WIDE,
  EE_SPEECH_VOLUME,
  EE_AM_CAR,
  EE_SCREEN_DARK,
  EE_SPEECH_VOICE,
  EE_SPEECH_BRIEF,
  EE_SPEECH_SIGNAL,
  EE_SPEECH_HOURLY,
  EE_SPEECH_AUTO_RT,
  EE_SPEECH_TUNE_DELAY,
  EE_SPEECH_RATE_IDX,
  EE_SPEECH_PITCH,
  EE_SPEECH_RANGE,
  EE_SPEECH_HINTS,
  EE_SPEECH_DIGITS,
  EE_SPEECH_VARIANTS,          // not used: the voice variants of the previous synthesizer; keeps the layout
  EE_BYTE_KEYPAD_CURRENT_BAND,
  EE_BYTE_FREQ_KEYPAD,
  EE_SPEECH_TRAFFIC,
  EE_LT_MIGRATION_VERSION,
  EE_SPEECH_CO_CHANNEL,           // Appended: one global voice switch, never a tuner setting.
  EE_SPEECH_DECODED,              // Reserved: former automatic decoded-text setting, keep EEPROM layout.
  EE_TEFA_SETTINGS_END
};

bool beginSettingsStorage();
