#include "botones.h"
#include "config.h"

namespace botones {

static const uint8_t PINES[3] = { PIN_IZQ, PIN_DER, PIN_OK };

static const uint16_t MS_ANTIRREBOTE = 25;
static const uint16_t MS_CORTO_MAX   = 400;
static const uint16_t MS_LARGO       = 550;
static const uint16_t MS_REPETICION  = 160;

struct Estado {
  bool abajo;
  bool crudo;
  uint32_t tCambio;
  uint32_t t0;
  uint32_t tRepite;
  bool yaEmitio;
};

static Estado est[3];
static uint32_t ultimaActividad = 0;

// cola chiquita de eventos (basta con 4)
static uint8_t colaBoton[4], colaTipo[4];
static uint8_t colaEntra = 0, colaSale = 0;

static void encolar(uint8_t boton, uint8_t tipo) {
  uint8_t sig = (colaEntra + 1) & 3;
  if (sig == colaSale) return;   // llena: se descarta, no pasa nada
  colaBoton[colaEntra] = boton;
  colaTipo[colaEntra] = tipo;
  colaEntra = sig;
}

void iniciar() {
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(PINES[i], INPUT_PULLUP);
    Estado inicial = { false, false, 0, 0, 0, false };
    est[i] = inicial;
  }
  ultimaActividad = millis();
}

bool leer(uint8_t* boton, uint8_t* tipo) {
  uint32_t ahora = millis();

  for (uint8_t i = 0; i < 3; i++) {
    Estado& e = est[i];
    bool crudo = (digitalRead(PINES[i]) == LOW);

    if (crudo != e.crudo) { e.crudo = crudo; e.tCambio = ahora; }

    if (crudo != e.abajo && (ahora - e.tCambio) >= MS_ANTIRREBOTE) {
      e.abajo = crudo;
      ultimaActividad = ahora;
      if (crudo) {
        e.t0 = ahora;
        e.yaEmitio = false;
        e.tRepite = ahora + MS_CORTO_MAX;
      } else if (!e.yaEmitio) {
        encolar(i, PULSO_CORTO);
      }
    }

    if (e.abajo) {
      uint32_t sostenido = ahora - e.t0;
      if (i == BOTON_OK) {
        if (!e.yaEmitio && sostenido >= MS_LARGO) {
          e.yaEmitio = true;
          encolar(i, PULSO_LARGO);
        }
      } else if (sostenido >= MS_CORTO_MAX && ahora >= e.tRepite) {
        e.yaEmitio = true;
        e.tRepite = ahora + MS_REPETICION;
        encolar(i, PULSO_REPITE);
      }
      ultimaActividad = ahora;
    }
  }

  if (colaSale == colaEntra) return false;
  *boton = colaBoton[colaSale];
  *tipo = colaTipo[colaSale];
  colaSale = (colaSale + 1) & 3;
  return true;
}

uint32_t inactividad() { return millis() - ultimaActividad; }

}  // namespace botones
