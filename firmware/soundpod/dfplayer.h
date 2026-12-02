// Controlador minimo del DFPlayer Mini.
//
// No usa la libreria DFRobot a proposito: el modulo solo entiende tramas de
// 10 bytes y escribirlas a mano nos ahorra mas de 1 KB de programa y un buen
// pedazo de RAM, que en un Pro Mini se agradecen.
//
// Trama:  7E FF 06 CMD 00 DH DL CKH CKL EF
#pragma once
#include <Arduino.h>

namespace df {

void iniciar();
void reproducirCarpeta(uint8_t carpeta, uint8_t pista);  // 0x0F
void pausar();                                           // 0x0E
void reanudar();                                         // 0x0D
void detener();                                          // 0x16
void volumen(uint8_t v);                                 // 0x06  (0..30)
void ecualizador(uint8_t e);                             // 0x07  (0..5)

/**
 * Cuantos archivos hay de verdad en la carpeta. Asi Camila puede copiar
 * canciones nuevas a la microSD sin volver a programar el Arduino.
 * Devuelve -1 si el modulo no contesta (p. ej. si el cable de TX del
 * DFPlayer al pin D10 no esta puesto).
 */
int16_t consultarCantidad(uint8_t carpeta);              // 0x4E

/** Llamar seguido desde el loop: vigila el pin BUSY. */
void vigilar();

/**
 * true mientras el modulo esta tocando algo.
 *
 * Mientras no hayamos visto NUNCA el pin BUSY en bajo, devuelve siempre
 * true. Es a proposito: si ese cable no esta puesto, el pin se queda en
 * alto y sin esta precaucion el firmware creeria que toda cancion termina
 * a los dos segundos.
 */
bool ocupado();

/** true una vez que comprobamos que el pin BUSY si esta cableado. */
bool busyConfiable();

}  // namespace df
