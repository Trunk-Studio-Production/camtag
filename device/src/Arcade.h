#pragma once
// Parti comuni dei giochi nascosti (Carrellata, Magliner Madness): fascia in alto
// con titolo e metri, riquadro di fine partita. Tempi, tasti e refresh in main.cpp.
#include <cstdint>

#include "Canvas.h"

namespace arcade {

constexpr int kTop = 56;  // altezza della fascia in alto, compreso lo stacco dal campo

// Titolo a sinistra, metri a destra; sotto una riga di misure (prove) o il record.
void drawTop(Canvas& c, uint16_t meters, uint16_t record, const char* title, const char* info);
// Riquadro al centro: scritta grande (CUT!, CRASH!), metri, record, come ricominciare.
void drawEnd(Canvas& c, const char* big, uint16_t meters, uint16_t record, const char* recordFmt, const char* again);

// Numeri a caso per i giochi (xorshift32): seme da esp_random().
inline uint32_t next(uint32_t& s) {
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}

}  // namespace arcade
