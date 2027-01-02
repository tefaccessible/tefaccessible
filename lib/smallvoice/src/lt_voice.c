/* The sound of Lithuanian: a glottal pulse, a cascade of moving formants for what is voiced, and a pair of noise bands for
 * hiss and bursts. There is no list of ready sounds: a syllable is a movement. A vowel has a target, a consonant a place from
 * which (and to which) the second formant moves, F2 = k * F2(vowel) + c, one line for the hard and one for the soft consonant.
 * The numbers are published averages for Lithuanian men and textbook acoustics; none was measured from a recording here. */
#include <math.h>
#include <string.h>
#include "lt_voice.h"
#define FS ((float)LT_RATE)
#define STEP 32                                              /* samples between two looks at the tract: 2 ms */
#define MS (STEP * 1000.f / FS)
#ifndef BRI
#define BRI .5f                                              /* brightness of the voice */
#endif
#define PI 3.14159265f

/* ---- the sounds ---- */
/* vowels: F1/5 F2/10 F3/20, ms/2, gain in 1/4 dB; stressed, then unstressed */
typedef struct { char c; uint8_t lng, s[5], u[5]; } vow;
static const vow vows[] = {
  {'a', 0, {140, 133, 123, 44, 0}, {130, 134, 123, 36, 0}}, {'a', 1, {158, 124, 123, 65, 0}, {136, 131, 123, 44, 0}},
  {'e', 0, {120, 180, 128, 44, 0}, {117, 177, 128, 36, 0}}, {'e', 1, {148, 170, 127, 65, 0}, {128, 169, 127, 44, 0}},
  {'i', 0, { 80, 194, 130, 34, 0}, { 80, 192, 130, 28, 0}}, {'i', 1, { 55, 238, 153, 53, 0}, { 56, 233, 152, 38, 0}},
  {'Y', 1, { 91, 213, 138, 59, 0}, { 90, 209, 138, 41, 0}},
  {'o', 0, {120, 108, 123, 40, 0}, {114, 109, 123, 33, 0}}, {'o', 1, {106,  83, 123, 59, 0}, {104,  86, 123, 41, 0}},
  {'u', 0, { 82,  96, 118, 34, 0}, { 82,  98, 118, 28, 0}}, {'u', 1, { 62,  64, 118, 60, 0}, { 63,  66, 118, 46, 0}},
  {'q', 1, { 66, 220, 140, 66, 0}, { 68, 215, 138, 46, 0}}, {'w', 1, { 68,  70, 120, 66, 0}, { 69,  74, 120, 46, 0}},
  {0, 0, {0}, {0}}};
/* consonants. k/100 c/8 F3/20 when hard, then soft; F1/5 at its edge; ms at rate 1; noise: row in hiss, hard and soft; gain 1/4 dB */
enum { STOP = 1, FRIC = 2, AFFR = 3, NAS = 4, LAT = 5, TAP = 6, GLIDE = 7, KIND = 7, VOICED = 8, VEL = 16, LAB = 32 };
typedef struct { char c; uint8_t kind, k, c2, f3, ks, cs, fs, f1, ms, n, ns; } con;
enum { N_P, N_PS, N_T, N_TS, N_K, N_KS, N_F, N_S, N_SS, N_SH, N_SHS, N_X, N_XS, N_V, N_C, N_CS };
static const con cons[] = {
  {'p', STOP | LAB,           54,  40, 110, 55,  79, 123, 76, 88, N_P, N_PS}, {'b', STOP | VOICED | LAB, 58,  36, 110, 45,  97, 123, 50, 64, N_P, N_PS},
  {'t', STOP,                 61,  73, 128, 56, 112, 135, 76, 86, N_T, N_TS}, {'d', STOP | VOICED,       49, 107, 130, 32, 176, 137, 50, 62, N_T, N_TS},
  {'k', STOP | VEL,          101,   3, 115, 56, 140, 145, 76, 92, N_K, N_KS}, {'g', STOP | VOICED | VEL, 103,  9, 115, 39, 192, 145, 50, 68, N_K, N_KS},
  {'f', FRIC | LAB,           52,  52, 110, 55, 115, 123, 76, 85, N_F, N_F},  {'v', GLIDE | VOICED | LAB, 30, 78, 104, 25, 150, 111, 72, 56, N_V, N_V},
  {'s', FRIC,                 43,  96, 128, 46, 139, 135, 76, 92, N_S, N_SS}, {'z', FRIC | VOICED,       42, 111, 128, 31, 176, 135, 54, 66, N_S, N_SS},
  {'S', FRIC,                 66,  62, 113, 56, 127, 130, 76, 92, N_SH, N_SHS}, {'Z', FRIC | VOICED,     38, 111, 113, 32, 188, 130, 54, 68, N_SH, N_SHS},
  {'c', AFFR,                 53,  88, 128, 43, 143, 135, 76, 106, N_C, N_CS}, {'D', AFFR | VOICED,      27, 144, 128, 29, 180, 135, 50, 84, N_S, N_SS},
  {'C', AFFR,                 61,  73, 115, 57, 123, 130, 76, 102, N_SH, N_SHS}, {'J', AFFR | VOICED,    31, 146, 115, 31, 189, 130, 50, 84, N_SH, N_SHS},
  {'x', FRIC | VEL,           95,  11, 115, 64, 120, 145, 80, 85, N_X, N_XS}, {'h', GLIDE | VOICED | VEL, 83, 28, 115, 41, 186, 145, 76, 65, N_X, N_XS},
  {'m', NAS | VOICED | LAB,   39,  62, 110, 18, 159, 123, 54, 62, 0, 0}, {'n', NAS | VOICED,           27, 107, 138, 27, 165, 142, 54, 57, 0, 0},
  {'N', NAS | VOICED | VEL,   91,  10, 118, 59, 128, 145, 56, 60, 0, 0},
  {'l', LAT | VOICED,         10, 102, 142, 30, 150, 138, 66, 54, 0, 0}, {'r', TAP | VOICED,           22, 130, 106, 30, 160, 128, 88, 44, 0, 0},
  {'j', GLIDE | VOICED,       20, 222, 147, 20, 222, 147, 56, 60, 0, 0}, {'_', 0, 0, 180, 125, 0, 180, 125, 90, 0, 0, 0}};
/* noise: two bands, F/40 B/20 gain in dB below full, each; high: 1 = only what is high (the steep foot of s), 2 = the burst of k and g, steady noise, the two bands in parallel (k g: a compact peak at F2 and a weaker fixed one near 3.3 kHz, which p lacks). 255: the band goes with F2 */
typedef struct { uint8_t f1, b1, g1, f2, b2, g2, high; } noise;
static const noise hiss[] = {
  [N_P]  = { 20, 60, 33,  60, 120, 41, 0}, [N_PS]  = { 30, 70, 33,  70, 120, 40, 0},
  [N_T]  = { 62, 90, 22, 105, 110, 21, 0}, [N_TS]  = { 95, 50, 19, 130, 100, 19, 0},
  [N_K]  = {255, 17,  8,  82, 34, 20, 2}, [N_KS]  = {255, 21,  9,  82, 36, 21, 2},
  [N_F]  = { 35, 90, 33, 110, 200, 39, 0},
  [N_S]  = {145, 90, 29, 185,  80, 31, 1}, [N_SS]  = {138, 90, 27, 180,  90, 29, 1},
  [N_SH] = { 61, 32, 19, 110,  60, 25, 0}, [N_SHS] = { 75, 34, 18, 125,  70, 23, 0},
  [N_X]  = {255, 30, 20,  85,  60, 33, 0}, [N_XS]  = {255, 36, 20,  90,  60, 28, 0},
  [N_V]  = { 35, 90, 30, 110, 200, 36, 0},
  [N_C]  = {145, 90, 24, 185,  80, 26, 1}, [N_CS]  = {138, 90, 23, 180,  90, 25, 1}};

static int isv(char c) { return c && strchr("aeiouYqw", c) != 0; }
static const con *cn(char c) { const con *p = cons; while (p->c != c && p->c != '_') p++; return p; }
static const uint8_t *vw(const lt_ph *p) {
  const vow *v = vows; while (v->c && (v->c != p->c || v->lng != (p->f & LONG ? 1 : 0))) v++;
  if (!v->c) for (v = vows; v->c != p->c; v++) {}
  return p->f & STR ? v->s : v->u;
}
static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }

/* where a vowel wants to be, at its start (x = 0) or end (x = 1) */
static void target(const lt_voice *v, int i, float x, float *f) {
  const lt_ph *p = &v->ph[i]; const uint8_t *q = vw(p); int two = i + 1 < v->n && p[1].f & SEC, soft = i && !isv(p[-1].c) && p[-1].f & SOFT;
  f[0] = q[0] * 5.f; f[1] = q[1] * 10.f; f[2] = q[2] * 20.f;
  if (two) {                                                 /* ai au ei: open and clear when the tone falls, closer otherwise; au begins rounded */
    int open = p->f & LEN, u = p[1].c == 'u';
    if (p->c == 'a') { f[0] = open ? 800 : u ? 660 : 680; f[1] = u ? open ? 1230 : 1090 : open ? 1270 : 1370; }
    else if (p->c == 'e') { f[0] = open ? 730 : 590; f[1] = open ? 1720 : 1790; }
  }
  if (p->f & SEC) { if (p->c == 'i') f[0] = 390, f[1] = 2020; else f[0] = 425, f[1] = 850; }
  if (p->c == 'q') { f[0] += x * 215; f[1] -= x * 420; f[2] -= x * 240; }
  if (p->c == 'w') { f[0] += x * 220; f[1] += x * 320; f[2] += x * 60; }
  if (soft && (p->c == 'u' || p->c == 'o' || p->c == 'w')) f[1] += 100 * (1 - .5f * x);
}
static int near(const lt_voice *v, int i, int d) { for (int k = 0; k < 5; k++) { i += d; if (i < 0 || i >= v->n || v->ph[i].c == '_') break; if (isv(v->ph[i].c)) return i; } return -1; }
/* the place of a consonant beside a vowel whose F2 and F3 are given */
static void place(const lt_ph *p, const float *a, float *f) {
  const con *c = cn(p->c); int s = p->f & SOFT;
  f[0] = c->f1 * 5.f - (!s ? 0 : (c->kind & KIND) == TAP ? 80 : (c->kind & KIND) == LAT ? 40 : 0); f[1] = (s ? c->ks : c->k) * .01f * a[1] + (s ? c->cs : c->c2) * 8.f;
  if (c->kind & LAB && (c->kind & KIND) < LAT) f[2] = .1f * a[2] + .9f * (p->c == 'm' ? (s ? 1950 : 2000) : s ? 2100 : 2000);   /* nasal m sits lower than the oral labials: keeps its labial murmur clear of alveolar n's high F3 */
  else f[2] = (c->kind & KIND) >= LAT ? (s ? c->fs : c->f3) * 20.f : .4f * a[2] + .6f * (s ? c->fs : c->f3) * 20.f;
  if (p->c == 'N') f[1] += 150;
  if (p->c == 'h') f[0] = .9f * a[0];
  if (c->kind & VEL) { f[2] = f[1] + (s ? 550 : 650); if (f[2] < (s ? 2350 : 2000)) f[2] = s ? 2350 : 2000; if (f[2] > 2900) f[2] = 2900; }
}
static void middle(const lt_voice *v, int i, float *f) {
  float a[3] = {500, 1500, 2500}, b[3]; int l = near(v, i, -1), r = near(v, i, 1);
  if (l >= 0) target(v, l, 1, a);
  if (r >= 0) { target(v, r, 0, b); for (int k = 0; k < 3; k++) a[k] = l >= 0 ? .5f * (a[k] + b[k]) : b[k]; }
  place(&v->ph[i], a, f);
}
/* F1 F2 F3 in sound i, t ms after its start */
static void tract(const lt_voice *v, int i, float t, float *f) {
  const lt_ph *p = &v->ph[i]; float D = p->ms, a[3], e[3]; int k;
  if (isv(p->c)) {
    int g = p->c == 'q' || p->c == 'w';
    target(v, i, g ? smooth((t / D - .1f) / .75f) : 0, f);
    for (int s = 0; s < 2; s++) {                            /* from the sound before, to the sound after */
      int o = s ? i + 1 : i - 1; float x = s ? D - t : t, T, w; const lt_ph *q;
      if (o < 0 || o >= v->n || v->ph[o].c == '_') continue;
      q = &v->ph[o]; target(v, i, (float)s, a);
      if (isv(q->c)) {
        target(v, o, (float)!s, e); T = .42f * D; if (T > 34) T = 34;
        w = .5f * (1 - smooth(x / T)); for (k = 0; k < 3; k++) f[k] += w * (e[k] - a[k]);
        if (p->c != 'q' && p->c != 'w') continue; else continue;
      }
      const con *c = cn(q->c); place(q, a, e);
      T = c->kind & VEL ? 52 : c->kind & LAB ? 28 : 44;
      if (q->f & SOFT && a[1] < 1300) T = 64;
      if (q->c == 'j') T = 64;
      if (T > .65f * D) T = .65f * D;
      w = expf(-2.3f * x / T); f[1] += w * (e[1] - a[1]); f[2] += w * (e[2] - a[2]);
      w = expf(-2.3f * x / (T < 22 ? T : 22)); f[0] += w * (e[0] - a[0]);
    }
    return;
  }
  float m[3], l[3], r[3]; middle(v, i, m); memcpy(l, m, sizeof l); memcpy(r, m, sizeof r);
  for (int s = 0; s < 2; s++) {
    int o = s ? i + 1 : i - 1; float *z = s ? r : l; if (o < 0 || o >= v->n || v->ph[o].c == '_') continue;
    if (isv(v->ph[o].c)) { target(v, o, (float)!s, a); place(p, a, z); }
    else { middle(v, o, a); for (k = 0; k < 3; k++) z[k] = .5f * (m[k] + a[k]); }
  }
  float x = t / D; const float *A = x < .5f ? l : m, *B = x < .5f ? m : r; x = smooth(x < .5f ? 2 * x : 2 * x - 1);
  for (k = 0; k < 3; k++) f[k] = A[k] + x * (B[k] - A[k]);
}

/* ---- rhythm and melody of a phrase ---- */
static int nucleus(const lt_ph *p) { return isv(p->c) && !(p->f & SEC); }
static void tune(lt_ph *p, int i, int n, float s, float m, float e, float range) {   /* over a vowel and the second half that goes with it */
  s *= 12 * range; m *= 12 * range; e *= 12 * range; if (e < -125) e = -125;
  p += i; p->p0 = (int8_t)s;
  if (i + 1 < n && p[1].f & (SEC | MIX)) { p->p1 = (int8_t)(.5f * (s + m)); p->p2 = p[1].p0 = (int8_t)m; p[1].p1 = (int8_t)(.5f * (m + e)); p[1].p2 = (int8_t)e; }
  else { p->p1 = (int8_t)m; p->p2 = (int8_t)e; }
}
static void plan(lt_voice *v) {
  lt_ph *p = v->ph; int n = v->n, i, S = 0, last = -1, lastv = -1; float x = 1 / (v->rate < 3 ? v->rate : 3), R = v->range; char end = v->end;
  for (i = 0; i < n; i++) { if (p[i].f & STR) { S++; last = i; } if (nucleus(&p[i])) lastv = i; }
  if (last >= 0 && p[last].f & SEC) last--;
  /* how long */
  for (i = 0; i < n; i++) {
    float d, fl; int f = p[i].f, pv = i && isv(p[i - 1].c), nv = i + 1 < n && isv(p[i + 1].c), g = 0;
    if (isv(p[i].c)) {
      int two = i + 1 < n && p[i + 1].f & SEC, mix = i + 1 < n && p[i + 1].f & MIX;
      if (two || f & SEC) {                                  /* 65 : 35 when the tone falls, 46 : 54 when it rises, else even */
        int st = two ? (f | p[i + 1].f) & STR : (f | p[i - 1].f) & STR, ac = two ? f & LEN : p[i - 1].f & LEN;
        d = two ? !st ? 56 : ac ? 97 : 66 : !st ? 52 : ac ? 54 : 78; if (st) g = 8;
      } else { d = vw(&p[i])[3] * 2.f; if (f & STR) g = 8; }
      if (mix && p[i + 1].f & LEN) d *= .92f;
      if (i >= last && last >= 0 && (i == last || (i == last + 1 && f & SEC)) && end != ' ') d *= 1.2f;      /* the word that matters most is the last stressed one */
      if (i >= lastv && end != ' ') { d *= end == ',' ? 1.2f : 1.3f; if (end == '.' || end == 'w') g -= 8; }
      fl = f & LONG || two || f & SEC ? .5f * d : .58f * d; if (fl < 38) fl = 38;     /* FACTS 5.4: short-vowel floor 38 ms */
      g += (int8_t)vw(&p[i])[4];
    } else {
      const con *c = cn(p[i].c); int kd = c->kind & KIND; d = c->ms;
      if (f & LEN) d *= 1.5f;
      if (!pv && !nv) d *= .85f;
      if (kd == TAP) d = f & LEN ? 84 : pv ? d : 52;
      if (i == 0 && (kd == NAS || kd >= LAT)) d *= 1.25f;
      if (i + 1 == n) d *= 1.15f;
      fl = .65f * d; if (kd == TAP) fl = .85f * d;
      g = S ? -(int)(6 * i / n) : 0;
    }
    d *= x; if (d < fl) d = fl * (.5f + .5f * d / fl);       /* at a fast rate keep more of each sound (long:short stays >= 1.35): else short sounds are swallowed */
    if ((cn(p[i].c)->kind & KIND) == TAP && d < 35) d = 35;  /* r needs room for a tap and its r-coloured flanks, else it is dropped at speed */
    p[i].ms = (uint16_t)(d + .5f); p[i].g = (int8_t)g;
  }
  /* how high: semitones from the pitch of the voice. Small steps; the top comes late, in the syllable after the stress */
  int k = 0, after = 0; float pk = 0, b = -.4f;
  if (end == '?') b = .8f;
  float b0 = b;
  for (i = 0; i < n; i++) {
    if (p[i].f & WORD) after = after == 3 ? 3 : 0;
    if (!nucleus(&p[i])) continue;
    int two = i + 1 < n && p[i + 1].f & SEC, st = (p[i].f | (two ? p[i + 1].f : 0)) & STR, fin = i == last && end != ' ', ac = p[i].f & ACUTE;
    int post = 0; for (int j = i + 1; j < n && !(p[j].f & WORD); j++) if (nucleus(&p[j])) post = 1;
    float h = S > 1 ? (float)k / (S - 1) : 0; if (st) b = b0 - 1.1f * h;
    if (st && fin) {
      after = 3;
      if (end == '.' || end == '!' || end == 'w') {
        if (S == 1) { float t = end == 'w' ? 5 : 2.6f; if (post) tune(p, i, n, .5f, t, t * .5f, R); else tune(p, i, n, t * .8f, i + 1 < n && p[i + 1].f & (SEC | MIX) ? t * .7f : -2, -6.5f, R); }      /* the pitch comes 40 ms late: a last syllable must begin to fall early */
        else tune(p, i, n, -.9f, -1.3f, post ? -2.1f : -5, R);
      } else if (end == ',') tune(p, i, n, -1, post ? -.6f : 0, post ? .6f : 1.5f, R);
      else tune(p, i, n, -1, post ? -.5f : 1, post ? 1 : 4.5f, R);
      k++;
    } else if (st) {
      pk = k == 0 ? end == 'w' ? 5 : end == '!' ? 4.2f : 3.1f : end == 'w' ? 1.5f : 2.2f;
      if (ac) tune(p, i, n, b + .5f, b + pk * .85f, b + pk * .8f, R); else tune(p, i, n, b + .2f, b + pk * .5f, b + pk, R);
      after = 1; k++;
    } else if (after == 1) { tune(p, i, n, b + pk * .9f, b + pk * .7f, b + pk * .35f, R); after = 2; }
    else if (after == 3) {
      float q = i == lastv ? 1 : .4f;
      if (end == ',') tune(p, i, n, 1, 1.5f, 1.3f, R); else if (end == '?') tune(p, i, n, 1 + q, 2 + q, 3 + 1.5f * q, R); else tune(p, i, n, -2.3f, -2.3f - .7f * q, -2.4f - 2.3f * q, R);
    } else tune(p, i, n, b, b, b + .1f, R);
  }
  /* consonants lie on the line between their vowels */
  for (i = 0; i < n;) {
    if (isv(p[i].c) || (p[i].f & MIX)) { i++; continue; }
    int j = i; float T = 0, t = 0; while (j < n && !isv(p[j].c)) T += p[j++].ms;
    float l = i ? p[i - 1].p2 : j < n ? p[j].p0 : 0, r = j < n ? p[j].p0 : l;
    for (; i < j; i++) { float a = t / T, c; t += p[i].ms; c = t / T; p[i].p0 = (int8_t)(l + a * (r - l)); p[i].p1 = (int8_t)(l + .5f * (a + c) * (r - l)); p[i].p2 = (int8_t)(l + c * (r - l)); }
  }
}

/* ---- filters ---- */
static void res(lt_res *r, float f, float b) {             /* a formant: gain 1 at 0 Hz */
  float e = expf(-PI * b / FS); r->c = -e * e; r->b = 2 * e * cosf(2 * PI * f / FS); r->g = 1 - r->b - r->c;
}
static void band(lt_res *r, float f, float b) {            /* a band of noise: gain 1 at its middle */
  float e = expf(-PI * b / FS); r->c = -e * e; r->b = 2 * e * cosf(2 * PI * f / FS); r->g = .5f * (1 - e * e);
}
static inline float run(lt_res *r, float x) { float y = r->g * x + r->b * r->y1 + r->c * r->y2; r->y2 = r->y1; r->y1 = y; return y; }
static inline float bp(lt_res *r, float x) { float y = r->g * x + r->b * r->y1 + r->c * r->y2, o = y - r->y2; r->y2 = r->y1; r->y1 = y; return o; }
static float db(float x) { return expf(x * .115129f); }

/* ---- every 2 ms: where the mouth and the voice are ---- */
static int begin(lt_voice *v) {                            /* the next phrase */
  int n = 0;
  if (!v->text) return 0;
  v->end = lt_read(&v->text, v->ph, &n, LT_MAXPH); v->n = (int16_t)n;
  if (!n) { v->text = 0; return 0; }
  plan(v);
  lt_ph *q = &v->ph[n]; *q = q[-1]; q->c = '_'; q->f = 0; q->p0 = q->p1 = q->p2;
  float w = v->end == ',' ? 190 : v->end == ' ' ? 20 : 420; w *= powf(v->rate, -1.3f); q->ms = (uint16_t)(w < 20 ? 20 : w);
  while (*v->text == ' ' || *v->text == '\n') v->text++;
  if (!*v->text && q->ms > 40) q->ms = 40;                 /* all said: no need to wait */
  v->n++; v->at = 0; v->t = 0; v->fresh = 1;
  /* up to 3 the long sounds give way and the short ones are kept; beyond that all of them shrink alike */
  if (v->rate > 3) for (n = 0; n < v->n; n++) { float d = v->ph[n].ms * 3 / v->rate; v->ph[n].ms = (uint16_t)(d < 6 ? 6 : d); }
  return 1;
}
static void look(lt_voice *v) {
  if (v->on && v->at >= v->n && !begin(v)) v->on = 0;
  float av = 0, bar = 0, ah = 0, nas = 0, f[3], na[2] = {0, 0}, ta = 5; const lt_ph *p = &v->ph[v->at];
  if (!v->on) { v->dav = -v->av / STEP; v->dbar = -v->bar / STEP; v->dah = -v->ah / STEP; v->dna[0] = -v->na[0] / STEP; v->dna[1] = -v->na[1] / STEP; return; }
  float t = v->t * MS, D = p->ms, x = t / D; int last = v->at + 2 >= v->n;
  char nx = v->at + 1 < v->n ? p[1].c : '_', pr = v->at ? p[-1].c : '_';
  if (p->c == '_') memcpy(f, v->f, sizeof f); else tract(v, v->at, t, f);
  const noise *h = 0; float hg = 0, gain = db(p->g * .25f);
  if (p->c == '_') { av = 0; ta = 6; }
  else if (isv(p->c)) {
    av = 1; ta = pr == '_' ? 9 : 3; ah = .012f;
    if (last) { av *= 1 - .45f * smooth((x - .45f) / .55f); }
    if (nx == 'm' || nx == 'n' || nx == 'N') nas = .25f * smooth(1 - (D - t) / 35);
  } else {
    const con *c = cn(p->c); int kd = c->kind & KIND, vc = c->kind & VOICED, sf = p->f & SOFT; h = &hiss[sf ? c->ns : c->n];
    if (kd == STOP) {
      float b = c->c == 'p' ? 11 : c->c == 't' ? sf ? 20 : 15 : c->c == 'k' ? sf ? 20 : 15 : c->c == 'b' ? 7 : c->c == 'd' ? 11 : 16, cl;
      if (D < 2.6f * b) b = D / 2.6f;
      cl = D - b; ta = 2.5f;
      if (t < cl) { bar = vc ? 1 : 0; if (t < 8 && !vc) bar = 0; }
      else { float y = (t - cl) / b; hg = !vc ? 1 : c->c == 'b' ? .12f : .7f; hg *= y < .3f ? 1 : expf(-3.2f * (y - .3f)); if (vc) av = .6f; if (last) hg *= .6f; }
    } else if (kd == FRIC || kd == AFFR) {
      float cl = kd == AFFR ? (vc ? .44f : .5f) * D : 0, L = D - cl, y = t - cl, up = kd == AFFR ? 2 : 20, dn = 16;
      if (up > .3f * L) up = .3f * L;
      if (dn > .3f * L) dn = .3f * L;
      if (y >= 0) { hg = y < up ? smooth((y + 2) / up) : 1; if (L - y < dn) hg *= .3f + .7f * smooth((L - y) / dn); }
      if (vc) { bar = .8f; if (y >= 0) { hg *= .5f; av = .22f; } }
      if (last) hg *= .8f;
      if (last && L - y < 30) hg *= smooth((L - y) / 30);
    } else if (kd == NAS) { av = .9f; nas = 1; ta = 4; f[0] = 300; }   /* the murmur of the nose, as strong down there as a vowel */
    else if (kd == LAT) { av = .9f; ta = 4; }
    else if (kd == TAP) {                                  /* the tip of the tongue strikes once, twice when r is long */
      float q = D > 66 * 1 ? 2 : 1, y = x * q; y -= (float)(int)y; float w = 27 / (D / q); if (w > .7f) w = .7f;
      av = .85f; y = fabsf(y - (q > 1 ? .5f : isv(pr) ? isv(nx) ? .5f : .38f : .64f)) / (w * .5f); if (y < 1) { av *= 1 - .9f * smooth((1 - y) * 3); f[0] -= 130 * (1 - y); } ta = 2;
    } else { av = c->c == 'h' ? .25f : c->c == 'j' ? .7f : .45f; ta = 6; if (c->c == 'h') ah = .25f; if (c->c == 'v') hg = .15f; }
    if (last) av *= 1 - .5f * x;
  }
  /* the noise bands stand still while they sound */
  if (hg > 0 && h) {
    int w = h->f1 == 255; float e = f[1] * (p->f & SOFT ? 1.12f : 1.06f);
    if (w && v->at + 1 < v->n && isv(nx)) { float a[3]; target(v, v->at + 1, 0, a); e = a[1] * (p->f & SOFT ? 1.15f : 1.1f); if (p->f & SOFT && e < 2300) e = 2300; }
    if (w && e < 800) e = 800;
    if (v->na[0] + v->na[1] < 1e-7f) for (int k = 0; k < 2; k++) v->nb[k].y1 = v->nb[k].y2 = 0;      /* what the band still held would sound as a knock */
    band(&v->nb[0], w ? e : h->f1 * 40.f, h->b1 * 20.f); band(&v->nb[1], h->f2 == 255 ? e : h->f2 * 40.f, h->b2 * 20.f);
    v->pre = h->high; na[0] = hg * db(-(float)h->g1) * gain; na[1] = hg * db(-(float)h->g2) * gain;
  }
  /* soften */
  if (v->fresh) { memcpy(v->f, f, sizeof f); v->fresh = 0; }
  for (int k = 0; k < 3; k++) v->f[k] += .4f * (f[k] - v->f[k]);
  float q = 1 - expf(-MS / ta); av = v->av + q * (av * gain - v->av); bar = v->bar + .45f * (bar * gain - v->bar); ah = v->ah + .3f * (ah * gain - v->ah);
  v->nas += .4f * (nas - v->nas);
  v->dav = (av - v->av) / STEP; v->dbar = (bar - v->bar) / STEP; v->dah = (ah - v->ah) / STEP;
  for (int k = 0; k < 2; k++) v->dna[k] = (na[k] - v->na[k]) / STEP;
  /* formants */
  float F1 = v->f[0], F2 = v->f[1], F3 = v->f[2], F4; if (F2 < F1 + 180) F2 = F1 + 180;
  if (F3 < F2 + 350) F3 = F2 + 350;
  F4 = 3400 + .1f * (F2 - 1300); if (F4 < F3 + 450) F4 = F3 + 450;
  float nz = v->nas;
  res(&v->r[0], F1, 47 + .0255f * F1 + 30 * nz); res(&v->r[1], F2, 70 + .02f * F2 + 150 * nz); res(&v->r[2], F3, 130 + 150 * nz); res(&v->r[3], F4, 210);
  if (!v->r[4].g) { res(&v->r[4], 4350, 280); res(&v->r[5], 5400, 380); res(&v->r[6], 6500, 480); }
  /* the nose adds its second resonance at 1000 Hz, the closed mouth takes out what it swallows: 1200 (soft 1500) in m, 1700 in n, high up in ng.
   * The coupling moves the zero away from the pole; without coupling they cancel */
  { lt_res z; char c = nz > .5f || nx != 'm' ? p->c : nx; float zf = c == 'm' ? p->f & SOFT ? 1500 : 1200 : c == 'N' ? 3000 : 1700; if (!v->npf || nz < .02f) v->npf = zf; v->npf += .4f * (zf - v->npf);
    res(&v->np, 1000, 120); res(&z, 1000 + nz * (v->npf - 1000), 120); v->nz.g = 1 / z.g; v->nz.b = z.b; v->nz.c = z.c; }
  /* pitch */
  float s = x < .5f ? p->p0 + 2 * x * (p->p1 - p->p0) : p->p1 + (2 * x - 1) * (p->p2 - p->p1);
  s /= 12; v->st1 += .09f * (s - v->st1); v->st2 += .09f * (v->st1 - v->st2);
  v->slow++; s = v->st2 + .10f * sinf(v->slow * .0236f) + .07f * sinf(v->slow * .0594f);
  v->inc = v->pitch * expf(s * .0577623f) / FS;
  v->t++; if (v->t * MS >= D) { v->t = 0; v->at++; }
}

/* ---- interface ---- */
void lt_init(lt_voice *v) { memset(v, 0, sizeof *v); v->rate = v->range = v->volume = 1; v->pitch = 105; v->seed = 0x2545f491; v->inc = 105 / FS; v->oq = .7f; v->fade = 1; }
static float lim(float x, float a, float b) { return x >= a ? x <= b ? x : b : a; }
void lt_set_rate(lt_voice *v, float x) { v->rate = lim(x, .5f, 6); }
void lt_set_pitch(lt_voice *v, float x) { v->pitch = lim(x, 50, 300); }
void lt_set_range(lt_voice *v, float x) { v->range = lim(x, 0, 2); }
void lt_set_volume(lt_voice *v, float x) { v->volume = lim(x, 0, 1.5f); }
static void start(lt_voice *v, const char *s) { v->text = s; v->next = 0; v->n = v->at = 0; v->left = 0; v->on = s != 0; v->stopping = 0; v->fade = 1; v->st1 = v->st2 = 0; }
void lt_speak(lt_voice *v, const char *s) { if (v->on) { v->stopping = 1; v->next = s; } else start(v, s); }
void lt_stop(lt_voice *v) { if (v->on) { v->stopping = 1; v->next = 0; } }

int lt_render(lt_voice *v, int16_t *out, int n) {
  int i;
  for (i = 0; i < n; i++) {
    if (!v->left) { if (!v->on) break; look(v); v->left = STEP; if (!v->on && v->av < 1e-5f) { v->left = 0; break; } }
    v->left--;
    v->av += v->dav; v->bar += v->dbar; v->ah += v->dah; v->na[0] += v->dna[0]; v->na[1] += v->dna[1];
    /* the glottis: the slope of the flow, 3x^2 - 4x^3 while open, cut when it closes. The cut is rounded over four samples at
     * the exact moment between two samples, so that nothing folds back from above */
    float w = v->phase + v->inc, e, x; v->seed ^= v->seed << 13; v->seed ^= v->seed >> 17; v->seed ^= v->seed << 5;
    float ns = (float)(int32_t)v->seed * 4.6566e-10f; int open = w < v->oq;
    float add0 = 0, add1 = 0, add2 = 0, add3 = 0;
    if (v->phase < v->oq && w >= v->oq) {                    /* closes d samples ago */
      float d = (w - v->oq) / v->inc, a = d, c = 1 - d;
      /* the step up, as a cubic B-spline draws it, against the plain step: two samples before the cut, two after */
      float a2 = a * a, c2 = c * c;
      add3 = a2 * a2 / 24; add2 = .5f - c * (2.f / 3) + c2 * c / 3 - c2 * c2 / 8;
      add1 = a * (2.f / 3) - a2 * a / 3 + a2 * a2 / 8 - .5f; add0 = -c2 * c2 / 24;
    }
    if (w >= 1) w -= 1;
    v->phase = w; x = w / v->oq; e = x < 1 ? (3 - 4 * x) * x * x : 0;
    float s = v->d3 + add3; v->d3 = v->d2 + add2; v->d2 = e + add1 + v->d1; v->d1 = add0;
    { float u = s; s += BRI * (s - v->lp); v->lp = u; }
    v->b1 += .11f * (s - v->b1); v->b2 += .11f * (v->b1 - v->b2);
    float y = s * v->av + ns * (open ? 1 : .3f) * v->ah;
    /* throat, nose, mouth */
    { lt_res *z = &v->nz; float q = (y - z->b * z->y1 - z->c * z->y2) * z->g; z->y2 = z->y1; z->y1 = y; y = run(&v->np, q); }
    for (int k = 6; k >= 0; k--) y = run(&v->r[k], y);
    /* hiss */
    float q = ns * (v->av > .1f && !open ? .45f : 1); float q0 = q;
    if (v->pre == 1) { q = q - 2 * v->n1 + v->n2; q *= .35f; }
    v->n2 = v->n1; v->n1 = q0;
    { float h = bp(&v->nb[0], q); y += 9 * (v->na[0] * h + v->na[1] * bp(&v->nb[1], q)); }
    y += v->b2 * v->bar * 1.2f;
    if (v->stopping) { v->fade -= 1.f / 128; if (v->fade <= 0) { start(v, v->next); v->av = v->bar = v->ah = v->na[0] = v->na[1] = 0; for (int k = 0; k < 7; k++) v->r[k].y1 = v->r[k].y2 = 0; v->np.y1 = v->np.y2 = v->nz.y1 = v->nz.y2 = 0; if (!v->on) { out[i++] = 0; break; } v->fade = 1; out[i] = 0; continue; } }
    y *= v->volume * v->fade * 2600;
    if (y > 24000) y = 24000 + 8000 * (1 - 8000 / (y - 24000 + 8000)); else if (y < -24000) y = -24000 - 8000 * (1 - 8000 / (-y - 24000 + 8000));
    out[i] = (int16_t)y;
  }
  return i;
}
