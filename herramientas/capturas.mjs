// Genera las capturas de pantalla del README.
//
// No usa navegador: importa los mismos modulos que el simulador y dibuja en
// el mismo buffer de 128x64, asi que las imagenes salen de la misma logica
// que corre en el aparato. El PNG se arma a mano con zlib, que ya viene con
// Node, para no depender de ninguna libreria.
//
// Uso:  node herramientas/capturas.mjs

import { deflateSync } from "node:zlib";
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

import * as g from "../simulador/js/gfx.js";
import * as ui from "../simulador/js/ui.js";

const RAIZ = join(dirname(fileURLToPath(import.meta.url)), "..");
const SALIDA = join(RAIZ, "docs", "capturas");

const ESCALA = 4;          // cada pixel del OLED mide 4x4 en la imagen
const HUECO = 1;           // separacion entre pixeles, como se ve de cerca
const ENCENDIDO = [0x8f, 0xe9, 0xff];
const APAGADO = [0x06, 0x09, 0x0e];

// --------------------------------------------------------------- PNG -----

const TABLA_CRC = (() => {
  const t = new Int32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1;
    t[n] = c;
  }
  return t;
})();

function crc32(buf) {
  let c = 0xFFFFFFFF;
  for (let i = 0; i < buf.length; i++) c = TABLA_CRC[(c ^ buf[i]) & 0xFF] ^ (c >>> 8);
  return (c ^ 0xFFFFFFFF) >>> 0;
}

function trozo(tipo, datos) {
  const largo = Buffer.alloc(4);
  largo.writeUInt32BE(datos.length);
  const cuerpo = Buffer.concat([Buffer.from(tipo, "ascii"), datos]);
  const crc = Buffer.alloc(4);
  crc.writeUInt32BE(crc32(cuerpo));
  return Buffer.concat([largo, cuerpo, crc]);
}

/** rgb: Buffer de ancho*alto*3 */
function armarPng(ancho, alto, rgb) {
  const cabecera = Buffer.alloc(13);
  cabecera.writeUInt32BE(ancho, 0);
  cabecera.writeUInt32BE(alto, 4);
  cabecera[8] = 8;    // bits por canal
  cabecera[9] = 2;    // color: RGB
  // 10, 11, 12 = compresion, filtro e interlazado, todos en cero

  // cada renglon lleva adelante un byte de filtro (0 = sin filtro)
  const crudo = Buffer.alloc(alto * (1 + ancho * 3));
  for (let y = 0; y < alto; y++) {
    const destino = y * (1 + ancho * 3);
    crudo[destino] = 0;
    rgb.copy(crudo, destino + 1, y * ancho * 3, (y + 1) * ancho * 3);
  }

  return Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A]),
    trozo("IHDR", cabecera),
    trozo("IDAT", deflateSync(crudo, { level: 9 })),
    trozo("IEND", Buffer.alloc(0)),
  ]);
}

/** Convierte el buffer del OLED en un PNG con pinta de pantalla real. */
function guardar(nombre) {
  const ancho = g.ANCHO * ESCALA;
  const alto = g.ALTO * ESCALA;
  const rgb = Buffer.alloc(ancho * alto * 3);
  for (let i = 0; i < ancho * alto; i++) {
    rgb[i * 3] = APAGADO[0];
    rgb[i * 3 + 1] = APAGADO[1];
    rgb[i * 3 + 2] = APAGADO[2];
  }
  const lado = ESCALA - HUECO;
  for (let py = 0; py < g.ALTO; py++) {
    const fila = (py >> 3) * g.ANCHO;
    const mascara = 1 << (py & 7);
    for (let px = 0; px < g.ANCHO; px++) {
      if (!(g.buffer[fila + px] & mascara)) continue;
      for (let dy = 0; dy < lado; dy++) {
        for (let dx = 0; dx < lado; dx++) {
          const i = ((py * ESCALA + dy) * ancho + px * ESCALA + dx) * 3;
          rgb[i] = ENCENDIDO[0];
          rgb[i + 1] = ENCENDIDO[1];
          rgb[i + 2] = ENCENDIDO[2];
        }
      }
    }
  }
  const ruta = join(SALIDA, nombre + ".png");
  writeFileSync(ruta, armarPng(ancho, alto, rgb));
  console.log("  " + nombre + ".png");
}

// ------------------------------------------------- manejar la interfaz ---

// Un DFPlayer de mentiras, igual que el del simulador.
let relojFalso = 0;
const audio = {
  durReal: 0, tocado: 0, sonando: false,
  reproducirPista(n) {
    this.durReal = 300; this.tocado = 0; this.sonando = true;
  },
  pausar() { this.sonando = false; },
  reanudar() { this.sonando = true; },
  ponerVolumen() {}, ponerEcualizador() {}, ponerBrillo() {},
  ocupado() { return this.sonando; },
};
ui.conectarAudio(audio);

const PASO = 33;

function reiniciar(totalCanciones = 8) {
  ui.est.tiempo = 0;
  ui.est.tPantalla = 0;
  ui.est.tMarquesina = 0;
  ui.est.pantalla = ui.PANTALLA.ARRANQUE;
  ui.est.menuSel = 0; ui.est.menuSelAnim = 0;
  ui.est.selCancion = 0; ui.est.selCarta = 0; ui.est.selAjuste = 0;
  ui.est.editandoAjuste = false;
  ui.est.desplazamiento = 0; ui.est.desplazamientoObj = 0;
  ui.est.resalte = 0; ui.est.resalteObj = 0;
  ui.est.reproduciendo = false; ui.est.transcurrido = 0;
  ui.est.overlayVolHasta = -99999;
  ui.est.transicionHasta = -99999;
  ui.est.lectorLinea = 0; ui.est.lectorLineaObj = 0; ui.est.lectorRevelado = 0;
  ui.ponerTotalCanciones(totalCanciones);
  relojFalso = 0;
}

/** Avanza el reloj hasta cierto milisegundo del arranque. */
function hasta(ms) {
  while (ui.est.tiempo + PASO <= ms) avanzar(PASO);
  const resto = ms - ui.est.tiempo;
  if (resto > 0) avanzar(resto);
}

function avanzar(dt) {
  relojFalso += dt;
  if (audio.sonando) audio.tocado += dt;
  ui.actualizar(dt);
}

/** Salta la animacion y deja la interfaz en el menu, ya asentada. */
function enElMenu(totalCanciones = 8) {
  reiniciar(totalCanciones);
  ui.est.pantalla = ui.PANTALLA.MENU;
  ui.est.tiempo = 7000;
  ui.est.transicionHasta = -99999;
  asentar();
}

function toca(boton, tipo = "corto") { ui.evento(boton, tipo); }

function asentar(cuadros = 45) {
  for (let i = 0; i < cuadros; i++) avanzar(PASO);
  ui.est.transicionHasta = -99999;
}

// ------------------------------------------------------------- capturas --

mkdirSync(SALIDA, { recursive: true });
console.log("Generando capturas en docs/capturas/ ...");

// --- animacion de encendido ---
reiniciar(); hasta(300);  ui.dibujar(); guardar("01-arranque-encendido");
reiniciar(); hasta(900);  ui.dibujar(); guardar("02-arranque-estrellas");
reiniciar(); hasta(2150); ui.dibujar(); guardar("03-arranque-contorno");
reiniciar(); hasta(2650); ui.dibujar(); guardar("04-arranque-llenado");
reiniciar(); hasta(3150); ui.dibujar(); guardar("05-arranque-latido");
reiniciar(); hasta(5250); ui.dibujar(); guardar("06-arranque-nombre");

// --- menu principal ---
enElMenu(); ui.dibujar(); guardar("07-menu-canciones");
enElMenu(); toca("der"); asentar(); ui.dibujar(); guardar("08-menu-cartas");
enElMenu(); toca("der"); toca("der"); asentar(); ui.dibujar(); guardar("09-menu-ajustes");

// --- canciones ---
enElMenu(); toca("ok"); asentar(); ui.dibujar(); guardar("10-lista-canciones");
enElMenu(); toca("ok"); for (let i = 0; i < 4; i++) toca("der");
asentar(); ui.dibujar(); guardar("11-lista-canciones-abajo");

enElMenu(); toca("ok"); toca("ok"); asentar(20);
ui.est.transcurrido = 71; ui.dibujar(); guardar("12-reproductor");

enElMenu(); toca("ok"); toca("ok"); asentar(20);
toca("der", "repite"); toca("der", "repite"); toca("der", "repite");
asentar(5); ui.dibujar(); guardar("13-volumen");

// --- cancion agregada despues, sin nombre ni duracion conocida ---
enElMenu(12); toca("ok");
for (let i = 0; i < 9; i++) toca("der");
asentar(); ui.dibujar(); guardar("14-lista-con-nuevas");
toca("ok"); asentar(25); ui.dibujar(); guardar("15-reproductor-sin-nombre");

// --- cartas ---
enElMenu(); toca("der"); toca("ok"); asentar();
ui.dibujar(); guardar("16-lista-cartas");
toca("ok"); asentar(25); ui.dibujar(); guardar("17-carta-escribiendose");
asentar(200); ui.dibujar(); guardar("18-carta-completa");

// --- ajustes ---
enElMenu(); toca("der"); toca("der"); toca("ok"); asentar();
ui.dibujar(); guardar("19-ajustes");
toca("ok"); toca("izq"); asentar(10); ui.dibujar(); guardar("20-ajustes-editando");

enElMenu(12); toca("der"); toca("der"); toca("ok"); asentar();
for (let i = 0; i < 4; i++) toca("der");
asentar(); toca("ok"); asentar(); ui.dibujar(); guardar("21-memoria");

enElMenu(); toca("der"); toca("der"); toca("ok"); asentar();
for (let i = 0; i < 5; i++) toca("der");
asentar(); toca("ok"); asentar(); ui.dibujar(); guardar("22-acerca-de");

console.log("Listo.");
