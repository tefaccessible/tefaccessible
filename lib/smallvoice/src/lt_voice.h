/* A small Lithuanian voice, written from nothing for Lithuanian. C99, needs only libm; no heap, no threads.
 *   lt_voice v; lt_init(&v); lt_speak(&v, "Labas."); while ((n = lt_render(&v, buf, 256)) > 0) play(buf, n);
 * The text (UTF-8) is not copied: it must stay where it is until it has been said. */
#ifndef LT_VOICE_H
#define LT_VOICE_H
#include <stdint.h>
#include "lt_internal.h"
#ifdef __cplusplus
extern "C" {
#endif
#define LT_RATE 16000            /* samples a second */
#define LT_MAXPH 128             /* sounds in one breath */

typedef struct { float b, c, g, y1, y2; } lt_res;
typedef struct {
  /* settings */
  float rate, pitch, range, volume;
  /* what is being said */
  const char *text, *next; lt_ph ph[LT_MAXPH + 2]; int16_t n, at; int32_t t, len; char end; uint8_t on, stopping;
  /* control, every 2 ms: where things are now */
  float f[3], st1, st2, av, bar, nas, ah, na[2], fade, wob; uint8_t left, fresh;
  float dav, dbar, dah, dna[2];
  /* source */
  float phase, inc, oq, tilt, lp, d1, d2, d3, b1, b2; uint32_t seed, slow;
  /* filters */
  lt_res r[7], np, nz, nb[2]; float n1, n2, pre, npf;
} lt_voice;

void lt_init(lt_voice *v);
void lt_set_rate(lt_voice *v, float x);        /* 0.5 .. 6, 1 = calm reading */
void lt_set_pitch(lt_voice *v, float hz);      /* 50 .. 300, 105 at first */
void lt_set_range(lt_voice *v, float x);       /* melody: 0 = flat, 1 = plain, 2 = lively */
void lt_set_volume(lt_voice *v, float x);      /* 0 .. 1.5 */
void lt_speak(lt_voice *v, const char *utf8);  /* replaces what is being said, without a click */
void lt_stop(lt_voice *v);                     /* fades out in 8 ms */
int lt_render(lt_voice *v, int16_t *out, int n); /* how many samples were made; 0 = silence, all said */

/* the same at the rate of the receiver, LT_RADIO_RATE: lt_radio_init() before each text, then lt_radio_render() in place of lt_render() */
#define LT_RADIO_RATE 11025
typedef struct { int16_t in[64]; uint16_t pos; uint8_t at, tail; } lt_radio;
void lt_radio_init(lt_radio *r);
int lt_radio_render(lt_radio *r, lt_voice *v, int16_t *out, int n);
#ifdef __cplusplus
}
#endif
#endif
