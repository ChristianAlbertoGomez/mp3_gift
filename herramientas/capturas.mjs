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

// --------------------------------------------------------------- GIF ----
//
// GIF animado de dos colores, armado a mano. El unico pedazo con chiste es
// la compresion LZW, que es la que pide el formato.

function comprimirLZW(indices, bitsMinimos) {
  const limpiar = 1 << bitsMinimos;
  const fin = limpiar + 1;
  let bits = bitsMinimos + 1;
  let siguiente = fin + 1;
  let tabla = new Map();

  const bytes = [];
  let acumulado = 0, nBits = 0;
  function soltar(codigo) {
    acumulado |= codigo << nBits;
    nBits += bits;
    while (nBits >= 8) { bytes.push(acumulado & 0xFF); acumulado >>>= 8; nBits -= 8; }
  }

  soltar(limpiar);
  let prefijo = indices[0];
  for (let i = 1; i < indices.length; i++) {
    const k = indices[i];
    const clave = (prefijo << 8) | k;
    const visto = tabla.get(clave);
    if (visto !== undefined) { prefijo = visto; continue; }
    soltar(prefijo);
    if (siguiente === 4096) {
      soltar(limpiar);
      tabla = new Map();
      siguiente = fin + 1;
      bits = bitsMinimos + 1;
    } else {
      tabla.set(clave, siguiente);
      siguiente++;
      if (siguiente > (1 << bits) && bits < 12) bits++;
    }
    prefijo = k;
  }
  soltar(prefijo);
  soltar(fin);
  if (nBits > 0) bytes.push(acumulado & 0xFF);
  return bytes;
}

/** Los datos comprimidos van en bloques de maximo 255 bytes. */
function enBloques(bytes) {
  const trozos = [];
  for (let i = 0; i < bytes.length; i += 255) {
    const parte = bytes.slice(i, i + 255);
    trozos.push(Buffer.from([parte.length]), Buffer.from(parte));
  }
  trozos.push(Buffer.from([0]));
  return Buffer.concat(trozos);
}

function armarGif(ancho, alto, cuadros, centesimas) {
  const partes = [];
  partes.push(Buffer.from("GIF89a", "ascii"));

  const pantalla = Buffer.alloc(7);
  pantalla.writeUInt16LE(ancho, 0);
  pantalla.writeUInt16LE(alto, 2);
  pantalla[4] = 0xF1;   // hay paleta global, de 4 colores
  partes.push(pantalla);
  partes.push(Buffer.from([
    APAGADO[0], APAGADO[1], APAGADO[2],
    ENCENDIDO[0], ENCENDIDO[1], ENCENDIDO[2],
    0, 0, 0, 0, 0, 0,
  ]));

  // que se repita para siempre
  partes.push(Buffer.from([0x21, 0xFF, 0x0B]));
  partes.push(Buffer.from("NETSCAPE2.0", "ascii"));
  partes.push(Buffer.from([0x03, 0x01, 0x00, 0x00, 0x00]));

  for (const indices of cuadros) {
    const control = Buffer.alloc(8);
    control[0] = 0x21; control[1] = 0xF9; control[2] = 0x04;
    control[3] = 0x04;                      // dejar el cuadro anterior debajo
    control.writeUInt16LE(centesimas, 4);
    control[6] = 0; control[7] = 0;
    partes.push(control);

    const descriptor = Buffer.alloc(10);
    descriptor[0] = 0x2C;
    descriptor.writeUInt16LE(0, 1);
    descriptor.writeUInt16LE(0, 3);
    descriptor.writeUInt16LE(ancho, 5);
    descriptor.writeUInt16LE(alto, 7);
    descriptor[9] = 0;
    partes.push(descriptor);

    partes.push(Buffer.from([2]));          // bits minimos de codigo
    partes.push(enBloques(comprimirLZW(indices, 2)));
  }

  partes.push(Buffer.from([0x3B]));
  return Buffer.concat(partes);
}

/** Convierte el buffer del OLED en los indices de color de un cuadro. */
function cuadroActual(escala) {
  const ancho = g.ANCHO * escala;
  const alto = g.ALTO * escala;
  const indices = new Uint8Array(ancho * alto);
  const lado = escala - 1;
  for (let py = 0; py < g.ALTO; py++) {
    const fila = (py >> 3) * g.ANCHO;
    const mascara = 1 << (py & 7);
    for (let px = 0; px < g.ANCHO; px++) {
      if (!(g.buffer[fila + px] & mascara)) continue;
      for (let dy = 0; dy < lado; dy++) {
        const base = (py * escala + dy) * ancho + px * escala;
        for (let dx = 0; dx < lado; dx++) indices[base + dx] = 1;
      }
    }
  }
  return indices;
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
reiniciar(); hasta(780);  ui.dibujar(); guardar("02-arranque-estrellas");
reiniciar(); hasta(1180); ui.dibujar(); guardar("03-arranque-constelacion");
reiniciar(); hasta(2150); ui.dibujar(); guardar("04-arranque-contorno");
reiniciar(); hasta(2650); ui.dibujar(); guardar("05-arranque-llenado");
reiniciar(); hasta(3150); ui.dibujar(); guardar("06-arranque-latido");
reiniciar(); hasta(5250); ui.dibujar(); guardar("07-arranque-nombre");

// --- menu principal ---
enElMenu(); ui.dibujar(); guardar("08-menu-canciones");
enElMenu(); toca("der"); asentar(); ui.dibujar(); guardar("09-menu-cartas");
enElMenu(); toca("der"); toca("der"); asentar(); ui.dibujar(); guardar("10-menu-ajustes");

// --- canciones ---
enElMenu(); toca("ok"); asentar(); ui.dibujar(); guardar("11-lista-canciones");
enElMenu(); toca("ok"); for (let i = 0; i < 4; i++) toca("der");
asentar(); ui.dibujar(); guardar("12-lista-canciones-abajo");

enElMenu(); toca("ok"); toca("ok"); asentar(20);
ui.est.transcurrido = 71; ui.dibujar(); guardar("13-reproductor");

enElMenu(); toca("ok"); toca("ok"); asentar(20);
toca("der", "repite"); toca("der", "repite"); toca("der", "repite");
asentar(5); ui.dibujar(); guardar("14-volumen");

// --- cancion agregada despues, sin nombre ni duracion conocida ---
enElMenu(12); toca("ok");
for (let i = 0; i < 9; i++) toca("der");
asentar(); ui.dibujar(); guardar("15-lista-con-nuevas");
toca("ok"); asentar(25); ui.dibujar(); guardar("16-reproductor-sin-nombre");

// --- cartas ---
enElMenu(); toca("der"); toca("ok"); asentar();
ui.dibujar(); guardar("17-lista-cartas");
toca("ok"); asentar(25); ui.dibujar(); guardar("18-carta-escribiendose");
asentar(200); ui.dibujar(); guardar("19-carta-completa");

// --- ajustes ---
enElMenu(); toca("der"); toca("der"); toca("ok"); asentar();
ui.dibujar(); guardar("20-ajustes");
toca("ok"); toca("izq"); asentar(10); ui.dibujar(); guardar("21-ajustes-editando");

enElMenu(12); toca("der"); toca("der"); toca("ok"); asentar();
for (let i = 0; i < 4; i++) toca("der");
asentar(); toca("ok"); asentar(); ui.dibujar(); guardar("22-memoria");

enElMenu(); toca("der"); toca("der"); toca("ok"); asentar();
for (let i = 0; i < 5; i++) toca("der");
asentar(); toca("ok"); asentar(); ui.dibujar(); guardar("23-acerca-de");

// --- la animacion de encendido completa, en GIF ---
// 20 cuadros por segundo, que es mas o menos lo que da el aparato real
// mientras dibuja la animacion.
{
  const ESCALA_GIF = 3;
  const MS_POR_CUADRO = 50;
  const cuadros = [];
  reiniciar();
  for (let t = 0; t <= 6100; t += MS_POR_CUADRO) {
    hasta(t);
    ui.dibujar();
    cuadros.push(cuadroActual(ESCALA_GIF));
  }
  const gif = armarGif(g.ANCHO * ESCALA_GIF, g.ALTO * ESCALA_GIF, cuadros,
                       MS_POR_CUADRO / 10);
  writeFileSync(join(SALIDA, "arranque.gif"), gif);
  console.log("  arranque.gif  (" + cuadros.length + " cuadros, "
              + Math.round(gif.length / 1024) + " KB)");
}

console.log("Listo.");
