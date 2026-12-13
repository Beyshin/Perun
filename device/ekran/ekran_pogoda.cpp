#include "ekrany.h"
#include <math.h>

enum Scena { SC_ZIMNO, SC_UMIARKOWANIE, SC_GORACO, SC_NIEZNANA };

static const uint8_t NIEBO[4][2][2][3] = {
  {{{110, 130, 165}, {205, 212, 228}}, {{8, 12, 30},  {35, 45, 75}}},    // zimno
  {{{55, 135, 230},  {170, 215, 250}}, {{8, 12, 40},  {30, 40, 90}}},    // umiarkowanie
  {{{60, 140, 240},  {255, 215, 140}}, {{20, 10, 50}, {80, 35, 75}}},    // goraco
  {{{95, 105, 120},  {160, 165, 178}}, {{15, 18, 28}, {45, 50, 62}}},    // brak danych
};

static const uint8_t *nieboGora, *nieboDol;

static uint16_t kolorNieba(int y) {
  uint8_t t = constrain(y, 0, H - 1) * 255 / (H - 1);
  return rgb565(lerp8(nieboGora[0], nieboDol[0], t), lerp8(nieboGora[1], nieboDol[1], t),
                lerp8(nieboGora[2], nieboDol[2], t));
}

//  Slonce
static void slonce(GFXcanvas16 *c, int cx, int cy, int r, uint32_t t, float puls) {
  float p = 1.0f + puls * sinf(t * 0.003f);
  uint16_t tlo = kolorNieba(cy);
  uint16_t poswiata = rgb565(255, 240, 150);

  c->fillCircle(cx, cy, (int)(r * 1.9f * p), mieszaj565(tlo, poswiata, 45));
  c->fillCircle(cx, cy, (int)(r * 1.45f * p), mieszaj565(tlo, poswiata, 100));

  // obracajace sie promienie
  uint16_t kolPromienia = rgb565(255, 210, 60);
  float kat0 = t * 0.0004f;
  for (int i = 0; i < 12; i++) {
    float a = kat0 + i * (PI / 6);
    float r1 = r + 4;
    float r2 = r + 9 + ((i % 2) ? 0 : 5) * p;
    float ca = cosf(a), sa = sinf(a);
    int x1 = cx + (int)(ca * r1), y1 = cy + (int)(sa * r1);
    int x2 = cx + (int)(ca * r2), y2 = cy + (int)(sa * r2);
    c->drawLine(x1, y1, x2, y2, kolPromienia);
    c->drawLine(x1 + 1, y1, x2 + 1, y2, kolPromienia);
  }

  c->fillCircle(cx, cy, r, rgb565(255, 220, 60));
  c->fillCircle(cx - r / 4, cy - r / 4, r * 2 / 3, rgb565(255, 235, 110));
  c->fillCircle(cx - r / 3, cy - r / 3, r / 3, rgb565(255, 248, 190));
}

//  Ksiezyc (sierp)
static void ksiezyc(GFXcanvas16 *c, int cx, int cy, int r, uint32_t t) {
  uint16_t tlo = kolorNieba(cy);
  uint8_t puls = 30 + SINUS[(uint8_t)(t / 40)] / 12;
  c->fillCircle(cx, cy, r + 6, mieszaj565(tlo, rgb565(200, 200, 170), puls));
  c->fillCircle(cx, cy, r + 2, mieszaj565(tlo, rgb565(200, 200, 170), puls + 20));

  uint16_t jasny = rgb565(245, 240, 205);
  uint16_t ciemny = mieszaj565(tlo, rgb565(90, 95, 110), 160);
  int ox = r * 55 / 100, oy = -r / 4;
  for (int y = -r; y <= r; y++)
    for (int x = -r; x <= r; x++) {
      if (x * x + y * y > r * r) continue;
      bool cien = (x - ox) * (x - ox) + (y - oy) * (y - oy) <= r * r;
      c->drawPixel(cx + x, cy + y, cien ? ciemny : jasny);
    }
  // kratery na jasnej czesci
  uint16_t krater = rgb565(215, 210, 180);
  c->fillCircle(cx - r / 2, cy + r / 4, r / 6 + 1, krater);
  c->fillCircle(cx - r / 4, cy - r / 2, r / 8 + 1, krater);
}

//  Chmury
static void chmura(GFXcanvas16 *c, int x, int y, float s, uint16_t gora, uint16_t dol) {
  for (int warstwa = 0; warstwa < 2; warstwa++) {
    uint16_t k = warstwa ? gora : dol;
    int o = warstwa ? 0 : 2;   // dolna warstwa przesunieta = cien
    c->fillCircle(x - (int)(13 * s), y + (int)(3 * s) + o, (int)(8 * s), k);
    c->fillCircle(x, y - (int)(2 * s) + o, (int)(12 * s), k);
    c->fillCircle(x + (int)(13 * s), y + (int)(2 * s) + o, (int)(9 * s), k);
    c->fillRoundRect(x - (int)(20 * s), y + o, (int)(42 * s), (int)(12 * s), (int)(6 * s), k);
  }
}

struct Chmura { float x; int y; float s; float v; };   // v w px/s
static Chmura chmury[3] = {
  {10, 30, 1.0f, 6}, {95, 54, 0.7f, 4}, {150, 18, 0.85f, 5}
};

static void ruszChmury(uint32_t dt) {
  for (auto &ch : chmury) {
    ch.x += ch.v * dt / 1000.0f;
    if (ch.x - 25 * ch.s > W) ch.x = -25 * ch.s;
  }
}

static void rysujChmury(GFXcanvas16 *c, uint16_t gora, uint16_t dol, int ile) {
  for (int i = 0; i < ile; i++)
    chmura(c, (int)chmury[i].x, chmury[i].y, chmury[i].s, gora, dol);
}

//  Snieg
#define LICZBA_PLATKOW 70
struct Platek { float x, y, v, faza; uint8_t r; };
static Platek platki[LICZBA_PLATKOW];
static bool platkiGotowe = false;

static void ruszSnieg(uint32_t t, uint32_t dt) {
  if (!platkiGotowe) {
    for (auto &p : platki) {
      p.x = random(0, W); p.y = random(0, H);
      p.r = random(0, 3) == 0 ? 2 : 1;
      p.v = (p.r == 2 ? 0.03f : 0.018f) + random(0, 100) / 10000.0f;
      p.faza = random(0, 628) / 100.0f;
    }
    platkiGotowe = true;
  }
  for (auto &p : platki) {
    p.y += p.v * dt;
    p.x += sinf(t * 0.0015f + p.faza) * 0.012f * dt;
    if (p.y > H + 2) { p.y = -2; p.x = random(0, W); }
    if (p.x < -2) p.x += W + 4;
    if (p.x > W + 2) p.x -= W + 4;
  }
}

static void rysujSnieg(GFXcanvas16 *c, uint16_t kol) {
  for (auto &p : platki) {
    if (p.r == 2) c->fillCircle((int)p.x, (int)p.y, 1, kol);
    else          c->drawPixel((int)p.x, (int)p.y, kol);
  }
}

//  Kropla (ikona wilgotnosci)
static void kropla(GFXcanvas16 *c, int cx, int cy, uint16_t kol) {
  c->fillCircle(cx, cy + 3, 4, kol);
  c->fillTriangle(cx - 4, cy + 2, cx + 4, cy + 2, cx, cy - 6, kol);
}

void rysujPogode(GFXcanvas16 *c, const Dane &d, uint32_t teraz) {
  static uint32_t poprzednio = 0;
  uint32_t dt = teraz - poprzednio;
  if (dt > 100) dt = 100;
  poprzednio = teraz;

  uint32_t sek = 0;
  bool maCzas = sekundaDoby(d, teraz, sek);
  bool noc = maCzas && czyNoc(sek);

  // animacja wedlug ostatniej znanej temperatury
  Scena sc = SC_NIEZNANA;
  if (d.maTemp) {
    if (d.temperatura < PROG_ZIMNO)        sc = SC_ZIMNO;
    else if (d.temperatura < PROG_GORACO)  sc = SC_UMIARKOWANIE;
    else                                   sc = SC_GORACO;
  }

  nieboGora = NIEBO[sc][noc][0];
  nieboDol  = NIEBO[sc][noc][1];
  gradientPionowy(c, nieboGora, nieboDol);

  ruszChmury(dt);

  switch (sc) {
    case SC_ZIMNO:
      ruszSnieg(teraz, dt);
      if (noc) {
        ksiezyc(c, 124, 28, 10, teraz);
        rysujChmury(c, rgb565(60, 62, 82), rgb565(40, 42, 58), 2);
        rysujSnieg(c, rgb565(200, 210, 235));
      } else {
        rysujChmury(c, rgb565(195, 200, 212), rgb565(150, 156, 172), 3);
        rysujSnieg(c, rgb565(255, 255, 255));
      }
      break;

    case SC_UMIARKOWANIE:
      if (noc) {
        rysujGwiazdy(c, teraz, 255, 85);
        ksiezyc(c, 112, 34, 13, teraz);
        rysujChmury(c, rgb565(70, 75, 100), rgb565(45, 50, 70), 3);
      } else {
        slonce(c, 112, 36, 14, teraz, 0.05f);
        rysujChmury(c, rgb565(250, 250, 255), rgb565(200, 210, 228), 3);
      }
      break;

    case SC_GORACO:
      if (noc) {
        rysujGwiazdy(c, teraz, 255, 85);
        ksiezyc(c, 80, 42, 18, teraz);
      } else {
        slonce(c, 80, 44, 20, teraz, 0.12f);
      }
      break;

    case SC_NIEZNANA:
      if (noc) rysujChmury(c, rgb565(60, 64, 78), rgb565(40, 44, 55), 3);
      else     rysujChmury(c, rgb565(205, 208, 215), rgb565(160, 164, 175), 3);
      break;
  }

  // --- panel z danymi ---
  const int yPanel = 88;
  przyciemnij(c, yPanel, H - 1);
  const uint16_t bialy = rgb565(255, 255, 255);
  const int32_t cien = 0x0000;

  // temperatura
  char tStr[10];
  if (tempAktualna(d, teraz)) {
    if (d.temperatura <= -10) snprintf(tStr, sizeof(tStr), "%ld", lroundf(d.temperatura));
    else                      snprintf(tStr, sizeof(tStr), "%.1f", d.temperatura);
  } else {
    strcpy(tStr, "??");
  }
  int x = tekst(c, FONT_DUZY, tStr, 6, 121, bialy, cien);
  stopien(c, x + 4, 101, 3, bialy, cien);

  // wilgotnosc
  char wStr[8];
  if (wilgAktualna(d, teraz)) snprintf(wStr, sizeof(wStr), "%d%%", (int)lroundf(d.wilgotnosc));
  else                        strcpy(wStr, "??%");
  int wW = szerokosc(FONT_SREDNI, wStr);
  int xW = W - 5 - wW;
  tekst(c, FONT_SREDNI, wStr, xW, 117, bialy, cien);
  kropla(c, xW - 9, 106, rgb565(110, 190, 255));

  // mala godzina w rogu
  char godz[6];
  if (maCzas) snprintf(godz, sizeof(godz), "%02lu:%02lu",
                       (unsigned long)(sek / 3600), (unsigned long)((sek / 60) % 60));
  else        strcpy(godz, "--:--");
  tekst(c, FONT_MALY, godz, 5, 16, bialy, cien);
}
