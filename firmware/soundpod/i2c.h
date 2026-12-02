// I2C minimo por hardware (modulo TWI del ATmega328P).
//
// Se usa en vez de la libreria Wire porque Wire reserva unos 165 bytes de
// RAM en buffers que aqui no sirven de nada: a la pantalla solo le
// escribimos, nunca le leemos. En un chip con 2 KB eso es mucho.
//
// Todas las esperas tienen tope, asi que si la pantalla no esta conectada
// el aparato sigue funcionando en vez de quedarse colgado.
#pragma once
#include <Arduino.h>

namespace i2c {

void iniciar(uint32_t velocidad);
bool comenzar(uint8_t direccion);   // START + direccion en modo escritura
bool escribir(uint8_t dato);
void parar();

}  // namespace i2c
