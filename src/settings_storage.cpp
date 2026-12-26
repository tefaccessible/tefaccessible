#ifdef TEF_SPEECH   // TEFAccessible speech build only
#include "settings_storage.h"
#include <EEPROM.h>
#include "constants.h"
#include <nvs.h>
#include <cstring>
#include <memory>
#include <new>

namespace {
constexpr char eepromName[] = "eeprom";
constexpr uint8_t erased = 0xFF;
constexpr int legacyBaseEnd = EE_INVADERS_SCORES + 32;
constexpr int legacyTefEnd = legacyBaseEnd + 1;
constexpr int legacySpeechStart = 2303;
constexpr int legacySpeechEnd = 2321;

static_assert(EE_TEFA_SETTINGS_START >= EE_TOTAL_CNT, "TEFAccessible settings overlap PE5PVB EEPROM");
static_assert(EE_SPEECH_VARIANTS - EE_TEFA_SETTINGS_START == legacySpeechEnd - legacySpeechStart - 1,
              "The legacy settings range must match the TEFAccessible settings layout");

bool isGameInitial(uint8_t value) {
  return value == ' ' || (value >= 'A' && value <= 'Z');
}

bool isSnakeScore(const uint8_t *record) {
  // The game can also save an empty row as a zero score with three dashes.
  if (!record[0] && !record[1] && record[2] == '-' && record[3] == '-' && record[4] == '-') return true;
  return (record[0] != erased || record[1] != erased) &&
         isGameInitial(record[2]) && isGameInitial(record[3]) && isGameInitial(record[4]);
}

void migrateLegacySettings(uint8_t *data, size_t oldSize) {
  // These were the EEPROM sizes of the older accessible builds. A stock
  // image of the same size can contain legitimate scores in the shared area.
  if ((oldSize != legacyBaseEnd && oldSize != legacyTefEnd) ||
      data[EE_BYTE_CHECKBYTE] != EE_CHECKBYTE_VALUE) return;

  // Working LT 0.16 stored EN/LT voices and its TA flag in the old score area.
  const bool fromLT016 = (oldSize == 2431 || oldSize == 2436) &&
      (data[2303] == 0xA5 || data[2303] == 0x5A) && data[2306] >= 5 && data[2306] <= 100 && data[2315] < 23 &&
      (data[2309] == 0x17 || data[2309] == 0);
  if (fromLT016) {
    const int from[] = {2303,2304,2305,2306,2307,2308,2310,2311,2312,2313,2315,2316};
    const int to[] = {EE_SPEECH_ON,EE_SPEECH_RATE,EE_AM_WIDE,EE_SPEECH_VOLUME,EE_AM_CAR,EE_SCREEN_DARK,
      EE_SPEECH_BRIEF,EE_SPEECH_SIGNAL,EE_SPEECH_HOURLY,EE_SPEECH_AUTO_RT,EE_SPEECH_RATE_IDX,EE_SPEECH_TRAFFIC};
    for (unsigned i=0;i<sizeof(from)/sizeof(from[0]);++i) data[to[i]]=data[from[i]];
    data[EE_SPEECH_VOICE] = data[2309] == 0x17 ? 'L' : 'E';
    data[EE_SPEECH_TUNE_DELAY] = 0x80 + (data[2314] <= 2 ? data[2314] : 1);
    data[EE_LT_MIGRATION_VERSION] = 1;
    return;
  }
  for (int addr = legacySpeechStart; addr < legacySpeechEnd; ++addr) {
    // The accessible builds used the no-Air-Band score area for these fields.
    // With Air Band, bytes before Snake's table can be stock radio settings.
    if (addr < EE_SNAKE_SCORES) continue;
    constexpr int scoreSize = 6;
    const int row = EE_SNAKE_SCORES + ((addr - EE_SNAKE_SCORES) / scoreSize) * scoreSize;
    if (!isSnakeScore(data + row)) data[EE_TEFA_SETTINGS_START + addr - legacySpeechStart] = data[addr];
  }
  if (oldSize == legacyTefEnd && data[legacyBaseEnd] == 1) data[EE_BYTE_KEYPAD_CURRENT_BAND] = 1;
}

bool extendSettingsBlob(nvs_handle_t handle, size_t oldSize) {
  std::unique_ptr<uint8_t[]> data(new (std::nothrow) uint8_t[EE_TEFA_SETTINGS_END]);
  if (!data) return false;
  std::memset(data.get(), erased, EE_TEFA_SETTINGS_END);
  if (oldSize && nvs_get_blob(handle, eepromName, data.get(), &oldSize) != ESP_OK) return false;
  migrateLegacySettings(data.get(), oldSize);
  // Replace the existing NVS blob in one write. EEPROM.begin() expands it by
  // erasing the old key first, which would leave no settings if power failed.
  return nvs_set_blob(handle, eepromName, data.get(), EE_TEFA_SETTINGS_END) == ESP_OK &&
         nvs_commit(handle) == ESP_OK;
}
}

bool beginSettingsStorage() {
  nvs_handle_t handle;
  if (nvs_open(eepromName, NVS_READWRITE, &handle) != ESP_OK) return false;
  size_t size = 0;
  const esp_err_t read = nvs_get_blob(handle, eepromName, nullptr, &size);
  bool ok = read == ESP_OK || read == ESP_ERR_NVS_NOT_FOUND;
  if (ok && size < EE_TEFA_SETTINGS_END) {
    ok = extendSettingsBlob(handle, size);
    size = EE_TEFA_SETTINGS_END;
  }
  nvs_close(handle);
  // Use the existing size if a later build has appended further settings.
  return ok && EEPROM.begin(size);
}
#endif  // TEF_SPEECH
