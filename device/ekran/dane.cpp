#include "dane.h"

static Dane dane;
static portMUX_TYPE blokada = portMUX_INITIALIZER_UNLOCKED;

#define ZABLOKUJ()  portENTER_CRITICAL(&blokada)
#define ODBLOKUJ()  portEXIT_CRITICAL(&blokada)

void daneUstawTemp(float t) {
  uint32_t m = millis();
  ZABLOKUJ(); dane.temperatura = t; dane.tempMs = m; dane.maTemp = true; ODBLOKUJ();
}

void daneUstawWilg(float w) {
  uint32_t m = millis();
  ZABLOKUJ(); dane.wilgotnosc = w; dane.wilgMs = m; dane.maWilg = true; ODBLOKUJ();
}

void daneUstawCzas(uint32_t sekundaDoby) {
  uint32_t m = millis();
  ZABLOKUJ(); dane.czasSek = sekundaDoby % 86400; dane.czasMs = m; dane.maCzas = true; ODBLOKUJ();
}

void daneUstawJasnosc(int procent) {
  ZABLOKUJ(); dane.jasnosc = constrain(procent, 0, 100); ODBLOKUJ();
}

void daneUstawPolaczenie(bool wifi, bool mqtt) {
  ZABLOKUJ(); dane.wifi = wifi; dane.mqtt = mqtt; ODBLOKUJ();
}

Dane daneKopia() {
  ZABLOKUJ(); Dane k = dane; ODBLOKUJ();
  return k;
}

bool tempAktualna(const Dane &d, uint32_t teraz) {
  return d.maTemp && (teraz - d.tempMs) < TIMEOUT_DANYCH_MS;
}

bool wilgAktualna(const Dane &d, uint32_t teraz) {
  return d.maWilg && (teraz - d.wilgMs) < TIMEOUT_DANYCH_MS;
}

bool sekundaDoby(const Dane &d, uint32_t teraz, uint32_t &sek) {
  if (!d.maCzas) return false;
  sek = (d.czasSek + (teraz - d.czasMs) / 1000) % 86400;   // zegar chodzi dalej sam
  return true;
}
