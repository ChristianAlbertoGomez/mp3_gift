// Configuracion del Soundpod: pines y opciones.
// Este es el unico archivo del firmware que normalmente hay que tocar.
#pragma once
#include <Arduino.h>

// --------------------------------------------------------------- botones --
// Van a GND; se usa la resistencia interna de pull-up, asi que no hace falta
// ninguna resistencia externa.
#define PIN_IZQ   2
#define PIN_OK    3
#define PIN_DER   4

// ------------------------------------------------------------- DFPlayer ---
// OJO: el pin TX del Arduino va al RX del DFPlayer CON UNA RESISTENCIA DE
// 1 kohm en medio. Sin ella se mete ruido y se oyen chasquidos.
#define PIN_DF_RX 10   // va al TX del DFPlayer (opcional, casi no se usa)
#define PIN_DF_TX 11   // va al RX del DFPlayer, con la resistencia de 1k
#define PIN_DF_BUSY 5  // pin BUSY del DFPlayer: esta en bajo mientras suena
#define USAR_PIN_BUSY 1

// --------------------------------------------------------------- pantalla -
#define OLED_DIRECCION 0x3C    // casi todos los modulos de 0.96" usan esta
// Velocidad del bus I2C. A 8 MHz el maximo seguro son unos 200 kHz; si tu
// Pro Mini es el de 16 MHz puedes subirlo a 400000 y la pantalla ira al doble.
#define OLED_VELOCIDAD 200000L

// El firmware trae su propio controlador de I2C, que gasta ~216 bytes menos
// de RAM que la libreria Wire. Si la pantalla se queda en negro y ya revisaste
// el cableado y la direccion, pon esto en 1 para usar Wire y salir de dudas:
// si con Wire si prende, el problema es el controlador propio; si tampoco,
// es el cableado.
#define USAR_WIRE 0

// ----------------------------------------------------------------- pila ---
// Divisor de voltaje opcional: dos resistencias iguales (100k) entre el
// positivo de la bateria y GND, con el punto de en medio a A0.
#define PIN_PILA A0
#define MEDIR_PILA 0           // ponlo en 1 si cableaste el divisor
#define PILA_VACIA_MV 3300
#define PILA_LLENA_MV 4150

// ------------------------------------------------------------- opciones ---
#define SALTAR_ARRANQUE 0      // 1 = sin animacion de encendido (para probar)
#define CARPETA_SD 1           // carpeta de la microSD: 01
#define GUARDAR_AJUSTES 1      // recordar volumen y demas al apagar
