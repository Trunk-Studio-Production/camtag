#pragma once
// Carrellata: easter egg (si apre dalla schermata Bluetooth con A B C D in fila).
// Un dolly corre su un binario che si stende davanti a lui: in testa c'è il pezzo
// appena posato, il dolly sta sulla seconda casella. I tasti girano il pezzo in
// testa subito (a sinistra o a destra rispetto a dove entra); al passo dopo il
// dolly ci sale e se ne posa un altro. I pezzi di binario sparsi allungano la
// carrellata; posare su un binario o fuori dal campo è "CUT!".
// Logica e disegno qui, tempi e tasti in main.cpp.
#include <cstdint>

#include "Arcade.h"
#include "Canvas.h"

namespace dolly {

constexpr int kCell = 24;              // lato di una casella, px
constexpr int kTop = arcade::kTop;     // spazio in alto per titolo e metri
constexpr int kMaxCells = 33 * 33;
constexpr int kStartLen = 4;           // pezzi alla partenza, testa compresa
constexpr int kGrowPerPickup = 2;

// Direzioni in coordinate logiche del canvas.
enum Dir : uint8_t { Up = 0, Right = 1, Down = 2, Left = 3 };

struct Piece {
  uint16_t cell;
  uint8_t in;   // lato da cui entra (Dir)
  uint8_t out;  // lato da cui esce (Dir)
};

struct Game {
  int cols = 0, rows = 0;
  int ox = 0, oy = 0;      // angolo in alto a sinistra del campo, px
  Piece track[kMaxCells];  // anello: track[head] è il pezzo in testa
  int head = 0, len = 0;
  int8_t turn = 0;         // svolta del pezzo in testa: -1 sinistra, 0 dritto, +1 destra
  int grow = 0;            // pezzi ancora da aggiungere in coda
  int pickup = -1;         // casella del pezzo da raccogliere
  uint16_t meters = 0;
  bool over = false;
  uint8_t occupied[kMaxCells];  // 0 libera, se no 1 + lato d'entrata + 4 * lato d'uscita

  // Pezzo i-esimo dalla testa (0 = testa, 1 = dolly).
  const Piece& at(int i) const { return track[(head - i + kMaxCells) % kMaxCells]; }
};

// Campo che sta nel canvas: colonne e righe, partenza al centro verso l'alto.
void start(Game& g, const Canvas& c, uint32_t seed);
// Tasto: -1 gira a sinistra, +1 a destra (rispetto all'entrata del pezzo in testa).
// Torna true se il pezzo in testa è cambiato.
bool press(Game& g, int dir);
// Un passo: il dolly sale sul pezzo in testa e se ne posa uno nuovo. Le caselle da
// ridisegnare finiscono in dirty (al massimo 6), il loro numero in nDirty.
void step(Game& g, uint32_t rnd, int* dirty, int& nDirty);

// Disegno: tutto il campo, o una casella sola.
void drawAll(Canvas& c, const Game& g);
void drawCell(Canvas& c, const Game& g, int cell);
}  // namespace dolly
