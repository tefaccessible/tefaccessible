[![contributions welcome](https://img.shields.io/badge/contributions-welcome-brightgreen.svg?style=flat)](https://github.com/PE5PVB/TEF6686_ESP32#contributing)
[![License](https://img.shields.io/badge/license%20-%20GNU_GPLv3-GPLv3?color=blue)](https://github.com/PE5PVB/TEF6686_ESP32/blob/main/LICENSE)

# DP-666 talking firmware (screen reader fork)

This fork adds a **full screen reader for blind and visually impaired users** to the PE5PVB TEF6686_ESP32
firmware, built for the **DeepElec DP-666** portable receiver.

Speech comes out of the **radio's own speaker**: no cables, no phone, no extra hardware. The ESP32 synthesises
the voice and plays it through the TEF6686's built-in wave generator.

The synthesizer is our own, [smallvoice](lib/smallvoice). It replaces eSpeak NG in `3.0-test`, is still being improved,
and speaks English, Polish and Lithuanian. The menus and the screen reader's own phrases come in the same three languages.

The firmware selects the speech generator mode using the tuner identified at
startup. TEF6687 uses an active generator for offset playback. TEF6686 keeps the
original generator mode. Both play speech at 11,025 samples per second.

The `3.0-test` branch carries the screen reader on top of the official PE5PVB **v3.0.0** firmware. It is built as
its own PlatformIO environment, so the official builds stay exactly as they are (see [Building](#building)).

The `tefaccessible` branch adds Polish speech and menus to the DP-666 screen reader developed in
[vytska69/TEF6686_ESP32](https://github.com/vytska69/TEF6686_ESP32/tree/dp666-speech).
It starts from commit `996c4d3` of that branch. The Lithuanian menu and
screen reader translations are based on Vytska's later DP-666 build.

## Flash a packaged build

Unzip the complete TefAccessible firmware package. Open a terminal in the
extracted directory and run the original PE5PVB Dev Beta script for your system.

| System | Command |
|---|---|
| Windows | `flash.bat` |
| Linux | `bash ./flash.sh` |
| macOS | `bash ./flash_mac.sh` |

On Windows the script lists the available ports and uses the included
`esptool.exe`. Enter just the port number, for example `5` for `COM5`. On Linux
and macOS, install [esptool](https://github.com/espressif/esptool) so that
`esptool` or `esptool.py` is available on your PATH, then select the port from
the script's list.

For the DP-666, answer **Y** at the BOOT prompt. Turn off the radio, hold
**BOOT** while turning it on, then press a key in the script to start writing.
The scripts use **921600 baud**. Saved settings and memory channels are kept.

**v3.0.0 (`3.0-test`):** write only the four files below, as the official v3.0.0 `flash_mac.sh` does. v3.0.0 has
no coredump partition: `0x3C0000` is the SPIFFS partition with the EiBi schedule and the logbook, so do **not**
write `coredump_blank.bin` there.

### Assemble a firmware package

Copy the scripts from [`flash/`](flash) into the same directory as the image
files. Include `bootloader.bin`, `partitions.bin`, and `firmware.bin` from the
TefAccessible build and `boot_app0.bin` from its ESP32 framework package.
For Windows, include the PE5PVB `esptool.exe`. The scripts do not write a
coredump image any more (v3.0.0 layout).

| Address | File |
|---|---|
| `0x1000` | `bootloader.bin` |
| `0x8000` | `partitions.bin` |
| `0xE000` | `boot_app0.bin` |
| `0x10000` | `firmware.bin` |
| `0x3C0000` | `coredump_blank.bin` (older builds only, not v3.0.0) |

Use the partition layout from this branch. The PE5PVB Dev Beta used as the
script source has the same partition layout.

## Accessibility features

- **Voice**: our own small synthesizer in English, Polish and Lithuanian; language, rate, pitch, inflection and volume, under **Screen reader → Voice**.
- **Everything is spoken**: frequency, band, mode, bandwidth, step, stereo, signal, menus with
  "N of M" position and current value, buttons, the frequency keypad, the band picker and warnings.
- **EiBi on AM**: after tuning, the stations on air on that frequency (name, language, target, time) are said
  once, like the RDS station name on FM. Also in the reader list (**Schedule**) and in "where am I". Downloading
  the schedule needs the voice's memory: the voice stops, the radio restarts and says the result.
- **RDS**: station name (PS) and programme type after tuning, radio text (manual or automatic),
  alternative frequency changes, traffic announcements (TA), clock time from the station.
- **Events**: seek and scan, memory store, squelch, battery warnings, auto power-off, sleep timer, WiFi.
- **Screen announcements**: entering Advanced RDS, the AF list or RDS statistics is announced; going back
  says "Main screen" and the current state.
- **Screen curtain** (on by default when speech is on): the display is put to sleep, the backlight is off and
  the display lines are stopped, which also removes the screen's interference on MW. Touch is ignored.
- **Speech interruption**: speech releases the tuner when you interrupt a phrase with the controls.
- **CW, RTTY and PSK31**: decoding takes priority over speech, including automatic
  and manual announcements. The voice stays silent while the decoder needs samples;
  opening a menu or selector that pauses sampling allows speech again. Returning to
  the decoding screen discards pending speech. Automatic reading of decoded text
  is unavailable; a separate way to read a retained text snapshot is not yet implemented.

### Keys

| Key | Action |
|---|---|
| **DX** | read the current screen, item by item (main screen, Advanced RDS, AF list, RDS statistics) |
| **Enter** (nothing typed) | previous item |
| **long DX** | "where am I": band, frequency, mode, station and signal in one phrase |
| **long Enter** | repeat the last phrase |
| **long 1-9** | recall memory 1-9 |
| **long 0** | sleep timer: 15 / 30 / 60 / 90 minutes / off |
| **MODE + BAND** (short) | switch speech on or off, without changing the key lock |
| **MODE + BAND** (hold 1.5 s) | lock or unlock the front panel, without changing speech |
| **knob** on the AF list / RDS statistics | go through the entries; knob press repeats |

The DP-666 keypad works with the screen off.

### Selectors and audio feedback

The bandwidth and frequency-band selectors announce the focused choice once per action.
FM filter browsing previews the filter; AM rotary browsing retains the PE5PVB
press-to-preview/confirm behavior. MODE restores the original bandwidth and settings
when leaving without saving. iMS and EQ use the actual enabled/disabled state
(zero means enabled). Audio feedback also identifies AM noise reduction, decoder
reverse, AGC speed, CW pitch, SAM sideband and RTTY speed changes using the shared
PE5PVB cues. The current band remains preselected for ambiguous direct frequency
entries.

The standard and speech builds share the same position, value and confirmation cues.
The speech build adds the focused label and value without replaying visual redraws.
Host regression checks: `python tools/tests/test_selectors_integration.py`.

### Screen reader settings

*Main menu → Device settings → Screen reader*:

- Speech on/off
- Speech rate: 80-900 wpm (the slowest the voice goes is about 120)
- Speech volume
- Voice (speech language, inflection and pitch)
- Screen off (screen curtain)
- Speech detail (full / brief), usage hints and read typed digits
- Signal after tuning
- Hourly time
- Automatic radio text
- Tuning delay

### Other additions

- **AM Wide** audio and an **AM noise reduction** option (AM settings).
- The AM antenna option is renamed **AM antenna attenuation**, because that is what the TEF does.

## Building

### v3.0.0 with speech (`3.0-test`)

`pio run -e esp32_speech`. This environment extends the official `dp666` one; the official `esp32`, `dp666` and
other environments are built without speech. Shared keypad and front-panel handling are used by both builds;
with `TEF_SPEECH` off the short MODE + BAND chord has no speech action, and the long chord retains the key lock.

The `esp32_speech` flags:

| Flag | Effect |
|---|---|
| `TEF_SPEECH` | the screen reader, our synthesizer (`lib/smallvoice`) and its settings; menus in English, Polish and Lithuanian only (`src/language_speech.h`, made by `tools/make_language_speech.py`) |
| `SPEECH_SINGLE_THEME` | one theme, no theme editor |
| `SPEECH_NO_CJK_FONTS` | one 16 px font; the screen curtain keeps the display off |
| `SPEECH_NO_GAMES`, `SPEECH_NO_SPLASH` | no games and no splash screen |

`lib/smallvoice` is listed in `lib_ignore` of the official environments, so they never link it. The synthesizer is
connected through `src/speech_engine.h`; `src/speech.cpp` is the screen reader itself and does not
depend on a particular synthesizer.

**I2C at 1 MHz:** while it talks, the speech build switches the tuner bus to **1 MHz** and writes every sample to
the TEF's wave generator (11,025 per second); 400 kHz is too slow for that. After each phrase the bus goes back
to 400 kHz. The playback holds the tuner lock (`Tuner_Lock()`) for that time, so the core-0 tasks (RDS2, CW tone
sampler) wait. Only `esp32_speech` does this; the official builds never change the bus speed.

The speech settings are stored in EEPROM after v3.0.0's `EE_TOTAL_CNT`, so the official settings keep their
addresses.

### Older `tefaccessible` builds

See the README of the `tefaccessible` branch.

---

# Note:
The version in the repository is an ongoing development. It could and will contain bugs. To make sure you use the latest fully tested firmware, check the releases!



# TEF6686_ESP32
Advanced Tuner software for NXP TEF668x tuners with ESP32 board\
More information: https://www.pe5pvb.nl/tef6686/

## Wiki
- [About the software & features](https://github.com/PE5PVB/TEF6686_ESP32/wiki)
- [Getting started](https://github.com/PE5PVB/TEF6686_ESP32/wiki#getting-started)
- [How to install the software](https://github.com/PE5PVB/TEF6686_ESP32/wiki/Installing-the-software)
- [How to use memory channels](https://github.com/PE5PVB/TEF6686_ESP32/wiki/How-to-use-memory-channels)
- [How to use the FM DX scanner](https://github.com/PE5PVB/TEF6686_ESP32/wiki/How-to-use-the-FM-DX-scanner)
- [Menu options explained](https://github.com/PE5PVB/TEF6686_ESP32/wiki/Menu-options-explained)

## Contributing
We are open for a new ideas in our project. Feel free to share your thoughts in [Discussions](https://github.com/PE5PVB/TEF6686_ESP32/discussions).\
You can also contribute your own code using [Pull Requests](https://github.com/PE5PVB/TEF6686_ESP32/pulls). We will review it and merge into main branch.

You are using our software and you found a difficulty? Please create new [issue](https://github.com/PE5PVB/TEF6686_ESP32/issues) and describe your problem.

We also would like to invite you to join our Discord community where we share our ideas and help each other with some issues.\
[<img alt="Join the TEF6686 Discord community!" src="https://i.imgur.com/lI9Tuxf.png" height="120">](https://discord.gg/ZAVNdS74mC)  

Special thanks to all [contributors](https://github.com/PE5PVB/TEF6686_ESP32/graphs/contributors). You are awesome! ❤️
## Attaky Radio series
The firmware also runs on the Attaky Core (ESP32-S3) with the FM/AM radio module. Build the PlatformIO env `attaky`, or uncomment `ATTAKY` in `src/config.h` for the Arduino IDE and follow the notes there. Keys: LEFT / RIGHT tune, UP / DOWN volume, SELECT is the encoder push, L1 is MODE, R1 is BAND (L1 + R1 held locks the keys), the ninth key is BW and POWER switches the screen off and on. The key combinations at power-up work as on the other models, with SELECT as the encoder push. Based on the port by [Attaky](https://github.com/Attaky-Module/TEF6686_ESP32).

## Shortwave schedule
The station names shown on LW, MW and SW come from the EiBi shortwave schedule by Eike Bierwirth, http://www.eibispace.de/. The tuner downloads the current schedule on request (Download EiBi schedule under AM settings) and stores a compact copy in its flash. EiBi lists are free to use within third-party software; please report mistakes in the schedule to EiBi, not here.

## License
This program is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation; either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. 

## If you like this software
[!["Buy Me A Coffee"](https://www.buymeacoffee.com/assets/img/custom_images/orange_img.png)](https://www.buymeacoffee.com/pe5pvb)
