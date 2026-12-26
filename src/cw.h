#ifndef CW_H
#define CW_H

// Decoders for CW, RTTY and PSK31. The patch of the tuner filters a tone; a task reads it every 2 ms. CW follows
// its strength, RTTY and PSK31 the turn of its phase. The text takes the place of PS, PI and radiotext.

#include <Arduino.h>

String CWDecodedText(); // Snapshot for the screen reader; decoder behavior is unchanged.
String CWDecoderDetails(); // Read-only copy of the decoder status already shown on screen.
#ifdef TEF_SPEECH
size_t CWSpeechPending();                          // Decoded characters not read out yet
void CWSpeechDrop();                               // Forget them
String CWSpeechTake(bool all);                     // The finished words (all: the unfinished one too), removed
#endif
void CWDecode();                                   // Call from the loop, does nothing outside CW, RTTY and PSK31
void CWInvalidate();                               // The main screen was rebuilt, draw the text again
int CWSearch();                                    // The strongest tone of CW in Hz, 0 for none

#endif
