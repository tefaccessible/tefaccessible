#ifndef SV_INTERNAL_H
#define SV_INTERNAL_H
#include "smallvoice.h"
enum { VOW = 1, VOICED = 4, STOP = 8, FRIC = 16, NAS = 32, SON = 64, INNER = 128 };
typedef struct {
  char sym; uint8_t flags; uint8_t next;      /* what follows the closure of a stop */
  uint8_t dur, weak;                          /* ms, with and without stress */
  uint16_t f1, f2, f3, g1, g2, g3;            /* formants; where they glide to, 0 = they stay */
  uint8_t b1, b2, b3;                         /* bandwidths / 2 */
  uint8_t av, ah, af;                         /* dB, 60 = full scale, 0 = off */
  uint16_t n1, m1, n2, m2; uint8_t a2, by;    /* frication: two peaks (Hz, bandwidth), level of the second and of the flat part, % */
  uint8_t rank, k1, k2, k3, tr;               /* who shapes a transition; share of the neighbour in %; ms */
} sv_ph;
extern const sv_ph sv_phtab[]; extern const uint8_t sv_nph;
int sv_find(char sym);
void sv_word(const sv_lang *l, const char *w, char *out, size_t max);
int sv_build(sv_voice *v, char end);
#endif
