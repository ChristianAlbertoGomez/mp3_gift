// Lectura de los tres botones, con antirrebote y pulsacion larga.
//
// Misma logica que la del simulador:
//   soltar antes de 400 ms            -> CORTO
//   OK sostenido 550 ms               -> LARGO  (sirve de "atras")
//   izq/der sostenidos desde 400 ms   -> REPITE cada 160 ms (volumen)
#pragma once
#include <Arduino.h>

#define BOTON_IZQ 0
#define BOTON_DER 1
#define BOTON_OK  2

#define PULSO_CORTO  0
#define PULSO_LARGO  1
#define PULSO_REPITE 2

namespace botones {

void iniciar();

/** Llamar en cada vuelta del loop. Devuelve true si hubo un evento nuevo. */
bool leer(uint8_t* boton, uint8_t* tipo);

/** Milisegundos desde la ultima vez que se toco algo (para dormir). */
uint32_t inactividad();

}  // namespace botones
