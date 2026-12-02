// Capa de dibujo del Soundpod.
//
// Es un gemelo exacto de firmware/soundpod/gfx.cpp: mismo buffer, mismas
// cuentas, mismos redondeos. El buffer tiene el formato nativo del SSD1306
// (8 paginas de 128 columnas, cada byte son 8 pixeles en vertical), que es
// justo lo que se le manda por I2C a la pantalla real.

import {
  FUENTE5x7, FUENTE_ANCHO, FUENTE_ALTO, FUENTE_AVANCE, FUENTE_BASE,
  FUENTE_GLIFOS, MAPA_CARACTERES, EQUIVALENTES, ICONOS,
} from "./recursos.js";

export const ANCHO = 128;
export const ALTO = 64;

// Modos de pintado
export const APAGAR = 0;
export const ENCENDER = 1;
export const INVERTIR = 2;

export const buffer = new Uint8Array((ANCHO * ALTO) / 8);

// Recorte: nada se dibuja fuera de esta ventana.
let rx0 = 0, ry0 = 0, rx1 = ANCHO - 1, ry1 = ALTO - 1;

export function recortar(x, y, w, h) {
  rx0 = Math.max(0, x);
  ry0 = Math.max(0, y);
  rx1 = Math.min(ANCHO - 1, x + w - 1);
  ry1 = Math.min(ALTO - 1, y + h - 1);
}

export function sinRecorte() {
  rx0 = 0; ry0 = 0; rx1 = ANCHO - 1; ry1 = ALTO - 1;
}

export function limpiar(color = APAGAR) {
  buffer.fill(color === ENCENDER ? 0xFF : 0x00);
}

export function punto(x, y, color = ENCENDER) {
  x |= 0; y |= 0;
  if (x < rx0 || x > rx1 || y < ry0 || y > ry1) return;
  const i = x + (y >> 3) * ANCHO;
  const m = 1 << (y & 7);
  if (color === ENCENDER) buffer[i] |= m;
  else if (color === APAGAR) buffer[i] &= ~m;
  else buffer[i] ^= m;
}

export function lineaH(x, y, largo, color = ENCENDER) {
  if (largo < 0) { x += largo + 1; largo = -largo; }
  for (let i = 0; i < largo; i++) punto(x + i, y, color);
}

export function lineaV(x, y, largo, color = ENCENDER) {
  if (largo < 0) { y += largo + 1; largo = -largo; }
  for (let i = 0; i < largo; i++) punto(x, y + i, color);
}

// Bresenham, igual que en el firmware.
export function linea(x0, y0, x1, y1, color = ENCENDER) {
  x0 |= 0; y0 |= 0; x1 |= 0; y1 |= 0;
  const dx = Math.abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  const dy = -Math.abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  let err = dx + dy;
  for (;;) {
    punto(x0, y0, color);
    if (x0 === x1 && y0 === y1) break;
    const e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

export function marco(x, y, w, h, color = ENCENDER) {
  if (w <= 0 || h <= 0) return;
  lineaH(x, y, w, color);
  lineaH(x, y + h - 1, w, color);
  lineaV(x, y + 1, h - 2, color);
  lineaV(x + w - 1, y + 1, h - 2, color);
}

export function caja(x, y, w, h, color = ENCENDER) {
  for (let i = 0; i < h; i++) lineaH(x, y + i, w, color);
}

export function marcoRedondo(x, y, w, h, r, color = ENCENDER) {
  if (w <= 0 || h <= 0) return;
  r = Math.min(r, Math.floor((Math.min(w, h) - 1) / 2));
  lineaH(x + r, y, w - 2 * r, color);
  lineaH(x + r, y + h - 1, w - 2 * r, color);
  lineaV(x, y + r, h - 2 * r, color);
  lineaV(x + w - 1, y + r, h - 2 * r, color);
  cuartos(x + r, y + r, x + w - 1 - r, y + h - 1 - r, r, color);
}

export function cajaRedonda(x, y, w, h, r, color = ENCENDER) {
  if (w <= 0 || h <= 0) return;
  r = Math.min(r, Math.floor((Math.min(w, h) - 1) / 2));
  for (let i = r; i < h - r; i++) lineaH(x, y + i, w, color);
  // las tapas de arriba y de abajo
  let cx = 0, cy = r, d = 3 - 2 * r;
  while (cy >= cx) {
    lineaH(x + r - cx, y + r - cy, w - 2 * (r - cx), color);
    lineaH(x + r - cy, y + r - cx, w - 2 * (r - cy), color);
    lineaH(x + r - cx, y + h - 1 - r + cy, w - 2 * (r - cx), color);
    lineaH(x + r - cy, y + h - 1 - r + cx, w - 2 * (r - cy), color);
    if (d < 0) { d += 4 * cx + 6; } else { d += 4 * (cx - cy) + 10; cy--; }
    cx++;
  }
}

function cuartos(xi, yi, xd, yd, r, color) {
  let x = 0, y = r, d = 3 - 2 * r;
  while (y >= x) {
    punto(xd + x, yd + y, color); punto(xd + y, yd + x, color);
    punto(xi - x, yd + y, color); punto(xi - y, yd + x, color);
    punto(xd + x, yi - y, color); punto(xd + y, yi - x, color);
    punto(xi - x, yi - y, color); punto(xi - y, yi - x, color);
    if (d < 0) { d += 4 * x + 6; } else { d += 4 * (x - y) + 10; y--; }
    x++;
  }
}

export function circulo(cx, cy, r, color = ENCENDER) {
  if (r < 0) return;
  cuartos(cx, cy, cx, cy, r, color);
}

/** Circulo punteado: dibuja 1 de cada `paso` puntos. Sirve para que una
 *  onda se vea "desvanecer" sin tener grises. */
export function circuloPunteado(cx, cy, r, paso = 2, color = ENCENDER) {
  if (r < 0) return;
  let x = 0, y = r, d = 3 - 2 * r, n = 0;
  while (y >= x) {
    if (n % paso === 0) {
      punto(cx + x, cy + y, color); punto(cx + y, cy + x, color);
      punto(cx - x, cy + y, color); punto(cx - y, cy + x, color);
      punto(cx + x, cy - y, color); punto(cx + y, cy - x, color);
      punto(cx - x, cy - y, color); punto(cx - y, cy - x, color);
    }
    if (d < 0) { d += 4 * x + 6; } else { d += 4 * (x - y) + 10; y--; }
    x++; n++;
  }
}

export function disco(cx, cy, r, color = ENCENDER) {
  if (r < 0) return;
  let x = 0, y = r, d = 3 - 2 * r;
  while (y >= x) {
    lineaH(cx - x, cy + y, 2 * x + 1, color);
    lineaH(cx - x, cy - y, 2 * x + 1, color);
    lineaH(cx - y, cy + x, 2 * y + 1, color);
    lineaH(cx - y, cy - x, 2 * y + 1, color);
    if (d < 0) { d += 4 * x + 6; } else { d += 4 * (x - y) + 10; y--; }
    x++;
  }
}

// Mapa de bits en formato XBM: por renglon, 1 byte cada 8 pixeles, el bit 0
// es el de mas a la izquierda.
export function bitmap(x, y, w, h, datos, color = ENCENDER) {
  const porFila = (w + 7) >> 3;
  for (let fy = 0; fy < h; fy++) {
    for (let fx = 0; fx < w; fx++) {
      const b = datos[fy * porFila + (fx >> 3)];
      if (b & (1 << (fx & 7))) punto(x + fx, y + fy, color);
    }
  }
}

export function icono(nombre, x, y, color = ENCENDER) {
  const ic = ICONOS[nombre];
  if (!ic) return;
  bitmap(x, y, ic.w, ic.h, ic.datos, color);
}

// ---------------------------------------------------------------- texto ---

function codigoDe(ch) {
  let c = MAPA_CARACTERES[ch];
  if (c !== undefined) return c;
  const eq = EQUIVALENTES[ch];
  if (eq !== undefined) return MAPA_CARACTERES[eq[0]];
  return MAPA_CARACTERES["?"];
}

/** Dibuja un caracter ya traducido a codigo interno. Devuelve el avance. */
export function caracter(x, y, codigo, escala = 1, color = ENCENDER) {
  const idx = codigo - FUENTE_BASE;
  if (idx < 0 || idx >= FUENTE_GLIFOS) return FUENTE_AVANCE * escala;
  const base = idx * FUENTE_ANCHO;
  for (let cx = 0; cx < FUENTE_ANCHO; cx++) {
    const col = FUENTE5x7[base + cx];
    if (!col) continue;
    for (let cy = 0; cy < FUENTE_ALTO; cy++) {
      if (!(col & (1 << cy))) continue;
      if (escala === 1) punto(x + cx, y + cy, color);
      else caja(x + cx * escala, y + cy * escala, escala, escala, color);
    }
  }
  return FUENTE_AVANCE * escala;
}

export function texto(x, y, cadena, escala = 1, color = ENCENDER) {
  let cx = x;
  for (const ch of cadena) {
    cx += caracter(cx, y, codigoDe(ch), escala, color);
  }
  return cx - x;
}

export function anchoTexto(cadena, escala = 1) {
  return [...cadena].length * FUENTE_AVANCE * escala;
}

export function textoCentrado(y, cadena, escala = 1, color = ENCENDER,
                              centroX = ANCHO / 2) {
  const w = anchoTexto(cadena, escala) - escala; // sin el espacio final
  return texto(Math.round(centroX - w / 2), y, cadena, escala, color);
}

export function textoDerecha(xDer, y, cadena, escala = 1, color = ENCENDER) {
  const w = anchoTexto(cadena, escala) - escala;
  return texto(xDer - w, y, cadena, escala, color);
}

// --------------------------------------------------------------- efectos ---

/** Invierte todos los pixeles de un rectangulo. */
export function invertir(x, y, w, h) {
  for (let fy = 0; fy < h; fy++) {
    for (let fx = 0; fx < w; fx++) punto(x + fx, y + fy, INVERTIR);
  }
}

// Matriz de Bayer 4x4: sirve para difuminar (aparecer/desaparecer) sin
// necesitar escala de grises, que el OLED no tiene.
const BAYER = [
  0, 8, 2, 10,
  12, 4, 14, 6,
  3, 11, 1, 9,
  15, 7, 13, 5,
];

/**
 * Apaga pixeles segun un umbral 0..16 con trama ordenada.
 * umbral 16 = no toca nada, 0 = borra todo. Sirve para desvanecer.
 */
export function difuminar(x, y, w, h, umbral) {
  for (let fy = 0; fy < h; fy++) {
    for (let fx = 0; fx < w; fx++) {
      const u = BAYER[((fy & 3) << 2) | (fx & 3)];
      if (u >= umbral) punto(x + fx, y + fy, APAGAR);
    }
  }
}

/** Rellena con una trama de medio tono (util para sombras y barras). */
export function trama(x, y, w, h, color = ENCENDER) {
  for (let fy = 0; fy < h; fy++) {
    for (let fx = 0; fx < w; fx++) {
      if (((fx + fy) & 1) === 0) punto(x + fx, y + fy, color);
    }
  }
}
