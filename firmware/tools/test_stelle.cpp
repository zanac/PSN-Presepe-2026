// Star engine of PSN-Presepe.ino (random stars and [COSTELLAZIONI]) on the PC.
//   cfgblock.h = the CONFIG BEGIN/END block
//   stelle.inc = from "struct StatoStelle {" to riempiCatena (generaCieloStellato, mostraStelle, ...)
// Checks: constellation stars never among the random ones, fewer random stars when few are
// free, level outside the cycle (star level) and in it (accendi / spegni, also past the end
// of the cycle), luminosity and colour, modes insieme / una_alla_volta / scintilla.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "cfgblock.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)


static unsigned long orologio = 0;
unsigned long millis() { return orologio; }
unsigned long micros() { return orologio * 1000UL; }
long random(long a) { return a > 0 ? std::rand() % a : 0; }
long random(long a, long b) { return b > a ? a + std::rand() % (b - a) : a; }
template <class T> T constrain(T v, T a, T b) { return v < a ? a : v > b ? b : v; }
bool lnkQuiet() { return false; }
struct Adafruit_NeoPixel {
  uint32_t px[200] = {};
  void clear() { std::memset(px, 0, sizeof px); }
  void setPixelColor(uint16_t i, uint32_t c) { if (i < 200) px[i] = c; }
  void show() {}
  static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) { return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b; }
} stelle01, stelle02;
Adafruit_NeoPixel *const catena[2] = { &stelle01, &stelle02 };
enum Fase { GIORNO, TRAMONTO, CREPUSCOLO, NOTTE, ALBA };
void stelleFlush();
#include "stelle.inc"

static int accese(const Adafruit_NeoPixel &n, int numero) { int k = 0; for (int i = 0; i < numero; i++) if (n.px[i]) k++; return k; }

static uint32_t grigio(int v) { return Adafruit_NeoPixel::Color(v, v, v); }
static int rosso(uint32_t c) { return (int)(c >> 16) & 255; }

int main() {
  cfgDefault(cfg);
  cfgParseBuffer(cfg,
    "[STELLE_01]\nnumero = 50\nattive = 20\ncolore = 100,100,100\nlivello_notte = 200\n"
    "[STELLE_02]\nnumero = 10\nattive = 8\ncolore = 100,50,0\n"
    "[COSTELLAZIONE]\nstelle = 01:1-5, 02:1\nluminosita = 100\n"
    "[COSTELLAZIONE]\nstelle = 01:50, 02:2-4\nluminosita = 40\n");
  CHECK(cfg.errori == 0 && cfg.numCostellazioni == 2);

  for (int notte = 0; notte < 200; notte++) {          // many random skies: never a constellation star
    generaTuttiICieli();
    CHECK(statoStelle[0].liberi == 44 && statoStelle[1].liberi == 6);
    for (int k = 0; k < 2; k++)
      for (int p = 0; p < statoStelle[k].liberi; p++) CHECK(!cfgCost(cfg, k, statoStelle[k].ordine[p]));
  }

  // outside the cycle (posStelle < 0): follow the star level; full night = livello_notte
  orologio = 0;
  mostraStelle(0, 200 / 255.0f);
  for (int i = 0; i < 5; i++) CHECK(stelle01.px[i] == grigio(100));
  CHECK(stelle01.px[49] == grigio(40));
  CHECK(accese(stelle01, 50) <= 6 + 20 && accese(stelle01, 50) >= 6);   // random ones may be dark while twinkling
  mostraStelle(1, 235 / 255.0f);
  CHECK(stelle02.px[0] == Adafruit_NeoPixel::Color(100, 50, 0) && stelle02.px[1] == Adafruit_NeoPixel::Color(40, 20, 0));
  CHECK(accese(stelle02, 10) <= 4 + 6);                // 8 "attive" but only 6 free stars
  mostraStelle(0, 100 / 255.0f);
  for (int i = 0; i < 5; i++) CHECK(stelle01.px[i] == grigio(50));
  mostraStelle(0, 0.0f); mostraStelle(1, 0.0f);
  CHECK(accese(stelle01, 50) == 0 && accese(stelle02, 10) == 0);

  // in the cycle: default times = up during the whole dusk, down during the whole dawn
  const float CR = cfg.pCrepuscolo, NO = cfg.pNotte, AL = cfg.pAlba;
  posStelle = (CR + NO) / 2; mostraStelle(0, 0.0f);          // level of the random stars does not matter
  CHECK(stelle01.px[0] == grigio(50) && stelle01.px[49] == grigio(20));
  posStelle = (NO + AL) / 2; mostraStelle(0, 0.0f);
  CHECK(stelle01.px[0] == grigio(100));
  posStelle = 99.99f; mostraStelle(0, 0.0f); CHECK(rosso(stelle01.px[0]) <= 1);
  posStelle = 10.0f;  mostraStelle(0, 0.0f); CHECK(stelle01.px[0] == 0);

  // own times, colour, modes
  cfgDefault(cfg);
  cfgParseBuffer(cfg,
    "[STELLE_01]\nnumero = 20\nattive = 0\ncolore = 100,100,100\n"
    "[STELLE_02]\nnumero = 20\nattive = 0\ncolore = 100,100,100\n"
    "[COSTELLAZIONE]\nstelle = 01:1-2, 02:1-2\nluminosita = 200\nmodo = una_alla_volta\n"
    "accendi = CREPUSCOLO 0 - CREPUSCOLO 100\nspegni = ALBA 0 - ALBA 100\n"
    "[COSTELLAZIONE]\nstelle = 01:10\nluminosita = 100\ncolore = 100,0,50\n"
    "accendi = NOTTE 50 - NOTTE 50\nspegni = GIORNO 10 - GIORNO 20\n"         // goes past the end of the cycle
    "[COSTELLAZIONE]\nstelle = 01:12\nluminosita = 200\nmodo = scintilla\n"
    "accendi = TRAMONTO 0 - TRAMONTO 0\nspegni = ALBA 100 - ALBA 100\n");
  CHECK(cfg.errori == 0 && cfg.numCostellazioni == 3 && cfg.cost[0].n == 4 && cfg.cost[0].n0 == 2);
  generaTuttiICieli();
  auto pos = [](int f, float pct) { return cfgPosizione(cfg, (uint8_t)f, pct); };
  // one at a time: 4 stars, at a quarter of the way up only the first is (almost) on
  posStelle = pos(CFG_CREPUSCOLO, 30); mostraStelle(0, 0.0f); mostraStelle(1, 0.0f);
  { float t = 0.3f, m = t * t * (3 - 2 * t), v1 = m * 4;     // level 0.216 -> 0.864 of the first star
    CHECK(rosso(stelle01.px[0]) == (int)(200 * (v1 > 1 ? 1 : v1) + 0.5f) && stelle01.px[1] == 0 && stelle02.px[0] == 0); }
  posStelle = pos(CFG_CREPUSCOLO, 60); mostraStelle(0, 0.0f); mostraStelle(1, 0.0f);
  CHECK(stelle01.px[0] == grigio(200) && stelle01.px[1] == grigio(200) && rosso(stelle02.px[0]) > 0 && stelle02.px[1] == 0);
  posStelle = pos(CFG_NOTTE, 10); mostraStelle(0, 0.0f); mostraStelle(1, 0.0f);
  CHECK(stelle01.px[0] == grigio(200) && stelle02.px[1] == grigio(200));
  posStelle = pos(CFG_ALBA, 60); mostraStelle(0, 0.0f); mostraStelle(1, 0.0f);   // going down: the last ones go first
  CHECK(stelle01.px[0] == grigio(200) && stelle02.px[1] == 0);
  // own colour; from the middle of the night past the end of the cycle to 20 % of the day
  posStelle = pos(CFG_NOTTE, 40); mostraStelle(0, 0.0f); CHECK(stelle01.px[9] == 0);
  posStelle = pos(CFG_NOTTE, 60); mostraStelle(0, 0.0f); CHECK(stelle01.px[9] == Adafruit_NeoPixel::Color(100, 0, 50));
  posStelle = pos(CFG_GIORNO, 5);  mostraStelle(0, 0.0f); CHECK(stelle01.px[9] == Adafruit_NeoPixel::Color(100, 0, 50));
  posStelle = pos(CFG_GIORNO, 15); mostraStelle(0, 0.0f); CHECK(rosso(stelle01.px[9]) > 0 && rosso(stelle01.px[9]) < 100);
  posStelle = pos(CFG_GIORNO, 30); mostraStelle(0, 0.0f); CHECK(stelle01.px[9] == 0);
  // tremolio: never dark, between tremolio min and max % of the luminosity; "tutte" in step,
  // "sfalsato" each star on its own
  {
    PresepeConfig salva = cfg;
    cfgDefault(cfg);
    cfgParseBuffer(cfg,
      "[STELLE_01]\nnumero = 20\nattive = 0\ncolore = 100,100,100\n"
      "[COSTELLAZIONE]\nstelle = 01:1-3\nluminosita = 200\nmodo = tremolio_tutte\ntremolio = 70 - 100\nperiodo = 2000\n"
      "accendi = GIORNO 0 - GIORNO 0\nspegni = ALBA 99 - ALBA 100\n"
      "[COSTELLAZIONE]\nstelle = 01:5-8\nluminosita = 200\nmodo = tremolio_sfalsato\ntremolio = 70 - 100\n"
      "accendi = GIORNO 0 - GIORNO 0\nspegni = ALBA 99 - ALBA 100\n");
    CHECK(cfg.errori == 0 && cfg.cost[0].modo == COST_TREMOLIO_TUTTE && cfg.cost[0].trMin == 70 && cfg.cost[0].trMax == 100 &&
          cfg.cost[0].periodoMs == 2000 && cfg.cost[1].modo == COST_TREMOLIO_SFALSATO && cfg.cost[1].periodoMs == 3000);
    generaTuttiICieli();
    posStelle = pos(CFG_NOTTE, 50);
    int lo = 999, hi = -1, lo2 = 999, hi2 = -1; bool diverse = false, insieme = true;
    for (orologio = 0; orologio < 6000; orologio += 20) {
      mostraStelle(0, 0.0f);
      int a = rosso(stelle01.px[0]), b = rosso(stelle01.px[1]), c = rosso(stelle01.px[4]), d = rosso(stelle01.px[5]);
      lo = a < lo ? a : lo; hi = a > hi ? a : hi; lo2 = c < lo2 ? c : lo2; hi2 = c > hi2 ? c : hi2;
      insieme &= a == b; diverse |= c != d;
    }
    CHECK(lo >= 139 && lo <= 142 && hi == 200 && lo2 >= 139 && hi2 == 200);   // 70 % .. 100 % of 200, never off
    CHECK(insieme && diverse);
    posStelle = -1.0f;
    cfg = salva; generaTuttiICieli();
  }
  // twinkle: over 20 s the star goes full, dark and in between
  bool pieno = false, buio = false, mezzo = false;
  posStelle = pos(CFG_NOTTE, 50);
  for (orologio = 0; orologio < 20000; orologio += 100) {
    mostraStelle(0, 0.0f); int r = rosso(stelle01.px[11]);
    pieno |= r == 200; buio |= r == 0; mezzo |= r > 0 && r < 200;
  }
  CHECK(pieno && buio && mezzo);
  posStelle = -1.0f;

  // without constellations: as before, the random stars use all the pixels
  cfgDefault(cfg);
  generaTuttiICieli();
  CHECK(statoStelle[0].liberi == 50 && statoStelle[1].liberi == 50);

  // ---------------------------------------------------------------- STELLE_02 in modo luci
  {
    cfgDefault(cfg);
    cfgParseBuffer(cfg,
      "[STELLE_02]\nmodo = luci\nnumero = 200\nsfumatura = 1000\n"
      "[LUCE]\nnome = Casa pastore\npixel = 1-3, 150\ncolore = 200,100,50\n"
      "[LUCE]\nnome = Fuoco\npixel = 10\ncolore = 255,80,0\neffetto = fuoco\n"
      "[LUCE]\nnome = Sfuma\npixel = 20\ncolore = 0,0,200\neffetto = sfuma\nluminosita = 255\n"
      "[TRAMONTO]\nluce = casa PASTORE, ON, 20\nluce = Casa pastore, ON, 60, 0,255,0\n"
      "luce = Fuoco, ON, 10\nluce = Sfuma, ON, 50\n"
      "[NOTTE]\nluce = Casa pastore, OFF, 50\nluce = Sfuma, OFF, 50\n");
    CHECK(cfg.errori == 0 && cfg.stelle[1].luci && cfg.stelle[1].numero == 200);
    CHECK(cfg.numLuci == 3 && cfg.numEventiLuci == 6 && cfg.numColoriLuci == 1 && cfg.sfumaturaMs == 1000);
    CHECK(cfg.area2[0] == 1 && cfg.area2[2] == 1 && cfg.area2[3] == 0 && cfg.area2[149] == 1 && cfg.area2[9] == 2 && cfg.area2[19] == 3);
    generaTuttiICieli();                                   // STELLE_02 has no random stars: the map stays
    CHECK(cfg.area2[149] == 1 && statoStelle[1].liberi == 0);
    luciDurataMs = 60000UL;
    posStelle = pos(CFG_GIORNO, 50); mostraStelle(1, 0.0f);
    CHECK(accese(stelle02, 200) == 0);                     // nothing before the first event
    posStelle = pos(CFG_TRAMONTO, 30); mostraStelle(1, 0.0f);
    CHECK(stelle02.px[0] == Adafruit_NeoPixel::Color(200, 100, 50) && stelle02.px[149] == stelle02.px[0] && stelle02.px[3] == 0);
    posStelle = pos(CFG_TRAMONTO, 70); mostraStelle(1, 0.0f);
    CHECK(stelle02.px[1] == Adafruit_NeoPixel::Color(0, 255, 0));   // the later ON changed the colour
    posStelle = pos(CFG_NOTTE, 60); mostraStelle(1, 0.0f);
    CHECK(stelle02.px[0] == 0 && stelle02.px[149] == 0);
    // fire: 55..100 % of 255 and moving
    int mn = 999, mx = -1;
    posStelle = pos(CFG_TRAMONTO, 30);
    for (orologio = 0; orologio < 3000; orologio += 20) { mostraStelle(1, 0.0f); int r = rosso(stelle02.px[9]); if (r < mn) mn = r; if (r > mx) mx = r; }
    CHECK(mn >= 140 && mx <= 255 && mx - mn > 60);
    // fade: 1000 ms at 60 s per cycle = 1.667 % of the cycle; half way -> about half the blue
    float p0 = pos(CFG_TRAMONTO, 50);
    posStelle = p0 + 0.8333f; mostraStelle(1, 0.0f);
    int bl = (int)(stelle02.px[19] & 255);
    CHECK(bl > 90 && bl < 110);
    posStelle = p0 + 2.0f; mostraStelle(1, 0.0f);
    CHECK((stelle02.px[19] & 255) == 200);
    float p1 = pos(CFG_NOTTE, 50);                          // and fading out after OFF
    posStelle = p1 + 0.8333f; mostraStelle(1, 0.0f);
    bl = (int)(stelle02.px[19] & 255);
    CHECK(bl > 90 && bl < 110);
    // outside the cycle: every light at "livello" with its colour
    posStelle = -1.0f; mostraStelle(1, 0.5f);
    CHECK(stelle02.px[0] == Adafruit_NeoPixel::Color(100, 50, 25) && stelle02.px[3] == 0);
    // only sent when something changes
    posStelle = pos(CFG_TRAMONTO, 70); mostraStelle(1, 0.0f);
    statoStelle[1].inSospeso = false; mostraStelle(1, 0.0f);
    CHECK(!statoStelle[1].inSospeso);
    posStelle = -1.0f;
    // errors: unknown light, colour on OFF, pixel in two lights, too many pixels without "luci"
    cfgDefault(cfg);
    cfgParseBuffer(cfg,
      "[STELLE_02]\nnumero = 150\n"
      "[LUCE]\nnome = A\npixel = 1-5\n"
      "[LUCE]\nnome = A\npixel = 5\n"
      "[TRAMONTO]\nluce = B, ON, 10\nluce = A, OFF, 10, 1,2,3\nluce = A, ON, 10, 1,2\n");
    CHECK(cfg.errori == 6 && cfg.stelle[1].numero == 100 && !cfg.stelle[1].luci && cfg.area2[0] == 0);
  }

  // ---------------------------------------------------------------- correzione dell'orologio
  CHECK(overflowPersi(0, 0) == 0 && overflowPersi(255, 3) == 0);     // nothing or one overflow: none lost
  CHECK(overflowPersi(0, 6000) == 4);        // 200 px from tick 0: 1500 ticks = 5 overflows, 4 lost
  CHECK(overflowPersi(200, 6000) == 5);      // from tick 200: 1700 ticks = 6 overflows, 5 lost
  CHECK(overflowPersi(0, 1500) == 0 && overflowPersi(200, 1500) == 1);   // 50 px: 0 or 1 lost

  std::printf("star engine test: %d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
