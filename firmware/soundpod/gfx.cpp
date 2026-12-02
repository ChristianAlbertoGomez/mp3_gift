#include "gfx.h"

namespace gfx {

uint8_t buffer[(ANCHO * ALTO) / 8];

static int16_t rx0 = 0, ry0 = 0, rx1 = ANCHO - 1, ry1 = ALTO - 1;

void recortar(int x, int y, int w, int h) {
  rx0 = x < 0 ? 0 : x;
  ry0 = y < 0 ? 0 : y;
  int a = x + w - 1, b = y + h - 1;
  rx1 = a > ANCHO - 1 ? ANCHO - 1 : a;
  ry1 = b > ALTO - 1 ? ALTO - 1 : b;
}

void sinRecorte() {
  rx0 = 0; ry0 = 0; rx1 = ANCHO - 1; ry1 = ALTO - 1;
}

void limpiar(uint8_t color) {
  memset(buffer, color == ENCENDER ? 0xFF : 0x00, sizeof(buffer));
}

void punto(int x, int y, uint8_t color) {
  if (x < rx0 || x > rx1 || y < ry0 || y > ry1) return;
  uint16_t i = (uint16_t)x + ((uint16_t)(y >> 3) << 7);
  uint8_t m = 1 << (y & 7);
  if (color == ENCENDER) buffer[i] |= m;
  else if (color == APAGAR) buffer[i] &= ~m;
  else buffer[i] ^= m;
}

void lineaH(int x, int y, int largo, uint8_t color) {
  if (largo < 0) { x += largo + 1; largo = -largo; }
  for (int i = 0; i < largo; i++) punto(x + i, y, color);
}

void lineaV(int x, int y, int largo, uint8_t color) {
  if (largo < 0) { y += largo + 1; largo = -largo; }
  for (int i = 0; i < largo; i++) punto(x, y + i, color);
}

void linea(int x0, int y0, int x1, int y1, uint8_t color) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    punto(x0, y0, color);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

void marco(int x, int y, int w, int h, uint8_t color) {
  if (w <= 0 || h <= 0) return;
  lineaH(x, y, w, color);
  lineaH(x, y + h - 1, w, color);
  lineaV(x, y + 1, h - 2, color);
  lineaV(x + w - 1, y + 1, h - 2, color);
}

void caja(int x, int y, int w, int h, uint8_t color) {
  for (int i = 0; i < h; i++) lineaH(x, y + i, w, color);
}

static void cuartos(int xi, int yi, int xd, int yd, int r, uint8_t color) {
  int x = 0, y = r, d = 3 - 2 * r;
  while (y >= x) {
    punto(xd + x, yd + y, color); punto(xd + y, yd + x, color);
    punto(xi - x, yd + y, color); punto(xi - y, yd + x, color);
    punto(xd + x, yi - y, color); punto(xd + y, yi - x, color);
    punto(xi - x, yi - y, color); punto(xi - y, yi - x, color);
    if (d < 0) { d += 4 * x + 6; } else { d += 4 * (x - y) + 10; y--; }
    x++;
  }
}

void marcoRedondo(int x, int y, int w, int h, int r, uint8_t color) {
  if (w <= 0 || h <= 0) return;
  int maxr = (min(w, h) - 1) / 2;
  if (r > maxr) r = maxr;
  lineaH(x + r, y, w - 2 * r, color);
  lineaH(x + r, y + h - 1, w - 2 * r, color);
  lineaV(x, y + r, h - 2 * r, color);
  lineaV(x + w - 1, y + r, h - 2 * r, color);
  cuartos(x + r, y + r, x + w - 1 - r, y + h - 1 - r, r, color);
}

void cajaRedonda(int x, int y, int w, int h, int r, uint8_t color) {
  if (w <= 0 || h <= 0) return;
  int maxr = (min(w, h) - 1) / 2;
  if (r > maxr) r = maxr;
  for (int i = r; i < h - r; i++) lineaH(x, y + i, w, color);
  int cx = 0, cy = r, d = 3 - 2 * r;
  while (cy >= cx) {
    lineaH(x + r - cx, y + r - cy, w - 2 * (r - cx), color);
    lineaH(x + r - cy, y + r - cx, w - 2 * (r - cy), color);
    lineaH(x + r - cx, y + h - 1 - r + cy, w - 2 * (r - cx), color);
    lineaH(x + r - cy, y + h - 1 - r + cx, w - 2 * (r - cy), color);
    if (d < 0) { d += 4 * cx + 6; } else { d += 4 * (cx - cy) + 10; cy--; }
    cx++;
  }
}

void circulo(int cx, int cy, int r, uint8_t color) {
  if (r < 0) return;
  cuartos(cx, cy, cx, cy, r, color);
}

void circuloPunteado(int cx, int cy, int r, uint8_t paso, uint8_t color) {
  if (r < 0) return;
  int x = 0, y = r, d = 3 - 2 * r;
  uint8_t n = 0;
  while (y >= x) {
    if (n % paso == 0) {
      punto(cx + x, cy + y, color); punto(cx + y, cy + x, color);
      punto(cx - x, cy + y, color); punto(cx - y, cy + x, color);
      punto(cx + x, cy - y, color); punto(cx + y, cy - x, color);
      punto(cx - x, cy - y, color); punto(cx - y, cy - x, color);
    }
    if (d < 0) { d += 4 * x + 6; } else { d += 4 * (x - y) + 10; y--; }
    x++; n++;
  }
}

void disco(int cx, int cy, int r, uint8_t color) {
  if (r < 0) return;
  int x = 0, y = r, d = 3 - 2 * r;
  while (y >= x) {
    lineaH(cx - x, cy + y, 2 * x + 1, color);
    lineaH(cx - x, cy - y, 2 * x + 1, color);
    lineaH(cx - y, cy + x, 2 * y + 1, color);
    lineaH(cx - y, cy - x, 2 * y + 1, color);
    if (d < 0) { d += 4 * x + 6; } else { d += 4 * (x - y) + 10; y--; }
    x++;
  }
}

void bitmapP(int x, int y, uint8_t w, uint8_t h, const uint8_t* datos,
             uint8_t color) {
  uint8_t porFila = (w + 7) >> 3;
  for (uint8_t fy = 0; fy < h; fy++) {
    for (uint8_t fx = 0; fx < w; fx++) {
      uint8_t b = pgm_read_byte(&datos[fy * porFila + (fx >> 3)]);
      if (b & (1 << (fx & 7))) punto(x + fx, y + fy, color);
    }
  }
}

// ----------------------------------------------------------------- texto --

uint8_t caracter(int x, int y, uint8_t codigo, uint8_t escala, uint8_t color) {
  int idx = (int)codigo - FUENTE_BASE;
  if (idx < 0 || idx >= FUENTE_GLIFOS) return FUENTE_AVANCE * escala;
  const uint8_t* base = &FUENTE5x7[(uint16_t)idx * FUENTE_ANCHO];
  for (uint8_t cx = 0; cx < FUENTE_ANCHO; cx++) {
    uint8_t col = pgm_read_byte(base + cx);
    if (!col) continue;
    for (uint8_t cy = 0; cy < FUENTE_ALTO; cy++) {
      if (!(col & (1 << cy))) continue;
      if (escala == 1) punto(x + cx, y + cy, color);
      else caja(x + cx * escala, y + cy * escala, escala, escala, color);
    }
  }
  return FUENTE_AVANCE * escala;
}

int textoP(int x, int y, PGM_P s, uint8_t escala, uint8_t color) {
  int cx = x;
  for (;;) {
    uint8_t c = pgm_read_byte(s++);
    if (!c) break;
    cx += caracter(cx, y, c, escala, color);
  }
  return cx - x;
}

int anchoTextoP(PGM_P s, uint8_t escala) {
  int n = 0;
  while (pgm_read_byte(s++)) n++;
  return n * FUENTE_AVANCE * escala;
}

void textoCentradoP(int y, PGM_P s, uint8_t escala, uint8_t color) {
  int w = anchoTextoP(s, escala) - escala;
  textoP(ANCHO / 2 - w / 2, y, s, escala, color);
}

void textoDerechaP(int xDer, int y, PGM_P s, uint8_t escala, uint8_t color) {
  int w = anchoTextoP(s, escala) - escala;
  textoP(xDer - w, y, s, escala, color);
}

int texto(int x, int y, const char* s, uint8_t escala, uint8_t color) {
  int cx = x;
  while (*s) cx += caracter(cx, y, (uint8_t)*s++, escala, color);
  return cx - x;
}

int anchoTexto(const char* s, uint8_t escala) {
  return (int)strlen(s) * FUENTE_AVANCE * escala;
}

void textoDerecha(int xDer, int y, const char* s, uint8_t escala, uint8_t color) {
  int w = anchoTexto(s, escala) - escala;
  texto(xDer - w, y, s, escala, color);
}

// --------------------------------------------------------------- efectos --

void invertir(int x, int y, int w, int h) {
  for (int fy = 0; fy < h; fy++)
    for (int fx = 0; fx < w; fx++) punto(x + fx, y + fy, INVERTIR);
}

static const uint8_t BAYER[16] PROGMEM = {
  0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5,
};

void difuminar(int x, int y, int w, int h, uint8_t umbral) {
  for (int fy = 0; fy < h; fy++) {
    for (int fx = 0; fx < w; fx++) {
      uint8_t u = pgm_read_byte(&BAYER[((fy & 3) << 2) | (fx & 3)]);
      if (u >= umbral) punto(x + fx, y + fy, APAGAR);
    }
  }
}

}  // namespace gfx
