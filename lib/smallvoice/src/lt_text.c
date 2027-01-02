/* Lithuanian writing to sounds: numbers, abbreviations, stress and tone, softness, voicing.
 * Inside this file a word is a string of one-byte letters: a-z, and A C E Y I S U W Z for ą č ę ė į š ų ū ž.
 * After a letter may stand a mark: 1 stress, 2 grave (short), 3 acute (falling), 4 tilde (rising); | keeps two letters apart. */
#include <string.h>
#include "lt_internal.h"
extern const uint8_t lt_words[], lt_ends[], lt_cases[];
typedef struct { const char *text, *say; } sv_pair;
typedef struct { lt_ph *o; int n, max, full; } sink;
static int room(const sink *k) { return k->n + 24 < k->max; }
static void put(sink *k, char c, int f) { if (k->n < k->max) { k->o[k->n].c = c; k->o[k->n++].f = (uint8_t)f; } else k->full = 1; }
static int mark(char c) { return c >= '1' && c <= '4'; }
static int vletter(char c) { return c && strchr("aAeEYiIyouUW", c) != 0; }
static char after(const char *p) { while (mark(*p)) p++; return *p; }            /* the next letter */

typedef struct { char c; uint8_t f; } unit;
enum { FRONT = 16, IOT = 64 };      /* only while a word is read; see lt_internal.h for the rest */
/* FRONT: a after a soft consonant; IOT: softened by a written i */
static int isv(char c) { return c && strchr("aeiouYqw", c) != 0; }               /* q = ie, w = uo, Y = ė */

/* Where the stress is in a word that is not in the list: lt_ends is a tree over the letters from the end of the word
 * backwards, learned from words with their stress (tools/lt_ends.py); the longest ending that has a mark decides.
 * First come the 36 letters (^ = the start of the word), the frequent ones first. A node: how many letters of this order lie between
 * it and the node before it, + 64 when a mark follows, + 128 when longer endings follow, closed by 255.
 * A mark: 4 * syllables after the stressed one + tone (0 not known, 1 grave, 2 acute, 3 tilde).
 * Three Huffman codes: the first node under another, the rest, the marks. Each: how many codes have 1..15 bits, the values in the
 * order of their codes; after the three tables the bits. */
typedef struct { const uint8_t *p; int bit; } bits;
static int coded(bits *r, const uint8_t *t) {
  int code = 0, first = 0; const uint8_t *v = t + 15;
  for (;; t++) {
    code |= *r->p >> r->bit & 1; if (!r->bit--) { r->bit = 7; r->p++; }
    if (code - first < *t) return v[code - first];
    v += *t; first = (first + *t) << 1; code <<= 1;
  }
}
/* pér- has the stress in every verb and what is made of it: pérskaityti, pérjungimas (56 of 60 words in the corpus); perkù, perkū́nas, pernelýg have another per */
static int per(const char *w) {
  static const char other[] = "ka ku kW liu nel pus son spek ";
  if (strncmp(w, "per", 3) || strlen(w) < 7 || vletter(w[3])) return 0;
  for (const char *p = other; *p; p = strchr(p, ' ') + 1) if (!strncmp(w + 3, p, (size_t)(strchr(p, ' ') - p))) return 0;
  return 1;
}
static int ending(const char *w) {
  const uint8_t *t[3], *q = lt_ends + 36; int best = -1;
  for (int j = 0; j < 3; j++) { t[j] = q; for (int i = 0; i < 15; i++) q += t[j][i]; q += 15; }
  bits r = {q, 7};
  for (int i = (int)strlen(w); i >= 0; i--) {
    const uint8_t *l = memchr(lt_ends, i ? w[i - 1] : '^', 36);
    for (int at = -1, k = 0;; k = 1) {
      int b = coded(&r, t[k]), m; if (b == 255 || !l) return best;
      m = b & 64 ? coded(&r, t[2]) : -1; at += (b & 63) + 1;
      if (at >= l - lt_ends) { if (at > l - lt_ends) return best; if (m >= 0) best = m; if (!(b & 128)) return best; break; }
      if (b & 128) for (int deep = 1, f = 0; deep;) { int x = coded(&r, t[f]); f = 1; if (x == 255) deep--; else { if (x & 64) coded(&r, t[2]); if (x & 128) deep++, f = 0; } }
    }
  }
  return best;
}
/* o is long in Lithuanian words and short in loans, where it has no stress too: progrãma, dokumeñtas. The pieces of words that
 * show it, O = that o, ^ $ = the ends of the word (counted in the LIEPA corpus) */
static const char loans[] = "^kOm ^kOn ^kOle ^kOr ^prO Olo Orm tOr Oz Op ^autO ^Or Ogr Oc pOl ^fO Oku Of ciOn Obi mOd Okr nOv ekOn rOl Oliu Oa olOg pOrt ^mOn Onier fOr pOe Oho dvO ^hO Otek Oman ^Ol dOn pazOn Omat ^bO Ont bOl geO sOl Ond Onal ";
static int shorto(const char *w, const char *at) {
  char b[48]; int n = 1, o = 0; b[0] = '^';
  for (; *w && n < 44; w++) { if (w == at) o = n; if (!mark(*w) && *w != '|') b[n++] = *w; }
  b[n] = '$'; b[n + 1] = 0;
  for (const char *p = loans; *p; p = strchr(p, ' ') + 1) {
    int i = 0; while (p[i] != 'O') i++;
    if (i > o) continue;
    const char *q = p, *x = b + o - i; while (*q != ' ' && *x == (*q == 'O' ? 'o' : *q)) q++, x++;
    if (*q == ' ') return 1;
  }
  return 0;
}
static void sounds(sink *k, const char *w, int weak) {
  unit u[44]; int n = 0, si = -1, tone = 0, brk = 0; char pend = 0;
  const char *p;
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
        else if (c == 'I' || c == 'y') { c = 'i'; f = LONG; } else if (c == 'o') f = mark(p[1]) || !shorto(w, p) ? LONG : 0;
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
  if (si < 0 && !weak) {
    int e = per(w) ? 4 * (nuc - 1) + 2 : ending(w);
    if (e >= 0 && e >> 2 < nuc) { tone = (e & 3) + 1; for (si = n - 1, e >>= 2; !isv(u[si].c) || u[si].f & SEC || e--; si--) {} }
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
    else if (v->c == 'o' && tone > 2 && !sec && !mix) v->f |= LONG;
    else if (tone == 3) { if (sec) v->f |= LEN; else if (ae) v->f |= LONG; }
    else if (tone == 4) { if (sec) { v->f &= (uint8_t)~STR; u[si + 1].f |= STR | LEN; } else if (mix) u[si + 1].f |= LEN; else if (ae) v->f |= LONG; }
    else if (!sec && !mix && ae && si != lastn &&               /* a stressed a or e is long unless it ends the word */
             !(lastn == n - 1 && n - si >= 4 && u[n - 1].c == 'i' && u[n - 2].c == 't' && !isv(u[n - 3].c) && (si == n - 4 || (si == n - 5 && !isv(u[n - 4].c))))) v->f |= LONG;   /* or stands in nèšti, vèžti, ràsti */
  }
  /* consonants: voice runs back through a cluster; what happens at the end of the word depends on the next one, see joined() */
  static const char pairs[] = "pbtdkgszSZcDCJ";
  for (int i = n - 1; i >= 0; i--) {
    const char *a = strchr(pairs, u[i].c), *b = i + 1 < n ? strchr(pairs, u[i + 1].c) : 0;
    if (!a || !u[i].c) continue;
    int voiced = (a - pairs) & 1, want = i + 1 == n ? voiced : b && *b ? (int)((b - pairs) & 1) : (u[i + 1].c == 'f' || u[i + 1].c == 'x') ? 0 : voiced;
    if (voiced != want) u[i].c = pairs[((a - pairs) & ~1) | want];
  }
  /* t+s is c, s+č is šč, š+s is s, doubles are single */
  int o = 0, at = -1;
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
    if (i == si) at = o;
    u[o] = u[i]; u[o++].c = a;
  }
  n = o; si = at;
  if (tone == 3 && (si < 0 || !(u[si].f & LONG || (si + 1 < n && u[si + 1].f & (SEC | MIX))))) tone = 0;    /* a short vowel has no tone */
  for (int i = n - 1; i >= 0; i--) {                         /* soft before e ė i ie and before a soft consonant */
    if (isv(u[i].c) || i + 1 == n) continue;
    unit *x = &u[i + 1];
    if (isv(x->c) ? (x->c == 'e' || x->c == 'i' || x->c == 'Y' || x->c == 'q' || x->f & FRONT) && !(x->f & SEC)
                  : ((x->f & SOFT || x->c == 'j') && !strchr("kgxN", u[i].c))) u[i].f |= SOFT;
  }
  for (int i = 0; i < n; i++) {
    char c = u[i].c; int f = u[i].f;
    if (c == 'a' && (f & FRONT || (i && u[i - 1].f & SOFT && u[i - 1].c != 'j'))) c = 'e';      /* a after a soft sound is e: galia = gale. After a consonant j (radijas, naujas, diagrama) it stays a */
    f &= ~(FRONT | IOT);
    if (!i) f |= WORD;
    if (tone == 3 && (i == si || i == si + 1)) f |= ACUTE;
    put(k, c, f);
  }
}

/* A word without stress runs together with the next one: its last consonants take voice and softness from the first sound of the next word
 * (už balso ž, už tai š), keep their own voice before a vowel or l m n r v j, and lose it before silence.
 * Stressed words keep their ends, only voiceless. */
static const char obst[] = "pbtdkgszSZcDCJ";                   /* voiceless and voiced in turn */
static const char *ob(char c) { return c ? strchr(obst, c) : 0; }
static void unvoice(lt_ph *o, int e) {                     /* the last consonants before silence */
  for (const char *l; e >= 0 && (l = ob(o[e].c)) != 0; e--) { o[e].c = obst[(l - obst) & ~1]; if (o[e].f & WORD) break; }
}
static void joined(lt_ph *o, int *np) {
  int n = *np, full = 0, w = 0;
  for (int r = 0; r < n; r++) {
    if (r && o[r].f & WORD && w) {
      int e = w - 1; char x = o[r].c;
      if (full) unvoice(o, e);
      else if (!isv(o[e].c)) {
        const char *q = ob(x), *l = ob(o[e].c); int soft = o[r].f & SOFT, fl = o[e].f;
        if (q && (o[e].c == 't' || o[e].c == 'd') && (strchr("tdcDCJ", x))) { if (!(fl & WORD)) { w--; e--; } l = 0; }
        for (; l && e >= 0; e--) {
          char c = o[e].c;
          if (q || strchr("fx", x)) c = obst[((l - obst) & ~1) | (q ? (q - obst) & 1 : 0)];
          if ((c == 's' || c == 'z') && strchr("SZCJ", x)) c = c == 's' ? 'S' : 'Z';
          o[e].c = c; if (soft && !strchr("kg", c)) o[e].f |= SOFT;
          if (o[e].f & WORD || !e) break;
          l = ob(o[e - 1].c);
        }
        if (w && o[w - 1].c == x && !isv(x) && !(o[w - 1].f & WORD)) w--;            /* iš šimto: one š */
      }
      full = 0;
    }
    if (o[r].f & STR) full = 1;
    o[w++] = o[r];
  }
  *np = w; unvoice(o, w - 1);
}

/* ---- the list of stressed words ---- */
static int same(const char *marked, const char *w) {       /* marked without its marks == w */
  for (; *marked; marked++) { if (mark(*marked) || *marked == '|') continue; if (*marked != *w++) return 0; }
  return !*w;
}
/* A noun: its stem is in the list with the accentuation class (kirčiuotė) and stands for all its forms. lt_cases has the
 * endings, each closed by a byte 128 + the classes that move the stress from the stem to the end: bit 0-2 classes 2-4 of the masculine nouns, 3-5 of the feminine. */
static int noun_form(char *m, const char *w, int class) {
  char b[48]; int n = 0, d = 0; const char *r = w;
  for (const char *q = m; *q; q++) {
    if (mark(*q) || *q == '|') { b[n++] = *q; continue; }
    if (*q != *r && !(*q == 't' && !q[1 + mark(q[1])] && *r == 'C')) return 0;      /* lãpkritis, lãpkričio */
    b[n++] = *r++; d = *q == 'd';
  }
  if (d && *r == 'Z') b[n++] = *r++;                        /* grúodis, grúodžio */
  strcpy(b + n, r);
  for (const uint8_t *p = lt_cases; *p;) {
    int i = 0; while (p[i] < 128 && p[i] == (uint8_t)r[i]) i++;
    if (p[i] < 128 || r[i]) { while (*p++ < 128) {} continue; }
    if (class && p[i] >> (class - 1) & 1) {                 /* the last vowel has it */
      int l = (int)strlen(w), e = l; while (!vletter(w[e - 1])) e--;
      memcpy(b, w, (size_t)e); b[e] = strchr("aeiu", w[e - 1]) && !(strchr("iu", w[e - 1]) && strchr("ae", w[e - 2])) && !(w[e - 1] == 'e' && w[e - 2] == 'i') ? '2' : '4'; strcpy(b + e + 1, w + e);
    }
    strcpy(m, b); return 1;
  }
  return 0;
}
/* words of a radio that the tables get wrong. -: anything may stand there, =: read as if written so */
static const char extra[] =
  "-deri2nim- -deri2nt- -deri2nk- -deri2na- -maiti2n- -ju2ngto- programi2n- linijini2- skaitmeni2n- klasiki2n- viduri2n- garsia4kalb- ra4sta ne2rastas su2rasto- "
  "baigta2 -ba4igt- lYCia4u I3rang- Ikra3ut- kairYje2 deSinYje2 de4SinI mo3teriSk- kontra4st- tamsi2 savai4t- dvi2gub- aukSCia4u sYkmY4s ava4rin- "
  "kla3ipYda kla3ipYdos kla3ipYdA kla3ipYdoj- mari2ja mari2jos mari2jA lalu2n- e2kstra pa2siekta- aukSty4n Zemy4n iSgY3riau uZgesi2nk- -valgei4 puode4l- palei4 anU4k- va3lgYm- "
  "pa2tarY Suni2s pali2s dainU4 ka3lnas ka3lno ka3lnA roki2Sk- -telY3kit- kairY4 deSinY4 rankiniu2 sve4ikiname extra=e2kstra bluetooth=bliW3tus ";
static int special(const char *w, char *out) {
  int n = (int)strlen(w);
  for (const char *p = extra; *p; p = strchr(p, ' ') + 1) {
    int any = *p == '-', i = 0, l = 0; const char *q = p + any;
    for (const char *t = q; *t != ' ' && *t != '-' && *t != '='; t++) l += !mark(*t);
    for (; i + l <= n && (any || !i); i++) {
      const char *t = q, *x = w + i; while (*t != ' ' && *t != '-' && *t != '=' && (mark(*t) || *t == *x)) { if (!mark(*t)) x++; t++; }
      if ((*t != '-' && *x) || (*t != '-' && *t != ' ' && *t != '=')) continue;
      if (*t == '=') { t++; i = 0; q = t; while (*t != ' ') t++; }
      memcpy(out, w, (size_t)i); memcpy(out + i, q, (size_t)(t - q)); strcpy(out + i + (t - q), x);
      return 1;
    }
  }
  return 0;
}
static int listed(const char *w, char *out) {              /* 0 = not there */
  /* an entry: how many characters it shares with the one before, then bytes from 40 up: letter * 4 + mark, 180 for |, 181.. for a noun;
   * 188 and another spelling: that is the one read so (jazz). All in one Huffman code */
  bits r = {lt_words + 15, 7}; for (int i = 0; i < 15; i++) r.p += lt_words[i];
  for (int c = coded(&r, lt_words); c != 255;) {
    int n = c, class = 0; char key[48], *o = out;
    while ((c = coded(&r, lt_words)) >= 40 && c != 255) {
      int l = c - 40;
      if (l == 148) { o[n] = 0; o = key; n = 0; }
      else if (l > 140) class = l - 140;
      else if (n < 36) { o[n++] = l == 140 ? '|' : l < 104 ? (char)('a' + (l >> 2)) : "ACEYISUWZ"[(l >> 2) - 26]; if (l < 140 && l & 3) o[n++] = (char)('1' + (l & 3)); }
    }
    o[n] = 0;
    if (o != out) { if (!strcmp(key, w)) return 1; continue; }
    if (out[0] != w[0]) continue;
    if (class) { char b[48]; strcpy(b, out); if (noun_form(b, w, class - 1)) { strcpy(out, b); return 1; } }
    else if (same(out, w)) return 1;
  }
  return 0;
}
static void word(sink *k, const char *w) {                 /* letters, with or without marks */
  char b[40]; const char *p = w; while (*p && !mark(*p) && *p != '|') p++;
  if (!*p && strlen(w) < 36 && (special(w, b) || listed(w, b))) { for (p = b; *p && !mark(*p); p++) {} sounds(k, b, !*p); }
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
static void ordinal(sink *k, uint32_t n, int many) {       /* 1..99: "penkta" (diena), 1 "penkti" (metai), 2 "penktų" (metų), 3 "penktą" (dieną) */
  char w[28]; const char *end = many > 2 ? "A" : many > 1 ? "U4" : many ? "i2" : "a2", *p;
  if (n > 20 && n % 10) { nth(k, tens, (int)(n / 10 - 2)); n %= 10; }
  if (n <= 10) {
    p = ords; for (uint32_t i = 1; i < n; i++) p = strchr(p, ' ') + 1;
    int m = 0; while (*p && *p != ' ') w[m++] = *p++;
    w[m] = 0; if (n == 3) strcpy(w, many == 1 ? "tret" : "treCi");
  } else {
    p = n < 20 ? teens : tens; for (uint32_t i = n < 20 ? 10 : 2; i < (n < 20 ? n : n / 10); i++) p = strchr(p, ' ') + 1;
    int m = 0; while (*p && *p != ' ') w[m++] = *p++;
    if (n < 20) { w[m - 1] = 't'; end = many > 2 ? "A" : many > 1 ? "U" : many ? "i" : "a"; }             /* vienuolika -> vienuolikta */
    w[m] = 0;
  }
  strcat(w, end); sounds(k, w, 0);
}

static void year(sink *k, uint32_t v, int gen) { number(k, v / 100 * 100, 0); ordinal(k, v % 100, 1 + gen); say(k, gen ? "me4tU" : "me4tai"); }

/* ---- words that follow a number and agree with it ---- */
typedef struct { const char *stem; char kind; } noun;
static const noun nouns[] = {       /* a: -as -ai -ų -o; e: -ė -ės -ių -ės; i: -is -iai -ių -io; X: the four forms */
  {"he2rc", 'a'}, {"be2l", 'a'}, {"vo2lt", 'a'}, {"me2tr", 'a'}, {"pro2cent", 'a'}, {"va4t", 'a'}, {"eu4r", 'a'}, {"ba3it", 'a'},
  {"minu2t", 'e'}, {"seku2nd", 'e'}, {"Zo4d", 'i'}, {"la3ipsn", 'i'},
  {"valanda2 va4landos valandU4 valando4s", 'X'}, {"diena2 die4nos dienU4 dieno4s", 'X'},
  {"stoti2s sto4tys stoCiU4 stotie4s", 'X'},
  {"do2ler", 'i'}, {"milijo4n", 'a'}, {"milija4rd", 'a'}, {0, 0}};       /* doleris (for $), milijonas/milijardas (for mln./mlrd.) */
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
  for (const noun *u = nouns + 8; u->stem; u++) {            /* the feminine ones in another case: dvi valandas, penkiomis minutėmis */
    build(b, u, 0); int m = 0; for (char *p = b; *p; p++) if (!mark(*p)) c[m++] = *p;
    m--;                                                     /* without the ending */
    if (u->kind != 'i' && n > m && n <= m + 5 && !memcmp(w, c, (size_t)m)) { *lead = -1; return u; }
  }
  return 0;
}
static const char months[] = "sausio vasario kovo balandZio geguZYs birZelio liepos rugpjWCio rugsYjo spalio lapkriCio gruodZio ";

static int month(const char *w) { size_t n = strlen(w); const char *m = strstr(months, w); return n > 3 && m && m[n] == ' ' && (m == months || m[-1] == ' '); }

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
static const sv_pair shorts[] = {{"mlrd", "milijardU"}, {"mln", "milijonU"}, {"MHz", "megahercU"}, {"kHz", "kilohercU"}, {"GHz", "gigahercU"}, {"Hz", "hercU"}, {"dB\xc2\xb5V", "decibelU"}, {"dB\xce\xbcV", "decibelU"}, {"dB", "decibelU"}, {"dBm", "decibelU"}, {"%", "procentU"},
  {"\xc2\xb0", "laipsniU"}, {"\xc2\xb0" "C", "laipsniU"}, {"kW", "kilovatU"}, {"W", "vatU"}, {"MB", "megabaitU"}, {"GB", "gigabaitU"}, {"val", "valandU"}, {"min", "minuCiU"}, {"sek", "sekundZiU"}, {"km", "kilometrU"}, {"ms", "milisekundZiU"}, {"mV", "milivoltU"}, {"V", "voltU"},
  {"m", "metrU"}, {"s", "sekundZiU"}, {"\xe2\x82\xac", "eurU"}, {0, 0}};
static const sv_pair signs[] = {{"&", "ir"}, {"+", "pliu2s"}, {"=", "ly3gu"}, {"@", "eta2"}, {"#", "nu2meris"}, {"%", "pro2centU"}, {"\xc2\xb0", "la3ipsniU"},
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
/* Is what follows a number the thing that it counts: a word of three letters or more that begins small, km or €?
 * Else "599 599 BK", "599 100 W" and the groups of a telephone number would be joined to one number. */
static int counts(const char *s) {
  while (*s == ' ') s++;
  if (!strncmp(s, "\xe2\x82\xac", 3) || (!strncmp(s, "km", 2) && (!s[2] || strchr(" .,;!?", s[2])))) return 1;
  int n = 0; if (*s >= 'A' && *s <= 'Z') return 0;
  while (((*s | 32) >= 'a' && (*s | 32) <= 'z') || (unsigned char)*s >= 0xc3) { n++; s += (unsigned char)*s >= 0xc3 && s[1] ? 2 : 1; }
  return n >= 3;
}
char lt_read(const char **at, lt_ph *out, int *np, int max) {
  sink k = {out, 0, max, 0}; const char *text = *at, *s = text, *s0 = s; char end = 0, w[40], w2[40]; int ups, lows, lead, prep = 0, was;
  int n0 = 0; const noun *force_u = 0;       /* a currency sign before the number (€100) names the noun, said after it */
  for (;;) {
    if (k.full) { if (n0) { k.n = n0; s = s0; } end = ' '; break; }     /* what was read last did not fit: it opens the next phrase */
    if (!*s) break;
    if (!room(&k)) { end = ' '; break; }
    n0 = k.n; s0 = s;
    char c = *s;
    if (c == ' ' || c == '\t') { s++; continue; }
    was = prep; prep = 0;                                    /* 2: the word before wants the genitive, 1: another case, 3: it is a month */
    if (digit(c) || (c == '-' && digit(s[1]) && (s == text || s[-1] == ' '))) {
      if (c == '-') { say(&k, "mi2nus"); s++; }
      const char *e = s; uint32_t v = 0; int len = 0, lone;
      while (digit(*e)) { if (len < 9) v = v * 10 + (uint32_t)(*e - '0'); len++; e++; }
      /* thousands grouped by spaces: "1 500 000 žmonių" -> one number */
      if (!force_u && len >= 1 && len <= 3 && *e == ' ' && digit(e[1]) && digit(e[2]) && digit(e[3]) && !digit(e[4])
          && *s != '0' && !(s > text && (digit(s[-1]) || s[-1] == '.' || s[-1] == ',' || (s[-1] == ' ' && s - 1 > text && digit(s[-2]))))) {
        const char *g = e; uint64_t gv = v; int grp = 0;
        while (g[0] == ' ' && digit(g[1]) && digit(g[2]) && digit(g[3]) && !digit(g[4]) && g[4] != ':') {
          gv = gv * 1000 + (uint64_t)((g[1] - '0') * 100 + (g[2] - '0') * 10 + (g[3] - '0')); g += 4; grp++;
        }
        if (grp >= 1 && gv < 1000000000ULL && counts(g) && !((*g == '.' || *g == ',') && digit(g[1]))) {
          const char *ne2 = next_word(g, w); const noun *u2 = ne2 ? agrees(w, &lead) : 0;
          int fem2 = u2 && (u2->kind == 'e' || u2->kind == 'X');
          if (was == 2) fem2 |= 2;
          if (u2 && (lead < 0 || was == 1)) u2 = 0;
          number(&k, (uint32_t)gv, fem2);
          if (u2) { counted(&k, w, u2, lead, !(fem2 & 2) ? form((uint32_t)gv) : form((uint32_t)gv) ? 2 : 3); s = ne2; }
          else s = g;
          continue;
        }
      }
      int joined = (s > text && letter(s - 1, w, w2, &ups)) || (letter(e, w, w2, &ups) && !(next_word(e, w) && agrees(w, &lead)));
      lone = (!joined || len < 3) && !(s > text && digit(s[-1]));
      if (*e == ':' && digit(e[1]) && digit(e[2]) && !digit(e[3]) && len <= 2) {          /* the time */
        uint32_t mi = (uint32_t)((e[1] - '0') * 10 + e[2] - '0');
        number(&k, v, 1); counted(&k, "", &nouns[12], 0, form(v));
        if (mi) { number(&k, mi, 1); counted(&k, "", &nouns[8], 0, form(mi)); }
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
      if (force_u) {                                          /* €100 -> "šimtas eurų", $5 -> "penki doleriai" */
        int ff = force_u->kind == 'e' || force_u->kind == 'X';
        number(&k, v, ff);
        if (frac) { say(&k, "kable4lis"); const char *q = fs;
          while (q < fe && *q == '0') { nth(&k, ones, 0); q++; }
          if (fe - q > 3) for (; q < fe; q++) nth(&k, ones, *q - '0');
          else if (q < fe) { uint32_t fv = 0; for (; q < fe; q++) fv = fv * 10 + (uint32_t)(*q - '0'); number(&k, fv, ff); } }
        counted(&k, "", force_u, 0, frac ? 3 : form(v));
        s = after_n; force_u = 0; continue;
      }
      if (was == 2 && !frac) fem |= 2;
      if (u && (lead < 0 || was == 1)) u = 0;                 /* prieš 2 valandas, per 5 minutes: the word stays as it is written */
      if (was == 3 && !frac && !u && v >= 1 && v <= 31) {    /* sausio 5 d. */
        if (ne && !strcmp(w, "dienA")) { ordinal(&k, v, 3); continue; }       /* spalio 3 dieną */
        ordinal(&k, v, 0); say(&k, "diena2");
        if (ne && !strcmp(w, "d")) { s = ne; if (*s == '.') s++; }
        continue;
      }
      if (ne && !u && !frac && v >= 1 && v <= 31) {         /* 5 rugsėjo 2024: rugsėjo penkta diena, ... metai */
        if (month(w)) {
          word(&k, w); ordinal(&k, v, 0); say(&k, "diena2"); s = ne;
          const char *y = s; while (*y == ' ') y++;
          if (digit(y[0]) && y[0] != '0' && digit(y[1]) && digit(y[2]) && digit(y[3]) && !digit(y[4]) && (y[2] != '0' || y[3] != '0')) {
            for (v = 0, s = y; s < y + 4; s++) v = v * 10 + (uint32_t)(*s - '0');
            year(&k, v, 0);
          }
          continue;
        }
      }
      if (ne && !frac && v > 1900 && v < 2100 && v != 2000 && ne[-1] == 'm' && *ne == '.') { year(&k, v, next_word(ne + 1, w) && month(w)); s = ne + 1; continue; }   /* 2026 m. */
      number(&k, v, fem);
      if (frac) {
        say(&k, "kable4lis");
        const char *q = fs; while (q < fe && *q == '0') { nth(&k, ones, 0); q++; }
        if (fe - q > 3) for (; q < fe; q++) nth(&k, ones, *q - '0');
        else if (q < fe) { for (v = 0; q < fe; q++) v = v * 10 + (uint32_t)(*q - '0'); number(&k, v, fem & 1); }
        s = fe;
      }
      if (u) { counted(&k, w, u, lead, frac ? 3 : !(fem & 2) ? form(v) : form(v) ? 2 : 3); s = ne; if (*s == '.' && s[-1] == 'l' && s[1] == ' ' && digit(s[2])) s++; }     /* po 5 minučių, po 21 minutės */
      continue;
    }
    if (!strncmp(s, "\xe2\x82\xac", 3) && digit(s[3])) { force_u = &nouns[6]; s += 3; continue; }       /* €100 */
    if (*s == '$' && digit(s[1])) { force_u = &nouns[15]; s += 1; continue; }                           /* $50 */
    const sv_pair *g = signs; size_t gn = 0;
    for (; g->text; g++) { gn = strlen(g->text); if (!strncmp(s, g->text, gn)) break; }
    if (g->text) { say(&k, g->say); s += gn; continue; }
    const char *e = take(s, w, &ups, &lows);
    if (e != s) {
      int n = 0, vow = 0, marks = 0, mixed = digit(*e) || (s > text && digit(s[-1])); s = e;
      for (char *p = w; *p; p++) { if (mark(*p)) marks++; else { w2[n++] = *p; if (vletter(*p)) vow = 1; } }
      w2[n] = 0;
      if (n == 1 && !marks) { if (w2[0] == 'I' && !ups) word(&k, w2); else if (ups || mixed || !vow) spell(&k, w2[0]); else word(&k, w2); }
      else if (!strcmp(w2, "nr")) { say(&k, "nu2meris"); if (*s == '.') s++; }
      else if (!vow || (ups > 1 && !lows && !marks && n <= 4 && (!listed(w2, w) || !strcmp(w2, "ta")))) {       /* RDS, SSID, JAV, TA */
        for (int i = 0; i < n; i++) spell(&k, w2[i]);
      }
      else word(&k, marks ? w : w2);
      if (*s == '.' && !strcmp(w2, "el")) s++;               /* el. paštas */
      { static const char preps[] = " po iki nuo be iS  prieS per apie uZ I kas "; const char *q = strstr(preps, w2);
        if (n > 1 - (w2[0] == 'I') && q && q[-1] == ' ' && q[n] == ' ') prep = q < preps + 17 ? 2 : 1; }
      if (month(w2)) prep = 3;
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
  *at = s;
  joined(out, &k.n); *np = k.n;
  int v = -1; for (int i = 0; i < k.n; i++) { if (out[i].f & STR) { v = -2; break; } if (isv(out[i].c) && !(out[i].f & SEC)) v = i; }
  if (v >= 0) out[v].f |= STR;                             /* "Ne." alone: a phrase of unstressed words stresses its last vowel */
  if (end == '?') {                                         /* kas, kur, kada, kaip, kodėl, kiek, koks, kuris: these questions fall */
    static const char asks[] = "kas kur kad kaip kod kqk koks kok kW ";
    for (const char *p = asks; *p; p = strchr(p, ' ') + 1) {
      int i = 0; while (p[i] != ' ' && i < k.n && out[i].c == p[i]) i++;
      if (p[i] == ' ') end = 'w';
    }
  }
  return end ? end : (k.n ? '.' : 0);
}
