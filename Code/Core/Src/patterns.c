/*
 * patterns.c - Leuchtmuster fuer 1 oder 3 Module mit je 19 LEDs
 *
 * Anordnung von vorne gesehen (Index = LED-Nummer im Schaltplan - 1):
 *
 *          0   1   2
 *        3   4   5   6
 *      7   8   9  10  11
 *       12  13  14  15
 *         16  17  18
 *
 * Die Muster zaehlen bei 3 Modulen von oben nach unten:
 * 0-18 oben (rot), 19-37 Mitte (gelb), 38-56 unten (gruen).
 * Die Kette beginnt dagegen unten beim gruenen Modul, siehe chain_pos().
 * Muster ohne ALL zeichnen nur Modul 0, das Bild wird auf die anderen kopiert.
 *
 * Neues Muster: Funktion schreiben und in der Tabelle "patterns" eintragen.
 * f zaehlt die Frames (20 ms) seit dem Start des Musters.
 */
#include "patterns.h"
#include "ws2812b.h"
#include <string.h>

#define N 19
#define MAX_MODULES 3
#define ALL_LEDS (N * MAX_MODULES)
#define SEC (1000 / PATTERN_FRAME_MS)

/* x in halben LED-Abstaenden, y in Reihen, Mitte = 0 */
static const int8_t px[N] = { -2,0,2, -3,-1,1,3, -4,-2,0,2,4, -3,-1,1,3, -2,0,2 };
static const int8_t py[N] = { -2,-2,-2, -1,-1,-1,-1, 0,0,0,0,0, 1,1,1,1, 2,2,2 };
static const uint8_t ring[N] = { 2,2,2, 2,1,1,2, 2,1,0,1,2, 2,1,1,2, 2,2,2 };
/* Winkel 0..255 im Uhrzeigersinn, 0 = rechts */
static const uint8_t angle[N] = { 160,192,224, 152,173,211,232, 128,128,0,0,0,
                                  104,83,45,24, 96,64,32 };
/* Aussenring im Uhrzeigersinn */
static const uint8_t outer[12] = { 0,1,2,6,11,15,18,17,16,12,7,3 };

static uint8_t modules = 1;
static uint8_t led[ALL_LEDS][3];
static uint8_t val[ALL_LEDS];      /* Zustand einzelner Muster */
static uint8_t hue[ALL_LEDS];
static uint32_t rng = 0x1234567;

/* ---- Hilfsfunktionen ---------------------------------------------------- */
static uint8_t rnd(uint8_t n)
{
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return (uint8_t)((rng >> 8) % n);
}

static void set(uint8_t i, uint8_t r, uint8_t g, uint8_t b, uint8_t v)
{
  led[i][0] = (uint8_t)(r * v / 255);
  led[i][1] = (uint8_t)(g * v / 255);
  led[i][2] = (uint8_t)(b * v / 255);
}
static void red(uint8_t i, uint8_t v)    { set(i, 255, 0, 0, v); }
static void yellow(uint8_t i, uint8_t v) { set(i, 255, 130, 0, v); }
static void green(uint8_t i, uint8_t v)  { set(i, 0, 255, 0, v); }

static void color(uint8_t i, uint8_t h, uint8_t v)
{
  uint8_t s = h / 86;
  uint8_t up = (uint8_t)((h - s * 86) * 3);
  uint8_t dn = (uint8_t)(255 - up);

  if (s == 0)      set(i, dn, up, 0, v);
  else if (s == 1) set(i, 0, dn, up, v);
  else             set(i, up, 0, dn, v);
}

/* Dreieck 0..255..0 ueber eine Periode von 256 */
static uint8_t tri(uint8_t x)
{
  return (uint8_t)(x < 128 ? x * 2 : (255 - x) * 2);
}
/* weich gerundetes Dreieck */
static uint8_t wave(uint8_t x)
{
  uint32_t t = tri(x);
  return (uint8_t)(t * t * (765 - 2 * t) / 65025);
}
static uint8_t sub(uint8_t a, uint16_t b) { return (uint8_t)(a > b ? a - b : 0); }

static void fade(uint8_t amount)
{
  for (uint8_t i = 0; i < ALL_LEDS; i++) val[i] = sub(val[i], amount);
}

/* Platz in der LED-Kette fuer die LED i der Muster */
static uint8_t chain_pos(uint8_t i)
{
  if (modules != 3) return i;
#if MODULES_ROTATED
  return (uint8_t)(ALL_LEDS - 1 - i);
#else
  return (uint8_t)((2 - i / N) * N + i % N);
#endif
}

/* ---- Ampel -------------------------------------------------------------- */
enum { RED, YELLOW, GREEN };

/* Bei 3 Modulen leuchtet das passende Modul, sonst das eine in der Farbe */
static void lamp(uint8_t c)
{
  uint8_t first = (uint8_t)(modules == 3 ? c * N : 0);
  for (uint8_t i = first; i < first + N; i++) {
    if (c == RED) red(i, 255);
    else if (c == YELLOW) yellow(i, 255);
    else green(i, 255);
  }
}
static void p_red(uint32_t f)    { (void)f; lamp(RED); }
static void p_yellow(uint32_t f) { (void)f; lamp(YELLOW); }
static void p_green(uint32_t f)  { (void)f; lamp(GREEN); }

static void red_yellow(void)
{
  if (modules == 3) {
    lamp(RED);
    lamp(YELLOW);
  } else {
    for (uint8_t i = 0; i < N; i++) {
      if (py[i] < 0) red(i, 255);
      else if (py[i] > 0) yellow(i, 255);
    }
  }
}

/* Rot 5 s, Rot-Gelb 1 s, Gruen 5 s, Gelb 2 s */
static void p_cycle(uint32_t f)
{
  f %= 13 * SEC;
  if (f < 5 * SEC) lamp(RED);
  else if (f < 6 * SEC) red_yellow();
  else if (f < 11 * SEC) lamp(GREEN);
  else lamp(YELLOW);
}

static void p_blink(uint32_t f)
{
  if (f % SEC < SEC / 2) lamp(YELLOW);
}

/* gruene Pfeilspitzen laufen nach rechts */
static void p_arrow(uint32_t f)
{
  int phase = (int)(f / 6 % 7);
  for (uint8_t i = 0; i < N; i++) {
    int k = (px[i] + (py[i] < 0 ? -py[i] : py[i]) + 4) / 2;
    int d = phase - k;
    if (d >= 0 && d < 3) green(i, (uint8_t)(255 - d * 90));
  }
}

static void p_cross(uint32_t f)
{
  (void)f;
  for (uint8_t i = 0; i < N; i++)
    if (px[i] == py[i] || px[i] == -py[i]) red(i, 255);
}

/* ---- Farben und Bewegung ------------------------------------------------ */
static void p_rainbow(uint32_t f)
{
  for (uint8_t i = 0; i < N; i++) color(i, (uint8_t)(f + px[i] * 14 + py[i] * 14), 255);
}
static void p_wheel(uint32_t f)
{
  for (uint8_t i = 0; i < N; i++)
    if (ring[i]) color(i, (uint8_t)(angle[i] - f * 2), 255);
    else set(i, 255, 255, 255, 140);
}
static void p_rings(uint32_t f)
{
  for (uint8_t i = 0; i < N; i++) color(i, (uint8_t)(f * 2 - ring[i] * 45), 255);
}
static void p_breathe(uint32_t f)
{
  uint8_t v = (uint8_t)(25 + wave((uint8_t)f) * 230 / 255);
  for (uint8_t i = 0; i < N; i++) color(i, (uint8_t)((f / 256) * 43), v);
}
static void p_comet(uint32_t f)
{
  uint8_t head = (uint8_t)(f / 4 % 12);
  for (uint8_t k = 0; k < 7; k++)
    color(outer[(head + 12 - k) % 12], (uint8_t)(f / 2), (uint8_t)(255 - k * 38));
  color(9, (uint8_t)(f / 2 + 128), (uint8_t)(80 + wave((uint8_t)(f * 4)) / 2));
}
/* zweifluegeliger Propeller */
static void p_propeller(uint32_t f)
{
  for (uint8_t i = 0; i < N; i++) {
    uint8_t d = (uint8_t)((uint8_t)(f * 3 - angle[i]) % 128);
    color(i, (uint8_t)(f / 3), ring[i] ? sub(255, (uint16_t)(d * 3)) : 255);
  }
}
/* Lichtbalken pendelt von links nach rechts */
static void p_scanner(uint32_t f)
{
  int pos = tri((uint8_t)(f * 3)) - 127;                 /* -127..127 */
  for (uint8_t i = 0; i < N; i++) {
    int d = pos - px[i] * 32;
    if (d < 0) d = -d;
    red(i, sub(255, (uint16_t)(d * 4)));
  }
}
/* fuellt sich LED fuer LED und leert sich wieder */
static void p_fill(uint32_t f)
{
  uint32_t step = f / 5 % (2 * N);
  uint8_t h = (uint8_t)(f / 5 / (2 * N) * 60);
  for (uint8_t i = 0; i < N; i++) {
    uint8_t n = (uint8_t)(N - 1 - i);                    /* von unten */
    if (step < N ? n <= step : n > step - N) color(i, (uint8_t)(h + py[i] * 8), 255);
  }
}
static void p_sparkle(uint32_t f)
{
  fade(7);
  if (f % 5 == 0) {
    uint8_t i = rnd(N);
    val[i] = 255;
    hue[i] = rnd(255);
  }
  for (uint8_t i = 0; i < N; i++) color(i, hue[i], val[i]);
}
static void p_fire(uint32_t f)
{
  for (uint8_t i = 0; i < N; i++) {
    if (f % 3 == 0) hue[i] = (uint8_t)(110 + py[i] * 45 + rnd(56));  /* Zielhitze */
    val[i] = (uint8_t)((val[i] * 3 + hue[i]) / 4);
    set(i, 255, (uint8_t)(val[i] * 3 / 5), 0, (uint8_t)(55 + val[i] * 4 / 5));
  }
}
static void p_plasma(uint32_t f)
{
  for (uint8_t i = 0; i < N; i++) {
    uint16_t a = wave((uint8_t)(px[i] * 18 + f));
    uint16_t b = wave((uint8_t)(py[i] * 30 - f * 2));
    uint16_t c = wave((uint8_t)((px[i] + py[i] * 2) * 12 + f / 2));
    color(i, (uint8_t)((a + b + c) / 3 + f / 4), 255);
  }
}
/* Doppelschlag, ca. 60 pro Minute */
static void p_heart(uint32_t f)
{
  uint16_t t = (uint16_t)(f % SEC);
  uint8_t v = sub(255, (uint16_t)(t * 22));
  if (t >= 12) v = sub(200, (uint16_t)((t - 12) * 9));
  for (uint8_t i = 0; i < N; i++) red(i, (uint8_t)(30 + sub(v, (uint16_t)(ring[i] * 35)) * 225 / 255));
}
/* wuerfelt 1 s lang und zeigt das Ergebnis 4 s */
static void p_dice(uint32_t f)
{
  static uint8_t n;
  uint32_t t = f % (5 * SEC);

  if (f == 0 || (t < SEC && t % 5 == 0)) n = (uint8_t)(1 + rnd(6));
  if (n & 1) set(9, 255, 255, 255, 255);
  if (n >= 2) { set(0, 255, 255, 255, 255); set(18, 255, 255, 255, 255); }
  if (n >= 4) { set(2, 255, 255, 255, 255); set(16, 255, 255, 255, 255); }
  if (n == 6) { set(8, 255, 255, 255, 255); set(10, 255, 255, 255, 255); }
}

/* Schneeflocken taumeln nach unten, der Schnee bleibt liegen und schmilzt,
 * sobald er die mittlere Reihe des (untersten) Moduls erreicht. val = Schneehoehe je LED */
#define FLAKES     8
/* Alle Flocken fallen gleich schnell und starten gut 2 Reihen versetzt. So
 * sind nie zwei in derselben Reihe und nie wechseln zwei zugleich die Reihe. */
#define SNOW_SPEED 4                          /* 256 / 4 = 64 Frames je Reihe */
#define SNOW_GAP   (modules == 3 ? 136 : 144) /* Frames zwischen zwei Starts */
#define SNOW_BRIGHT 205                       /* Helligkeit der Flocken, max. 255 */
#define NONE   0xFF

static uint8_t row(uint8_t i) { return (uint8_t)(py[i % N] + 2 + i / N * 5); }

/* zufaellige LED schraeg unterhalb, die noch nicht voll Schnee liegt */
static uint8_t snow_below(uint8_t from)
{
  uint8_t found = NONE;
  for (uint8_t i = 0; i < modules * N; i++) {
    int dx = px[i % N] - px[from % N];
    if (row(i) != row(from) + 1 || val[i] == 255) continue;
    /* am Uebergang zum naechsten Modul geht es senkrecht weiter */
    if (i / N != from / N ? dx != 0 : dx != 1 && dx != -1) continue;
    if (found == NONE || rnd(2)) found = i;
  }
  return found;
}

static void p_snow(uint32_t f)
{
  static struct { uint8_t at, to, t; } fl[FLAKES];
  static bool melting;
  uint8_t glow[ALL_LEDS];
  bool spawn = f % SNOW_GAP == 0;

  if (f == 0) {
    for (uint8_t k = 0; k < FLAKES; k++) fl[k].at = NONE;
    melting = false;
  }
  if (melting) {
    if (f % 2) fade(3);
    melting = false;
    for (uint8_t i = 0; i < ALL_LEDS; i++) if (val[i]) melting = true;
  }
  memcpy(glow, val, sizeof(glow));

  for (uint8_t k = 0; k < FLAKES; k++) {
    if (fl[k].at == NONE) {
      if (!spawn) continue;
      spawn = false;
      fl[k].at = rnd(3);                                 /* oberste Reihe */
      fl[k].to = snow_below(fl[k].at);
      fl[k].t = 0;
    }
    else if (fl[k].t + SNOW_SPEED > 255) {
      fl[k].t = 0;
      if (fl[k].to != NONE) {
        fl[k].at = fl[k].to;
        fl[k].to = snow_below(fl[k].at);
      } else {                                           /* gelandet */
        uint8_t i = fl[k].at;
        fl[k].at = NONE;
        if (!melting) {
          val[i] = (uint8_t)(val[i] > 170 ? 255 : val[i] + 85);
          if (glow[i] < val[i]) glow[i] = val[i];
          if (row(i) <= modules * 5 - 3) melting = true;
        }
        continue;
      }
    }
    else fl[k].t = (uint8_t)(fl[k].t + SNOW_SPEED);

    /* weich von einer LED zur naechsten ueberblenden */
    uint16_t t = fl[k].t;
    uint8_t out = (uint8_t)(255 - t * t / 255);
    uint8_t in = (uint8_t)(255 - (255 - t) * (255 - t) / 255);
    if (fl[k].to == NONE) out = 255;
    else if (in > glow[fl[k].to]) glow[fl[k].to] = in;
    if (out > glow[fl[k].at]) glow[fl[k].at] = out;
  }

  /* kaltes Weiss auf schwarzem Hintergrund */
  for (uint8_t i = 0; i < modules * N; i++) {
    uint8_t g = glow[i];
    set(i, (uint8_t)(g * 4 / 5), (uint8_t)(g * 9 / 10), g, SNOW_BRIGHT);
  }
}

/* ---- Party: Modi aus der Version vom November 2022 (effekt1 - effekt5) ---
 * Farbwerte und Tempo wie im Original, daher RAW in der Tabelle. */
typedef struct { uint8_t r, g, b; } rgb_t;

static void put(uint8_t i, rgb_t c) { led[i][0] = c.r; led[i][1] = c.g; led[i][2] = c.b; }

/* zwei zufaellige Grundfarben, zusammen 200 */
static rgb_t rnd_color(void)
{
  uint8_t c[3] = {0};
  uint8_t base = rnd(3);
  uint8_t part = rnd(200);

  c[base] = part;
  c[(base + 1 + rnd(2)) % 3] = (uint8_t)(200 - part);
  return (rgb_t){ c[0], c[1], c[2] };
}

/* effekt1: wilde Ampel, wuerfelt alle 0,5 s Gruen, Gelb, Rot oder Rot-Gelb */
static void p_wild(uint32_t f)
{
  static const rgb_t lamps[3] = { {220,0,0}, {190,100,0}, {0,200,0} };

  if (f % (SEC / 2) == 0) val[0] = rnd(4);               /* 3 = Rot-Gelb */
  for (uint8_t i = 0; i < modules * N; i++) {
    uint8_t c = val[0];
    if (modules == 3) {
      uint8_t m = i / N;
      if (m == c || (c == 3 && m != GREEN)) put(i, lamps[m]);
    } else if (c < 3) put(i, lamps[c]);
    else if (py[i]) put(i, lamps[py[i] < 0 ? RED : YELLOW]);
  }
}

/* effekt2: jedes Modul geht zufaellig an oder aus, alle 0,3 s */
static void p_modules(uint32_t f)
{
  static rgb_t c[MAX_MODULES];

  if (f % (SEC * 3 / 10) == 0)
    for (uint8_t m = 0; m < modules; m++) c[m] = rnd(2) ? rnd_color() : (rgb_t){0, 0, 0};
  for (uint8_t i = 0; i < modules * N; i++) put(i, c[i / N]);
}

/* effekt3: eine Farbe wischt LED fuer LED von oben ueber die ganze Ampel, danach
 * folgt die naechste Farbe oder (1 von 4) Schwarz */
static void p_wipe(uint32_t f)
{
  static rgb_t from, to;
  static bool second;
  uint8_t count = (uint8_t)(modules * N);
  uint8_t sweep = (uint8_t)((count * 3 + 4) / 5);        /* 5 LEDs in 3 Frames */
  uint8_t t = (uint8_t)(f % (uint32_t)(sweep + 3));

  if (f == 0) {
    to = (rgb_t){0, 0, 0};
    second = true;
  }
  if (t == 0) {
    from = to;
    second = !second;
    to = second && rnd(4) == 0 ? (rgb_t){0, 0, 0} : rnd_color();
  }
  for (uint8_t i = 0; i < count; i++) put(i, i < (t + 1) * 5 / 3 ? to : from);
}

/* effekt4: bunte Reihen kommen von oben und verschwinden wieder */
static void p_rows(uint32_t f)
{
  static const rgb_t row3[] = { {200,150,0}, {0,200,0}, {75,0,130} };
  static const rgb_t row4[] = { {200,0,0}, {150,150,0}, {0,0,180}, {150,80,150} };
  static const rgb_t row5[] = { {200,0,0}, {200,150,0}, {0,200,0}, {75,0,130}, {150,80,150} };
  uint8_t rows = (uint8_t)(modules * 5);
  uint8_t half = (uint8_t)((rows + 1) * 8 / 5);          /* 5 Reihen in 8 Frames */
  uint8_t t = (uint8_t)(f % (uint32_t)(2 * half + 5));   /* 0,1 s Pause */

  for (uint8_t i = 0; i < modules * N; i++) {
    uint8_t y = row(i);
    int w = py[i % N] < 0 ? -py[i % N] : py[i % N];      /* 0: 5, 1: 4, 2: 3 LEDs */
    uint8_t x = (uint8_t)((px[i % N] + 4 - w) / 2);
    bool on = t < half ? y < t * 5 / 8 : y >= (t - half) * 5 / 8 && t < 2 * half;
    if (on) put(i, w == 0 ? row5[x] : w == 1 ? row4[x] : row3[x]);
  }
}

/* effekt5: Farben springen alle 0,2 s von der Mitte nach aussen, jedes Modul in
 * eigener Farbe. Der vorige Ring bleibt stehen, der naechste geht aus. */
static void p_jump_rings(uint32_t f)
{
  static rgb_t c[3][MAX_MODULES];
  uint8_t now = (uint8_t)(f / (SEC / 5) % 3);

  if (f == 0) memset(c, 0, sizeof(c));
  if (f % (SEC / 5) == 0)
    for (uint8_t m = 0; m < modules; m++) {
      c[now][m] = rnd_color();
      c[(now + 1) % 3][m] = (rgb_t){0, 0, 0};
    }
  for (uint8_t i = 0; i < modules * N; i++) put(i, c[ring[i % N]][i / N]);
}

/* ---- Musik -------------------------------------------------------------- */
static const audio_t *snd;

/* Pegelanzeige von unten nach oben: gruen, gelb, rot; bei 3 Modulen ueber alle */
static void m_vu(uint32_t f)
{
  int rows = modules * 5;
  (void)f;
  for (uint8_t i = 0; i < modules * N; i++) {
    int up = rows - 1 - row(i);                          /* 0 = unten */
    int v = (snd->level * rows - up * 255);
    uint8_t b = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
    int zone = modules == 3 ? up / 5 : up < 3 ? 0 : up - 2;
    if (zone == 0) green(i, b);
    else if (zone == 1) yellow(i, b);
    else red(i, b);
  }
}
/* Scheibe waechst mit dem Pegel */
static void m_disc(uint32_t f)
{
  for (uint8_t i = 0; i < N; i++) {
    int v = (snd->level - ring[i] * 85) * 3;
    color(i, (uint8_t)(f / 2 + ring[i] * 30), (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v));
  }
}
/* jeder Schlag bringt eine neue Farbe */
static void m_beat_color(uint32_t f)
{
  (void)f;
  if (snd->beat) {
    hue[0] = (uint8_t)(hue[0] + 50 + rnd(60));
    val[0] = 255;
  }
  for (uint8_t i = 0; i < N; i++) color(i, hue[0], (uint8_t)(val[0] < 50 ? 50 : val[0]));
  val[0] = sub(val[0], 9);
}
/* Bass rot in der Mitte, Hoehen blau aussen */
static void m_bands(uint32_t f)
{
  (void)f;
  for (uint8_t i = 0; i < N; i++) {
    if (ring[i] == 2) set(i, 0, 100, 255, snd->treble);
    else red(i, snd->bass);
  }
}
/* jeder Schlag schickt eine Welle von innen nach aussen */
static void m_waves(uint32_t f)
{
  if (snd->beat) {
    val[0] = 1;
    hue[0] = (uint8_t)(hue[0] + 70);
  }
  for (uint8_t i = 0; i < N; i++) {
    int d = val[0] * 16 - ring[i] * 80;
    uint8_t v = (uint8_t)(val[0] && d >= 0 ? sub(255, (uint16_t)(d * 2)) : 0);
    if (v) color(i, hue[0], v);
    else color(i, (uint8_t)f, 35);
  }
  if (val[0] && ++val[0] > 20) val[0] = 0;
}

/* ---- Tabelle ------------------------------------------------------------ */
#define ONE false   /* zeichnet Modul 0, wird kopiert */
#define ALL true    /* zeichnet alle Module selbst */
#define RAW true    /* Farbwerte unveraendert, ohne Gamma und Helligkeit */

static const struct {
  void (*draw)(uint32_t f);
  uint8_t seconds;          /* Dauer im Zufallsmodus, 0 = kommt dort nicht vor */
  bool all;
  bool raw;
} patterns[] = {
  { p_red,         0, ALL, false },  /*  1 Rot */
  { p_yellow,      0, ALL, false },  /*  2 Gelb */
  { p_green,       0, ALL, false },  /*  3 Gruen */
  { p_cycle,      26, ALL, false },  /*  4 Ampelzyklus, 2 Durchlaeufe */
  { p_blink,      10, ALL, false },  /*  5 Gelb blinken */
  { p_arrow,      15, ONE, false },  /*  6 Laufpfeil */
  { p_cross,       8, ONE, false },  /*  7 Rotes X */
  { p_rainbow,    25, ONE, false },  /*  8 Regenbogen */
  { p_wheel,      25, ONE, false },  /*  9 Regenbogenrad */
  { p_rings,      25, ONE, false },  /* 10 Farbringe */
  { p_breathe,    25, ONE, false },  /* 11 Atmen */
  { p_comet,      25, ONE, false },  /* 12 Komet */
  { p_propeller,  25, ONE, false },  /* 13 Propeller */
  { p_scanner,    20, ONE, false },  /* 14 Scanner */
  { p_fill,       23, ONE, false },  /* 15 Fuellen */
  { p_sparkle,    25, ONE, false },  /* 16 Funkeln */
  { p_fire,       25, ONE, false },  /* 17 Feuer */
  { p_plasma,     25, ONE, false },  /* 18 Plasma */
  { p_heart,      20, ONE, false },  /* 19 Herzschlag */
  { p_dice,       20, ONE, false },  /* 20 Wuerfel */
  { p_snow,        0, ALL, false },  /* 21 Schneefall */
  { p_wild,       25, ALL, RAW },  /* 22 Wilde Ampel */
  { p_modules,    20, ALL, RAW },  /* 23 Module an/aus */
  { p_wipe,       25, ALL, RAW },  /* 24 Farbwisch */
  { p_rows,       20, ALL, RAW },  /* 25 Bunte Reihen */
  { p_jump_rings, 20, ALL, RAW },  /* 26 Springende Ringe */
  { m_vu,          0, ALL, false },  /* 27 VU-Meter */
  { m_disc,        0, ONE, false },  /* 28 Pegelscheibe */
  { m_beat_color,  0, ONE, false },  /* 29 Farbwechsel im Takt */
  { m_bands,       0, ONE, false },  /* 30 Bass/Hoehen */
  { m_waves,       0, ONE, false },  /* 31 Wellen im Takt */
};
#define COUNT       ((uint8_t)(sizeof(patterns) / sizeof(patterns[0])))
#define FIRST_MUSIC 26

static uint8_t current;
static uint8_t other = FIRST_MUSIC;   /* gemerktes Muster der anderen Gruppe */
static bool shuffle = true;           /* Zufallsmodus, auch nach dem Einschalten */
static bool other_shuffle;
static uint32_t played;               /* Bit je Muster: in dieser Runde gezeigt */
static uint32_t frame;

static void start(uint8_t n)
{
  current = n;
  frame = 0;
  memset(val, 0, sizeof(val));
  memset(hue, 0, sizeof(hue));
}

/* Jedes Muster kommt einmal dran, bevor sich eines wiederholt */
static void shuffle_next(void)
{
  uint8_t n, left = 0;

  for (uint8_t i = 0; i < FIRST_MUSIC; i++)
    if (patterns[i].seconds && !(played & (1UL << i))) left++;
  if (left == 0) {
    played = 1UL << current;          /* nicht zweimal hintereinander */
  }
  do n = rnd(FIRST_MUSIC);
  while (!patterns[n].seconds || (played & (1UL << n)));
  played |= 1UL << n;
  start(n);
}

void patterns_init(uint32_t seed, uint8_t module_count)
{
  rng ^= seed;
  if (rng == 0) rng = 1;
  modules = module_count;
  shuffle_next();
}

void patterns_set_modules(uint8_t n)
{
  if (n == modules) return;
  modules = n;
  for (uint8_t i = 0; i < ALL_LEDS; i++) generate_ws_buffer(0, 0, 0, i);
  start(current);
}

uint8_t patterns_count(void)   { return COUNT; }
uint8_t patterns_current(void) { return current; }
bool patterns_is_shuffle(void) { return shuffle; }

void patterns_next(void)
{
  uint8_t n = (uint8_t)(current + 1);

  if (shuffle) {
    shuffle = false;
    start(0);
  } else if (n == FIRST_MUSIC) {
    shuffle = true;
    shuffle_next();
  } else {
    start(n == COUNT ? FIRST_MUSIC : n);
  }
}

void patterns_toggle_group(void)
{
  uint8_t n = other;
  bool s = other_shuffle;

  other = current;
  other_shuffle = shuffle;
  shuffle = s;
  start(n);
}

void patterns_render(const audio_t *audio, uint8_t brightness_percent)
{
  uint32_t sum = 0, scale = 256, ma, max_ma;
  uint8_t count = (uint8_t)(modules * N);

  snd = audio;
  rng += audio->level;                /* etwas echter Zufall vom Mikrofon */
  if (rng == 0) rng = 1;
  if (shuffle && frame >= (uint32_t)patterns[current].seconds * SEC) shuffle_next();

  memset(led, 0, sizeof(led));
  patterns[current].draw(frame++);
  if (!patterns[current].all)
    for (uint8_t m = 1; m < modules; m++) memcpy(led[m * N], led[0], sizeof(led[0]) * N);

  /* Gammakorrektur und Helligkeit */
  for (uint8_t i = 0; i < count; i++)
    for (uint8_t c = 0; c < 3; c++) {
      uint32_t v = led[i][c];
      if (!patterns[current].raw) v = v * v * brightness_percent / 25500;
      led[i][c] = (uint8_t)v;
      sum += v;
    }

  /* Strombegrenzung: ca. 20 mA je Farbkanal bei Vollaussteuerung */
  ma = sum * 20 / 255;
  max_ma = (uint32_t)LED_MAX_MA * modules;
  if (max_ma > LED_MAX_MA_TOTAL) max_ma = LED_MAX_MA_TOTAL;
  if (ma > max_ma) scale = 256 * max_ma / ma;

  for (uint8_t i = 0; i < count; i++)
    generate_ws_buffer((uint8_t)(led[i][0] * scale / 256),
                       (uint8_t)(led[i][1] * scale / 256),
                       (uint8_t)(led[i][2] * scale / 256), chain_pos(i));
  send_ws2812b();
}
