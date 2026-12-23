#pragma once
// Lettura degli screen.ini (schermata filtri, pagina Camera): righe "chiave=valore",
// la prima riga è un commento con la versione. Qui ci sono le parti in comune.
#include <SdFat.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "TinyFont.h"

namespace ini {

constexpr int kHintLen = 8;  // testo di un'indicazione dei tasti, terminatore compreso
constexpr int kKeyLen = 24;
constexpr int kValLen = 512;

inline uint32_t crc32Update(uint32_t crc, uint8_t b) {
  crc ^= b;
  for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  return crc;
}

// Legge il file un blocco alla volta, tenendo il CRC di tutto.
class Reader {
 public:
  explicit Reader(FsFile& f) : f_(f) {}
  int get() {
    if (pos_ == len_) {
      const int n = f_.read(buf_, sizeof(buf_));
      if (n <= 0) return -1;
      len_ = n;
      pos_ = 0;
    }
    const uint8_t b = buf_[pos_++];
    crc_ = crc32Update(crc_, b);
    return b;
  }
  uint32_t crc() const { return ~crc_; }

 private:
  FsFile& f_;
  uint8_t buf_[64];
  int len_ = 0, pos_ = 0;
  uint32_t crc_ = 0xFFFFFFFFu;
};

// Chiama fn(chiave, valore) per ogni riga "chiave=valore" (il valore si può modificare).
// `header` riceve il commento della prima riga, vuoto se non c'è. Rende il CRC del file.
template <typename Fn>
uint32_t read(FsFile& f, char* header, size_t headerLen, Fn fn) {
  Reader r(f);
  char key[kKeyLen];
  char val[kValLen];
  bool first = true;
  if (headerLen) header[0] = 0;
  for (int ch = r.get(); ch >= 0;) {
    // Una riga: chiave fino a '=', poi il valore.
    int kn = 0, vn = 0;
    bool inVal = false;
    const bool comment = ch == '#';
    for (; ch >= 0 && ch != '\n'; ch = r.get()) {
      if (ch == '\r') continue;
      if (comment) {
        if (first && vn < kValLen - 1) val[vn++] = static_cast<char>(ch);
      } else if (!inVal) {
        if (ch == '=') inVal = true;
        else if (kn < kKeyLen - 1) key[kn++] = static_cast<char>(ch);
      } else if (vn < kValLen - 1) {
        val[vn++] = static_cast<char>(ch);
      }
    }
    if (ch == '\n') ch = r.get();
    key[kn] = 0;
    val[vn] = 0;
    if (comment && first && headerLen) {
      strncpy(header, val, headerLen - 1);
      header[headerLen - 1] = 0;
    } else if (!comment && inVal) {
      fn(key, val);
    }
    first = false;
  }
  return r.crc();
}

// Rotazione in gradi ("0", "90", …) -> quarti di giro, -1 se non valida.
inline int quarter(const char* s) {
  static const char* const kDeg[4] = {"0", "90", "180", "270"};
  for (int q = 0; q < 4; q++)
    if (!strcmp(s, kDeg[q])) return q;
  return -1;
}

inline int keyIndex(char k) { return k >= 'A' && k <= 'D' ? k - 'A' : -1; }

// Chiama fn(item, index) per ogni voce separata da '|'. Le voci vuote contano.
template <typename Fn>
int eachItem(char* v, Fn fn) {
  int i = 0;
  if (!*v) return 0;
  for (char* p = v;; i++) {
    char* bar = strchr(p, '|');
    if (bar) *bar = 0;
    fn(p, i);
    if (!bar) return i + 1;
    p = bar + 1;
  }
}

// +1 se la voce finisce con '+', altrimenti -1.
inline int sign(const char* s) {
  const size_t n = strlen(s);
  return n && s[n - 1] == '+' ? 1 : -1;
}

// Testo di un'indicazione: ASCII, più ▲ ▼ − in UTF-8.
inline void copyHint(const char* src, char* dst) {
  int n = 0;
  for (const uint8_t* p = reinterpret_cast<const uint8_t*>(src); *p && n < kHintLen - 1;) {
    if (p[0] == 0xE2 && p[1] == 0x96 && p[2] == 0xB2) {
      dst[n++] = tinyfont::kUp;
      p += 3;
    } else if (p[0] == 0xE2 && p[1] == 0x96 && p[2] == 0xBC) {
      dst[n++] = tinyfont::kDown;
      p += 3;
    } else if (p[0] == 0xE2 && p[1] == 0x88 && p[2] == 0x92) {
      dst[n++] = '-';
      p += 3;
    } else if (*p < 0x80) {
      dst[n++] = static_cast<char>(*p++);
    } else {
      p++;
    }
  }
  dst[n] = 0;
}

// "A:testo|B:testo|…" -> out[tasto].
inline void parseHints(char* v, char (*out)[kHintLen]) {
  eachItem(v, [&](char* item, int) {
    const int k = keyIndex(item[0]);
    if (k >= 0 && item[1] == ':') copyHint(item + 2, out[k]);
  });
}

}  // namespace ini
