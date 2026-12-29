/* Polish. Everything is rules and short lists written by hand; there is no dictionary.
 *
 * Inside this file a word is a string of letter codes: a-z, and A ą  C ć  E ę  L ł  N ń  S ś  X ź  Z ż  (ó is already u),
 * 1 = sz and 2 = cz from š and č, '|' between a preposition and its word, '.' between letters that are no digraph.
 * All the word lists below are written in these codes.
 *
 * text -> words (numbers with their grammar, letters, symbols) -> sounds -> voicing -> stress -> the symbols of sv_pl_sounds.c. */
#include <string.h>
#include "sv_internal.h"

/* the sounds, in an order that makes a voiced obstruent its voiceless partner + 1 */
enum { A = 1, E, I, O, U, Y, J, W, JN, WN, JS, M, N, NI, NG, L, R,
       P, B, T, D, K, G, F, V, S, Z, SZ, ZH, SI, ZI, C, DZ, CZ, DZH, CI, DZI, X, NPH };
static const char sym[NPH] = {0, (char)SV_PL_A, (char)SV_PL_E, (char)SV_PL_I, (char)SV_PL_O, (char)SV_PL_U, (char)SV_PL_Y,
  (char)SV_PL_J, (char)SV_PL_W, (char)SV_PL_JN, (char)SV_PL_WN, (char)SV_PL_JS, (char)SV_PL_M, (char)SV_PL_N, (char)SV_PL_NI, 'N', (char)SV_PL_L, (char)SV_PL_R,
  'p', 'b', (char)SV_PL_T, (char)SV_PL_D, 'k', 'g', 'f', (char)SV_PL_V, (char)SV_PL_S, (char)SV_PL_Z, (char)SV_PL_SZ, (char)SV_PL_ZH, (char)SV_PL_SI, (char)SV_PL_ZI,
  (char)SV_PL_C, (char)SV_PL_DZ, (char)SV_PL_CZ, (char)SV_PL_DZH, (char)SV_PL_CI, (char)SV_PL_DZI, (char)SV_PL_X};
#define VOWEL(p) ((p) >= A && (p) <= Y)
#define OBS(p) ((p) >= P)
#define VOICED_(p) ((p) >= P && (p) < X && (((p) - P) & 1))
#define WEAK 128            /* w and rz: lose their voice after a voiceless sound and give none to it */
#define MAXW 72

enum { ASIS = 1, FOLLOWED = 2, QUIET = 4 };            /* word flags: never a clitic; a word follows; no stress */
typedef struct { char *o; size_t n, max; char pre[14]; } sink;

static int digit(char c) { return c >= '0' && c <= '9'; }
static int isv(char c) { return c && strchr("aeiouyAE", c) != 0; }
static const char *nth(const char *s, unsigned n) { while (n--) s += strlen(s) + 1; return s; }
enum { WHOLE, BEGIN, END, INSIDE };
static int has(const char *list, const char *w, int how) {   /* list: words with one space between them; the length of the one that is w, or its beginning, its end, a part of it */
  size_t n = strlen(w);
  for (const char *p = list; *p; ) {
    const char *e = strchr(p, ' '); size_t m = e ? (size_t)(e - p) : strlen(p);
    if (m <= n && (how || m == n)) { size_t i = how == END ? n - m : 0, to = how == INSIDE ? n - m : i; for (; i <= to; i++) if (!memcmp(w + i, p, m)) return (int)m; }
    p += m; if (*p) p++;
  }
  return 0;
}
#define in(list, w) has(list, w, WHOLE)
static int ends(const char *w, size_t n, const char *e) { size_t m = strlen(e); return n >= m && !memcmp(w + n - m, e, m); }

/* ---- lists ---- */
static const char PRO[] = "w we z ze o u do na po za od ode bez nad pod przed przez przy dla ku nie";    /* lean on the next word */
static const char GEN[] = "z| ze| od| do| bez|";                                                         /* a number after these stands in the genitive */
static const char QUIETS[] = "i a Ze siE mi ci go mu by";                                                 /* said without stress */
static const char PRON[] = "mnie mnA nim niej niA nich nas was to";                 /* a preposition before these takes the stress: do mnie */
static const char ASK[] = "co kto gdzie kiedy jak jaki jaka jakie ile dlaczego czemu skAd dokAd ktury ktura kture";   /* such questions fall */
static const char ANTE[] = "czterysta siedemset osiemset dziewiECset kilkaset minimum maksimum optimum opera opery operE uniwersytet ryzyko";
static const char GREEK[] = "matyk styk muzyk fizyk lityk technik klinik grafik logik etyk optyk tronik chanik botanik kronik panik publik fabryk meryk afryk praktyk taktyk krytyk liryk namik ramik mantyk klasyk metryk rubryk";
static const char WORDS2[] = "na do po za od we ze ku to ta te ty my wy on co bo by no ni tu ja je go mu mi ci ma";     /* in capitals these are still words */
static const char WORDS3[] = "tok zet vox";
static const char SPELL[] = "fmsi ssid oirt ukf";                                                         /* capitals with a vowel that are still read letter by letter */
static const char SHORT[] = "wg nr np ok dj";                                                                   /* written short, said in full (RESPELL) */
/* read the English way, then with Polish sounds */
static const char ENG[] = "music country cafe disco magic city voice dance nice peace jazz joy world wave web power town down love live one time "
  "home life smile style house more fire pure blue true game games base gold old cold best talk walk sky kiss fun sun run kids chill chilli chart charts "
  "channel juice of and for is it from all are your our radio1 hits classic classics rock";
static const char ENGIN[] = "sh th ee oo ou gh wh tion cl cr ct";
static const char NOTENG[] = "koo poo zoo pou dou nau zau nocl niee reel";                                  /* but these beginnings are Polish: kooperacja, pouczenie, nocleg */
static const char NJ[] = "lini opini poloni harmoni symfoni koloni ironi hiszpani brytani kaliforni japoni estoni rumuni sLoweni armeni albani";   /* ni + vowel is ń + j here: linia */
/* spellings said differently: the beginning of a word, '#' = its end too */
static const char RESPELL[] = "piECdzie\0pieNdzie\0szeSCdzie\0szeXdzie\0dziewiECdzie\0dziewieNdzie\0szeSCset\0szejset\0piEtna\0pietna\0dziewiEtna\0dziewietna\0"
  "marzn\0mar.zn\0marzL\0mar.zL\0zamarza\0zamar.za\0mierzi\0mier.zi\0tarzan\0tar.zan\0nadzur\0nad.zur\0odzew\0od.zew\0podziem\0pod.ziem\0"
  "odzysk\0od.zysk\0podzakres\0pod.zakres\0podzesp\0pod.zesp\0nadzwycz\0nad.zwycz\0odzna\0od.zna\0erzac\0er.zac\0"
  "news#\0nius\0new#\0niu\0maksi\0maks.i\0sinus\0s.inus\0sing\0s.ing\0wg#\0wedLug\0nr#\0numer\0np#\0na|przykLad\0pauz\0paLz\0restaura\0restaLra\0menu#\0meni\0ok#\0okej\0dj#\0didZej\0";

static const char ONES[] = "zero\0jeden\0dwa\0trzy\0cztery\0piEC\0szeSC\0siedem\0osiem\0dziewiEC\0dziesiEC\0jedenaScie\0dwanaScie\0trzynaScie\0czternaScie\0piEtnaScie\0szesnaScie\0siedemnaScie\0osiemnaScie\0dziewiEtnaScie";
static const char TENS[] = "dwadzieScia\0trzydzieSci\0czterdzieSci\0piECdziesiAt\0szeSCdziesiAt\0siedemdziesiAt\0osiemdziesiAt\0dziewiECdziesiAt";
static const char HUND[] = "sto\0dwieScie\0trzysta\0czterysta\0piECset\0szeSCset\0siedemset\0osiemset\0dziewiECset";
static const char THOU[] = "tysiAc\0tysiAce\0tysiEcy\0milion\0miliony\0milionuw";
static const char GEN1[] = "jednego\0dwuch\0trzech\0czterech\0piEciu\0szeSciu\0siedmiu\0oSmiu\0dziewiEciu\0dziesiEciu";
/* ordinals without their ending: pierwsz-a, pierwsz-ego */
static const char ORD[] = "pierwsz\0drug\0trzeci\0czwart\0piAt\0szust\0siudm\0usm\0dziewiAt\0dziesiAt\0jedenast\0dwunast\0trzynast\0czternast\0piEtnast\0szesnast\0siedemnast\0osiemnast\0dziewiEtnast";
static const char ORD10[] = "dwudziest\0trzydziest\0czterdziest";
static const char MONTHS[] = "styc lute marc kwie maja czer lipc sier wrze paXd list grud";
static const char LETTERS[] = "a\0be\0ce\0de\0e\0ef\0gie\0ha\0i\0jot\0ka\0el\0em\0en\0o\0pe\0ku\0er\0es\0te\0u\0faL\0wu\0iks\0igrek\0zet";
/* what is counted: one, two to four, five and more, a part of one; then m f n */
typedef struct { const char *f; uint8_t g, bare; } unit;
static const unit UNITS[] = {
  {"herc\0herce\0hercuw\0herca", 0, 0}, {"metr\0metry\0metruw\0metra", 0, 0}, {"wolt\0wolty\0woltuw\0wolta", 0, 0}, {"wat\0waty\0watuw\0wata", 0, 0},
  {"decybel\0decybele\0decybeli\0decybela", 0, 1}, {"minuta\0minuty\0minut\0minuty", 1, 1}, {"sekunda\0sekundy\0sekund\0sekundy", 1, 0},
  {"godzina\0godziny\0godzin\0godziny", 1, 1}, {"stopieN\0stopnie\0stopni\0stopnia", 0, 1}, {"sLowo\0sLowa\0sLuw\0sLowa", 2, 1},
  {"procent\0procent\0procent\0procent", 0, 1}, {"czEstotliwoSC\0czEstotliwoSci\0czEstotliwoSci\0czEstotliwoSci", 1, 1}, {"sieC\0sieci\0sieci\0sieci", 1, 1},
  {"stacja\0stacje\0stacji\0stacji", 1, 1},
};
#define NUNITS (sizeof UNITS / sizeof *UNITS)
static const char HEADS[] = "kilo mega giga mili mikro nano femto centy";
static const struct { const char *s, *head; uint8_t u; } ABBR[] = {
  {"MHz", "mega", 0}, {"kHz", "kilo", 0}, {"GHz", "giga", 0}, {"Hz", "", 0}, {"dB", "", 4}, {"km", "kilo", 1}, {"mV", "mili", 2}, {"V", "", 2}, {"%", "", 10}, {"\xC2\xB0", "", 8}, {0, 0, 0}};
static const sv_pair SYMBOLS[] = {{"%", "procent"}, {"&", "i"}, {"+", "plus"}, {"=", "ruwna siE"}, {"@", "maLpa"}, {"\xC2\xB0", "stopni"}, {"\xE2\x82\xAC", "euro"}, {"$", "dolar"}, {"_", "podkreSlenie"}, {0, 0}};

/* ---- one letter of text ---- */
static int letter(const char *s, char *o, int *up, int *mark) {     /* bytes taken, 0 = not a letter */
  static const char l1[] = "aaaaaaeseeeeiiiidNouooe.euuuiyty";
  static const char lx[] = "aaaaAACCcccc22ddddeeeeeeEEeegggggggghhhhiiiiiiiiiijjjjkkkllllllllLLNNnnNNnnnooooeeeerrrrZZSSssss11ttttttuuuuuuuuiiuuwwyyyXXZZZZs";
  unsigned a = (uint8_t)s[0], b = a ? (uint8_t)s[1] : 0;     /* nothing is read behind the end of the text */
  *up = 0;
  if (a >= 'a' && a <= 'z') { *o = (char)a; return 1; }
  if (a >= 'A' && a <= 'Z') { *o = (char)(a | 32); *up = 1; return 1; }
  if (a == 0xc3 && b >= 0x80 && b < 0xc0) {
    *o = b == 0x9f ? 's' : l1[b & 31]; *up = b < 0xa0 && b != 0x9f; *mark = 1; return *o == '.' ? 0 : 2;
  }
  if ((a == 0xc4 || a == 0xc5) && b >= 0x80 && b < 0xc0) {
    unsigned u = (a - 0xc4) * 64 + b - 0x80, odd = (u >= 0x39 && u <= 0x48) || u >= 0x79;
    *o = lx[u]; *up = odd ? u & 1 : !(u & 1); *mark = 1; return 2;
  }
  return 0;
}

/* ---- letters to sounds ---- */
static int nasal(const char *s) {                         /* what ą and ę turn into before s[0]: a sound, 0 nothing, -1 the word ends */
  char c = s[0], d = s[1];
  while (c == '.') { c = d; d = s[2]; }
  switch (c) {
    case 0: case '|': return -1;
    case 'p': case 'b': return M;
    case 'k': case 'g': return NG;
    case 't': case '2': return N;
    case 'd': return d == 'X' || (d == 'z' && s[2] == 'i') ? NI : N;
    case 'c': return d == 'h' ? WN : d == 'i' ? NI : N;
    case 'C': return NI;
    case 'S': case 'X': return JN;                         /* gęś, szczęście */
    case 's': case 'z': return d == 'i' ? JN : WN;
    case 'l': case 'L': case 'm': case 'n': case 'N': case 'j': return 0;
  }
  return isv(c) ? 0 : WN;
}
static int scan(const char *w, uint8_t *ph, int *bound) {
  int n = 0, start = 0, nj; *bound = 0;
  { const char *h = strrchr(w, '|'); h = h ? h + 1 : w; nj = has(NJ, h, BEGIN); if (nj) nj += (int)(h - w) - 1; }
  for (int i = 0; w[i] && n < MAXW - 4; ) {
    char c = w[i], d = w[i + 1]; int p = 0, adv = 1, soft = 0, k;
    switch (c) {
      case '|': *bound = n; start = ++i; continue;
      case 'a': case 'e':
        if (i == start && d == 'u' && w[i + 2] && w[i + 2] != '|') { ph[n++] = c == 'a' ? A : E; ph[n++] = W; i += 2; continue; }   /* auto, Europa */
        p = c == 'a' ? A : E; break;
      case 'o': p = O; break; case 'u': p = U; break; case 'y': p = Y; break;
      case 'A': case 'E':
        ph[n++] = (c == 'A' ? O : E) | WEAK; k = nasal(w + i + 1);      /* marked: ą and ę keep their own vowel */
        if (k < 0) k = c == 'A' ? WN : 0;
        if (k) ph[n++] = (uint8_t)k;
        i++; continue;
      case 'i': p = isv(d) ? J : I; break;
      case 'j': p = J; break;
      case 'l': p = L; break;
      case 'L':                                           /* jabłko, mógł, znalazł, but pomysł */
        if (n && OBS(ph[n - 1] & 127) && ((d && d != '|' && !isv(d)) || (!d && ((ph[n - 1] & 127) < F || !(n > 2 && (ph[n - 2] & 127) == Y))))) { i++; continue; }
        p = W; break;
      case 'm': p = M; break;
      case 'n': p = d == 'g' || (d == 'k' && !(i - start > 2 && w[i + 2] && strchr("aiEAo", w[i + 2]) && !w[i + 3])) ? NG : N; soft = NI; break;   /* bank, but sukienka */
      case 'N': p = d && strchr("sSzXZfw1", d) ? JN : NI; break;
      case 'r': if (d == 'z') { p = ZH | WEAK; adv = 2; } else p = R; break;
      case 's': if (d == 'z') { p = SZ; adv = 2; } else { p = S; soft = SI; } break;
      case 'z': p = Z; soft = i - start == 2 && d == 'i' && w[start + 1] != 'a' && strchr("mngd", w[i + 2]) && w[i + 2] && (!strncmp(w + start, "be", 2) || !strncmp(w + start, "ro", 2)) ? 0 : ZI; break;      /* bez|imienny, roz|igrany keep a hard z */
      case 'c': if (d == 'h') { p = X; adv = 2; } else if (d == 'z') { p = CZ; adv = 2; } else { p = C; soft = CI; } break;
      case 'd':
        if (d == 'z') { p = DZ; adv = 2; soft = DZI; } else if (d == 'X') { p = DZI; adv = 2; } else if (d == 'Z') { p = DZH; adv = 2; } else p = D;
        break;
      case 'S': p = SI; break; case 'X': p = ZI; break; case 'Z': p = ZH; break; case 'C': p = CI; break;
      case '1': p = SZ; break; case '2': p = CZ; break;
      case 'h': p = X; break;
      case 'w': case 'v': p = V | WEAK; break;
      case 'q': ph[n++] = K; if (d == 'u') { p = V | WEAK; adv = 2; } else { i++; continue; } break;
      case 'x': if (d == 'x') { i++; continue; } ph[n++] = K; p = S; break;
      case 'p': p = P; break; case 'b': p = B; break; case 't': p = T; break; case 'k': p = K; break; case 'g': p = G; break; case 'f': p = F; break;
      default: i++; continue;
    }
    i += adv;
    if (!VOWEL(p) && w[i] == 'i') {                         /* i after a consonant: softens it, and before a vowel is only that */
      int v = isv(w[i + 1]);
      if (soft) { p = soft; if (v) { if (i == nj) { ph[n++] = (uint8_t)p; p = J; } i++; } }
      else if (v) { ph[n++] = (uint8_t)p; p = p == K || p == G ? JS : J; i++; }
    }
    ph[n++] = (uint8_t)p;
  }
  return n;
}
static void voicing(uint8_t *ph, int n, int bound) {
  for (int i = 1; i < n; i++) if (ph[i] & WEAK && !VOWEL(ph[i] & 127)) { int q = ph[i - 1] & 127; if (OBS(q) && !VOICED_(q)) ph[i]--; }      /* kwiat, przy */
  int nv = -1, nweak = 0;
  for (int i = n - 1; i >= 0; i--) {                       /* a cluster takes the voice of its last sound; the end of a word has none */
    int q = ph[i] & 127;
    if (!OBS(q)) { nv = -1; ph[i] = (uint8_t)(VOWEL(q) ? ph[i] : q); continue; }
    if (nv < 0) { if (i == n - 1 && VOICED_(q)) q--; }
    else if (nv) { if (!nweak && !VOICED_(q) && q != X) q++; }
    else if (VOICED_(q)) q--;
    nv = VOICED_(q); nweak = ph[i] & WEAK; ph[i] = (uint8_t)q;
  }
  for (int i = 0; i + 1 < n; i++) if (i + 1 != bound) {    /* s z before a soft sound of their own kind are soft: rozdział, rozciąć; not z|dziećmi */
    int q = ph[i], x = ph[i + 1];
    if (q == Z && (x == DZI || x == ZI)) ph[i] = ZI; else if (q == S && (x == CI || x == SI)) ph[i] = SI;
  }
}

/* ---- stress: which vowel, counted from the end ---- */
static int back(const char *h) {
  size_t n = strlen(h), p = n; int extra = 0;
  if (!strcmp(h, "menu")) return 1;
  if (!strcmp(h, "ZaLoby")) return 2;
  if (in(ANTE, h)) return 3;
  if (n > 4 && (h[n - 3] == 'y' || h[n - 3] == 'i') && ((h[n - 2] == 'k' && strchr("aiEAo", h[n - 1])) || (h[n - 2] == 'c' && h[n - 1] == 'e'))) {
    char st[40]; if (n - 1 < sizeof st) {                  /* muzyka, muzyki, muzyce */
      memcpy(st, h, n - 1); st[n - 2] = 'k'; st[n - 1] = 0;
      if (has(GREEK, st, END)) return 3;
    }
  }
  /* robiliśmy, zrobiłbym, zrobilibyście: the stress stays where it is without the ending */
  if (ends(h, p, "Smy")) { p -= 3; extra = 1; } else if (ends(h, p, "Scie")) { p -= 4; extra = 1; }
  if (ends(h, p, "by")) { p -= 2; extra++; }
  else if (!extra && (ends(h, p, "bym") || ends(h, p, "byS"))) { p -= 3; extra = 1; }
  else if (extra && !(ends(h, p, "li") || ends(h, p, "Ly"))) return 2;
  if (extra && (ends(h, p, "L") || ends(h, p, "La") || ends(h, p, "Lo") || ends(h, p, "li") || ends(h, p, "Ly"))) return 2 + extra;
  return 2;
}

/* ---- a word to the phrase ---- */
static void put(sink *k, char c) { if (k->n + 1 < k->max) { k->o[k->n++] = c; k->o[k->n] = 0; } }
static void out(sink *k, const uint8_t *ph, int n, int st, int sec) {
  if (!n) return;
  unsigned char last = k->n ? (unsigned char)k->o[k->n - 1] : 0;                                      /* the sound the word before ended in */
  int aftervowel = (last >= SV_PL_A && last <= SV_PL_Y) || last == SV_PL_E2 || last == SV_PL_AO || last == SV_PL_AE;
  if (k->n) put(k, ' ');
  for (int i = 0; i < n; i++) {
    int p = ph[i] & 127, q = i ? ph[i - 1] & 127 : aftervowel ? A : 0, f = i + 1 < n ? ph[i + 1] & 127 : 0; char c = sym[p];
    static const char softs[] = {NI, SI, ZI, CI, DZI, J, JS, 0};
    int nasv = ph[i] & WEAK && (p == O || p == E);                                                    /* written ą, ę */
    if (p == E && q && strchr(softs, q) && !nasv) c = (char)SV_PL_E2;                                          /* e after a soft sound is closer and more front, to its end */
    if (q == NI && VOWEL(p) && p != I) put(k, (char)(p == E ? SV_PL_NJ : SV_PL_NA));                  /* after ń a vowel begins as a short i: 25 ms and a quick glide before e, a long glide before a o u */
    if (nasv) c = (char)(p == O ? SV_PL_AO : SV_PL_AE);                                               /* ą, ę: the vowel a native listener approved, whatever follows */
    if (p == R && !VOWEL(q)) put(k, (char)(OBS(q) && !VOICED_(q) ? SV_PL_RH : SV_PL_RV));             /* r after a consonant or a pause opens before the tap: with breath after p t k, with voice elsewhere */
    if (i == st) put(k, '!'); else if (i == sec) put(k, ',');
    put(k, c);
    if (p == R && !VOWEL(f)) put(k, (char)SV_PL_RV);                                                  /* and a tap needs a moment of voice after it to be heard */
  }
}

static int english(const char *w) {
  size_t n = strlen(w);
  for (const char *p = w; *p; p++) if (*p < 'a' || *p > 'z') return 0;
  if (in(ENG, w)) return 1;
  if (has(NOTENG, w, BEGIN)) return 0;
  if (ends(w, n, "ck") || ends(w, n, "ay") || ends(w, n, "ey") || (w[0] == 'y' && isv(w[1]))) return 1;
  return has(ENGIN, w, INSIDE);
}
static void speak_en(sink *k, const char *w) {
  static const uint8_t map[] = {'i', I, 0, 'I', I, 0, 'e', E, 0, 'E', E, 0, '&', E, 0, 'A', A, 0, 'a', A, 0, 'O', O, 0, 'o', O, 0, 'U', U, 0, 'u', U, 0, 'V', A, 0, '@', E, 0,
    '3', E, R, 'y', I, 0, '=', E, 0, '1', E, J, '2', A, J, '4', A, W, '5', O, J, '6', O, W, 'w', W, 0, 'j', J, 0, 'r', R, 0, 'R', R, 0, 'l', L, 0, 'L', L, 0, 'm', M, 0,
    'n', N, 0, 'N', NG, 0, 'h', X, 0, 'f', F, 0, 'v', V, 0, 'T', T, 0, 'D', D, 0, 's', S, 0, 'z', Z, 0, 'S', SZ, 0, 'Z', ZH, 0, 'x', X, 0, 'p', P, 0, 'b', B, 0, 't', T, 0,
    'd', D, 0, 'k', K, 0, 'g', G, 0, 'C', CZ, 0, 'J', DZH, 0, 'c', C, 0, '*', T, 0, 0};
  char b[48]; uint8_t ph[MAXW]; int n = 0, st = -1, vows = 0, hot = strchr(w, 'o') && !strchr(w, 'a');
  sv_word(&sv_lang_en, w, b, sizeof b);
  for (const char *p = b; *p; p++) if (strchr("iIeE&AaOoUuV@3y=12456", *p)) vows++;
  for (const char *p = b; *p && n < MAXW - 3; p++) {
    if (*p == '!') { st = n; continue; }
    for (const uint8_t *m = map; *m; m += 3) if (*m == (uint8_t)*p) {
      ph[n++] = *p == '@' && vows > 1 && (p == b || !p[1]) ? A : *p == 'A' && hot ? O : m[1];      /* America; rock, hot */
      if (m[2]) ph[n++] = m[2];
      if (*p == 'N' && !p[1]) ph[n++] = K;                                   /* song */
      break;
    }
  }
  voicing(ph, n, 0); out(k, ph, n, st, -1);
}

static void speak(sink *k, const char *w0, int fl) {
  char w[MAXW]; uint8_t ph[MAXW]; const char *bar = strrchr(w0, '|'); size_t cl = bar ? (size_t)(bar + 1 - w0) : 0, hl = strlen(w0 + cl);
  if (cl + hl + 4 >= sizeof w) return;
  const char *host = w0 + cl;
  if (!cl && english(host)) { speak_en(k, host); return; }
  memcpy(w, w0, cl); strcpy(w + cl, host);
  for (const char *r = RESPELL; *r; r += strlen(r) + 1) {    /* pairs */
    size_t m = strlen(r); const char *to = r + m + 1; int whole = r[m - 1] == '#'; if (whole) m--;
    if (!strncmp(host, r, m) && (!whole || !host[m]) && cl + strlen(to) + hl - m < sizeof w) { strcpy(w + cl, to); strcat(w, host + m); break; }
    r = to;
  }
  int bound, n = scan(w, ph, &bound); voicing(ph, n, bound);
  int nv = 0, st = -1, sec = -1, b = back(host), first = -1, seen = 0;
  for (int i = bound; i < n; i++) if (VOWEL(ph[i] & 127)) { if (first < 0) first = i; nv++; }
  if (!(fl & QUIET) && !(!cl && !(fl & ASIS) && in(QUIETS, host))) {
    if (b > nv) b = nv;
    for (int i = n - 1; i >= bound && b; i--) if (VOWEL(ph[i] & 127) && ++seen == b) st = i;
    if (nv == 1 && cl && (!strncmp(w0 + (cl > 4 ? cl - 4 : 0), "nie|", 4) || in(PRON, host))) {     /* nie wiem, do mnie */
      for (int i = bound - 1; i >= 0; i--) if (VOWEL(ph[i] & 127)) { st = i; break; }
    }
    if (nv >= 4 && st > first) { int c = 0; for (int i = first; i < st; i++) if (VOWEL(ph[i] & 127)) c++; if (c >= 2) sec = first; }
  }
  out(k, ph, n, st, sec);
}
static void flush(sink *k) {
  if (!k->pre[0]) return;
  char b[sizeof k->pre]; strcpy(b, k->pre); k->pre[0] = 0;
  for (char *p = b, *e; (e = strchr(p, '|')); p = e + 1) { *e = 0; speak(k, p, QUIET); }
}
static void feed(sink *k, const char *w, int fl) {
  if (!(fl & ASIS) && (fl & FOLLOWED) && in(PRO, w) && strlen(k->pre) + strlen(w) + 2 < sizeof k->pre) { strcat(k->pre, w); strcat(k->pre, "|"); return; }
  if (k->pre[0] && !english(w)) {
    char b[MAXW]; if (strlen(k->pre) + strlen(w) < sizeof b) { strcpy(b, k->pre); strcat(b, w); k->pre[0] = 0; speak(k, b, fl); return; }
  }
  flush(k); speak(k, w, fl);
}
static void words(sink *k, const char *s) {                /* letter codes with spaces */
  char w[32];
  while (*s) { size_t n = 0; while (*s == ' ') s++; while (*s && *s != ' ') { if (n < 31) w[n++] = *s; s++; } w[n] = 0; if (n) feed(k, w, ASIS); }
}

/* ---- numbers ---- */
static int form(uint32_t n) { return n == 1 ? 0 : n % 10 >= 2 && n % 10 <= 4 && !(n % 100 >= 12 && n % 100 <= 14) ? 1 : 2; }
static void card(sink *k, uint32_t n, int g, int gen) {    /* g: 0 m, 1 f, 2 n; gen: genitive, below a hundred */
  char b[24]; uint32_t all = n;
  if (gen && n && n < 1000) {                              /* ze stu dwudziestu trzech */
    if (n >= 100) {
      uint32_t h = n / 100;
      if (h < 5) { strcpy(b, h == 2 ? "dwustu" : nth(HUND, h - 1)); if (h != 2) b[strlen(b) - 1] = 'u'; } else { strcpy(b, nth(GEN1, h - 1)); strcat(b, "set"); }
      if (h == 1 && !strcmp(k->pre, "z|")) strcpy(k->pre, "ze|");
      feed(k, b, ASIS); if (!(n %= 100)) return;
    }
    if (n >= 20) {
      if (n < 50) { strcpy(b, nth(ORD10, n / 10 - 2)); strcat(b, "u"); } else { strcpy(b, nth(TENS, n / 10 - 2)); strcpy(b + strlen(b) - 2, "Eciu"); }
      feed(k, b, ASIS); if (!(n %= 10)) return;
    }
    if (n > 10) { strcpy(b, n == 12 ? "dwunaScie" : nth(ONES, n)); strcpy(b + strlen(b) - 4, "stu"); feed(k, b, ASIS); }
    else feed(k, all == 1 && g == 1 ? "jednej" : n == 1 && all != 1 ? "jeden" : nth(GEN1, n - 1), ASIS);
    return;
  }
  for (int i = 1; i >= 0; i--) {
    uint32_t d = i ? 1000000 : 1000, m = n / d;
    if (m) { if (m > 1) card(k, m, 0, 0); feed(k, nth(THOU, (unsigned)(i * 3 + form(m))), ASIS); if (!(n %= d)) return; }
  }
  if (n >= 100) { feed(k, nth(HUND, n / 100 - 1), ASIS); if (!(n %= 100)) return; }
  if (n >= 20) { feed(k, nth(TENS, n / 10 - 2), ASIS); if (!(n %= 10)) return; }
  feed(k, n == 2 && g == 1 ? "dwie" : all == 1 && g == 1 ? "jedna" : all == 1 && g == 2 ? "jedno" : nth(ONES, n), ASIS);
}
static void ordw(sink *k, const char *stem, int gen) {
  char b[32]; strcpy(b, stem); strcat(b, !gen ? "a" : b[strlen(b) - 1] == 'g' ? "iego" : "ego"); feed(k, b, ASIS);
}
static void ordinal(sink *k, uint32_t n, int gen) {        /* 1..99: druga, drugiego */
  if (n >= 20) { ordw(k, n < 50 ? nth(ORD10, n / 10 - 2) : nth(TENS, n / 10 - 2), gen); if (!(n %= 10)) return; }
  ordw(k, nth(ORD, n - 1), gen);
}
/* the word at p in letter codes; where it ends in the text */
static const char *peek(const char *p, char *w, size_t max) {
  size_t n = 0; char c; int up, mark = 0, len;
  while (*p == ' ') p++;
  while ((len = letter(p, &c, &up, &mark))) { if (n + 1 < max) w[n++] = c; p += len; }
  w[n] = 0; return p;
}
static int find_unit(const char *w, char *head) {           /* megaherców -> herc with "mega" */
  size_t n = strlen(w);
  for (unsigned u = 0; u < NUNITS; u++) for (unsigned f = 0; f < 4; f++) {
    const char *s = nth(UNITS[u].f, f); size_t m = strlen(s);
    if (n >= m && !strcmp(w + n - m, s) && n - m < 8) {
      memcpy(head, w, n - m); head[n - m] = 0;
      if (!head[0] || (!UNITS[u].bare && in(HEADS, head))) return (int)u;
    }
  }
  return -1;
}
static const char *number(sink *k, const char *s, const char *text) {
  char w[40], head[10] = ""; int neg = *s == '-', len = 0, u = -1, groups = 0, gen;
  if (neg) s++;
  const char *e = s, *p, *q; uint32_t v = 0;
  while (digit(*e)) { if (len < 9) v = v * 10 + (uint32_t)(*e - '0'); len++; e++; }
  gen = in(GEN, k->pre);
  if (neg) feed(k, "minus", ASIS);
  if (*e == ':' && digit(e[1]) && digit(e[2]) && !digit(e[3]) && len <= 2 && v < 24) {          /* the hour: czternasta trzydzieści */
    uint32_t m = (uint32_t)((e[1] - '0') * 10 + e[2] - '0');
    if (v) ordinal(k, v, 0); else feed(k, ONES, ASIS);
    if (m) { if (m < 10) feed(k, ONES, ASIS); card(k, m, 0, 0); }
    return e + 3;
  }
  if (len > 9 || (len > 1 && *s == '0') || (len > 2 && s > text && letter(s - 1, w, &groups, &groups))) {
    for (; s < e; s++) feed(k, nth(ONES, (unsigned)(*s - '0')), ASIS);
    return e;
  }
  groups = 0;
  for (p = e; (*p == '.' || (*p == ',' && !groups)) && digit(p[1]); groups++) { p++; while (digit(*p)) p++; }
  if (groups > 1) {                                        /* an address: 192.168.1.5 */
    for (p = s;;) { v = 0; while (digit(*p)) v = v * 10 + (uint32_t)(*p++ - '0'); card(k, v, 0, 0); if (*p != '.' || !digit(p[1])) return p; feed(k, "kropka", ASIS); p++; }
  }
  /* what is counted decides the words: dwie minuty, pięć megaherców */
  for (int i = 0; ABBR[i].s; i++) { size_t m = strlen(ABBR[i].s); q = p; while (*q == ' ') q++; if (!strncmp(q, ABBR[i].s, m) && !letter(q + m, w, &len, &len)) { u = ABBR[i].u; strcpy(head, ABBR[i].head); p = q + m; break; } }
  if (u < 0) { q = peek(p, w, sizeof w); if (w[0] && (u = find_unit(w, head)) >= 0) p = q; }
  if (u < 0 && !groups && v >= 1 && v <= 31 && w[0] && strlen(w) > 3 && strchr("ao", w[strlen(w) - 1])) {    /* a day: 5 grudnia 2026 */
    char m4[5]; memcpy(m4, w, 4); m4[4] = 0;
    if (in(MONTHS, m4)) {
      ordinal(k, v, 1); feed(k, w, ASIS); p = q; while (*p == ' ') p++;
      if (digit(p[0]) && digit(p[1]) && digit(p[2]) && digit(p[3]) && !digit(p[4])) {
        v = (uint32_t)((p[0] - '0') * 1000 + (p[1] - '0') * 100 + (p[2] - '0') * 10 + p[3] - '0');
        if (v % 100) { card(k, v - v % 100, 0, 0); ordinal(k, v % 100, 1); feed(k, "roku", ASIS); } else card(k, v, 0, 0);
        p += 4;
      }
      return p;
    }
  }
  if (groups) gen = 0;
  card(k, v, u >= 0 ? UNITS[u].g : 0, gen);
  if (groups) {
    feed(k, "przecinek", ASIS);
    for (e++; *e == '0'; e++) feed(k, ONES, ASIS);
    q = e; v = 0; while (digit(*q)) v = v * 10 + (uint32_t)(*q++ - '0');
    if (q - e > 2) for (; e < q; e++) feed(k, nth(ONES, (unsigned)(*e - '0')), ASIS); else if (q > e) card(k, v, 0, 0);
  }
  if (u >= 0) { strcpy(w, head); strcat(w, nth(UNITS[u].f, (unsigned)(groups ? 3 : gen ? (v == 1 ? 3 : 2) : form(v)))); feed(k, w, ASIS); }
  return p;
}

/* ---- a phrase ---- */
static char phrase(const sv_lang *l, const char *text, uint16_t *at, char *o, size_t max) {
  sink k = {o, 0, max, ""}; const char *s = text + *at, *x; char end = 0, w[40], c2; int ask = 0, started = 0, lowers = 0, up, mark; size_t n;
  (void)l; o[0] = 0;
  for (const char *p = text; *p; p++) if (*p >= 'a' && *p <= 'z') lowers = 1;
  while (*s) {
    if (k.n + 44 > max || (k.n && digit(*s) && k.n + (digit(s[1]) && digit(s[2]) && digit(s[3]) && digit(s[4]) ? 200 : 110) > max)) { end = ' '; break; }
    char c = *s;
    if (c == ' ' || c == '\t') { s++; continue; }
    if (digit(c) || (c == '-' && digit(s[1]) && (s == text + *at || s[-1] == ' '))) { s = number(&k, s, text); started = 1; continue; }
    for (x = 0, n = 0; SYMBOLS[n].text; n++) if (!strncmp(s, SYMBOLS[n].text, strlen(SYMBOLS[n].text))) x = SYMBOLS[n].say;
    if (x) { for (n = 0; SYMBOLS[n].say != x; n++) {} s += strlen(SYMBOLS[n].text); words(&k, x); started = 1; continue; }
    for (n = 0; ABBR[n].s; n++) { size_t m = strlen(ABBR[n].s); if (m > 1 && !strncmp(s, ABBR[n].s, m) && !letter(s + m, &c2, &up, &mark) && !digit(s[m])) break; }
    if (ABBR[n].s) {                                         /* a unit without a number: kHz */
      strcpy(w, ABBR[n].head); strcat(w, UNITS[ABBR[n].u].f); feed(&k, w, ASIS); s += strlen(ABBR[n].s); started = 1; continue;
    }
    if (letter(s, &c2, &up, &mark)) {
      int ups = 0, lows = 0, vow = 0, len; mark = 0; n = 0;
      while ((len = letter(s, &c2, &up, &mark)) || (*s == '\'' && n && letter(s + 1, &c2, &up, &mark))) {
        if (!len) { s++; continue; }
        if (up && lows && n) break;                          /* RadioText */
        if (up) ups++; else lows++;
        if (n < 36) { w[n++] = c2; if (isv(c2)) vow = 1; }
        s += len;
      }
      w[n] = 0;
      const char *f = s; while (*f == ' ') f++;
      int fl = digit(*f) || (*f == '-' && digit(f[1])) || letter(f, &c2, &up, &up) ? FOLLOWED : 0, spell = 0;
      if (!started && in(ASK, w)) ask = 1;
      started = 1;
      if (n == 1) {
        if (ups) { char nx[4]; peek(f, nx, sizeof nx); spell = !(strchr("wz", w[0]) && nx[0] && nx[1]); }      /* W Szczebrzeszynie, but R D S */
        else spell = !strchr("iazowu", w[0]);
      } else if (in(SHORT, w)) spell = 0;
      else if (ups > 1 && !lows) spell = !vow || (n == 2 && !in(WORDS2, w)) || (n == 3 && lowers && !in(WORDS3, w)) || (n == 2 && lowers) || in(SPELL, w)
        || (n == 3 && !isv(w[1]) && !(isv(w[0]) && isv(w[2])));                                              /* USB, AGC, PTY */
      else if (!vow && !mark && n > 1 && !in(PRO, w)) spell = 1;
      if (spell) { for (size_t i = 0; i < n; i++) if (w[i] >= 'a' && w[i] <= 'z') feed(&k, nth(LETTERS, (unsigned)(w[i] - 'a')), ASIS); else { char one[2] = {w[i], 0}; feed(&k, one, ASIS); } }
      else feed(&k, w, fl);
      continue;
    }
    s++;
    if (strchr(".,;:?!\n", c)) {
      if (!k.n && !k.pre[0]) continue;
      if ((c == ':' || c == '.') && *s && *s != ' ' && *s != '\n') continue;
      end = c; while (*s && strchr(" .,;:?!\n", *s)) { if (*s == '?') end = '?'; s++; }
      break;
    }
    if (((uint8_t)c & 0xc0) == 0xc0) while (((uint8_t)*s & 0xc0) == 0x80) s++;
  }
  flush(&k);
  *at = (uint16_t)(s - text);
  if (end == '?' && ask) end = '.';
  return end ? end : (k.n ? '.' : 0);
}
extern const sv_ph sv_pl_sounds[98];
const sv_lang sv_lang_pl = {.code = "pl", .sounds = sv_pl_sounds, .nsounds = 98, .front = phrase, .opts = SV_OPT_POLISH};
