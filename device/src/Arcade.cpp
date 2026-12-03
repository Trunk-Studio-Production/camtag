#include "Arcade.h"

#include <cstdio>
#include <cstring>

#include "TinyFont.h"

namespace arcade {

void drawTop(Canvas& c, uint16_t meters, uint16_t record, const char* title, const char* info) {
  c.fillRect(0, 0, c.width(), kTop - 8, false);
  c.text(8, 6, title, 3);
  char m[24];
  snprintf(m, sizeof(m), "%u M", static_cast<unsigned>(meters));
  c.text(c.width() - 8 - tinyfont::textWidth(m, 3), 6, m, 3);
  if (info && *info) {
    c.text(8, 32, info, 2);
  } else {
    snprintf(m, sizeof(m), "REC %u M", static_cast<unsigned>(record));
    c.text(c.width() - 8 - tinyfont::textWidth(m, 2), 32, m, 2);
  }
}

void drawEnd(Canvas& c, const char* big, uint16_t meters, uint16_t record, const char* recordFmt, const char* again) {
  const int w = c.width() - 64, h = 260, x = 32, y = (c.height() - h) / 2;
  c.fillRect(x, y, w, h, false);
  c.strokeRect(x, y, w, h, 4, true);
  int scale = 10;
  while (scale > 3 && tinyfont::textWidth(big, scale) > w - 32) scale--;
  c.textCentered(y + 24 + (10 - scale) * 7 / 2, big, scale);
  char m[32];
  snprintf(m, sizeof(m), "%u M", static_cast<unsigned>(meters));
  c.textCentered(y + 120, m, 5);
  snprintf(m, sizeof(m), recordFmt, static_cast<unsigned>(record));
  c.textCentered(y + 180, m, 2);
  c.textCentered(y + 216, again, 2);
}

}  // namespace arcade
