#pragma once
#include "wyswietlacz.h"

void rysujZegar(GFXcanvas16 *c, const Dane &d, uint32_t teraz);
void rysujPogode(GFXcanvas16 *c, const Dane &d, uint32_t teraz);

static inline bool czyNoc(uint32_t sekDoby) {
  uint32_t m = sekDoby / 60;
  return m >= POCZATEK_NOC || m < POCZATEK_RANO;
}
