#include "config.h"
#include "dane.h"
#include "wyswietlacz.h"
#include "ekrany.h"
#include "siec.h"

typedef void (*FunkcjaEkranu)(GFXcanvas16 *, const Dane &, uint32_t);
static const FunkcjaEkranu EKRANY[] = { rysujZegar, rysujPogode };
static const int LICZBA_EKRANOW = sizeof(EKRANY) / sizeof(EKRANY[0]);

static int      ekranTeraz = 0;
static uint32_t poczatekEkranu = 0;

static float wygladz(float p) {
  return p < 0.5f ? 2 * p * p : 1 - (-2 * p + 2) * (-2 * p + 2) / 2;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  if (!wyswietlaczStart()) {
    Serial.println("Za malo pamieci na bufory ekranu!");
    while (true) delay(1000);
  }

  siecStart();
  poczatekEkranu = millis();
}

void loop() {
  uint32_t teraz = millis();
  Dane d = daneKopia();

  podswietlenieUstaw(d.jasnosc);
  podswietlenieAktualizuj();

  uint32_t czas = teraz - poczatekEkranu;
  int nastepny = (ekranTeraz + 1) % LICZBA_EKRANOW;

  if (czas < CZAS_EKRANU_MS) {
    EKRANY[ekranTeraz](klatkaA, d, teraz);
  } else {
    float p = (czas - CZAS_EKRANU_MS) / (float)CZAS_PRZEJSCIA_MS;
    if (p >= 1.0f) {
      ekranTeraz = nastepny;
      poczatekEkranu = teraz;
      EKRANY[ekranTeraz](klatkaA, d, teraz);
    } else {
      EKRANY[ekranTeraz](klatkaA, d, teraz);
      EKRANY[nastepny](klatkaB, d, teraz);
      przesun(klatkaA, klatkaB, (int)(wygladz(p) * W));
    }
  }

  rysujStatus(klatkaA, d, teraz);
  wyswietlaczPokaz(klatkaA);

  vTaskDelay(1);
}
