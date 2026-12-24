#include "Camera.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace camera {

namespace {

// "x,y" oppure "x,y,larghezza".
bool parsePoint(const char* v, Point& p, int16_t* w = nullptr) {
  int x, y, ww = 0;
  const int n = sscanf(v, "%d,%d,%d", &x, &y, &ww);
  if (n < 2 || (w && n < 3)) return false;
  p.x = static_cast<int16_t>(x);
  p.y = static_cast<int16_t>(y);
  p.on = true;
  if (w) *w = static_cast<int16_t>(ww);
  return true;
}

void apply(Config& c, const char* key, char* v, bool& type) {
  Layout* L = nullptr;
  const char* sub = nullptr;
  if (!strncmp(key, "land.", 5)) {
    L = &c.land;
    sub = key + 5;
  } else if (!strncmp(key, "port.", 5)) {
    L = &c.port;
    sub = key + 5;
  }
  if (L) {
    if (!strcmp(sub, "lens")) {
      int x, y, w, h;
      if (sscanf(v, "%d,%d,%d,%d", &x, &y, &w, &h) == 4) {
        L->lens.x = static_cast<int16_t>(x);
        L->lens.y = static_cast<int16_t>(y);
        L->lens.w = static_cast<int16_t>(w);
        L->lens.h = static_cast<int16_t>(h);
      }
    } else if (!strcmp(sub, "list")) {
      parsePoint(v, L->list, &L->listW);
    } else if (!strcmp(sub, "nd")) {
      parsePoint(v, L->nd);
    } else if (!strcmp(sub, "dio")) {
      parsePoint(v, L->dio);
    }
    return;
  }
  if (!strcmp(key, "type")) {
    type = !strcmp(v, "camera");
  } else if (!strcmp(key, "lens.count")) {
    const int n = atoi(v);
    c.lensCount = static_cast<uint8_t>(n < 0 || n > 255 ? 0 : n);
  } else if (!strcmp(key, "lens.start")) {
    c.lensStart = static_cast<uint8_t>(atoi(v));
  } else if (!strncmp(key, "keys.", 5)) {
    const int q = ini::quarter(key + 5);
    if (q < 0) return;
    ini::eachItem(v, [&](char* item, int) {
      const int k = ini::keyIndex(item[0]);
      if (k < 0 || item[1] != ':') return;
      const char* role = item + 2;
      c.keys[q][k].role = !strncmp(role, "lens", 4) ? kLens : !strncmp(role, "nd", 2) ? kNd : kNone;
      c.keys[q][k].dir = static_cast<int8_t>(ini::sign(role));
    });
  } else if (!strncmp(key, "hints.", 6)) {
    const int q = ini::quarter(key + 6);
    if (q >= 0) ini::parseHints(v, c.hints[q]);
  }
}

}  // namespace

bool parse(FsFile& f, Config& c) {
  c = Config();
  if (!f) return false;
  char header[32];
  bool type = false;
  c.crc = ini::read(f, header, sizeof(header), [&](const char* key, char* val) { apply(c, key, val, type); });

  if (!strstr(header, "screen v1") || !type) return false;
  if (c.lensCount < 1 || c.lensCount > kMaxLenses) return false;
  if (!c.land.lens.ok() || !c.port.lens.ok()) return false;
  if ((c.land.list.on && c.land.listW <= 0) || (c.port.list.on && c.port.listW <= 0)) return false;
  if (c.lensStart >= c.lensCount) c.lensStart = 0;
  c.ok = true;
  return true;
}

int stepLens(const Config& c, int lens, int dir) {
  const int n = c.lensCount;
  return n ? ((lens + dir) % n + n) % n : 0;
}

bool drawParts(Canvas& c, const Config& cfg, int lens, const char* dir, const filters::Config& fcfg,
               const filters::State& fst, const char* fdir, uint8_t parts, int sel) {
  const bool port = c.height() > c.width();
  const Layout& L = cfg.layout(port);
  bool ok = true;
  if (parts & kPartLens) {
    char name[16];
    snprintf(name, sizeof(name), "ln%d", lens);
    ok &= filters::drawPiece(c, dir, port, name, L.lens.x, L.lens.y);
  }
  if ((parts & kPartBox) && fcfg.ok) {
    if (L.list.on && fcfg.stageCount) {
      // Gli stadi come saranno: lo stato vero cambia quando l'ND resta fermo.
      const filters::State shown = filters::preview(fcfg, fst);
      ok &= filters::drawList(c, fcfg, shown, fdir, sel, L.list.x, L.list.y, L.listW);
    }
    if (L.nd.on) ok &= filters::drawTile(c, fcfg, fst, fdir, filters::kNd, L.nd.x, L.nd.y);
    if (L.dio.on) ok &= filters::drawTile(c, fcfg, fst, fdir, filters::kDio, L.dio.x, L.dio.y, sel == filters::kSelTile);
  }
  return ok;
}

}  // namespace camera
