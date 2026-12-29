/* English (American). The pronunciation data is in sv_en_data.c, made by tools/train_g2p.py. */
#include <string.h>
#include "sv_internal.h"
extern const uint8_t sv_en_words[], sv_en_trees[]; extern const uint16_t sv_en_words_at[]; extern const uint32_t sv_en_trees_at[]; extern const char *const sv_en_outs[];

static char *add(char *o, const char *s) { size_t n = strlen(s); memcpy(o, s, n); o[n] = ' '; return o + n + 1; }
static char *number(char *o, uint32_t n) {
  static const char *const ones[] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"};
  static const char *const tens[] = {"twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"};
  if (n >= 1000000000) { o = add(number(o, n / 1000000000) + 1, "billion"); if (!(n %= 1000000000)) return o - 1; }
  if (n >= 1000000) { o = add(number(o, n / 1000000) + 1, "million"); if (!(n %= 1000000)) return o - 1; }
  if (n >= 1000) { o = add(number(o, n / 1000) + 1, "thousand"); if (!(n %= 1000)) return o - 1; }
  if (n >= 100) { o = add(add(o, ones[n / 100]), "hundred"); if (!(n %= 100)) return o - 1; }
  if (n >= 20) { o = add(o, tens[n / 10 - 2]); if (!(n %= 10)) return o - 1; }
  return add(o, ones[n]) - 1;
}
static int vow(char c) { return c && strchr("iIeE&AaOoUuV@3y=12456", c) != 0; }
static void finish(char *p) {                                /* p: the phonemes of a phrase */
  for (char *s = p; *s; s++) {
    char *n = s + 1; while (*n == ' ' || *n == '!' || *n == ',') n++;
    int strong = n > s + 1 && (n[-1] == '!' || n[-1] == ',');
    if (*s == 'D' && s[1] == '@' && s[2] == ' ' && (s == p || s[-1] == ' ')) { char *m = s + 3; while (*m == '!' || *m == ',') m++; if (vow(*m)) s[1] = 'i'; }
    else if ((*s == 't' || *s == 'd') && s > p && (vow(s[-1]) || s[-1] == 'r') && vow(*n) && !strong && n == s + 1) *s = '*';      /* water, ready */
    else if (*s == 'l' && !vow(*n)) *s = 'L';                                                                                          /* full */
    else if (*s == 'l' && *n && n > s + 1 && s[1] == ' ' && s > p && vow(s[-1])) *s = 'L';
  }
}
static const char *const letters[] = {"!1", "b!i", "s!i", "d!i", "!i", "!Ef", "J!i", "!1C", "!2", "J!1", "k!1", "!El", "!Em", "!En", "!6", "p!i", "kj!u", "!Ar", "!Es", "t!i", "j!u", "v!i", "d!Vb@lju", "!Eks", "w!2", "z!i"};
static const sv_pair symbols[] = {{"%", "percent"}, {"&", "and"}, {"+", "plus"}, {"=", "equals"}, {"@", "at"}, {"°", "degrees"}, {"/", "slash"}, {"#", "number"}, {"$", "dollar"}, {"€", "euro"}, {"×", "times"}, {"÷", "divided by"}, {0, 0}};
static const sv_pair units[] = {{"kHz", "kilohertz"}, {"MHz", "megahertz"}, {"GHz", "gigahertz"}, {"Hz", "hertz"}, {"dBuV", "dee bee microvolts"}, {"dBµV", "dee bee microvolts"}, {"dBf", "dee bee eff"}, {"dBm", "dee bee em"}, {"dB", "decibels"}, {"km", "kilometers"}, {"kg", "kilograms"}, {"mV", "millivolts"}, {"ms", "milliseconds"}, {"°C", "degrees celsius"}, {"°", "degrees"}, {"%", "percent"}, {"V", "volts"}, {"m", "meters"}, {"s", "seconds"}, {0, 0}};
static const char *const asks[] = {"w!Vt", "w!At", "w!E", "w!2", "h!u", "h!4", "w!IC", "wIC", 0};
/* words of a radio the trained data gets wrong (it said preSET, treb-lul, loudNESS, encoDER, de-CAH-der, DEEM-fasis, micro-ZEC-onds),
   the words of its menu that are written like another word (the language Polish, to close), and OIRT, which is spelled */
static const sv_pair fixes[] = {{"preset", "pr!is,Et"}, {"presets", "pr!is,Ets"}, {"treble", "tr!Eb@l"}, {"pebble", "p!Eb@l"}, {"loudness", "l!4dn@s"}, {"encoder", "Enk!6d3"}, {"attenuator", "@t!Enju,1t3"},
  {"polish", "p!6lIS"}, {"close", "kl!6z"}, {"decoder", "dIk!6d3"}, {"deemphasis", "di!Emf@s@s"}, {"oirt", "!6 !2 !Ar t!i"}, {"microseconds", "m!2kr6s,Ek@ndz"}, {"tangerine", "t,&nJ3r!in"}, {"horoscope", "h!Or6sk,6p"}, {"modulation", "m,OJul!1S@n"}, {"bass", "b!1s"}, {"aux", "!Oks"}, {"etc", "Ets!Et3@"}, {"xtra", "!Ekstr@"}, {"csv", "s!i !Es v!i"}, {"attenuation", "@t,Enju!1S@n"}, {"calibration", "k,&l@br!1S@n"}, {"zebras", "z!ibr@z"}, {0, 0}};
extern const sv_ph sv_en_sounds[58];
const sv_lang sv_lang_en = {"en", sv_en_sounds, 58, sv_en_words, sv_en_words_at, sv_en_trees, sv_en_trees_at, sv_en_outs, 0, 0, letters, symbols, units, "point", "minus", number, finish, asks, 0, fixes, 0, 0, 0};
