/* Phonemes to sound: lengths, melody and a cascade formant synthesizer after Klatt (1980). */
#include <math.h>
#include <string.h>
#include "sv_internal.h"
enum { PRIM = 1, SEC = 2, WSTART = 4, WEND = 8, SOFT = 16 };
#define PH(i) (&v->lang->sounds[v->seg[i].ph])
/* rules fitted to the speakers of one language */
#define EN (!v->lang->opts)
#define LT (v->lang->opts & SV_OPT_LITHUANIAN)
#define PL (v->lang->opts & SV_OPT_POLISH)
#define TWO_PI 6.2831853f
#define LT_RED .12f
#define LT_SOFT_TL .55f
#define LT_SOFT_TS 1.f
#define LT_WEAK 1.25f
#define LT_BURST 1.f
#define LT_HUM 1.2f
#define LT_ASP 8
#define LT_TAPF 13.f
#define LT_TAPR 8.f
#define LT_TAPD 1.5f
#define PLT .6f
#define PLZ 285.f

/* ---- timing and melody ---- */
typedef struct { uint8_t ph, fl; float d; } item;

static float hasty(float rate) { float u = rate > 1 ? 2.2f * (1 - 1 / rate) : 0; return u > 1 ? 1 : u; }      /* 0 at the normal speed, 1 from 1.8 times on */
int sv_build(sv_voice *v, char end) {
  int n = 0, fl = WSTART, lastv = -1, nucleus = -1, en = EN, lt = LT, pl = PL;  const char *p = v->phon;
  for (; *p && n < SV_PHON_MAX; p++) {                     /* first pass: sounds, still without lengths */
    if (*p == ' ') { if (n) v->seg[n - 1].flags |= WEND; fl = WSTART; continue; }
    if (*p == '!') { fl |= PRIM; continue; }
    if (*p == ',') { fl |= SEC; continue; }
    if (*p == ':') { if (n) v->seg[n - 1].flags |= 32; continue; }
    int k = sv_find(v->lang, *p); if (k < 0) continue;
    int vow = v->lang->sounds[k].flags & VOW; if (!vow && (fl & (PRIM | SEC))) continue;
    v->seg[n].ph = (uint8_t)k; v->seg[n].flags = (uint8_t)fl;
    if (vow) { lastv = n; if (fl & PRIM) nucleus = n; }
    fl = 0; n++;
  }
  if (!n) return 0;
  v->seg[n - 1].flags |= WEND;
  if (nucleus < 0) nucleus = lastv;
  int question = end == '?', open = end == ',' || end == ':' || end == ' ';
  if (question && v->lang->asks) for (const char *const *a = v->lang->asks; *a; a++) if (!strncmp(v->phon, *a, strlen(*a))) question = 0;

  /* lengths: a length per sound, times what surrounds it */
  int total = n, out = SV_PHON_MAX;
  static const float MS8 = 8.f;
  float speed = v->rate < .4f ? .4f : v->rate > 6 ? 6 : v->rate;
  for (int i = n - 1; i >= 0; i--) {                       /* from the end, writing at the far end of the same array */
    sv_seg s = v->seg[i]; const sv_ph *q = &v->lang->sounds[s.ph]; float k = 1;
    /* every rule is a factor, fitted to 1132 sentences of a speaker */
    int last = i >= lastv && lastv >= 0, wend = s.flags & WEND, hold = end == ' ';
    const sv_ph *f = i + 1 < n ? PH(i + 1) : 0;
    float d = s.flags & (PRIM | SEC) ? q->dur : q->weak;
    if (q->flags & VOW) {
      if (last) k *= hold ? 1.15f : 1.6f;
      if (wend) k *= pl ? .92f : .8f;
      else if (f) {
        /* before the last stop of a phrase the two lengths lie further apart ("bead" 1.3 times "beat"; the yardstick has 1.4) */
        if (f->flags & STOP) k *= en && i + 2 == n && !hold ? (f->flags & VOICED ? .86f : .66f) : f->flags & VOICED ? .82f : .74f;
        /* before the last hiss of a phrase too (the speaker's vowel before a final s is .86 of the one before a final z) */
        else if (f->flags & FRIC) k *= en && i + 2 == n && !hold ? (f->flags & VOICED ? .88f : .74f) : f->flags & VOICED ? .82f : .8f;
        else if (f->flags & NAS) k *= i + 2 < n && !(PH(i + 2)->flags & VOICED) && !(v->seg[i + 1].flags & WEND) ? en && last ? .52f : .67f : .76f;
        else if (!(f->flags & VOW)) k *= f->sym == '*' || pl ? .8f : .5f;
      }
      if (s.flags & 32) k *= 1.7f;
    } else {
      if (i > 0 && !(PH(i - 1)->flags & VOW)) k *= !pl ? .78f : q->flags & VOICED ? .85f : .66f;
      if (s.flags & WSTART && i && !pl) k *= 1.17f;
      if (pl && f && !wend && !(f->flags & (VOW | VOICED)) && (q->flags & (FRIC | VOICED)) == FRIC) k *= .6f;      /* s of st, sz of szcz */
      if (last) k *= hold ? 1 : 1.24f;
      if (f && !wend && v->seg[i + 1].flags & (PRIM | SEC)) k *= 1.13f;
      if (i == n - 1 && !hold) k *= en && (q->flags & (FRIC | VOICED)) == FRIC ? 1.38f : 1.15f;   /* a final s f sh is half as long again as a final z */
    }
    if (en) {      /* three lengths the general factors miss: ng at the end or before p t k, the i of "-ing", m n ng in "zones" (131 ms) */
      if (q->sym == 'N' && (i == n - 1 || (f && (f->flags & (STOP | VOICED)) == STOP))) k *= .8f;
      if (q->sym == 'I' && f && f->sym == 'N' && !(s.flags & PRIM)) k *= .75f;
      if (f && i + 2 == n && !hold && q->flags & NAS && (f->flags & (FRIC | VOICED)) == (FRIC | VOICED)) k = 120 / d;
    }
    if (v->lang->length) k = v->lang->length(v, i, n, lastv, end, k);
    if (pl && q->flags & STOP && q->sym > 0) k *= .8f;      /* p b k g, written for English, are shorter in Polish */
    d *= k * 1.09f * MS8; if (d < 24 * MS8) d = 24 * MS8;
    float fast = speed > 1 ? 1 / speed : 1 / (.35f + .65f * speed) ;
    d *= q->flags & STOP && speed > 1 ? powf(fast, .85f) : fast;
    if (pl && q->sym == (char)SV_PL_R && d < 20 * MS8) d = 20 * MS8;      /* a tap of the tongue does not get shorter with the speech around it */
    /* a stop is a closure, a burst and, for p t k before a voiced sound, a breath */
    int k1 = -1, k2 = -1; float d1 = 0, d2 = 0; uint8_t f1 = 0;
    if (q->flags & STOP) {
      int affr = pl ? q->next && v->lang->sounds[sv_find(v->lang, (char)q->next)].flags & FRIC : q->sym == 'C' || q->sym == 'J' || q->sym == 'c';      /* a stop that opens into a hiss */
      float share = lt ? (q->sym & 0x5f) == 'C' ? ((q->sym & 0x7f) == 'c' ? .655f : .68f) : (q->sym & 0x7f) == 'J' ? .44f : .54f : 0;
      int release = i + 1 == n || !(PH(i + 1)->flags & STOP) || affr || pl;
      if (q->next && release) {
        k1 = sv_find(v->lang, (char)q->next); const sv_ph *b = &v->lang->sounds[k1];
        if (affr) d1 = pl ? d * .58f : (b->sym == 'S' ? 72 : b->flags & VOICED ? 52 : 62) * MS8 * fast;
        else d1 = b->dur * MS8 * (speed > 1.5f ? .8f : 1);
        if (lt && b->flags & FRIC) d1 = d * share;       /* c č dž dz of Lithuanian: closure and hiss keep their proportion at every speed */
        if (!(q->flags & VOICED) && b->flags & INNER) {
          int clust = i > 0 && !(s.flags & WSTART) && v->lang->sounds[v->seg[i - 1].ph].sym == 's';
          float asp = i + 1 == n ? 22 : !(PH(i + 1)->flags & VOICED) ? 0 : clust ? 6 : v->seg[i + 1].flags & (PRIM | SEC) || s.flags & WSTART ? 42 : 24;
          if (!(PH(i + 1 < n ? i + 1 : i)->flags & VOW) && i + 1 < n && asp > 30) asp += 14;
          if (lt && i + 1 < n) asp = asp > 0 ? LT_ASP : 0;
          if (pl) asp = i + 1 == n ? 22 : !(PH(i + 1)->flags & VOICED) ? 0 : q->sym == 'p' ? 12 : 0;
          if (asp > 0) { k2 = sv_find(v->lang, 'H'); d2 = asp * MS8 * (speed > 1 ? powf(fast, .8f) : fast); if (i + 1 == n) f1 = SOFT; 
            if (en && q->sym == 't' && asp > 23) { float m = d2 * 14 / asp; d1 += m; d2 -= m; } }   /* t: more of it hiss, less of it breath */
        }
      }
      /* p t k after a voiced consonant ("of tea", "smooth planks") keep a closure long enough to be heard as silence;
         without it the voice runs up to the burst and they turn into d or n */
      float least = (en && !(q->flags & VOICED) && i > 0 && (PH(i - 1)->flags & (VOICED | VOW)) == VOICED ? 38 : 18) * MS8 * fast;
      if (lt && k1 >= 0 && v->lang->sounds[k1].flags & FRIC) { float u = hasty(speed); least = (27 * (1 - u) + 36 * powf(fast, .1f) * u) * MS8; }      /* a shorter silence is not heard, and c turns into s, č into š */
      if (k1 >= 0) { d -= d1 + d2; if (d < least) d = least; }
      /* the last stop of a phrase is let go slowly, as the yardstick does: a longer hiss in "birch", a burst one can hear in "bag",
         more breath after "back"; this is added time, the closure keeps its own */
      if (en && k1 >= 0 && i + 1 == n) { d1 *= v->lang->sounds[k1].flags & FRIC ? 1.4f : q->flags & VOICED ? 4 : 1; d2 *= 1.8f; }
      if (i == 0 && (en || !(q->flags & VOICED))) d = 10 * MS8;      /* nobody hears a closure after silence; the voice in b d g of Lithuanian and Polish is heard */
      if (i == 0 && lt && q->flags & VOICED) d = 70 * MS8;
    }
    if (k2 >= 0 && out > i + 1) { out--; v->seg[out].ph = (uint8_t)k2; v->seg[out].flags = f1; v->seg[out].dur = (uint16_t)d2; v->f0seg[out] = 0; }
    if (k1 >= 0 && out > i + 1) { out--; v->seg[out].ph = (uint8_t)k1; v->seg[out].flags = f1; v->seg[out].dur = (uint16_t)d1; v->f0seg[out] = 0; }
    if (out <= i) return 0;
    out--; s.dur = (uint16_t)(d < 1 ? 1 : d); if (i == nucleus) s.flags |= 64; if (i == lastv) s.flags |= 128; v->seg[out] = s;
  }
  total = SV_PHON_MAX - out;
  memmove(v->seg, v->seg + out, (size_t)total * sizeof *v->seg);

  /* melody in 1/16 semitone, reached at the end of each sound */
  int seen = 0, past = 0; float cur = 2;
  for (int i = 0; i < total; i++) {
    /* the line the melody hangs on falls 3.6 semitones over a phrase; a phrase of a few sounds ("one," "two,") falls
     * less, or the same word got a different height depending on how many letters it has */
    const sv_ph *q = PH(i); int f = v->seg[i].flags; float base = 2.2f - 3.6f * (float)i / (float)(en && total < 16 ? 16 : total), y;
    if (q->flags & VOW) {
      if (f & 64) {
        past = 1;
        y = question ? (f & 128 ? 5.f : .3f) : open ? base + (f & 128 ? 2.4f : 2.6f) : f & 128 ? -4.2f : base - .2f;
        /* the rise comes before the last accent */
        if (!question && i > 0) for (int a = i - 1; a >= 0 && !(PH(a)->flags & VOW); a--) v->f0seg[a] = (int16_t)(16 * (base + (open ? 1.2f : seen ? 2.2f : 3.f)));
      } else if (past) y = question ? (f & 128 ? 5.5f : 2.f) : open ? base + (f & 128 ? 2.f : .2f) : f & 128 ? -4.6f : -2.8f;
      else if (f & PRIM) { y = base + (seen ? 2.f : 3.f); seen++; }
      else y = base + .3f * (cur - base);                 /* what has no stress leans on its neighbour */
      if (question && v->lang->opts & SV_OPT_QUESTION_PEAK) y = f & 64 ? 4.6f : past ? (f & 128 ? -1.5f : .6f) : y;
      cur = y;
    } else y = past ? cur : cur + (base - cur) * .25f;
    v->f0seg[i] = (int16_t)(16 * y);
  }
  return total;
}

/* ---- filters ---- */
static void pole(sv_res *r, float f, float bw) {
  float g = expf(-(TWO_PI / 2) * bw / SV_RATE_HZ);
  float c = -g * g, b = 2 * g * cosf(TWO_PI * f / SV_RATE_HZ), a = 1 - b - c;
  if (r->c == 0) { r->b = b; r->c = c; r->a = a; }
  r->db = (b - r->b) / SV_FRAME; r->dc = (c - r->c) / SV_FRAME; r->da = (a - r->a) / SV_FRAME;      /* glides there within the frame */
}
static void peak(sv_res *r, float f, float bw) {            /* unity gain at the peak */
  if (f > SV_RATE_HZ * .46f) f = SV_RATE_HZ * .46f;
  pole(r, f, bw); r->a = (1 + r->c) * .5f; r->da = .5f * r->dc;
}
static inline float run(sv_res *r, float x) { r->b += r->db; r->c += r->dc; r->a += r->da; float y = r->a * x + r->b * r->y1 + r->c * r->y2; r->y2 = r->y1; r->y1 = y; return y; }
static inline float runp(sv_res *r, float x, float x2) { r->b += r->db; r->c += r->dc; r->a += r->da; float y = r->a * (x - x2) + r->b * r->y1 + r->c * r->y2; r->y2 = r->y1; r->y1 = y; return y; }
static float level(int db) { return db ? powf(10.f, (float)(db - 60) * .05f) : 0; }

/* ---- one sound ---- */
static float target(const sv_voice *v, int i, int p, int second) {
  const sv_ph *q = PH(i);
  if (p == 3) return q->flags & NAS ? (PL && (q->sym == (char)SV_PL_M || q->sym == (char)SV_PL_N || q->sym == (char)SV_PL_NI) ? PLZ : 450.f) : 270.f;      /* the Polish m n ń: a fuller hum; the glides of ą ę stay as they were */
  float f = second && q->g1 ? (p == 0 ? q->g1 : p == 1 ? q->g2 : q->g3) : (p == 0 ? q->f1 : p == 1 ? q->f2 : q->f3);
  if (f == 0) {                                            /* h takes the shape of what follows */
    if (LT && i > 0 && PH(i - 1)->sym & 0x80) return target(v, i - 1, p, 1);                     /* but after a soft k of Lithuanian it keeps the shape of the k */
    if (i + 1 < v->nseg && PH(i + 1)->f1) return target(v, i + 1, p, 0);
    if (i > 0 && PH(i - 1)->f1) return target(v, i - 1, p, 1);
    return p == 0 ? 500.f : p == 1 ? 1450.f : 2500.f;
  }
  if (EN && p == 1 && q->sym == 'N' && i > 0 && PH(i - 1)->f2 < 1500) return 1130;   /* ng after a back vowel: where the tongue was */
  if (EN && p < 2 && q->sym == '&' && i + 1 < v->nseg && PH(i + 1)->flags & NAS) return p ? 1930 - 100 * second : 590 + 30 * second;   /* "ran": a closer vowel than in "rat" */
  if (second < 2 && q->flags & VOW && !(v->seg[i].flags & (PRIM | SEC)) && !PL) {   /* weak vowels move to the middle */
    static const float mid[] = {480, 1450, 2600};
    if (q->flags & SV_TRILL) { if (i + 1 < v->nseg && PH(i + 1)->flags & VOW) {} else if (p) f += (mid[p] - f) * LT_RED; else if (f > 600) f += (510 - f) * .3f; }   /* a long vowel of Lithuanian: the open ones close, the others keep their height and lose part of their colour (not the first half of ei) */
    else f += (mid[p] - f) * .1f;
  }
  return f;
}
static float border(const sv_voice *v, int i, int p) {     /* between i and i+1 */
  if (i < 0) return target(v, 0, p, 0);
  if (i + 1 >= v->nseg) return target(v, i, p, 1);
  float a = target(v, i, p, 1), b = target(v, i + 1, p, 0); int ra = PH(i)->rank, rb = PH(i + 1)->rank;
  if (p == 3) return (PH(i)->flags & NAS) ? a * .5f + b * .5f : (PH(i + 1)->flags & NAS) ? b * .5f + a * .5f : 270;
  const sv_ph *d = PH(ra >= rb ? i : i + 1); float k = .01f * (p == 0 ? d->k1 : p == 1 ? d->k2 : d->k3);
  return ra >= rb ? a + (b - a) * k : b + (a - b) * k;
}
static void enter(sv_voice *v) {
  int i = v->iseg; const sv_ph *q = PH(i);
  v->t = 0; v->dur = v->seg[i].dur / 8.f;
  for (int p = 0; p < 4; p++) { v->fa[p] = border(v, i - 1, p); v->fm[p] = target(v, i, p, 0); v->fz[p] = target(v, i, p, 1); v->fb[p] = border(v, i, p); }
  float slow = v->rate > 1 ? 1 / v->rate : 1;
  v->tl = (q->flags & VOW && i > 0 ? PH(i - 1)->tr : q->tr * .6f) * slow; v->tr = (q->flags & VOW && i + 1 < v->nseg ? PH(i + 1)->tr : q->tr * .6f) * slow;
  if (q->sym == 'H') { v->tl = v->dur; v->tr = 0; }          /* the move into the vowel happens in the breath of p t k */
  if (v->tl + v->tr > v->dur) { float k = v->dur / (v->tl + v->tr); v->tl *= k; v->tr *= k; }
  /* r after silence ("Rice"): the speaker holds it at 320, 950 and 1550 Hz, lips rounded, and opens into the vowel;
     on the formants it has after a vowel, and at full voice at once, it was a short vowel before the word ("her eyes") */
  if (EN && q->sym == 'r' && (!i || !v->seg[i - 1].ph)) for (int p = 0; p < 3; p++) v->fa[p] = v->fm[p] = v->fz[p] = p == 0 ? 320 : p == 1 ? 950 : 1550;
  if (LT && q->flags & VOW && i > 0 && PH(i - 1 - (i > 1 && PH(i - 1)->sym == 'H'))->sym & 0x80 && v->fm[1] < v->fa[1]) v->tl = v->dur * (q->flags & SV_TRILL ? LT_SOFT_TL : LT_SOFT_TS);   /* after a soft consonant a back vowel comes back from the front all the way through */
  float from = i ? v->f0seg[i - 1] : v->f0seg[0], to = v->f0seg[i];
  if (!i) v->f0a = v->f0b = from / 16;
  /* The pitch follows its targets about 45 ms late (the larynx in frame()). When the last vowel of a phrase is short
   * and no voiced sound follows it ("six", "eight", "text?"), the final fall or rise was cut off half way, which sounds
   * unfinished. There the target is reached 45 ms before the end of the vowel, so that the voice gets there too. */
  float len = v->dur;
  if (EN && v->seg[i].flags & 128 && (i + 1 >= v->nseg || !(PH(i + 1)->flags & VOICED))) { len -= 45 * slow; if (len < v->dur * .4f) len = v->dur * .4f; }
  v->f0 = from / 16; v->f0step = (to - from) / 16 / (len > 1 ? len : 1);
}
static float ease(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }

static int next_phrase(sv_voice *v) {
  for (;;) {
    char e = sv_phonemes(v->lang, v->text, &v->at, v->phon, SV_PHON_MAX * 3 / 5);
    if (!e) return 0;
    v->nseg = (uint16_t)sv_build(v, e);
    if (!v->nseg) continue;
    if (v->nseg < SV_PHON_MAX && e != ' ' && v->text[v->at]) {   /* a pause, only when something follows */
      sv_seg s = {0, 0, 0}; s.dur = (uint16_t)((e == ',' ? 130 : 260) * 8 / (v->rate < .5f ? .5f : v->rate));
      v->f0seg[v->nseg] = v->f0seg[v->nseg - 1]; v->seg[v->nseg++] = s;
    }
    v->iseg = 0; enter(v); return 1;
  }
}

static void frame(sv_voice *v) {
  const int en = EN, lt = LT, pl = PL;
  const float ms = 1000.f * SV_FRAME / SV_RATE_HZ;
  const sv_ph *q = PH(v->iseg), *none = v->lang->sounds, *was = v->iseg ? PH(v->iseg - 1) : none, *next = v->iseg + 1 < v->nseg ? PH(v->iseg + 1) : none;   /* its neighbours; the first row is silence */
  int begin = was == none, edge = next == none, fl = v->seg[v->iseg].flags; float f[4], t = v->t;
  float tap = 0; int isr = 0;
  if ((q->flags & (SV_TRILL | VOW)) == SV_TRILL) {       /* r is one tap of the tongue tip: in the middle before a vowel, else at once and a short vowel-like sound after it */
    int pv = v->iseg && PH(v->iseg - 1)->flags & VOW, nv = v->iseg + 1 < v->nseg && PH(v->iseg + 1)->flags & VOW;
    tap = t - (nv ? (pv ? .5f : .6f) * v->dur : 10); tap = 1 - (tap < 0 ? -tap / LT_TAPF : tap / (nv ? LT_TAPR : 12));
    if (tap < 0) tap = 0;
    isr = 1 + !nv;
  }
  for (int p = 0; p < 4; p++) {
    float x = v->fm[p];
    if (q->g1) x += (v->fz[p] - x) * ease((t / v->dur - .25f) / .55f);
    float tl = v->tl, tr = v->tr, left = v->dur - t;
    if (en && p == 3) { if (tl > 6) tl = 6; if (tr > 6) tr = 6; }   /* the nose opens and shuts at once */
    else if (en && !p && q->flags & VOW && !(next->flags & NAS)) tr *= .5f;   /* the jaw stays open longer than the tongue stays put */
    if (t < tl) x = v->fa[p] + (x - v->fa[p]) * sinf(TWO_PI / 4 * t / tl);
    if (left < tr) { float w = 1 - sinf(TWO_PI / 4 * (left < 0 ? 0 : left) / tr); x += (v->fb[p] - x) * w; }
    f[p] = x;
  }
  f[0] -= 130 * tap;
  float b1 = q->b1 * 2.f, b2 = q->b2 * 2.f, b3 = q->b3 * 2.f * .8f;
  v->bw1 += (b1 - v->bw1) * .5f;
  pole(&v->r[0], f[0], v->bw1); pole(&v->r[1], f[1], b2); pole(&v->r[2], f[2], b3);
  /* the nose: a pole at 270 and a zero that leaves it when m n N are near */
  float g = expf(-(TWO_PI / 2) * 100 / SV_RATE_HZ), zc = -g * g, zb = 2 * g * cosf(TWO_PI * f[3] / SV_RATE_HZ), za = 1 / (1 - zb - zc);
  float noseb = -zb * za, nosec = -zc * za;

  float av = level(q->av) * (fl & (PRIM | SEC) || !(q->flags & VOW) ? 1.f : pl ? .93f : .64f), ah = level(q->ah), af = level(q->af) * .42f;
  if (lt) {                 /* Lithuanian: stress is less a matter of loudness, bursts are soft, b d g hum to the end */
    if (!(fl & (PRIM | SEC)) && q->flags & VOW) av *= LT_WEAK;
    if (q->flags & INNER) af *= LT_BURST;
    if (q->flags & (STOP | INNER) && q->flags & VOICED) av *= LT_HUM;
  }
  if (fl & SOFT) { ah *= en ? .6f : .4f; af *= en ? .8f : .6f; }      /* the release at the end of a phrase: softer than before a vowel, but heard */
  if (q->flags & STOP && q->flags & VOICED) av *= t < v->dur * .7f ? 1.f : .6f;
  if (q->sym == 'R') av *= .55f + .45f * cosf(TWO_PI * t / 38);
  /* ... and its voice swells over 70 ms (the speaker's takes 45 to 80 ms from 25 dB under the vowel to 6 dB under; ours took 6 to 20) */
  if (en && q->sym == 'r' && begin && t + ms < 70) av *= (t + ms) * (t + ms) * (1 / 4900.f);
  /* m n N before silence are 4 dB weaker and die away over their last 45 ms (the speaker's take 35 ms). That needs a hum with
     something in it above 500 Hz (F1 470 in the table): with F1 at 300 a weak hum was a b or a d */
  if (en && q->flags & NAS && edge) { av *= .65f; if (v->dur - t < 45) av *= (v->dur - t > 0 ? v->dur - t : 0) / 45; }
  if (en && q->sym == 'Z' && was->sym == 'J') av *= .35f;   /* "jeep": the hiss of j has little voice */
  if (isr) { av *= expf(-LT_TAPD * tap) * (isr > 1 ? .87f : 1); v->av += (av - v->av) * .6f; }      /* faster than a vowel swells */
  if (pl && !v->iseg && q->flags & FRIC && t < 45) { av *= t / 45; af *= t / 45; }      /* a hiss opens a phrase softly, or ż and z turn into b and d */
  if (pl && q->sym == (char)SV_PL_R) { float a = (v->iseg && PH(v->iseg - 1)->flags & VOW ? 7 : 3) * (v->rate > 1 ? 1 / v->rate : 1); if (t > a && t < a + 12) av *= .22f; }      /* one tap of the tongue, 12 ms a fifth as loud and never silent, at once after an opening and 7 ms after a vowel; the level follows with its own inertia */
  if (v->iseg + 2 >= v->nseg && q->flags & VOW && v->dur - t < 60 && v->iseg + 1 >= v->nseg) av *= .25f + .75f * (v->dur - t > 0 ? v->dur - t : 0) / 60;
  if (q->flags & VOW) ah += v->breath * .06f;
  float n1 = q->n1, m1 = q->m1, n2 = q->n2;
  if (en && q->sym == 'Q' && v->iseg + 1 < v->nseg && target(v, v->iseg + 1, 2, 0) < 2000) { n2 = 2000; af *= .7f; }   /* t before r is lower and softer */
  if ((q->sym == 'K' || q->sym == 'G' || q->sym == 'x') && v->iseg + 1 < v->nseg) { /* before l r w the speaker's burst lies under their second formant ("glue": 500 to 1000 Hz), not over it as before a vowel */
    int son = en && (next->flags & (SON | VOW)) == SON;
    n1 = target(v, v->iseg + 1, 1, 0) * (son ? .85f : 1.08f); if (n1 < (son ? 800 : 1100)) n1 = son ? 800 : 1100; if (n1 > 2800) n1 = 2800; }
  if (pl && q->flags & FRIC && t < 14 && v->iseg && PH(v->iseg - 1)->flags & STOP && n1 < 4000) n1 += (4000 - n1) * (1 - t / 14);   /* c, cz, ć open at the teeth: the hiss comes down from there */
  /* c č of Lithuanian: in quick speech the silence is cut off sharply and the hiss opens with a t, or they are heard as s š */
  int ts = lt && v->iseg && PH(v->iseg - 1)->next == (uint8_t)q->sym && q->flags & FRIC; float hurry = lt ? hasty(v->rate) : 0;
  if (ts && t < 10) { float u = (1 - t / 10) * hurry; af *= 1 + 1.6f * u; n1 += (3300 - n1) * u; m1 += (1200 - m1) * u; }
  if (q->af) { peak(&v->n[0], n1, m1); peak(&v->n[1], n2, q->m2); }
  float na = af * 2.6f * sqrtf(600.f / (m1 > 1 ? m1 : 600)), nb = af * 2.6f * (float)q->a2 * .01f * sqrtf(600.f / (q->m2 ? q->m2 : 600)), nby = af * (float)q->by * .012f;
  if (en && q->sym == 'T' && !begin && next->flags & VOW) {   /* th before a vowel sinks and comes back as the tongue lets go */
    float u = t / v->dur, k = u < .75f ? 1 - .8f * u : 4 * u - 2.6f; na *= k; nb *= k; nby *= k; }
  if (en && q->flags & FRIC) {
    /* s z sh zh: the two noise peaks are added with opposite signs, as neighbouring branches of a parallel synthesizer are.
     * Between the peaks they then fill in instead of leaving a notch, and outside they cancel, so the band gets steep sides:
     * s is one broad band from 3.7 kHz to the top, sh one from 2.2 to 3.7 kHz that is 8 dB down at 4.5 kHz. Costs nothing per sample.
     * (n1 > 2400 is the same test that picks the steeper noise slope for these four sounds below; f v th dh and the bursts are as before.) */
    if (q->n1 > 2400) nb = -nb;
    /* next to silence a fricative swells and dies away (a commercial synthesizer measured: s rises in 35 ms and falls in 50-70 ms);
     * it used to start within 10 ms and to be cut off at full level at the end of a sentence. Here: 28 ms in, 40 ms out.
     * f and th after silence begin near nothing and swell up to the vowel all the way ("thick", "four"). */
    float left = v->dur - t, k = 1;
    if (begin) { k = (t + ms) / (q->flags & VOICED || q->n1 > 2400 ? 28 : v->dur); if (k > 1) k = 1; if (!(q->flags & VOICED) && q->n1 <= 2400) k *= k; }
    if (edge && left < 40) k *= left > 6 ? (left - 6) / 34 : 0;   /* the gains lag two frames */
    na *= k; nb *= k; nby *= k; av *= k;
    /* z and zh before silence lose their voice on the way and hiss more, as the speaker's do (voice 17 dB lower than between
       vowels, hiss 3 dB higher); with full voice to the end and a weak hiss they were a d */
    if (q->flags & VOICED && q->n1 > 2400 && edge) { float u = t / v->dur; av *= (1 - u) * (1 - u); na *= 1 + .8f * u; nb *= 1 + .8f * u; }
  }
  if (!q->af) { na = nb = nby = 0; for (int k = 0; k < 2; k++) v->n[k].db = v->n[k].dc = v->n[k].da = 0; }
  float dhm = ((q->af ? q->n1 > 2400 : v->hm) - v->hm) / SV_FRAME;
  if (v->za == 0) { v->za = za; v->zb = noseb; v->zc = nosec; }
  float dza = (za - v->za) / SV_FRAME, dzb = (noseb - v->zb) / SV_FRAME, dzc = (nosec - v->zc) / SV_FRAME;

  float sm = .13f * (v->rate > 1 ? v->rate : 1); if (sm > .6f) sm = .6f;      /* a larynx has inertia */
  float want = v->f0 + v->f0step * t, to = v->f0seg[v->iseg] * (1 / 16.f);
  if (v->f0step > 0 ? want > to : want < to) want = to;     /* arrived early, see enter() */
  v->f0a += (want - v->f0a) * sm; v->f0b += (v->f0a - v->f0b) * sm;
  float lively = v->range > 1 && v->f0b < 0 ? 1 + (v->range - 1) * .4f : v->range;       /* above 1 the rises grow, the falls only a little: the voice has no room below */
  float hz = v->pitch * powf(2.f, v->f0b * lively / 12); if (hz < 75) hz = 75 - (75 - hz) * .35f;       /* lower than this a voice creaks */
  float inc = hz / SV_RATE_HZ, per = 1 / inc, oq = .58f + .12f * v->breath;
  float fast = q->flags & INNER && t < ms ? 1 : .45f;         /* bursts start at once */
  if (ts && t < ms) fast = .45f + .55f * hurry;
  if (pl && q->flags & FRIC && t < ms && v->iseg && PH(v->iseg - 1)->flags & STOP) fast = .7f;      /* and so does the hiss of c, cz, ć */
  float dav = (av - v->av) * (lt && q->flags & STOP && !(q->flags & VOICED) && q->next && v->lang->sounds[sv_find(v->lang, (char)q->next)].flags & FRIC ? .45f + .35f * hurry : .45f) / SV_FRAME, dah = (ah - v->ah) * fast / SV_FRAME, dna = (na - v->na) * fast / SV_FRAME, dnb = (nb - v->nb) * fast / SV_FRAME, dby = (nby - v->nby) * fast / SV_FRAME;
  /* tc: the pole after the source, a little brighter for the vowels of Lithuanian and Polish.
   * The four-sample edge below is 1 to 6 dB weaker from 2 to 5 kHz than a plain step; the negative values give that back
   * (voiced speech within .7 dB in every 500 Hz band, measured).
   * English n and ng have a duller source (.45): their upper formants then lie where the speaker's do, and the fall above
   * 1 kHz at the vowel's edge is the speaker's (11 dB in 8 ms; 7 without it, and "new" became "lure"). m has the vowels' source.
   * The murmur of Polish ń is a hum too: it goes dull over 20 ms and bright again from 20 ms before it opens. */
  float tc = en ? (q->sym == 'n' || q->sym == 'N' ? .45f : -.18f) : q->flags & VOW ? -.37f : -.18f;
  if (pl && q->sym == (char)SV_PL_NI) { float w = t / 20, e = (v->dur - t) / 25 + .25f; if (e < w) w = e; tc += (PLT - tc) * (w > 1 ? 1 : w < 0 ? 0 : w); }
  else if (pl && v->iseg && PH(v->iseg - 1)->sym == (char)SV_PL_NI && t < 10) tc += (PLT - tc) * .25f * (1 - t / 10);
  const float sh = .3f; float vol = v->volume * 21500.f * (v->pitch > 105 ? sqrtf(105 / v->pitch) : 1);
  static const float QUIET = 1e-18f;
  /* The last sound of all was cut off at full level, a tick after every announcement: its last 30 ms now die away
   * (half of it if it is shorter than 60 ms). One addition per sample, and only the volume moves. */
  float dvol = 0;
  if (v->iseg + 1 >= v->nseg && !v->text[v->at]) {
    float len = v->dur < 60 ? v->dur * .5f : 30, a = (v->dur - t) / len, b = (v->dur - t - ms) / len;
    if (b < 0) b = 0;
    if (b > 1) b = 1;
    if (a > 1) a = 1;
    dvol = vol * (b - a) / SV_FRAME; vol *= a;
  }
  float wh1 = v->last, wh2 = v->dcx;
  for (int i = 0; i < SV_FRAME; i++) {
    v->av += dav; v->ah += dah; v->na += dna; v->nb += dnb; v->nby += dby;
    v->phase += inc; if (v->phase >= 1) v->phase -= 1;
    /* the flow through the vocal folds is x*x*(1-x); this is its slope, with the edge at the closure smoothed */
    float x = v->phase / oq, s = x < 1 ? 2 * x - 3 * x * x : 0, e = (v->phase - oq) * per;
    /* The closure is a step that falls between two samples. A step drawn sample by sample folds its overtones back
     * from above half the sample rate as tones that fit no harmonic; so the two samples before it and the two after
     * get the difference to a step that went through a cubic B-spline (4 samples a period, the rest untouched). */
    if (e > -2 && e < 2) {
      float a = e < 0 ? -e : e, u = 2 - a, c = u * u * u * u * (1 / 24.f);
      if (a < 1) { u = 1 - a; c -= u * u * u * u * (1 / 6.f); }
      s += e < 0 ? c : -c;
    }
    v->tilt += (s - v->tilt) * (1 - tc);
    v->seed = v->seed * 1664525u + 1013904223u; float w = (float)(int32_t)v->seed * 4.6566e-10f;
    float open = x < 1 ? 1 : .45f;
    float y = v->tilt * v->av + w * v->ah * .42f * (v->av > .05f ? open : 1) + QUIET;
    { float in = y; v->za += dza; v->zb += dzb; v->zc += dzc; y = v->za * in + v->zb * v->nz1 + v->zc * v->nz2; v->nz2 = v->nz1; v->nz1 = in; }
    y = run(&v->r[5], y);
    for (int k = 4; k >= 0; k--) y = run(&v->r[k], y);
    { float in = y; y = (y - sh * v->hs) / (1 - sh); v->hs = in; }
    float h = w * (v->av > .05f ? open : 1);
    v->hm += dhm; float hx = v->hm * .5f * (h - 2 * wh1 + wh2) + (1 - v->hm) * (h - wh2);     /* s and sh have nothing below their peaks */
    y = y * .55f + runp(&v->n[0], hx * v->na, 0) + runp(&v->n[1], hx * v->nb, 0) + (h - wh1) * v->nby;
    wh2 = wh1; wh1 = h;
    v->dc += (y - v->dc) * .01f; y -= v->dc;
    y *= vol; vol += dvol; float lim = (y < 0 ? -y : y) - 20000; if (lim > 0) { lim = 20000 + 12000 * lim / (lim + 12000); y = y < 0 ? -lim : lim; }
    v->out[i] = (int16_t)y;
  }
  v->last = wh1; v->dcx = wh2; v->outn = SV_FRAME; v->outi = 0;
  v->t += ms;
  while (v->t >= v->dur) {
    float over = v->t - v->dur;
    if (++v->iseg >= v->nseg) { if (!next_phrase(v)) { v->state = 2; v->t = 0; } return; }
    enter(v); v->t = over;
  }
}

/* One frame that leads from a sample to zero in a soft curve, instead of a click. */
static void fade(sv_voice *v, float from) {
  for (int i = 0; i < SV_FRAME; i++) { float k = (float)(SV_FRAME - 1 - i) / SV_FRAME; v->out[i] = (int16_t)(from * k * k * (3 - 2 * k)); }
  v->outn = SV_FRAME; v->outi = 0;
}
static void tail(sv_voice *v) { fade(v, v->out[SV_FRAME - 1]); v->dc = 0; v->state = 0; }

void sv_init(sv_voice *v, const sv_lang *lang) {
  memset(v, 0, sizeof *v); v->lang = lang; v->rate = 1; v->pitch = 105; v->range = 1; v->breath = .15f; v->volume = 1; v->seed = 1;
}
void sv_speak(sv_voice *v, const char *s) {
  size_t n = strlen(s); if (n >= SV_TEXT_MAX) { n = SV_TEXT_MAX - 1; while (n && ((uint8_t)s[n] & 0xc0) == 0x80) n--; }
  /* New text in the middle of a word (a tuning knob does that at every step) dropped the output to zero from wherever
   * it was, a loud click. The sample that went out last is now led to zero first. */
  int16_t was = v->outi ? v->out[v->outi - 1] : 0;
  memcpy(v->text, s, n); v->text[n] = 0; v->at = 0; v->outn = v->outi = 0;
  if (was) fade(v, was);
  memset(v->r, 0, sizeof v->r); memset(v->n, 0, sizeof v->n);
  v->nz1 = v->nz2 = v->hs = v->phase = v->tilt = v->av = v->ah = v->na = v->nb = v->nby = v->dc = 0; v->bw1 = 80;   /* hs: or the new text began with a spike */
  pole(&v->r[3], 3500, 150); pole(&v->r[4], 4450, 220); pole(&v->r[5], 270, 100);
  v->state = next_phrase(v) ? 1 : 0;
}
void sv_stop(sv_voice *v) {                               /* the fade starts at the sample that went out last */
  if (v->outi) v->out[SV_FRAME - 1] = v->out[v->outi - 1];
  if (v->state) v->state = 2;
  v->outi = v->outn;
}
size_t sv_render(sv_voice *v, int16_t *buf, size_t n) {
  size_t k = 0;
  while (k < n) {
    if (v->outi < v->outn) { buf[k++] = v->out[v->outi++]; continue; }
    if (v->state == 1) frame(v); else if (v->state == 2) tail(v); else break;
  }
  return k;
}
