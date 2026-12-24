#include "Filters.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Lang.h"
#include "TinyFont.h"

namespace filters {

namespace {

// --- Lettura di screen.ini -----------------------------------------------------

using ini::eachItem;
using ini::keyIndex;
using ini::parseHints;
using ini::quarter;
using ini::sign;

bool parseRect(const char* v, Rect& r) {
  int x, y, w, h;
  if (sscanf(v, "%d,%d,%d,%d", &x, &y, &w, &h) != 4) return false;
  r.x = static_cast<int16_t>(x);
  r.y = static_cast<int16_t>(y);
  r.w = static_cast<int16_t>(w);
  r.h = static_cast<int16_t>(h);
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
    if (!strcmp(sub, "nd")) parseRect(v, L->nd);
    else if (!strcmp(sub, "dio")) parseRect(v, L->dio);
    else if (!strcmp(sub, "list")) parseRect(v, L->list);
    else if (!strcmp(sub, "listRow")) L->row = static_cast<int16_t>(atoi(v));
    else if (!strcmp(sub, "listNum")) L->num = static_cast<int16_t>(atoi(v));
    return;
  }
  if (!strcmp(key, "type")) {
    type = !strcmp(v, "filters");
  } else if (!strcmp(key, "nd.count")) {
    c.ndCount = static_cast<uint8_t>(atoi(v));
  } else if (!strcmp(key, "nd.parts")) {
    eachItem(v, [&](char* item, int i) {
      if (i >= kMaxSteps) return;
      char* plus = strchr(item, '+');
      c.ndParts[i][0] = static_cast<uint8_t>(atoi(item));  // "-" -> 0
      c.ndParts[i][1] = plus ? static_cast<uint8_t>(atoi(plus + 1)) : 0;
    });
  } else if (!strcmp(key, "nd.start")) {
    c.ndStart = static_cast<uint8_t>(atoi(v));
  } else if (!strcmp(key, "dio.count")) {
    c.dioCount = static_cast<uint8_t>(atoi(v));
  } else if (!strcmp(key, "dio.slots")) {
    eachItem(v, [&](char* item, int i) {
      if (i < kMaxSteps) c.dioSlots[i] = static_cast<uint8_t>(atoi(item));
    });
  } else if (!strcmp(key, "dio.start")) {
    c.dioStart = static_cast<uint8_t>(atoi(v));
  } else if (!strcmp(key, "kit.count")) {
    c.kitCount = static_cast<uint8_t>(atoi(v));
  } else if (!strcmp(key, "kit.slots")) {
    eachItem(v, [&](char* item, int i) {
      if (i < kMaxKit) c.kitSlots[i] = atoi(item) == 2 ? 2 : 1;
    });
  } else if (!strcmp(key, "stages.count")) {
    c.stageCount = static_cast<uint8_t>(atoi(v));
  } else if (!strcmp(key, "stages.start")) {
    eachItem(v, [&](char* item, int i) {
      if (i < kMaxStages) c.stageStart[i] = item[0] == '-' || !item[0] ? -1 : static_cast<int8_t>(atoi(item));
    });
  } else if (!strcmp(key, "stages.settle")) {
    c.settleS = static_cast<uint8_t>(atoi(v));
  } else if (!strcmp(key, "edit.timeout")) {
    c.editTimeoutS = static_cast<uint8_t>(atoi(v));
  } else if (!strncmp(key, "keys.", 5)) {
    const int q = quarter(key + 5);
    if (q < 0) return;
    eachItem(v, [&](char* item, int) {
      const int k = keyIndex(item[0]);
      if (k < 0 || item[1] != ':') return;
      const char* role = item + 2;
      c.keys[q][k].role = !strncmp(role, "nd", 2) ? kNd : !strncmp(role, "dio", 3) ? kDio : kNone;
      c.keys[q][k].dir = static_cast<int8_t>(sign(role));
    });
  } else if (!strncmp(key, "hints.", 6)) {
    const int q = quarter(key + 6);
    if (q >= 0) parseHints(v, c.hints[q]);
  } else if (!strcmp(key, "kit.family")) {
    eachItem(v, [&](char* item, int i) {
      if (i < kMaxKit) c.kitFamily[i] = static_cast<uint8_t>(atoi(item));
    });
  } else if (!strcmp(key, "kit.grade")) {
    eachItem(v, [&](char* item, int i) {
      if (i < kMaxKit) c.kitGrade[i] = item[0] >= '0' && item[0] <= '9' ? atoi(item) : -1;
    });
  } else if (!strncmp(key, "change.keys.", 12)) {
    const int q = quarter(key + 12);
    if (q < 0) return;
    eachItem(v, [&](char* item, int) {
      const int k = keyIndex(item[0]);
      if (k < 0 || item[1] != ':') return;
      const char* role = item + 2;
      Config::ChangeKey& out = c.changeKeys[q][k];
      out.role = !strncmp(role, "stage", 5)    ? kChangeStage
                 : !strncmp(role, "family", 6) ? kChangeFamily
                 : !strncmp(role, "grade", 5)  ? kChangeGrade
                                               : kChangeNone;
      out.dir = static_cast<int8_t>(sign(role));
    });
  } else if (!strncmp(key, "change.hints.", 13)) {
    const int q = quarter(key + 13);
    if (q >= 0) parseHints(v, c.changeHints[q]);
  }
}

bool layoutOk(const Layout& L, const Config& c) {
  if (c.ndCount > 1 && !L.nd.ok()) return false;  // senza ND nel kit (solo "nessuno") niente riquadro
  if (c.dioCount && !L.dio.ok()) return false;
  if (c.stageCount && (!L.list.ok() || L.row <= 0 || L.num <= 0 || L.num >= L.list.w)) return false;
  return true;
}

// Card fatte prima della 0.9.0: niente change.* né famiglie. I tasti sono quelli di
// changeNav, e ogni vetro fa famiglia a sé: "filtro" li scorre tutti uno per uno.
void changeDefaults(Config& c) {
  for (int q = 0; q < 4; q++) {
    const bool ab = q < 2;  // A|B a sinistra o in alto per chi guarda
    for (int k = 0; k < 4; k++) {
      const int i = ab ? k : 3 - k;  // posto del tasto per chi guarda
      Config::ChangeKey& out = c.changeKeys[q][k];
      out.role = i == 0 ? kChangeStage : i == 1 ? kChangeFamily : kChangeGrade;
      out.dir = (k % 2 == 0) == (q == 1 || q == 2) ? 1 : -1;  // keyDir
      const char* t = i > 1 ? (out.dir > 0 ? "+" : "-") : !c.stageCount ? "" : lang::tr(i ? lang::ChangeFilter : lang::ChangeStage);
      ini::copyHint(t, c.changeHints[q][k]);
    }
  }
}

}  // namespace

bool parse(FsFile& f, Config& c) {
  c = Config();
  if (!f) return false;
  char header[32];
  bool type = false;
  for (int i = 0; i < kMaxKit; i++) {
    c.kitFamily[i] = static_cast<uint8_t>(i);
    c.kitGrade[i] = -1;
  }
  c.crc = ini::read(f, header, sizeof(header), [&](const char* key, char* val) { apply(c, key, val, type); });

  if (!strstr(header, "screen v3") || !type) return false;
  if (c.ndCount < 1 || c.ndCount > kMaxSteps || c.dioCount > kMaxSteps || c.kitCount > kMaxKit) return false;
  if (c.stageCount > kMaxStages || (c.stageCount && !c.kitCount)) return false;
  if (!layoutOk(c.land, c) || !layoutOk(c.port, c)) return false;
  if (c.ndStart >= c.ndCount) c.ndStart = 0;
  if (c.dioStart >= (c.dioCount ? c.dioCount : 1)) c.dioStart = 0;
  for (int i = 0; i < c.stageCount; i++)
    if (c.stageStart[i] >= c.kitCount) c.stageStart[i] = -1;
  for (int i = 0; i < c.kitCount; i++)
    if (c.kitFamily[i] >= kMaxKit) c.kitFamily[i] = 0;
  if (c.changeKeys[0][0].role == kChangeNone) changeDefaults(c);
  if (!c.settleS) c.settleS = 2;
  if (!c.editTimeoutS) c.editTimeoutS = 5;
  c.ok = true;
  return true;
}

// --- Regole degli stadi ---------------------------------------------------------

void startState(const Config& c, State& s) {
  s = State();
  s.nd = s.ndShown = c.ndStart;
  s.dio = s.dioShown = c.dioStart;
  for (int i = 0; i < c.stageCount; i++) s.stages[i] = c.stageStart[i];
}

bool validState(const Config& c, const State& s) {
  if (s.nd >= c.ndCount || s.ndShown >= c.ndCount) return false;
  const int dioSteps = c.dioCount ? c.dioCount : 1;
  if (s.dio >= dioSteps || s.dioShown >= dioSteps) return false;
  for (int i = 0; i < kMaxStages; i++) {
    if (s.stages[i] >= c.kitCount || (i >= c.stageCount && s.stages[i] >= 0)) return false;
    for (int j = 0; j < i; j++)
      if (s.stages[i] >= 0 && s.stages[i] == s.stages[j]) return false;
  }
  return true;
}

int ndUsed(const Config& c, int nd) {
  if (nd < 0 || nd >= c.ndCount) return 0;
  return (c.ndParts[nd][0] ? 1 : 0) + (c.ndParts[nd][1] ? 1 : 0);
}

int dioUsed(const Config& c, int dio) {
  if (!c.dioCount || dio < 0 || dio >= c.dioCount) return 0;
  return c.dioSlots[dio];
}

void stageRange(const Config& c, int nd, int dio, int& lo, int& hi) {
  const int n = c.stageCount, d = dioUsed(c, dio);
  lo = ndUsed(c, nd);
  if (lo > n) lo = n;
  hi = d && lo + d <= n ? n - d : n;
}

static int slotsOf(const Config& c, int g) { return g >= 0 && g < c.kitCount ? c.kitSlots[g] : 1; }

bool fitStages(const Config& c, int8_t* stages, int lo, int hi, int back) {
  const int n = c.stageCount;
  int8_t old[kMaxStages], k[kMaxStages];
  int pos[kMaxStages], size[kMaxStages], p[kMaxStages], m = 0;
  for (int i = 0; i < n; i++) {
    old[i] = stages[i];
    if (stages[i] >= 0) {
      k[m] = stages[i];
      pos[m] = i - back;
      size[m] = slotsOf(c, stages[i]);
      m++;
    }
  }
  for (;;) {
    int cur = lo;
    for (int j = 0; j < m; j++) {
      p[j] = pos[j] > cur ? pos[j] : cur;
      cur = p[j] + size[j];
    }
    cur = hi;
    for (int j = m - 1; j >= 0; j--) {
      if (p[j] > cur - size[j]) p[j] = cur - size[j];
      cur = p[j];
    }
    if (!m || p[0] >= lo) break;
    m--;  // non c'è posto: esce il vetro più avanti
  }
  for (int i = 0; i < n; i++) stages[i] = -1;
  for (int j = 0; j < m; j++)
    if (p[j] >= 0 && p[j] < n) stages[p[j]] = k[j];
  for (int i = 0; i < n; i++)
    if (stages[i] != old[i]) return true;
  return false;
}

bool settle(const Config& c, State& s) {
  if (s.ndShown == s.nd && s.dioShown == s.dio) return false;
  const int was = ndUsed(c, s.ndShown), now = ndUsed(c, s.nd);
  s.ndShown = s.nd;
  s.dioShown = s.dio;
  if (c.stageCount) {
    int lo, hi;
    stageRange(c, s.nd, s.dio, lo, hi);
    fitStages(c, s.stages, lo, hi, was > now ? was - now : 0);
  }
  return true;
}

State preview(const Config& c, const State& s) {
  State p = s;
  settle(c, p);
  return p;
}

static int dioStart(const Config& c, const int8_t* stages, int lo, int hi) {
  int e = lo;
  for (int i = lo; i < hi; i++)
    if (stages[i] >= 0) e = i + slotsOf(c, stages[i]);
  return e < hi ? e : hi;
}

void stageCells(const Config& c, const int8_t* stages, int nd, int dio, Cell* out) {
  const int n = c.stageCount;
  int lo, hi;
  stageRange(c, nd, dio, lo, hi);
  const int d = n - hi, ds = d ? dioStart(c, stages, lo, hi) : n;
  for (int i = 0, cont = 0; i < n; i++) {
    Cell& cell = out[i];
    cell = Cell();
    const int g = i >= lo && i < ds && stages[i] >= 0 && stages[i] < c.kitCount ? stages[i] : -1;
    if (i < lo) {
      cell.kind = kCellNd;
      cell.glass = static_cast<int8_t>(c.ndParts[nd][i]);
    } else if (i == ds) {
      cell.kind = kCellDio;
      cell.span = static_cast<uint8_t>(d);
      cell.insert = ds < hi;
    } else if (i > ds && i < ds + d) {
      cell.kind = kCellCont;
    } else if (i >= ds + d) {
      cell.kind = kCellFront;
    } else if (i < cont) {
      cell.kind = kCellCont;
    } else if (g >= 0) {
      const int span = slotsOf(c, g) < hi - i ? slotsOf(c, g) : hi - i;
      cell.kind = kCellGlass;
      cell.glass = static_cast<int8_t>(g);
      cell.span = static_cast<uint8_t>(span);
      cont = i + span;
    } else {
      cell.kind = kCellEmpty;
    }
  }
}

// --- Cambio filtri ----------------------------------------------------------------

// Stadi tra cui si passa: vetri, vuoti, la diottria e il primo stadio libero davanti a
// lei, se può avanzare (un vetro messo lì le va dietro).
static int changeStops(const Config& c, const State& s, int* out) {
  Cell cells[kMaxStages];
  stageCells(c, s.stages, s.nd, s.dio, cells);
  int front = -1, m = 0;
  for (int i = 0; i < c.stageCount; i++) {
    const Cell& x = cells[i];
    if (x.kind == kCellDio && x.insert) front = i + x.span;
    if (x.kind == kCellGlass || x.kind == kCellEmpty || x.kind == kCellDio || i == front) out[m++] = i;
  }
  return m;
}

// La diottria a quel passo si vede negli stadi (se non ci sta dopo l'ND resta fuori).
static bool changeDioIn(const Config& c, const State& s, int dio) {
  int lo, hi;
  stageRange(c, s.nd, dio, lo, hi);
  return dioUsed(c, dio) && hi < c.stageCount;
}

// Gradazioni di una famiglia che si possono mettere nello stadio scelto: indici nel kit,
// o passi della diottria. Restituisce quante.
static int changeGrades(const Config& c, const State& s, const Change& ch, int fam, int8_t* out) {
  int m = 0;
  if (fam == kFamDio) {
    for (int i = 1; i < c.dioCount; i++)
      if (!c.stageCount || (!ch.baseDio && changeDioIn(c, s, i))) out[m++] = static_cast<int8_t>(i);
    return m;
  }
  if (fam < 0 || !c.stageCount) return 0;
  int lo, hi;
  stageRange(c, s.nd, ch.baseDio, lo, hi);
  for (int g = 0; g < c.kitCount; g++) {
    if (c.kitFamily[g] != fam) continue;
    if (c.kitSlots[g] == 2 && (ch.slot + 1 >= hi || ch.base[ch.slot + 1] >= 0)) continue;
    bool used = false;
    for (int j = 0; j < c.stageCount; j++)
      if (ch.base[j] == g) used = true;
    if (!used) out[m++] = static_cast<int8_t>(g);
  }
  return m;
}

// Sceglie lo stadio i (kSelTile = senza stadi, la sola diottria) e mette da parte il resto.
static void changePick(const Config& c, const State& s, Change& ch, int i) {
  Cell cells[kMaxStages];
  Cell x;
  ch = Change();
  ch.sel = ch.slot = static_cast<int8_t>(i);
  for (int j = 0; j < kMaxStages; j++) ch.base[j] = s.stages[j];
  if (i == kSelTile) {
    x.kind = s.dio ? kCellDio : kCellEmpty;
  } else {
    stageCells(c, s.stages, s.nd, s.dio, cells);
    x = cells[i];
    if (x.kind == kCellFront)
      for (int j = 0; j < c.stageCount; j++)
        if (cells[j].kind == kCellDio) ch.slot = static_cast<int8_t>(j);
  }
  ch.baseDio = x.kind == kCellDio || i == kSelTile ? 0 : s.dio;
  int want = -1;  // cosa c'è adesso: passo della diottria o vetro
  if (x.kind == kCellDio) {
    ch.fam = kFamDio;
    want = s.dio;
  } else if (x.kind == kCellGlass) {
    ch.base[i] = -1;
    ch.fam = static_cast<int8_t>(c.kitFamily[x.glass]);
    ch.want = c.kitGrade[x.glass];
    want = x.glass;
  }
  int8_t gs[kMaxKit];
  const int m = changeGrades(c, s, ch, ch.fam, gs);
  for (int j = 0; j < m; j++)
    if (gs[j] == want) ch.grade = static_cast<uint8_t>(j);
  ch.last = ch.fam;
}

// Rimette insieme il mattebox: il resto più il vetro (o la diottria) scelto.
static void changeApply(const Config& c, State& s, Change& ch) {
  int8_t gs[kMaxKit];
  const int m = changeGrades(c, s, ch, ch.fam, gs);
  const int g = ch.fam != kFamNone && ch.grade < m ? gs[ch.grade] : -1;
  const bool isDio = ch.fam == kFamDio && g > 0, isGlass = ch.fam != kFamDio && g >= 0;
  for (int j = 0; j < kMaxStages; j++) s.stages[j] = ch.base[j];
  s.dio = s.dioShown = isDio ? static_cast<uint8_t>(g) : ch.baseDio;
  if (ch.sel == kSelTile) return;
  if (isGlass) s.stages[ch.slot] = static_cast<int8_t>(g);
  int lo, hi;
  stageRange(c, s.nd, s.dio, lo, hi);
  fitStages(c, s.stages, lo, hi, 0);
  const int ds = dioStart(c, s.stages, lo, hi);
  int sel = ch.slot;
  if (isGlass) {
    for (int j = 0; j < c.stageCount; j++)
      if (s.stages[j] == g) sel = j;
  } else if (isDio) {
    sel = ds;
  } else if (changeDioIn(c, s, s.dio) && ch.slot >= ds) {
    sel = ds + dioUsed(c, s.dio);
  }
  ch.sel = static_cast<int8_t>(sel);
}

bool changeOpen(const Config& c, const State& s, Change& ch) {
  if (c.stageCount) {
    int ok[kMaxStages];
    if (!changeStops(c, s, ok)) return false;  // tutti dell'ND
    changePick(c, s, ch, ok[0]);
    return true;
  }
  if (c.dioCount < 2) return false;
  changePick(c, s, ch, kSelTile);
  return true;
}

bool changePress(const Config& c, State& s, Change& ch, Config::ChangeKey key) {
  int8_t gs[kMaxKit];
  if (key.role == kChangeGrade) {
    bool moved = true;
    if (ch.fam == kFamNone) {
      if (key.dir < 0) return false;
      // Rimette l'ultima famiglia tolta, se no la prima che ci sta.
      int fam = ch.last;
      if (fam == kFamNone || !changeGrades(c, s, ch, fam, gs)) {
        for (fam = 0; fam < kMaxKit && !changeGrades(c, s, ch, fam, gs); fam++) {
        }
        if (fam == kMaxKit) fam = kFamDio;
        if (!changeGrades(c, s, ch, fam, gs)) return false;
      }
      ch.fam = static_cast<int8_t>(fam);
      ch.grade = 0;
    } else if (ch.grade + key.dir < 0) {
      ch.last = ch.fam;
      ch.fam = kFamNone;
    } else {
      const int m = changeGrades(c, s, ch, ch.fam, gs), next = ch.grade + key.dir;
      if (next < m)
        ch.grade = static_cast<uint8_t>(next);
      else
        moved = false;  // già alla più alta
    }
    if (ch.fam != kFamNone && ch.fam != kFamDio) {
      changeGrades(c, s, ch, ch.fam, gs);
      // Un vetro senza gradazione non fa dimenticare l'ultima.
      if (c.kitGrade[gs[ch.grade]] >= 0) ch.want = c.kitGrade[gs[ch.grade]];
    }
    if (moved) changeApply(c, s, ch);
    return moved;
  }
  if (ch.sel == kSelTile) return false;  // senza stadi c'è solo la diottria: bastano - e +
  if (key.role == kChangeStage) {
    int ok[kMaxStages], at = -1;
    const int m = changeStops(c, s, ok);
    if (m < 2) return false;
    for (int j = 0; j < m; j++)
      if (ok[j] == ch.sel) at = j;
    changePick(c, s, ch, ok[(at + 1) % m]);
    return true;
  }
  if (key.role != kChangeFamily) return false;
  // Filtro dopo, in ciclo: vuoto, famiglie del kit, diottria; si saltano quelle senza
  // gradazioni da mettere qui.
  int fam = ch.fam;
  do {
    fam = fam == kFamDio ? kFamNone : fam + 1 == kMaxKit ? kFamDio : fam + 1;
  } while (fam != kFamNone && !changeGrades(c, s, ch, fam, gs));
  if (fam == ch.fam) return false;
  ch.fam = static_cast<int8_t>(fam);
  ch.grade = 0;
  if (fam != kFamNone) {
    ch.last = ch.fam;
    if (fam != kFamDio && ch.want >= 0) {
      // La gradazione più vicina all'ultima scelta (nearestGrade).
      const int m = changeGrades(c, s, ch, fam, gs);
      int32_t best = INT32_MAX;
      for (int j = 0; j < m; j++) {
        const int32_t n = c.kitGrade[gs[j]], d = n > ch.want ? n - ch.want : ch.want - n;
        if (n >= 0 && d < best) {
          best = d;
          ch.grade = static_cast<uint8_t>(j);
        }
      }
    }
  }
  changeApply(c, s, ch);
  return true;
}

// --- Composizione -----------------------------------------------------------------

bool drawPiece(Canvas& c, const char* dir, bool port, const char* name, int x, int y, int maxH, int maxW) {
  char path[96];
  snprintf(path, sizeof(path), "%s/%s%s", dir, name, port ? ".p.bmp" : ".bmp");
  FsFile f = filtersOpen(path);
  const bool ok = c.drawBmpAt(f, x, y, maxH, maxW) == Canvas::BmpResult::Ok;
  f.close();
  return ok;
}

bool drawTile(Canvas& c, const Config& cfg, const State& s, const char* dir, Role role, int x, int y, bool on) {
  const bool port = c.height() > c.width();
  char name[16];
  if (role == kNd) {
    if (cfg.ndCount < 2) return true;  // senza ND nel kit non c'è il riquadro
    snprintf(name, sizeof(name), "nd%u", s.nd);
  } else {
    if (!cfg.dioCount) return true;
    snprintf(name, sizeof(name), "dio%u", s.dio);
  }
  const bool ok = drawPiece(c, dir, port, name, x, y);
  const Rect& r = role == kNd ? cfg.layout(port).nd : cfg.layout(port).dio;
  if (on) c.invertRect(x, y, r.w, r.h);
  return ok;
}

bool drawList(Canvas& c, const Config& cfg, const State& s, const char* dir, int sel, int x0, int y0, int w) {
  const bool port = c.height() > c.width();
  const Layout& L = cfg.layout(port);
  char name[16];
  bool ok = true;
  Cell cells[kMaxStages];
  stageCells(cfg, s.stages, s.ndShown, s.dioShown, cells);
  const int selEnd = sel >= 0 && sel < cfg.stageCount ? sel + cells[sel].span : -1;
  for (int i = 0; i < cfg.stageCount; i++) {
    const Cell& x = cells[i];
    const int y = y0 + i * L.row;
    const bool on = i >= sel && i < selEnd;
    snprintf(name, sizeof(name), on ? "sts%d" : "st%d", i + 1);
    ok &= drawPiece(c, dir, port, name, x0, y);
    if (x.kind != kCellCont) {
      switch (x.kind) {
        case kCellNd:    snprintf(name, sizeof(name), "fxd%d", x.glass); break;
        case kCellDio:   snprintf(name, sizeof(name), on ? "fxso%u" : "fxo%u", s.dioShown); break;
        case kCellGlass: snprintf(name, sizeof(name), on ? "fxs%d" : "fx%d", x.glass); break;
        default:         snprintf(name, sizeof(name), on ? "fxsn" : "fxn"); break;
      }
      ok &= drawPiece(c, dir, port, name, x0 + L.num, y, L.row * x.span, w - L.num);
    }
    // Separatore in cima a ogni riga dopo la prima; nel secondo stadio di un
    // vetro da due solo sotto la colonna del numero.
    if (i > 0) c.fillRect(x0, y, x.kind == kCellCont ? L.num : w, 2, true);
  }
  return ok;
}

bool drawParts(Canvas& c, const Config& cfg, const State& s, const char* dir, int sel, uint8_t parts) {
  const Layout& L = cfg.layout(c.height() > c.width());
  bool ok = true;
  if ((parts & kPartNd) && L.nd.ok()) ok &= drawTile(c, cfg, s, dir, kNd, L.nd.x, L.nd.y);
  if ((parts & kPartDio) && cfg.dioCount && L.dio.ok()) ok &= drawTile(c, cfg, s, dir, kDio, L.dio.x, L.dio.y, sel == kSelTile);
  if ((parts & kPartList) && cfg.stageCount) ok &= drawList(c, cfg, s, dir, sel, L.list.x, L.list.y, L.list.w);
  return ok;
}

void drawHints(Canvas& phys, const Canvas& natural, const Config& cfg, int q, bool changing) {
  drawHints(phys, natural, changing ? cfg.changeHints[q & 3] : cfg.hints[q & 3], q);
}

void drawHints(Canvas& phys, const Canvas& natural, const char (*hints)[kHintLen], int q) {
  // Centro dei tasti sul bordo in basso, nella posizione naturale (KEY_POS).
  static constexpr float kKeyPos[4] = {0.14f, 0.44f, 0.57f, 0.86f};
  q &= 3;
  // Bordo dei tasti orizzontale per chi guarda (0° e 180°) o verticale (90°, 270°):
  // di lato il testo corre verso l'interno, quindi più piccolo.
  const bool along = q % 2 == 0;
  const int scale = along ? 3 : 2, pad = 2 + 2 * scale;
  // Centri lungo il bordo: due riquadri vicini (B e C distano poco) si allontanano
  // in parti uguali finché tra loro restano kGap px (nel simulatore HINT_GAP).
  static constexpr int kGap = 8;
  const char* txt[4];
  int cx[4], len[4];
  for (int k = 0; k < 4; k++) {
    txt[k] = hints[k];
    const int bw = tinyfont::textWidth(txt[k], scale) + 2 * pad, bh = 7 * scale + 2 * pad;
    cx[k] = static_cast<int>(kKeyPos[k] * natural.width() + 0.5f);
    len[k] = along ? bw : bh;
  }
  for (int k = 1; k < 4; k++) {
    if (!*txt[k] || !*txt[k - 1]) continue;
    const int over = (len[k - 1] + len[k] + 1) / 2 + kGap - (cx[k] - cx[k - 1]);
    if (over > 0) { cx[k - 1] -= over / 2; cx[k] += over - over / 2; }
  }
  for (int k = 0; k < 4; k++) {
    const char* t = txt[k];
    if (!*t) continue;
    const int bw = tinyfont::textWidth(t, scale) + 2 * pad, bh = 7 * scale + 2 * pad;
    const int ext = along ? bh : bw;
    const int d = ext / 2 + 4 > 20 ? ext / 2 + 4 : 20;  // distanza del centro dal bordo
    int px, py, lx, ly;
    natural.toPanel(cx[k], natural.height() - d, px, py);
    phys.fromPanel(px, py, lx, ly);
    const int x0 = lx - bw / 2, y0 = ly - bh / 2;
    phys.fillRect(x0, y0, bw, bh, false);
    phys.strokeRect(x0, y0, bw, bh, 2, true);
    phys.text(x0 + pad, y0 + pad, t, scale, true);
  }
}

}  // namespace filters
