/*
 * SOUNDPOD  -  reproductor de MP3 con pantalla OLED
 * --------------------------------------------------
 * Arduino Pro Mini + DFPlayer Mini + OLED SSD1306 128x64 + bateria de litio.
 *
 * No necesita instalar NINGUNA libreria: todo lo que usa (Wire, EEPROM,
 * SoftwareSerial) ya viene con el Arduino IDE.
 *
 * Para personalizarlo NO se toca este codigo: se edita
 * contenido/contenido.json y se corre  python herramientas/generar.py
 *
 * Los pines estan en config.h.
 */

#include "config.h"
#include "gfx.h"
#include "oled.h"
#include "dfplayer.h"
#include "botones.h"
#include "ui.h"

// A los cuantos milisegundos sin tocar nada se apaga la pantalla.
// El audio sigue sonando; cualquier boton la vuelve a encender.
static const uint32_t MS_APAGAR_PANTALLA = 45000;

// Niveles de contraste para los cuatro brillos del menu de ajustes.
static const uint8_t CONTRASTES[4] = { 8, 60, 150, 255 };

static uint32_t ultimoCuadro = 0;
static uint32_t cambioPendienteDesde = 0;
static uint8_t brilloAplicado = 255;
static bool pantallaEncendida = true;

void setup() {
  botones::iniciar();
  oled::iniciar();
  df::iniciar();
  ui::iniciar();          // carga los ajustes guardados y se los pasa al DFPlayer

  brilloAplicado = ui::brilloActual();
  oled::contraste(CONTRASTES[brilloAplicado]);

  gfx::limpiar();
  oled::volcarTodo();
  ultimoCuadro = millis();
}

void loop() {
  uint32_t ahora = millis();
  uint32_t transcurrido = ahora - ultimoCuadro;
  if (transcurrido < 1) return;
  if (transcurrido > 200) transcurrido = 200;   // por si algo tardo de mas
  ultimoCuadro = ahora;

  df::vigilar();   // comprueba si el pin BUSY esta cableado y si suena algo

  // --- botones ---
  uint8_t boton, tipo;
  while (botones::leer(&boton, &tipo)) {
    if (!pantallaEncendida) {
      // el primer toque solo despierta la pantalla
      pantallaEncendida = true;
      oled::encender(true);
      oled::volcarTodo();
      continue;
    }
    ui::evento(boton, tipo);
    if (ui::hayCambiosPorGuardar() && cambioPendienteDesde == 0)
      cambioPendienteDesde = ahora;
  }

  // --- logica y dibujo ---
  ui::actualizar((uint16_t)transcurrido);

  if (pantallaEncendida) {
    ui::dibujar();
    oled::volcar();

    uint8_t b = ui::brilloActual();
    if (b != brilloAplicado) {
      brilloAplicado = b;
      oled::contraste(CONTRASTES[b]);
    }
  }

  // --- apagar la pantalla si nadie la usa ---
  if (pantallaEncendida && ui::pantallaActual() != ui::P_ARRANQUE &&
      botones::inactividad() > MS_APAGAR_PANTALLA) {
    pantallaEncendida = false;
    oled::encender(false);
  }

  // --- guardar los ajustes un ratito despues del ultimo cambio ---
  // (asi no se desgasta la EEPROM moviendo el volumen)
  if (cambioPendienteDesde && (ahora - cambioPendienteDesde) > 3000) {
    ui::guardarAjustes();
    cambioPendienteDesde = 0;
  }
  if (ui::hayCambiosPorGuardar() && cambioPendienteDesde == 0)
    cambioPendienteDesde = ahora;
}
