#pragma once
// Magliner Madness: easter egg (si apre dalla schermata Bluetooth con D C B A).
// Il carrello Magliner carico di casse, in fondo allo schermo, va dal camion al set
// su tre corsie; gli ostacoli scendono di una riga a ogni passo. I bilancieri lo
// spostano di una corsia. Il caffè vale 10 m in più; sbattere è "TUTTO PER TERRA!".
// Dopo un ostacolo arriva sempre una riga vuota, così c'è sempre un modo di passare.
// Logica e disegno qui, tempi e tasti in main.cpp.
#include <cstdint>

#include "Arcade.h"
#include "Canvas.h"

namespace magliner {

constexpr int kLanes = 3;
constexpr int kRowH = 56;
constexpr int kMaxObjs = 32;
constexpr int kCoffeeMeters = 10;

enum Kind : uint8_t { AppleBox, Sandbag, CStand, Ramp, CartBack, Coffee, kKinds };

struct Obj {
  int8_t lane;
  int8_t row;
  uint8_t kind;
};

struct Game {
  int rows = 0, laneW = 0, ox = 0, oy = 0;
  int lane = 1;  // corsia del carrello
  Obj objs[kMaxObjs];
  int n = 0;
  uint16_t meters = 0;
  uint32_t tick = 0;
  uint8_t cooldown = 0;  // righe vuote ancora da lasciare prima del prossimo ostacolo
  bool over = false;
  uint32_t rng = 1;
};

void start(Game& g, const Canvas& c, uint32_t seed);
// Una corsia a sinistra (-1) o a destra (+1). Torna true se il carrello si è mosso
// (anche se ha sbattuto: allora over).
bool move(Game& g, int dir);
// Un passo: tutto scende di una riga, ne entra una nuova in cima.
void step(Game& g);
// Tutto il campo (carrello, ostacoli, corsie che scorrono).
void draw(Canvas& c, const Game& g);

}  // namespace magliner
