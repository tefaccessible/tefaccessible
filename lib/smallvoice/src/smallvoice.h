/* smallvoice: a small formant speech synthesizer for microcontrollers.
 *
 *   static sv_voice v;
 *   sv_init(&v, &sv_lang_en);
 *   sv_speak(&v, "Hello.");
 *   while ((n = sv_render(&v, buf, 256))) play(buf, n);
 *
 * No heap, no files, no operating system. One sv_voice is all the state there is. */
#ifndef SMALLVOICE_H
#define SMALLVOICE_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

#ifndef SV_RATE_HZ
#define SV_RATE_HZ 11025      /* output sample rate */
#endif
#ifndef SV_TEXT_MAX
#define SV_TEXT_MAX 512       /* bytes of text taken by one sv_speak() */
#endif
#define SV_PHON_MAX 320       /* phonemes in one phrase, longer ones are split between words */
#define SV_FRAME 32           /* samples between two updates of the filters */

/* ---- language packs, see docs/LANGUAGES.md ---- */
typedef struct { const char *left, *match, *right, *out; } sv_rule;
typedef struct { const char *text, *say; } sv_pair;
typedef struct { char id; const char *letters; } sv_class;
struct sv_voice;
typedef struct sv_lang {
  const char *code;
  const struct sv_ph *sounds; uint8_t nsounds;          /* its own table: the same symbol may be another sound elsewhere */
  const uint8_t *words; const uint16_t *words_at;      /* exceptions, by first letter a-z */
  const uint8_t *trees; const uint32_t *trees_at; const char *const *outs;  /* trained letter-to-sound */
  const sv_rule *rules; const sv_class *classes;        /* or rules written by hand */
  const char *const *letters;                           /* names of a-z, as phonemes */
  const sv_pair *symbols;                               /* spoken anywhere: "%" -> "percent" */
  const sv_pair *units;                                 /* spoken after a number: "kHz" */
  const char *point, *minus;
  char *(*number)(char *out, uint32_t n);               /* writes words, returns the end */
  void (*finish)(char *phonemes);                       /* changes between words, may be NULL */
  const char *const *asks;                              /* how words that open a question sound: these fall at the end */
  uint8_t stress;                                       /* unstressed words: 0 first full vowel, 1 last but one syllable */
  const sv_pair *fixes;                                 /* words said otherwise than the data has them, may be NULL */
  /* a pack that reads by itself (Lithuanian, Polish): text to phonemes, in place of sv_text.c */
  char (*front)(const struct sv_lang *l, const char *text, uint16_t *at, char *out, size_t max);
  float (*length)(const struct sv_voice *v, int i, int n, int lastv, char end, float k);      /* length of sound i, may be NULL */
  uint8_t opts;                                         /* SV_OPT_..., 0 = English */
} sv_lang;
extern const sv_lang sv_lang_en, sv_lang_lt, sv_lang_pl;      /* one that is not named in the program is not linked */
#define SV_OPT_LITHUANIAN 1
#define SV_OPT_POLISH 2
#define SV_OPT_QUESTION_PEAK 4                          /* yes/no questions rise on the last stressed word, not at the very end */

typedef struct { uint8_t ph, flags; uint16_t dur; } sv_seg;      /* dur in 1/8 ms */
typedef struct { float b, c, a, y1, y2, db, dc, da; } sv_res;

typedef struct sv_voice {
  const sv_lang *lang;
  /* settings, take effect at the next phrase */
  float rate;        /* 1 = normal, 0.5 .. 6 */
  float pitch;       /* Hz */
  float range;       /* 0 monotone, 1 normal, 2 lively */
  float breath;      /* 0 .. 1 */
  float volume;      /* 0 .. 1 */
  /* text */
  char text[SV_TEXT_MAX]; uint16_t at;
  /* phrase */
  sv_seg seg[SV_PHON_MAX]; int16_t f0seg[SV_PHON_MAX]; uint16_t nseg, iseg;
  char phon[SV_PHON_MAX];
  float t, dur, fa[4], fm[4], fb[4], fz[4], tl, tr;
  float f0, f0step, f0a, f0b;
  /* signal */
  sv_res r[7], n[2]; float nz1, hs, nz2, za, zb, zc, hm, phase, tilt, av, ah, af, na, nb, nby, bw1; uint32_t seed;
  float dc, dcx, last;
  int16_t out[SV_FRAME]; uint8_t outn, outi, state;
} sv_voice;

void sv_init(sv_voice *v, const sv_lang *lang);
void sv_speak(sv_voice *v, const char *utf8);           /* replaces what is being said */
size_t sv_render(sv_voice *v, int16_t *buf, size_t n);  /* samples written, 0 = finished */
void sv_stop(sv_voice *v);
static inline void sv_set_language(sv_voice *v, const sv_lang *lang) { sv_stop(v); v->lang = lang; }   /* settings are kept */

/* for tests and tools: text of one phrase to phonemes; returns the punctuation mark that ended it, 0 at the end */
char sv_phonemes(const sv_lang *lang, const char *text, uint16_t *at, char *out, size_t max);
#ifdef __cplusplus
}
#endif
#endif
