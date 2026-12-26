#pragma once
#include <stdint.h>
// Pure input decoder: events are emitted once, after release for a chord.
// 300=DX+0 stop; 301=long DX+ENTER help. P2=DX, P5=0, P7=ENTER.
class SpeechKeypadDecoder {
 uint16_t candidate=0,stable=0; uint32_t candidateAt=0,pressedAt=0,chordAt=0; uint16_t chordMask=0;
 int held=-1; bool boot=true,bootBlocked=false,sent=false,chord=false,chordLong=false,cancelled=false;
 public:
 bool released() const { return stable==0 && candidate==0; }
 int update(uint16_t raw,uint32_t now) {
  const uint16_t mask=(~raw)&0x0FFF;
  if(boot){boot=false;bootBlocked=mask!=0;candidate=mask;candidateAt=now;return -1;}
  if(bootBlocked){if(mask==0){bootBlocked=false;candidate=stable=0;candidateAt=now;}return -1;}
  if(mask!=candidate){candidate=mask;candidateAt=now;}
  if(uint32_t(now-candidateAt)<50)return -1;
  stable=candidate;
  if(cancelled){if(stable==0){cancelled=false;held=-1;sent=false;}return -1;}
  if(chord){
   if(stable==0){int event=chordMask==0x0024?300:(chordLong?301:-1);chord=false;held=-1;sent=false;return event;}
   if(stable==chordMask && uint32_t(now-chordAt)>=1000)chordLong=true;
   return -1;
  }
  if(stable==0x0084 || stable==0x0024){chordMask=stable;chord=true;chordAt=now;chordLong=false;held=-1;sent=false;return -1;}
  if(stable==0){int event=(held>=0&&!sent)?held:-1;held=-1;sent=false;return event;}
  if(stable&(stable-1)){cancelled=true;held=-1;return -1;} // other simultaneous keys never become a number
  static const int values[12]={2,3,127,5,6,0,9,13,8,7,4,1};
  int bit=0;while(!(stable&(1<<bit)))++bit;
  const int value=values[bit];
  if(held<0){held=value;pressedAt=now;sent=false;}
  else if(value!=held){sent=true;}
  else if(!sent && uint32_t(now-pressedAt)>=600){sent=true;return held==127?126:200+held;}
  return -1;
 }
};
