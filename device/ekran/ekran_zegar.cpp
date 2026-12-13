#include "ekrany.h"
#include <math.h>

struct Motyw {
  uint8_t kolory[4][3];   // 4 kolory plazmy (zapetlone)
  uint8_t tekst[3];
  uint8_t cien[3];
  uint8_t gwiazdy;        // 0 = brak, 255 = pelne gwiazdy
  const char *napis;
};

enum { RANO, POLUDNIE, WIECZOR, NOC, GLEBOKA_NOC, LICZBA_MOTYWOW };

static const Motyw MOTYWY[LICZBA_MOTYWOW] = {
  // RANO: brzoskwinia, roz, blekit nieba
  {{{255, 170, 120}, {255, 125, 150}, {140, 185, 255}, {255, 205, 150}},
   {255, 255, 255}, {90, 40, 80}, 0, "Dzien dobry"},
  // POLUDNIE: jasnozolty i zielenie
  {{{245, 240, 120}, {175, 230, 90}, {125, 205, 110}, {225, 250, 160}},
   {20, 55, 15}, {255, 255, 215}, 0, "Milego dnia"},
  // WIECZOR: zachod slonca
  {{{255, 140, 40}, {225, 60, 50}, {140, 40, 110}, {255, 185, 80}},
   {255, 245, 225}, {50, 0, 30}, 0, "Dobry wieczor"},
  // NOC (21-23): ciemny granat
  {{{12, 22, 75}, {25, 45, 115}, {6, 12, 45}, {45, 65, 145}},
   {200, 220, 255}, {0, 0, 15}, 0, "Dobranoc"},
  // GLEBOKA NOC (23-6): czern i gwiazdy
  {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
   {150, 155, 195}, {0, 0, 0}, 255, "Spokojnej nocy"},
};

static const uint16_t POCZATKI[LICZBA_MOTYWOW] = {
  POCZATEK_RANO, POCZATEK_POLUDNIE, POCZATEK_WIECZOR, POCZATEK_NOC, POCZATEK_GLEBOKIEJ_NOCY
};

static void wybierzMotyw(float minuta, int &a, int &b, float &t) {
  int k = GLEBOKA_NOC;
  for (int i = 0; i < LICZBA_MOTYWOW; i++)
    if (minuta >= POCZATKI[i]) k = i;

  float koniec;
  if (k == GLEBOKA_NOC) koniec = POCZATKI[RANO] + (minuta >= POCZATKI[GLEBOKA_NOC] ? 1440 : 0);
  else                  koniec = POCZATKI[k + 1];

  float doKonca = koniec - minuta;
  a = k;
  b = (k + 1) % LICZBA_MOTYWOW;
  t = (doKonca < MIESZANIE_MOTYWOW_MIN) ? 1.0f - doKonca / MIESZANIE_MOTYWOW_MIN : 0.0f;
}

//  Tlo: tecza po przekatnej, od lewego dolnego do prawego gornego rogu.

#define TECZA_ZAKRES   1.4f     // ile z 4 kolorow motywu widac naraz (mniej = wieksze przyblizenie)
#define TECZA_OKRES_MS 60000    // w jakim czasie tecza przesunie sie o pelny cykl kolorow

static const int PRZEKATNA = W + H - 1;
static uint16_t teczaRzad[W + H - 1];

static void kolorPalety(const Motyw &M, float p, float rgb[3]) {
  int s = (int)p & 3;
  float f = p - floorf(p);
  for (int k = 0; k < 3; k++)
    rgb[k] = M.kolory[s][k] + (M.kolory[(s + 1) & 3][k] - M.kolory[s][k]) * f;
}

static void tecza(GFXcanvas16 *c, const Motyw &A, const Motyw &B, float t, uint32_t teraz) {
  float przes = (teraz % TECZA_OKRES_MS) * 4.0f / TECZA_OKRES_MS;
  for (int k = 0; k < PRZEKATNA; k++) {
    float p = przes + k * TECZA_ZAKRES / PRZEKATNA;
    p = fmodf(p, 4.0f);
    float ka[3], kb[3];
    kolorPalety(A, p, ka);
    kolorPalety(B, p, kb);
    teczaRzad[k] = rgb565((uint8_t)(ka[0] + (kb[0] - ka[0]) * t),
                          (uint8_t)(ka[1] + (kb[1] - ka[1]) * t),
                          (uint8_t)(ka[2] + (kb[2] - ka[2]) * t));
  }
  uint16_t *fb = c->getBuffer();
  for (int y = 0; y < H; y++) {
    memcpy(fb + y * W, teczaRzad + (H - 1 - y), W * 2);
  }
}

// Ramka
static void ramka(GFXcanvas16 *c, uint16_t kol, uint16_t cien) {
  const int m = 4, r = 9;
  c->drawRoundRect(m + 1, m + 1, W - 2 * m, H - 2 * m, r, cien);       // cien
  c->drawRoundRect(m, m, W - 2 * m, H - 2 * m, r, kol);                // gruba linia
  c->drawRoundRect(m - 1, m - 1, W - 2 * m + 2, H - 2 * m + 2, r + 1, kol);
  c->drawRoundRect(m + 3, m + 3, W - 2 * m - 6, H - 2 * m - 6, r - 3,  // cienka wewnatrz
                   mieszaj565(cien, kol, 120));
}

// Spadajaca gwiazda co kilka sekund
static void spadajacaGwiazda(GFXcanvas16 *c, uint32_t t, uint8_t sila) {
  if (sila < 128) return;
  const uint32_t OKRES = 7000, TRWA = 700;
  uint32_t faza = t % OKRES;
  if (faza >= TRWA) return;
  uint32_t nr = t / OKRES;
  float p = faza / (float)TRWA;
  int x0 = 15 + (nr * 53) % 90;
  int y0 = 5 + (nr * 31) % 30;
  int x = x0 + (int)(p * 60), y = y0 + (int)(p * 25);
  uint8_t b = (uint8_t)(255 * (1.0f - p));
  for (int i = 0; i < 4; i++) {
    uint8_t bi = b * (4 - i) / 4;
    c->drawLine(x - i * 4, y - (i * 4) * 25 / 60, x - (i + 1) * 4, y - ((i + 1) * 4) * 25 / 60,
                rgb565(bi, bi, bi));
  }
}

void rysujZegar(GFXcanvas16 *c, const Dane &d, uint32_t teraz) {
  uint32_t sek = 0;
  bool maCzas = sekundaDoby(d, teraz, sek);
  float minuta = maCzas ? sek / 60.0f : POCZATEK_POLUDNIE + 60;

  int a, b; float t;
  wybierzMotyw(minuta, a, b, t);
  const Motyw &A = MOTYWY[a], &B = MOTYWY[b];
  uint8_t t8 = (uint8_t)(t * 255);

  // --- tlo ---
  tecza(c, A, B, t, teraz);
  uint8_t gw = lerp8(A.gwiazdy, B.gwiazdy, t8);
  rysujGwiazdy(c, teraz, gw, H);
  spadajacaGwiazda(c, teraz, gw);

  uint16_t kTekst = rgb565(lerp8(A.tekst[0], B.tekst[0], t8), lerp8(A.tekst[1], B.tekst[1], t8),
                           lerp8(A.tekst[2], B.tekst[2], t8));
  uint16_t kCien  = rgb565(lerp8(A.cien[0], B.cien[0], t8), lerp8(A.cien[1], B.cien[1], t8),
                           lerp8(A.cien[2], B.cien[2], t8));

  ramka(c, kTekst, kCien);

  // --- powitanie ---
  tekstSrodek(c, FONT_MALY, (t < 0.5f ? A.napis : B.napis), 26, kTekst, kCien);

  // --- godzina (bez sekund) ---
  char hh[3], mm[3];
  if (maCzas) {
    snprintf(hh, sizeof(hh), "%02lu", (unsigned long)(sek / 3600));
    snprintf(mm, sizeof(mm), "%02lu", (unsigned long)((sek / 60) % 60));
  } else {
    strcpy(hh, "--"); strcpy(mm, "--");
  }
  bool dwukropek = !ZEGAR_MRUGA_DWUKROPEK || !maCzas || (sek % 2 == 0);

  int wH = szerokosc(FONT_ZEGAR, hh), wD = szerokosc(FONT_ZEGAR, ":"), wM = szerokosc(FONT_ZEGAR, mm);
  int x = (W - (wH + wD + wM)) / 2;
  const int yZegara = 78;

  tekst(c, FONT_ZEGAR, hh, x + 1, yZegara + 1, kCien);
  x = tekst(c, FONT_ZEGAR, hh, x, yZegara, kTekst, kCien);
  if (dwukropek) tekst(c, FONT_ZEGAR, ":", x, yZegara - 3, kTekst, kCien);
  x += wD;
  tekst(c, FONT_ZEGAR, mm, x + 1, yZegara + 1, kCien);
  tekst(c, FONT_ZEGAR, mm, x, yZegara, kTekst, kCien);

  char tStr[10], wStr[8];
  if (tempAktualna(d, teraz)) snprintf(tStr, sizeof(tStr), "%.1f", d.temperatura);
  else                        strcpy(tStr, "??");
  if (wilgAktualna(d, teraz)) snprintf(wStr, sizeof(wStr), "%d%%", (int)lroundf(d.wilgotnosc));
  else                        strcpy(wStr, "??%");

  const char *odstep = "    ";
  int wT = szerokosc(FONT_MALY, tStr) + 7 + szerokosc(FONT_MALY, "C");
  int wCalosc = wT + szerokosc(FONT_MALY, odstep) + szerokosc(FONT_MALY, wStr);
  const int yDol = 110;
  x = (W - wCalosc) / 2;
  x = tekst(c, FONT_MALY, tStr, x, yDol, kTekst, kCien);
  stopien(c, x + 3, yDol - 10, 2, kTekst, kCien);
  x = tekst(c, FONT_MALY, "C", x + 7, yDol, kTekst, kCien);
  x += szerokosc(FONT_MALY, odstep);
  tekst(c, FONT_MALY, wStr, x, yDol, kTekst, kCien);
}
