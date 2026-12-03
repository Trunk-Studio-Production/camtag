#include "Dolly.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>


namespace dolly {

namespace {

uint8_t opposite(uint8_t d) { return static_cast<uint8_t>((d + 2) & 3); }
uint8_t shapeOf(const Piece& p) { return static_cast<uint8_t>(1 + p.in + 4 * p.out); }

int neighbor(const Game& g, int cell, uint8_t d) {
  int c = cell % g.cols, r = cell / g.cols;
  switch (d) {
    case Up:    r--; break;
    case Right: c++; break;
    case Down:  r++; break;
    default:    c--; break;
  }
  if (c < 0 || r < 0 || c >= g.cols || r >= g.rows) return -1;
  return r * g.cols + c;
}

Piece& headPiece(Game& g) { return g.track[g.head]; }

// Casella libera a caso per il prossimo pezzo da raccogliere (né binario né davanti
// al pezzo in testa, per non regalarlo).
void placePickup(Game& g, uint32_t rnd) {
  const int n = g.cols * g.rows;
  const int ahead = neighbor(g, headPiece(g).cell, headPiece(g).out);
  int at = static_cast<int>(rnd % static_cast<uint32_t>(n));
  for (int i = 0; i < n; i++, at = (at + 1) % n) {
    if (!g.occupied[at] && at != ahead) {
      g.pickup = at;
      return;
    }
  }
  g.pickup = -1;  // campo pieno
}

// Binario in una casella: due rotaie da 3 px e tre traversine, dritto o curvo
// (quarto di cerchio attorno all'angolo tra i due lati).
void drawRails(Canvas& c, int x0, int y0, uint8_t in, uint8_t out) {
  if (in == opposite(out)) {
    const bool vertical = in == Up || in == Down;
    for (int t : {2, 10, 18}) {  // traversine
      if (vertical) c.fillRect(x0 + 2, y0 + t, 20, 3, true);
      else c.fillRect(x0 + t, y0 + 2, 3, 20, true);
    }
    for (int r : {5, 16}) {  // rotaie
      if (vertical) c.fillRect(x0 + r, y0, 3, kCell, true);
      else c.fillRect(x0, y0 + r, kCell, 3, true);
    }
    return;
  }
  // Angolo comune ai due lati.
  const bool top = in == Up || out == Up, left = in == Left || out == Left;
  const float cx = left ? 0.0f : kCell, cy = top ? 0.0f : kCell;
  static constexpr float kTie[3][2] = {{0.966f, 0.259f}, {0.707f, 0.707f}, {0.259f, 0.966f}};  // 15°, 45°, 75°
  for (int py = 0; py < kCell; py++) {
    for (int px = 0; px < kCell; px++) {
      const float a = std::fabs(px + 0.5f - cx), b = std::fabs(py + 0.5f - cy);
      const float d = std::sqrt(a * a + b * b);
      bool on = (d >= 5 && d < 8) || (d >= 16 && d < 19);
      for (const auto& t : kTie)
        if (!on && d >= 2 && d <= 21 && std::fabs(a * t[1] - b * t[0]) <= 1.5f) on = true;
      if (on) c.setPixel(x0 + px, y0 + py, true);
    }
  }
}

// Pezzo da raccogliere: un binario corto, più piccolo di quelli posati.
void drawPickup(Canvas& c, int x0, int y0) {
  for (int t : {6, 11, 16}) c.fillRect(x0 + t, y0 + 5, 2, 14, true);
  for (int r : {7, 15}) c.fillRect(x0 + 3, y0 + r, 18, 2, true);
}

// Dolly: blocco nero con gli spigoli smussati e l'obiettivo bianco al centro.
void drawDolly(Canvas& c, int x0, int y0) {
  for (int py = 1; py < kCell - 1; py++) {
    for (int px = 1; px < kCell - 1; px++) {
      const bool corner = (px < 3 || px > kCell - 4) && (py < 3 || py > kCell - 4);
      const float dx = px + 0.5f - kCell / 2.0f, dy = py + 0.5f - kCell / 2.0f;
      const float d = std::sqrt(dx * dx + dy * dy);
      if (!corner) c.setPixel(x0 + px, y0 + py, !(d < 6.5f && d >= 2.5f));
    }
  }
}

}  // namespace

void start(Game& g, const Canvas& c, uint32_t seed) {
  g.cols = (c.width() - 8) / kCell;
  g.rows = (c.height() - kTop - 8) / kCell;
  if (g.cols * g.rows > kMaxCells) g.rows = kMaxCells / g.cols;
  g.ox = (c.width() - g.cols * kCell) / 2;
  g.oy = kTop + (c.height() - kTop - g.rows * kCell) / 2;
  memset(g.occupied, 0, sizeof(g.occupied));
  const int col = g.cols / 2, row0 = g.rows / 2 + kStartLen / 2;
  g.len = kStartLen;
  for (int i = 0; i < kStartLen; i++) {  // dalla coda (in basso) alla testa, verso l'alto
    Piece& p = g.track[i];
    p.cell = static_cast<uint16_t>((row0 - i) * g.cols + col);
    p.in = Down;
    p.out = Up;
    g.occupied[p.cell] = shapeOf(p);
  }
  g.head = kStartLen - 1;
  g.turn = 0;
  g.grow = 0;
  g.meters = static_cast<uint16_t>(g.len);
  g.over = false;
  placePickup(g, seed);
}

bool press(Game& g, int dir) {
  if (g.over) return false;
  const int8_t t = static_cast<int8_t>(g.turn + dir < -1 ? -1 : g.turn + dir > 1 ? 1 : g.turn + dir);
  if (t == g.turn) return false;
  g.turn = t;
  Piece& h = headPiece(g);
  h.out = static_cast<uint8_t>((opposite(h.in) + t + 4) & 3);
  g.occupied[h.cell] = shapeOf(h);
  return true;
}

void step(Game& g, uint32_t rnd, int* dirty, int& nDirty) {
  nDirty = 0;
  if (g.over) return;
  const Piece h = headPiece(g);
  const int next = neighbor(g, h.cell, h.out);
  const int tailIdx = (g.head - g.len + 1 + kMaxCells) % kMaxCells;
  const int tail = g.track[tailIdx].cell;
  const bool tailMoves = g.grow == 0;
  if (next < 0 || (g.occupied[next] && !(next == tail && tailMoves))) {
    g.over = true;
    return;
  }
  if (tailMoves) {
    g.occupied[tail] = 0;
    g.len--;
    dirty[nDirty++] = tail;
  } else {
    g.grow--;
  }
  dirty[nDirty++] = g.at(1).cell;  // il dolly lascia questa casella: torna binario
  dirty[nDirty++] = h.cell;         // e sale sul pezzo che era in testa
  g.head = (g.head + 1) % kMaxCells;
  Piece& p = g.track[g.head];
  p.cell = static_cast<uint16_t>(next);
  p.in = opposite(h.out);
  p.out = h.out;
  g.occupied[next] = shapeOf(p);
  g.len++;
  g.turn = 0;
  dirty[nDirty++] = next;
  if (next == g.pickup) {
    g.grow += kGrowPerPickup;
    placePickup(g, rnd);
    if (g.pickup >= 0) dirty[nDirty++] = g.pickup;
  }
  const uint16_t total = static_cast<uint16_t>(g.len + g.grow);
  if (total > g.meters) g.meters = total;
}

void drawCell(Canvas& c, const Game& g, int cell) {
  if (cell < 0) return;
  const int x0 = g.ox + (cell % g.cols) * kCell, y0 = g.oy + (cell / g.cols) * kCell;
  c.fillRect(x0, y0, kCell, kCell, false);
  const uint8_t s = g.occupied[cell];
  if (s) {
    drawRails(c, x0, y0, static_cast<uint8_t>((s - 1) & 3), static_cast<uint8_t>((s - 1) >> 2));
    if (g.len > 1 && cell == g.at(1).cell) drawDolly(c, x0, y0);
  } else if (cell == g.pickup) {
    drawPickup(c, x0, y0);
  }
}

void drawAll(Canvas& c, const Game& g) {
  c.fillRect(0, kTop - 8, c.width(), c.height() - kTop + 8, false);
  c.strokeRect(g.ox - 4, g.oy - 4, g.cols * kCell + 8, g.rows * kCell + 8, 2, true);
  for (int i = 0; i < g.cols * g.rows; i++)
    if (g.occupied[i] || i == g.pickup) drawCell(c, g, i);
}

}  // namespace dolly
