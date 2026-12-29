#ifndef SV_INTERNAL_H
#define SV_INTERNAL_H
#include "smallvoice.h"
enum { VOW = 1, VOICED = 4, STOP = 8, FRIC = 16, NAS = 32, SON = 64, INNER = 128 };
typedef struct sv_ph {
  char sym; uint8_t flags; uint8_t next;      /* what follows the closure of a stop */
  uint8_t dur, weak;                          /* ms, with and without stress */
  uint16_t f1, f2, f3, g1, g2, g3;            /* formants; where they glide to, 0 = they stay */
  uint8_t b1, b2, b3;                         /* bandwidths / 2 */
  uint8_t av, ah, af;                         /* dB, 60 = full scale, 0 = off */
  uint16_t n1, m1, n2, m2; uint8_t a2, by;    /* frication: two peaks (Hz, bandwidth), level of the second and of the flat part, % */
  uint8_t rank, k1, k2, k3, tr;               /* who shapes a transition; share of the neighbour in %; ms */
} sv_ph;
int sv_find(const sv_lang *l, char sym);
#define SV_TRILL 2                          /* flag: the tongue tip beats (r of Lithuanian) */
#define SV_SOFT(c) ((char)((c) | 0x80))     /* the soft partner of a consonant of Lithuanian */
void sv_word(const sv_lang *l, const char *w, char *out, size_t max);
int sv_build(sv_voice *v, char end);
/* sounds of the Polish pack; bytes above 127 so that they meet no ASCII symbol */
enum { SV_PL_A = 0xB0, SV_PL_E, SV_PL_I, SV_PL_O, SV_PL_U, SV_PL_Y, SV_PL_JN, SV_PL_WN, SV_PL_JS, SV_PL_NI, SV_PL_L,
       SV_PL_SZ, SV_PL_ZH, SV_PL_SI, SV_PL_ZI, SV_PL_C, SV_PL_DZ, SV_PL_CZ, SV_PL_DZH, SV_PL_CI, SV_PL_DZI, SV_PL_M, SV_PL_N, SV_PL_R, SV_PL_X,
       /* e after a soft sound, the voiced piece of r, the i-like start of a vowel after ń (before e; before a o u), j, ł, s, z, t, d, the burst of t,
        * the breathy opening of r, w, and the o and e of ą ę. JS..DB keep their numbers; DB has no row */
       SV_PL_E2, SV_PL_RV, SV_PL_NJ, SV_PL_NA, SV_PL_J, SV_PL_W, SV_PL_S, SV_PL_Z, SV_PL_T, SV_PL_D, SV_PL_TB, SV_PL_DB, SV_PL_RH, SV_PL_V, SV_PL_AO, SV_PL_AE };
#endif
