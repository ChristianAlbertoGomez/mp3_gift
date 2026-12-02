#include "i2c.h"

namespace i2c {

// Tope de vueltas esperando al modulo TWI. A 8 MHz, un byte a 200 kHz tarda
// unos 45 us; 2000 vueltas son de sobra y evitan quedarse colgado.
static const uint16_t TOPE = 2000;

static bool esperar() {
  uint16_t n = TOPE;
  while (!(TWCR & _BV(TWINT))) {
    if (--n == 0) return false;
  }
  return true;
}

void iniciar(uint32_t velocidad) {
  // resistencias internas de subida, por si el modulo no trae las suyas
  PORTC |= _BV(PC4) | _BV(PC5);     // A4 = SDA, A5 = SCL
  TWSR = 0;                         // sin divisor
  uint32_t valor = ((F_CPU / velocidad) - 16) / 2;
  TWBR = (valor > 255) ? 255 : (uint8_t)valor;
  TWCR = _BV(TWEN);
}

bool comenzar(uint8_t direccion) {
  TWCR = _BV(TWINT) | _BV(TWSTA) | _BV(TWEN);
  if (!esperar()) return false;
  uint8_t estado = TWSR & 0xF8;
  if (estado != 0x08 && estado != 0x10) return false;   // START / START repetido

  TWDR = direccion << 1;            // bit 0 en cero = escritura
  TWCR = _BV(TWINT) | _BV(TWEN);
  if (!esperar()) return false;
  return (TWSR & 0xF8) == 0x18;     // la pantalla contesto
}

bool escribir(uint8_t dato) {
  TWDR = dato;
  TWCR = _BV(TWINT) | _BV(TWEN);
  if (!esperar()) return false;
  return (TWSR & 0xF8) == 0x28;
}

void parar() {
  TWCR = _BV(TWINT) | _BV(TWSTO) | _BV(TWEN);
  uint16_t n = TOPE;
  while ((TWCR & _BV(TWSTO)) && --n) { }
}

}  // namespace i2c
