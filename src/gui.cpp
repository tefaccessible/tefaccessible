#include "gui.h"
#include "speech.h"
#ifdef TEF_SPEECH
extern bool speechTrafficAnnouncements;
extern bool speechCoChannelAnnouncements;
extern bool speechDecodedAuto;
extern bool speechBrief, speechHints, speechReadDigits, speechSignalAfterTune, speechHourly, speechAutoRT, screenDarkSet;
extern byte speechTuneDelayIdx;
extern void speechExtraSave();
extern void saveScreenDark();
extern void applyScreenDark();
#endif
#include "menugraphics.h"
#include "spectrum.h"
#include "theme_editor.h"
#include "rds.h"
#include "constants.h"
#include "audiocues.h"
#include "eibi.h"
#include "cw.h"
#include "splash.h"
#include "Tuner_Interface.h"
#include <WiFi.h>
#include <Wire.h>
#include <EEPROM.h>
#include <cstring>
#include <SPIFFS.h>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <esp_timer.h>

// UTC offset of the clock: whole hours in NTPoffset, the minutes in NTPoffsetmin
long NTPoffsetSeconds() {
  long seconds = 3600L * abs(NTPoffset) + 60L * NTPoffsetmin;
  return NTPoffset < 0 ? -seconds : seconds;
}

// The AM bands that are switched on, e.g. "LW,MW,VHF"
static String AMBandText() {
  static const uint16_t names[] = {102, 103, 104, 223};                                         // LW, MW, SW, VHF
  String text;
  for (byte i = 0; i < 4; i++) {
    if (!AMBandEnabled(BAND_LW + i)) continue;
    if (text.length()) text += ",";
    text += textUI(names[i]);
  }
  return text.length() ? text : String(textUI(83));
}

// +1, -3:30, +5:45
String UTCoffsetText(long seconds) {
  long minutes = abs(seconds) / 60;
  String text = (seconds < 0 ? "-" : "+") + String(minutes / 60);
  if (minutes % 60) text += ":" + String(minutes % 60);
  return text;
}

static String AudioFeedbackText() {
  return textUI(audiofeedback == AUDIO_MORSE ? 351 : audiofeedback ? 31 : 30);
}

extern mem presets[];

void doTheme() {  // Use this to put your own colors in: http://www.barth-dev.de/online/rgb565-color-picker/
  switch (ThemeBase()) {
    case 0:  // Default PE5PVB theme
      PrimaryColor = Yellow;
      PrimaryColorSmooth = YellowSmooth;
      SecondaryColor = Skyblue;
      SecondaryColorSmooth = SkyblueSmooth;
      FrameColor = Blue;
      GreyoutColor = BlackOlive;
      BackgroundColor = Black;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      FreqColor = Yellow;
      FreqColorSmooth = YellowSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = Red;
      RDSColor = Yellow;
      RDSColorSmooth = YellowSmooth;
      RDSDropoutColor = Teal;
      RDSDropoutColorSmooth = TealSmooth;
      BarSignificantColor = Red;
      BarInsignificantColor = Green;
      ModBarSignificantColor = Crimson;
      ModBarInsignificantColor = Green;
      BWAutoColor = Teal;
      BWAutoColorSmooth = TealSmooth;
      BatteryValueColor = Teal;
      BatteryValueColorSmooth = Black;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Green;
      RDSBarSignificantColor = Red;
      break;
    case 1:  // Cyan theme
      PrimaryColor = Cyan;
      PrimaryColorSmooth = CyanSmooth;
      SecondaryColor = Teal;
      SecondaryColorSmooth = TealSmooth;
      FrameColor = CyanFrame;
      GreyoutColor = CyanGrey;
      BackgroundColor = Black;
      FreqColor = Cyan;
      FreqColorSmooth = CyanSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = Cyan;
      RDSColor = Cyan;
      RDSColorSmooth = CyanSmooth;
      RDSDropoutColor = CyanDark;
      RDSDropoutColorSmooth = CyanDarkSmooth;
      BarSignificantColor = Purple;
      BarInsignificantColor = Skyblue;
      ModBarSignificantColor = Blue;
      ModBarInsignificantColor = Cyan;
      BWAutoColor = Teal;
      BWAutoColorSmooth = TealSmooth;
      BatteryValueColor = Teal;
      BatteryValueColorSmooth = TealSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Cyan;
      RDSBarSignificantColor = Teal;
      break;
    case 2:  // Crimson theme
      PrimaryColor = Crimson;
      PrimaryColorSmooth = CrimsonSmooth;
      SecondaryColor = Coral;
      SecondaryColorSmooth = CoralSmooth;
      FrameColor = CrimsonSmooth;
      GreyoutColor = PaleGrey;
      BackgroundColor = Black;
      FreqColor = Crimson;
      FreqColorSmooth = CrimsonSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = Crimson;
      RDSColor = Crimson;
      RDSColorSmooth = Black;
      RDSDropoutColor = CrimsonDark;
      RDSDropoutColorSmooth = CrimsonDarkSmooth;
      BarSignificantColor = Yellow;
      BarInsignificantColor = Crimson;
      ModBarSignificantColor = Orange;
      ModBarInsignificantColor = Coral;
      BWAutoColor = Coral;
      BWAutoColorSmooth = CoralSmooth;
      BatteryValueColor = Watermelon;
      BatteryValueColorSmooth = WatermelonSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Crimson;
      RDSBarSignificantColor = Coral;
      break;
    case 3:  // Monochrome theme
      PrimaryColor = White;
      PrimaryColorSmooth = Black;
      SecondaryColor = Honeydew;
      SecondaryColorSmooth = Black;
      FrameColor = GreenGrey;
      GreyoutColor = PaleGrey;
      BackgroundColor = Black;
      FreqColor = White;
      FreqColorSmooth = Black;
      ActiveColor = White;
      ActiveColorSmooth = Black;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = White;
      RDSColor = White;
      RDSColorSmooth = Black;
      RDSDropoutColor = PaleGrey;
      RDSDropoutColorSmooth = Black;
      BarSignificantColor = Honeydew;
      BarInsignificantColor = White;
      ModBarSignificantColor = Honeydew;
      ModBarInsignificantColor = White;
      BWAutoColor = PureGrey;
      BWAutoColorSmooth = Black;
      BatteryValueColor = White;
      BatteryValueColorSmooth = Black;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = White;
      RDSBarSignificantColor = Honeydew;
      break;
    case 4:  // Volcano theme
      PrimaryColor = Orange;
      PrimaryColorSmooth = OrangeSmooth;
      SecondaryColor = Tangerine;
      SecondaryColorSmooth = TangerineSmooth;
      FrameColor = GreenGrey;
      GreyoutColor = Maroon;
      BackgroundColor = Prussian;
      FreqColor = Orange;
      FreqColorSmooth = OrangeSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = Orange;
      RDSColor = Orange;
      RDSColorSmooth = OrangeSmooth;
      RDSDropoutColor = Dallas;
      RDSDropoutColorSmooth = DallasSmooth;
      BarSignificantColor = Tangerine;
      BarInsignificantColor = Orange;
      ModBarSignificantColor = Tangerine;
      ModBarInsignificantColor = Yolk;
      BWAutoColor = Tangerine;
      BWAutoColorSmooth = TangerineSmooth;
      BatteryValueColor = Tangerine;
      BatteryValueColorSmooth = TangerineSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Orange;
      RDSBarSignificantColor = Tangerine;
      break;
    case 5:  // Dendro theme
      PrimaryColor = Green;
      PrimaryColorSmooth = GreenDark;
      SecondaryColor = Cabbage;
      SecondaryColorSmooth = CabbageSmooth;
      FrameColor = GreenDark;
      GreyoutColor = PaleGrey;
      BackgroundColor = Black;
      FreqColor = Green;
      FreqColorSmooth = GreenDark;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Teal;
      InsignificantColorSmooth = TealSmooth;
      StereoColor = Green;
      RDSColor = Green;
      RDSColorSmooth = GreenDark;
      RDSDropoutColor = Laurel;
      RDSDropoutColorSmooth = LaurelSmooth;
      BarSignificantColor = Green;
      BarInsignificantColor = Cabbage;
      ModBarSignificantColor = Green;
      ModBarInsignificantColor = Teal;
      BWAutoColor = Cabbage;
      BWAutoColorSmooth = CabbageSmooth;
      BatteryValueColor = Cabbage;
      BatteryValueColorSmooth = CabbageSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Green;
      RDSBarSignificantColor = Cabbage;
      break;
    case 6:  // Sakura theme
      PrimaryColor = Sakura;
      PrimaryColorSmooth = SakuraSmooth;
      SecondaryColor = Cherry;
      SecondaryColorSmooth = CherrySmooth;
      FrameColor = Tyrian;
      GreyoutColor = Blackberry;
      BackgroundColor = Black;
      FreqColor = Sakura;
      FreqColorSmooth = SakuraSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Pink;
      InsignificantColorSmooth = PinkSmooth;
      StereoColor = Sakura;
      RDSColor = Sakura;
      RDSColorSmooth = SakuraSmooth;
      RDSDropoutColor = SakuraGrey;
      RDSDropoutColorSmooth = SakuraGreySmooth;
      BarSignificantColor = Violet;
      BarInsignificantColor = Sakura;
      ModBarSignificantColor = Cherry;
      ModBarInsignificantColor = Pink;
      BWAutoColor = Cherry;
      BWAutoColorSmooth = CherrySmooth;
      BatteryValueColor = Cherry;
      BatteryValueColorSmooth = CherrySmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Sakura;
      RDSBarSignificantColor = Cherry;
      break;
    case 7:  // Whiteout theme
      PrimaryColor = Black;
      PrimaryColorSmooth = White;
      SecondaryColor = Darkgrey;
      SecondaryColorSmooth = White;
      FrameColor = Darkgrey;
      GreyoutColor = PureGrey;
      BackgroundColor = Honeydew;
      FreqColor = Black;
      FreqColorSmooth = White;
      ActiveColor = Black;
      ActiveColorSmooth = Honeydew;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = Black;
      RDSColor = Black;
      RDSColorSmooth = Honeydew;
      RDSDropoutColor = PureGrey;
      RDSDropoutColorSmooth = White;
      BarSignificantColor = Black;
      BarInsignificantColor = Cabbage;
      ModBarSignificantColor = Black;
      ModBarInsignificantColor = Green;
      BWAutoColor = PureGrey;
      BWAutoColorSmooth = White;
      BatteryValueColor = Black;
      BatteryValueColorSmooth = White;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Black;
      RDSBarSignificantColor = Darkgrey;
      break;
    case 8:  // Tangerine theme
      PrimaryColor = Tangerine;
      PrimaryColorSmooth = TangerineSmooth;
      SecondaryColor = Yolk;
      SecondaryColorSmooth = YolkSmooth;
      FrameColor = Chocolate;
      GreyoutColor = Spice;
      BackgroundColor = Black;
      FreqColor = Tangerine;
      FreqColorSmooth = IndigoSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Orange;
      InsignificantColorSmooth = OrangeSmooth;
      StereoColor = Tangerine;
      RDSColor = Tangerine;
      RDSColorSmooth = IndigoSmooth;
      RDSDropoutColor = Copper;
      RDSDropoutColorSmooth = CopperSmooth;
      BarSignificantColor = Yolk;
      BarInsignificantColor = Orange;
      ModBarSignificantColor = Yolk;
      ModBarInsignificantColor = Tangerine;
      BWAutoColor = Yolk;
      BWAutoColorSmooth = YolkSmooth;
      BatteryValueColor = Yolk;
      BatteryValueColorSmooth = YolkSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Tangerine;
      RDSBarSignificantColor = Yolk;
      break;
    case 9:  // Ocean theme
      PrimaryColor = Ocean;
      PrimaryColorSmooth = OceanSmooth;
      SecondaryColor = Deepsky;
      SecondaryColorSmooth = DeepskySmooth;
      FrameColor = Navy;
      GreyoutColor = Cornblue;
      BackgroundColor = Black;
      FreqColor = Ocean;
      FreqColorSmooth = OceanSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Cyan;
      InsignificantColorSmooth = CyanSmooth;
      StereoColor = Ocean;
      RDSColor = Ocean;
      RDSColorSmooth = OceanSmooth;
      RDSDropoutColor = Cove;
      RDSDropoutColorSmooth = CoveSmooth;
      BarSignificantColor = Ocean;
      BarInsignificantColor = Cyan;
      ModBarSignificantColor = Ocean;
      ModBarInsignificantColor = Deepsky;
      BWAutoColor = Deepsky;
      BWAutoColorSmooth = DeepskySmooth;
      BatteryValueColor = Deepsky;
      BatteryValueColorSmooth = DeepskySmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Ocean;
      RDSBarSignificantColor = Deepsky;
      break;
    case 10:  // Indigo theme
      PrimaryColor = Indigo;
      PrimaryColorSmooth = IndigoSmooth;
      SecondaryColor = Violet;
      SecondaryColorSmooth = VioletSmooth;
      FrameColor = Electric;
      GreyoutColor = Meteorite;
      BackgroundColor = Black;
      FreqColor = Indigo;
      FreqColorSmooth = IndigoSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Purple;
      InsignificantColorSmooth = PurpleSmooth;
      StereoColor = Indigo;
      RDSColor = Indigo;
      RDSColorSmooth = IndigoSmooth;
      RDSDropoutColor = Logan;
      RDSDropoutColorSmooth = LoganSmooth;
      BarSignificantColor = Indigo;
      BarInsignificantColor = Cherry;
      ModBarSignificantColor = Indigo;
      ModBarInsignificantColor = Violet;
      BWAutoColor = Violet;
      BWAutoColorSmooth = VioletSmooth;
      BatteryValueColor = Violet;
      BatteryValueColorSmooth = VioletSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Indigo;
      RDSBarSignificantColor = Violet;
      break;

    case 11:  // Queer
      PrimaryColor = Cherry;
      PrimaryColorSmooth = CherrySmooth;
      SecondaryColor = Crimson;
      SecondaryColorSmooth = CrimsonSmooth;
      FrameColor = Electric;
      GreyoutColor = CoralSmooth;
      BackgroundColor = MaroonSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      FreqColor = Cherry;
      FreqColorSmooth = CherrySmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Violet;
      InsignificantColorSmooth = VioletSmooth;
      StereoColor = Cherry;
      RDSColor = Coral;
      RDSColorSmooth = CoralSmooth;
      RDSDropoutColor = Logan;
      RDSDropoutColorSmooth = LoganSmooth;
      BarSignificantColor = Yolk;
      BarInsignificantColor = Cherry;
      ModBarSignificantColor = Red;
      ModBarInsignificantColor = Purple;
      BWAutoColor = Violet;
      BWAutoColorSmooth = VioletSmooth;
      BatteryValueColor = Purple;
      BatteryValueColorSmooth = PurpleSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Cherry;
      RDSBarSignificantColor = Crimson;
      break;

    case 12:  // GoldBrite
      PrimaryColor = Yellow;
      PrimaryColorSmooth = YellowSmooth;
      SecondaryColor = Skyblue;
      SecondaryColorSmooth = SkyblueSmooth;
      FrameColor = Blue;
      GreyoutColor = BlackOlive;
      BackgroundColor = Black;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      FreqColor = White;
      FreqColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Ocean;
      InsignificantColorSmooth = OceanSmooth;
      StereoColor = Red;
      RDSColor = Yellow;
      RDSColorSmooth = YellowSmooth;
      RDSDropoutColor = Teal;
      RDSDropoutColorSmooth = TealSmooth;
      BarSignificantColor = Red;
      BarInsignificantColor = Green;
      ModBarSignificantColor = Cherry;
      ModBarInsignificantColor = Blue;
      BWAutoColor = Teal;
      BWAutoColorSmooth = TealSmooth;
      BatteryValueColor = Teal;
      BatteryValueColorSmooth = Black;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Yellow;
      RDSBarSignificantColor = Skyblue;
      break;

    case 13:  // Bubblegum
      PrimaryColor = Cyan;
      PrimaryColorSmooth = CyanSmooth;
      SecondaryColor = Cherry;
      SecondaryColorSmooth = CherrySmooth;
      FrameColor = Electric;
      GreyoutColor = Meteorite;
      BackgroundColor = EerieBlack;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      FreqColor = Pink;
      FreqColorSmooth = PinkSmooth;
      SignificantColor = Cherry;
      SignificantColorSmooth = CherrySmooth;
      InsignificantColor = Cyan;
      InsignificantColorSmooth = CyanSmooth;
      StereoColor = Cherry;
      RDSColor = Teal;
      RDSColorSmooth = TealSmooth;
      RDSDropoutColor = Logan;
      RDSDropoutColorSmooth = LoganSmooth;
      BarSignificantColor = Violet;
      BarInsignificantColor = Teal;
      ModBarSignificantColor = Purple;
      ModBarInsignificantColor = Pink;
      BWAutoColor = Violet;
      BWAutoColorSmooth = VioletSmooth;
      BatteryValueColor = Turquoise;
      BatteryValueColorSmooth = CyanDarkSmooth;
      WifiColorLow = Turquoise;
      WifiColorHigh = Pink;
      RDSBarInsignificantColor = Cyan;
      RDSBarSignificantColor = Cherry;
      break;
    case 14:  // Aurora
      PrimaryColor = Teal;
      PrimaryColorSmooth = TealSmooth;
      SecondaryColor = Purple;
      SecondaryColorSmooth = PurpleSmooth;
      FrameColor = CyanFrame;
      GreyoutColor = PaleGrey;
      BackgroundColor = Black;
      FreqColor = PrimaryColor;
      FreqColorSmooth = PrimaryColorSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = SecondaryColor;
      RDSColor = PrimaryColor;
      RDSColorSmooth = PrimaryColorSmooth;
      RDSDropoutColor = CyanDark;
      RDSDropoutColorSmooth = CyanDarkSmooth;
      BarSignificantColor = SecondaryColor;
      BarInsignificantColor = PrimaryColor;
      ModBarSignificantColor = SecondaryColor;
      ModBarInsignificantColor = PrimaryColor;
      BWAutoColor = SecondaryColor;
      BWAutoColorSmooth = SecondaryColorSmooth;
      BatteryValueColor = PrimaryColor;
      BatteryValueColorSmooth = PrimaryColorSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Teal;
      RDSBarSignificantColor = Purple;
      break;
    case 15:  // Ember
      PrimaryColor = Coral;
      PrimaryColorSmooth = CoralSmooth;
      SecondaryColor = Skyblue;
      SecondaryColorSmooth = SkyblueSmooth;
      FrameColor = Chocolate;
      GreyoutColor = PaleGrey;
      BackgroundColor = Black;
      FreqColor = PrimaryColor;
      FreqColorSmooth = PrimaryColorSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = SecondaryColor;
      RDSColor = PrimaryColor;
      RDSColorSmooth = PrimaryColorSmooth;
      RDSDropoutColor = Copper;
      RDSDropoutColorSmooth = CopperSmooth;
      BarSignificantColor = SecondaryColor;
      BarInsignificantColor = PrimaryColor;
      ModBarSignificantColor = SecondaryColor;
      ModBarInsignificantColor = PrimaryColor;
      BWAutoColor = SecondaryColor;
      BWAutoColorSmooth = SecondaryColorSmooth;
      BatteryValueColor = PrimaryColor;
      BatteryValueColorSmooth = PrimaryColorSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Coral;
      RDSBarSignificantColor = Skyblue;
      break;
    case 16:  // Glacier
      PrimaryColor = Skyblue;
      PrimaryColorSmooth = SkyblueSmooth;
      SecondaryColor = Teal;
      SecondaryColorSmooth = TealSmooth;
      FrameColor = Cornblue;
      GreyoutColor = PaleGrey;
      BackgroundColor = Black;
      FreqColor = PrimaryColor;
      FreqColorSmooth = PrimaryColorSmooth;
      ActiveColor = White;
      ActiveColorSmooth = WhiteSmooth;
      SignificantColor = Red;
      SignificantColorSmooth = RedSmooth;
      InsignificantColor = Green;
      InsignificantColorSmooth = GreenSmooth;
      StereoColor = SecondaryColor;
      RDSColor = PrimaryColor;
      RDSColorSmooth = PrimaryColorSmooth;
      RDSDropoutColor = Cove;
      RDSDropoutColorSmooth = CoveSmooth;
      BarSignificantColor = SecondaryColor;
      BarInsignificantColor = PrimaryColor;
      ModBarSignificantColor = SecondaryColor;
      ModBarInsignificantColor = PrimaryColor;
      BWAutoColor = SecondaryColor;
      BWAutoColorSmooth = SecondaryColorSmooth;
      BatteryValueColor = PrimaryColor;
      BatteryValueColorSmooth = PrimaryColorSmooth;
      WifiColorLow = PrimaryColor;
      WifiColorHigh = SecondaryColor;
      RDSBarInsignificantColor = Skyblue;
      RDSBarSignificantColor = Teal;
      break;
  }
  ThemeApply();                                                                                 // A custom theme puts its own colours in
}

void BuildRDSStatScreen() {
  if (!rdsstatscreen) {
    afscreen      = false;
    advancedRDS   = false;
    rdsstatscreen = true;

    tft.fillScreen(BackgroundColor);
    tft.drawRect(0, 0, 320, 240, FrameColor);
    tft.drawLine(0, 30, 320, 30, FrameColor);
    tft.drawLine(0, 218, 320, 218, FrameColor);
    tft.drawLine(30, 30, 30, 0, FrameColor);
    tft.drawLine(66, 30, 66, 0, FrameColor);
    tft.drawLine(105, 30, 105, 0, FrameColor);
    tft.drawLine(162, 30, 162, 0, FrameColor);
    tft.drawLine(248, 30, 248, 0, FrameColor);
    tft.drawLine(0, 50, 320, 50, FrameColor);
    tft.drawLine(80, 50, 80, 218, FrameColor);
    tft.drawLine(160, 50, 160, 218, FrameColor);
    tft.drawLine(240, 50, 240, 218, FrameColor);

    tftPrint(ALEFT, speechTr("kHz"), 205, 4, ActiveColor, ActiveColorSmooth, 28);

    tftPrint(ALEFT, speechTr("ERRORS"), 3, 34, ActiveColor, ActiveColorSmooth, 16);
    tftPrint(ALEFT, speechTr("A:"), 66, 34, ActiveColor, ActiveColorSmooth, 16);
    tftPrint(ALEFT, speechTr("B:"), 104, 34, ActiveColor, ActiveColorSmooth, 16);
    tftPrint(ALEFT, speechTr("C:"), 142, 34, ActiveColor, ActiveColorSmooth, 16);
    tftPrint(ALEFT, speechTr("D:"), 180, 34, ActiveColor, ActiveColorSmooth, 16);
    tftPrint(ALEFT, speechTr("BER"), 250, 34, ActiveColor, ActiveColorSmooth, 16);

    const uint16_t xcol[4] = {10, 90, 170, 250};
    const uint16_t rowY[8] = {56, 76, 96, 116, 136, 156, 176, 196};

    const char* const groups[16][2] = {
      {"0A", "0B"}, {"1A", "1B"}, {"2A", "2B"}, {"3A", "3B"},
      {"4A", "4B"}, {"5A", "5B"}, {"6A", "6B"}, {"7A", "7B"},
      {"8A", "8B"}, {"9A", "9B"}, {"10A", "10B"}, {"11A", "11B"},
      {"12A", "12B"}, {"13A", "13B"}, {"14A", "14B"}, {"15A", "15B"}
    };

    for (uint8_t col = 0; col < 4; col++) {      // 4 groups per column, each with an A and a B row
      for (uint8_t row = 0; row < 4; row++) {
        uint8_t g = col * 4 + row;
        tftPrint(ALEFT, groups[g][0], xcol[col], rowY[row * 2], ActiveColor, ActiveColorSmooth, 16);
        tftPrint(ALEFT, groups[g][1], xcol[col], rowY[row * 2 + 1], ActiveColor, ActiveColorSmooth, 16);
      }
    }

    StatCursorDraw();                                                                           // The selected group stays selected

    const uint16_t pctX[4] = {70, 150, 230, 310};
    for (uint8_t c = 0; c < 4; c++) {
      for (uint8_t y = 56; y < 216; y += 20) {
        tftPrint(ARIGHT, speechTr("0.0"), pctX[c] - 10, y, GreyoutColor, BackgroundColor, 16);
        tftPrint(ACENTER, speechTr("%"), pctX[c], y, GreyoutColor, BackgroundColor, 16);
      }
    }

    RDSstatusold      = !RDSstatusold;
    Stereostatusold   = false;
    BWreset           = true;
    berPercentold     = 255;
    rssiold           = 2000;
    batteryold        = 6;
    batteryVold       = 0;
    vPerold           = 0;
    rds_clockold      = "";
    dropout           = false;
    rdsreset          = true;

    for (int x = 0; x < 33; x++) {
      processed_rdsblocksold[x] = 0;
      blockcounterold[x]       = 0;
    }
  }
}


void BuildAFScreen() {
  if (!afscreen) {
    afhome = 0;                                                                                 // A fresh visit starts from the tuned frequency
    afhomeclear = false;
  }
  if (!afscreen && RDSstatus && ConverterSet == 0) {  // AF quality check is meaningless behind a converter
    tft.drawRoundRect(20, 30, 274, 170, 5, ActiveColor);
    tft.fillRoundRect(22, 32, 270, 166, 5, BackgroundColor);
    tftPrint(ACENTER, textUI(34), 155, 98, ActiveColor, ActiveColorSmooth, 28);
    radio.TestAFEON();
  }
  afscreen = true;
  advancedRDS = false;
  rdsstatscreen = false;

  tft.fillScreen(BackgroundColor);
  tft.drawRect(0, 0, 320, 240, FrameColor);
  tft.drawLine(0, 30, 320, 30, FrameColor);
  tft.drawLine(0, 199, 320, 199, FrameColor);
  tft.drawLine(0, 218, 320, 218, FrameColor);
  tft.drawLine(30, 30, 30, 0, FrameColor);
  tft.drawLine(66, 30, 66, 0, FrameColor);
  tft.drawLine(105, 30, 105, 0, FrameColor);
  tft.drawLine(162, 30, 162, 0, FrameColor);
  tft.drawLine(248, 30, 248, 0, FrameColor);
  tftPrint(ALEFT, speechTr("kHz"), 205, 4, ActiveColor, ActiveColorSmooth, 28);
  tftPrint(ACENTER, textUI(33), 160, 222, ActiveColor, ActiveColorSmooth, 16);
  if (afpagenr == 1) {
    if (!radio.rds.hasAF) tftPrint(ALEFT, textUI(87), 6, 48, PrimaryColor, PrimaryColorSmooth, 16);
  } else if (afpagenr == 2) {
    if (!radio.rds.hasEON) tftPrint(ALEFT, textUI(88), 6, 48, PrimaryColor, PrimaryColorSmooth, 16);
  }
  RDSstatusold = !RDSstatusold;
  ShowFreq(0);
  Stereostatusold = false;
  haseonold = false;
  hasafold = false;
  BWreset = true;
  SStatusold = 2000;
  rssiold = 2000;
  batteryold = 6;
  batteryVold = 0;
  vPerold = 0;
  af_counterold = 254;
  afmethodBold = false;
  PIold = " ";
  PSold = " ";
  rds_clockold = "";
  dropout = false;
  rdsreset = true;
  xPos = 0;
  xPos2 = 0;
  xPos3 = 0;
  xPos4 = 0;
  xPos5 = 0;
  for (byte i = 0; i < 20; i++) {
    mappedfreqold[i] = 0;
    mappedfreqold2[i] = 0;
    mappedfreqold3[i] = 0;
    eonpsold[i] = "";
    eonptyold[i] = 254;
  }
  afcursor = 0;
  eonmapshown = false;
  AFCursorReset();                                                                              // Screen was cleared, so nothing is drawn
  EONRowsReset();
  ShowAFHome();
  for (byte i = 0; i < 20; i++) std::memset(eonpicodeold[i], '\0', sizeof(eonpicodeold[i]));

  if (afpagenr == 1 && radio.rds.hasDABAF && radio.rds.dabaffreq != 0) tftPrint(ARIGHT, "DAB: " + String(radio.rds.dabafchannel) + " (" + String(radio.rds.dabafeid) + ")", 236, 32, SecondaryColor, SecondaryColorSmooth, 16);

}

void MenuPageBackground() {
  switch (ThemeBase()) {
    case 7: tft.pushImage (0, 0, 320, 240, configurationbackground_wo); break;
    default: tft.pushImage (0, 0, 320, 240, configurationbackground); break;
  }
}

void MenuLineBackground(byte position, bool selected) {
  switch (ThemeBase()) {
    case 7: FullLineSprite.pushImage (-8, -(position + 2), 320, 240, configurationbackground_wo); break;
    default: FullLineSprite.pushImage (-8, -(position + 2), 320, 240, configurationbackground); break;
  }

  if (selected) {
    switch (ThemeBase()) {
      case 7: FullLineSprite.pushImage(0, 0, 304, 19, selector_wo); break;
      default: FullLineSprite.pushImage(0, 0, 304, 19, selector); break;
    }
  }
}

// Label of the "Show long PS" option: Off, On, or the long PS together with the PS (discussion #993)
static const char* LongPSLabel() {
  if (showlongps == 2) return "PS + LPS";
  return showlongps ? textUI(31) : textUI(30);
}

void ShowOneLine(byte position, byte item, bool selected) {
  SpeechCapture speechLine(selected);
  MenuLineBackground(position, selected);
  int setupLabel = SetupMenuLabel(menupage, item);
  if (setupLabel) {
    FullLineSprite.setTextDatum(TL_DATUM);
    FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
    SPK(FullLineSprite).drawString(FitSetupText(removeNewline(textUI(setupLabel)), 284 - FullLineSprite.textWidth(SetupMenuValue(menupage, item))), 6, 2);
    FullLineSprite.setTextDatum(TR_DATUM);
    FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
    SPK(FullLineSprite).drawString(SetupMenuValue(menupage, item), 298, 2);
    FullLineSprite.pushSprite(8, 2 + position);
    return;
  }
  switch (item) {
    case 0:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(177)), 152, 2);
          break;

        case AUDIOSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(20)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("dB", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((VolSet > 0 ? "+" : "") + String(VolSet, DEC), 258, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(39)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(textUI(0), 298, 2);
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(38)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (showrdserrors) {
            case 0: SPK(FullLineSprite).drawString(textUI(30), 298, 2); break;
            case 1: SPK(FullLineSprite).drawString(textUI(200), 298, 2); break;
            case 2: SPK(FullLineSprite).drawString(textUI(201), 298, 2); break;
          }
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(21)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("MHz", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(ConverterSet, DEC), 258, 2);
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(44)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((softmuteam ? textUI(31) : textUI(30)), 298, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(5)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((USBmode ? "RDS Spy" : "XDRGTK"), 298, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(212)), 6, 2);
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(269)), 6, 2);
          break;
      }
      break;

    case 1:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(178)), 152, 2);
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(107)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((touchrotating ? textUI(31) : textUI(30)), 298, 2);
          break;

        case AUDIOSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(45)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(AudioFeedbackText(), 298, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(29)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(ContrastSet, DEC), 258, 2);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("%", 298, 2);
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(356)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((eontaswitch ? textUI(31) : textUI(30)), 298, 2);
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(22)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("MHz", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(LowEdgeSet / 10 + ConverterSet, DEC) + "." + String(LowEdgeSet % 10, DEC), 258, 2);
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(64)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (amnb != 0) SPK(FullLineSprite).drawString(String(amnb, DEC), 258, 2);
          if (amnb != 0) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((amnb != 0 ? "%" : textUI(30)), 298, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(51) + (wifi && WiFi.status() == WL_CONNECTED ? " IP: " + String(WiFi.localIP().toString()) : "")), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((wifi ? textUI(31) : textUI(30)), 298, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(209)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(scanstart + 1, DEC), 298, 2);
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(264)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("MHz", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(memstartfreq / 10 + ConverterSet, DEC) + "." + String(memstartfreq % 10, DEC), 258, 2);
          break;
      }
      break;

    case 2:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(179)), 152, 2);
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(75)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (tot != 0) SPK(FullLineSprite).drawString(String(tot), 258, 2);
          if (tot != 0) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((tot != 0 ? textUI(80) : textUI(30)), 298, 2);
          break;

        case AUDIOSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(67)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((audiomode ? "MPX" : "Stereo"), 298, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(63)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((showmodulation ? textUI(31) : textUI(30)), 298, 2);
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(49)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          switch (radio.underscore) {
            case 0: SPK(FullLineSprite).drawString(textUI(30), 298, 2); break;
            case 1: SPK(FullLineSprite).drawString(textUI(50), 298, 2); break;
            case 2: SPK(FullLineSprite).drawString(textUI(31), 298, 2); break;
          }
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(23)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("MHz", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(HighEdgeSet / 10 + ConverterSet, DEC) + "." + String(HighEdgeSet % 10, DEC), 258, 2);
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(97)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("dB", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((AMLevelOffset > 0 ? "+" : "") + String(AMLevelOffset, DEC), 258, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(52)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(">", 298, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(210)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(scanstop + 1, DEC), 298, 2);
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(265)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("MHz", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(memstopfreq / 10 + ConverterSet, DEC) + "." + String(memstopfreq % 10, DEC), 258, 2);
          break;
      }
      break;

    case 3:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(180)), 152, 2);
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(62)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          DrawSquelchMode(FullLineSprite, 298, 2, TR_DATUM);
          break;

        case AUDIOSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(25)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (StereoLevel != 0) SPK(FullLineSprite).drawString(String(StereoLevel, DEC), 258, 2);
          if (StereoLevel != 0) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((StereoLevel != 0 ? "dBμV" : textUI(30)), 298, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(91)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (screensaverset) SPK(FullLineSprite).drawString(String(screensaverOptions[screensaverset], DEC), 258, 2);
          if (screensaverset) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((screensaverset ? textUI(92) : textUI(30)), 298, 2);
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(60)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((radio.rds.filter ? textUI(31) : textUI(30)), 298, 2);
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(24)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("dB", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((LevelOffset > 0 ? "+" : "") + String(LevelOffset, DEC), 258, 2);
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(59)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((showSWMIBand ? textUI(31) : textUI(30)), 298, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(58)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((wifi && WiFi.status() == WL_CONNECTED ? String(WiFi.localIP()[0]) + "." + String(WiFi.localIP()[1]) + "." + String(WiFi.localIP()[2]) + "." + String(subnetclient, DEC) : "-"), 298, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(211)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(92)), 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((scanhold == 0 ? "0.5" : String(scanhold, DEC)), 258, 2);
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(266)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(memstartpos + 1, DEC), 298, 2);
          break;
      }
      break;

    case 4:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(181)), 152, 2);
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(37)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("dBμV", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(fmagc, DEC), 258, 2);
          break;

        case AUDIOSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(26)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(HighCutLevel * 100, DEC), 258, 2);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("Hz", 298, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(74)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (poweroptions) {
            case LCD_OFF: SPK(FullLineSprite).drawString(textUI(76), 298, 2); break;
            case LCD_BRIGHTNESS_1_PERCENT: SPK(FullLineSprite).drawString(textUI(94), 298, 2); break;
            case LCD_BRIGHTNESS_A_QUARTER: SPK(FullLineSprite).drawString(textUI(95), 298, 2); break;
            case LCD_BRIGHTNESS_HALF: SPK(FullLineSprite).drawString(textUI(96), 298, 2); break;
          }
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(61)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((radio.rds.pierrors ? textUI(31) : textUI(30)), 298, 2);
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(28)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("dBμV", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(LowLevelSet, DEC), 258, 2);
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(185)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (amcodect != 0) SPK(FullLineSprite).drawString(String(amcodect, DEC), 258, 2);
          if (amcodect != 0) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((amcodect != 0 ? "%" : textUI(30)), 298, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(271)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(stationlistid, DEC), 298, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(216)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((scanmem ? textUI(218) : textUI(217)), 298, 2);
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(267)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(memstoppos + 1, DEC), 298, 2);
          break;
      }
      break;

    case 5:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(182)), 152, 2);
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(198)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("dBμV", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(amagc, DEC), 258, 2);
          break;

        case AUDIOSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(27)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (HighCutOffset != 0) SPK(FullLineSprite).drawString(String(HighCutOffset, DEC), 258, 2);
          if (HighCutOffset != 0) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((HighCutOffset != 0 ? "dBμV" : textUI(30)), 298, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(173)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (batteryoptions) {
            case BATTERY_NONE: SPK(FullLineSprite).drawString(textUI(30), 298, 2); break;
            case BATTERY_VALUE: SPK(FullLineSprite).drawString(textUI(174), 298, 2); break;
            case BATTERY_PERCENT: SPK(FullLineSprite).drawString(textUI(175), 298, 2); break;
          }
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(99)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (af) {
            case 0: SPK(FullLineSprite).drawString(textUI(30), 298, 2); break;
            case 1: SPK(FullLineSprite).drawString(String(textUI(31)) + " / REG " + String(textUI(31)), 298, 2); break;
            case 2: SPK(FullLineSprite).drawString(String(textUI(31)) + " / REG " + String(textUI(30)), 298, 2); break;
          }
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(43)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((softmutefm ? textUI(31) : textUI(30)), 298, 2);
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(187)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(amcodectcount, DEC), 298, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(205)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((XDRGTKMuteScreen ? textUI(31) : textUI(30)), 298, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(219)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          switch (scancancel) {
            case OFF: SPK(FullLineSprite).drawString(textUI(30), 298, 2); break;
            case CORRECTPI: SPK(FullLineSprite).drawString(textUI(220), 298, 2); break;
            case SIGNAL: SPK(FullLineSprite).drawString(textUI(221), 298, 2); break;
          }
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(268)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((mempionly ? textUI(31) : textUI(30)), 298, 2);
          break;
      }
      break;

    case 6:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(183)), 152, 2);
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(100)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (bandFM) {
            case FM_BAND_ALL: SPK(FullLineSprite).drawString(textUI(105) + String(",") + textUI(106), 298, 2); break;
            case FM_BAND_OIRT: SPK(FullLineSprite).drawString(textUI(106), 298, 2); break;
            case FM_BAND_FM: SPK(FullLineSprite).drawString(textUI(105), 298, 2); break;
            case FM_BAND_NONE: SPK(FullLineSprite).drawString(textUI(83), 298, 2); break;
          }
          break;

        case AUDIOSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(199)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (fmdeemphasis != DEEMPHASIS_NONE) SPK(FullLineSprite).drawString(String((fmdeemphasis == DEEMPHASIS_50 ? FM_DEEMPHASIS_50 : FM_DEEMPHASIS_75), DEC), 258, 2);
          if (fmdeemphasis != DEEMPHASIS_NONE) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((fmdeemphasis != DEEMPHASIS_NONE ? "μs" : textUI(30)), 298, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(98)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(unitString[unit], 298, 2);
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(176)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((radio.rds.rtbuffer ? textUI(30) : textUI(31)), 298, 2);
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(65)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (fmnb != 0) SPK(FullLineSprite).drawString(String(fmnb, DEC), 258, 2);
          if (fmnb != 0) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((fmnb != 0 ? "%" : textUI(30)), 298, 2);
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(36)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (amgain != 0) SPK(FullLineSprite).drawString(String(amgain, DEC), 258, 2);
          if (amgain != 0) FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((amgain != 0 ? "dB" : textUI(30)), 298, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(298)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(UTCoffsetText(NTPoffsetSeconds()), 298, 2);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("GMT", 292 - FullLineSprite.textWidth(UTCoffsetText(NTPoffsetSeconds())), 2);  // keeps clear of +12:45
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(222)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((scanmute ? textUI(31) : textUI(30)), 298, 2);
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(278)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (memdoublepi) {
            case MEMPI_OFF: SPK(FullLineSprite).drawString(textUI(30), 298, 2); break;
            case MEMPI_RANGE: SPK(FullLineSprite).drawString(textUI(279), 298, 2); break;
            default: SPK(FullLineSprite).drawString(textUI(280), 298, 2); break;
          }
          break;
      }
      break;

    case 7:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(213)), 152, 2);
          break;

        case AUDIOSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(355)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((pisquelch ? textUI(31) : textUI(30)), 298, 2);
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(101)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(AMBandText(), 298, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(262)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((showclock ? textUI(31) : textUI(30)), 298, 2);
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(215)), 6, 2);
          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((radio.rds.sortaf ? textUI(31) : textUI(30)), 298, 2);
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(90)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("kHz", 298, 2);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (fmdefaultstepsize) {
            case 0: SPK(FullLineSprite).drawString(String(FREQ_FM_STEP_50K * 10, DEC), 258, 2); break;
            case 1: SPK(FullLineSprite).drawString(String(FREQ_FM_STEP_100K * 10, DEC), 258, 2); break;
            case 2: SPK(FullLineSprite).drawString(String(FREQ_FM_STEP_200K * 10, DEC), 258, 2); break;
          }
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(169)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((lwmwstepsize ? "10" : "9"), 258, 2);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString("kHz", 298, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(297)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((autoDST ? textUI(31) : textUI(30)), 298, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(296)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((autolog ? textUI(31) : textUI(30)), 298, 2);
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(82)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(fmscansens), 298, 2);
          break;
      }
      break;

    case 8:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(270)), 152, 2);
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(224)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          switch (longbandpress) {
            case STANDBY: SPK(FullLineSprite).drawString(textUI(225), 298, 2); break;
            case SCREENOFF: SPK(FullLineSprite).drawString(textUI(226), 298, 2); break;
            default: SPK(FullLineSprite).drawString(textUI(227), 298, 2); break;
          }
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(77)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(ThemeName(CurrentTheme), 298, 2);
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(203)), 6, 2);
          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (radio.rds.fastps) {
            case 0: SPK(FullLineSprite).drawString(textUI(30), 298, 2); break;
            case 1: SPK(FullLineSprite).drawString(textUI(260), 298, 2); break;
            case 2: SPK(FullLineSprite).drawString(textUI(261), 298, 2); break;
          }
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(206)), 6, 2);
          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((fmsi ? textUI(31) : textUI(30)), 298, 2);
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(82)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(amscansens), 298, 2);
          break;

        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(93)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((clockampm ? "12" : "24"), 298, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(281)), 6, 2);
          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((scanholdonsignal ? textUI(31) : textUI(30)), 298, 2);
          break;

        case AUTOMEM:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(276)), 6, 2);
          break;
      }
      break;

    case 9:
      switch (menupage) {
        case INDEX:
          FullLineSprite.setTextDatum(TC_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
#ifdef TEF_SPEECH
          SPK(FullLineSprite).drawString(textUI(1032), 152, 2);                              // "Screen reader" in place of the games
#else
          FullLineSprite.drawString(removeNewline(textUI(386)), 152, 2);
#endif
          break;

        case MAINSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(46)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          switch (radio.rds.region) {
            case 0: SPK(FullLineSprite).drawString(textUI(47), 298, 2); break;
            case 1: SPK(FullLineSprite).drawString(String(textUI(48)) + " DB", 298, 2); break;
            case 2: SPK(FullLineSprite).drawString(textUI(48), 298, 2); break;
            case 3: SPK(FullLineSprite).drawString(textUI(300), 298, 2); break;
          }
          break;

        case AMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(352)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(EibiSeason(), 298, 2);
          break;

        case DISPLAYSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(85)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(FreqFont[freqfont], 298, 2);
          break;

        case RDSSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(263)), 6, 2);
          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(LongPSLabel(), 298, 2);
          break;

        case FMSETTINGS:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(82)), 6, 2);

          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString(String(fmscansens), 298, 2);
          break;


        case CONNECTIVITY:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(41)), 6, 2);

          char PICT[5];
          sprintf(PICT, "%04X", radio.rds.PICTlock);
          FullLineSprite.setTextDatum(TR_DATUM);
          FullLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(FullLineSprite).drawString((radio.rds.PICTlock == 0 ? textUI(30) : textUI(31)), 298, 2);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString((radio.rds.PICTlock != 0 ? String(PICT) : ""), 258, 2);
          break;

        case DXMODE:
          FullLineSprite.setTextDatum(TL_DATUM);
          FullLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(FullLineSprite).drawString(removeNewline(textUI(292)), 6, 2);
          break;
      }
      break;
  }
  FullLineSprite.pushSprite(8, 2 + position);
}

void MenuButtonBackground() {
  switch (ThemeBase()) {
    case 7: PSSprite.pushImage (0, 0, 150, 32, touchselback_wo); break;
    default: PSSprite.pushImage (0, 0, 150, 32, touchselback); break;
  }
}

// Two columns of five buttons, of six on a page with more than ten items
void MenuButtonPlace(byte item, int &x, int &y) {
  const byte rows = items[menupage] > 10 ? 6 : 5;
  x = item < rows ? 8 : 163;
  y = 38 + item % rows * (rows == 6 ? 33 : 40);
}

void ShowOneButton(byte item, bool selected) {
  SpeechCapture speechButton(selected);
  MenuButtonBackground();

  int setupLabel = SetupMenuLabel(menupage, item);
  if (setupLabel) {
    PSSprite.setTextDatum(TC_DATUM);
    PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
    SPK(PSSprite).drawString(shortLine(removeNewline(textUI(setupLabel))), 75, 1);
    PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
    SPK(PSSprite).drawString(shortLine(SetupMenuValue(menupage, item)), 75, 15);
  } else
  switch (item) {
    case 0:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(177))), 75, 8);
          break;

        case AUDIOSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(20))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("dB", 77, 15);
          PSSprite.setTextDatum(TR_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((VolSet > 0 ? "+" : "") + String(VolSet, DEC), 73, 15);
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(39))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(textUI(0), 75, 15);
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(38))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (showrdserrors) {
            case 0: SPK(PSSprite).drawString(textUI(30), 75, 15); break;
            case 1: SPK(PSSprite).drawString(textUI(200), 75, 15); break;
            case 2: SPK(PSSprite).drawString(textUI(201), 75, 15); break;
          }
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(21))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("MHz", 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString(String(ConverterSet, DEC), 73, 15);
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(44))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((softmuteam ? textUI(31) : textUI(30)), 75, 15);
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(5))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((USBmode ? "RDS Spy" : "XDRGTK"), 75, 15);
          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(212))), 75, 8);
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(269))), 75, 8);
          break;
      }
      break;
    case 1:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(178))), 75, 8);
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(107))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((touchrotating ? textUI(31) : textUI(30)), 75, 15);
          break;

        case AUDIOSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(45))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(AudioFeedbackText(), 75, 15);
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(29))), 75, 1);

          PSSprite.setTextDatum(TR_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(ContrastSet, DEC), 73, 15);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          PSSprite.setTextDatum(TL_DATUM);
          SPK(PSSprite).drawString("%", 77, 15);
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(356))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((eontaswitch ? textUI(31) : textUI(30)), 75, 15);
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(22))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("MHz", 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString(String(LowEdgeSet / 10 + ConverterSet, DEC) + "." + String(LowEdgeSet % 10, DEC), 73, 15);
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(64))), 75, 1);

          if (amnb == 0) {
            PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(PSSprite).drawString(String(amnb, DEC), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString("%", 77, 15);
          }
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(wifi && WiFi.status() == WL_CONNECTED ? " IP: " + String(WiFi.localIP().toString()) : textUI(51))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((wifi ? textUI(31) : textUI(30)), 75, 15);
          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(209))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(scanstart + 1, DEC), 75, 15);
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(264))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("MHz", 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString(String(memstartfreq / 10 + ConverterSet, DEC) + "." + String(memstartfreq % 10, DEC), 73, 15);
          break;
      }
      break;

    case 2:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(179))), 75, 8);
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(75))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (tot == 0) {
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String(tot), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString(textUI(80), 77, 15);
          }
          break;

        case AUDIOSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(67))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((audiomode ? "MPX" : "Stereo"), 75, 15);
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(63))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((showmodulation ? textUI(31) : textUI(30)), 75, 15);
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(49))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          switch (radio.underscore) {
            case 0: SPK(PSSprite).drawString(textUI(30), 75, 15); break;
            case 1: SPK(PSSprite).drawString(textUI(50), 75, 15); break;
            case 2: SPK(PSSprite).drawString(textUI(31), 75, 15); break;
          }
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(23))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("MHz", 77, 15);
          PSSprite.setTextDatum(TR_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(HighEdgeSet / 10 + ConverterSet, DEC) + "." + String(HighEdgeSet % 10, DEC), 73, 15);
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(97))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("dB", 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString((AMLevelOffset > 0 ? "+" : "") + String(AMLevelOffset, DEC), 73, 15);
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(52))), 75, 8);

          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(210))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(scanstop + 1, DEC), 75, 15);
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(265))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("MHz", 77, 15);
          PSSprite.setTextDatum(TR_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(memstopfreq / 10 + ConverterSet, DEC) + "." + String(memstopfreq % 10, DEC), 73, 15);
          break;
      }
      break;

    case 3:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(180))), 75, 8);
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(62))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          DrawSquelchMode(PSSprite, 75, 15, TC_DATUM);
          break;

        case AUDIOSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(25))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (StereoLevel == 0) {
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String(StereoLevel, DEC), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString("dBμV", 77, 15);
          }
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(91))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (!screensaverset) {
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String(screensaverOptions[screensaverset], DEC), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString(textUI(92), 77, 15);
          }
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(60))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((radio.rds.filter ? textUI(31) : textUI(30)), 75, 15);
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(24))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("dB", 77, 15);
          PSSprite.setTextDatum(TR_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((LevelOffset > 0 ? "+" : "") + String(LevelOffset, DEC), 73, 15);
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(59))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((showSWMIBand ? textUI(31) : textUI(30)), 75, 15);
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(58))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((wifi && WiFi.status() == WL_CONNECTED ? String(WiFi.localIP()[0]) + "." + String(WiFi.localIP()[1]) + "." + String(WiFi.localIP()[2]) + "." + String(subnetclient, DEC) : "-"), 75, 15);
          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(211))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(removeNewline(textUI(92)), 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString((scanhold == 0 ? "0.5" : String(scanhold, DEC)), 73, 15);
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(266))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(memstartpos + 1, DEC), 75, 15);
          break;
      }
      break;

    case 4:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(181))), 75, 8);
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(37))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("dBμV", 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString(String(fmagc, DEC), 73, 15);
          break;

        case AUDIOSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(26))), 75, 1);

          PSSprite.setTextDatum(TR_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(HighCutLevel * 100, DEC), 73, 15);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          PSSprite.setTextDatum(TL_DATUM);
          SPK(PSSprite).drawString("Hz", 77, 15);
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(74))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (poweroptions) {
            case LCD_OFF: SPK(PSSprite).drawString(textUI(76), 75, 15); break;
            case LCD_BRIGHTNESS_1_PERCENT: SPK(PSSprite).drawString(textUI(94), 75, 15); break;
            case LCD_BRIGHTNESS_A_QUARTER: SPK(PSSprite).drawString(textUI(95), 75, 15); break;
            case LCD_BRIGHTNESS_HALF: SPK(PSSprite).drawString(textUI(96), 75, 15); break;
          }
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(61))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((radio.rds.pierrors ? textUI(31) : textUI(30)), 75, 15);
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(28))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("dBμV", 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString(String(LowLevelSet, DEC), 73, 15);
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(185))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (amcodect == 0) {
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String(amcodect, DEC), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString("%", 77, 15);
          }
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(271))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(stationlistid, DEC), 75, 15);
          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(216))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((scanmem ? textUI(218) : textUI(217)), 75, 15);
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(267))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(memstoppos + 1, DEC), 75, 15);
          break;
      }
      break;

    case 5:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(182))), 75, 8);
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(198))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("dBμV", 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString(String(amagc, DEC), 73, 15);
          break;

        case AUDIOSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(27))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (HighCutOffset == 0) {
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String(HighCutOffset, DEC), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString("dBμV", 77, 15);
          }
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(173))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (batteryoptions) {
            case BATTERY_NONE: SPK(PSSprite).drawString(textUI(30), 75, 15); break;
            case BATTERY_VALUE: SPK(PSSprite).drawString(textUI(174), 75, 15); break;
            case BATTERY_PERCENT: SPK(PSSprite).drawString(textUI(175), 75, 15); break;
          }
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(99))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (af) {
            case 0: SPK(PSSprite).drawString(textUI(30), 75, 15); break;
            case 1: SPK(PSSprite).drawString(String(textUI(31)) + " / REG " + String(textUI(31)), 75, 15); break;
            case 2: SPK(PSSprite).drawString(String(textUI(31)) + " / REG " + String(textUI(30)), 75, 15); break;
          }
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(43))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((softmutefm ? textUI(31) : textUI(30)), 75, 15);
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(187))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(amcodectcount, DEC), 75, 15);
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(205))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((XDRGTKMuteScreen ? textUI(31) : textUI(30)), 75, 15);
          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(219))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          switch (scancancel) {
            case OFF: SPK(PSSprite).drawString(textUI(30), 75, 15); break;
            case CORRECTPI: SPK(PSSprite).drawString(textUI(220), 75, 15); break;
            case SIGNAL: SPK(PSSprite).drawString(textUI(221), 75, 15); break;
          }
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(268))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((mempionly ? textUI(31) : textUI(30)), 75, 15);
          break;
      }
      break;

    case 6:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(183))), 75, 8);
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(100))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (bandFM) {
            case FM_BAND_ALL: SPK(PSSprite).drawString(textUI(105) + String(",") + textUI(106), 75, 15); break;
            case FM_BAND_OIRT: SPK(PSSprite).drawString(textUI(106), 75, 15); break;
            case FM_BAND_FM: SPK(PSSprite).drawString(textUI(105), 75, 15); break;
            case FM_BAND_NONE: SPK(PSSprite).drawString(textUI(83), 75, 15); break;
          }
          break;

        case AUDIOSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(199))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (fmdeemphasis == DEEMPHASIS_NONE) {
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String((fmdeemphasis == DEEMPHASIS_50 ? FM_DEEMPHASIS_50 : FM_DEEMPHASIS_75), DEC), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString("μs", 77, 15);
          }
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(98))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(unitString[unit], 75, 15);
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(176))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((radio.rds.rtbuffer ? textUI(30) : textUI(31)), 75, 15);
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(65))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (fmnb == 0) {
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String(fmnb, DEC), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString("%", 77, 15);
          }
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(36))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          if (amgain == 0) {
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String(amgain, DEC), 73, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TL_DATUM);
            SPK(PSSprite).drawString("dB", 77, 15);
          }
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(298))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(UTCoffsetText(NTPoffsetSeconds()), 77, 15);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);
          SPK(PSSprite).drawString("GMT", 73, 15);
          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(222))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((scanmute ? textUI(31) : textUI(30)), 75, 15);
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(278))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (memdoublepi) {
            case MEMPI_OFF: SPK(PSSprite).drawString(textUI(30), 75, 15); break;
            case MEMPI_RANGE: SPK(PSSprite).drawString(textUI(279), 75, 15); break;
            default: SPK(PSSprite).drawString(textUI(280), 75, 15); break;
          }
          break;
      }
      break;

    case 7:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(213))), 75, 8);
          break;

        case AUDIOSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(355))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((pisquelch ? textUI(31) : textUI(30)), 75, 15);
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(101))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(AMBandText(), 75, 15);
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(262))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((showclock ? textUI(31) : textUI(30)), 75, 15);
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(215))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((radio.rds.sortaf ? textUI(31) : textUI(30)), 75, 15);
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(90))), 75, 1);

          PSSprite.setTextDatum(TL_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString("kHz", 77, 15);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          PSSprite.setTextDatum(TR_DATUM);

          switch (fmdefaultstepsize) {
            case 0: SPK(PSSprite).drawString(String(FREQ_FM_STEP_50K * 10, DEC), 73, 15); break;
            case 1: SPK(PSSprite).drawString(String(FREQ_FM_STEP_100K * 10, DEC), 73, 15); break;
            case 2: SPK(PSSprite).drawString(String(FREQ_FM_STEP_200K * 10, DEC), 73, 15); break;
          }
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(169))), 75, 1);

          PSSprite.setTextDatum(TR_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((lwmwstepsize ? "10" : "9"), 73, 15);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          PSSprite.setTextDatum(TL_DATUM);
          SPK(PSSprite).drawString("kHz", 77, 15);
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(297))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((autoDST ? textUI(31) : textUI(30)), 75, 15);
          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(296))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((autolog ? textUI(31) : textUI(30)), 75, 15);
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(82))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(fmscansens), 75, 15);
          break;
      }
      break;

    case 8:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(270))), 75, 8);
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(224))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          switch (longbandpress) {
            case STANDBY: SPK(PSSprite).drawString(textUI(225), 75, 15); break;
            case SCREENOFF: SPK(PSSprite).drawString(textUI(226), 75, 15); break;
            default: SPK(PSSprite).drawString(textUI(227), 75, 15); break;
          }
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(77))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(ThemeName(CurrentTheme), 75, 15);
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(203))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

          switch (radio.rds.fastps) {
            case 0: SPK(PSSprite).drawString(textUI(30), 75, 15); break;
            case 1: SPK(PSSprite).drawString(textUI(260), 75, 15); break;
            case 2: SPK(PSSprite).drawString(textUI(261), 75, 15); break;
          }
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(206))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((fmsi ? textUI(31) : textUI(30)), 75, 15);
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(82))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(amscansens), 75, 15);
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(93))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((clockampm ? "12" : "24"), 75, 15);
          break;

        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(281))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString((scanholdonsignal ? textUI(31) : textUI(30)), 75, 15);
          break;

        case AUTOMEM:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(276))), 75, 8);
          break;
      }
      break;

    case 9:
      switch (menupage) {
        case INDEX:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
#ifdef TEF_SPEECH
          SPK(PSSprite).drawString(shortLine(textUI(1032)), 75, 8);                          // "Screen reader" in place of the games
#else
          PSSprite.drawString(shortLine(removeNewline(textUI(386))), 75, 8);
#endif
          break;

        case MAINSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(46))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          switch (radio.rds.region) {
            case 0: SPK(PSSprite).drawString(textUI(47), 75, 15); break;
            case 1: SPK(PSSprite).drawString(String(textUI(48)) + " DB", 75, 15); break;
            case 2: SPK(PSSprite).drawString(textUI(48), 75, 15); break;
            case 3: SPK(PSSprite).drawString(textUI(300), 75, 15); break;
          }
          break;

        case AMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(352))), 75, 1);

          PSSprite.setTextDatum(TR_DATUM);
          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(EibiSeason(), 73, 15);
          break;

        case DISPLAYSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(85))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(FreqFont[freqfont], 75, 15);
          break;

        case RDSSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(263))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(LongPSLabel(), 75, 15);
          break;

        case FMSETTINGS:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(82))), 75, 1);

          PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
          SPK(PSSprite).drawString(String(fmscansens), 75, 15);
          break;

        case CONNECTIVITY:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(41))), 75, 1);


          if (radio.rds.PICTlock == 0) {
            PSSprite.setTextDatum(TC_DATUM);
            SPK(PSSprite).drawString(textUI(30), 75, 15);
          } else {
            char PICT[5];
            sprintf(PICT, "%04X", radio.rds.PICTlock);

            PSSprite.setTextDatum(TL_DATUM);
            PSSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(PSSprite).drawString(textUI(31), 77, 15);
            PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            PSSprite.setTextDatum(TR_DATUM);
            SPK(PSSprite).drawString(String(PICT), 73, 15);
          }
          break;


        case DXMODE:
          PSSprite.setTextDatum(TC_DATUM);
          PSSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
          SPK(PSSprite).drawString(shortLine(removeNewline(textUI(292))), 75, 8);
          break;
      }
      break;
  }
  int x, y;
  MenuButtonPlace(item, x, y);
  PSSprite.pushSprite(x, y);
  if (selected) {
    tft.drawRect(x, y, 150, 32, PrimaryColor);
    tft.drawRect(x + 1, y + 1, 148, 30, PrimaryColor);
  }
}

void BuildBWSelector() {
  BWsettemp = BWPosition(BWset);
  switch (ThemeBase()) {
    case 7: tft.pushImage (0, 0, 320, 240, configurationbackground_wo); break;
    default: tft.pushImage (0, 0, 320, 240, configurationbackground); break;
  }
  tftPrint(ACENTER, textUI(285), 160, 6, PrimaryColor, PrimaryColorSmooth, 16);
  showBWSelector();
}

void showBWSelector() {
  for (byte sel = 1; sel <= BWSelectorOK(); sel++) if (BWSlotUsed(sel)) drawBWButton(sel, false);
}

void BuildFreqKeypad() {
  switch (ThemeBase()) {
    case 7: tft.pushImage(0, 0, 320, 240, configurationbackground_wo); break;
    default: tft.pushImage(0, 0, 320, 240, configurationbackground); break;
  }
  tftPrint(ACENTER, textUI(327), 160, 6, PrimaryColor, PrimaryColorSmooth, 16);
  showFreqKeypad();
}

// Band validity for the digits entered so far; also returns the frequency the
// selected band would tune to (0 = none).
static int FreqInputMatches(bool validBands[FREQ_INPUT_BANDS]) {
  byte matches[FREQ_INPUT_BANDS];
  int freqs[FREQ_INPUT_BANDS];
  byte count = FindBandMatches(freq_in, matches, freqs);
  int normalized = 0;
  for (byte i = 0; i < FREQ_INPUT_BANDS; i++) {
    validBands[i] = !freq_in;
    for (byte j = 0; j < count; j++) if (matches[j] == freqInputBands[i]) validBands[i] = true;
  }
  for (byte j = 0; j < count; j++) if (matches[j] == freqInputBand) normalized = freqs[j];
  return normalized;
}

static void drawFreqInputBand(byte i, bool valid) {
  if (!FreqInputControlVisible(i)) return;
  const FreqInputRect bounds = FreqInputBounds(i);
  bool selected = freqInputBand == freqInputBands[i];
  tft.fillRect(bounds.x, bounds.y, bounds.w, bounds.h, selected ? FrameColor : BackgroundColor);
  tft.drawRect(bounds.x, bounds.y, bounds.w, bounds.h, freqKeyFocus == i ? PrimaryColor : GreyoutColor);
  if (selected) tft.fillRect(bounds.x + bounds.w / 2 - 14, 91, 28, 2, PrimaryColor);
  tftPrint(ACENTER, freqInputBandNames[i], bounds.x + bounds.w / 2, 73,
           valid ? ActiveColor : GreyoutColor, selected ? FrameColor : BackgroundColor, 16);
}

static void drawFreqInputKey(byte key) {
  if (!FreqInputControlVisible(key + FREQ_INPUT_BANDS)) return;
  const FreqInputRect bounds = FreqInputBounds(key + FREQ_INPUT_BANDS);
  const int x = bounds.x + 2, y = bounds.y + 2;
  tft.fillRect(bounds.x, bounds.y, bounds.w, bounds.h, BackgroundColor);
  tft.drawRect(bounds.x, bounds.y, bounds.w, bounds.h,
               freqKeyFocus == key + FREQ_INPUT_BANDS ? PrimaryColor : GreyoutColor);
  tft.pushImage(x, y, 70, 30, ThemeBase() == 7 ? bwselector_wo : bwselector);
  if (key == 14) {
    // Draw <- on one centerline; font glyph baselines differ between languages.
    tft.fillRect(x + 25, y + 14, 23, 2, ActiveColor);
    for (int d = 0; d < 8; ++d) {
      tft.fillRect(x + 25 + d, y + 14 - d, 2, 2, ActiveColor);
      tft.fillRect(x + 25 + d, y + 14 + d, 2, 2, ActiveColor);
    }
  } else {
    tftPrint(ACENTER, freqInputKeys[key], x + 35, y + 5, ActiveColor, ActiveColorSmooth, 16);
  }
}

// One control only: used when the rotary focus moves, so the rest stays untouched.
void drawFreqInputControl(byte focus) {
  if (focus < FREQ_INPUT_BANDS) {
    bool valid[FREQ_INPUT_BANDS];
    FreqInputMatches(valid);
    drawFreqInputBand(focus, valid[focus]);
  } else {
    drawFreqInputKey(focus - FREQ_INPUT_BANDS);
  }
}

// Preview line and band row: everything that depends on the digits or the band.
void showFreqInputStatus() {
  bool valid[FREQ_INPUT_BANDS];
  int normalized = FreqInputMatches(valid);
  tft.fillRect(4, 30, 312, 34, BackgroundColor);
  String preview = String(freq_in);
  if (normalized) {
    preview += " > ";
    if (freqInputBand < BAND_GAP) preview += String(normalized / 100.0, 2) + " MHz";
    else if (freqInputBand == BAND_AIR) preview += AirFrequencyText(normalized) + " MHz";
    else preview += String(normalized) + " kHz";
  }
  tftPrint(ACENTER, preview, 160, 39,
           normalized || !freq_in ? PrimaryColor : SignificantColor,
           PrimaryColorSmooth, 16);
  for (byte i = 0; i < FREQ_INPUT_BANDS; i++) drawFreqInputBand(i, valid[i]);
}

void showFreqKeypad() {
  showFreqInputStatus();
  for (byte key = 0; key < 16; key++) drawFreqInputKey(key);
}

void BuildFreqBandPicker() {
  switch (ThemeBase()) {
    case 7: tft.pushImage (0, 0, 320, 240, configurationbackground_wo); break;
    default: tft.pushImage (0, 0, 320, 240, configurationbackground); break;
  }
  tftPrint(ACENTER, textUI(327), 160, 6, PrimaryColor, PrimaryColorSmooth, 16);
  showFreqBandPicker();
}

// Row positions of the frequency band picker, shared by the drawing here and the hit test in touch.cpp.
// The rows are centred above the hint line; the spacing is tightened when they do not fit.
void FreqBandPickerLayout(int &startY, int &pitch) {
  const int span = FREQPICKER_HINT_Y - FREQPICKER_TOP;
  pitch = FREQPICKER_ROW_H + 8;
  int totalHeight = freqPickerCount * pitch - (pitch - FREQPICKER_ROW_H);
  if (totalHeight > span) {
    pitch = FREQPICKER_ROW_H + 2;
    totalHeight = freqPickerCount * pitch - (pitch - FREQPICKER_ROW_H);
  }
  startY = FREQPICKER_TOP + (span - totalHeight) / 2;
  if (startY < FREQPICKER_TOP) startY = FREQPICKER_TOP;
}

void showFreqBandPicker() {
  int startY, pitch;
  FreqBandPickerLayout(startY, pitch);

  for (byte i = 0; i < freqPickerCount; i++) {
    int y = startY + i * pitch;
    tft.drawRect(10, y, 300, FREQPICKER_ROW_H, (i == freqPickerSel) ? PrimaryColor : GreyoutColor);

    String label;
    int f = freqPickerFreqs[i];
    switch (freqPickerBands[i]) {
      case BAND_FM:   label = "FM " + String(f / 100) + "." + (f % 100 < 10 ? "0" : "") + String(f % 100) + " MHz"; break;
      case BAND_OIRT: label = "OIRT " + String(f / 100) + "." + (f % 100 < 10 ? "0" : "") + String(f % 100) + " MHz"; break;
      case BAND_LW:   label = "LW " + String(f) + " kHz"; break;
      case BAND_MW:   label = "MW " + String(f) + " kHz"; break;
      case BAND_SW:   label = "SW " + String(f) + " kHz"; break;
      case BAND_AIR:  label = "VHF " + AirFrequencyText(f) + " MHz"; break;
    }
    bool selected = (i == freqPickerSel);
    SpeechCapture pickerspeak(selected && speechEnabled());
    tftPrint(ACENTER, label, 160, y + 8, selected ? PrimaryColor : ActiveColor, selected ? PrimaryColorSmooth : ActiveColorSmooth, 16);
  }

  // How to get out: without a touch screen nothing here can be tapped
  tftPrint(ACENTER, textUI(184), 160, FREQPICKER_HINT_Y, SecondaryColor, SecondaryColorSmooth, 16);
}

static byte DeviceItemCount();

// The choices behind AM_BAND_NONE need the air band
static byte AMBandChoices() {
  return AirBandAvailable() ? AM_BAND_CNT : AM_BAND_NONE + 1;
}

void BuildMenu() {
  SpeechCapture speechMenu(true);
  items[DEVICESETTINGS] = DeviceItemCount();                                                   // Touch rows only on a touch model, SPI speed only where supported
  advancedRDS = false;
  BWtune = false;

  MenuPageBackground();

  if (!submenu) {
    tftPrint(ACENTER, textUI(32), 160, 6, PrimaryColor, PrimaryColorSmooth, 16);
  } else {
    const int left = hardwaremodel == PORTABLE_TOUCH_ILI9341 ? 20 : 8;
    const char* title = textUI(SetupMenuTitle(menupage));
    const char* back = textUI(184);
    // FullLineSprite uses the same 16 px font as the header.
    if (IsSetupPage(menupage) && FullLineSprite.textWidth(back) + FullLineSprite.textWidth(title) > 312 - left - 8) {
      back = textUI(333);
    }
    tftPrint(ALEFT, back, left, 6, PrimaryColor, PrimaryColorSmooth, 16);
    tftPrint(ARIGHT, title, 312, 6, ActiveColor, ActiveColorSmooth, 16);
  }

  if (hardwaremodel == PORTABLE_TOUCH_ILI9341) {
    tft.fillRoundRect(4, 4, 15, 20, 3, FrameColor);
    tft.drawRoundRect(4, 4, 15, 20, 3, ActiveColor);
    tft.fillTriangle(12, 8, 8, 14, 12, 20, (ThemeBase() == 7 ? White : ActiveColor));

    for (byte i = 0; i < items[menupage]; i++) ShowOneButton(i, false);
  } else {
    for (byte i = 0; i < 10; i++) ShowOneLine(ITEM1 + i * ITEM_GAP, i, i == menuitem);
  }

  analogWrite(SMETERPIN, 0);
}

void BuildAdvancedRDS() {
  afscreen = false;
  rdsstatscreen = false;
  afpage = false;
  afpagenr = 1;
  advancedRDS = true;

  tft.fillScreen(BackgroundColor);
  tft.drawRect(0, 0, 320, 240, FrameColor);
  tft.drawLine(0, 30, 320, 30, FrameColor);
  tft.drawLine(0, 68, 320, 68, FrameColor);
  tft.drawLine(0, 104, 320, 104, FrameColor);
  tft.drawLine(0, 126, 320, 126, FrameColor);
  tft.drawLine(0, 140, 210, 140, FrameColor);
  tft.drawLine(0, 166, 210, 166, FrameColor);
  tft.drawLine(0, 193, 210, 193, FrameColor);
  tft.drawLine(0, 217, 210, 217, FrameColor);
  tft.drawLine(30, 30, 30, 0, FrameColor);
  tft.drawLine(66, 30, 66, 0, FrameColor);
  tft.drawLine(105, 30, 105, 0, FrameColor);
  tft.drawLine(162, 30, 162, 0, FrameColor);
  tft.drawLine(210, 30, 210, 240, FrameColor);
  tft.drawLine(210, 191, 320, 191, FrameColor);
  tft.drawLine(248, 30, 248, 0, FrameColor);

  tftPrint(ALEFT, speechTr("ERRORS"), 3, 34, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ARIGHT, speechTr("MHz"), 310, 35, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ARIGHT, unitString[unit], 310, 51, ActiveColor, ActiveColorSmooth, 16);
  if (radio.rds.region == 0) {
    tftPrint(ALEFT, speechTr("PI"), 216, 81, ActiveColor, ActiveColorSmooth, 16);
  } else {
    tftPrint(ALEFT, speechTr("PI:"), 216, 72, ActiveColor, ActiveColorSmooth, 16);
    tftPrint(ALEFT, speechTr("ID:"), 216, 89, ActiveColor, ActiveColorSmooth, 16);
  }
  tftPrint(ALEFT, speechTr("PS"), 3, 81, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("PTY"), 3, 109, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("RT+"), 3, 147, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("AF"), 3, 199, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("EON"), 3, 174, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("RT"), 3, 222, ActiveColor, ActiveColorSmooth, 16);

  tftPrint(ALEFT, speechTr("A:"), 66, 34, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("B:"), 104, 34, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("C:"), 142, 34, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("D:"), 180, 34, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("ECC"), 214, 193, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("LIC"), 214, 208, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("PIN"), 214, 223, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ARIGHT, speechTr("Dynamic PTY"), 300, 130, ActiveColor, ActiveColorSmooth, 16);
  #ifdef DEEPELEC_DP_66X
    tftPrint(ARIGHT, speechTr("Art. head"), 300, 145, ActiveColor, ActiveColorSmooth, 16);
  #else
    tftPrint(ARIGHT, speechTr("Artificial head"), 300, 145, ActiveColor, ActiveColorSmooth, 16);
  #endif
  tftPrint(ARIGHT, speechTr("Compressed"), 300, 160, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ARIGHT, speechTr("Has stereo"), 300, 175, ActiveColor, ActiveColorSmooth, 16);

  tft.fillCircle(86, 41, 5, SignificantColor);
  tft.fillCircle(124, 41, 5, SignificantColor);
  tft.fillCircle(162, 41, 5, SignificantColor);
  tft.fillCircle(200, 41, 5, SignificantColor);

  tft.fillCircle(310, 137, 5, SignificantColor);
  tft.fillCircle(310, 153, 5, SignificantColor);
  tft.fillCircle(310, 168, 5, SignificantColor);
  tft.fillCircle(310, 183, 5, SignificantColor);

  for (int i = 0; i < 33; i++) tft.fillCircle((6 * i) + 10, 133, 2, GreyoutColor);

  tftPrint(ALEFT, speechTr("kHz"), 205, 4, ActiveColor, ActiveColorSmooth, 28);

  drawIcon(68, 5, RDSLogo, 35, 22, GreyoutColor);
  drawIcon(249, 4, Speaker, 28, 24, GreyoutColor);

  if (!StereoToggle) {
    drawIcon(38, 5, Mono, 22, 22, SecondaryColor);
  } else {
    drawIcon(32, 5, Stereo, 32, 22, GreyoutColor);
  }

  tftPrint(ALEFT, speechTr("TP"), 2, 51, GreyoutColor, BackgroundColor, 16);
  tftPrint(ALEFT, speechTr("TA"), 24, 51, GreyoutColor, BackgroundColor, 16);
  tftPrint(ALEFT, speechTr("AF"), 50, 51, GreyoutColor, BackgroundColor, 16);
  tftPrint(ALEFT, speechTr("-B"), 68, 51, GreyoutColor, BackgroundColor, 16);
  tftPrint(ALEFT, speechTr("TMC"), 88, 51, GreyoutColor, BackgroundColor, 16);
  tftPrint(ALEFT, speechTr("RT+"), 123, 51, GreyoutColor, BackgroundColor, 16);
  if (eontaactive) tftPrint(ALEFT, speechTr("EON"), 153, 51, ActiveColor, ActiveColorSmooth, 16); else tftPrint(ALEFT, speechTr("EON"), 153, 51, GreyoutColor, BackgroundColor, 16);
  tftPrint(ALEFT, speechTr("S"), 185, 51, GreyoutColor, BackgroundColor, 16);
  tftPrint(ALEFT, speechTr("M"), 196, 51, GreyoutColor, BackgroundColor, 16);

  RDSstatusold = !RDSstatusold;
  ShowFreq(0);
  Stereostatusold = false;
  SStatusold = 2000;
  SStatus = 100;
  rssiold = 2000;
  rdsblockold = 33;
  batteryold = 6;
  batteryVold = 0;
  vPerold = 0;
  ECCold = 253;
  strcpy(programTypePrevious, "");
  ptynold = " ";
  PIold = " ";
  PSold = " ";
  stationIDold = " ";
  stationStateold = " ";
  MSold = 0;
  licold = 254;
  af_counterold = 254;
  TAold = false;
  TPold = false;
  hastmcold = false;
  dynamicPTYold = false;
  artheadold = false;
  compressedold = false;
  rdsstereoold = false;
  hasafold = false;
  haseonold = false;
  BWreset = true;
  pinstringold = "";
  hasrtplusold = false;
  afmethodBold = false;
  rds_clockold = "";
  dropout = false;
  rdsreset = true;
  ShowMemoryPos();
  xPos = 0;
  xPos2 = 0;
  xPos3 = 0;
  xPos4 = 0;
  xPos5 = 0;
}

// The scale of the modulation meter: the peak deviation on FM, 0 - 100 kHz, the modulation on AM, 0 - 120 %
void DrawModScale(bool active) {
  uint16_t color = active ? ActiveColor : GreyoutColor, smooth = active ? ActiveColorSmooth : BackgroundColor;
  tft.fillRect(16, 141, 178, 19, BackgroundColor);
  tft.drawLine(16, 143, 189, 143, color);
  tft.fillRect(1, 127, 13, 17, BackgroundColor);                                                 // The letter changes with the band
  tftPrint(ACENTER, band < BAND_GAP ? "\xCE\x94" : "M", 7, 128, color, smooth, 16);            // FM: a capital delta, the deviation; AM bands: the modulation
  if (band < BAND_GAP) {
    for (byte kHz = 5; kHz <= 95; kHz += 5) {
      int x = 16 + 2 * (kHz * 86 / 100);
      tft.fillRect(x, 141, 2, 2, active ? (kHz >= 75 ? BarSignificantColor : ModBarInsignificantColor) : GreyoutColor);
      if (kHz % 15 == 0) tftPrint(ACENTER, String(kHz), x + 1, 144, color, smooth, 16);
    }
  } else {
    for (byte segments = 0; segments < 84; segments++) {
      bool high = segments > 54;
      if (high ? (segments - 53) % 10 == 0 : (segments + 1) % 6 == 0) tft.fillRect(22 + 2 * segments, 141, 2, 2, active ? (high ? BarSignificantColor : ModBarInsignificantColor) : GreyoutColor);
    }
    tftPrint(ALEFT, speechTr("10"), 24, 144, color, smooth, 16);
    tftPrint(ALEFT, speechTr("30"), 54, 144, color, smooth, 16);
    tftPrint(ALEFT, speechTr("50"), 84, 144, color, smooth, 16);
    tftPrint(ALEFT, speechTr("70"), 114, 144, color, smooth, 16);
    tftPrint(ALEFT, speechTr("100"), 160, 144, color, smooth, 16);
  }
}

void BuildDisplay() {
  afscreen = false;
  rdsstatscreen = false;
  advancedRDS = false;
  BWtune = false;
  rdsreset = true;
  modLevelForceRedraw = true;

  tft.fillScreen(BackgroundColor);
  tft.drawRect(0, 0, 320, 240, FrameColor);
  tft.drawLine(0, 30, 320, 30, FrameColor);
  tft.drawLine(0, 100, 320, 100, FrameColor);
  tft.drawLine(0, 160, 195, 160, FrameColor);
  tft.drawLine(0, 180, 320, 180, FrameColor);
  tft.drawLine(0, 217, 320, 217, FrameColor);
  tft.drawLine(16, 114, 189, 114, ActiveColor);
  tft.drawLine(30, 30, 30, 0, FrameColor);
  tft.drawLine(66, 30, 66, 0, FrameColor);
  tft.drawLine(105, 30, 105, 0, FrameColor);
  tft.drawLine(162, 30, 162, 0, FrameColor);
  tft.drawLine(195, 100, 195, 180, FrameColor);
  tft.drawLine(195, 144, 320, 144, FrameColor);
  tft.drawLine(210, 180, 210, 217, FrameColor);
  tft.drawLine(257, 144, 257, 180, FrameColor);
  tft.drawLine(248, 30, 248, 0, FrameColor);

  DrawModScale(showmodulation);

  for (byte segments = 0; segments < 84; segments++) {
    if (segments > 54) {
      if (((segments - 53) % 10) == 0) tft.fillRect(22 + (2 * segments), 112, 2, 2, BarSignificantColor);
    } else {
      if (((segments + 1) % 6) == 0) tft.fillRect(22 + (2 * segments), 112, 2, 2, BarInsignificantColor);
    }
  }

  if (usesquelch || autosquelch) tftPrint(ALEFT, speechTr("SQ:"), 197, 147, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("US:"), 259, 147, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("MP:"), 259, 165, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("CN:"), 197, 165, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ARIGHT, speechTr("dB"), 255, 165, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ARIGHT, speechTr("%"), 316, 165, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ARIGHT, speechTr("%"), 316, 147, ActiveColor, ActiveColorSmooth, 16);

  tftPrint(ACENTER, speechTr("S"), 7, 101, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("1"), 21, 115, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("3"), 41, 115, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("5"), 61, 115, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("7"), 81, 115, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("9"), 101, 115, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("+10"), 127, 115, ActiveColor, ActiveColorSmooth, 16);
  tftPrint(ALEFT, speechTr("+30"), 160, 115, ActiveColor, ActiveColorSmooth, 16);

  tftPrint(ARIGHT, speechTr("kHz"), 246, 4, ActiveColor, ActiveColorSmooth, 28);
  tftPrint(ARIGHT, unitString[unit], 316, 128, ActiveColor, ActiveColorSmooth, 16);

  drawIcon(68, 5, RDSLogo, 35, 22, GreyoutColor);
  drawIcon(249, 4, Speaker, 28, 24, GreyoutColor);

  if (!StereoToggle) {
    drawIcon(38, 5, Mono, 22, 22, SecondaryColor);
  } else {
    drawIcon(32, 5, Stereo, 32, 22, GreyoutColor);
  }

  if (autosquelch) showAutoSquelch(1);

  RDSstatusold = !RDSstatusold;
  Stereostatusold = false;
  LowLevelInit = true;
  updateBW();
  ShowMemoryPos();
  updateiMS();
  updateEQ();
  Squelchold = -2;
  SStatusold = 2000;
  SStatus = 100;
  rssiold = 2000;
  CNold = 254;
  af_counterold = 254;
  batteryold = 6;
  batteryVold = 0;
  vPerold = 0;
  hasrtplusold = false;
  TAold = false;
  TPold = false;
  haseonold = false;
  MSold = 0;
  rds_clockold = "";
  strcpy(programTypePrevious, "");
  PIold = " ";
  PSold = " ";
  stationIDold = " ";
  stationStateold = " ";
  BWreset = true;
  dropout = false;
  xPos = 0;
  xPos2 = 0;
  xPos3 = 0;
  xPos4 = 0;
  xPos5 = 0;
  MPold = 99;
  USold = 99;
  EibiInvalidate();
  CWInvalidate();
}

static bool clearconfirm;                                // yes / no selection of a clear prompt
static bool cleardone;                                   // clear result is on screen, next press closes the popup

static void ClearPopupRedraw(int title) {                // fresh popup for the result of a clear action
  switch (ThemeBase()) {
    case 7: tft.pushImage(13, 30, 292, 170, popupbackground_wo); break;
    default: tft.pushImage(13, 30, 292, 170, popupbackground); break;
  }
  Infoboxprint(textUI(title));
  switch (ThemeBase()) {
    case 7: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground_wo); break;
    default: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground); break;
  }
  OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
  OneBigLineSprite.setTextDatum(TC_DATUM);
}

static void ClearPopupOK(int x, int y) {                 // OK button on the touch model
  if (hardwaremodel != PORTABLE_TOUCH_ILI9341) return;
  tft.fillRoundRect(x, y, 60, 40, 6, FrameColor);
  tft.drawRoundRect(x, y, 60, 40, 6, ActiveColor);
  tftPrint(ACENTER, speechTr("OK"), x + 30, y + 8, (ThemeBase() == 7 ? White : ActiveColor), ActiveColorSmooth, 28);
}

static void ClearPromptOpen(int title) {                 // No / Yes prompt before a clear action
  Infoboxprint(textUI(title));
  clearconfirm = false;
  cleardone = false;
  SPK(OneBigLineSprite).drawString(textUI(344), 135, 0);
  OneBigLineSprite.pushSprite(24, 118);
}

static void ClearPromptToggle() {
  if (cleardone) return;
  clearconfirm = !clearconfirm;
  SPK(OneBigLineSprite).drawString(textUI(clearconfirm ? 345 : 344), 135, 0);
  OneBigLineSprite.pushSprite(24, 118);
}

static void EibiProgress(byte percent) {                 // value row of the EiBi download popup
  SpeechCapture progressOnly(false); // Do not accumulate every percentage in the outer menu utterance.
  switch (ThemeBase()) {
    case 7: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground_wo); break;
    default: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground); break;
  }
  OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
  OneBigLineSprite.setTextDatum(TC_DATUM);
  SPK(OneBigLineSprite).drawString(String(textUI(353)) + " " + String(percent) + "%", 135, 0);
  OneBigLineSprite.pushSprite(24, 118);
}

static bool CueMenuChoice(byte value, byte count) {
  if (value >= count) return false;
  cuePosition(value, count);
  return true;
}
static bool CueMenuToggle(bool on) {
  cueOnOff(on);
  return true;
}
// Audio cue for the value now on screen, on entry and after an edit. Named choices report their value;
// false for a numeric editor, which keeps the direction cue. Never changes a setting.
static bool CueMenuValue(byte previousAudiofeedback) {
  switch (menupage) {
    case MAINSETTINGS:
      switch (menuoption) {
        case ITEM2: return CueMenuToggle(touchrotating);
        case ITEM3:
          switch (tot) {
            case 0: return CueMenuChoice(0, 5);
            case 15: return CueMenuChoice(1, 5);
            case 30: return CueMenuChoice(2, 5);
            case 60: return CueMenuChoice(3, 5);
            case 90: return CueMenuChoice(4, 5);
          }
          return false;
        case ITEM4: return CueMenuChoice(SquelchMode(), SQUELCH_MODE_COUNT);
        case ITEM7: return CueMenuChoice(bandFM, FM_BAND_CNT);
        case ITEM8: return CueMenuChoice(bandAM, AMBandChoices());
        case ITEM9: return CueMenuChoice(longbandpress, 3);
        case ITEM10: return CueMenuChoice(radio.rds.region, 4);
      }
      break;
    case AUDIOSETTINGS:
      switch (menuoption) {
        case ITEM2: cueAudioFeedback(previousAudiofeedback); return true;
        case ITEM3: return CueMenuChoice(audiomode, 2);  // Stereo, MPX
        case ITEM7: return CueMenuChoice(fmdeemphasis, DEEMPHASIS_COUNT);
        case ITEM8: return CueMenuToggle(pisquelch);
      }
      break;
    case DISPLAYSETTINGS:
      switch (menuoption) {
        case ITEM1: return CueMenuChoice(language, language_totalnumber);
        case ITEM3: return CueMenuToggle(showmodulation);
        case ITEM4: return CueMenuChoice(screensaverset, sizeof(screensaverOptions) / sizeof(screensaverOptions[0]));
        case ITEM5: return CueMenuChoice(poweroptions, RADIO_POWER_MODE_CNT);
        case ITEM6: return CueMenuChoice(batteryoptions, RADIO_BATTERY_CNT);
        case ITEM7: return CueMenuChoice(unit, sizeof(unitString) / sizeof(unitString[0]));
        case ITEM8: return CueMenuToggle(showclock);
        case ITEM9: return CueMenuChoice(CurrentTheme, THEME_EDITOR + 1);
        case ITEM10: return CueMenuChoice(freqfont, sizeof(FreqFont) / sizeof(FreqFont[0]));
      }
      break;
    case RDSSETTINGS:
      switch (menuoption) {
        case ITEM1: return CueMenuChoice(showrdserrors, 3);
        case ITEM2: return CueMenuToggle(eontaswitch);
        case ITEM3: return CueMenuChoice(radio.underscore, 3);
        case ITEM4: return CueMenuToggle(radio.rds.filter);
        case ITEM5: return CueMenuToggle(radio.rds.pierrors);
        case ITEM6: return CueMenuChoice(af, 3);
        case ITEM7: return CueMenuToggle(!radio.rds.rtbuffer);
        case ITEM8: return CueMenuToggle(radio.rds.sortaf);
        case ITEM9: return CueMenuChoice(radio.rds.fastps, 3);
        case ITEM10: return CueMenuChoice(showlongps, 3);
      }
      break;
    case FMSETTINGS:
      switch (menuoption) {
        case ITEM6: return CueMenuToggle(softmutefm);
        case ITEM8: return CueMenuChoice(fmdefaultstepsize, 3);
        case ITEM9:
          if (!hasFMSI) { cueError(); return true; }
          return CueMenuToggle(fmsi);
      }
      break;
    case AMSETTINGS:
      switch (menuoption) {
        case ITEM1: return CueMenuToggle(softmuteam);
        case ITEM4: return CueMenuToggle(showSWMIBand);
        case ITEM8: return CueMenuChoice(lwmwstepsize, 2);  // 9, 10 kHz
        case ITEM10: return CueMenuChoice(clearconfirm, 2);
      }
      break;
    case CONNECTIVITY:
      switch (menuoption) {
        case ITEM1: return CueMenuChoice(USBmode, 2);  // XDRGTK, RDS Spy
        case ITEM2: return CueMenuToggle(wifi);
        case ITEM6: return CueMenuToggle(XDRGTKMuteScreen);
        case ITEM8: return CueMenuToggle(autoDST);
        case ITEM9: return CueMenuChoice(clockampm, 2);  // 24, 12 hours
        case ITEM10: return CueMenuToggle(radio.rds.PICTlock != 0);
      }
      break;
    case DXMODE:
      switch (menuoption) {
        case ITEM5: return CueMenuChoice(scanmem, 2);
        case ITEM6: return CueMenuChoice(scancancel, 3);
        case ITEM7: return CueMenuToggle(scanmute);
        case ITEM8: return CueMenuToggle(autolog);
        case ITEM9: return CueMenuToggle(scanholdonsignal);
        case ITEM10: return CueMenuChoice(clearconfirm, 2);
      }
      break;
    case AUTOMEM:
      switch (menuoption) {
        case ITEM6: return CueMenuToggle(mempionly);
        case ITEM7: return CueMenuChoice(memdoublepi, 3);
        case ITEM9: return CueMenuChoice(clearconfirm, 2);
      }
      break;
  }
  return false;
}

// Band edge in 0.1 MHz: up by one, down by ten, with a stop at the low limit before it wraps
static void StepEdge(unsigned int &edge, bool up, unsigned int low, unsigned int high) {
  if (up) edge = edge >= high ? low : edge + 1;
  else edge = edge <= low ? high : max(edge - 10, low);
}

void MenuUpDown(bool dir) {
  SpeechCapture speechMenu(true);
  if (menuopen && IsSetupPage(menupage)) { AdjustSetupMenu(dir); return; }
  if (!menuopen) {
    if (hardwaremodel == PORTABLE_TOUCH_ILI9341) ShowOneButton(menuitem, false); else ShowOneLine(menuoption, menuitem, false);

    const byte count = items[menupage];
    if (dir == (hardwaremodel == BASE_ILI9341)) menuitem = (menuitem + 1) % count;
    else menuitem = (menuitem + count - 1) % count;
    menuoption = ITEM1 + menuitem * ITEM_GAP;

    if (hardwaremodel == PORTABLE_TOUCH_ILI9341) ShowOneButton(menuitem, true); else ShowOneLine(menuoption, menuitem, true);
    cuePosition(menuitem, items[menupage]);
#ifdef TEF_SPEECH
    if (!speechBrief) speechCaptureAdd(String(menuitem + 1) + speechTr(" of ") + String(items[menupage]));   // position in the list
#endif
  } else {
    const byte previousAudiofeedback = audiofeedback;
    switch (ThemeBase()) {
      case 7: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground_wo); break;
      default: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground); break;
    }

    OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
    OneBigLineSprite.setTextDatum(TC_DATUM);

    switch (menupage) {
      case MAINSETTINGS:
        switch (menuoption) {

          case ITEM2:
            touchrotating = !touchrotating;
            SPK(OneBigLineSprite).drawString((touchrotating ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            if (dir) {
              switch (tot) {
                case 0: tot = 15; break;
                case 15: tot = 30; break;
                case 30: tot = 60; break;
                case 60: tot = 90; break;
                default: tot = 0; break;
              }
            } else {
              switch (tot) {
                case 15: tot = 0; break;
                case 30: tot = 15; break;
                case 60: tot = 30; break;
                case 90: tot = 60; break;
                default: tot = 90; break;
              }
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);

            if (tot != 0) {
              SPK(OneBigLineSprite).drawString(textUI(80), 150, 0);
              OneBigLineSprite.setTextDatum(TR_DATUM);
              OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
              SPK(OneBigLineSprite).drawString(String(tot), 135, 0);
            } else {
              OneBigLineSprite.setTextDatum(TC_DATUM);
              OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
              SPK(OneBigLineSprite).drawString(textUI(30), 135, 0);
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            SetSquelchMode((SquelchMode() + (dir ? 1 : SQUELCH_MODE_COUNT - 1)) % SQUELCH_MODE_COUNT);

            DrawSquelchMode(OneBigLineSprite, 135, 0, TC_DATUM);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            if (dir) {
              fmagc++;
              if (fmagc > 92) fmagc = 84;
            } else {
              fmagc--;
              if (fmagc < 84) fmagc = 92;
            }
            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(fmagc), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setAGC(fmagc);
            break;

          case ITEM6:
            if (dir) {
              amagc++;
              if (amagc > 102) amagc = 94;
            } else {
              amagc--;
              if (amagc < 94) amagc = 102;
            }
            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(amagc), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setAMAGC(amagc);
            break;

          case ITEM7:
            if (dir) {
              bandFM++;
              if (bandFM > FM_BAND_CNT - 1) bandFM = FM_BAND_ALL;
            } else {
              bandFM--;
              if (bandFM > FM_BAND_CNT) bandFM = FM_BAND_NONE;
            }

            switch (bandFM) {
              case FM_BAND_ALL: SPK(OneBigLineSprite).drawString(textUI(105) + String(",") + textUI(106), 135, 0); break;
              case FM_BAND_OIRT: SPK(OneBigLineSprite).drawString(textUI(106), 135, 0); break;
              case FM_BAND_FM: SPK(OneBigLineSprite).drawString(textUI(105), 135, 0); break;
              case FM_BAND_NONE: SPK(OneBigLineSprite).drawString(textUI(83), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            if (dir) {
              bandAM++;
              if (bandAM >= AMBandChoices()) bandAM = AM_BAND_ALL;
            } else {
              bandAM--;
              if (bandAM >= AMBandChoices()) bandAM = AMBandChoices() - 1;
            }

            SPK(OneBigLineSprite).drawString(AMBandText(), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            if (dir) {
              longbandpress++;
              if (longbandpress > 2) longbandpress = 0;
            } else {
              longbandpress--;
              if (longbandpress > 2) longbandpress = 2;
            }

            switch (longbandpress) {
              case STANDBY: SPK(OneBigLineSprite).drawString(textUI(225), 135, 0); break;
              case SCREENOFF: SPK(OneBigLineSprite).drawString(textUI(226), 135, 0); break;
              default: SPK(OneBigLineSprite).drawString(textUI(227), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            if (dir) {
              radio.rds.region++;
              if (radio.rds.region > 3) radio.rds.region = 0;
            } else {
              radio.rds.region--;
              if (radio.rds.region > 3) radio.rds.region = 3;
            }

            switch (radio.rds.region) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(47), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(String(textUI(48)) + " DB", 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(textUI(48), 135, 0); break;
              case 3: SPK(OneBigLineSprite).drawString(textUI(300), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case AUDIOSETTINGS:
        switch (menuoption) {
          case ITEM1:
            if (dir) {
              VolSet++;
              if (VolSet > VOL_MAX) VolSet = VOL_MAX;
            } else {
              VolSet--;
              if (VolSet < VOL_MIN) VolSet = VOL_MIN;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dB", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((VolSet > 0 ? "+" : "") + String(VolSet, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setVolume(VolSet);
            break;

          case ITEM2:
            audiofeedback = (audiofeedback + (dir ? 1 : 2)) % 3;
            SPK(OneBigLineSprite).drawString(AudioFeedbackText(), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            audiomode = !audiomode;

            SPK(OneBigLineSprite).drawString((audiomode ? "MPX" : "Stereo"), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setAudio(audiomode);
            break;

          case ITEM4:
            if (dir) {
              StereoLevel ++;
              if (StereoLevel > 60 || StereoLevel <= 30) {
                if (StereoLevel == 1) StereoLevel = 30; else StereoLevel = 0;
              }
            } else {
              StereoLevel --;
              if (StereoLevel < 30 || StereoLevel > 60) {
                if (StereoLevel > 60) StereoLevel = 60; else StereoLevel = 0;
              }
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (StereoLevel != 0) SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            if (StereoLevel != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((StereoLevel != 0 ? String(StereoLevel, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setStereoLevel(StereoLevel);
            break;

          case ITEM5:
            if (dir) {
              HighCutLevel ++;
              if (HighCutLevel > 70) HighCutLevel = 15;
            } else {
              HighCutLevel --;
              if (HighCutLevel < 15 || HighCutLevel > 70) HighCutLevel = 70;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("Hz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(HighCutLevel * 100, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setHighCutLevel(HighCutLevel);
            break;

          case ITEM6:
            if (dir) {
              HighCutOffset ++;

              if (HighCutOffset > 60 || HighCutOffset <= 20) {
                if (HighCutOffset == 1) HighCutOffset = 20; else HighCutOffset = 0;
              }
            } else {
              HighCutOffset --;
              if (HighCutOffset < 20 || HighCutOffset > 60) {
                if (HighCutOffset > 60) HighCutOffset = 60; else HighCutOffset = 0;
              }
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (HighCutOffset != 0) SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            if (HighCutOffset != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((HighCutOffset != 0 ? String(HighCutOffset, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setHighCutOffset(HighCutOffset);
            break;

          case ITEM7:
            if (dir) {
              fmdeemphasis++;
              if (fmdeemphasis > DEEMPHASIS_COUNT - 1) fmdeemphasis = DEEMPHASIS_NONE;
            } else {
              fmdeemphasis--;
              if (fmdeemphasis > DEEMPHASIS_COUNT - 1) fmdeemphasis = DEEMPHASIS_COUNT - 1;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (fmdeemphasis != DEEMPHASIS_NONE) SPK(OneBigLineSprite).drawString("μs", 155, 0);
            if (fmdeemphasis != DEEMPHASIS_NONE) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((fmdeemphasis != DEEMPHASIS_NONE ? (fmdeemphasis == DEEMPHASIS_50 ? String(FM_DEEMPHASIS_50, DEC) : String(FM_DEEMPHASIS_75, DEC)) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setDeemphasis(fmdeemphasis);
            break;

          case ITEM8:
            pisquelch = !pisquelch;

            SPK(OneBigLineSprite).drawString((pisquelch ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case DISPLAYSETTINGS:
        switch (menuoption) {
          case ITEM1:
            if (dir) {
              language ++;
              if (language == language_totalnumber) language = 0;
            } else {
              language --;
              if (language > language_totalnumber) language = language_totalnumber - 1;
            }

            UpdateFonts(0);
            SPK(OneBigLineSprite).drawString(textUI(0), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            if (dir) {
              ContrastSet ++;
              if (ContrastSet > 100) ContrastSet = 1;
            } else {
              ContrastSet --;
              if (ContrastSet < 1) ContrastSet = 100;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("%", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(ContrastSet, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            analogWrite(CONTRASTPIN, map(ContrastSet, 0, 100, 15, 255));
            break;

          case ITEM3:
            showmodulation = !showmodulation;

            SPK(OneBigLineSprite).drawString((showmodulation ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            if (dir) {
              screensaverset ++;
              if (screensaverset > sizeof(screensaverOptions) / sizeof(screensaverOptions[0]) - 1) screensaverset = 0;
            } else {
              screensaverset --;
              if (screensaverset > sizeof(screensaverOptions) / sizeof(screensaverOptions[0]) - 1) screensaverset = sizeof(screensaverOptions) / sizeof(screensaverOptions[0]) - 1;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (screensaverset) SPK(OneBigLineSprite).drawString(textUI(92), 155, 0);
            if (screensaverset) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((screensaverset ? String(screensaverOptions[screensaverset], DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            if (dir) {
              poweroptions++;
              if (poweroptions > RADIO_POWER_MODE_CNT - 1) poweroptions = 0;
            } else {
              poweroptions--;
              if (poweroptions > RADIO_POWER_MODE_CNT - 1) poweroptions = RADIO_POWER_MODE_CNT - 1;
            }

            switch (poweroptions) {
              case LCD_OFF: SPK(OneBigLineSprite).drawString(textUI(76), 135, 0); break;
              case LCD_BRIGHTNESS_1_PERCENT: SPK(OneBigLineSprite).drawString(textUI(94), 135, 0); break;
              case LCD_BRIGHTNESS_A_QUARTER: SPK(OneBigLineSprite).drawString(textUI(95), 135, 0); break;
              case LCD_BRIGHTNESS_HALF: SPK(OneBigLineSprite).drawString(textUI(96), 135, 0); break;
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            if (dir) {
              batteryoptions++;
              if (batteryoptions > RADIO_BATTERY_CNT - 1) batteryoptions = 0;
            } else {
              batteryoptions--;
              if (batteryoptions > RADIO_BATTERY_CNT - 1) batteryoptions = RADIO_BATTERY_CNT - 1;
            }

            switch (batteryoptions) {
              case BATTERY_NONE: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case BATTERY_VALUE: SPK(OneBigLineSprite).drawString(textUI(174), 135, 0); break;
              case BATTERY_PERCENT: SPK(OneBigLineSprite).drawString(textUI(175), 135, 0); break;
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            if (dir) {
              unit ++;
              if (unit > sizeof(unitString) / sizeof(unitString[0]) - 1) unit = 0;
            } else {
              unit --;
              if (unit > sizeof(unitString) / sizeof(unitString[0]) - 1) unit = sizeof(unitString) / sizeof(unitString[0]) - 1;
            }

            SPK(OneBigLineSprite).drawString(unitString[unit], 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            showclock = !showclock;

            SPK(OneBigLineSprite).drawString((showclock ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            ThemeNext(dir);                                                                     // Factory themes, filled custom slots, then the editor
            doTheme();
            switch (ThemeBase()) {
              case 7:
                OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground_wo);
                tft.pushImage (13, 30, 292, 170, popupbackground_wo);
                break;
              default:
                OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground);
                tft.pushImage (13, 30, 292, 170, popupbackground);
                break;
            }

            showMenuOpenTouchButtons();
            tft.drawRoundRect(10, 30, 300, 170, 5, ActiveColor);
            Infoboxprint(textUI(77));
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(ThemeName(CurrentTheme), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            showMenuOpenTouchButtons();
            break;

          case ITEM10:
            if (dir) {
              freqfont ++;
              if (freqfont > sizeof(FreqFont) / sizeof(FreqFont[0]) - 1) freqfont = 0;
            } else {
              freqfont --;
              if (freqfont > sizeof(FreqFont) / sizeof(FreqFont[0]) - 1) freqfont = sizeof(FreqFont) / sizeof(FreqFont[0]) - 1;
            }

            SPK(OneBigLineSprite).drawString(FreqFont[freqfont], 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            showMenuOpenTouchButtons();
            break;
        }
        break;

      case RDSSETTINGS:
        switch (menuoption) {
          case ITEM1:
            if (dir) {
              showrdserrors++;
              if (showrdserrors > 2) showrdserrors = 0;
            } else {
              showrdserrors--;
              if (showrdserrors > 2) showrdserrors = 2;
            }

            switch (showrdserrors) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(textUI(200), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(textUI(201), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            eontaswitch = !eontaswitch;

            SPK(OneBigLineSprite).drawString((eontaswitch ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            if (dir) {
              radio.underscore++;
              if (radio.underscore > 2) radio.underscore = 0;
            } else {
              radio.underscore--;
              if (radio.underscore > 2) radio.underscore = 2;
            }

            switch (radio.underscore) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(textUI(50), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(textUI(31), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            radio.rds.filter = !radio.rds.filter;

            SPK(OneBigLineSprite).drawString((radio.rds.filter ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            radio.rds.pierrors = !radio.rds.pierrors;

            SPK(OneBigLineSprite).drawString((radio.rds.pierrors ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            if (ConverterSet != 0) {
              af = 0;                              // AF stays off behind a converter
            } else if (dir) {
              af++;
              if (af > 2) af = 0;
            } else {
              af--;
              if (af > 2) af = 2;
            }

            switch (af) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(String(textUI(31)) + " / REG " + String(textUI(31)), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(String(textUI(31)) + " / REG " + String(textUI(30)), 135, 0); break;
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            radio.rds.rtbuffer = !radio.rds.rtbuffer;

            SPK(OneBigLineSprite).drawString((radio.rds.rtbuffer ? textUI(30) : textUI(31)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            radio.rds.sortaf = !radio.rds.sortaf;

            SPK(OneBigLineSprite).drawString((radio.rds.sortaf ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            if (dir) {
              radio.rds.fastps++;
              if (radio.rds.fastps > 2) radio.rds.fastps = 0;
            } else {
              radio.rds.fastps--;
              if (radio.rds.fastps > 2) radio.rds.fastps = 2;
            }

            switch (radio.rds.fastps) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(textUI(260), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(textUI(261), 135, 0); break;
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            if (dir) {
              showlongps++;
              if (showlongps > 2) showlongps = 0;
            } else {
              showlongps--;
              if (showlongps > 2) showlongps = 2;
            }

            SPK(OneBigLineSprite).drawString(LongPSLabel(), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case FMSETTINGS:
        switch (menuoption) {
          case ITEM1:
            if (dir) {
              ConverterSet++;
              if (ConverterSet > 2400 || ConverterSet <= 200) {
                if (ConverterSet == 1) ConverterSet = 200; else ConverterSet = 0;
              }
            } else {
              ConverterSet--;
              if (ConverterSet < 200 || ConverterSet > 2400) {
                if (ConverterSet > 2400) ConverterSet = 2400; else ConverterSet = 0;
              }
            }

            if (ConverterSet >= 200) {
              Tuner_Lock();                        // The bus of the tuner
              Wire.beginTransmission(0x12);
              Wire.write(ConverterSet >> 8);
              Wire.write(ConverterSet & (0xFF));
              Wire.endTransmission();
              Tuner_Unlock();
              af = 0;                              // AF cannot work behind a converter
              radio.rds.afreg = false;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(ConverterSet, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            StepEdge(LowEdgeSet, dir, FREQ_FM_LOW_EDGE_MIN / 10, FREQ_FM_HIGH_EDGE_MAX / 10 - 10);

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(LowEdgeSet / 10 + ConverterSet, DEC) + "." + String(LowEdgeSet % 10, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            StepEdge(HighEdgeSet, dir, FREQ_FM_LOW_EDGE_MIN / 10 + 10, FREQ_FM_HIGH_EDGE_MAX / 10);

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(HighEdgeSet / 10 + ConverterSet, DEC) + "." + String(HighEdgeSet % 10, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            if (dir) {
              LevelOffset++;
              if (LevelOffset > 15) LevelOffset = -25;
            } else {
              LevelOffset--;
              if (LevelOffset < -25) LevelOffset = 15;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dB", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((LevelOffset > 0 ? "+" : "") + String(LevelOffset, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setOffset(LevelOffset);
            break;

          case ITEM5:
            if (dir) {
              LowLevelSet++;
              if (LowLevelSet > 30) LowLevelSet = -15;
            } else {
              LowLevelSet--;
              if (LowLevelSet < -15) LowLevelSet = 30;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(LowLevelSet, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            softmutefm = !softmutefm;

            SPK(OneBigLineSprite).drawString((softmutefm ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setSoftmuteFM(softmutefm);
            break;

          case ITEM7:
            if (dir) {
              fmnb ++;
              if (fmnb > 150 || fmnb <= 50) {
                if (fmnb == 1) fmnb = 50; else fmnb = 0;
              }
            } else {
              fmnb --;
              if (fmnb > 150 || fmnb < 50) {
                if (fmnb > 150) fmnb = 150; else fmnb = 0;
              }
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (fmnb != 0) SPK(OneBigLineSprite).drawString("%", 155, 0);
            if (fmnb != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((fmnb != 0 ? String(fmnb, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setFMNoiseBlanker(fmnb);
            break;

          case ITEM8:
            if (dir) {
              fmdefaultstepsize++;
              if (fmdefaultstepsize > 2) fmdefaultstepsize = 0;
            } else {
              fmdefaultstepsize--;
              if (fmdefaultstepsize > 2) fmdefaultstepsize = 2;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("kHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

            switch (fmdefaultstepsize) {
              case 0: SPK(OneBigLineSprite).drawString(String(FREQ_FM_STEP_50K * 10, DEC), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(String(FREQ_FM_STEP_100K * 10, DEC), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(String(FREQ_FM_STEP_200K * 10, DEC), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            if (hasFMSI) {
              fmsi = !fmsi;
              SPK(OneBigLineSprite).drawString((fmsi ? textUI(31) : textUI(30)), 135, 0);
              OneBigLineSprite.pushSprite(24, 118);
              radio.setFMSI(fmsi ? 2 : 1);
            }
            break;

          case ITEM10:
            if (dir) {
              fmscansens++;
              if (fmscansens > 30) fmscansens = 1;
            } else {
              fmscansens--;
              if (fmscansens == 0) fmscansens = 30;
            }

            SPK(OneBigLineSprite).drawString(String(fmscansens), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case AMSETTINGS:
        switch (menuoption) {
          case ITEM1:
            softmuteam = !softmuteam;

            SPK(OneBigLineSprite).drawString((softmuteam ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setSoftmuteAM(softmuteam);
            break;

          case ITEM2:
            if (dir) {
              amnb ++;
              if (amnb > 150 || amnb <= 50) {
                if (amnb == 1) amnb = 50; else amnb = 0;
              }
            } else {
              amnb --;
              if (amnb > 150 || amnb < 50) {
                if (amnb > 150) amnb = 150; else amnb = 0;
              }
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (amnb != 0) SPK(OneBigLineSprite).drawString("%", 155, 0);
            if (amnb != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((amnb != 0 ? String(amnb, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setAMNoiseBlanker(amnb);
            break;

          case ITEM3:
            if (dir) {
              AMLevelOffset++;
              if (AMLevelOffset > 15) AMLevelOffset = -41;                // -41 dB + the -7 dB calibration = -480, the UM minimum
            } else {
              AMLevelOffset--;
              if (AMLevelOffset < -41) AMLevelOffset = 15;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dB", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((AMLevelOffset > 0 ? "+" : "") + String(AMLevelOffset, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setAMOffset(AMLevelOffset);
            break;

          case ITEM4:
            showSWMIBand = !showSWMIBand;

            SPK(OneBigLineSprite).drawString((showSWMIBand ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            if (dir) {
              amcodect++;
              if (amcodect > 150 || amcodect <= 50) {
                if (amcodect == 1) amcodect = 50; else amcodect = 0;
              }
            } else {
              amcodect--;
              if (amcodect < 50 || amcodect > 150) {
                if (amcodect > 150) amcodect = 150; else amcodect = 0;
              }
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (amcodect != 0) SPK(OneBigLineSprite).drawString("%", 155, 0);
            if (amcodect != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((amcodect != 0 ? String(amcodect, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            if (band > BAND_GAP && band != BAND_AIR) radio.setAMCoChannel(amcodect, amcodectcount);
            break;

          case ITEM6:
            if (dir) {
              amcodectcount++;
              if (amcodectcount > 15) amcodectcount = 1;
            } else {
              amcodectcount--;
              if (amcodectcount < 1) amcodectcount = 15;
            }

            SPK(OneBigLineSprite).drawString(String(amcodectcount, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            if (band > BAND_GAP && band != BAND_AIR) radio.setAMCoChannel(amcodect, amcodectcount);
            break;

          case ITEM7:
            if (dir) {
              amgain += 6;
              if (amgain > 36) amgain = 0;
            } else {
              amgain -= 6;
              if (amgain > 36) amgain = 36;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (amgain != 0) SPK(OneBigLineSprite).drawString("dB", 155, 0);
            if (amgain != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((amgain != 0 ? String(amgain, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            if (band > BAND_GAP && band != BAND_AIR) radio.setAMAttenuation(amgain);
            break;

          case ITEM8:
            lwmwstepsize = !lwmwstepsize;

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("kHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((lwmwstepsize ? "10" : "9"), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            if (dir) {
              amscansens++;
              if (amscansens > 30) amscansens = 1;
            } else {
              amscansens--;
              if (amscansens == 0) amscansens = 30;
            }

            SPK(OneBigLineSprite).drawString(String(amscansens, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            ClearPromptToggle();
            break;
        }
        break;

      case CONNECTIVITY:
        switch (menuoption) {
          case ITEM1:
            USBmode = !USBmode;

            SPK(OneBigLineSprite).drawString((USBmode ? "RDS Spy" : "XDRGTK"), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            wifi = !wifi;

            SPK(OneBigLineSprite).drawString((wifi ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            if (dir) {
              subnetclient ++;
              if (subnetclient > 254) subnetclient = 1;
            } else {
              subnetclient --;
              if (subnetclient < 1) subnetclient = 254;
            }

            SPK(OneBigLineSprite).drawString(String(WiFi.localIP()[0]) + "." + String(WiFi.localIP()[1]) + "." + String(WiFi.localIP()[2]) + "." + String(subnetclient, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            if (dir) {
              stationlistid ++;
              if (stationlistid > 10) stationlistid = 1;
            } else {
              stationlistid --;
              if (stationlistid == 0) stationlistid = 10;
            }

            SPK(OneBigLineSprite).drawString(String(stationlistid, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            XDRGTKMuteScreen = !XDRGTKMuteScreen;

            SPK(OneBigLineSprite).drawString((XDRGTKMuteScreen ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7: {
            // Steps through the UTC offsets in use around the world, in quarter hours
            static const int8_t zones[] = {-48, -44, -40, -38, -36, -32, -28, -24, -20, -16, -14, -12, -8, -4, 0,
                                           4, 8, 12, 14, 16, 18, 20, 22, 23, 24, 26, 28, 32, 35, 36, 38, 40, 42, 44, 48, 51, 52, 56};
            const byte count = sizeof(zones);
            int current = NTPoffsetSeconds() / 900;
            byte i = 0;
            while (i < count - 1 && zones[i] < current) i++;  // first zone at or above the current one
            if (dir) {
              if (zones[i] <= current) i = (i + 1) % count;
            } else {
              i = i ? i - 1 : count - 1;
            }
            NTPoffset = zones[i] / 4;
            NTPoffsetmin = abs(zones[i] % 4) * 15;

            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("GMT", 135, 0);
            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(UTCoffsetText(NTPoffsetSeconds()), 155, 0);
            OneBigLineSprite.pushSprite(24, 118);
          } break;

          case ITEM8:
            autoDST = !autoDST;

            SPK(OneBigLineSprite).drawString((autoDST ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            clockampm = !clockampm;

            SPK(OneBigLineSprite).drawString((clockampm ? "12" : "24"), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            char PICT[5];
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

            if (radio.rds.PICTlock != 0) {
              OneBigLineSprite.setTextDatum(TC_DATUM);
              SPK(OneBigLineSprite).drawString(textUI(30), 135, 0);
              radio.rds.PICTlock = 0;
            } else {
              if (radio.rds.correctPI != 0) {
                radio.rds.PICTlock = radio.rds.correctPI;
                sprintf(PICT, "%04X", radio.rds.PICTlock);
                OneBigLineSprite.setTextDatum(TR_DATUM);
                SPK(OneBigLineSprite).drawString(textUI(31), 135, 0);
                OneBigLineSprite.setTextDatum(TL_DATUM);
                OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
                SPK(OneBigLineSprite).drawString(String(PICT), 155, 0);
              } else {
                OneBigLineSprite.setTextDatum(TC_DATUM);
                OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
                SPK(OneBigLineSprite).drawString(textUI(42), 135, 0);
              }
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case DXMODE:
        switch (menuoption) {
          case ITEM2:
            if (dir) {
              scanstart++;
              if (scanstart >= scanstop) scanstart = 0;
            } else {
              scanstart--;
              if (scanstart >= scanstop) scanstart = scanstop - 1;
            }

            SPK(OneBigLineSprite).drawString(String(scanstart + 1, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            if (dir) {
              scanstop++;
              if (scanstop > EE_PRESETS_CNT - 1) scanstop = scanstart + 1;
            } else {
              scanstop--;
              if (scanstop <= scanstart) scanstop = EE_PRESETS_CNT - 1;
            }

            SPK(OneBigLineSprite).drawString(String(scanstop + 1, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            if (dir) {
              scanhold++;
              if (scanhold > 30) scanhold = 0;
            } else {
              scanhold--;
              if (scanhold > 30) scanhold = 30;
            }

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString(textUI(92), 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((scanhold == 0 ? "0.5" : String(scanhold, DEC)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            scanmem = !scanmem;
            SPK(OneBigLineSprite).drawString((scanmem ? textUI(218) : textUI(217)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            if (dir) {
              scancancel++;
              if (scancancel > 2) scancancel = 0;
            } else {
              scancancel--;
              if (scancancel > 2) scancancel = 2;
            }

            switch (scancancel) {
              case OFF:  SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case CORRECTPI: SPK(OneBigLineSprite).drawString(textUI(220), 135, 0); break;
              case SIGNAL: SPK(OneBigLineSprite).drawString(textUI(221), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            scanmute = !scanmute;

            SPK(OneBigLineSprite).drawString((scanmute ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            autolog = !autolog;

            SPK(OneBigLineSprite).drawString((autolog ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            scanholdonsignal = !scanholdonsignal;

            SPK(OneBigLineSprite).drawString((scanholdonsignal ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            ClearPromptToggle();
            break;
        }
        break;

      case AUTOMEM:
        switch (menuoption) {
          case ITEM2:
            StepEdge(memstartfreq, dir, FREQ_FM_LOW_EDGE_MIN / 10, FREQ_FM_HIGH_EDGE_MAX / 10 - 10);

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(memstartfreq / 10 + ConverterSet, DEC) + "." + String(memstartfreq % 10, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            StepEdge(memstopfreq, dir, FREQ_FM_LOW_EDGE_MIN / 10 + 10, FREQ_FM_HIGH_EDGE_MAX / 10);

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(memstopfreq / 10 + ConverterSet, DEC) + "." + String(memstopfreq % 10, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            if (dir) {
              memstartpos++;
              if (memstartpos >= memstoppos) memstartpos = 0;
            } else {
              memstartpos--;
              if (memstartpos >= memstoppos) memstartpos = memstoppos - 1;
            }

            SPK(OneBigLineSprite).drawString(String(memstartpos + 1, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            if (dir) {
              memstoppos++;
              if (memstoppos > EE_PRESETS_CNT - 1) memstoppos = memstartpos + 1;
            } else {
              memstoppos--;
              if (memstoppos <= memstartpos) memstoppos = EE_PRESETS_CNT - 1;
            }

            SPK(OneBigLineSprite).drawString(String(memstoppos + 1, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            mempionly = !mempionly;

            SPK(OneBigLineSprite).drawString((mempionly ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            if (dir) {
              memdoublepi++;
              if (memdoublepi > 2) memdoublepi = 0;
            } else {
              memdoublepi--;
              if (memdoublepi > 2) memdoublepi = 2;
            }

            switch (memdoublepi) {
              case MEMPI_OFF: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case MEMPI_RANGE: SPK(OneBigLineSprite).drawString(textUI(279), 135, 0); break;
              default: SPK(OneBigLineSprite).drawString(textUI(280), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            if (dir) {
              fmscansens++;
              if (fmscansens > 30) fmscansens = 1;
            } else {
              fmscansens--;
              if (fmscansens == 0) fmscansens = 30;
            }

            SPK(OneBigLineSprite).drawString(String(fmscansens), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            ClearPromptToggle();
            break;
        }
        break;
    }
    if (!CueMenuValue(previousAudiofeedback)) cueValue(dir);
  }
}

void showMenuOpenTouchButtons() {
  if (hardwaremodel == PORTABLE_TOUCH_ILI9341 && !((menupage == CONNECTIVITY && menuoption == ITEM3) || (menupage == AUTOMEM && menuoption == ITEM1))) {
    tft.fillRoundRect(18, 154, 60, 40, 6, FrameColor);
    tft.drawRoundRect(18, 154, 60, 40, 6, ActiveColor);
    tft.fillRoundRect(240, 154, 60, 40, 6, FrameColor);
    tft.drawRoundRect(240, 154, 60, 40, 6, ActiveColor);
    tft.fillTriangle(52, 160, 52, 188, 38, 174, (ThemeBase() == 7 ? White : ActiveColor));
    tft.fillTriangle(266, 160, 266, 188, 280, 174, (ThemeBase() == 7 ? White : ActiveColor));
    tft.fillRoundRect(130, 154, 60, 40, 6, FrameColor);
    tft.drawRoundRect(130, 154, 60, 40, 6, ActiveColor);
    tftPrint(ACENTER, speechTr("OK"), 160, 162, (ThemeBase() == 7 ? White : ActiveColor), ActiveColorSmooth, 28);
  }
}

static void ReadConfirmedMenuItem() {
  speechCaptureClear();
  SpeechCapture confirmation(true);
  if (IsSetupPage(menupage)) speechCaptureAdd(removeNewline(textUI(SetupMenuLabel(menupage, menuitem))) + ", " + SetupMenuValue(menupage, menuitem));
  else if (hardwaremodel == PORTABLE_TOUCH_ILI9341) ShowOneButton(menuitem, true);
  else ShowOneLine(menuoption, menuitem, true);
}

void DoMenu() {
  SpeechCapture speechMenu(true);
#ifdef TEF_SPEECH
  if (!menuopen && menupage == SPEECHSETTINGS && (menuitem == 1 || menuitem == 3)) {   // Voice >, Speech detail >
    cueOpen();
    menupage = menuitem == 1 ? VOICESETTINGS : SPEECHDETAILSETTINGS;
    menuitem = 0;
    menuoption = ITEM1;
    submenu = true;
    BuildMenu();
    return;
  }
#endif
  if (!menuopen && menupage == MAINSETTINGS && menuitem == 0) {
    cueOpen();
    menupage = DEVICESETTINGS;
    menuoption = ITEM1;
    submenu = true;
    BuildMenu();
    return;
  }
  if (IsSetupPage(menupage)) {
    if (menuopen) AcceptSetupMenu(); else OpenSetupMenu();
    return;
  }

  if (!menuopen) {
    cueOpen();
    if (menupage != INDEX) {
      menuopen = true;
      switch (ThemeBase()) {
        case 7: tft.pushImage (13, 30, 292, 170, popupbackground_wo); break;
        default: tft.pushImage (13, 30, 292, 170, popupbackground); break;
      }
      showMenuOpenTouchButtons();

      if (menupage == CONNECTIVITY && menuoption == ITEM3) {
        switch (ThemeBase()) {
          case 7: tft.pushImage (0, 0, 320, 240, configurationbackground_wo); break;
          default: tft.pushImage (0, 0, 320, 240, configurationbackground); break;
        }
        tftPrint(ACENTER, (textUI(SetupMenuTitle(menupage))), 160, 6, ActiveColor, ActiveColorSmooth, 16);
      }
    }

    switch (ThemeBase()) {
      case 7: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground_wo); break;
      default: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground); break;
    }

    OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
    OneBigLineSprite.setTextDatum(TC_DATUM);

    switch (menupage) {
      case INDEX: {
        byte target = INDEX;
        switch (menuoption) {
          case ITEM1: target = MAINSETTINGS; break;
          case ITEM2: target = AUDIOSETTINGS; break;
          case ITEM3: target = DISPLAYSETTINGS; break;
          case ITEM4: target = RDSSETTINGS; break;
          case ITEM5: target = FMSETTINGS; break;
          case ITEM6: target = AMSETTINGS; break;
          case ITEM7: target = CONNECTIVITY; break;
          case ITEM8: target = DXMODE; break;
          case ITEM9: target = AUTOMEM; break;

#ifdef TEF_SPEECH
          case ITEM10: target = SPEECHSETTINGS; break;                                         // the screen reader in place of the games
#else
          case ITEM10: OpenGames(); break;
#endif
        }
        if (target != INDEX) {
          menupage = target;
          menuoption = ITEM1;
          menuitem = 0;
          submenu = true;
          BuildMenu();
        }
      } break;

      case MAINSETTINGS:
        switch (menuoption) {

          case ITEM2:
            Infoboxprint(textUI(68));

            SPK(OneBigLineSprite).drawString((touchrotating ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            Infoboxprint(textUI(75));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);

            if (tot != 0) {
              SPK(OneBigLineSprite).drawString(textUI(80), 150, 0);
              OneBigLineSprite.setTextDatum(TR_DATUM);
              OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
              SPK(OneBigLineSprite).drawString(String(tot), 135, 0);
            } else {
              OneBigLineSprite.setTextDatum(TC_DATUM);
              OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
              SPK(OneBigLineSprite).drawString(textUI(30), 135, 0);
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            Infoboxprint(textUI(62));
            DrawSquelchMode(OneBigLineSprite, 135, 0, TC_DATUM);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            Infoboxprint(textUI(37));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(fmagc), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(198));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(amagc), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(100));

            switch (bandFM) {
              case FM_BAND_ALL: SPK(OneBigLineSprite).drawString(textUI(105) + String(",") + textUI(106), 135, 0); break;
              case FM_BAND_OIRT: SPK(OneBigLineSprite).drawString(textUI(106), 135, 0); break;
              case FM_BAND_FM: SPK(OneBigLineSprite).drawString(textUI(105), 135, 0); break;
              case FM_BAND_NONE: SPK(OneBigLineSprite).drawString(textUI(83), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(101));

            SPK(OneBigLineSprite).drawString(AMBandText(), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            Infoboxprint(textUI(224));

            switch (longbandpress) {
              case STANDBY: SPK(OneBigLineSprite).drawString(textUI(225), 135, 0); break;
              case SCREENOFF: SPK(OneBigLineSprite).drawString(textUI(226), 135, 0); break;
              default: SPK(OneBigLineSprite).drawString(textUI(227), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;


          case ITEM10:
            Infoboxprint(textUI(46));

            switch (radio.rds.region) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(47), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(String(textUI(48)) + " DB", 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(textUI(48), 135, 0); break;
              case 3: SPK(OneBigLineSprite).drawString(textUI(300), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case AUDIOSETTINGS:
        switch (menuoption) {
          case ITEM1:
            Infoboxprint(textUI(10));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dB", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((VolSet > 0 ? "+" : "") + String(VolSet, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            radio.setVolume(VolSet);
            break;

          case ITEM2:
            Infoboxprint(textUI(45));

            SPK(OneBigLineSprite).drawString(AudioFeedbackText(), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            Infoboxprint(textUI(67));

            SPK(OneBigLineSprite).drawString((audiomode ? "MPX" : "Stereo"), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            Infoboxprint(textUI(15));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (StereoLevel != 0) SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            if (StereoLevel != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((StereoLevel != 0 ? String(StereoLevel, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            Infoboxprint(textUI(16));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("Hz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(HighCutLevel * 100, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(17));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (HighCutOffset != 0) SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            if (HighCutOffset != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((HighCutOffset != 0 ? String(HighCutOffset, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(199));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (fmdeemphasis != DEEMPHASIS_NONE) SPK(OneBigLineSprite).drawString("μs", 155, 0);
            if (fmdeemphasis != DEEMPHASIS_NONE) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((fmdeemphasis != DEEMPHASIS_NONE ? (fmdeemphasis == DEEMPHASIS_50 ? String(FM_DEEMPHASIS_50, DEC) : String(FM_DEEMPHASIS_75, DEC)) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(355));

            SPK(OneBigLineSprite).drawString((pisquelch ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case DISPLAYSETTINGS:
        switch (menuoption) {
          case ITEM1:
            Infoboxprint(textUI(40));

            SPK(OneBigLineSprite).drawString(textUI(0), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            Infoboxprint(textUI(19));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("%", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(ContrastSet, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            Infoboxprint(textUI(63));

            SPK(OneBigLineSprite).drawString((showmodulation ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            Infoboxprint(textUI(91));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (screensaverset) SPK(OneBigLineSprite).drawString(textUI(92), 155, 0);
            if (screensaverset) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((screensaverset ? String(screensaverOptions[screensaverset], DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            Infoboxprint(textUI(74));

            switch (poweroptions) {
              case LCD_OFF: SPK(OneBigLineSprite).drawString(textUI(76), 135, 0); break;
              case LCD_BRIGHTNESS_1_PERCENT: SPK(OneBigLineSprite).drawString(textUI(94), 135, 0); break;
              case LCD_BRIGHTNESS_A_QUARTER: SPK(OneBigLineSprite).drawString(textUI(95), 135, 0); break;
              case LCD_BRIGHTNESS_HALF: SPK(OneBigLineSprite).drawString(textUI(96), 135, 0); break;
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(173));

            switch (batteryoptions) {
              case BATTERY_NONE: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case BATTERY_VALUE: SPK(OneBigLineSprite).drawString(textUI(174), 135, 0); break;
              case BATTERY_PERCENT: SPK(OneBigLineSprite).drawString(textUI(175), 135, 0); break;
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(98));

            SPK(OneBigLineSprite).drawString(unitString[unit], 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(262));

            SPK(OneBigLineSprite).drawString((showclock ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            Infoboxprint(textUI(77));

            SPK(OneBigLineSprite).drawString(ThemeName(CurrentTheme), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            Infoboxprint(textUI(85));

            SPK(OneBigLineSprite).drawString(FreqFont[freqfont], 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case RDSSETTINGS:
        switch (menuoption) {
          case ITEM1:
            Infoboxprint(textUI(38));

            switch (showrdserrors) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(textUI(200), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(textUI(201), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            Infoboxprint(textUI(356));

            SPK(OneBigLineSprite).drawString((eontaswitch ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            Infoboxprint(textUI(49));

            switch (radio.underscore) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(textUI(50), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(textUI(31), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            Infoboxprint(textUI(60));

            SPK(OneBigLineSprite).drawString((radio.rds.filter ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            Infoboxprint(textUI(61));

            SPK(OneBigLineSprite).drawString((radio.rds.pierrors ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(99));

            switch (af) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(String(textUI(31)) + " / REG " + String(textUI(31)), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(String(textUI(31)) + " / REG " + String(textUI(30)), 135, 0); break;
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(176));

            SPK(OneBigLineSprite).drawString((radio.rds.rtbuffer ? textUI(30) : textUI(31)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(215));

            SPK(OneBigLineSprite).drawString((radio.rds.sortaf ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            Infoboxprint(textUI(203));

            switch (radio.rds.fastps) {
              case 0: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(textUI(260), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(textUI(261), 135, 0); break;
            }

            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            Infoboxprint(textUI(263));

            SPK(OneBigLineSprite).drawString(LongPSLabel(), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case FMSETTINGS:
        switch (menuoption) {
          case ITEM1:
            Infoboxprint(textUI(11));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(ConverterSet, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            Infoboxprint(textUI(12));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(LowEdgeSet / 10 + ConverterSet, DEC) + "." + String(LowEdgeSet % 10, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            Infoboxprint(textUI(13));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(HighEdgeSet / 10 + ConverterSet, DEC) + "." + String(HighEdgeSet % 10, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            Infoboxprint(textUI(14));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dB", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((LevelOffset > 0 ? "+" : "") + String(LevelOffset, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            Infoboxprint(textUI(18));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dBμV", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(LowLevelSet, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(43));

            SPK(OneBigLineSprite).drawString((softmutefm ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(65));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (fmnb != 0) SPK(OneBigLineSprite).drawString("%", 155, 0);
            if (fmnb != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((fmnb != 0 ? String(fmnb, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(90));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("kHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

            switch (fmdefaultstepsize) {
              case 0: SPK(OneBigLineSprite).drawString(String(FREQ_FM_STEP_50K * 10, DEC), 135, 0); break;
              case 1: SPK(OneBigLineSprite).drawString(String(FREQ_FM_STEP_100K * 10, DEC), 135, 0); break;
              case 2: SPK(OneBigLineSprite).drawString(String(FREQ_FM_STEP_200K * 10, DEC), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            if (hasFMSI) {
              Infoboxprint(textUI(206));

              SPK(OneBigLineSprite).drawString((fmsi ? textUI(31) : textUI(30)), 135, 0);
            } else {
              Infoboxprint(textUI(207));
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            Infoboxprint(textUI(82));

            SPK(OneBigLineSprite).drawString(String(fmscansens), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;
        }
        break;

      case AMSETTINGS:
        switch (menuoption) {
          case ITEM1:
            Infoboxprint(textUI(44));

            SPK(OneBigLineSprite).drawString((softmuteam ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            Infoboxprint(textUI(64));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (amnb != 0) SPK(OneBigLineSprite).drawString("%", 155, 0);
            if (amnb != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((amnb != 0 ? String(amnb, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            Infoboxprint(textUI(97));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("dB", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((AMLevelOffset > 0 ? "+" : "") + String(AMLevelOffset, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            Infoboxprint(textUI(59));

            SPK(OneBigLineSprite).drawString((showSWMIBand ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            Infoboxprint(textUI(186));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (amcodect != 0) SPK(OneBigLineSprite).drawString("%", 155, 0);
            if (amcodect != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((amcodect != 0 ? String(amcodect, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(188));

            SPK(OneBigLineSprite).drawString(String(amcodectcount, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(36));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            if (amgain != 0) SPK(OneBigLineSprite).drawString("dB", 155, 0);
            if (amgain != 0) OneBigLineSprite.setTextDatum(TR_DATUM); else OneBigLineSprite.setTextDatum(TC_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((amgain != 0 ? String(amgain, DEC) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(169));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("kHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((lwmwstepsize ? "10" : "9"), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            Infoboxprint(textUI(82));

            SPK(OneBigLineSprite).drawString(String(amscansens, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            ClearPromptOpen(352);
            break;
        }
        break;

      case CONNECTIVITY:
        switch (menuoption) {
          case ITEM1:
            Infoboxprint(textUI(5));

            SPK(OneBigLineSprite).drawString((USBmode ? "RDS Spy" : "XDRGTK"), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM2:
            Infoboxprint(textUI(51));

            SPK(OneBigLineSprite).drawString((wifi ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3: {
              tftPrint(ACENTER, textUI(53), 155, 58, ActiveColor, ActiveColorSmooth, 28);
              tftPrint(ACENTER, "TEF_" + String(ESP_getChipId()), 155, 98, PrimaryColor, PrimaryColorSmooth, 28);
              tftPrint(ACENTER, textUI(54), 155, 138, ActiveColor, ActiveColorSmooth, 28);
              tftPrint(ACENTER, speechTr("http://192.168.4.1"), 155, 174, PrimaryColor, PrimaryColorSmooth, 16);
              char key [9];
              XDRGTK_key.toCharArray(key, 9);
              char rabbitearsuser [9];
              RabbitearsUser.toCharArray(rabbitearsuser, 9);
              char rabbitearspw [9];
              RabbitearsPassword.toCharArray(rabbitearspw, 9);
              UpdateFonts(1);
              if (wifi) {
                wifi = false;
                tryWiFi();
              }
              WiFiConnectParam XDRGTK_key_text(textUI(319));
              WiFiConnectParam XDRGTK_key_input("XDRGTK_key", textUI(306), key, 9);
              WiFiConnectParam RabbitearsUser_text(textUI(320));
              WiFiConnectParam RabbitearsUser_input("RabbitearsUser", textUI(322), rabbitearsuser, 9);
              WiFiConnectParam RabbitearsPassword_text(textUI(321));
              WiFiConnectParam RabbitearsPassword_input("RabbitearsPassword", textUI(306), rabbitearspw, 9);
              wc.addParameter(&XDRGTK_key_text);
              wc.addParameter(&XDRGTK_key_input);
              wc.addParameter(&RabbitearsUser_text);
              wc.addParameter(&RabbitearsUser_input);
              wc.addParameter(&RabbitearsPassword_text);
              wc.addParameter(&RabbitearsPassword_input);
              wc.setStaticIP(wifiStaticIP, wifiIP, wifiGateway, wifiSubnet);
              tftPrint(ACENTER, textUI(32), 155, 202, ActiveColor, ActiveColorSmooth, 16);
              // the portal blocks until it is done: say how to reach it first
              speechSayNow(String(textUI(53)) + speechTr(" T E F underscore ") + String(ESP_getChipId()) + ", " + textUI(54) +
                           ", at 192.168.4.1. Press mode to exit.");
#ifdef TEF_SPEECH
              { extern void wifiPortalPrepare(); wifiPortalPrepare(); }
#endif
              wc.startConfigurationPortal(MODEBUTTON);
              XDRGTK_key = XDRGTK_key_input.getValue();
              RabbitearsUser = RabbitearsUser_input.getValue();
              RabbitearsPassword = RabbitearsPassword_input.getValue();
              wifiStaticIP = wc.getStaticIPEnabled();
              wifiIP = wc.getStaticIP();
              wifiGateway = wc.getGateway();
              wifiSubnet = wc.getSubnetMask();
              EEPROM.writeString(EE_STRING_XDRGTK_KEY, XDRGTK_key);
              EEPROM.writeString(EE_STRING_RABBITEARSUSER, RabbitearsUser);
              EEPROM.writeString(EE_STRING_RABBITEARSPASSWORD, RabbitearsPassword);
              EEPROM.writeByte(EE_BYTE_WIFI_STATICIP, wifiStaticIP);
              EEPROM.writeUInt(EE_UINT16_WIFI_IP, wifiIP);
              EEPROM.writeUInt(EE_UINT16_WIFI_GATEWAY, wifiGateway);
              EEPROM.writeUInt(EE_UINT16_WIFI_SUBNET, wifiSubnet);
              EEPROM.commit();
              UpdateFonts(0);
              wifi = true;
              tryWiFi();
              menuopen = false;
              BuildMenu();
            } break;

          case ITEM4:
            if (wifi) {
              Infoboxprint(textUI(58));

              SPK(OneBigLineSprite).drawString(String(WiFi.localIP()[0]) + "." + String(WiFi.localIP()[1]) + "." + String(WiFi.localIP()[2]) + "." + String(subnetclient, DEC), 135, 0);
              OneBigLineSprite.pushSprite(24, 118);
            } else {
              menuopen = false;
              BuildMenu();
            }
            break;

          case ITEM5:
            Infoboxprint(textUI(271));

            SPK(OneBigLineSprite).drawString(String(stationlistid, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(205));

            SPK(OneBigLineSprite).drawString((XDRGTKMuteScreen ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(298));

            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("GMT", 135, 0);
            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(UTCoffsetText(NTPoffsetSeconds()), 155, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(297));

            SPK(OneBigLineSprite).drawString((autoDST ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            Infoboxprint(textUI(93));

            SPK(OneBigLineSprite).drawString((clockampm ? "12" : "24"), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            Infoboxprint(textUI(41));

            char PICT[5];
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);

            if (radio.rds.PICTlock == 0) {
              OneBigLineSprite.setTextDatum(TC_DATUM);
              SPK(OneBigLineSprite).drawString(textUI(30), 135, 0);
            } else {
              sprintf(PICT, "%04X", radio.rds.PICTlock);
              OneBigLineSprite.setTextDatum(TR_DATUM);
              SPK(OneBigLineSprite).drawString(textUI(31), 135, 0);
              OneBigLineSprite.setTextDatum(TL_DATUM);
              OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
              SPK(OneBigLineSprite).drawString(String(PICT), 155, 0);
            }
            OneBigLineSprite.pushSprite(24, 118);
        }
        break;

      case DXMODE:
        switch (menuoption) {
          case ITEM1:
            if (presets[scanstart].band == BAND_FM && presets[scanstart].frequency == EE_PRESETS_FREQUENCY && scanmem) {
              Infoboxprint(textUI(214));
              OneBigLineSprite.pushSprite(24, 118);
            } else {
              startFMDXScan();
            }
            break;

          case ITEM2:
            Infoboxprint(textUI(209));

            SPK(OneBigLineSprite).drawString(String(scanstart + 1), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            Infoboxprint(textUI(210));

            SPK(OneBigLineSprite).drawString(String(scanstop + 1), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            Infoboxprint(textUI(211));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString(textUI(92), 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString((scanhold == 0 ? "0.5" : String(scanhold, DEC)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            Infoboxprint(textUI(216));

            SPK(OneBigLineSprite).drawString((scanmem ? textUI(218) : textUI(217)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(219));

            switch (scancancel) {
              case OFF:  SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case CORRECTPI: SPK(OneBigLineSprite).drawString(textUI(220), 135, 0); break;
              case SIGNAL: SPK(OneBigLineSprite).drawString(textUI(221), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(222));

            SPK(OneBigLineSprite).drawString((scanmute ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(296));

            SPK(OneBigLineSprite).drawString((autolog ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            Infoboxprint(textUI(281));

            SPK(OneBigLineSprite).drawString((scanholdonsignal ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM10:
            ClearPromptOpen(292);
            break;
        }
        break;

      case AUTOMEM:
        switch (menuoption) {
          case ITEM1:
            speechSayNow(speechTr("Starting auto scan"));   // the scan blocks the loop, so it is said first
            Infoboxprint(textUI(270));
            switch (doAutoMemory(memstartfreq, memstopfreq, memstartpos, memstoppos, mempionly, memdoublepi)) {
              case 0:
                tftPrint(ACENTER, textUI(275), 160, 175, ActiveColor, ActiveColorSmooth, 16);
                break;

              case 1:
                tftPrint(ACENTER, textUI(273), 160, 175, ActiveColor, ActiveColorSmooth, 16);
                break;

              case 2:
                tftPrint(ACENTER, textUI(274), 160, 175, ActiveColor, ActiveColorSmooth, 16);
                break;
            }
            if (hardwaremodel == PORTABLE_TOUCH_ILI9341) {
              tft.fillRoundRect(240, 36, 60, 40, 6, FrameColor);
              tft.drawRoundRect(240, 36, 60, 40, 6, ActiveColor);
              tftPrint(ACENTER, speechTr("OK"), 270, 44, (ThemeBase() == 7 ? White : ActiveColor), ActiveColorSmooth, 28);
            }
            break;

          case ITEM2:
            Infoboxprint(textUI(264));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(memstartfreq / 10 + ConverterSet, DEC) + "." + String(memstartfreq % 10, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM3:
            Infoboxprint(textUI(265));

            OneBigLineSprite.setTextDatum(TL_DATUM);
            OneBigLineSprite.setTextColor(ActiveColor, ActiveColorSmooth, false);
            SPK(OneBigLineSprite).drawString("MHz", 155, 0);
            OneBigLineSprite.setTextDatum(TR_DATUM);
            OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
            SPK(OneBigLineSprite).drawString(String(memstopfreq / 10 + ConverterSet, DEC) + "." + String(memstopfreq % 10, DEC), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM4:
            Infoboxprint(textUI(266));

            SPK(OneBigLineSprite).drawString(String(memstartpos + 1), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM5:
            Infoboxprint(textUI(267));

            SPK(OneBigLineSprite).drawString(String(memstoppos + 1), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM6:
            Infoboxprint(textUI(268));

            SPK(OneBigLineSprite).drawString((mempionly ? textUI(31) : textUI(30)), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM7:
            Infoboxprint(textUI(278));

            switch (memdoublepi) {
              case MEMPI_OFF: SPK(OneBigLineSprite).drawString(textUI(30), 135, 0); break;
              case MEMPI_RANGE: SPK(OneBigLineSprite).drawString(textUI(279), 135, 0); break;
              default: SPK(OneBigLineSprite).drawString(textUI(280), 135, 0); break;
            }
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM8:
            Infoboxprint(textUI(82));

            SPK(OneBigLineSprite).drawString(String(fmscansens), 135, 0);
            OneBigLineSprite.pushSprite(24, 118);
            break;

          case ITEM9:
            ClearPromptOpen(276);
            break;
        }
        break;
    }
    if (menuopen) CueMenuValue(audiofeedback);
  } else {
    if (menupage == DXMODE && menuoption == ITEM10 && clearconfirm && !cleardone) {
      cleardone = true;
      cueConfirm();
      ClearPopupRedraw(292);
      SPK(OneBigLineSprite).drawString(handleCreateNewLogbook() ? textUI(293) : textUI(294), 135, 0);
      OneBigLineSprite.pushSprite(24, 118);
      ClearPopupOK(130, 154);
      return;
    }
    if (menupage == AUTOMEM && menuoption == ITEM9 && clearconfirm && !cleardone) {
      cleardone = true;
      cueConfirm();
      ClearPopupRedraw(276);
      ClearMemoryRange(memstartpos, memstoppos);
      SPK(OneBigLineSprite).drawString(textUI(216), 135, 0);
      OneBigLineSprite.pushSprite(24, 118);
      switch (ThemeBase()) {
        case 7: OneBigLineSprite.pushImage(-11, -118, 292, 170, popupbackground_wo); break;
        default: OneBigLineSprite.pushImage(-11, -118, 292, 170, popupbackground); break;
      }
      SPK(OneBigLineSprite).drawString(String(memstartpos + 1) + " - " + String(memstoppos + 1) + " " + String(textUI(277)), 135, 0);
      OneBigLineSprite.pushSprite(24, 148);
      ClearPopupOK(240, 36);
      return;
    }
    if (menupage == AMSETTINGS && menuoption == ITEM10 && clearconfirm && !cleardone) {
      cleardone = true;
      cueConfirm();
      ClearPopupRedraw(352);
      WaitSetupControlsReleased();
      speechSayNow(speechTr("Downloading the schedule"));
      EibiProgress(0);
      ReleaseMainSprites();
#ifdef TEF_SPEECH
      bool voiceFreed = false;                                                                 // the tables need about 29 KB, 16 KB of it in one block:
      if (heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < 32768) {                         // with the voice and Wi-Fi there is not that much
        speechSayNow(speechTr("Downloading the schedule. The voice stops until the radio restarts."));
        voiceFreed = speechReleaseMemory();
      }
#endif
      bool ok = EibiDownload(EibiProgress);
#ifdef TEF_SPEECH
      if (voiceFreed) {                                                                        // the voice back: restart, and say how it went
        speechSetRestartMessage(ok ? speechTr("Schedule downloaded, ") + EibiSeason() : speechTr("Schedule download failed, error ") + String(EibiLastError()));
        delay(300);
        ESP.restart();
      }
#endif
      RestoreMainSprites();
      speechCaptureClear();
      speechCaptureAdd(ok ? speechTr("Schedule downloaded") : speechTr("Schedule download failed"));
      ClearPopupRedraw(352);
      if (ok) {
        SPK(OneBigLineSprite).drawString(EibiSeason(), 135, 0);
        OneBigLineSprite.pushSprite(24, 118);
        switch (ThemeBase()) {
          case 7: OneBigLineSprite.pushImage(-11, -118, 292, 170, popupbackground_wo); break;
          default: OneBigLineSprite.pushImage(-11, -118, 292, 170, popupbackground); break;
        }
        SPK(OneBigLineSprite).drawString(EibiUpdated(), 135, 0);
        OneBigLineSprite.pushSprite(24, 148);
        ClearPopupOK(240, 36);
      } else {
        SPK(OneBigLineSprite).drawString(textUI(354), 135, 0);
        OneBigLineSprite.pushSprite(24, 118);
        switch (ThemeBase()) {
          case 7: OneBigLineSprite.pushImage(-11, -118, 292, 170, popupbackground_wo); break;
          default: OneBigLineSprite.pushImage(-11, -118, 292, 170, popupbackground); break;
        }
        SPK(OneBigLineSprite).drawString(String(speechTr("Error ")) + String(EibiLastError()) + " " + (EibiErrorDetail().length() ? EibiErrorDetail() : String(EibiFreeBytes() / 1024) + speechTr(" kilobytes free")), 135, 0);
        OneBigLineSprite.pushSprite(24, 148);
        ClearPopupOK(240, 36);
      }
      return;
    }
    if (menupage == CONNECTIVITY && menuoption == ITEM2) {
      tryWiFi();
    }

    if (menupage == DISPLAYSETTINGS && menuoption == ITEM9 && ThemeMenuClose()) {             // The theme list ended on the editor
      menuopen = false;
      BuildMenu();
      return;
    }

    bool prompt = (menupage == DXMODE && menuoption == ITEM10) || (menupage == AUTOMEM && menuoption == ITEM9) || (menupage == AMSETTINGS && menuoption == ITEM10);
    if (prompt && !clearconfirm) cueBack(); else cueConfirm();                 // Answering No closes without doing anything
    menuopen = false;
    if (scanstart >= scanstop) scanstart = scanstop - 1;
    if (scanstop <= scanstart) scanstop = scanstart + 1;

    WaitSetupControlsReleased();
    BuildMenu();
    ReadConfirmedMenuItem();
  }
}

// The "Use squelch" item runs Off, On (potmeter), Auto and then Fixed -10..89 dBuV and Fixed ST
// as one scale (discussion #437), so the fixed level is set in the same item. squelchlevel holds
// the level plus 10 (0..99), 100 means ST.
byte SquelchMode() {
  if (autosquelch) return 2;
  if (fixedsquelch) return 3 + squelchlevel;
  return usesquelch ? 1 : 0;
}

void SetSquelchMode(byte mode) {
  autosquelch = mode == 2;
  fixedsquelch = mode >= 3;
  usesquelch = mode == 1 || fixedsquelch;
  if (fixedsquelch) squelchlevel = mode - 3;
}

int SquelchLevelValue() {                                                                       // Fixed squelch level in the internal Squelch scale
  return squelchlevel == 100 ? 920 : ((int)squelchlevel - 10) * 10;
}

// Draws the mode in PrimaryColor with the unit of a fixed level in ActiveColor, like the
// other level items. The pair is placed as one block at (x, y) with the given datum.
void DrawSquelchMode(TFT_eSprite &spr, int x, int y, uint8_t datum) {
  String text;
  String unittext;
  if (autosquelch) text = textUI(86);
  else if (!fixedsquelch) text = usesquelch ? textUI(31) : textUI(30);
  else if (squelchlevel == 100) text = String(textUI(357)) + " ST";
  else {
    int value = SquelchLevelValue();
    int shown;
    if (unit == 1) shown = ((value * 100) + 10875) / 1000;
    else if (unit == 2) shown = round((float(value) / 10.0 - 10.0 * log10(75) - 90.0) * 10.0) / 10;
    else shown = value / 10;
    text = String(textUI(357)) + " " + String(shown, DEC) + " ";
    unittext = unitString[unit];
  }

  int total = spr.textWidth(text) + spr.textWidth(unittext);
  int left = x;
  if (datum == TC_DATUM) left = x - total / 2;
  if (datum == TR_DATUM) left = x - total;
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
  spr.drawString(text, left, y);
  if (unittext.length()) {
    spr.setTextColor(ActiveColor, ActiveColorSmooth, false);
    spr.drawString(unittext, left + spr.textWidth(text), y);
  }
}

void Infoboxprint(const char* input) {
  speechCaptureAdd(input);   // inside a menu: read with the rest
#ifdef TEF_SPEECH
  if (!speechCapturing()) speak(input);
#endif
  String text = input;
  int newlineIndex = text.indexOf('\n');

  if (newlineIndex != -1) {
    String line1 = text.substring(0, newlineIndex);
    String line2 = text.substring(newlineIndex + 1);
    if (menu) {
      tftPrint(ACENTER, line1, 155, 48, ActiveColor, ActiveColorSmooth, 28);
      tftPrint(ACENTER, line2, 155, 78, ActiveColor, ActiveColorSmooth, 28);
    } else if (setupmode) {
      tftPrint(ACENTER, line1, 155, 40, ActiveColor, ActiveColorSmooth, 28);
      tftPrint(ACENTER, line2, 155, 70, ActiveColor, ActiveColorSmooth, 28);
    } else {
      FrequencySprite.drawString(line1, 100, 5);
      FrequencySprite.drawString(line2, 100, 25);
    }
  } else {
    if (menu) {
      tftPrint(ACENTER, text, 155, 78, ActiveColor, ActiveColorSmooth, 28);
    } else if (setupmode) {
      tftPrint(ACENTER, text, 155, 70, ActiveColor, ActiveColorSmooth, 28);
    } else {
      FrequencySprite.drawString(text, 100, 15);
    }
  }
}

String removeNewline(String inputString) {
  String outputString = "";
  for (int i = 0; i < inputString.length(); i++) {
    if (inputString[i] == '\n') {
      outputString += ' ';
    } else {
      outputString += inputString[i];
    }
  }
  return outputString;
}

// A button of the bandwidth selector. The picture is 70 x 30; a smaller button takes its four corners
void drawButton(const char* text, int x, int y, int w, int h, bool active, bool selected, bool showUnderline) {
#ifdef TEF_SPEECH
  SpeechCapture speechButton(selected);   // the focused button is read: label, and "on" when it is the current one
  if (selected) {
    String said = text;
    const bool toggle = said == "NR" || said == "REV" || said == "iMS" || said == "EQ";   // on / off switches: both states said
    if (said == "NR") said = speechTr("Noise reduction");
    else if (said == "REV") said = speechTr("Reverse");
    else if (said == "Upper SB") said = speechTr("Upper sideband");
    else if (said == "Lower SB") said = speechTr("Lower sideband");
    else if (said == "Both SB") said = speechTr("Both sidebands");
    else if (said == "AGC fast") said = speechTr("Automatic gain control, fast");
    else if (said == "AGC slow") said = speechTr("Automatic gain control, slow");
    else if (said == "Search") said = speechTr("Find and centre the decoder signal");
    else if (said == "45/170") said = String("45.45") + speechTr(" baud, shift ") + "170" + speechTr(" hertz");
    else if (said == "50/450") said = String("50") + speechTr(" baud, shift ") + "450" + speechTr(" hertz");
    else if (said == "75/170") said = String("75") + speechTr(" baud, shift ") + "170" + speechTr(" hertz");
    else if (said.endsWith(" Hz")) said = String(speechTr("Decoder tone, ")) + said.substring(0, said.length() - 3) + speechTr(" hertz");
    else if (said.length() && said[0] >= '0' && said[0] <= '9') said = String(speechTr("Filter width, ")) + said + speechTr(" kilohertz");
    else if (said == "Auto") said = speechTr("Automatic bandwidth");
    else if (said == "AM") said = speechTr("A M");
    else if (said == "SAM") said = speechTr("synchronous A M");
    else if (said == "USB") said = speechTr("U S B");
    else if (said == "LSB") said = speechTr("L S B");
    else if (said == "NFM") said = speechTr("narrow F M");
    else if (said == "WFM") said = speechTr("wide F M");
    else if (said == "CW") said = speechTr("C W");
    else if (said == "RTTY") said = speechTr("R T T Y");
    else if (said == "PSK") said = "P S K 31";
    speechCaptureAdd(active ? said + speechTr(", on") : toggle ? said + speechTr(", off") : said);
  }
  SpeechCapture speechButtonRest(false);   // the label drawn below is already said
#endif
  const uint16_t outline = selected ? PrimaryColor : BackgroundColor;
  tft.drawRect(x - 2, y - 2, w + 4, h + 4, outline);
  tft.drawRect(x - 1, y - 1, w + 2, h + 2, outline);

  const uint16_t *picture = ThemeBase() == 7 ? bwselector_wo : bwselector;
  if (w == 70 && h == 30) {
    tft.pushImage(x, y, 70, 30, picture);
  } else {
    const int left = w / 2, top = h / 2;
    for (byte corner = 0; corner < 4; corner++) {
      const bool right = corner & 1, low = corner & 2;
      tft.setViewport(x + (right ? left : 0), y + (low ? top : 0), right ? w - left : left, low ? h - top : top);
      tft.pushImage(right ? w - left - 70 : 0, low ? h - top - 30 : 0, 70, 30, picture);
    }
    tft.resetViewport();
  }

  int lineWidth = w / 2 - 6;                  // The line at the bottom: half the width, centred
  if (showUnderline) tft.fillRect(x + (w - lineWidth) / 2, y + h - 7, lineWidth, 4, active ? InsignificantColor : GreyoutColor);
  tftPrint(ACENTER, text, x + w / 2, y + h / 4 - 2, ActiveColor, ActiveColorSmooth, 16);
}

String shortLine(String text) {
  String tempText = text;

  if (PSSprite.textWidth(tempText + "...") > 155) {
    while (PSSprite.textWidth(tempText + "...") > 155 && tempText.length() > 0) {
      int lastCharIndex = tempText.length() - 1;
      while (lastCharIndex > 0 && (tempText[lastCharIndex] & 0xC0) == 0x80) {
        lastCharIndex--;                          // A UTF-8 character goes as a whole
      }
      tempText = tempText.substring(0, lastCharIndex);
    }
    text = tempText + "...";
  }
  return text;
}

// Startup-function settings shared by touch and physical controls.
// Edits are staged: OK applies, MODE cancels. Actions always start at No.
static byte setupValue;
static bool meterCalibrationActive;

#ifdef TEF_SPEECH
static bool IsSpeechPage(byte page) {
  return page == SPEECHSETTINGS || page == VOICESETTINGS || page == SPEECHDETAILSETTINGS;
}
bool IsSetupPage(byte page) {
  return page == DEVICESETTINGS || IsSpeechPage(page);
}
#else
bool IsSetupPage(byte page) {
  return page == DEVICESETTINGS;
}
#endif
int SetupMenuTitle(byte page) {
  if (page == DEVICESETTINGS) return 335;
#ifdef TEF_SPEECH
  if (page == SPEECHSETTINGS) return 1000;                // "SCREEN READER"
  if (page == VOICESETTINGS) return 1002;                 // "Voice"
  if (page == SPEECHDETAILSETTINGS) return 1004;          // "Speech detail"
#endif
  return 189 + page - 1;
}
enum DeviceRowId { DEV_MODEL, DEV_REVERSE, DEV_OPTICAL, DEV_INVERT, DEV_FLIP, DEV_ARS, DEV_METER, DEV_CALIBRATE, DEV_RESET, DEV_SPI, DEV_ABOUT, DEV_NONE };
static byte DeviceRow(byte item) {                       // Row id of the n-th row on the page, DEV_NONE past the end
#ifdef TEF_SPEECH
  if (IsSpeechPage(menupage)) return DEV_NONE;            // the screen reader pages share the editor, not these rows
#endif
  static const byte rows[] = {DEV_MODEL, DEV_REVERSE, DEV_OPTICAL, DEV_INVERT, DEV_FLIP, DEV_ARS, DEV_METER, DEV_CALIBRATE, DEV_RESET, DEV_SPI, DEV_ABOUT};
  for (byte r : rows) {
#ifdef ATTAKY
    if (r == DEV_CALIBRATE) continue;                                                          // The capacitive panel needs no calibration
#else
    if (r == DEV_CALIBRATE && hardwaremodel != PORTABLE_TOUCH_ILI9341) continue;
#endif
    if (r == DEV_SPI && !dynamicspi) continue;                                                 // Dynamic SPI speed only on hardware that supports it
    if (item == 0) return r;
    item--;
  }
  return DEV_NONE;
}
static byte DeviceItemCount() {
  byte n = 0;
  while (DeviceRow(n) != DEV_NONE) n++;
  return n;
}
static bool SetupIsAction(byte page, byte item) {        // yes / no prompts
  return page == DEVICESETTINGS && (DeviceRow(item) == DEV_CALIBRATE || DeviceRow(item) == DEV_RESET);
}
int SetupMenuLabel(byte page, byte item) {
  if (page == MAINSETTINGS && item == 0) return 334;
  static const int device[] = {108, 338, 339, 341, 340, 350, 342, 283, 343, 81, 70};
  if (page == DEVICESETTINGS && DeviceRow(item) != DEV_NONE) return device[DeviceRow(item)];
#ifdef TEF_SPEECH
  static const int speechPage[] = {1001, 1002, 1003, 1004, 1005, 1006, 1007, 1008, 1033, 1034};
  static const int voicePage[] = {1009, 1010, 1011, 1012, 1013, 1014};
  static const int detailPage[] = {1004, 1015, 1016, 1035};
  if (page == SPEECHSETTINGS && item < 10) return speechPage[item];
  if (page == VOICESETTINGS && item < 6) return voicePage[item];
  if (page == SPEECHDETAILSETTINGS && item < 4) return detailPage[item];
#endif
  return 0;
}
static byte SetupCurrentValue(byte page, byte item) {
#ifdef TEF_SPEECH
  if (page == SPEECHSETTINGS) {
    switch (item) {
      case 0: return speechEnabled();
      case 2: return screenDarkSet;
      case 4: return speechSignalAfterTune;
      case 5: return speechHourly;
      case 6: return speechAutoRT;
      case 7: return speechTuneDelayIdx;
      case 8: return speechTrafficAnnouncements;
      case 9: return speechCoChannelAnnouncements;
    }
  }
  if (page == VOICESETTINGS) {
    switch (item) {
      case 0: return speechLanguage();
      case 1: return speechVariant();
      case 2: return speechRateIndex(speechRate());
      case 3: return speechPitch() / 10;
      case 4: return speechRange() / 10;
      case 5: return speechVolumeIndex(speechVolume());
    }
  }
  if (page == SPEECHDETAILSETTINGS) {
    switch (item) {
      case 0: return speechBrief;
      case 1: return speechHints;
      case 2: return speechReadDigits;
      case 3: return speechDecodedAuto;
    }
  }
#endif
  if (page == DEVICESETTINGS) {
    switch (DeviceRow(item)) {
      case DEV_MODEL: return hardwaremodel;
      case DEV_REVERSE: return rotarymode;
      case DEV_OPTICAL: return optenc;
      case DEV_INVERT: return invertdisplay;
      case DEV_FLIP: return displayflip;
      case DEV_ARS: return arsdisplay;
      case DEV_SPI: return spispeed;
    }
  }
  return 0;
}
static String SetupValueText(byte page, byte item, byte value) {
#ifdef TEF_SPEECH
  if (page == VOICESETTINGS && item == 0) return textUI(1023 + value);                       // English / Polish / Lietuviu
  if (page == VOICESETTINGS && item == 1) {
    if (speechLanguage() == SPEECH_LANG_LITHUANIAN) return textUI(1028);
    return textUI(1028);                                                                     // speech build: Max only
  }
  if (page == VOICESETTINGS && item == 2) return String(speechRates[value]) + " WPM";
  if (page == VOICESETTINGS && (item == 3 || item == 4)) return String(value * 10);
  if (page == VOICESETTINGS && item == 5) return String(speechVolumes[value]) + "%";
  if (page == SPEECHSETTINGS && item == 7) return textUI(1019 + value);                      // three delays, then On request
  if (page == SPEECHDETAILSETTINGS && item == 0) return textUI(value ? 1018 : 1017);         // Brief / Full
#endif
  if (page == DEVICESETTINGS && DeviceRow(item) == DEV_MODEL) return textUI(109 + value);
  if (SetupIsAction(page, item)) return textUI(value ? 345 : 344);
  if (page == DEVICESETTINGS && DeviceRow(item) == DEV_METER) return textUI(349);
  if (page == DEVICESETTINGS && DeviceRow(item) == DEV_SPI) {
    if (value == SPI_SPEED_AUTO) return textUI(86);
    if (value == SPI_SPEED_DEFAULT) return String(textUI(204)) + " " + String(SPI_FREQUENCY / 1000000, DEC) + " MHz";
    return String(value * 10, DEC) + " MHz";
  }
  return textUI(value ? 31 : 30);
}
String SetupMenuValue(byte page, byte item) {
#ifdef TEF_SPEECH
  if (page == SPEECHSETTINGS && (item == 1 || item == 3)) return ">";
#endif
  if (!IsSetupPage(page) || SetupIsAction(page, item) || DeviceRow(item) == DEV_METER || DeviceRow(item) == DEV_ABOUT) return "";
  return SetupValueText(page, item, SetupCurrentValue(page, item));
}
static void DrawSetupValue() {
  switch (ThemeBase()) {
    case 7: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground_wo); break;
    default: OneBigLineSprite.pushImage(-11, -88, 292, 170, popupbackground); break;
  }
  OneBigLineSprite.setTextColor(PrimaryColor, PrimaryColorSmooth, false);
  OneBigLineSprite.setTextDatum(TC_DATUM);
  SPK(OneBigLineSprite).drawString(SetupValueText(menupage, menuitem, setupValue), 135, 0);
#ifdef TEF_SPEECH
  if (menupage == SPEECHDETAILSETTINGS && menuitem == 0) {
    speechCaptureAdd(speechTr(setupValue ? "Without menu position and programme type" : "With menu position and programme type"));
  }
#endif
  OneBigLineSprite.pushSprite(24, 118);
}
String FitSetupText(String text, int width) {
  if (FullLineSprite.textWidth(text) <= width) return text;
  while (text.length() && FullLineSprite.textWidth(text + "...") > width) {
    int last = text.length() - 1;
    while (last > 0 && (static_cast<unsigned char>(text[last]) & 0xC0) == 0x80) --last;
    text.remove(last);
  }
  return text + "...";
}
void DrawSetupTitle(String text, int y, int color, int smoothColor) {
  text.replace("\n", " ");
  // OneBigLineSprite has the same 28 px font as the existing popup titles.
  int split = -1;
  if (OneBigLineSprite.textWidth(text) > 270) {
    split = text.length();
    while (split > 0 && OneBigLineSprite.textWidth(text.substring(0, split)) > 270) {
      --split;
      while (split > 0 && (static_cast<unsigned char>(text[split]) & 0xC0) == 0x80) --split;
    }
    int space = text.lastIndexOf(' ', split);
    if (space > 0) split = space;
  }
  if (split >= 0) {
    tftPrint(ACENTER, text.substring(0, split), 155, y, color, smoothColor, 28);
    int next = split;
    if (text[next] == ' ') ++next;
    tftPrint(ACENTER, text.substring(next), 155, y + 30, color, smoothColor, 28);
  } else {
    tftPrint(ACENTER, text, 155, y + 30, color, smoothColor, 28);
  }
}
void SetupPrompt(int label) {
  // Clear only the title band: a one-line prompt sits on the second row of a two-line one,
  // so the texts would overlap (issue #968)
  tft.setViewport(13, 30, 292, 88);
  tft.pushImage(0, 0, 292, 170, ThemeBase() == 7 ? popupbackground_wo : popupbackground);
  tft.resetViewport();
  DrawSetupTitle(textUI(label), 48, ActiveColor, ActiveColorSmooth);
}
void DrawTouchCalibrationScreen() {
  tft.fillScreen(BackgroundColor);
  // Keep both texts clear of the four 31 x 31 calibration targets.
  DrawSetupTitle(textUI(283), 45, PrimaryColor, PrimaryColorSmooth);
  DrawSetupTitle(textUI(282), 120, ActiveColor, ActiveColorSmooth);
}
static byte SetupValueCount() {
#ifdef TEF_SPEECH
  if (menupage == VOICESETTINGS) {
    switch (menuitem) {
      case 0: return SPEECH_LANGUAGE_COUNT;
      case 1: { byte n = speechVariantCount(); return n ? n : 1; }
      case 2: return SPEECH_RATE_COUNT;
      case 3: case 4: return 11;
      case 5: return SPEECH_VOLUME_COUNT;
    }
  }
  if (menupage == SPEECHSETTINGS && menuitem == 7) return 4;
  if (IsSpeechPage(menupage)) return 2;
#endif
  if (DeviceRow(menuitem) == DEV_MODEL) return RADIO_HARDWARE_CNT;
  if (DeviceRow(menuitem) == DEV_SPI) return SPI_SPEED_COUNT;
  return 2;
}
static void CueSetupValue() {
  if (meterCalibrationActive) return;
  const byte count = SetupValueCount();
#ifdef TEF_SPEECH
  if (count == 2 && menupage != VOICESETTINGS) cueOnOff(setupValue); else cuePosition(setupValue, count);
#else
  if (count == 2) cueOnOff(setupValue); else cuePosition(setupValue, count);
#endif
}
// Read-only diagnostics. Sample only on entry or a deliberate encoder step;
// no periodic redraw/speech allocations while the user is listening.
static bool aboutShown;
static byte systemInfoRow;
static const char *const systemInfoLabels[] = {
  "Firmware version", "Processor", "Physical Flash", "Firmware used",
  "Firmware partition free", "RAM heap total", "RAM heap used", "RAM heap free",
  "Largest free RAM block", "Lowest free RAM since boot", "PSRAM total",
  "PSRAM free", "File storage total", "File storage used", "File storage free",
  "TTS stack minimum free", "Uptime", "Authors"
};
static constexpr byte SYSTEM_INFO_COUNT = sizeof(systemInfoLabels) / sizeof(systemInfoLabels[0]);
static String SystemBytes(size_t bytes) {
  // Bytes avoid rounding small, diagnostically important blocks to zero.
  return String((unsigned long)bytes) + speechTr(" bytes");
}
static String SystemInfoValue(byte row) {
  constexpr uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  switch (row) {
    case 0: return VERSION;
    case 1: return ESP.getChipModel() + String(", ") + String(ESP.getCpuFreqMHz()) + " MHz";
    case 2: return SystemBytes(ESP.getFlashChipSize());
    case 3: return SystemBytes(ESP.getSketchSize());
    case 4: {
      const esp_partition_t *app = esp_ota_get_running_partition();
      if (!app) return speechTr("unavailable");
      const size_t used = ESP.getSketchSize();
      return SystemBytes(app->size > used ? app->size - used : 0);
    }
    case 5: return SystemBytes(heap_caps_get_total_size(caps));
    case 6: {
      const size_t total = heap_caps_get_total_size(caps);
      const size_t free = heap_caps_get_free_size(caps);
      return SystemBytes(total > free ? total - free : 0);
    }
    case 7: return SystemBytes(heap_caps_get_free_size(caps));
    case 8: return SystemBytes(heap_caps_get_largest_free_block(caps));
    case 9: return SystemBytes(heap_caps_get_minimum_free_size(caps));
    case 10: return ESP.getPsramSize() ? SystemBytes(ESP.getPsramSize()) : String(speechTr("not installed"));
    case 11: return ESP.getPsramSize() ? SystemBytes(ESP.getFreePsram()) : String(speechTr("not installed"));
    case 12: return SPIFFS.totalBytes() ? SystemBytes(SPIFFS.totalBytes()) : String(speechTr("unavailable"));
    case 13: return SPIFFS.totalBytes() ? SystemBytes(SPIFFS.usedBytes()) : String(speechTr("unavailable"));
    case 14: {
      const size_t total = SPIFFS.totalBytes();
      const size_t used = SPIFFS.usedBytes();
      return total ? SystemBytes(total > used ? total - used : 0) : String(speechTr("unavailable"));
    }
    case 15: {
      const unsigned free = speechStackLeft();
      return free ? SystemBytes(free) : String(speechTr("unavailable"));
    }
    case 16: {
      const uint64_t minutes = esp_timer_get_time() / 60000000ULL;
      return String((unsigned long)(minutes / 60)) + speechTr(" hours, ") + String((unsigned)(minutes % 60)) + speechTr(" minutes");
    }
    case 17: return "PE5PVB, TEFAccessible";
  }
  return speechTr("unavailable");
}
static void DrawSystemInfo(bool opening) {
  // Read before allocating the display/speech Strings so RAM values measure the
  // running radio, rather than this page's temporary formatting buffers.
  const String value = SystemInfoValue(systemInfoRow);
  const String label = speechTr(systemInfoLabels[systemInfoRow]);
  {
    SpeechCapture noDrawSpeech(false);
    tft.drawRoundRect(10, 6, 300, 230, 5, ActiveColor);
    tft.fillRoundRect(12, 8, 296, 226, 5, BackgroundColor);
    tftPrint(ACENTER, textUI(70), 160, 14, ActiveColor, ActiveColorSmooth, 16);
    tftPrint(ACENTER, String(systemInfoRow + 1) + " / " + String(SYSTEM_INFO_COUNT), 160, 40, PrimaryColor, PrimaryColorSmooth, 16);
    DrawSetupTitle(label, 43, PrimaryColor, PrimaryColorSmooth);
    tftPrint(ACENTER, value, 160, 122, ActiveColor, ActiveColorSmooth, 16);
    showMenuOpenTouchButtons();
    tftPrint(ACENTER, speechTr("Turn to browse, press to return"), 160, 210, PrimaryColor, PrimaryColorSmooth, 16);
  }
  speechCaptureClear();
  if (opening) speechCaptureAdd(textUI(70));
  speechCaptureAdd(label + ", " + value);
}
// Kept for the existing loop hook; system information is refreshed on demand.
void AboutTick() {}
static void ShowAbout() {
  systemInfoRow = 0;
  aboutShown = true;
  DrawSystemInfo(true);
}
static void AdjustSystemInfo(bool dir) {
  if (!aboutShown) return;
  systemInfoRow = (systemInfoRow + (dir ? 1 : SYSTEM_INFO_COUNT - 1)) % SYSTEM_INFO_COUNT;
  DrawSystemInfo(false);
  cuePosition(systemInfoRow, SYSTEM_INFO_COUNT);
}

void OpenSetupMenu() {
  if (!SetupMenuLabel(menupage, menuitem)) return;
  setupValue = SetupCurrentValue(menupage, menuitem);
  menuopen = true;
  cueOpen();
  if (DeviceRow(menuitem) == DEV_ABOUT) {
    ShowAbout();
    return;
  }
  tft.pushImage(13, 30, 292, 170, ThemeBase() == 7 ? popupbackground_wo : popupbackground);
  showMenuOpenTouchButtons();
  int label = SetupMenuLabel(menupage, menuitem);
  if (DeviceRow(menuitem) == DEV_CALIBRATE) label = 346;
  if (DeviceRow(menuitem) == DEV_RESET) label = 347;
  SetupPrompt(label);
  if (DeviceRow(menuitem) == DEV_METER) {
    meterCalibrationActive = true;
    analogWrite(SMETERPIN, 511);
  }
  DrawSetupValue();
  CueSetupValue();
}
void AdjustSetupMenu(bool dir) {
  if (DeviceRow(menuitem) == DEV_ABOUT) {
    AdjustSystemInfo(dir);
    return;
  }
  if (meterCalibrationActive) return;
  const byte count = SetupValueCount();
#ifdef TEF_SPEECH
  if (menupage == VOICESETTINGS && menuitem == 5) setupValue = constrain(int(setupValue) + (dir ? 1 : -1), 0, int(count) - 1);
  else
#endif
  setupValue = (setupValue + (dir ? 1 : count - 1)) % count;
#ifdef TEF_SPEECH
  if (menupage == VOICESETTINGS) {                         // heard straight away; MODE drops it again
    if (menuitem == 2) speechSetRate(speechRates[setupValue]);
    if (menuitem == 3) speechSetPitch(setupValue * 10);
    if (menuitem == 4) speechSetRange(setupValue * 10);
    if (menuitem == 5) speechSetVolume(speechVolumes[setupValue]);
  }
#endif
  DrawSetupValue();
  CueSetupValue();
}
void CancelSetupMenu() {
#ifdef TEF_SPEECH
  if (menupage == VOICESETTINGS) {                         // a value tried while browsing is dropped unless accepted
    speechSetRate(speechSavedRate());
    speechRestoreVolume();
    speechRestoreProsody();
  }
#endif
  aboutShown = false;
  if (meterCalibrationActive) analogWrite(SMETERPIN, 0);
  meterCalibrationActive = false;
  setupValue = 0;
}
void AcceptSetupMenu() {
  if (!SetupMenuLabel(menupage, menuitem)) {
    CancelSetupMenu();
    menuopen = false;
    BuildMenu();
    return;
  }
  WaitSetupControlsReleased();
#ifdef TEF_SPEECH
  const bool disablingSpeech = menupage == SPEECHSETTINGS && menuitem == 0 && !setupValue && speechEnabled();
#else
  const bool disablingSpeech = false;
#endif
  if (disablingSpeech) { speechCaptureClear(); speechSayNow(String(textUI(SetupMenuLabel(menupage, menuitem))) + ", " + textUI(30)); }
#ifdef TEF_SPEECH
  if (menupage == SPEECHSETTINGS) {
    switch (menuitem) {
      case 0: speechSetEnabled(setupValue); speechSaveEnabled(); applyScreenDark(); break;
      case 2: screenDarkSet = setupValue; saveScreenDark(); applyScreenDark(); break;
      case 4: speechSignalAfterTune = setupValue; speechExtraSave(); break;
      case 5: speechHourly = setupValue; speechExtraSave(); break;
      case 6: speechAutoRT = setupValue; speechExtraSave(); break;
      case 7: speechTuneDelayIdx = setupValue; speechExtraSave(); break;
      case 8: speechTrafficAnnouncements = setupValue; speechExtraSave(); break;
      case 9: speechCoChannelAnnouncements = setupValue; speechExtraSave(); break;
    }
  } else if (menupage == SPEECHDETAILSETTINGS) {
    if (menuitem == 0) speechBrief = setupValue;
    else if (menuitem == 1) speechHints = setupValue;
    else if (menuitem == 2) speechReadDigits = setupValue;
    else if (menuitem == 3) speechDecodedAuto = setupValue;
    speechExtraSave();
  } else if (menupage == VOICESETTINGS) {
    switch (menuitem) {
      case 0: speechSetLanguage(static_cast<SpeechLanguage>(setupValue)); break;
      case 1: speechSetVariant(static_cast<SpeechVariant>(setupValue)); break;
      case 2: speechSetRate(speechRates[setupValue]); break;
      case 3: speechSetPitch(setupValue * 10); break;
      case 4: speechSetRange(setupValue * 10); break;
      case 5: speechSetVolume(speechVolumes[setupValue]); break;
    }
    speechSaveSettings();                                  // also makes these the values MODE goes back to
  }
#endif
  if (menupage == DEVICESETTINGS) {
    switch (DeviceRow(menuitem)) {
      case DEV_MODEL: hardwaremodel = setupValue; break;
      case DEV_REVERSE:
        rotarymode = setupValue;
        EEPROM.writeByte(EE_BYTE_ROTARYMODE, rotarymode);
        EEPROM.commit();
        break;
      case DEV_OPTICAL:
        optenc = setupValue;
        EEPROM.writeByte(EE_BYTE_OPTENC, optenc);
        EEPROM.commit();
        break;
      case DEV_INVERT:
        invertdisplay = setupValue;
        tft.invertDisplay(!invertdisplay);
        EEPROM.writeByte(EE_BYTE_INVERTDISPLAY, invertdisplay);
        EEPROM.commit();
        break;
      case DEV_FLIP: ApplyScreenFlip(setupValue); break;
      case DEV_ARS: ApplyArsDisplay(setupValue); break;
      case DEV_CALIBRATE:
        if (setupValue && hardwaremodel == PORTABLE_TOUCH_ILI9341) RunTouchCalibration();
        break;
      case DEV_SPI:
        spispeed = setupValue;
#ifdef DYNAMIC_SPI_SPEED
        if (spispeed == SPI_SPEED_DEFAULT) {
          tft.setSPISpeed(SPI_FREQUENCY / 1000000);
        } else if (spispeed == SPI_SPEED_AUTO) {
          setAutoSpeedSPI();
        } else {
          tft.setSPISpeed(spispeed * 10);
        }
#endif
        EEPROM.writeByte(EE_BYTE_SPISPEED, spispeed);
        EEPROM.commit();
        break;
      case DEV_RESET:
        if (setupValue) {
          SetupPrompt(348);
          WaitSetupControlsReleased();
          DefaultSettings(); // Same complete reset (including presets) as BW + encoder at boot.
          ESP.restart();
          return;
        }
        break;
    }
  }
  cueConfirm();
  CancelSetupMenu();
  menuopen = false;
  BuildMenu();
  if (disablingSpeech) speechCaptureClear(); else ReadConfirmedMenuItem();
}
void BackSetupMenu() {
  cueBack();
  CancelSetupMenu();
  if (menuopen) {
    menuopen = false;
#ifdef TEF_SPEECH
  } else if (menupage == VOICESETTINGS || menupage == SPEECHDETAILSETTINGS) {
    menuitem = menupage == VOICESETTINGS ? 1 : 3;          // back on the row that opened it
    menuoption = ITEM1 + menuitem * ITEM_GAP;
    menupage = SPEECHSETTINGS;
    submenu = true;
  } else if (menupage == SPEECHSETTINGS) {
    menuitem = 9;                                          // the main menu, on "Screen reader"
    menuoption = ITEM10;
    menupage = INDEX;
    submenu = false;
#endif
  } else {
    menuitem = 0;
    menuoption = ITEM1;
    menupage = MAINSETTINGS;
    submenu = true;
  }
  BuildMenu();
}
