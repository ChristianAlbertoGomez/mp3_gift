#include "dfplayer.h"
#include <SoftwareSerial.h>
#include "config.h"

namespace df {

static SoftwareSerial puerto(PIN_DF_RX, PIN_DF_TX);

static void mandar(uint8_t cmd, uint8_t dh, uint8_t dl) {
  // suma de verificacion: el negado de la suma de los 6 bytes de en medio
  int16_t suma = -(0xFF + 0x06 + cmd + 0x00 + dh + dl);
  uint8_t trama[10] = {
    0x7E, 0xFF, 0x06, cmd, 0x00, dh, dl,
    (uint8_t)(suma >> 8), (uint8_t)(suma & 0xFF), 0xEF,
  };
  puerto.write(trama, 10);
  // el modulo necesita un respiro entre ordenes o se las come
  delay(25);
}

void iniciar() {
  puerto.begin(9600);
#if USAR_PIN_BUSY
  pinMode(PIN_DF_BUSY, INPUT_PULLUP);
#endif
  delay(600);          // el DFPlayer tarda en arrancar y leer la microSD
  mandar(0x3F, 0x00, 0x02);   // inicializar, fuente = microSD
  delay(200);
}

void reproducirCarpeta(uint8_t carpeta, uint8_t pista) { mandar(0x0F, carpeta, pista); }
void pausar()   { mandar(0x0E, 0x00, 0x00); }
void reanudar() { mandar(0x0D, 0x00, 0x00); }
void detener()  { mandar(0x16, 0x00, 0x00); }
void volumen(uint8_t v)     { if (v > 30) v = 30; mandar(0x06, 0x00, v); }
void ecualizador(uint8_t e) { if (e > 5) e = 5;  mandar(0x07, 0x00, e); }

// Solo confiamos en el pin BUSY despues de verlo bajar al menos una vez.
static bool busyVisto = false;

void vigilar() {
#if USAR_PIN_BUSY
  if (digitalRead(PIN_DF_BUSY) == LOW) busyVisto = true;
#endif
}

bool busyConfiable() { return busyVisto; }

bool ocupado() {
#if USAR_PIN_BUSY
  if (!busyVisto) return true;              // todavia no sabemos si hay cable
  return digitalRead(PIN_DF_BUSY) == LOW;   // BUSY esta en bajo mientras suena
#else
  return true;
#endif
}

int16_t consultarCantidad(uint8_t carpeta) {
  while (puerto.available()) puerto.read();   // tirar lo que haya quedado
  mandar(0x4E, 0x00, carpeta);

  uint8_t trama[10];
  uint8_t n = 0;
  uint32_t limite = millis() + 300;
  while ((int32_t)(millis() - limite) < 0) {
    if (!puerto.available()) continue;
    uint8_t b = puerto.read();
    if (n == 0 && b != 0x7E) continue;        // esperando el inicio de trama
    trama[n++] = b;
    if (n < 10) continue;
    n = 0;
    if (trama[1] != 0xFF || trama[2] != 0x06 || trama[9] != 0xEF) continue;
    if (trama[3] != 0x4E) continue;           // es otra respuesta, la saltamos
    return (int16_t)(((uint16_t)trama[5] << 8) | trama[6]);
  }
  return -1;
}

}  // namespace df
