// ARCHIVO GENERADO por herramientas/generar.py.
// No lo edites a mano: edita contenido/contenido.json y vuelve
// a correr el generador.

#pragma once
#include <Arduino.h>

#define TOTAL_CANCIONES 8
#define TOTAL_CARTAS    3

const char TXT_PARA[]   PROGMEM = "Sarah";
const char TXT_DE[]     PROGMEM = "Camila";
const char TXT_FRASE[]  PROGMEM = "con todo el corazon";

#define VOLUMEN_INICIAL     18
#define ECUALIZADOR_INICIAL 0

const char CAN_T00[] PROGMEM = "La Primera Vez";
const char CAN_A00[] PROGMEM = "Nuestra cancion";
const char CAN_T01[] PROGMEM = "Nubes de Algodon";
const char CAN_A01[] PROGMEM = "Para manejar de noche";
const char CAN_T02[] PROGMEM = "Te Pienso";
const char CAN_A02[] PROGMEM = "Cuando no estas";
const char CAN_T03[] PROGMEM = "Baile de Cocina";
const char CAN_A03[] PROGMEM = "Un martes cualquiera";
const char CAN_T04[] PROGMEM = "Carta Abierta";
const char CAN_A04[] PROGMEM = "Lo que no supe decir";
const char CAN_T05[] PROGMEM = "Volver a Empezar";
const char CAN_A05[] PROGMEM = "Por si acaso";
const char CAN_T06[] PROGMEM = "Cafe de las 7";
const char CAN_A06[] PROGMEM = "Rutina favorita";
const char CAN_T07[] PROGMEM = "Buenas Noches";
const char CAN_A07[] PROGMEM = "Para dormir";

struct Cancion { const char* titulo; const char* artista; uint16_t duracion; };
const Cancion CANCIONES[TOTAL_CANCIONES] PROGMEM = {
  { CAN_T00, CAN_A00, 214 },
  { CAN_T01, CAN_A01, 187 },
  { CAN_T02, CAN_A02, 243 },
  { CAN_T03, CAN_A03, 168 },
  { CAN_T04, CAN_A04, 231 },
  { CAN_T05, CAN_A05, 199 },
  { CAN_T06, CAN_A06, 176 },
  { CAN_T07, CAN_A07, 258 },
};

const char CAR_T00[] PROGMEM = "Lee esto primero";
const char CAR_X00[] PROGMEM = "Te hice esto porque queria darte algo que no se pudiera comprar. Cada cancion que esta aqui adentro es un pedacito de algo que vivimos. Dale al boton y escuchalas en orden, estan puestas asi a proposito.";
const char CAR_T01[] PROGMEM = "Lo que me gusta de ti";
const char CAR_X01[] PROGMEM = "Como te ries cuando algo te da mucha pena. Que cantas mal y aun asi cantas. La forma en que escuchas de verdad. Que me haces querer ser alguien mejor sin pedirmelo nunca.";
const char CAR_T02[] PROGMEM = "Para un dia gris";
const char CAR_X02[] PROGMEM = "Si estas leyendo esto es porque hoy no fue facil. Respira. Esto tambien pasa. Y aunque yo no este ahi en este momento, este aparatito si, y lo hice pensando exactamente en este dia.";

struct Carta { const char* titulo; const char* texto; };
const Carta CARTAS[TOTAL_CARTAS] PROGMEM = {
  { CAR_T00, CAR_X00 },
  { CAR_T01, CAR_X01 },
  { CAR_T02, CAR_X02 },
};