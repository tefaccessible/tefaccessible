#ifndef LT_INTERNAL_H
#define LT_INTERNAL_H
#include <stdint.h>
#include <stddef.h>
/* One sound of a phrase. c: a e i o u Y(ė) q(ie) w(uo) | p b t d k g f v s z S(š) Z(ž) c C(č) D(dz) J(dž) x(ch) h m n N(n before k g) l r j | _ pause */
typedef struct { char c; uint8_t f; uint16_t ms; int8_t p0, p1, p2, g; } lt_ph;    /* p: pitch at start, middle, end, 1/12 semitone; g: gain, 1/4 dB */
enum { SOFT = 1, SEC = 2, LONG = 4, MIX = 8, WORD = 16, STR = 32, ACUTE = 64, LEN = 128 };
/* SEC: second half of ai au ei ui; MIX: the l m n r that closes a syllable; WORD: first sound of a word; LEN: the long half of a diphthong (acute: the first, circumflex: the second) */
/* Reads one phrase from *s on, moves *s behind it. Returns how it ends: 0 nothing left, '.', ',', '?', '!', ' ' (cut, goes on), 'w' a question with a question word. */
char lt_read(const char **s, lt_ph *p, int *n, int max);
#endif
