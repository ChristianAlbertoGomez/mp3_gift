#include "oled.h"
#include "config.h"
#include "gfx.h"
#if USAR_WIRE
  #include <Wire.h>
#else
  #include "i2c.h"
#endif

namespace oled {

static const uint8_t INICIO[] PROGMEM = {
  0xAE,              // apagar mientras configuramos
  0xD5, 0x80,        // reloj
  0xA8, 0x3F,        // multiplexado: 64 renglones
  0xD3, 0x00,        // sin desplazamiento vertical
  0x40,              // linea de inicio = 0
  0x8D, 0x14,        // bomba de carga interna (el modulo no trae 12 V)
  0x20, 0x00,        // direccionamiento horizontal
  0xA1,              // espejo horizontal (asi queda derecha en el modulo)
  0xC8,              // espejo vertical
  0xDA, 0x12,        // configuracion de patillas del panel 128x64
  0x81, 0xCF,        // contraste
  0xD9, 0xF1,        // precarga
  0xDB, 0x40,        // nivel VCOMH
  0xA4,              // mostrar el contenido de la RAM
  0xA6,              // sin invertir
  0x2E,              // sin desplazamiento automatico
  0xAF,              // encender
};

static uint16_t firmas[8];
static uint8_t contadorRefresco = 0;

static void comando(uint8_t c) {
#if USAR_WIRE
  Wire.beginTransmission(OLED_DIRECCION);
  Wire.write((uint8_t)0x00);   // 0x00 = viene un comando
  Wire.write(c);
  Wire.endTransmission();
#else
  if (!i2c::comenzar(OLED_DIRECCION)) { i2c::parar(); return; }
  i2c::escribir(0x00);
  i2c::escribir(c);
  i2c::parar();
#endif
}

void contraste(uint8_t v) { comando(0x81); comando(v); }
void encender(bool si) { comando(si ? 0xAF : 0xAE); }

void iniciar() {
#if USAR_WIRE
  Wire.begin();
  Wire.setClock(OLED_VELOCIDAD);
#else
  i2c::iniciar(OLED_VELOCIDAD);
#endif
  delay(50);
  for (uint8_t i = 0; i < sizeof(INICIO); i++) comando(pgm_read_byte(&INICIO[i]));
  for (uint8_t p = 0; p < 8; p++) firmas[p] = 0xFFFF;
}

/** Firma rapida de una pagina. Con que detecte cambios basta. */
static uint16_t firmaDe(const uint8_t* p) {
  uint16_t h = 0x1505;
  for (uint8_t i = 0; i < 128; i++) h = (uint16_t)(h * 33u) ^ p[i];
  return h;
}

static void mandarPagina(uint8_t pagina) {
  comando(0xB0 | pagina);   // elegir pagina
  comando(0x00);            // columna 0, parte baja
  comando(0x10);            // columna 0, parte alta
  const uint8_t* p = &gfx::buffer[(uint16_t)pagina * 128];
#if USAR_WIRE
  // de 16 en 16: el buffer de Wire son 32 bytes
  for (uint8_t i = 0; i < 128; i += 16) {
    Wire.beginTransmission(OLED_DIRECCION);
    Wire.write((uint8_t)0x40);   // 0x40 = vienen datos
    for (uint8_t k = 0; k < 16; k++) Wire.write(p[i + k]);
    Wire.endTransmission();
  }
#else
  // los 128 bytes de la pagina van en una sola transaccion: asi solo se
  // paga una vez la direccion, en vez de una cada 16 bytes
  if (!i2c::comenzar(OLED_DIRECCION)) { i2c::parar(); return; }
  i2c::escribir(0x40);
  for (uint8_t i = 0; i < 128; i++) i2c::escribir(p[i]);
  i2c::parar();
#endif
}

void volcarTodo() {
  for (uint8_t pagina = 0; pagina < 8; pagina++) {
    mandarPagina(pagina);
    firmas[pagina] = firmaDe(&gfx::buffer[(uint16_t)pagina * 128]);
  }
  contadorRefresco = 0;
}

void volcar() {
  // cada tanto se refresca todo por si acaso (dos paginas distintas podrian
  // dar la misma firma, aunque es rarisimo)
  if (++contadorRefresco >= 64) { volcarTodo(); return; }

  for (uint8_t pagina = 0; pagina < 8; pagina++) {
    uint16_t f = firmaDe(&gfx::buffer[(uint16_t)pagina * 128]);
    if (f == firmas[pagina]) continue;
    firmas[pagina] = f;
    mandarPagina(pagina);
  }
}

}  // namespace oled
