/* Text to phonemes: splits a phrase into words, numbers, symbols and letters. */
#include <string.h>
#include "sv_internal.h"
int sv_find(const sv_lang *l, char c) { for (int i = 0; i < l->nsounds; i++) if (l->sounds[i].sym == c) return i; return -1; }
#define AT(c) ((c) == '\'' ? 27 : (unsigned)((c) - 'a') < 26 ? (c) - 'a' : 26)   /* 26: not a letter */
static int alpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static int upper(char c) { return c >= 'A' && c <= 'Z'; }
static int digit(char c) { return c >= '0' && c <= '9'; }
static int vowel(char c) { return c && strchr("aeiouy", c) != 0; }
static int phvowel(char c) { return c && strchr("iIeE&AaOoUuV@3y=12456", c) != 0; }

static const char *exception(const sv_lang *l, const char *w) {
  static char out[40];
  if (!l->words || w[0] < 'a' || w[0] > 'z') return 0;
  const uint8_t *p = l->words + l->words_at[w[0] - 'a'], *e = l->words + l->words_at[w[0] - 'a' + 1];
  int same = 1, n = (int)strlen(w);      /* same: letters of w that match the last entry */
  while (p < e) {
    int sh = *p >> 4, su = *p & 15; p++;
    if (sh <= same) {                                  /* only then can this one be nearer */
      int k = 0; while (k < su && sh + k < n && (char)p[k] == w[sh + k]) k++;
      same = sh + k;
      if (k == su && same == n) {
        p += su; int m = *p++, o = 0;
        for (int i = 0; i < m && o < 38; i++) { if (p[i] & 128) out[o++] = '!'; out[o++] = (char)(p[i] & 127); }
        out[o] = 0; return out;
      }
    }
    p += su; p += *p + 1;
  }
  return 0;
}

static int groups(const char *a, const char *e) {
  int n = 0; for (const char *p = a; p < e; p++) if (vowel(*p) && (p == a || !vowel(p[-1]))) n++;
  return n > 7 ? 7 : n;
}
static size_t put(char *o, size_t n, size_t max, const char *s) { while (*s && n + 1 < max) o[n++] = *s++; o[n] = 0; return n; }

static void trees(const sv_lang *l, const char *w, char *out, size_t max) {
  int len = (int)strlen(w), st = 0; size_t n = 0;
  for (int i = 0; i < len; i++) {
    uint32_t t = l->trees_at[AT(w[i])]; if (t == 0xffffffffu) continue;
    const uint8_t *p = l->trees + t;
    int gl = groups(w, w + i), gr = groups(w + i + 1, w + len);
    while (*p != 0xff) {
      int pos = p[0] >> 4, f; uint32_t mask = (uint32_t)(p[0] & 15) << 24 | (uint32_t)p[1] << 16 | p[2] << 8 | p[3];
      if (pos < 10) { int j = i + (pos < 5 ? pos - 5 : pos - 4); f = j >= 0 && j < len ? AT(w[j]) : 26; }
      else f = pos == 10 ? gl : pos == 11 ? gr : st;
      p += 6 + ((mask >> f & 1) ? 0 : p[4] | p[5] << 8);
    }
    for (const char *s = l->outs[p[1]]; *s && n + 1 < max; s++) {
      if (*s == '!') { out[n++] = st ? ',' : '!'; st = 1; } else out[n++] = *s;
    }
  }
  out[n] = 0;
}

/* ---- rules written by hand: the first one that fits wins ---- */
static int in_class(const sv_lang *l, char id, const char *s, int back) {   /* length of a class member at s / before s */
  for (const sv_class *c = l->classes; c && c->id; c++) if (c->id == id) {
    const char *p = c->letters;
    while (*p) {
      const char *e = strchr(p, ' '); int n = e ? (int)(e - p) : (int)strlen(p);
      if (!strncmp(back ? s - n : s, p, (size_t)n)) return n;
      p += n; if (*p) p++;
    }
  }
  return 0;
}
static int fits(const sv_lang *l, const char *start, const char *s, const char *ctx, int back) {
  int n = (int)strlen(ctx);
  for (int k = 0; k < n; k++) {
    char c = back ? ctx[n - 1 - k] : ctx[k];
    if (c == '#') { if (back ? s != start : *s != 0) return 0; continue; }
    if (upper(c)) {
      int m = back && s == start ? 0 : in_class(l, c, s, back); if (!m) return 0;
      s += back ? -m : m; continue;
    }
    if (back) { if (s == start || s[-1] != c) return 0; s--; } else { if (*s != c) return 0; s++; }
  }
  return 1;
}
static void rules(const sv_lang *l, const char *w, char *out, size_t max) {
  char pad[48]; pad[0] = pad[1] = pad[2] = pad[3] = 1; strncpy(pad + 4, w, 43); pad[47] = 0;   /* room to look back */
  const char *s = pad + 4; size_t n = 0; out[0] = 0;
  while (*s) {
    const sv_rule *r = l->rules; int m = 0;
    for (; r->match; r++) {
      m = (int)strlen(r->match);
      if (!strncmp(s, r->match, (size_t)m) && fits(l, pad + 4, s, r->left, 1) && fits(l, pad + 4, s + m, r->right, 0)) break;
    }
    if (r->match) { n = put(out, n, max, r->out); s += m; } else s++;
  }
}

static void stress(const sv_lang *l, char *o, size_t max) {
  size_t n = strlen(o); char *p = strchr(o, '!');
  if (p || n + 1 >= max) return;
  if ((p = strchr(o, ','))) { *p = '!'; return; }
  if (l->stress == 1) { int k = 0; for (char *q = o + n; q-- > o;) if (phvowel(*q)) { p = q; if (++k == 2) break; } }
  else {
    for (p = o; *p && !(phvowel(*p) && *p != '@'); p++) {}
    if (!*p) for (p = o; *p && !phvowel(*p); p++) {}
    if (!*p) p = 0;
  }
  if (!p) return;
  if (*p == '@') *p = 'V';
  memmove(p + 1, p, strlen(p) + 1); *p = '!';
}

/* English words a receiver's menu writes as one: "stepsize", "touchscreen". Split only when both halves are in the list. */
static int part(const char *w, size_t n) {
  static const char t[] = " step size touch screen memory channel channels soft mute signal meter band scan scanner sub net button auto logger tune seek store station stations list high low cut blanker level multi path co saver ";
  for (const char *p = t; (p = strchr(p, ' ')) && p[1]; p++) if (!strncmp(p + 1, w, n) && p[1 + n] == ' ') return 1;
  return 0;
}
void sv_word(const sv_lang *l, const char *w, char *out, size_t max) {
  const char *x = exception(l, w); size_t n = strlen(w);
  for (const sv_pair *f = l->fixes; f && f->text; f++) if (!strcmp(f->text, w)) x = f->say;   /* corrected by hand */
  if (x) { put(out, 0, max, x); return; }
  if (n > 2 && !strcmp(w + n - 2, "'s")) {                 /* the owner first, then his ending */
    char b[32]; if (n - 2 < sizeof b) {
      memcpy(b, w, n - 2); b[n - 2] = 0; sv_word(l, b, out, max - 2); n = strlen(out);
      char c = n ? out[n - 1] : 0;
      put(out, n, max, strchr("szSZCJ", c) ? "Iz" : strchr("ptkfT", c) ? "s" : "z"); return;
    }
  }
  if (l->trees && n < 24) for (size_t i = 2; i + 3 <= n; i++) if (part(w, i) && part(w + i, n - i)) {
    char b[24]; memcpy(b, w, i); b[i] = 0; sv_word(l, b, out, max); size_t m = strlen(out);
    sv_word(l, w + i, out + m, max - m); for (char *q = out + m; *q; q++) if (*q == '!') *q = ',';
    return;
  }
  if (l->trees) trees(l, w, out, max); else rules(l, w, out, max);
  stress(l, out, max);
}

/* ---- phrase ---- */
typedef struct { const sv_lang *l; char *o; size_t n, max; } sink;
static int room(sink *k) { return k->n + 36 < k->max; }
static void say_ph(sink *k, const char *ph) { if (k->n && k->o[k->n - 1] != ' ') k->n = put(k->o, k->n, k->max, " "); k->n = put(k->o, k->n, k->max, ph); }
static void say(sink *k, const char *words) {              /* lower case words with spaces */
  char w[32], ph[48];
  while (*words) {
    size_t n = 0; while (*words == ' ') words++;
    while (*words && *words != ' ') { if (n < 31) w[n++] = *words; words++; }
    w[n] = 0; if (!n) break;
    sv_word(k->l, w, ph, sizeof ph); say_ph(k, ph);
  }
}
static void letter(sink *k, char c) { say_ph(k, k->l->letters[(c | 32) - 'a']); }
static void number(sink *k, uint32_t n) { char b[160]; *k->l->number(b, n) = 0; say(k, b); }
/* 1530 kHz "fifteen thirty", 1008 "ten oh eight", TEF6687 "sixty six eighty seven" */
static void twos(sink *k, uint32_t v) {
  if (v % 1000 == 0) { number(k, v); return; }
  number(k, v / 100); v %= 100;
  if (!v) { say(k, "hundred"); return; }
  if (v < 10) say(k, "oh");
  number(k, v);
}
static int listed(const char *t, const char *w) {           /* w is one of the words of t, which has a space around each */
  size_t n = strlen(w); if (!n) return 0;
  for (; (t = strstr(t, w)); t++) if (t[-1] == ' ' && t[n] == ' ') return 1;
  return 0;
}
static const char *pair(const sv_pair *p, const char *s, size_t *len, int whole) {
  for (; p && p->text; p++) { size_t n = strlen(p->text); if (!strncmp(p->text, s, n) && !(whole && (alpha(s[n]) || digit(s[n])))) { *len = n; return p->say; } }
  return 0;
}
/* Latin letters with marks lose them (packs without rules of their own). */
static const char *fold(const char *s, char *c) {
  unsigned a = (uint8_t)s[0], b = (uint8_t)s[1];
  static const char l1[] = "aaaaaaaceeeeiiiidnooooo*ouuuuytsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  static const char lx[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
  if (a == 0xc3 && b >= 0x80 && b < 0xc0) { *c = l1[b - 0x80]; return alpha(*c) ? s + 2 : 0; }   /* the signs of multiplication and division are no letters */
  if ((a == 0xc4 || a == 0xc5) && b >= 0x80 && b < 0xc0) { *c = lx[(a - 0xc4) * 64 + b - 0x80]; return s + 2; }
  if (a == 0xe2 && b == 0x80 && ((uint8_t)s[2] == 0x99 || (uint8_t)s[2] == 0x98)) { *c = '\''; return s + 3; }
  return 0;
}
/* lower case of the two-byte letters in Latin-1, Latin Extended-A and Cyrillic */
static void lower2(char *p) {
  uint8_t a = (uint8_t)p[0], b = (uint8_t)p[1];
  if (a == 0xc3 && b >= 0x80 && b < 0x9f && b != 0x97) p[1] = (char)(b + 32);
  else if (a == 0xc4 || a == 0xc5) {
    unsigned u = (a & 31u) << 6 | (b & 63); int odd = (u >= 0x139 && u <= 0x148) || u >= 0x179;
    if ((odd ? u & 1 : !(u & 1)) && u != 0x138 && u != 0x178) { u++; p[0] = (char)(0xc0 | u >> 6); p[1] = (char)(0x80 | (u & 63)); }
  } else if (a == 0xd0 && b >= 0x90 && b < 0xa0) p[1] = (char)(b + 32);
  else if (a == 0xd0 && b >= 0xa0 && b < 0xb0) { p[0] = (char)0xd1; p[1] = (char)(b - 32); }
}

/* Can 2 to 4 capitals with a vowel be an English word? If not, they are an abbreviation and are spelled (AGC, BFO, UK). */
#define CONS(c) !(0x1104111 >> ((c) - 'a') & 1)            /* not one of aeiouy */
static int in2(const char *t, int n, const char *w) { for (; n--; t += 2) if (t[0] == w[0] && t[1] == w[1]) return 1; return 0; }
static int wordlike(const char *w, int n) {
  /* 52 words and names of two letters; then pairs of consonants: 28 that open a word, 10 that open or close one, 24 that close one */
  static const char t[] = "amanasatbebydogoheifinisitmemynoofonorsotoupusweohokhiahhawificoedaljoladeelna" "adexmapayoholodadidulenuje" "tsxtsvvlrhblbrclcrdrflfrglgrgwkhknkrplprslsmsnswtrtwwhwr" "chghgnphscshskspstth" "ckctftldlflklmlpltlbmbmpmnndngnkntnxnzptxtbtncln";
  const char *e = w + n - 2;
  if (listed(" dab spi eon att alc orf rai api url iq usa ufo vip ceo cia ici ", w)) return 0;
  if (n == 2) return in2(t, 52, w);
  if (CONS(w[0]) && CONS(w[1]) && !in2(t + 104, 38, w)) return 0;      /* BFO, PTY */
  return !(CONS(e[0]) && CONS(e[1])) || e[0] == e[1] || e[1] == 's' || strchr("hrw", e[0]) || in2(t + 160, 34, e);      /* AGC, USB */
}

/* the intermediate frequency in a text all in capitals: "IF 10.7", "IF FILTER" */
static int isif(const char *s) {
  while (*s == ' ') s++;
  return digit(*s) || !strncmp(s, "FILTER", 6) || !strncmp(s, "BANDWIDTH", 9) || !strncmp(s, "GAIN", 4);
}

char sv_phonemes(const sv_lang *l, const char *text, uint16_t *at, char *out, size_t max) {
  if (l->front) return l->front(l, text, at, out, max);      /* a pack with its own reader */
  sink k = {l, out, 0, max}; const char *s = text + *at; char end = 0; int afternum = 0; size_t n;
  if (!max) return 0;
  out[0] = 0;
  char pw[40] = "";                                  /* the word before; use, live and close are said by it */
  int model = 0; size_t was_n = 0; const char *was_s = 0;
  int lowers = 0; for (const char *p = text; *p; p++) if (*p >= 'a' && *p <= 'z') lowers = 1;
  while (*s) {
    if (was_s && was_n && (k.n + 1 >= max || (digit(*s) && digit(s[-1])))) { s = was_s; k.n = was_n; out[k.n] = 0; end = ' '; break; }   /* a number is never cut: all of it in the next part */
    was_s = 0;
    if (k.n && !room(&k)) { end = ' '; break; }       /* an empty buffer takes one word, however small it is */
    const char *x = 0; char c = *s;
    if (c == ' ' || c == '\t') { s++; continue; }
    /* a unit after a number; one with a capital in it (kHz, MHz, dB) also on its own, "m" and "s" never */
    if ((x = pair(l->units, s, &n, 1))) {
      int cap = 0; for (size_t i = 0; i < n; i++) if (upper(s[i])) cap = 1;
      if (afternum || (cap && n > 1)) { say(&k, x); s += n; afternum = 0; continue; }
    }
    if (digit(c) || ((c == '-' || (c == '.' && l->trees)) && digit(s[1]) && (s == text || s[-1] == ' '))) {
      if (l->trees) { was_s = s; was_n = k.n; }
      if (c == '-') { say(&k, l->minus); s++; }
      const char *e = s; uint32_t v = 0; int len = 0, was = afternum;
      while (digit(*e) || (*e == ',' && len && len <= 3 && digit(e[1]) && digit(e[2]) && digit(e[3]) && !digit(e[4]))) { if (*e != ',') { v = v * 10 + (uint32_t)(*e - '0'); len++; } e++; }
      int joined = (s > text && alpha(s[-1])) || (alpha(*e) && !pair(l->units, e, &n, 1) && !(l->rules));
      static const char *const ends[] = {"st", "nd", "rd", "th"}; int ord = 0;
      for (int i = 0; i < 4; i++) if (!strncmp(e, ends[i], 2) && !alpha(e[2])) ord = 1;
      if (*e == ':' && digit(e[1]) && digit(e[2]) && !digit(e[3]) && len <= 2) {      /* time */
        uint32_t m = (uint32_t)((e[1] - '0') * 10 + e[2] - '0');
        const char *t = e + 3; while (*t == ' ') t++;
        int half = (*t | 32) == 'a' || (*t | 32) == 'p'; if (half) { t++; if (*t == '.') t++; half = (*t | 32) == 'm' && !alpha(t[1]); }
        if (l->trees && !v && !m && e[3] != ':') say(&k, "midnight"); else number(&k, v);
        if (m) { if (m < 10) say(&k, "oh"); number(&k, m); }
        else if (l->trees && v && !half && e[3] != ':') say(&k, "o'clock");      /* 12:00; in 12:00:05 the seconds follow, 7:00 am has its own */
        s = e + 3; afternum = 1;
        if (l->trees && *s == '-' && digit(s[1])) { say(&k, "to"); s++; }
        continue;
      }
      if (ord && l->trees) {                                 /* 21st: the last word changes */
        char b[176], *q = l->number(b, v); *q = 0; char *w = strrchr(b, ' '); w = w ? w + 1 : b;
        static const sv_pair o[] = {{"one", "first"}, {"two", "second"}, {"three", "third"}, {"five", "fifth"}, {"eight", "eighth"}, {"nine", "ninth"}, {"twelve", "twelfth"}, {0, 0}};
        const sv_pair *p = o; while (p->text && strcmp(p->text, w)) p++;
        if (p->text) strcpy(w, p->say); else { q = w + strlen(w); if (q[-1] == 'y') { strcpy(q - 1, "ieth"); } else strcpy(q, "th"); }
        say(&k, b); s = e + 2; continue;
      }
      const char *u = e; while (*u == ' ') u++;
      int khz = !strncmp(u, "kHz", 3) || !strncmp(u, "kilohertz", 9);
      model = l->trees && len == 4 && *s != '0' && e - s == 4 && ((s > text && alpha(s[-1]) && upper(s[-1])) || (model && s[-1] == '/'));
      if (model || (l->trees && khz && len == 4 && *s != '0' && e - s == 4 && !was && c != '-')) twos(&k, v);
      else if (len > 9 || (len > 1 && *s == '0') || (joined && len > 2)) { for (; s < e; s++) if (digit(*s) && room(&k)) number(&k, (uint32_t)(*s - '0')); }
      else if (len) number(&k, v);                           /* ".5" has no whole part */
      s = e; afternum = 1;
      while ((*s == '.' || (*s == ',' && l->rules)) && digit(s[1])) {
        say(&k, l->point); s++;
        while (digit(*s) && room(&k)) { number(&k, (uint32_t)(*s - '0')); s++; }
      }
      if (l->trees && *s == '-' && digit(s[1])) {            /* 87.5-108 "to"; nothing in 2024-12-29 */
        for (e = ++s; digit(*e) || *e == '.';) e++;
        if (*e != '-' && was != 2) say(&k, "to"); else afternum = 2;
      }
      continue;
    }
    if ((x = pair(l->symbols, s, &n, 0))) { say(&k, x); s += n; afternum = 0; continue; }
    if (alpha(c) || (uint8_t)c >= 0xc3) {
      char w[40]; n = 0; int up = 0, low = 0, vow = 0; const char *b = s;
      while (*s && n < 30) {
        char f; const char *q;
        if (alpha(*s)) {
          if (upper(*s) && low && n) break;                  /* camelCase */
          if (upper(*s)) up++; else low++;
          w[n] = (char)(*s | 32); if (vowel(w[n])) vow = 1; n++; s++;
        } else if (*s == '\'' && n && alpha(s[1])) { w[n++] = '\''; s++; }
        else if ((q = fold(s, &f)) && f == '\'') { if (n && alpha(*q)) w[n++] = f; else { s = q; break; } s = q; }
        else if (q && !l->rules) { w[n++] = f; low++; if (vowel(f)) vow = 1; s = q; }
        else if (l->rules && (uint8_t)*s >= 0xc3 && (uint8_t)*s < 0xe0 && s[1]) { w[n] = s[0]; w[n + 1] = s[1]; lower2(w + n); n += 2; s += 2; low++; vow = 1; }
        else break;
      }
      if (s == b) { s++; while (((uint8_t)*s & 0xc0) == 0x80) s++; continue; }
      w[n] = 0; afternum = 0;
      int mixed = (b > text && digit(b[-1])) || digit(*s);
      /* one letter is its name ("p.m.", "9 a.m.", "x"), except the words "a" and "I"; AM in capitals is the band */
      int band = up == 2 && n == 2 && w[0] == 'a' && w[1] == 'm' && !(b >= text + 2 && (b[-2] | 32) == 'i' && b[-1] == ' ');
      int art = w[0] == 'a' && !mixed && (up ? *s == ' ' && !(upper(s[1]) && !alpha(s[2])) : !(*s == '.' && alpha(s[1])));   /* "D A B", "A M": letters */
      if (n == 1 && !art && w[0] != 'i') letter(&k, w[0]);
      else if (band) { letter(&k, 'a'); letter(&k, 'm'); }
      else if (up > 1 && !low && !(l->trees && listed(" aux etc ", w)) && (mixed || !vow || (n <= 3 && lowers) || (n <= 4 && l->trees && !strchr(w, '\'') && !wordlike(w, (int)n)))) { for (size_t i = 0; i < n && room(&k); i++) if (w[i] != '\'') letter(&k, w[i]); }
      else if (!vow && !low) for (size_t i = 0; i < n && room(&k); i++) letter(&k, w[i]);
      else if (up == 2 && n == 2 && l->trees && w[0] == 'i' && w[1] == 'f' && isif(s)) { letter(&k, 'i'); letter(&k, 'f'); }
      else {
        const char *v = 0;
        if (l->trees) {
          int plural = pw[0] && pw[strlen(pw) - 1] == 's' && strcmp(pw, "news");
          int does = listed(" to we you they i who can will please ", pw);
          if (!strcmp(w, "use") && (does || (!k.n && *s == ' '))) v = "j!uz";
          else if (!strcmp(w, "live") && !does && !(plural && !strncmp(s, " in ", 4))) v = "l!2v";      /* "zebras live in" */
          else if (!strcmp(w, "close") && !does && !strncmp(s, " to ", 4)) v = "kl!6s";
        }
        if (v) say_ph(&k, v); else say(&k, w);
      }
      strcpy(pw, w);
      continue;
    }
    afternum = 0; s++;
    if (strchr(".,;:?!\n", c)) {
      if (!k.n) continue;
      if ((c == ':' || c == '.') && *s && *s != ' ' && *s != '\n') continue;
      end = c; while (*s && strchr(" .,;:?!\n", *s)) { if (*s == '?') end = '?'; s++; }
      break;
    }
    if (((uint8_t)c & 0xc0) == 0xc0) while (((uint8_t)*s & 0xc0) == 0x80) s++;
  }
  *at = (uint16_t)(s - text);
  if (l->finish) l->finish(out);
  return end ? end : (k.n ? '.' : 0);
}
