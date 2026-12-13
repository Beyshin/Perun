#include "wyswietlacz.h"
#include <SPI.h>
#include <math.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

Adafruit_ST7735 tft = Adafruit_ST7735(&SPI, TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 *klatkaA = nullptr;
GFXcanvas16 *klatkaB = nullptr;

const GFXfont *FONT_ZEGAR  = &FreeSansBold24pt7b;
const GFXfont *FONT_DUZY   = &FreeSansBold18pt7b;
const GFXfont *FONT_SREDNI = &FreeSansBold12pt7b;
const GFXfont *FONT_MALY   = &FreeSans9pt7b;

uint8_t SINUS[256];

//  Podswietlenie (PWM)

static float jasnoscAktualna = 0;
static int   jasnoscCel = 0;
static int   ostatnieWypelnienie = -1;

static void pwmZapisz(int wypelnienie) {
  if (wypelnienie == ostatnieWypelnienie) return;
  ostatnieWypelnienie = wypelnienie;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_PODSWIETLENIE, wypelnienie);
#else
  ledcWrite(0, wypelnienie);
#endif
}

static int procentNaPwm(float p) {
  if (p <= 0.05f) return 0;
  int v = (int)(255.0f * powf(p / 100.0f, 2.2f) + 0.5f);
  return constrain(v, 1, 255);
}

void podswietlenieNatychmiast(int procent) {
  jasnoscCel = constrain(procent, 0, 100);
  jasnoscAktualna = jasnoscCel;
  pwmZapisz(procentNaPwm(jasnoscAktualna));
}

void podswietlenieUstaw(int procent) {
  jasnoscCel = constrain(procent, 0, 100);
}

void podswietlenieAktualizuj() {
  jasnoscAktualna += (jasnoscCel - jasnoscAktualna) * 0.08f;
  if (fabsf(jasnoscCel - jasnoscAktualna) < 0.2f) jasnoscAktualna = jasnoscCel;
  pwmZapisz(procentNaPwm(jasnoscAktualna));
}


bool wyswietlaczStart() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_PODSWIETLENIE, 5000, 8);
#else
  ledcSetup(0, 5000, 8);
  ledcAttachPin(PIN_PODSWIETLENIE, 0);
#endif
  pwmZapisz(0);

  SPI.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);
  tft.initR(INITR_BLACKTAB);
  tft.setSPISpeed(TFT_SPI_HZ);
  tft.setRotation(1);   // poziomo 160x128
  tft.fillScreen(ST77XX_BLACK);

  for (int i = 0; i < 256; i++) {
    SINUS[i] = (uint8_t)(127.5f + 127.5f * sinf(i * 2.0f * PI / 256.0f));
  }

  klatkaA = new GFXcanvas16(W, H);
  klatkaB = new GFXcanvas16(W, H);
  return klatkaA->getBuffer() && klatkaB->getBuffer();
}

void wyswietlaczPokaz(GFXcanvas16 *c) {
  tft.drawRGBBitmap(0, 0, c->getBuffer(), W, H);
}

void przesun(GFXcanvas16 *a, GFXcanvas16 *b, int p) {
  if (p <= 0) return;
  if (p > W) p = W;
  uint16_t *pa = a->getBuffer();
  uint16_t *pb = b->getBuffer();
  for (int y = 0; y < H; y++) {
    uint16_t *ra = pa + y * W;
    uint16_t *rb = pb + y * W;
    memmove(ra, ra + p, (W - p) * 2);
    memcpy(ra + W - p, rb, p * 2);
  }
}

uint16_t mieszaj565(uint16_t a, uint16_t b, uint8_t t) {
  int ra = (a >> 11) & 31, ga = (a >> 5) & 63, ba = a & 31;
  int rb = (b >> 11) & 31, gb = (b >> 5) & 63, bb = b & 31;
  int r = ra + ((rb - ra) * t) / 255;
  int g = ga + ((gb - ga) * t) / 255;
  int bl = ba + ((bb - ba) * t) / 255;
  return (r << 11) | (g << 5) | bl;
}

void przyciemnij(GFXcanvas16 *c, int y0, int y1) {
  y0 = max(y0, 0); y1 = min(y1, H - 1);
  uint16_t *p = c->getBuffer() + y0 * W;
  uint16_t *k = c->getBuffer() + (y1 + 1) * W;
  while (p < k) { *p = (*p >> 1) & 0x7BEF; p++; }
}

void gradientPionowy(GFXcanvas16 *c, const uint8_t g[3], const uint8_t d[3]) {
  uint16_t *p = c->getBuffer();
  for (int y = 0; y < H; y++) {
    uint8_t t = y * 255 / (H - 1);
    uint16_t kol = rgb565(lerp8(g[0], d[0], t), lerp8(g[1], d[1], t), lerp8(g[2], d[2], t));
    for (int x = 0; x < W; x++) *p++ = kol;
  }
}

void rysujGwiazdy(GFXcanvas16 *c, uint32_t t, uint8_t sila, int yMax) {
  if (sila == 0) return;
  for (int i = 0; i < 45; i++) {
    int x = (i * 97 + 13) % W;
    int y = (i * 57 + 7) % yMax;
    uint8_t mig = SINUS[(uint8_t)(t / (18 + (i % 7) * 5) + i * 37)];
    int b = (40 + mig * 215 / 255) * sila / 255;
    uint16_t kol = rgb565(b, b, min(255, b + 20));
    c->drawPixel(x, y, kol);
    if (i % 9 == 0) {   // kilka wiekszych gwiazdek w ksztalcie plusa
      uint16_t slabszy = rgb565(b / 2, b / 2, b / 2 + 10);
      c->drawPixel(x - 1, y, slabszy); c->drawPixel(x + 1, y, slabszy);
      c->drawPixel(x, y - 1, slabszy); c->drawPixel(x, y + 1, slabszy);
    }
  }
}

int16_t szerokosc(const GFXfont *f, const char *s) {
  int16_t w = 0;
  for (; *s; s++) {
    uint8_t ch = *s;
    if (ch < f->first || ch > f->last) continue;
    w += f->glyph[ch - f->first].xAdvance;
  }
  return w;
}

int16_t tekst(GFXcanvas16 *c, const GFXfont *f, const char *s, int16_t x, int16_t y,
              uint16_t kolor, int32_t cien) {
  c->setFont(f);
  c->setTextSize(1);
  c->setTextWrap(false);
  if (cien >= 0) {
    c->setTextColor((uint16_t)cien);
    c->setCursor(x + 1, y + 1);
    c->print(s);
  }
  c->setTextColor(kolor);
  c->setCursor(x, y);
  c->print(s);
  return x + szerokosc(f, s);
}

void tekstSrodek(GFXcanvas16 *c, const GFXfont *f, const char *s, int16_t y,
                 uint16_t kolor, int32_t cien) {
  tekst(c, f, s, (W - szerokosc(f, s)) / 2, y, kolor, cien);
}

void stopien(GFXcanvas16 *c, int16_t x, int16_t y, int16_t r, uint16_t kolor, int32_t cien) {
  if (cien >= 0) {
    c->drawCircle(x + 1, y + 1, r, (uint16_t)cien);
    c->drawCircle(x + 1, y + 1, r - 1, (uint16_t)cien);
  }
  c->drawCircle(x, y, r, kolor);
  c->drawCircle(x, y, r - 1, kolor);
}

static void tekstMalySrodek(GFXcanvas16 *c, const char *s, int16_t y, uint16_t kolor) {
  c->setFont(nullptr);
  c->setTextSize(1);
  c->setTextColor(kolor);
  c->setCursor((W - (int)strlen(s) * 6) / 2, y);
  c->print(s);
}

void rysujStatus(GFXcanvas16 *c, const Dane &d, uint32_t teraz) {
  uint16_t kol;
  if (!d.wifi || !d.mqtt)           kol = rgb565(255, 40, 40);
  else if (!tempAktualna(d, teraz)) kol = rgb565(255, 200, 0);
  else                              kol = rgb565(40, 220, 60);
  c->fillCircle(W - 6, 5, 3, 0x0000);
  c->fillCircle(W - 6, 5, 2, kol);
}

static const uint8_t TLO_GORA[3] = {8, 14, 40};
static const uint8_t TLO_DOL[3]  = {0, 0, 0};

static void piorun(GFXcanvas16 *c, int x, int y, uint16_t kol) {
  c->fillTriangle(x + 9, y, x, y + 14, x + 8, y + 14, kol);
  c->fillTriangle(x + 5, y + 11, x + 13, y + 11, x + 3, y + 26, kol);
}

void ekranStartowy(const char *linia1, const char *linia2) {
  GFXcanvas16 *c = klatkaA;
  gradientPionowy(c, TLO_GORA, TLO_DOL);

  const uint16_t zloty = rgb565(255, 200, 60);
  int wTytul = szerokosc(FONT_DUZY, "PERUN");
  int x0 = (W - (wTytul + 19)) / 2;
  piorun(c, x0, 14, zloty);
  tekst(c, FONT_DUZY, "PERUN", x0 + 19, 40, rgb565(255, 255, 255));
  tekstSrodek(c, FONT_MALY, "ekran", 58, rgb565(150, 170, 220));

  if (linia1) tekstMalySrodek(c, linia1, 76, rgb565(255, 255, 255));
  if (linia2) tekstMalySrodek(c, linia2, 90, rgb565(90, 210, 255));
  tekstMalySrodek(c, "BOOT = ustawienia", 114, rgb565(110, 110, 130));

  wyswietlaczPokaz(c);
}

void ekranMenu(int pozostaloS) {
  GFXcanvas16 *c = klatkaA;
  gradientPionowy(c, TLO_GORA, TLO_DOL);
  const uint16_t bialy = rgb565(255, 255, 255);
  const uint16_t cyjan = rgb565(90, 210, 255);

  tekstSrodek(c, FONT_SREDNI, "USTAWIENIA", 20, rgb565(255, 200, 60));
  tekstMalySrodek(c, "1. Polacz sie z WiFi:", 32, bialy);
  tekstMalySrodek(c, NAZWA_SIECI_AP, 44, cyjan);
  tekstMalySrodek(c, "haslo: " HASLO_SIECI_AP, 54, cyjan);
  tekstMalySrodek(c, "2. Otworz w przegladarce:", 70, bialy);
  tekstMalySrodek(c, "http://10.0.0.1", 82, cyjan);

  char buf[32];
  snprintf(buf, sizeof(buf), "Zamkniecie za %d s", max(pozostaloS, 0));
  tekstMalySrodek(c, buf, 106, rgb565(110, 110, 130));

  wyswietlaczPokaz(c);
}

void ekranKomunikat(const char *linia1, const char *linia2) {
  GFXcanvas16 *c = klatkaA;
  gradientPionowy(c, TLO_GORA, TLO_DOL);
  if (linia1) tekstSrodek(c, FONT_SREDNI, linia1, 60, rgb565(255, 255, 255));
  if (linia2) tekstMalySrodek(c, linia2, 80, rgb565(90, 210, 255));
  wyswietlaczPokaz(c);
}
