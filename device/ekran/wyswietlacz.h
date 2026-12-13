#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "config.h"
#include "dane.h"

static constexpr int W = EKRAN_W;
static constexpr int H = EKRAN_H;

extern Adafruit_ST7735 tft;
extern GFXcanvas16 *klatkaA;
extern GFXcanvas16 *klatkaB;

extern const GFXfont *FONT_ZEGAR;
extern const GFXfont *FONT_DUZY;
extern const GFXfont *FONT_SREDNI;
extern const GFXfont *FONT_MALY;

extern uint8_t SINUS[256];

bool wyswietlaczStart();
void wyswietlaczPokaz(GFXcanvas16 *c);
void przesun(GFXcanvas16 *a, GFXcanvas16 *b, int przesuniecie);

void podswietlenieNatychmiast(int procent);
void podswietlenieUstaw(int procent);
void podswietlenieAktualizuj();


static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
uint16_t mieszaj565(uint16_t a, uint16_t b, uint8_t t);
static inline uint8_t lerp8(uint8_t a, uint8_t b, uint8_t t) {
  return a + (((int)b - (int)a) * t) / 255;
}
void przyciemnij(GFXcanvas16 *c, int y0, int y1);
void gradientPionowy(GFXcanvas16 *c, const uint8_t gora[3], const uint8_t dol[3]);
void rysujGwiazdy(GFXcanvas16 *c, uint32_t t, uint8_t sila, int yMax);

// --- tekst ---
int16_t szerokosc(const GFXfont *f, const char *s);
int16_t tekst(GFXcanvas16 *c, const GFXfont *f, const char *s, int16_t x, int16_t y,
              uint16_t kolor, int32_t cien = -1);
void tekstSrodek(GFXcanvas16 *c, const GFXfont *f, const char *s, int16_t y,
                 uint16_t kolor, int32_t cien = -1);
void stopien(GFXcanvas16 *c, int16_t x, int16_t y, int16_t r, uint16_t kolor, int32_t cien = -1);

void rysujStatus(GFXcanvas16 *c, const Dane &d, uint32_t teraz);

void ekranStartowy(const char *linia1, const char *linia2);
void ekranMenu(int pozostaloS);
void ekranKomunikat(const char *linia1, const char *linia2);
