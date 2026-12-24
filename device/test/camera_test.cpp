// Test host della pagina Camera (niente hardware): device/test/filters_test.sh
//
// Con i pezzi e le anteprime di filters_fixture.zip (generato dal configuratore web
// con filters_fixture.js) controlla, nelle tre varianti della pagina, che:
// - lo screen.ini v1 si legga con i tasti del simulatore per ogni verso;
// - comporre sfondo, lente e mattebox dia l'anteprima pixel per pixel, in tutte e
//   quattro le rotazioni, anche aggiornando solo i pezzi sopra un'altra schermata;
// - gli stadi siano quelli dopo il riordino, senza toccare lo stato vero;
// - le lenti si scorrano in ciclo.
// Varianti: cam/ stadi della schermata filtri, camt/ riquadri grandi (kit senza altri
// vetri), camn/ kit senza ND né diottrie (pezzi degli stadi tagliati in orizzontale).
// Con un secondo argomento salva lì le schermate con le indicazioni, da guardare.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "Camera.h"
#include "Canvas.h"
#include "Filters.h"

namespace {

std::string root;  // cartella dello zip estratto
int failures = 0;

#define CHECK(cond, ...)                \
  do {                                  \
    if (!(cond)) {                      \
      failures++;                       \
      fprintf(stderr, "FALLITO: ");     \
      fprintf(stderr, __VA_ARGS__);     \
      fprintf(stderr, "\n");            \
    }                                   \
  } while (0)

constexpr int kPW = 792, kPH = 528, kWB = kPW / 8;

FsFile openFile(const std::string& p) { return FsFile(fopen((root + p).c_str(), "rb")); }

int diffBits(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
  int n = 0;
  for (size_t i = 0; i < a.size(); i++) n += __builtin_popcount(a[i] ^ b[i]);
  return n;
}

// Salva il framebuffer (pannello orizzontale) come BMP 1 bit.
void saveBmp(const std::vector<uint8_t>& fb, const std::string& path) {
  const int rowBytes = (kPW + 31) / 32 * 4, off = 62, size = off + rowBytes * kPH;
  std::vector<uint8_t> out(size, 0);
  auto le32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; i++) out[at + i] = (v >> (8 * i)) & 0xFF; };
  out[0] = 'B'; out[1] = 'M'; le32(2, size); le32(10, off); le32(14, 40); le32(18, kPW); le32(22, kPH);
  out[26] = 1; out[28] = 1; le32(34, rowBytes * kPH); le32(46, 2);
  out[58] = out[59] = out[60] = 255;
  for (int y = 0; y < kPH; y++) memcpy(&out[off + (kPH - 1 - y) * rowBytes], &fb[y * kWB], kWB);
  std::ofstream(path, std::ios::binary).write(reinterpret_cast<char*>(out.data()), size);
}

// Canvas::Rotation per quarti di giro dalla posizione naturale (kQuarterTurns in main.cpp).
constexpr Canvas::Rotation kByQuarter[4] = {Canvas::ROT_270, Canvas::ROT_180, Canvas::ROT_90, Canvas::ROT_0};

struct Case {
  std::string name;
  int lens = 0, sel = -1;
  filters::State s;
};

// Una variante: la sua cartella nello zip e cosa ci si aspetta dallo screen.ini.
struct Variant {
  const char* dir;
  bool list, tiles;
};

int runVariant(const Variant& v, const std::string& dump) {
  const std::string base = std::string("/") + v.dir;
  const std::string camDir = base + "/camtag/01_camera", fltDir = base + "/camtag/02_filters";
  filters::Config fc;
  camera::Config cc;
  {
    FsFile f = openFile(fltDir + "/screen.ini");
    CHECK(filters::parse(f, fc), "%s: screen.ini dei filtri non letto", v.dir);
    FsFile g = openFile(camDir + "/screen.ini");
    CHECK(camera::parse(g, cc), "%s: screen.ini della pagina Camera non letto", v.dir);
  }
  if (!fc.ok || !cc.ok) return 0;
  CHECK(cc.lensCount == 3 && cc.lensStart == 2, "%s: lenti %d, partenza %d", v.dir, cc.lensCount, cc.lensStart);
  CHECK(cc.land.list.on == v.list && cc.port.list.on == v.list, "%s: stadi nello screen.ini", v.dir);
  CHECK(cc.box(), "%s: mattebox", v.dir);
  CHECK(cc.land.nd.on == v.tiles && cc.port.nd.on == v.tiles && cc.land.dio.on == v.tiles, "%s: riquadri grandi", v.dir);
  CHECK(camera::stepLens(cc, 2, 1) == 0 && camera::stepLens(cc, 0, -1) == 2 && camera::stepLens(cc, 1, 1) == 2,
        "%s: lenti in ciclo", v.dir);

  std::ifstream in(root + base + "/cases.txt");
  std::string line;
  std::vector<Case> cases;
  int keys = 0;
  while (std::getline(in, line)) {
    std::stringstream ss(line);
    std::string kind;
    ss >> kind;
    if (kind == "keys") {
      int q;
      ss >> q;
      for (int k = 0; k < 4; k++) {
        std::string t;
        ss >> t;
        const camera::Role role = t[0] == 'l' ? camera::kLens : t[0] == 'n' ? camera::kNd : camera::kNone;
        const int dir = role ? (t.back() == '+' ? 1 : -1) : 0;
        CHECK(cc.keys[q][k].role == role && (!role || cc.keys[q][k].dir == dir), "%s: tasto %c a %d°", v.dir, 'A' + k,
              q * 90);
        // Indicazione: segno e nome del valore, 3 caratteri.
        const char* want = role == camera::kLens ? (dir > 0 ? "+MM" : "-MM") : role == camera::kNd ? (dir > 0 ? "+ND" : "-ND") : "";
        CHECK(!strcmp(cc.hints[q][k], want), "%s: indicazione '%s' invece di '%s'", v.dir, cc.hints[q][k], want);
      }
      keys++;
    } else if (kind == "case") {
      Case c;
      int nd, ndShown, dio;
      std::string st;
      ss >> c.name >> c.lens >> nd >> ndShown >> dio >> c.sel >> st;
      c.s.nd = static_cast<uint8_t>(nd);
      c.s.ndShown = static_cast<uint8_t>(ndShown);
      c.s.dio = c.s.dioShown = static_cast<uint8_t>(dio);
      if (st != "-") {
        std::stringstream ls(st);
        std::string item;
        for (int i = 0; i < filters::kMaxStages && std::getline(ls, item, ','); i++)
          c.s.stages[i] = static_cast<int8_t>(atoi(item.c_str()));
      }
      cases.push_back(c);
    }
  }
  CHECK(keys == 4 && !cases.empty(), "%s: cases.txt incompleto", v.dir);

  auto reference = [&](const std::string& name, Canvas::Rotation rot) {
    std::vector<uint8_t> fb(kWB * kPH);
    Canvas cv(fb.data(), kPW, kPH, kWB, rot);
    cv.clear();
    FsFile f = openFile(base + "/ref/" + name + (Canvas::isPortrait(rot) ? ".port.bmp" : ".land.bmp"));
    CHECK(cv.drawBmp(f) == Canvas::BmpResult::Ok, "%s: riferimento %s", v.dir, name.c_str());
    return fb;
  };
  auto compose = [&](std::vector<uint8_t>& fb, const Case& c, Canvas::Rotation rot, bool clear) {
    Canvas cv(fb.data(), kPW, kPH, kWB, rot);
    if (clear) {
      cv.clear();
      FsFile f = openFile(base + (Canvas::isPortrait(rot) ? "/camtag/01_camera.p.bmp" : "/camtag/01_camera.bmp"));
      CHECK(cv.drawBmp(f) == Canvas::BmpResult::Ok, "%s: sfondo", v.dir);
    }
    CHECK(camera::drawParts(cv, cc, c.lens, camDir.c_str(), fc, c.s, fltDir.c_str(), camera::kPartAll,
                            c.sel),
          "%s: pezzi mancanti (%s)", v.dir, c.name.c_str());
  };

  int screens = 0;
  for (int q = 0; q < 4; q++) {
    const Canvas::Rotation rot = kByQuarter[q];
    std::vector<uint8_t> fb(kWB * kPH);
    for (size_t i = 0; i < cases.size(); i++) {
      const Case& c = cases[i];
      const filters::State before = c.s;
      const std::vector<uint8_t> want = reference(c.name, rot);
      compose(fb, c, rot, true);
      CHECK(diffBits(fb, want) == 0, "%s: %s a %d° diversa dall'anteprima (%d px)", v.dir, c.name.c_str(), q * 90,
            diffBits(fb, want));
      CHECK(!memcmp(&before, &c.s, sizeof(before)), "%s: lo stato non deve cambiare disegnando", v.dir);
      // Aggiornamento parziale: i pezzi di questo caso sopra la schermata di un altro.
      const Case& other = cases[(i + 1) % cases.size()];
      compose(fb, other, rot, true);
      compose(fb, c, rot, false);
      CHECK(diffBits(fb, want) == 0, "%s: %s a %d° dopo un aggiornamento parziale (%d px)", v.dir, c.name.c_str(), q * 90,
            diffBits(fb, want));
      screens += 2;
      if (!dump.empty()) {
        Canvas content(fb.data(), kPW, kPH, kWB, rot);
        const Canvas natural(fb.data(), kPW, kPH, kWB, kByQuarter[0]);
        filters::drawHints(content, natural, c.sel >= 0 ? fc.changeHints[q] : cc.hints[q], q);
        saveBmp(fb, dump + "/" + v.dir + "-" + c.name + "-" + std::to_string(q * 90) + ".bmp");
      }
    }
  }
  // La diottria scelta nel cambio filtri, senza stadi: in negativo anche nella schermata filtri.
  for (int q = 0; v.tiles && q < 4; q++) {
    const Canvas::Rotation rot = kByQuarter[q];
    std::vector<uint8_t> fb(kWB * kPH);
    Canvas cv(fb.data(), kPW, kPH, kWB, rot);
    cv.clear();
    FsFile f = openFile(base + (Canvas::isPortrait(rot) ? "/camtag/02_filters.p.bmp" : "/camtag/02_filters.bmp"));
    CHECK(cv.drawBmp(f) == Canvas::BmpResult::Ok, "%s: sfondo dei filtri", v.dir);
    filters::State s;
    s.nd = s.ndShown = 3;
    s.dio = s.dioShown = 2;
    CHECK(filters::drawParts(cv, fc, s, fltDir.c_str(), filters::kSelTile, filters::kPartAll), "%s: pezzi dei filtri", v.dir);
    const int d = diffBits(fb, reference("filtri", rot));
    CHECK(d == 0, "%s: diottria scelta a %d°: %d px", v.dir, q * 90, d);
    screens++;
  }
  return screens;
}

}  // namespace

FsFile filtersOpen(const char* path) { return openFile(path); }

int main(int argc, char** argv) {
  if (argc < 2) {
    fprintf(stderr, "uso: %s cartella-dello-zip [cartella-per-le-immagini]\n", argv[0]);
    return 2;
  }
  root = argv[1];
  const std::string dump = argc > 2 ? argv[2] : "";
  const Variant variants[] = {{"cam", true, false}, {"camt", false, true}, {"camn", true, false}};
  int screens = 0;
  for (const Variant& v : variants) screens += runVariant(v, dump);
  if (failures) {
    fprintf(stderr, "pagina Camera: %d controlli falliti\n", failures);
    return 1;
  }
  printf("pagina Camera: 3 varianti, schermate: %d\ntutto come il configuratore web\n", screens);
  return 0;
}
