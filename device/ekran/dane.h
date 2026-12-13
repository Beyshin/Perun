#pragma once
#include <Arduino.h>
#include "config.h"

struct Dane {
  bool     maTemp = false;
  float    temperatura = 0;
  uint32_t tempMs = 0;        // millis() ostatniego odczytu

  bool     maWilg = false;
  float    wilgotnosc = 0;
  uint32_t wilgMs = 0;

  bool     maCzas = false;
  uint32_t czasSek = 0;       // sekunda doby w chwili synchronizacji
  uint32_t czasMs = 0;        // millis() w chwili synchronizacji

  int      jasnosc = DOMYSLNA_JASNOSC;

  bool     wifi = false;
  bool     mqtt = false;
};

void daneUstawTemp(float t);
void daneUstawWilg(float w);
void daneUstawCzas(uint32_t sekundaDoby);
void daneUstawJasnosc(int procent);
void daneUstawPolaczenie(bool wifi, bool mqtt);
Dane daneKopia();

bool tempAktualna(const Dane &d, uint32_t teraz);
bool wilgAktualna(const Dane &d, uint32_t teraz);
bool sekundaDoby(const Dane &d, uint32_t teraz, uint32_t &sek);
