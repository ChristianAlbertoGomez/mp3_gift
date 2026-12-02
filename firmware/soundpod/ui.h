// Interfaz del Soundpod. Gemela de simulador/js/ui.js.
#pragma once
#include <Arduino.h>
#include "botones.h"

namespace ui {

enum Pantalla : uint8_t {
  P_ARRANQUE = 0, P_MENU, P_CANCIONES, P_REPRODUCTOR,
  P_CARTAS, P_LECTOR, P_AJUSTES, P_MEMORIA, P_ACERCA,
};

void iniciar();
void evento(uint8_t boton, uint8_t tipo);
void actualizar(uint16_t dt);
void dibujar();

Pantalla pantallaActual();
uint8_t brilloActual();      // 0..3, para el contraste del OLED
bool hayCambiosPorGuardar();
void guardarAjustes();

}  // namespace ui
