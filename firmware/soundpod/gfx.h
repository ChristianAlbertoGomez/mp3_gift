// Capa de dibujo. Gemela de simulador/js/gfx.js.
//
// El buffer tiene el formato nativo del SSD1306: 8 paginas de 128 columnas,
// cada byte son 8 pixeles en vertical. Asi se manda tal cual por I2C.
#pragma once
#include <Arduino.h>
#include "recursos.h"

#define ANCHO 128
#define ALTO  64

// modos de pintado
#define APAGAR   0
#define ENCENDER 1
#define INVERTIR 2

namespace gfx {

extern uint8_t buffer[(ANCHO * ALTO) / 8];

void recortar(int x, int y, int w, int h);
void sinRecorte();

void limpiar(uint8_t color = APAGAR);
void punto(int x, int y, uint8_t color = ENCENDER);
void lineaH(int x, int y, int largo, uint8_t color = ENCENDER);
void lineaV(int x, int y, int largo, uint8_t color = ENCENDER);
void linea(int x0, int y0, int x1, int y1, uint8_t color = ENCENDER);
void marco(int x, int y, int w, int h, uint8_t color = ENCENDER);
void caja(int x, int y, int w, int h, uint8_t color = ENCENDER);
void marcoRedondo(int x, int y, int w, int h, int r, uint8_t color = ENCENDER);
void cajaRedonda(int x, int y, int w, int h, int r, uint8_t color = ENCENDER);
void circulo(int cx, int cy, int r, uint8_t color = ENCENDER);
void circuloPunteado(int cx, int cy, int r, uint8_t paso = 2, uint8_t color = ENCENDER);
void disco(int cx, int cy, int r, uint8_t color = ENCENDER);

void bitmapP(int x, int y, uint8_t w, uint8_t h, const uint8_t* datos,
             uint8_t color = ENCENDER);

// --- texto ---
// Las cadenas ya vienen con los codigos internos de la fuente (eso lo hace
// herramientas/generar.py), asi que aqui no hay que interpretar UTF-8.
uint8_t caracter(int x, int y, uint8_t codigo, uint8_t escala = 1,
                 uint8_t color = ENCENDER);

// ...P = la cadena esta en memoria de programa (PROGMEM o F("..."))
int  textoP(int x, int y, PGM_P s, uint8_t escala = 1, uint8_t color = ENCENDER);
int  anchoTextoP(PGM_P s, uint8_t escala = 1);
void textoCentradoP(int y, PGM_P s, uint8_t escala = 1, uint8_t color = ENCENDER);
void textoDerechaP(int xDer, int y, PGM_P s, uint8_t escala = 1, uint8_t color = ENCENDER);

// sin P = la cadena esta en RAM (por ejemplo "1:23", armada al vuelo)
int  texto(int x, int y, const char* s, uint8_t escala = 1, uint8_t color = ENCENDER);
int  anchoTexto(const char* s, uint8_t escala = 1);
void textoDerecha(int xDer, int y, const char* s, uint8_t escala = 1, uint8_t color = ENCENDER);

void invertir(int x, int y, int w, int h);
void difuminar(int x, int y, int w, int h, uint8_t umbral);

}  // namespace gfx
