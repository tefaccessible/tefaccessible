#!/usr/bin/env python3
"""Host regression tests of actual selector/CUE routines, with hardware stubs."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
ino = (root / "TEF6686_ESP32.ino").read_text()
gui = (root / "src/gui.cpp").read_text()
cues = (root / "src/audiocues.cpp").read_text()
constants = (root / "src/constants.h").read_text()
touch = (root / "src/touch.cpp").read_text()


def section(source, start, end):
    a = source.index(start)
    return source[a:source.index(end, a)]


# The renderers must not queue competing announcements.
assert "SpeechCapture" not in section(gui, "void showFreqBandPicker() {", "static byte DeviceItemCount();")
assert "SpeechCapture" not in section(gui, "void drawButton(const char* text", "String shortLine(")
assert "BWSelectorSpeakFocus(false)" in section(touch, "if (BWtune) {", "if (freqBandPicker) {")
assert "cueBackspace();" in section(ino, "void FreqInputBackspace() {", "void FreqInputAction(")

stubs = r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <iostream>
#include <string>
#include <vector>
using byte = uint8_t;
using std::min;
template<class T, class A, class B> T constrain(T v, A lo, B hi) {
  return std::max(T(lo), std::min(v, T(hi)));
}
class String : public std::string {
public:
  using std::string::string;
  String() = default;
  String(const std::string& s) : std::string(s) {}
  String(int v, int = 10) : std::string(std::to_string(v)) {}
  String(unsigned int v) : std::string(std::to_string(v)) {}
};
static std::vector<std::string> events;
static bool enabled, speechBrief;
#ifdef TEF_SPEECH
static bool speechEnabled() { return enabled; }
static const char* speechTr(const char* text) { return text; }
static void speak(const String& text) { if (enabled) events.push_back("say:" + text); }
static void speechCaptureAdd(const String& text) { if (enabled) events.push_back("capture:" + text); }
#else
#define speechCaptureAdd(...) ((void)0)
#endif
static byte audiofeedback = 1;
static bool setupmode = false;
static constexpr int AUDIO_OFF=0, AUDIO_MORSE=2;
static void morseStop() {}
static void delay(int) {}
static void morseSend(const String&) {}
static constexpr int BASE_ILI9341=0, PORTABLE_TOUCH_ILI9341=2, DP666=1;
static constexpr byte BAND_OIRT=0, BAND_FM=1, BAND_GAP=2, BAND_LW=3, BAND_MW=4, BAND_SW=5, BAND_AIR=6;
enum : byte { DEMOD_AM, DEMOD_USB, DEMOD_LSB, DEMOD_NFM, DEMOD_CW, DEMOD_RTTY, DEMOD_SAM, DEMOD_WFM, DEMOD_PSK };
#define AM_FILTERS 14
struct Radio {
  bool mute=false, nr=false, cwReverse=false, toneFilter=true;
  byte demod=0, demodAIR=0, demodLM=0, samSide=0;
  int cwPitch=700, rttyShift=170;
  byte underscore=0;
  struct { byte region=0, fastps=0, PICTlock=0; bool filter=false, pierrors=false, rtbuffer=false, sortaf=false; } rds;
  void tone(int ms, int, int hz) { events.push_back("tone:"+std::to_string(ms)+":"+std::to_string(hz)); }
  void setMute() {}
  bool hasToneFilter() { return toneFilter; }
  unsigned amFilterWidth(byte i) { static unsigned w[]={0,30,40,60,80,10,15,20,35,45,50,70,90,100,120}; return w[i]; }
  void setSSBAGC(bool) { events.push_back("agc"); }
} radio;
static const int rttyShifts[] = {170,450,170};
static byte band, hardwaremodel, BWset, BWsettemp, BWsetOpen, iMSset, EQset, iMSsetOpen, EQsetOpen, iMSEQ;
static byte BWsets[2][2], BWsetsOpen[2][2], demodOpen, rttyMode, rttyModeOpen, samSideOpen;
static bool nrOpen, finestepOpen, finestep, cwReverseOpen, rttyReverse, rttyReverseOpen, agcFast, agcFastOpen;
static int pitchOpen, freq_in, rotary, writes, previews, applied;
static bool BWtune, XDRGTKUSB, XDRGTKTCP, advancedRDS, afscreen;
static byte& Demod() { return radio.demod; }
static byte& BWsetOfBand() { return BWsets[0][0]; }
static bool CWActive() { return Demod()==DEMOD_CW; }
static bool SSBActive() { return Demod()==DEMOD_USB || Demod()==DEMOD_LSB || CWActive() || Demod()==DEMOD_RTTY || Demod()==DEMOD_PSK; }
static bool TextActive() { return CWActive() || Demod()==DEMOD_RTTY || Demod()==DEMOD_PSK; }
static byte SelectorMode(byte i) { return i < 8 ? i : 255; }
static void RetuneAM() { events.push_back("retune"); }
static void doBW() { ++previews; if (band>BAND_GAP) BWsetOfBand()=BWset; if(!BWtune) ++writes; events.push_back("preview"); }
static void SaveBWsets() { ++writes; }
static void updateiMS() {}
static void updateEQ() {}
static void DataPrint(const String&) {}
static void BuildDisplay() {}
static void SelectBand() { ++writes; }
static void BuildAdvancedRDS() {}
static void BuildAFScreen() {}
static void CWZeroBeat() { events.push_back("search"); }
struct Storage { void writeByte(int,int){++writes;} void commit(){++writes;} } EEPROM;
enum { EE_BYTE_IMSSET, EE_BYTE_EQSET, EE_BYTE_CWPITCH, EE_BYTE_CWREVERSE, EE_BYTE_RTTYREVERSE,
       EE_BYTE_AGC_FAST, EE_BYTE_NR, EE_BYTE_SAM_SIDE, EE_BYTE_RTTY_MODE,
       EE_BYTE_AMDEMOD, EE_BYTE_AIRDEMOD, EE_BYTE_LMDEMOD };
void BWSelectorPositionCue();
void BWSelectorSpeakFocus(bool);
void BWSelectorClose(bool);
byte BWPosition(byte);
static void BuildBWSelector() { BWsettemp=BWPosition(BWset); }
static void drawBWButton(byte, bool) { events.push_back("draw"); }
static bool aftest, freqBandPicker, freqkeypadtune, fullsearchrds;
static uint32_t aftimer;
static uint32_t millis() { return 100; }
#define FREQ_INPUT_BANDS 6
static byte freqPickerCount, freqPickerSel, freqPickerBands[6], freqInputBand;
static int freqPickerFreqs[6];
static const byte freqInputBands[] = {BAND_OIRT,BAND_FM,BAND_LW,BAND_MW,BAND_SW,BAND_AIR};
static bool FreqInputControlVisible(byte i) { return i!=0 && i!=5; }
static void showFreqInputStatus() { events.push_back("draw"); }
static void BuildFreqBandPicker() { events.push_back("draw"); }
static void showFreqBandPicker() { events.push_back("draw"); }
static void EdgeBeeper() { events.push_back("edge"); }
static void RDSSpyReset() {}
static void ApplyBandMatch(byte b, int f) { band=b; applied=f; }
static byte FindBandMatches(int f, byte* bands, int* freqs) {
  if(f!=9680) return 0;
  bands[0]=BAND_FM; freqs[0]=9680; bands[1]=BAND_SW; freqs[1]=9680; return 2;
}
#ifdef TEF_SPEECH
static const char* speechBandName(byte b) { return b==BAND_SW?"SW":b==BAND_FM?"FM":"other"; }
static String speechBandMatchText(byte b,int f) { return String(speechBandName(b))+" "+String(f); }
static String speechFreqInputText() { return String(freq_in); }
#endif
'''
# The stub declaration for radio includes the normally upstream RDS clear call
# used in the rejected-frequency path.  Keep it as a no-op on the host.
stubs = stubs.replace("  void setMute() {}", "  void setMute() {}\n  void clearRDS(bool) {}")
# Common test hooks let the standard build compile out all speech arguments.
stubs += r'''
#ifndef TEF_SPEECH
#define speak(...) ((void)0)
#endif
static uint32_t tottimer, screensavertimer;

enum { MAINSETTINGS, AUDIOSETTINGS, DISPLAYSETTINGS, RDSSETTINGS, FMSETTINGS,
       AMSETTINGS, CONNECTIVITY, DXMODE, AUTOMEM, DEVICESETTINGS, VOICESETTINGS, SPEECHSETTINGS, SPEECHDETAILSETTINGS };
enum { ITEM1, ITEM2, ITEM3, ITEM4, ITEM5, ITEM6, ITEM7, ITEM8, ITEM9, ITEM10 };
enum { FM_BAND_CNT=4, DEEMPHASIS_COUNT=3, RADIO_POWER_MODE_CNT=4, RADIO_BATTERY_CNT=3,
       THEME_EDITOR=17, SQUELCH_MODE_COUNT=104, SPEECH_LANGUAGE_COUNT=3 };
static byte menupage, menuoption, menuitem, tot, bandFM, bandAM, longbandpress, audiomode, fmdeemphasis,
       language, screensaverset, poweroptions, batteryoptions, unit, CurrentTheme, freqfont, showrdserrors, af,
       showlongps, fmdefaultstepsize, USBmode, scancancel, memdoublepi, squelchlevel, setupValue, setupChoices=2;
static bool touchrotating, pisquelch, showmodulation, showclock, eontaswitch, softmutefm, hasFMSI, fmsi,
       softmuteam, showSWMIBand, lwmwstepsize, clearconfirm, wifi, XDRGTKMuteScreen, autoDST, clockampm,
       scanmem, scanmute, autolog, scanholdonsignal, mempionly, autosquelch, fixedsquelch, usesquelch, meterCalibrationActive;
static const byte screensaverOptions[5]={0,3,10,30,60};
static const char* const unitString[]={"dBuV","dBf","dBm"};
static const char* const FreqFont[]={"A","B","C","D"};
static constexpr byte language_totalnumber=12;
static byte AMBandChoices() { return 8; }
static byte menuLanguageIndex(byte code) { return code==0x4c?2:code==2?1:0; }
static byte SetupValueCount() { return setupChoices; }
static constexpr int PrimaryColor=1, PrimaryColorSmooth=2, ActiveColor=3, ActiveColorSmooth=4, TL_DATUM=1, TC_DATUM=2, TR_DATUM=3, DEC=10;
struct TFT_eSprite {
  int textWidth(const String& t) { return t.size(); }
  void setTextDatum(int) {}
  void setTextColor(int,int,bool) {}
  void drawString(const String& t,int,int) { events.push_back("draw:"+t); }
};
static const char* textUI(int index) {
  switch(index) { case 86: return "Auto"; case 31:return "On"; case 30:return "Off"; case 357:return "Fixed"; }
  return "label";
}
'''

parts = [
    section(constants, "#define FM_FILTERS", "// Memory channel database"),
    section(cues, "static const int8_t CUE_LEVEL", "// Morse player."),
    section(ino, "void BWSelectorOpen() {", "void RetuneAM() {"),
    section(ino, "static const byte amFilterOrder", "// Where a button is."),
    section(ino, "enum { OPTION_NONE", "// Tunes a CW or PSK31 signal"),
    section(ino, "const char *BWLabelAM(byte filter)", "// One button of the selector"),
    "#ifdef TEF_SPEECH\n" + section(ino, "static String speechDemodName(byte mode)", "static String speechDemodText()") + "#endif\n",
    section(ino, "void BWSelectorSpeakFocus(bool opening)", "void doTuneMode() {"),
    section(ino, "static void SpeakFreqPickerFocus(bool opening)", "void OpenFreqInput("),
    section(ino, "void FreqPickerMove(bool dir)", "void FreqKeypadConfirm()"),
    section(ino, "void FreqInputBackspace()", "// Activates a control"),
    section(ino, "void FreqInputCycleBand()", "void NumpadBackspace()"),
    section(gui, "byte SquelchMode() {", "void Infoboxprint("),
    section(gui, "static bool CueMenuChoice(", "// Band edge in 0.1 MHz"),
    section(gui, "static void CueSetupValue() {", "// Read-only diagnostics."),
]
# BWOptionLabel is purely visual, unlike BWOptionActive. Exclude unused drawing
# helpers from this host translation unit.
parts = [p.replace(section(p, "static String BWOptionLabel", "static bool BWOptionActive"), "")
         if "static String BWOptionLabel" in p else p for p in parts]

tests = r'''
static void expect(std::initializer_list<std::string> wanted) {
  std::vector<std::string> v;
  for (auto e : events) if (e!="draw" && e!="preview" && e!="retune" && e!="agc") v.push_back(e);
  if(v!=std::vector<std::string>(wanted)) {
    for(auto e:v) std::cerr<<e<<'\n';
    std::abort();
  }
  events.clear();
}
static void expectFocus(std::initializer_list<std::string> tones, const char* phrase) {
  std::vector<std::string> v(tones);
#ifdef TEF_SPEECH
  if(enabled && phrase) v.push_back(std::string("say:")+phrase);
#else
  (void)phrase;
#endif
  std::vector<std::string> got;
  for(auto e:events) if(e!="draw" && e!="preview" && e!="retune" && e!="agc") got.push_back(e);
  if(got!=v) { for(auto e:got) std::cerr<<e<<'\n'; std::abort(); }
  events.clear();
}
static std::string pos(unsigned i,unsigned n) { return "tone:25:"+std::to_string(n>1?600+1200*i/(n-1):1200); }
static void reset(bool speech,byte b=BAND_FM) {
  enabled=speech; speechBrief=false; audiofeedback=1; setupmode=false;
  events.clear(); band=b; hardwaremodel=DP666; BWset=band==BAND_FM?21:1; BWsettemp=0;
  BWsets[0][0]=BWset; BWtune=false; radio=Radio{}; iMSset=EQset=0; rttyMode=0;
  agcFast=rttyReverse=finestep=false; freq_in=rotary=writes=previews=applied=0;
  freqPickerCount=0; freqPickerSel=0; freqBandPicker=freqkeypadtune=false;
}
static void bw(bool speech) {
  reset(speech); BWSelectorOpen();
  assert(BWtune && BWsettemp==1 && BWsetOpen==21 && previews==0 && writes==0);
  expectFocus({"tone:35:800","tone:45:1200",pos(0,25)},"Bandwidth, Filter width, 28 kilohertz, selected");
  BWSelectorMove(false);  // DP-666 forward
  assert(BWsettemp==2 && BWset==20 && previews==1 && writes==0);
  expectFocus({pos(1,25)},"Filter width, 32 kilohertz, selected");
  BWSelectorMove(true);
  assert(BWsettemp==1 && BWset==21);
  expectFocus({pos(0,25)},"Filter width, 28 kilohertz, selected");
  BWSelectorMove(true); assert(BWsettemp==BW_FM_OK);
  expectFocus({pos(24,25)},"OK");
  BWsettemp=BW_FM_IMS; BWSelectorSpeakFocus(false);
  expectFocus({},"i M S, on");
  BWSelectorToggle(true); BWSelectorSpeakFocus(false);
  assert(iMSset==1 && writes==0);
  expectFocus({"tone:35:1800","tone:45:700"},"i M S, off");
  BWsettemp=BW_FM_EQ; BWSelectorToggle(false); BWSelectorSpeakFocus(false);
  assert(EQset==1 && writes==0);
  expectFocus({"tone:35:1800","tone:45:700"},"E Q, off");
  BWSelectorClose(false);
  assert(!BWtune && BWset==21 && iMSset==0 && EQset==0);
  expect({"tone:35:1200","tone:45:800"});
  reset(speech); hardwaremodel=BASE_ILI9341; BWSelectorOpen(); events.clear();
  BWSelectorMove(true); assert(BWsettemp==2);
  expectFocus({pos(1,25)},"Filter width, 32 kilohertz, selected");
  BWSelectorClose(true); assert(!BWtune && BWset==20 && writes>0); expect({"tone:80:1500"});
  reset(speech,BAND_SW); Demod()=DEMOD_CW; BWSelectorOpen(); events.clear();
  const byte initial=BWsettemp;
  BWSelectorMove(true); // skip the unoccupied filter slots as in #971
  assert(BWsettemp!=initial && previews==0 && BWset==1 && writes==0);
  events.clear(); BWsettemp=BW_AM_OPTION; BWOptionChange(BWsettemp); BWSelectorSpeakFocus(false);
  expectFocus({pos(1,2)},"Automatic gain control, fast");
  BWsettemp=BW_AM_OPTION+1; BWOptionChange(BWsettemp); BWSelectorSpeakFocus(false);
  expectFocus({pos(4,7)},"Decoder tone, 800 hertz");
  BWsettemp=BW_AM_OPTION+2; BWOptionChange(BWsettemp); BWSelectorSpeakFocus(false);
  expectFocus({"tone:35:700","tone:45:1800"},"Reverse, on");
  BWsettemp=BW_AM_OPTION+3; BWOptionChange(BWsettemp); BWSelectorSpeakFocus(false);
  expectFocus({"tone:35:700","tone:45:1800"},"Noise reduction, on");
  assert(radio.nr && radio.cwReverse && radio.cwPitch==800 && writes==0);
  BWSelectorClose(false);
  assert(!BWtune && !radio.nr && !radio.cwReverse && radio.cwPitch==700 && !agcFast);
  expect({"tone:35:1200","tone:45:800"});
  reset(speech,BAND_SW); Demod()=DEMOD_RTTY; BWSelectorOpen(); events.clear();
  BWsettemp=BW_AM_OPTION+2; BWOptionChange(BWsettemp); BWSelectorSpeakFocus(false);
  expectFocus({pos(1,3)},"50 baud, shift 450 hertz");
  reset(speech,BAND_SW); Demod()=DEMOD_SAM; BWSelectorOpen(); events.clear();
  BWsettemp=BW_AM_OPTION+1; BWOptionChange(BWsettemp); BWSelectorSpeakFocus(false);
  expectFocus({pos(1,3)},"Upper sideband");
}
static void picker(bool speech) {
  reset(speech,BAND_SW);
  assert(TuneFreq(9680)==2 && freqBandPicker && freqPickerSel==1 && applied==0);
  expectFocus({"tone:35:800","tone:45:1200",pos(1,2)},"Choose band, SW 9680, 2 of 2");
  FreqPickerMove(false); assert(freqPickerSel==0);
  expectFocus({pos(0,2)},"FM 9680, 1 of 2");
  speechBrief=true; FreqPickerMove(true); assert(freqPickerSel==1);
  expectFocus({pos(1,2)},"SW 9680");
  FreqPickerConfirm(); assert(!freqBandPicker && band==BAND_SW && applied==9680);
  expect({"tone:80:1500"});
  freqPickerCount=0; FreqPickerConfirm(); expect({"tone:120:300"});
  freqInputBand=BAND_FM; freq_in=9680; FreqInputCycleBand(); assert(freqInputBand==BAND_LW);
  expectFocus({pos(2,6)},"other, 9680");
  FreqInputBackspace(); assert(freq_in==968); expectFocus({"tone:25:450"},"Deleted, 968");
}
static void menuValues(bool speech) {
  reset(speech);
  menupage=AUDIOSETTINGS; menuoption=ITEM7;
  for(byte i=0;i<DEEMPHASIS_COUNT;i++) { fmdeemphasis=i; assert(CueMenuValue(1)); expect({pos(i,3)}); }
  menuoption=ITEM8; pisquelch=true; assert(CueMenuValue(1)); expect({"tone:35:700","tone:45:1800"});
  pisquelch=false; assert(CueMenuValue(1)); expect({"tone:35:1800","tone:45:700"});
  menuoption=ITEM1; assert(!CueMenuValue(1)); expect({});
  menuoption=ITEM2; audiofeedback=0; assert(CueMenuValue(1)); expect({"tone:25:600"});
  assert(CueMenuValue(0)); expect({}); audiofeedback=1;
  menupage=FMSETTINGS; menuoption=ITEM9; hasFMSI=false; assert(CueMenuValue(1)); expect({"tone:120:300"});
  menupage=DISPLAYSETTINGS; menuoption=ITEM1;
#ifdef TEF_SPEECH
  language=0x4c; assert(CueMenuValue(1)); expect({pos(2,3)});
#else
  language=2; assert(CueMenuValue(1)); expect({pos(2,language_totalnumber)});
#endif
  menupage=MAINSETTINGS; menuoption=ITEM4;
  for(byte v: {byte(0),byte(1),byte(2),byte(3),byte(103)}) {
    SetSquelchMode(v); assert(SquelchMode()==v && CueMenuValue(1)); expect({pos(v,104)});
  }
  TFT_eSprite spr;
  SetSquelchMode(0); DrawSquelchMode(spr,0,0,TC_DATUM);
#ifdef TEF_SPEECH
  if(speech) expect({"capture:Off","draw:Off"}); else
#endif
  expect({"draw:Off"});
  SetSquelchMode(13); unit=0; DrawSquelchMode(spr,0,0,TC_DATUM);
#ifdef TEF_SPEECH
  if(speech) expect({"capture:Fixed 0 dBuV","draw:Fixed 0 ","draw:dBuV"}); else
#endif
  expect({"draw:Fixed 0 ","draw:dBuV"});
  menupage=DEVICESETTINGS; setupChoices=2; setupValue=1; meterCalibrationActive=false;
  CueSetupValue(); expect({"tone:35:700","tone:45:1800"});
  meterCalibrationActive=true; CueSetupValue(); expect({}); meterCalibrationActive=false;
#ifdef TEF_SPEECH
  menupage=SPEECHDETAILSETTINGS; menuitem=0; CueSetupValue(); expect({pos(1,2)});
  menupage=VOICESETTINGS; setupChoices=20; setupValue=19; CueSetupValue(); expect({pos(19,20)});
#endif
}
int main() {
  for(bool speech:{false,true}) { bw(speech); picker(speech); menuValues(speech); }
  reset(false); audiofeedback=0; cuePosition(0,3); cueOnOff(true); cueConfirm(); expect({});
  cueAudioFeedback(1); expect({"tone:25:600"}); cueAudioFeedback(0); expect({});
  audiofeedback=2; cueAudioFeedback(0); expect({"tone:25:1800"});
  setupmode=true; cuePosition(1,3); cueAudioFeedback(0); expect({});
  std::cout<<"Bandwidth, frequency picker, AM options, menu values and CUE tests passed\n";
}
'''
with tempfile.TemporaryDirectory() as temp:
    temp = Path(temp)
    cpp = temp / "selectors.cpp"
    cpp.write_text(stubs + "\n".join(parts) + tests)
    for name, flags in [("standard", []), ("speech", ["-DTEF_SPEECH"])]:
        out = temp / name
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++11", "-O2",
                        "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-Wno-unused-variable",
                        *flags, str(cpp), "-o", str(out)], check=True)
        print(name + ":", flush=True)
        subprocess.run([str(out)], check=True)
