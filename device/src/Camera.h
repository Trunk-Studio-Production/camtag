#pragma once
// Pagina Camera: nome, lente montata scelta con i tasti, mattebox.
// Specifica: docs/camera.md. Il simulatore del configuratore web è il riferimento.
//
// Qui c'è ciò che si prova sull'host (device/test/camera_test.cpp): lettura dello
// screen.ini v1 e composizione dei pezzi. Il mattebox non ha pezzi suoi: si compone
// con quelli della schermata filtri (Filters.h). Tasti, stato e refresh sono in main.cpp.
#include <SdFat.h>

#include <cstdint>

#include "Canvas.h"
#include "Filters.h"

namespace camera {

constexpr int kMaxLenses = 99;

enum Role : uint8_t { kNone = 0, kLens = 1, kNd = 2 };

struct Point {
  int16_t x = 0, y = 0;
  bool on = false;  // la riga c'è nello screen.ini
};

struct Layout {
  filters::Rect lens;  // riquadro della lente
  Point list;          // dove cominciano gli stadi…
  int16_t listW = 0;   // …e quanto sono larghi (i pezzi si tagliano lì)
  Point nd, dio;       // riquadri grandi, quando la pagina mostra quelli
};

// Il contenuto di screen.ini. Verso = quarti di giro in senso orario dalla posizione
// naturale (indice 0..3 = 0°, 90°, 180°, 270°).
struct Config {
  bool ok = false;
  uint32_t crc = 0;  // del file: se cambia, si riparte dalla lente di partenza
  uint8_t lensCount = 0, lensStart = 0;
  Layout land, port;
  struct Key {
    Role role = kNone;
    int8_t dir = 0;
  } keys[4][4];  // [verso][A..D]
  char hints[4][4][filters::kHintLen] = {};

  const Layout& layout(bool portrait) const { return portrait ? port : land; }
  // La pagina mostra il mattebox: qui si apre anche il cambio filtri.
  bool box() const { return port.list.on || port.nd.on || port.dio.on; }
};

// Legge screen.ini v1. false se manca o non è della versione giusta.
bool parse(FsFile& file, Config& c);

// La lente dopo un tasto: avanti o indietro di uno, in ciclo.
int stepLens(const Config& c, int lens, int dir);

// Composizione sopra lo sfondo. dir = cartella dei pezzi ("/camtag/02_camera").
// Il mattebox viene dalla schermata filtri (fcfg, fst, fdir): le righe degli stadi come
// saranno dopo il riordino (filters::preview), oppure i riquadri grandi di ND e
// diottria. Con fcfg.ok falso non si disegna. sel = selezione del cambio filtri
// (filters::Change), -1 = nessuna.
enum Part : uint8_t { kPartLens = 1, kPartBox = 2, kPartAll = 3 };
bool drawParts(Canvas& c, const Config& cfg, int lens, const char* dir, const filters::Config& fcfg,
               const filters::State& fst, const char* fdir, uint8_t parts, int sel = -1);

}  // namespace camera
