#include "Magliner.h"

#include <cmath>
#include <cstring>
#include <initializer_list>

namespace magliner {

namespace {

int playerRow(const Game& g) { return g.rows - 1; }

int objAt(const Game& g, int lane, int row) {
  for (int i = 0; i < g.n; i++)
    if (g.objs[i].lane == lane && g.objs[i].row == row) return i;
  return -1;
}

void removeObj(Game& g, int i) { g.objs[i] = g.objs[--g.n]; }

void spawn(Game& g, int lane, uint8_t kind) {
  if (g.n < kMaxObjs) g.objs[g.n++] = {static_cast<int8_t>(lane), 0, kind};
}

// Il carrello è sulla riga di un oggetto: ostacolo = fine, caffè = metri in più.
void touch(Game& g) {
  const int i = objAt(g, g.lane, playerRow(g));
  if (i < 0) return;
  if (g.objs[i].kind == Coffee) {
    g.meters = static_cast<uint16_t>(g.meters + kCoffeeMeters);
    removeObj(g, i);
  } else {
    g.over = true;
  }
}

// --- Disegno ---------------------------------------------------------------------

void disc(Canvas& c, int cx, int cy, float r, bool black) {
  const int ri = static_cast<int>(r) + 1;
  for (int y = -ri; y <= ri; y++)
    for (int x = -ri; x <= ri; x++)
      if ((x + 0.5f) * (x + 0.5f) + (y + 0.5f) * (y + 0.5f) <= r * r) c.setPixel(cx + x, cy + y, black);
}

void ring(Canvas& c, int cx, int cy, float r, float t) {
  const int ri = static_cast<int>(r) + 1;
  for (int y = -ri; y <= ri; y++)
    for (int x = -ri; x <= ri; x++) {
      const float d = std::sqrt((x + 0.5f) * (x + 0.5f) + (y + 0.5f) * (y + 0.5f));
      if (d <= r && d > r - t) c.setPixel(cx + x, cy + y, true);
    }
}

// Segmento spesso t px (distanza dei pixel dal segmento).
void seg(Canvas& c, float x0, float y0, float x1, float y1, float t) {
  const float minX = std::fmin(x0, x1) - t, maxX = std::fmax(x0, x1) + t;
  const float minY = std::fmin(y0, y1) - t, maxY = std::fmax(y0, y1) + t;
  const float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy;
  for (int y = static_cast<int>(minY); y <= static_cast<int>(maxY); y++)
    for (int x = static_cast<int>(minX); x <= static_cast<int>(maxX); x++) {
      const float px = x + 0.5f - x0, py = y + 0.5f - y0;
      float u = l2 > 0 ? (px * dx + py * dy) / l2 : 0;
      u = u < 0 ? 0 : u > 1 ? 1 : u;
      const float ex = px - u * dx, ey = py - u * dy;
      if (ex * ex + ey * ey <= t * t / 4) c.setPixel(x, y, true);
    }
}

// Magliner visto dall'alto: pianale con la punta in avanti, due casse con il nastro,
// ruote ai lati e il manico dietro. flip = contromano (manico davanti).
void drawCart(Canvas& c, int cx, int cy, bool flip) {
  auto rect = [&](int dx, int dy, int w, int h, bool fill) {
    const int y = flip ? cy - (dy + h) : cy + dy;
    if (fill) c.fillRect(cx + dx, y, w, h, true);
    else c.strokeRect(cx + dx, y, w, h, 3, true);
  };
  for (int dy : {-22, 4}) {  // ruote
    rect(-34, dy, 6, 14, true);
    rect(28, dy, 6, 14, true);
  }
  rect(-28, -26, 56, 46, false);  // pianale
  rect(-28, -26, 56, 7, true);    // punta
  rect(-20, -15, 40, 14, false);  // casse
  rect(-20, 1, 40, 14, false);
  rect(-1, -15, 3, 30, true);     // nastro
  rect(-18, 18, 3, 10, true);     // manico
  rect(15, 18, 3, 10, true);
  rect(-18, 25, 36, 3, true);
}

void drawAppleBox(Canvas& c, int cx, int cy) {
  c.strokeRect(cx - 38, cy - 20, 76, 40, 4, true);
  c.strokeRect(cx - 32, cy - 14, 64, 28, 2, true);
  c.fillRect(cx - 12, cy - 4, 24, 8, true);  // presa
}

void drawSandbag(Canvas& c, int cx, int cy) {
  for (int y = -18; y <= 18; y++)
    for (int x = -36; x <= 36; x++) {
      const float ex = (x + 0.5f) / 36.0f, ey = (y + 0.5f) / 18.0f;
      if (ex * ex + ey * ey <= 1) c.setPixel(cx + x, cy + y, true);
    }
  c.fillRect(cx - 2, cy - 16, 4, 32, false);  // la cucitura tra le due tasche
  c.fillRect(cx - 30, cy - 1, 60, 2, false);
}

void drawCStand(Canvas& c, int cx, int cy) {
  for (float a : {90.0f, 210.0f, 330.0f}) {  // gambe
    const float r = a * 3.14159f / 180.0f;
    seg(c, cx, cy, cx + 26 * std::cos(r), cy + 22 * std::sin(r), 4);
  }
  seg(c, cx, cy, cx + 44, cy - 16, 3);  // braccio
  c.fillRect(cx + 40, cy - 22, 10, 10, true);  // snodo
  disc(c, cx, cy, 7, true);
}

void drawRamp(Canvas& c, int cx, int cy, int w) {
  c.fillRect(cx - w / 2, cy - 16, w, 32, true);
  for (int y : {-9, -1, 7}) c.fillRect(cx - w / 2 + 6, cy + y, w - 12, 3, false);  // canali dei cavi
}

void drawCoffee(Canvas& c, int cx, int cy) {
  ring(c, cx, cy, 18, 4);
  disc(c, cx, cy, 10, true);
  c.strokeRect(cx + 17, cy - 6, 9, 12, 3, true);  // manico
}

}  // namespace

void start(Game& g, const Canvas& c, uint32_t seed) {
  g.laneW = (c.width() - 16) / kLanes;
  g.rows = (c.height() - arcade::kTop - 8) / kRowH;
  g.ox = (c.width() - g.laneW * kLanes) / 2;
  g.oy = arcade::kTop + (c.height() - arcade::kTop - g.rows * kRowH) / 2;
  g.lane = kLanes / 2;
  g.n = 0;
  g.meters = 0;
  g.tick = 0;
  g.cooldown = 2;
  g.over = false;
  g.rng = seed ? seed : 1;
}

bool move(Game& g, int dir) {
  if (g.over) return false;
  const int to = g.lane + dir;
  if (to < 0 || to >= kLanes) return false;
  g.lane = to;
  touch(g);
  return true;
}

void step(Game& g) {
  if (g.over) return;
  g.tick++;
  g.meters++;
  for (int i = g.n - 1; i >= 0; i--)
    if (++g.objs[i].row >= g.rows) removeObj(g, i);
  touch(g);
  if (g.over) return;
  if (g.cooldown) {
    g.cooldown--;
    return;
  }
  const uint32_t r = arcade::next(g.rng) % 100;
  const int lane = static_cast<int>(arcade::next(g.rng) % kLanes);
  if (r < 15) {
    spawn(g, lane, Coffee);
    g.cooldown = 1;
  } else if (r < 75) {
    spawn(g, lane, static_cast<uint8_t>(arcade::next(g.rng) % Coffee));
    g.cooldown = 1;
  } else {
    // Due ostacoli affiancati: resta un varco solo.
    const int other = (lane + 1 + static_cast<int>(arcade::next(g.rng) % (kLanes - 1))) % kLanes;
    spawn(g, lane, static_cast<uint8_t>(arcade::next(g.rng) % Coffee));
    spawn(g, other, static_cast<uint8_t>(arcade::next(g.rng) % Coffee));
    g.cooldown = 2;
  }
}

void draw(Canvas& c, const Game& g) {
  const int w = g.laneW * kLanes, h = g.rows * kRowH;
  c.fillRect(0, arcade::kTop - 8, c.width(), c.height() - arcade::kTop + 8, false);
  c.strokeRect(g.ox - 4, g.oy - 4, w + 8, h + 8, 2, true);
  // Strisce tra le corsie: scorrono di mezza riga a ogni passo.
  const int off = static_cast<int>((g.tick * (kRowH / 2)) % kRowH);
  for (int l = 1; l < kLanes; l++) {
    const int x = g.ox + l * g.laneW - 2;
    for (int y = off - kRowH; y < h; y += kRowH) {
      const int y0 = y < 0 ? 0 : y, y1 = y + kRowH / 2 > h ? h : y + kRowH / 2;
      if (y1 > y0) c.fillRect(x, g.oy + y0, 4, y1 - y0, true);
    }
  }
  for (int i = 0; i < g.n; i++) {
    const Obj& o = g.objs[i];
    const int cx = g.ox + o.lane * g.laneW + g.laneW / 2, cy = g.oy + o.row * kRowH + kRowH / 2;
    switch (o.kind) {
      case AppleBox: drawAppleBox(c, cx, cy); break;
      case Sandbag:  drawSandbag(c, cx, cy); break;
      case CStand:   drawCStand(c, cx - 6, cy + 2); break;
      case Ramp:     drawRamp(c, cx, cy, g.laneW - 20); break;
      case CartBack: drawCart(c, cx, cy, true); break;
      default:       drawCoffee(c, cx - 4, cy); break;
    }
  }
  const int px = g.ox + g.lane * g.laneW + g.laneW / 2, py = g.oy + playerRow(g) * kRowH + kRowH / 2;
  drawCart(c, px, py, false);
}

}  // namespace magliner
