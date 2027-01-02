# smallvoice

The TEFAccessible project's own small formant speech synthesizer, in C: 11025 Hz, one male voice, no heap, no files.
English and Polish share one synthesizer (`sv_*`); one `sv_voice` (3.3 KB) is all the state there is.
Lithuanian has a synthesizer written for it (`lt_*`, about 40 KB of flash, 1.6 KB of state): it makes no use of a table of
ready sounds, each syllable is a movement of the mouth. It works at 16000 Hz, `lt_radio.c` brings that to 11025 Hz.
It is work in progress and the sounds are still being corrected.

`src/smallvoice.h` and `src/lt_voice.h` show the use. The screen reader is connected to it in `src/speech_engine.cpp` of the firmware.

## Sources

- The pronunciation data in `src/sv_en_data.c` is derived from the CMU Pronouncing Dictionary, under this license:

  Copyright (C) 1993-2015 Carnegie Mellon University. All rights reserved.

  Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
  following conditions are met:

  1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
     disclaimer. The contents of this file are deemed to be source code.
  2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
     following disclaimer in the documentation and/or other materials provided with the distribution.

  This work was supported in part by funding from the Defense Advanced Research Projects Agency, the Office of Naval
  Research and the National Science Foundation of the United States of America, and by member companies of the Carnegie
  Mellon Sphinx Speech Consortium. We acknowledge the contributions of many volunteers to the expansion and improvement
  of this dictionary.

  THIS SOFTWARE IS PROVIDED BY CARNEGIE MELLON UNIVERSITY ``AS IS'' AND ANY EXPRESSED OR IMPLIED WARRANTIES, INCLUDING,
  BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN
  NO EVENT SHALL CARNEGIE MELLON UNIVERSITY NOR ITS EMPLOYEES BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
  EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
  OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
  SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

- English sounds were measured from the CMU ARCTIC databases, Carnegie Mellon University.
- Polish sounds were measured from a LibriVox recording (public domain). Only measured numbers are in the code, no recordings.
- Lithuanian sounds follow published averages and textbook acoustics, corrected by ear; nothing was measured from a recording.
- Spelling rules, numbers and stress of Polish and Lithuanian are our own, written by hand.
- The cascade formant synthesizer follows the method published by D. H. Klatt (1980).
