/* Lithuanian: text to phonemes. Everything is rules; the only lists are the stressed words in sv_lt_data.c
 * (tools/lt_stress.txt) because Lithuanian stress is free and not written. See docs/LITHUANIAN.md.
 *
 * Inside this file a word is a string of one-byte letters: a-z, and A C E Y I S U W Z for ą č ę ė į š ų ū ž.
 * After a letter may stand a mark: 1 stress, 2 grave (short), 3 acute (falling), 4 tilde (rising); | keeps
 * two letters apart. The sounds are the rows at the end of sv_phonemes.c. */
#include <string.h>
#include "sv_internal.h"
#ifndef LT_P
#define LT_P 1.f
#define LT_B .92f
#define LT_G 1.05f
#define LT_K 1.f
#define LT_FINAL 1.8f
#define LT_D1 .8f
#define LT_D2 .55f
#endif
extern const uint8_t sv_lt_words[], sv_lt_respell[];

typedef struct { char *o; size_t n, max; int full; } sink;
static int room(const sink *k) { return k->n + 44 < k->max; }
static void put(sink *k, char c) { if (k->n + 1 < k->max) { k->o[k->n++] = c; k->o[k->n] = 0; } else k->full = 1; }
static int mark(char c) { return c >= '1' && c <= '4'; }
static int vletter(char c) { return c && strchr("aAeEYiIyouUW", c) != 0; }
static char after(const char *p) { while (mark(*p)) p++; return *p; }            /* the next letter */

/* ---- one word to sounds ---- */
typedef struct { char c; uint8_t f; } unit;
enum { SOFT = 1, SEC = 2, LONG = 4, MIX = 8, FRONT = 16, STR = 32, IOT = 64, LEN = 128 };
/* SEC: second half of ai au ei ui; MIX: the l m n r that closes a syllable; FRONT: a after a soft consonant;
 * IOT: softened by a written i; LEN: held longer */
static int isv(char c) { return c && strchr("aeiouYqw", c) != 0; }               /* q = ie, w = uo, Y = ė */

/* endings that tell where the stress is, for words that are not in the list; < = the syllable before */
static const char suffixes[] =
  "Y3jim o3jim a4vim i2nim <ym i2m inin4k u3ot u3oj a3uj a3ut a4cij <ij <ik <or Y3j o3j y3b i2Sk i2ng u2m tu2v "
  "i2kl u2k Y4l e4l y3t Y3t o3t i2nt i2n W3n y3n o4v a4v a4l a4n a4t e4t en4t an4t i2st i2zm o4n a3it au4sk "
  "e4viC i3en ie4t W4r ";
static int guess(const char *w, char *m) {                  /* writes w with a mark into m */
  int len = (int)strlen(w), e = len;
  if (len > 5 && !memcmp(w, "per", 3) && !vletter(w[3])) { strcpy(m, "pe3r"); strcpy(m + 4, w + 3); return 1; }
  if (e > 2 && w[e - 1] == 's') { e--; if (e > 3 && w[e - 1] == 'm' && vletter(w[e - 2])) e--; }
  while (e > 2 && vletter(w[e - 1])) e--;
  if (e == len) return 0;
  for (const char *p = suffixes; *p;) {
    const char *q = strchr(p, ' '); int back = *p == '<', n = 0, at = -1; char l[8];
    for (const char *s = p + back; s < q; s++) { if (mark(*s)) at = n; else l[n++] = *s; }
    if (e > n && !memcmp(w + e - n, l, (size_t)n)) {
      int pos = e - n + at; char t = back ? '1' : p[at + back];       /* the mark goes after w[pos - 1] */
      if (!back && pos > 1 && (w[pos - 1] == 'i' || w[pos - 1] == 'u') && vletter(w[pos - 2])) { p = q + 1; continue; }   /* lauk-as is not l-a-ùk-as */
      if (back) { pos = e - n; while (pos > 0 && !vletter(w[pos - 1])) pos--; if (!pos) return 0; }
      memcpy(m, w, (size_t)pos); m[pos] = t; strcpy(m + pos + 1, w + pos); return 1;
    }
    p = q + 1;
  }
  return 0;
}

static void sounds(sink *k, const char *w, int weak) {
  unit u[44]; int n = 0, si = -1, tone = 0, brk = 0; char pend = 0, m[48];
  const char *p = w; while (*p && !mark(*p)) p++;
  if (!*p && !weak && strlen(w) < 40 && guess(w, m)) w = m;
  /* pa-imti, nu-imti, ne-išjungti: the vowel of a prefix does not join the i of the root */
  static const char prefixes[] = "pa nu su ne be te pra ";
  const char *cut = 0;
  for (p = prefixes; *p; p = strchr(p, ' ') + 1) {
    size_t pl = (size_t)(strchr(p, ' ') - p);
    if (!strncmp(w, p, pl) && w[pl] == 'i' && w[pl + 1] && strchr("mlnrS", w[pl + 1]) && w[pl + 2] && !vletter(w[pl + 2]) && !mark(w[pl + 2])) cut = w + pl;
  }
  for (p = w; *p && n < 40; p++) {
    char c = *p, nx = after(p + 1); unit *pr = n ? &u[n - 1] : 0; int pv = pr && isv(pr->c), f = 0;
    if (p == cut) brk = 1;
    if (mark(c)) {
      int j = n - 1; while (j >= 0 && (!isv(u[j].c) || u[j].f & SEC)) j--;
      if (j >= 0) { si = j; tone = c - '0'; }
      continue;
    }
    if (c == '|') { brk = 1; continue; }
    if (pend && c == pend) { pend = 0; continue; }
    pend = 0;
    if (vletter(c)) {
      if (c == 'i' && pr && !pv && pr->c != 'j' && !brk && !mark(p[1]) && nx && strchr("aAouUW", nx)) {
        /* only loans have ti di ci before a o (native words have č dž there), or a lip sound + ia io in their first syllable
         * (native ones are written pj bj, but miaukti): di-a-grama, ra-di-o, so-ci-alinis, pi-a-ninas, bi-o-logija */
        int first = 1; for (int j = 0; j < n; j++) if (isv(u[j].c)) first = 0;
        if (!((nx == 'a' || nx == 'o') && (strchr("tdc", pr->c) || (first && strchr("pbmfv", pr->c) && after(p + 2) != 'u')))) { pr->f |= SOFT | IOT; continue; }
      }
      if (c == 'i' && nx == 'e') { c = 'q'; f = LONG; pend = 'e'; }
      else if (c == 'u' && nx == 'o') { c = 'w'; f = LONG; pend = 'o'; }
      else if ((c == 'i' || c == 'u') && pv && !brk && !(pr->f & SEC) && p[1] != '2' && p[1] != '3' &&
               (((pr->c == 'a' || pr->c == 'e') && !(pr->f & LONG)) || pr->c == 'o' || (pr->c == 'u' && c == 'i' && !(pr->f & LONG)))) f = SEC;
      else {
        if (c == 'A') { c = 'a'; f = LONG; } else if (c == 'E') { c = 'e'; f = LONG; } else if (c == 'Y') f = LONG;
        else if (c == 'I' || c == 'y') { c = 'i'; f = LONG; } else if (c == 'o') f = LONG;
        else if (c == 'U' || c == 'W') { c = 'u'; f = LONG; }
      }
      if (!(f & SEC) && pv && pr->c == 'i' && !(pr->f & (LONG | SEC))) { u[n].c = 'j'; u[n++].f = 0; pr = &u[n - 1]; }   /* i-a is i-ja */
      if (c == 'a' && pr && pr->f & IOT) f |= FRONT;
    } else {
      if (c == 'c' && p[1] == 'h') { c = 'x'; pend = 'h'; }
      else if (c == 'c' && p[1] == 'k') continue;
      else if (c == 's' && p[1] == 'h') { c = 'S'; pend = 'h'; }
      else if ((c == 't' || c == 'p') && p[1] == 'h') { if (c == 'p') c = 'f'; pend = 'h'; }
      else if (c == 'd' && p[1] == 'z') { c = 'D'; pend = 'z'; }
      else if (c == 'd' && p[1] == 'Z') { c = 'J'; pend = 'Z'; }
      else if (c == 'q') { c = 'k'; if (p[1] == 'u' && vletter(p[2])) { u[n].c = 'k'; u[n++].f = 0; c = 'v'; pend = 'u'; } }
      else if (c == 'w') c = 'v';
      else if (c == 'x') { u[n].c = 'k'; u[n++].f = 0; c = 's'; }
    }
    u[n].c = c; u[n++].f = (uint8_t)f; brk = 0;
  }
  if (!n) return;
  /* syllables closed by l m n r count as long ones */
  int nuc = 0, lastn = -1;
  for (int i = 0; i < n; i++) {
    if (!isv(u[i].c) || u[i].f & SEC) continue;
    nuc++; lastn = i;
    if (!(u[i].f & LONG) && i + 1 < n && strchr("lmnr", u[i + 1].c) && (i + 2 == n || !isv(u[i + 2].c))) u[i + 1].f |= MIX;
  }
  if (si < 0 && !weak) {                                    /* the last heavy syllable before the final one, else the last but one */
    int seen = 0, pick = -1, pen = -1;
    for (int i = n - 1; i >= 0; i--) {
      if (!isv(u[i].c) || u[i].f & SEC) continue;
      if (++seen == 1) { if (nuc == 1) pick = i; continue; }
      if (seen == 2) pen = i;
      if (u[i].f & LONG || (i + 1 < n && u[i + 1].f & (SEC | MIX))) { pick = i; break; }
    }
    si = pick >= 0 ? pick : pen;
  }
  if (si >= 0) {
    unit *v = &u[si]; int sec = si + 1 < n && u[si + 1].f & SEC, mix = si + 1 < n && u[si + 1].f & MIX, ae = v->c == 'a' || v->c == 'e';
    v->f |= STR;
    if (tone == 2) { if (v->c == 'o') v->f &= (uint8_t)~LONG; }
    else if (tone == 3) { if (sec) v->f |= LEN; else if (ae) v->f |= LONG; }
    else if (tone == 4) { if (sec) { v->f &= (uint8_t)~STR; u[si + 1].f |= STR | LEN; } else if (mix) u[si + 1].f |= LEN; else if (ae) v->f |= LONG; }
    else if (!sec && !mix && ae && si != lastn &&               /* a stressed a or e is long unless it ends the word */
             !(lastn == n - 1 && n - si >= 4 && u[n - 1].c == 'i' && u[n - 2].c == 't' && !isv(u[n - 3].c) && (si == n - 4 || (si == n - 5 && !isv(u[n - 4].c))))) v->f |= LONG;   /* or stands in nèšti, vèžti, ràsti */
  }
  /* consonants: voice runs back through a cluster and is lost at the end of the word */
  static const char pairs[] = "pbtdkgszSZcDCJ";
  for (int i = n - 1; i >= 0; i--) {
    const char *a = strchr(pairs, u[i].c), *b = i + 1 < n ? strchr(pairs, u[i + 1].c) : 0;
    if (!a || !u[i].c) continue;
    int voiced = (a - pairs) & 1, want = i + 1 == n ? 0 : b && *b ? (int)((b - pairs) & 1) : (u[i + 1].c == 'f' || u[i + 1].c == 'x') ? 0 : voiced;
    if (voiced != want) u[i].c = pairs[((a - pairs) & ~1) | want];
  }
  /* t+s is c, s+č is šč, š+s is s, doubles are single */
  int o = 0;
  for (int i = 0; i < n; i++) {
    char a = u[i].c, b = i + 1 < n ? u[i + 1].c : 0;
    if (b && !isv(a) && !isv(b)) {
      if (a == b) continue;
      if (a == 't' || a == 'd') {
        const char *x = strchr("scSCzDZJ", b);
        if (x) { u[i + 1].c = x[(x - "scSCzDZJ") & 1 ? 0 : 1]; continue; }
      }
      if ((a == 's' || a == 'z') && strchr("SZCJ", b)) { a = a == 's' ? 'S' : 'Z'; if (a == b) continue; }
      else if ((a == 'S' || a == 'Z') && (b == 's' || b == 'z')) continue;
      if (a == 'n' && (b == 'k' || b == 'g')) a = 'N';
    }
    u[o] = u[i]; u[o++].c = a;
  }
  n = o;
  for (int i = n - 1; i >= 0; i--) {                         /* soft before e ė i ie and before a soft consonant */
    if (isv(u[i].c) || i + 1 == n) continue;
    unit *x = &u[i + 1];
    if (isv(x->c) ? (x->c == 'e' || x->c == 'i' || x->c == 'Y' || x->c == 'q' || x->f & FRONT) && !(x->f & SEC)
                  : ((x->f & SOFT || x->c == 'j') && !strchr("kgxN", u[i].c))) u[i].f |= SOFT;
  }
  if (k->n) put(k, ' ');
  for (int i = 0; i < n; i++) {
    char c = u[i].c; int f = u[i].f, lg = f & LONG, len = f & LEN, two = i + 1 < n && u[i + 1].f & SEC;
    if (isv(c)) {
      if (f & STR) put(k, '!');
      if (f & SEC) { put(k, ','); c = c == 'u' ? '[' : '7'; }                      /* the end of ai au ei ui: a full u or i */
      else if (two && c != 'u' && c != 'o') { c = len ? (c == 'a' ? 'F' : '9') : u[i + 1].c == 'u' ? 'X' : c == 'e' ? '8' : f & FRONT || (i && u[i - 1].f & SOFT) ? '`' : 'W'; len = 0; }   /* its start: open and long with the acute, else close */
      else c = c == 'a' ? (lg ? 'F' : 'W') : c == 'e' ? (lg ? '9' : '0') : c == 'i' ? (lg ? 'Y' : '7') :
             c == 'o' ? (lg ? 'M' : 'X') : c == 'u' ? (lg ? '[' : ']') : c == 'Y' ? '8' : c == 'q' ? '{' : '}';
      put(k, c);
    } else {
      static const char from[] = "rDlmnNtdszSZvj", to[] = "#<_()+-/;%~?>\xea";
      int lip = strchr("pbmf", c) != 0;
      c = f & SOFT && !lip && !strchr("hN", c) ? SV_SOFT(c == 'r' ? '#' : c == 'D' ? '<' : c) : strchr(from, c) ? to[strchr(from, c) - from] : c;
      put(k, c);
      if (f & SOFT && lip && i + 1 < n && isv(u[i + 1].c) && !strchr("eiYq", u[i + 1].c)) put(k, SV_SOFT('^'));     /* lips have no soft partner: before a back vowel a short glide does it */
    }
    if (len) put(k, ':');
  }
}

/* ---- the list of stressed words ---- */
static int same(const char *marked, const char *w) {       /* marked without its marks == w */
  for (; *marked; marked++) { if (mark(*marked) || *marked == '|') continue; if (*marked != *w++) return 0; }
  return !*w;
}
static int listed(const char *w, char *out) {              /* 0 = not there */
  for (const uint8_t *p = sv_lt_respell; *p;) {
    const char *key = (const char *)p, *val = key + strlen(key) + 1;
    if (!strcmp(key, w)) { strcpy(out, val); return 1; }
    p = (const uint8_t *)val + strlen(val) + 1;
  }
  for (const uint8_t *p = sv_lt_words; *p != 0xff;) {       /* an entry: how many characters it shares with the one before, then bytes from 40 up: letter * 4 + mark */
    int n = *p++;
    for (; *p >= 40 && *p != 0xff; p++) {
      int c = *p - 40;
      if (n < 36) { out[n++] = c >= 140 ? '|' : c < 104 ? (char)('a' + (c >> 2)) : "ACEYISUWZ"[(c >> 2) - 26]; if (c < 140 && c & 3) out[n++] = (char)('1' + (c & 3)); }
    }
    out[n] = 0;
    if (out[0] == w[0] && same(out, w)) return 1;
  }
  return 0;
}
static void word(sink *k, const char *w) {                 /* letters, with or without marks */
  char b[40]; const char *p = w; while (*p && !mark(*p) && *p != '|') p++;
  if (!*p && strlen(w) < 36 && listed(w, b)) { for (p = b; *p && !mark(*p); p++) {} sounds(k, b, !*p); }
  else sounds(k, w, 0);
}
static void say(sink *k, const char *s) {                  /* words with spaces */
  char w[40];
  while (*s) {
    int n = 0; while (*s == ' ') s++;
    while (*s && *s != ' ') { if (n < 39) w[n++] = *s; s++; }
    w[n] = 0; if (n) word(k, w);
  }
}
static void nthx(sink *k, const char *list, int i, int drop, const char *add) {   /* the i-th word of a list, less drop letters, plus an ending */
  char w[32]; int n = 0;
  while (i--) { list = strchr(list, ' '); if (!list) return; list++; }
  while (*list && *list != ' ' && n < 23) w[n++] = *list++;
  strcpy(w + n - drop, add); sounds(k, w, 0);
}
static void nth(sink *k, const char *list, int i) { nthx(k, list, i, 0, ""); }

/* ---- numbers ---- */
static const char ones[] = "nu2lis vi3enas du2 try4s keturi2 penki2 SeSi2 septyni2 aStuoni2 devyni2";
static const char onesf[] = "nu2lis viena2 dvi2 try4s ke4turios pen4kios Se4Sios septy3nios aStu3onios devy3nios";
static const char teens[] = "de4Simt vienu3olika dvy3lika try3lika keturio3lika penkio3lika SeSio3lika septynio3lika aStuonio3lika devynio3lika";
static const char tens[] = "dvi2deSimt tri2sdeSimt ke4turiasdeSimt pen4kiasdeSimt Se4SiasdeSimt septy3niasdeSimt aStu3oniasdeSimt devy3niasdeSimt";
static const char ords[] = "pirm antr treC ketvirt penkt SeSt septint aStunt devint deSimt";
static const char onesg[] = "nu2lio vi3eno dviejU4 trijU4 keturiU4 penkiU4 SeSiU4 septyniU4 aStuoniU4 devyniU4";
static int form(uint32_t n) { return n % 10 == 0 || (n % 100 > 10 && n % 100 < 20) ? 2 : n % 10 == 1 ? 0 : 1; }   /* 0 one, 1 few, 2 many */
static void below1000(sink *k, uint32_t n, int fem) {      /* fem: 1 feminine, 2 genitive (po penkių, iki šimto aštuonių) */
  int gen = fem & 2;
  if (n >= 100) {
    if (n >= 200) nth(k, gen ? onesg : ones, (int)(n / 100));
    say(k, n >= 200 ? (gen ? "SimtU4" : "Simtai4") : gen ? "Sim4to" : "Sim4tas"); n %= 100; if (!n) return;
  }
  if (n >= 20) { nthx(k, tens, (int)(n / 10 - 2), 0, gen && !(n % 10) ? "ie4s" : ""); n %= 10; if (!n) return; }   /* dvidešimties */
  if (n >= 10) { if (gen) nthx(k, teens, (int)(n - 10), n > 10, n > 10 ? "os" : "ie4s"); else nth(k, teens, (int)(n - 10)); }   /* dešimties, dvylikos */
  else if (gen) { if (n == 1 && fem & 1) say(k, "vieno4s"); else nth(k, onesg, (int)n); }
  else nth(k, fem ? onesf : ones, (int)n);
}
static void number(sink *k, uint32_t n, int fem) {
  if (n >= 1000000) {
    uint32_t m = n / 1000000; if (m > 1) number(k, m, 0);
    nth(k, "milijo4nas milijo4nai milijo4nU", form(m)); n %= 1000000; if (!n) return;
  }
  if (n >= 1000) {
    uint32_t t = n / 1000; if (t > 1) below1000(k, t, fem & 2);
    nth(k, fem & 2 ? "tW3kstanCio tW3kstanCiU tW3kstanCiU" : "tW3kstantis tW3kstanCiai tW3kstanCiU", form(t)); n %= 1000; if (!n) return;
  }
  below1000(k, n, fem);
}
static void ordinal(sink *k, uint32_t n, int many) {       /* 1..99: "penkta" (diena), "penkti" (metai) */
  char w[28]; const char *end = many ? "i2" : "a2", *p;
  if (n > 20 && n % 10) { nth(k, tens, (int)(n / 10 - 2)); n %= 10; }
  if (n <= 10) {
    p = ords; for (uint32_t i = 1; i < n; i++) p = strchr(p, ' ') + 1;
    int m = 0; while (*p && *p != ' ') w[m++] = *p++;
    w[m] = 0; if (n == 3) strcpy(w, many ? "tret" : "treCi");
  } else {
    p = n < 20 ? teens : tens; for (uint32_t i = n < 20 ? 10 : 2; i < (n < 20 ? n : n / 10); i++) p = strchr(p, ' ') + 1;
    int m = 0; while (*p && *p != ' ') w[m++] = *p++;
    if (n < 20) { w[m - 1] = 't'; end = many ? "i" : "a"; }             /* vienuolika -> vienuolikta */
    w[m] = 0;
  }
  strcat(w, end); sounds(k, w, 0);
}

/* ---- words that follow a number and agree with it ---- */
typedef struct { const char *stem; char kind; } noun;
static const noun nouns[] = {       /* a: -as -ai -ų -o; e: -ė -ės -ių -ės; i: -is -iai -ių -io; X: the four forms */
  {"he2rc", 'a'}, {"be2l", 'a'}, {"vo2lt", 'a'}, {"me2tr", 'a'}, {"procen4t", 'a'}, {"va4t", 'a'}, {"eu4r", 'a'},
  {"minu2t", 'e'}, {"seku2nd", 'e'}, {"Zo4d", 'i'}, {"la3ipsn", 'i'},
  {"valanda2 va4landos valandU4 valando4s", 'X'}, {"diena2 die4nos dienU4 dieno4s", 'X'},
  {"stoti2s sto4tys stoCiU4 stotie4s", 'X'}, {0, 0}};
static const char *const endings[] = {"as ai U o", "Y Ys iU Ys", "is iai iU io"};
static void build(char *o, const noun *u, int f) {         /* the form f of a noun, with its mark */
  const char *p = u->stem;
  if (u->kind == 'X') { while (f--) p = strchr(p, ' ') + 1; while (*p && *p != ' ') *o++ = *p++; *o = 0; return; }
  const char *e = endings[u->kind == 'a' ? 0 : u->kind == 'e' ? 1 : 2];
  while (f--) e = strchr(e, ' ') + 1;
  strcpy(o, p); o += strlen(o);
  if (e[0] == 'i' && vletter(e[1]) && e[1] != ' ') { if (o[-1] == 't') o[-1] = 'C'; else if (o[-1] == 'd') *o++ = 'Z'; }   /* minutė, minučių */
  while (*e && *e != ' ') *o++ = *e++;
  *o = 0;
}
static const noun *agrees(const char *w, int *lead) {      /* is w a form of one of them? lead = letters before the stem */
  char b[40], c[40]; int n = (int)strlen(w);
  for (const noun *u = nouns; u->stem; u++) for (int f = 0; f < 4; f++) {
    build(b, u, f); int m = 0; for (char *p = b; *p; p++) if (!mark(*p)) c[m++] = *p;
    if (m <= n && !memcmp(w + n - m, c, (size_t)m) && (u->kind != 'X' || m == n)) { *lead = n - m; return u; }
  }
  for (const noun *u = nouns + 7; u->stem; u++) {            /* the feminine ones in another case: dvi valandas, penkiomis minutėmis */
    build(b, u, 0); int m = 0; for (char *p = b; *p; p++) if (!mark(*p)) c[m++] = *p;
    m--;                                                     /* without the ending */
    if (u->kind != 'i' && n > m && n <= m + 5 && !memcmp(w, c, (size_t)m)) { *lead = -1; return u; }
  }
  return 0;
}
static const char months[] = "sausio vasario kovo balandZio geguZYs birZelio liepos rugpjWCio rugsYjo spalio lapkriCio gruodZio ";

/* ---- reading text ---- */
/* one letter at s: its length in bytes (0 = not a letter), the letter, a mark it carries, whether it is a capital */
static int letter(const char *s, char *c, char *m, int *up) {
  static const char l1[] = "aaaaaaaceeeeiiiidnooooo*ouuuuytsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  static const char lx[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
  unsigned a = (uint8_t)s[0], b = a ? (uint8_t)s[1] : 0;     /* nothing is read past the end of the text */
  *m = 0; *up = 0;
  if ((a | 32) >= 'a' && (a | 32) <= 'z') { *c = (char)(a | 32); *up = a < 'a'; return 1; }
  if (a == 0xc3 && b >= 0x80 && b < 0xc0) {
    int i = (int)(b - 0x80); *c = l1[i]; *up = i < 32; i &= 31;
    if (*c == '*' || *c == '/') return 0;
    *m = i == 0 || i == 8 || i == 12 || i == 18 || i == 25 ? '2' : i == 1 || i == 9 || i == 13 || i == 19 || i == 26 || i == 29 ? '3' : i == 3 || i == 17 || i == 21 ? '4' : 0;
    return 2;
  }
  if ((a == 0xc4 || a == 0xc5) && b >= 0x80 && b < 0xc0) {
    unsigned u = (a & 31u) << 6 | (b & 63), lo = u | 1;
    static const uint8_t code[] = {0x05, 0x0d, 0x17, 0x19, 0x2f, 0x61, 0x6b, 0x73, 0x7e}; static const char lt[] = "ACYEISWUZ";
    *up = (u >= 0x139 && u <= 0x148) || u >= 0x179 ? (int)(u & 1) : !(u & 1);
    *c = lx[u - 0x100];
    if (u >= 0x179) lo = u + (u & 1);
    for (int i = 0; i < 9; i++) if (lo == 0x100u + code[i]) *c = lt[i];
    if (lo == 0x129 || lo == 0x169) *m = '4';                /* ĩ ũ */
    return 2;
  }
  if (a == 0xe1 && (b == 0xba || b == 0xbb)) {               /* ẽ ỹ ỳ */
    unsigned t = (uint8_t)s[2] | 1;
    if (b == 0xba && t == 0xbd) { *c = 'e'; *m = '4'; return 3; }
    if (b == 0xbb && (t == 0xb9 || t == 0xb3)) { *c = 'y'; *m = t == 0xb9 ? '4' : '2'; return 3; }
  }
  return 0;
}
static const char names[] =      /* a-z */
  "a4 bY cY dY e4 e2f gY ha4 i2 jo2t ka4 e2l e2m e2n o pY kW e2r e2s tY u2 vY dvi2guba|vY i2ks i2grek ze2t ";
static void spell(sink *k, char c) {
  if (c >= 'a' && c <= 'z') { if (c == 'w') say(k, "dvi2guba vY"); else nth(k, names, c - 'a'); }
  else { char w[4] = {c, 0, 0, 0}; if (c == 'S') strcpy(w, "e2S"); else if (c == 'C' || c == 'Z') w[1] = 'Y'; sounds(k, w, 0); }
}
/* the word at s, as letters; returns its end. Marks typed after a letter are kept. */
static const char *take(const char *s, char *w, int *ups, int *lows) {
  int n = 0, up; char c, m;
  *ups = *lows = 0;
  for (;;) {
    int len = letter(s, &c, &m, &up);
    if (len) {
      if (n >= 36) break;                                    /* a word this long is read in pieces */
      w[n++] = c; if (m) w[n++] = m;
      if (up) ++*ups; else ++*lows;
      s += len;
    } else if ((uint8_t)s[0] == 0xcc && n && ((uint8_t)s[1] == 0x80 || (uint8_t)s[1] == 0x81 || (uint8_t)s[1] == 0x83)) {
      if (n < 37) w[n++] = (uint8_t)s[1] == 0x80 ? '2' : (uint8_t)s[1] == 0x81 ? '3' : '4';
      s += 2;
    } else if (((uint8_t)s[0] == 0xcc || (uint8_t)s[0] == 0xcd) && ((uint8_t)s[1] & 0xc0) == 0x80) s += 2;   /* other marks above and below */
    else if (*s == '\'' && n && vletter(w[n - 1]) && letter(s + 1, &c, &m, &up)) { if (n < 37) w[n++] = '1'; s++; }
    else if (*s == '`' && n) { if (n < 37) w[n++] = '2'; s++; }
    else break;
  }
  w[n] = 0; return s;
}
static int digit(char c) { return c >= '0' && c <= '9'; }
static const sv_pair shorts[] = {{"MHz", "megahercU"}, {"kHz", "kilohercU"}, {"GHz", "gigahercU"}, {"Hz", "hercU"}, {"dB", "decibelU"}, {"%", "procentU"},
  {"\xc2\xb0", "laipsniU"}, {"min", "minuCiU"}, {"sek", "sekundZiU"}, {"km", "kilometrU"}, {"ms", "milisekundZiU"}, {"mV", "milivoltU"}, {"V", "voltU"},
  {"m", "metrU"}, {"s", "sekundZiU"}, {"\xe2\x82\xac", "eurU"}, {0, 0}};
static const sv_pair signs[] = {{"&", "ir"}, {"+", "pliu2s"}, {"=", "ly3gu"}, {"@", "eta2"}, {"#", "nu2meris"}, {"%", "procen4tU"}, {"\xc2\xb0", "la3ipsniU"},
  {"\xe2\x82\xac", "eu4rU"}, {"$", "do2leriU"}, {"*", "Zvaigzdu2tY"},
  {"MHz", "megahe2rcU"}, {"kHz", "kilohe2rcU"}, {"Hz", "he2rcU"}, {"dB", "decibe2lU"}, {0, 0}};       /* units without a number before them */

/* what follows a number: a noun that agrees with it, or the name of a month */
static const char *next_word(const char *s, char *w) {     /* returns the end of the word, 0 if there is none */
  int a, b;
  while (*s == ' ') s++;
  for (const sv_pair *p = shorts; p->text; p++) {
    size_t n = strlen(p->text); int c1; char x, y;
    if (!strncmp(s, p->text, n) && !letter(s + n, &x, &y, &c1) && !digit(s[n])) { strcpy(w, p->say); return s + n; }
  }
  const char *e = take(s, w, &a, &b);
  if (e == s) return 0;
  int n = 0; for (char *p = w; *p; p++) if (!mark(*p)) w[n++] = *p;
  w[n] = 0; return e;
}
static void counted(sink *k, const char *w, const noun *u, int lead, int f) {
  char b[48]; memcpy(b, w, (size_t)lead); build(b + lead, u, f); sounds(k, b, 0);
}

static char front(const sv_lang *l, const char *text, uint16_t *at, char *out, size_t max) {
  sink k = {out, 0, max, 0}; const char *s = text + *at, *s0 = s; char end = 0, w[40], w2[40]; int ups, lows, lead, prep = 0, was;
  size_t n0 = 0;
  (void)l; out[0] = 0;
  for (;;) {
    if (k.full) { if (n0) { k.n = n0; out[n0] = 0; s = s0; } end = ' '; break; }     /* what was read last did not fit: it opens the next phrase */
    if (!*s) break;
    if (!room(&k)) { end = ' '; break; }
    n0 = k.n; s0 = s;
    char c = *s;
    if (c == ' ' || c == '\t') { s++; continue; }
    was = prep; prep = 0;                                    /* 2: the word before wants the genitive, 1: another case */
    if (digit(c) || (c == '-' && digit(s[1]) && (s == text + *at || s[-1] == ' '))) {
      if (c == '-') { say(&k, "mi2nus"); s++; }
      const char *e = s; uint32_t v = 0; int len = 0, lone;
      while (digit(*e)) { if (len < 9) v = v * 10 + (uint32_t)(*e - '0'); len++; e++; }
      int joined = (s > text && letter(s - 1, w, w2, &ups)) || (letter(e, w, w2, &ups) && !(next_word(e, w) && agrees(w, &lead)));
      lone = (!joined || len < 3) && !(s > text && digit(s[-1]));
      if (*e == ':' && digit(e[1]) && digit(e[2]) && !digit(e[3]) && len <= 2) {          /* the time */
        uint32_t mi = (uint32_t)((e[1] - '0') * 10 + e[2] - '0');
        number(&k, v, 1); counted(&k, "", &nouns[11], 0, form(v));
        if (mi) { number(&k, mi, 1); counted(&k, "", &nouns[7], 0, form(mi)); }
        s = e + 3; continue;
      }
      if (len > 9 || (len > 1 && *s == '0') || !lone) { for (; s < e && room(&k); s++) nth(&k, ones, *s - '0'); continue; }
      s = e;
      int dots = 0; for (const char *q = e; *q == '.' && digit(q[1]); dots++) { q++; while (digit(*q)) q++; }
      if (dots > 1) {                                       /* an address: 192.168.1.10 */
        number(&k, v, 0);
        while (*s == '.' && digit(s[1]) && room(&k)) { say(&k, "ta4Skas"); for (v = 0, s++; digit(*s); s++) if (v < 100000) v = v * 10 + (uint32_t)(*s - '0'); number(&k, v, 0); }
        continue;
      }
      int frac = (*s == '.' || *s == ',') && digit(s[1]);
      const char *fs = s + 1, *fe = fs; if (frac) while (digit(*fe)) fe++;
      const char *after_n = frac ? fe : s, *ne = next_word(after_n, w);
      const noun *u = ne ? agrees(w, &lead) : 0; int fem = u && (u->kind == 'e' || u->kind == 'X');
      if (was == 2 && !frac) fem |= 2;
      if (u && (lead < 0 || was == 1)) u = 0;                 /* prieš 2 valandas, per 5 minutes: the word stays as it is written */
      if (ne && !u && !frac && v >= 1 && v <= 31) {         /* 5 rugsėjo 2024: rugsėjo penkta diena, ... metai */
        size_t n = strlen(w); const char *mo = strstr(months, w);
        if (n > 3 && mo && mo[n] == ' ' && (mo == months || mo[-1] == ' ')) {
          word(&k, w); ordinal(&k, v, 0); say(&k, "diena2"); s = ne;
          const char *y = s; while (*y == ' ') y++;
          if (digit(y[0]) && y[0] != '0' && digit(y[1]) && digit(y[2]) && digit(y[3]) && !digit(y[4]) && (y[2] != '0' || y[3] != '0')) {
            v = (uint32_t)((y[0] - '0') * 1000 + (y[1] - '0') * 100); uint32_t r = (uint32_t)((y[2] - '0') * 10 + y[3] - '0');
            number(&k, v, 0); ordinal(&k, r, 1); say(&k, "me4tai"); s = y + 4;
          }
          continue;
        }
      }
      number(&k, v, fem);
      if (frac) {
        say(&k, "kable4lis");
        const char *q = fs; while (q < fe && *q == '0') { nth(&k, ones, 0); q++; }
        if (fe - q > 3) for (; q < fe; q++) nth(&k, ones, *q - '0');
        else if (q < fe) { for (v = 0; q < fe; q++) v = v * 10 + (uint32_t)(*q - '0'); number(&k, v, fem & 1); }
        s = fe;
      }
      if (u) { counted(&k, w, u, lead, frac ? 3 : !(fem & 2) ? form(v) : form(v) ? 2 : 3); s = ne; }     /* po 5 minučių, po 21 minutės */
      continue;
    }
    const sv_pair *g = signs; size_t gn = 0;
    for (; g->text; g++) { gn = strlen(g->text); if (!strncmp(s, g->text, gn)) break; }
    if (g->text) { say(&k, g->say); s += gn; continue; }
    const char *e = take(s, w, &ups, &lows);
    if (e != s) {
      int n = 0, vow = 0, marks = 0, mixed = digit(*e) || (s > text && digit(s[-1])); s = e;
      for (char *p = w; *p; p++) { if (mark(*p)) marks++; else { w2[n++] = *p; if (vletter(*p)) vow = 1; } }
      w2[n] = 0;
      if (n == 1 && !marks) { if (w2[0] == 'I' && !ups) word(&k, w2); else if (ups || mixed || !vow) spell(&k, w2[0]); else word(&k, w2); }
      else if (!vow || (ups > 1 && !lows && !marks && n <= 4 && (!listed(w2, w) || !strcmp(w2, "ta")))) {       /* RDS, SSID, JAV, TA */
        for (int i = 0; i < n; i++) spell(&k, w2[i]);
      }
      else word(&k, marks ? w : w2);
      if (*s == '.' && !strcmp(w2, "el")) s++;               /* el. paštas */
      { static const char preps[] = " po iki nuo be iS  prieS per apie uZ I kas "; const char *q = strstr(preps, w2);
        if (n > 1 - (w2[0] == 'I') && q && q[-1] == ' ' && q[n] == ' ') prep = q < preps + 17 ? 2 : 1; }
      continue;
    }
    s++;
    if ((uint8_t)c == 0xe2 && (uint8_t)s[0] == 0x80 && ((uint8_t)s[1] == 0x93 || (uint8_t)s[1] == 0x94)) { s += 2; c = ','; }   /* a dash */
    else if (c == '-' && (*s == ' ' || !*s) && s - text > 1 && s[-2] == ' ') c = ',';
    if (strchr(".,;:?!\n", c)) {
      if (!k.n) continue;
      if ((c == ':' || c == '.') && *s && *s != ' ' && *s != '\n' && *s != '.') continue;
      end = c; while (*s && strchr(" .,;:?!\n", *s)) { if (*s == '?') end = '?'; s++; }
      break;
    }
    if (((uint8_t)c & 0xc0) == 0xc0) while (((uint8_t)*s & 0xc0) == 0x80) s++;
  }
  *at = (uint16_t)(s - text);
  if (k.n && !strchr(out, '!') && k.n + 2 < max) {           /* "Ne." alone: a phrase of unstressed words stresses its last vowel */
    char *v = 0; for (char *q = out; *q; q++) if (strchr("Y7890FWMX[]{}`", *q)) v = q;
    if (v) { memmove(v + 1, v, strlen(v) + 1); *v = '!'; }
  }
  if (end == '?') {                                         /* kas, kur, kada, kaip, kodėl, kiek, koks, kuris: these questions fall */
    static const char asks[] = "kW; k]# kW/ k`7p kM/ \xeb{k kMk ";
    for (const char *p = asks; *p; p = strchr(p, ' ') + 1) {
      const char *q = out, *a = p; while (*a != ' ') { while (*q == '!' || *q == ':' || *q == ',') q++; if (*q != *a) break; q++; a++; }
      if (*a == ' ') end = '.';
    }
  }
  return end ? end : (k.n ? '.' : 0);
}

/* ---- how long a sound lasts: Lithuanian keeps long and short vowels apart wherever they stand ---- */
static float length(const sv_voice *v, int i, int n, int lastv, char end, float k) {
  const sv_ph *q = &v->lang->sounds[v->seg[i].ph]; int fl = v->seg[i].flags;
  int pv = i > 0 && v->lang->sounds[v->seg[i - 1].ph].flags & VOW, nv = i + 1 < n && v->lang->sounds[v->seg[i + 1].ph].flags & VOW;
  if (!(q->flags & VOW)) {
    if (q->flags & SV_TRILL) return (pv && nv ? 1.f : 1.5f) * (v->rate > 1 ? .4f + .6f * v->rate : 1);   /* r is a tap; beside a consonant a short vowel-like opening goes with it. Fast speech shortens it less than other sounds, or the tap is lost */
    for (int j = i - 1; j <= i + 1; j += 2)                 /* the same sound on both sides of a word border is one sound, a quarter longer */
      if (j >= 0 && j < n && (v->seg[j].ph == v->seg[i].ph || (q->n1 && v->lang->sounds[v->seg[j].ph].n1 == q->n1 && v->lang->sounds[v->seg[j].ph].av == q->av))) k *= .62f;
    if (q->flags & NAS && i == 0) k *= 1.45f;               /* a hum that opens a phrase needs time to be heard as one */
    if (q->flags & STOP) k *= q->sym == 'p' ? LT_P : q->sym == 'b' ? LT_B : q->sym == 'g' ? LT_G : q->sym == 'k' ? LT_K : 1;   /* closures as measured */
    return fl & 32 ? k * 1.1f : k;
  }
  float r = 1;
  if (i >= lastv) r = end == ' ' ? 1.08f : end == ',' ? 1.3f : LT_FINAL;         /* the end of a phrase slows down */
  else if (i + 1 < n && !(v->lang->sounds[v->seg[i + 1].ph].flags & (VOICED | VOW))) r = .93f;
  if (pv) r *= LT_D2; else if (nv) r *= LT_D1;             /* the two halves of ai au ei ui */
  if (fl & 32) r *= 1.2f;
  return r;
}
extern const sv_ph sv_lt_sounds[115];
const sv_lang sv_lang_lt = {.code = "lt", .sounds = sv_lt_sounds, .nsounds = 115, .front = front, .length = length, .opts = SV_OPT_LITHUANIAN | SV_OPT_QUESTION_PEAK};
