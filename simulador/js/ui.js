// Interfaz del Soundpod: pantallas, navegacion y animacion de arranque.
//
// Gemelo de firmware/soundpod/ui.cpp. Si cambias algo aqui, cambialo alla
// (y al reves). Las dos versiones estan escritas con la misma estructura y
// los mismos nombres a proposito, para que comparar sea facil.

import * as g from "./gfx.js";
import { COR_CONTORNO, COR_TRAMOS, COR_PUNTOS, COR_Y0, COR_ALTO } from "./corazon.js";
import {
  PARA, DE, FRASE, CANCIONES, CARTAS, VOLUMEN_INICIAL, ECUALIZADOR_INICIAL,
} from "./contenido.js";

// ------------------------------------------------------------- constantes --

export const PANTALLA = {
  ARRANQUE: 0,
  MENU: 1,
  CANCIONES: 2,
  REPRODUCTOR: 3,
  CARTAS: 4,
  LECTOR: 5,
  AJUSTES: 6,
  MEMORIA: 7,
  ACERCA: 8,
};

// En el aparato de verdad esto se mide con los simbolos del enlazador.
// Aqui es el numero que reporta el compilador al armar el firmware.
const RAM_LIBRE_SIMULADA = 561;
const MAX_CANCIONES = 99;   // limite del DFPlayer por carpeta

const BARRA_ALTO = 13;        // alto de la barra de estado
const FILA_ALTO = 12;         // alto de cada renglon de las listas
const FILAS_VISIBLES = 4;
const LISTA_Y = 15;

const MS_PULSO_LARGO = 550;   // a partir de aqui, mantener = "atras"
const MS_REPETICION = 160;    // cada cuanto repite un boton mantenido

const DUR_TRANSICION = 220;
const DUR_OVERLAY_VOL = 1100;

const NOMBRES_EQ = ["Normal", "Pop", "Rock", "Jazz", "Clasico", "Bajos"];
const NOMBRES_REPETIR = ["No", "Una", "Todas"];
const NOMBRES_BRILLO = ["Bajo", "Medio", "Alto", "Maximo"];

const AJUSTES = [
  { nombre: "Volumen", tipo: "barra", max: 30 },
  { nombre: "Ecualizador", tipo: "lista", opciones: NOMBRES_EQ },
  { nombre: "Repetir", tipo: "lista", opciones: NOMBRES_REPETIR },
  { nombre: "Brillo", tipo: "lista", opciones: NOMBRES_BRILLO },
  { nombre: "Memoria", tipo: "accion" },
  { nombre: "Acerca de", tipo: "accion" },
];

const MENU_ITEMS = [
  { icono: "nota", nombre: "Canciones" },
  { icono: "carta", nombre: "Cartas" },
  { icono: "engrane", nombre: "Ajustes" },
];

// ------------------------------------------------------------------ estado --

export const est = {
  pantalla: PANTALLA.ARRANQUE,
  tiempo: 0,              // ms desde que encendio
  tPantalla: 0,           // ms desde que entro a la pantalla actual
  tMarquesina: 0,         // se reinicia al cambiar de renglon o de pantalla

  menuSel: 0,
  menuSelAnim: 0,         // posicion suavizada del carrusel

  selCancion: 0,
  selCarta: 0,
  selAjuste: 0,
  editandoAjuste: false,

  desplazamiento: 0,      // scroll de la lista, en pixeles
  desplazamientoObj: 0,

  resalte: 0,             // posicion suavizada del recuadro de seleccion
  resalteObj: 0,

  pista: 0,               // indice 0..n-1
  reproduciendo: false,
  transcurrido: 0,        // segundos de la pista actual

  volumen: VOLUMEN_INICIAL,
  ecualizador: ECUALIZADOR_INICIAL,
  repetir: 2,
  brillo: 2,

  lectorLinea: 0,
  lectorLineaObj: 0,
  lectorRevelado: 0,      // caracteres mostrados (efecto maquina de escribir)

  overlayVolHasta: -99999,
  transicionHasta: -99999,
  ignorarBusyHasta: 0,
  arranqueTerminado: false,

  barras: new Array(16).fill(0),
  barrasObj: new Array(16).fill(0),
  tBarras: 0,
};

let audio = null;
export function conectarAudio(a) { audio = a; }

// Cuantas canciones hay en la microSD. Se le pregunta al DFPlayer al
// arrancar, asi que se pueden copiar canciones nuevas a la tarjeta sin
// volver a programar el Arduino. Si el modulo no contesta, se usan las
// que vienen en el JSON.
let nCanciones = CANCIONES.length;
export function ponerTotalCanciones(n) {
  nCanciones = Math.max(1, Math.min(99, n));
  if (est.pista >= nCanciones) est.pista = 0;
  if (est.selCancion >= nCanciones) est.selCancion = 0;
}
export const totalCanciones = () => nCanciones;

/** Las canciones del JSON tienen nombre; las agregadas despues, no. */
function nombreCancion(i) {
  return i < CANCIONES.length ? CANCIONES[i].titulo
                              : "Cancion " + dosDigitos(i + 1);
}
function artistaCancion(i) {
  return i < CANCIONES.length ? CANCIONES[i].artista : "Sin nombre";
}
/** 0 = no sabemos cuanto dura. */
function duracionCancion(i) {
  return i < CANCIONES.length ? CANCIONES[i].duracion : 0;
}

// ------------------------------------------------------------- utilidades --

const lim = (v, a, b) => (v < a ? a : v > b ? b : v);

/** Progreso 0..1 entre dos instantes. */
function t01(t, ini, fin) {
  if (t <= ini) return 0;
  if (t >= fin) return 1;
  return (t - ini) / (fin - ini);
}

// Curvas de suavizado. Solo multiplicaciones: el Arduino no tiene unidad
// de coma flotante y un pow() o un exp() le cuestan carisimo.
function suaveSalida(t) { const u = 1 - t; return 1 - u * u * u; }
function suaveEntrada(t) { return t * t * t; }
function suave(t) {
  if (t < 0.5) return 4 * t * t * t;
  const u = -2 * t + 2;
  return 1 - (u * u * u) / 2;
}

/** Acerca un valor a su objetivo. Retardo de primer orden, sin exponenciales. */
function acercar(actual, objetivo, dt, tau) {
  let k = dt / tau;
  if (k > 1) k = 1;
  const v = actual + (objetivo - actual) * k;
  return Math.abs(v - objetivo) < 0.05 ? objetivo : v;
}

/** Generador pseudoaleatorio sencillo y repetible (mismo en el firmware). */
let semilla = 0x2545;
function aleatorio() {
  semilla ^= semilla << 7; semilla &= 0xFFFF;
  semilla ^= semilla >> 9;
  semilla ^= semilla << 8; semilla &= 0xFFFF;
  return semilla;
}
function sembrar(s) { semilla = s & 0xFFFF; }

function tiempoTexto(seg) {
  seg = Math.max(0, Math.floor(seg));
  const m = Math.floor(seg / 60);
  const s = seg % 60;
  return m + ":" + (s < 10 ? "0" : "") + s;
}

function dosDigitos(n) { return (n < 10 ? "0" : "") + n; }

// ------------------------------------------------------------- el corazon --

/** Dibuja el corazon relleno. escala va en 1/256 (256 = tamanio natural).
 *  Si yCorte no es null, solo pinta de ese renglon para abajo. */
function corazonRelleno(cx, cy, escala, color = g.ENCENDER, yCorte = null) {
  const yIni = cy + Math.round((COR_Y0 * escala) / 256);
  const yFin = cy + Math.round(((COR_Y0 + COR_ALTO - 1) * escala) / 256);
  for (let sy = yIni; sy <= yFin; sy++) {
    if (yCorte !== null && sy < yCorte) continue;
    const fila = Math.round(((sy - cy) * 256) / escala) - COR_Y0;
    if (fila < 0 || fila >= COR_ALTO) continue;
    const a0 = COR_TRAMOS[fila * 4 + 0], b0 = COR_TRAMOS[fila * 4 + 1];
    const a1 = COR_TRAMOS[fila * 4 + 2], b1 = COR_TRAMOS[fila * 4 + 3];
    let x0 = cx + Math.round((a0 * escala) / 256);
    let x1 = cx + Math.round((b0 * escala) / 256);
    g.lineaH(x0, sy, x1 - x0 + 1, color);
    if (a1 <= b1) {
      x0 = cx + Math.round((a1 * escala) / 256);
      x1 = cx + Math.round((b1 * escala) / 256);
      g.lineaH(x0, sy, x1 - x0 + 1, color);
    }
  }
}

/** Contorno del corazon. segmentos = cuantos de los 48 tramos dibujar. */
function corazonContorno(cx, cy, escala, segmentos = COR_PUNTOS, color = g.ENCENDER) {
  for (let i = 0; i < segmentos; i++) {
    const a = i % COR_PUNTOS, b = (i + 1) % COR_PUNTOS;
    g.linea(
      cx + Math.round((COR_CONTORNO[a * 2] * escala) / 256),
      cy + Math.round((COR_CONTORNO[a * 2 + 1] * escala) / 256),
      cx + Math.round((COR_CONTORNO[b * 2] * escala) / 256),
      cy + Math.round((COR_CONTORNO[b * 2 + 1] * escala) / 256),
      color);
  }
}

/** Latido: devuelve el extra de escala (0..0.2) de un pulso que dura dur ms. */
function pulso(t, inicio, dur) {
  const u = t01(t, inicio, inicio + dur);
  if (u <= 0 || u >= 1) return 0;
  if (u < 0.28) return suaveSalida(u / 0.28) * 0.22;
  if (u < 0.45) return 0.22 - suaveSalida((u - 0.28) / 0.17) * 0.12;
  if (u < 0.62) return 0.10 + suaveSalida((u - 0.45) / 0.17) * 0.08;
  return 0.18 * (1 - suave((u - 0.62) / 0.38));
}

// --------------------------------------------------- animacion de arranque --

const A_TELE = 420;
const A_ESTRELLAS = 1500;
const A_CONTORNO = 2150;
const A_RELLENO = 2950;
const A_LATIDOS = 4150;
const A_TEXTO = 5300;
const A_FIN = 5600;

const N_ESTRELLAS = 20;

// Ondita del llenado. Es una tabla y no un seno a proposito: el Arduino no
// tiene coma flotante y un seno le cuesta carisimo.
const ONDA = [0, 1, 1, 1, 0, -1, -1, -1];

const N_FONDO = 14;   // estrellitas quietas que titilan de fondo

/**
 * Una estrellita: un punto con brazos. Sin los brazos se ve como una
 * basurita en la pantalla; con ellos se lee como estrella.
 *   tam 0 = un punto
 *   tam 1 = cruz de 3x3
 *   tam 2 = cruz de 5x5, para el destello de llegada
 */
function destello(x, y, tam) {
  g.punto(x, y);
  if (tam <= 0) return;
  g.punto(x - 1, y); g.punto(x + 1, y);
  g.punto(x, y - 1); g.punto(x, y + 1);
  if (tam <= 1) return;
  g.punto(x - 2, y); g.punto(x + 2, y);
  g.punto(x, y - 2); g.punto(x, y + 2);
}

function dibujarArranque(t) {
  g.limpiar();

  // --- 1. encendido tipo televisor viejo ---
  if (t < A_TELE) {
    if (t < 170) {
      const w = Math.round(128 * suaveSalida(t01(t, 0, 170)));
      g.lineaH(64 - (w >> 1), 32, w);
    } else if (t < 300) {
      const h = Math.max(1, Math.round(64 * suaveSalida(t01(t, 170, 300))));
      g.caja(0, 32 - (h >> 1), 128, h);
    } else {
      g.caja(0, 0, 128, 64);
      const p = suaveEntrada(t01(t, 300, A_TELE));
      g.caja(64 - Math.round(64 * p), 32 - Math.round(32 * p),
             Math.round(128 * p), Math.round(64 * p), g.APAGAR);
    }
    return;
  }

  const cx = 64;
  let cy = 34;
  let escala = 256;

  // La dedicatoria puede necesitar uno o dos renglones; el corazon se
  // acomoda mas arriba cuando son dos, para que todo quepa.
  const lineasFrase = partirTexto(FRASE, 21).slice(0, 2);
  const dosLineas = lineasFrase.length > 1;
  const cyFinal = dosLineas ? 15 : 18;
  const escFinal = dosLineas ? 96 : 112;
  const yPara = dosLineas ? 27 : 32;
  const yNombre = dosLineas ? 34 : 40;
  const yFrase = dosLineas ? 49 : 57;

  // --- 6. el corazon se acomoda arriba y aparece la dedicatoria ---
  if (t >= A_LATIDOS) {
    const p = suave(t01(t, A_LATIDOS, A_LATIDOS + 520));
    cy = Math.round(34 + (cyFinal - 34) * p);
    escala = Math.round(256 + (escFinal - 256) * p);
  }

  // --- 2. las estrellas se juntan y forman el contorno ---
  if (t < A_ESTRELLAS) {
    // Cielo de fondo: estrellitas quietas que titilan. Aparecen de a poco
    // al principio y se apagan cuando las otras ya van llegando.
    const entran = t01(t, A_TELE, A_TELE + 400);
    const salen = 1 - t01(t, A_ESTRELLAS - 320, A_ESTRELLAS);
    const vivas = Math.min(entran, salen);
    sembrar(0x7C3F);
    for (let i = 0; i < N_FONDO; i++) {
      const bx = 3 + (aleatorio() % 122);
      const by = 3 + (aleatorio() % 58);
      const fase = aleatorio() % 1600;
      if (i >= N_FONDO * vivas) continue;
      const u = ((t + fase) % 1600) / 1600;
      if (u > 0.5) continue;                 // mitad del tiempo apagada
      destello(bx, by, u < 0.1 ? 1 : 0);     // de vez en cuando brilla mas
    }

    // Las que vuelan a formar el corazon.
    sembrar(0x2545);
    for (let i = 0; i < N_ESTRELLAS; i++) {
      // origen en el borde, siempre el mismo gracias a la semilla fija
      const r = aleatorio();
      const lado = r & 3;
      const pos = (aleatorio() % 128);
      let x0, y0;
      if (lado === 0) { x0 = pos; y0 = -4; }
      else if (lado === 1) { x0 = pos; y0 = 68; }
      else if (lado === 2) { x0 = -4; y0 = pos % 64; }
      else { x0 = 132; y0 = pos % 64; }

      const idx = Math.floor((i * COR_PUNTOS) / N_ESTRELLAS);
      const dx = cx + COR_CONTORNO[idx * 2];
      const dy = cy + COR_CONTORNO[idx * 2 + 1];

      const p = suaveSalida(t01(t, A_TELE + i * 16, A_TELE + 760 + i * 16));
      const x = Math.round(x0 + (dx - x0) * p);
      const y = Math.round(y0 + (dy - y0) * p);

      if (p <= 0.02) continue;               // todavia no sale del borde
      if (p >= 1) { destello(dx, dy, 0); continue; }

      // estela corta hacia atras, para que se sienta el movimiento
      const pa = suaveSalida(Math.max(0, p - 0.05));
      g.linea(Math.round(x0 + (dx - x0) * pa), Math.round(y0 + (dy - y0) * pa),
              x, y);
      // y la cabeza, que es lo que la hace parecer estrella y no rayita
      destello(x, y, p > 0.88 ? 2 : 1);
    }
    return;
  }

  // --- 3. se completa el contorno ---
  if (t < A_CONTORNO) {
    for (let i = 0; i < N_ESTRELLAS; i++) {
      const idx = Math.floor((i * COR_PUNTOS) / N_ESTRELLAS);
      g.punto(cx + COR_CONTORNO[idx * 2], cy + COR_CONTORNO[idx * 2 + 1]);
    }
    const n = Math.round(COR_PUNTOS * suave(t01(t, A_ESTRELLAS, A_CONTORNO)));
    corazonContorno(cx, cy, 256, n);
    return;
  }

  // --- 4. se llena de abajo hacia arriba ---
  if (t < A_RELLENO) {
    corazonContorno(cx, cy, 256);
    const p = suave(t01(t, A_CONTORNO, A_RELLENO));
    const abajo = cy + COR_Y0 + COR_ALTO;
    const nivel = Math.round(abajo - (COR_ALTO + 2) * p);
    corazonRelleno(cx, cy, 256, g.ENCENDER, nivel + 1);
    // la superficie del "liquido", ondulando, pero solo por dentro
    const fase = Math.floor(t / 45);
    for (let x = -24; x <= 24; x++) {
      const sy = nivel + ONDA[(x + fase) & 7];
      const fila = sy - cy - COR_Y0;
      if (fila < 0 || fila >= COR_ALTO) continue;
      const a0 = COR_TRAMOS[fila * 4], b0 = COR_TRAMOS[fila * 4 + 1];
      const a1 = COR_TRAMOS[fila * 4 + 2], b1 = COR_TRAMOS[fila * 4 + 3];
      if ((x >= a0 && x <= b0) || (a1 <= b1 && x >= a1 && x <= b1)) {
        g.punto(cx + x, sy, g.INVERTIR);
      }
    }
    return;
  }

  // --- 5. dos latidos con ondas ---
  let extra = 0;
  if (t < A_LATIDOS) {
    extra = pulso(t, A_RELLENO + 60, 520) + pulso(t, A_RELLENO + 660, 520);
    for (const inicio of [A_RELLENO + 140, A_RELLENO + 740]) {
      const u = t01(t, inicio, inicio + 600);
      if (u <= 0 || u >= 1) continue;
      const r = Math.round(20 + 22 * suaveSalida(u));
      // la onda se va "apagando": primero entera, luego cada vez mas rala
      if (u < 0.45) g.circulo(cx, cy, r);
      else if (u < 0.75) g.circuloPunteado(cx, cy, r, 2);
      else g.circuloPunteado(cx, cy, r, 4);
    }
  }
  corazonRelleno(cx, cy, Math.round(escala * (1 + extra)));

  // --- 6b. el texto ---
  if (t >= A_LATIDOS + 300) {
    const nombre = PARA;
    const esc = (g.anchoTexto(nombre, 2) - 2) <= 126 ? 2 : 1;
    g.textoCentrado(yPara, "PARA", 1);
    const total = [...nombre].length;
    const mostrados = Math.min(total,
      Math.floor(total * t01(t, A_LATIDOS + 420, A_LATIDOS + 420 + total * 70)));
    if (mostrados > 0) {
      const visible = [...nombre].slice(0, mostrados).join("");
      // se centra como si ya estuviera completo, para que no "baile"
      const wTotal = g.anchoTexto(nombre, esc) - esc;
      const x0 = Math.round(64 - wTotal / 2);
      g.texto(x0, yNombre, visible, esc);
      // cursorcito que parpadea mientras escribe
      if (mostrados < total && ((t / 120) | 0) % 2 === 0) {
        g.caja(x0 + g.anchoTexto(visible, esc), yNombre,
               esc === 2 ? 8 : 4, 7 * esc);
      }
    }
  }
  if (t >= A_TEXTO - 500) {
    const p = t01(t, A_TEXTO - 500, A_TEXTO);
    for (let i = 0; i < lineasFrase.length; i++) {
      g.textoCentrado(yFrase + i * 8, lineasFrase[i], 1);
    }
    g.difuminar(0, yFrase - 1, 128, lineasFrase.length * 8 + 2,
                Math.round(p * 17));
  }

  // --- 7. cortina para entrar al menu ---
  if (t >= A_FIN - 200) {
    const p = suaveEntrada(t01(t, A_FIN - 200, A_FIN));
    const h = Math.round(32 * p);
    g.caja(0, 0, 128, h, g.APAGAR);
    g.caja(0, 64 - h, 128, h, g.APAGAR);
  }
}

// ------------------------------------------------------- piezas reusables --

function barraEstado(titulo, conCorazon = true) {
  if (conCorazon) {
    // el corazon late despacito, como un reloj
    const u = (est.tiempo % 1600) / 1600;
    const grande = u < 0.08 || (u > 0.14 && u < 0.22);
    g.icono("corazonmini", 2, 3);
    if (grande) g.marco(1, 2, 10, 10);
  }
  g.texto(14, 3, titulo, 1);

  // pila
  const x = 116;
  g.marco(x, 3, 10, 7);
  g.lineaV(x + 10, 5, 3);
  const nivel = 3;  // 0..4, el firmware lo saca del divisor de voltaje
  if (nivel > 0) g.caja(x + 2, 5, nivel * 2, 3);

  // bocina
  g.icono(est.volumen === 0 ? "mudo" : "bocina", 104, 2);

  g.lineaH(0, BARRA_ALTO, 128);
}

/**
 * Texto que se desliza solo si no cabe. Siempre recorta, incluso cuando
 * cabe: si no, un renglon a medio salir de una lista se dibujaria encima
 * de la barra de estado.
 * clipY/clipAlto permiten recortar por una ventana mas chica que el texto.
 * Deja el recorte en pantalla completa.
 */
function marquesina(x, y, w, cadena, escala, color = g.ENCENDER,
                    clipY = null, clipAlto = null) {
  const cy = clipY === null ? y : clipY;
  const ch = clipAlto === null ? 7 * escala : clipAlto;
  if (ch <= 0 || w <= 0) return;
  const tw = g.anchoTexto(cadena, escala) - escala;
  g.recortar(x, cy, w, ch);
  if (tw <= w) {
    g.texto(x, y, cadena, escala, color);
  } else {
    // se queda quieto un momento al principio para que se alcance a leer
    const ESPERA = 1300, MS_POR_PIXEL = 38;
    const ciclo = tw + 20;
    const periodo = ESPERA + ciclo * MS_POR_PIXEL;
    const tt = est.tMarquesina % periodo;
    const off = tt < ESPERA ? 0 : Math.floor((tt - ESPERA) / MS_POR_PIXEL);
    g.texto(x - off, y, cadena, escala, color);
    if (off > 0) g.texto(x - off + ciclo, y, cadena, escala, color);
  }
  g.sinRecorte();
}

function barraDesplazamiento(total, visibles, primero) {
  if (total <= visibles) return;
  const x = 125;
  const alto = 64 - LISTA_Y - 1;
  g.lineaV(x + 1, LISTA_Y, alto, g.ENCENDER);
  const h = Math.max(4, Math.round((alto * visibles) / total));
  const y = LISTA_Y + Math.round(((alto - h) * primero) / (total - visibles));
  g.caja(x, y, 3, h);
}

/**
 * Lista generica con recuadro de seleccion animado.
 * textoDe(i) -> el texto del renglon; valorDe(i) -> texto a la derecha o null.
 */
function dibujarLista(total, sel, textoDe, valorDe = null, resaltarValor = false) {
  const desp = Math.round(est.desplazamiento);
  const yResalte = LISTA_Y + Math.round(est.resalte) - desp;

  // el recuadro de seleccion
  g.cajaRedonda(1, yResalte, 122, FILA_ALTO - 1, 3);

  for (let i = 0; i < total; i++) {
    const y = LISTA_Y + i * FILA_ALTO - desp;
    if (y + FILA_ALTO < LISTA_Y || y > 63) continue;
    const seleccionado = (i === sel);
    const color = seleccionado ? g.APAGAR : g.ENCENDER;
    const txt = textoDe(i);
    const val = valorDe ? valorDe(i) : null;
    const editando = resaltarValor && seleccionado && est.editandoAjuste;
    const anchoVal = val ? g.anchoTexto(val, 1) - 1 : 0;
    const anchoTxt = 118 - (val ? (editando ? anchoVal + 16 : anchoVal + 3) : 0);

    // el renglon puede estar saliendose por arriba: la ventana de recorte
    // se queda dentro de la lista para no pintar sobre la barra de estado
    const cy = Math.max(y + 2, LISTA_Y);
    const ch = Math.min(y + 9, 64) - cy;
    if (seleccionado) marquesina(5, y + 2, anchoTxt, txt, 1, color, cy, ch);
    else if (ch > 0) {
      g.recortar(5, cy, anchoTxt, ch);
      g.texto(5, y + 2, txt, 1, color);
    }
    g.recortar(0, LISTA_Y, 128, 64 - LISTA_Y);
    if (val) {
      if (editando) {
        // el renglon ya esta en blanco: el valor se marca al reves, con las
        // flechitas dentro del recuadro para que nunca se salgan del borde
        const wTot = anchoVal + 14;
        const x0 = 121 - wTot;
        g.caja(x0 - 1, y + 1, wTot + 3, FILA_ALTO - 3, g.APAGAR);
        g.texto(x0, y + 2, "←", 1, g.ENCENDER);
        g.texto(x0 + 7, y + 2, val, 1, g.ENCENDER);
        g.texto(x0 + 9 + anchoVal, y + 2, "→", 1, g.ENCENDER);
      } else {
        g.textoDerecha(121, y + 2, val, 1, color);
      }
    }
    g.sinRecorte();
  }
  barraDesplazamiento(total, FILAS_VISIBLES, est.desplazamiento / FILA_ALTO);
}

// ------------------------------------------------------------- pantallas ---

function dibujarMenu() {
  barraEstado("INICIO");
  const base = -est.menuSelAnim * 128;
  for (let i = 0; i < MENU_ITEMS.length; i++) {
    const x = Math.round(base + i * 128);
    if (x <= -128 || x >= 128) continue;
    g.recortar(0, BARRA_ALTO + 1, 128, 64 - BARRA_ALTO - 1);
    g.icono(MENU_ITEMS[i].icono, x + 56, 18);
    const w = g.anchoTexto(MENU_ITEMS[i].nombre, 1) - 1;
    g.texto(x + Math.round(64 - w / 2), 40, MENU_ITEMS[i].nombre, 1);
    g.sinRecorte();
  }
  // los puntitos de abajo
  const n = MENU_ITEMS.length;
  for (let i = 0; i < n; i++) {
    const x = 64 - (n * 8) / 2 + i * 8 + 4;
    if (i === est.menuSel) g.disco(x, 56, 2);
    else g.punto(x, 56);
  }
}

function dibujarListaCanciones() {
  barraEstado("CANCIONES");
  dibujarLista(nCanciones, est.selCancion,
    (i) => dosDigitos(i + 1) + "  " + nombreCancion(i));
}

function dibujarListaCartas() {
  barraEstado("CARTAS");
  dibujarLista(CARTAS.length, est.selCarta, (i) => CARTAS[i].titulo);
}

function dibujarAjustes() {
  barraEstado("AJUSTES");
  dibujarLista(AJUSTES.length, est.selAjuste,
    (i) => AJUSTES[i].nombre,
    (i) => {
      const a = AJUSTES[i];
      if (a.tipo === "barra") return String(valorAjuste(i));
      if (a.tipo === "lista") return a.opciones[valorAjuste(i)];
      return "→";
    }, true);
}

function valorAjuste(i) {
  switch (i) {
    case 0: return est.volumen;
    case 1: return est.ecualizador;
    case 2: return est.repetir;
    case 3: return est.brillo;
    default: return 0;
  }
}

function ponerAjuste(i, v) {
  switch (i) {
    case 0: est.volumen = lim(v, 0, 30); audio.ponerVolumen(est.volumen); break;
    case 1: est.ecualizador = lim(v, 0, 5); audio.ponerEcualizador(est.ecualizador); break;
    case 2: est.repetir = lim(v, 0, 2); break;
    case 3: est.brillo = lim(v, 0, 3); audio.ponerBrillo(est.brillo); break;
  }
}

function dibujarReproductor() {
  barraEstado(dosDigitos(est.pista + 1) + "/" + dosDigitos(nCanciones));

  marquesina(2, 16, 124, nombreCancion(est.pista), 2);
  marquesina(2, 32, 124, artistaCancion(est.pista), 1);

  // play / pausa
  g.icono(est.reproduciendo ? "play" : "pausa", 3, 40);
  if (est.repetir !== 0) g.icono("repetir", 116, 40);

  // barritas de espectro
  for (let i = 0; i < 16; i++) {
    const h = est.reproduciendo ? Math.round(est.barras[i]) : 1;
    const x = 32 + i * 4;
    if (h > 0) g.caja(x, 47 - h, 3, h);
  }

  // barra de progreso
  const dur = duracionCancion(est.pista);
  g.marco(2, 50, 124, 4);
  if (dur > 0) {
    const p = lim(est.transcurrido / dur, 0, 1);
    g.caja(3, 51, Math.round(122 * p), 2);
  } else {
    // no sabemos cuanto dura: un bloque que va y viene
    const CICLO = 2400;
    const tt = est.tiempo % CICLO;
    const u = tt < CICLO / 2 ? tt / (CICLO / 2)
                             : 1 - (tt - CICLO / 2) / (CICLO / 2);
    g.caja(3 + Math.round((122 - 24) * u), 51, 24, 2);
  }

  // tiempos
  g.texto(2, 56, tiempoTexto(est.transcurrido), 1);
  g.textoDerecha(126, 56, dur > 0 ? tiempoTexto(dur) : "--:--", 1);

  dibujarOverlayVolumen();
}

function dibujarOverlayVolumen() {
  if (est.tiempo > est.overlayVolHasta) return;
  const restante = est.overlayVolHasta - est.tiempo;
  const ap = suaveSalida(t01(DUR_OVERLAY_VOL - restante, 0, 120));
  const w = Math.round(96 * ap);
  const h = Math.round(34 * ap);
  if (w < 8 || h < 8) return;
  const x = 64 - (w >> 1), y = 32 - (h >> 1);
  g.cajaRedonda(x, y, w, h, 4, g.APAGAR);
  g.marcoRedondo(x, y, w, h, 4);
  if (w < 90) return;
  g.icono(est.volumen === 0 ? "mudo" : "bocina", x + 6, y + 5);
  g.texto(x + 20, y + 6, "VOLUMEN", 1);
  // barra segmentada
  for (let i = 0; i < 15; i++) {
    const lleno = i < Math.round((est.volumen * 15) / 30);
    if (lleno) g.caja(x + 7 + i * 6, y + 18, 4, 9);
    else g.caja(x + 7 + i * 6, y + 23, 4, 4);
  }
}

function dibujarLector() {
  const carta = CARTAS[est.selCarta];
  barraEstado("", false);
  g.recortar(0, 0, 122, BARRA_ALTO);
  marquesina(2, 3, 120, carta.titulo, 1);
  g.sinRecorte();
  g.lineaH(0, BARRA_ALTO, 128);

  const lineas = partirTexto(carta.texto, 19);
  const primera = est.lectorLinea;
  const visibles = 6;
  let mostrados = est.lectorRevelado;

  g.recortar(0, LISTA_Y, 123, 64 - LISTA_Y);
  let contados = 0;
  for (let i = 0; i < lineas.length; i++) {
    const y = LISTA_Y + Math.round((i - primera) * 8);
    const texto = lineas[i];
    if (mostrados <= 0) break;
    const corte = Math.min(texto.length, mostrados);
    contados += texto.length;
    mostrados -= texto.length;
    if (y > 63 || y < LISTA_Y - 8) continue;
    g.texto(2, y, texto.slice(0, corte), 1);
  }
  g.sinRecorte();

  barraDesplazamientoLector(lineas.length, visibles, primera);
}

function barraDesplazamientoLector(total, visibles, primera) {
  if (total <= visibles) return;
  const x = 125;
  const alto = 64 - LISTA_Y - 1;
  g.lineaV(x + 1, LISTA_Y, alto);
  const h = Math.max(4, Math.round((alto * visibles) / total));
  const y = LISTA_Y + Math.round(((alto - h) * primera) / (total - visibles));
  g.caja(x, y, 3, h);
}

function dibujarMemoria() {
  barraEstado("MEMORIA");

  // canciones: es lo unico que de verdad se puede quedar sin espacio
  g.texto(2, 16, "Canciones", 1);
  g.textoDerecha(126, 16, dosDigitos(nCanciones) + "/" + MAX_CANCIONES, 1);

  g.marco(2, 26, 124, 7);
  const lleno = Math.round((nCanciones * 122) / MAX_CANCIONES);
  if (lleno > 0) g.caja(3, 27, lleno, 5);

  const libres = Math.max(0, MAX_CANCIONES - nCanciones);
  if (libres === 0) g.textoCentrado(37, "Ya no caben mas", 1);
  else g.textoCentrado(37, "Te caben " + libres + " mas", 1);

  g.lineaH(2, 45, 124);

  g.texto(2, 48, "Cartas", 1);
  g.textoDerecha(126, 48, String(CARTAS.length), 1);

  g.texto(2, 57, "RAM libre", 1);
  g.textoDerecha(126, 57, RAM_LIBRE_SIMULADA + " b", 1);
}

function dibujarAcerca() {
  barraEstado("ACERCA DE");
  const u = (est.tiempo % 1200) / 1200;
  const extra = u < 0.18 ? suaveSalida(u / 0.18) * 0.25
    : u < 0.4 ? 0.25 * (1 - suave((u - 0.18) / 0.22)) : 0;
  corazonRelleno(22, 38, Math.round(110 * (1 + extra)));
  g.texto(44, 22, "Para", 1);
  g.texto(44, 32, PARA, 1);
  g.texto(44, 44, "de " + DE, 1);
  g.texto(44, 54, "v1.0", 1);
}

/** Parte un texto en renglones de como maximo `ancho` caracteres. */
const cacheTexto = new Map();
function partirTexto(texto, ancho) {
  const clave = ancho + "|" + texto;
  if (cacheTexto.has(clave)) return cacheTexto.get(clave);
  const palabras = texto.split(/\s+/);
  const lineas = [];
  let actual = "";
  for (const p of palabras) {
    if (actual === "") actual = p;
    else if (actual.length + 1 + p.length <= ancho) actual += " " + p;
    else { lineas.push(actual); actual = p; }
    while (actual.length > ancho) {
      lineas.push(actual.slice(0, ancho));
      actual = actual.slice(ancho);
    }
  }
  if (actual) lineas.push(actual);
  cacheTexto.set(clave, lineas);
  return lineas;
}

// -------------------------------------------------------------- navegacion --

function irA(pantalla) {
  est.pantalla = pantalla;
  est.tPantalla = 0;
  est.tMarquesina = 0;
  est.transicionHasta = est.tiempo + DUR_TRANSICION;
  if (pantalla === PANTALLA.CANCIONES) ajustarScroll(est.selCancion, nCanciones);
  if (pantalla === PANTALLA.CARTAS) ajustarScroll(est.selCarta, CARTAS.length);
  if (pantalla === PANTALLA.AJUSTES) ajustarScroll(est.selAjuste, AJUSTES.length);
  if (pantalla === PANTALLA.LECTOR) {
    est.lectorLinea = 0; est.lectorLineaObj = 0; est.lectorRevelado = 0;
  }
}

function ajustarScroll(sel, total) {
  est.tMarquesina = 0;
  est.resalteObj = sel * FILA_ALTO;
  const maxDesp = Math.max(0, total * FILA_ALTO - FILAS_VISIBLES * FILA_ALTO);
  let d = est.desplazamientoObj;
  if (sel * FILA_ALTO < d) d = sel * FILA_ALTO;
  if ((sel + 1) * FILA_ALTO > d + FILAS_VISIBLES * FILA_ALTO) {
    d = (sel + 1) * FILA_ALTO - FILAS_VISIBLES * FILA_ALTO;
  }
  est.desplazamientoObj = lim(d, 0, maxDesp);
}

function ponerPista(n, reproducir = true) {
  est.tMarquesina = 0;
  est.pista = ((n % nCanciones) + nCanciones) % nCanciones;
  est.selCancion = est.pista;
  est.transcurrido = 0;
  est.reproduciendo = reproducir;
  est.ignorarBusyHasta = est.tiempo + 700;
  if (reproducir) audio.reproducirPista(est.pista + 1);
}

function cambiarVolumen(d) {
  est.volumen = lim(est.volumen + d, 0, 30);
  audio.ponerVolumen(est.volumen);
  est.overlayVolHasta = est.tiempo + DUR_OVERLAY_VOL;
}

/**
 * Entrada de botones.
 *   boton: "izq" | "der" | "ok"
 *   tipo:  "corto" | "largo" | "repite"
 */
export function evento(boton, tipo) {
  // durante el arranque, cualquier tecla se lo salta
  if (est.pantalla === PANTALLA.ARRANQUE) {
    terminarArranque();
    return;
  }
  const atras = (boton === "ok" && tipo === "largo");

  switch (est.pantalla) {
    case PANTALLA.MENU:
      if (boton === "izq" && tipo !== "largo") {
        est.menuSel = (est.menuSel + MENU_ITEMS.length - 1) % MENU_ITEMS.length;
      } else if (boton === "der" && tipo !== "largo") {
        est.menuSel = (est.menuSel + 1) % MENU_ITEMS.length;
      } else if (boton === "ok" && tipo === "corto") {
        if (est.menuSel === 0) irA(PANTALLA.CANCIONES);
        else if (est.menuSel === 1) irA(PANTALLA.CARTAS);
        else irA(PANTALLA.AJUSTES);
      }
      break;

    case PANTALLA.CANCIONES:
      if (atras) { irA(PANTALLA.MENU); break; }
      if (boton === "izq") { est.selCancion = Math.max(0, est.selCancion - 1); ajustarScroll(est.selCancion, nCanciones); }
      if (boton === "der") { est.selCancion = Math.min(nCanciones - 1, est.selCancion + 1); ajustarScroll(est.selCancion, nCanciones); }
      if (boton === "ok" && tipo === "corto") { ponerPista(est.selCancion); irA(PANTALLA.REPRODUCTOR); }
      break;

    case PANTALLA.REPRODUCTOR:
      if (atras) { irA(PANTALLA.CANCIONES); break; }
      if (tipo === "repite" && boton === "izq") { cambiarVolumen(-1); break; }
      if (tipo === "repite" && boton === "der") { cambiarVolumen(+1); break; }
      if (boton === "izq" && tipo === "corto") {
        if (est.transcurrido > 3) {
          est.transcurrido = 0;
          est.ignorarBusyHasta = est.tiempo + 700;
          audio.reproducirPista(est.pista + 1);
        } else ponerPista(est.pista - 1);
      }
      if (boton === "der" && tipo === "corto") ponerPista(est.pista + 1);
      if (boton === "ok" && tipo === "corto") {
        est.reproduciendo = !est.reproduciendo;
        if (est.reproduciendo) {
          // al reanudar, el pin BUSY tarda un poco en volver a bajar
          est.ignorarBusyHasta = est.tiempo + 700;
          audio.reanudar();
        } else audio.pausar();
      }
      break;

    case PANTALLA.CARTAS:
      if (atras) { irA(PANTALLA.MENU); break; }
      if (boton === "izq") { est.selCarta = Math.max(0, est.selCarta - 1); ajustarScroll(est.selCarta, CARTAS.length); }
      if (boton === "der") { est.selCarta = Math.min(CARTAS.length - 1, est.selCarta + 1); ajustarScroll(est.selCarta, CARTAS.length); }
      if (boton === "ok" && tipo === "corto") irA(PANTALLA.LECTOR);
      break;

    case PANTALLA.LECTOR: {
      if (atras) { irA(PANTALLA.CARTAS); break; }
      const lineas = partirTexto(CARTAS[est.selCarta].texto, 19);
      const total = lineas.reduce((a, l) => a + l.length, 0);
      if (est.lectorRevelado < total) { est.lectorRevelado = total; break; }
      const maxLinea = Math.max(0, lineas.length - 6);
      if (boton === "izq") est.lectorLineaObj = Math.max(0, est.lectorLineaObj - 1);
      if (boton === "der") est.lectorLineaObj = Math.min(maxLinea, est.lectorLineaObj + 1);
      break;
    }

    case PANTALLA.AJUSTES:
      if (atras) { est.editandoAjuste = false; irA(PANTALLA.MENU); break; }
      if (est.editandoAjuste) {
        if (boton === "izq") ponerAjuste(est.selAjuste, valorAjuste(est.selAjuste) - 1);
        if (boton === "der") ponerAjuste(est.selAjuste, valorAjuste(est.selAjuste) + 1);
        if (boton === "ok" && tipo === "corto") est.editandoAjuste = false;
      } else {
        if (boton === "izq") { est.selAjuste = Math.max(0, est.selAjuste - 1); ajustarScroll(est.selAjuste, AJUSTES.length); }
        if (boton === "der") { est.selAjuste = Math.min(AJUSTES.length - 1, est.selAjuste + 1); ajustarScroll(est.selAjuste, AJUSTES.length); }
        if (boton === "ok" && tipo === "corto") {
          if (est.selAjuste === 4) irA(PANTALLA.MEMORIA);
          else if (est.selAjuste === 5) irA(PANTALLA.ACERCA);
          else est.editandoAjuste = true;
        }
      }
      break;

    case PANTALLA.MEMORIA:
    case PANTALLA.ACERCA:
      if (atras || (boton === "ok" && tipo === "corto")) irA(PANTALLA.AJUSTES);
      break;
  }
}

function terminarArranque() {
  est.arranqueTerminado = true;
  est.pantalla = PANTALLA.MENU;
  est.tPantalla = 0;
  est.transicionHasta = est.tiempo + DUR_TRANSICION;
}

// ----------------------------------------------------------------- bucle ---

export function actualizar(dt) {
  est.tiempo += dt;
  est.tPantalla += dt;
  est.tMarquesina += dt;

  if (est.pantalla === PANTALLA.ARRANQUE) {
    if (est.tiempo >= A_FIN) terminarArranque();
    return;
  }

  // suavizados
  est.menuSelAnim = acercar(est.menuSelAnim, est.menuSel, dt, 90);
  est.desplazamiento = acercar(est.desplazamiento, est.desplazamientoObj, dt, 70);
  est.resalte = acercar(est.resalte, est.resalteObj, dt, 60);
  est.lectorLinea = acercar(est.lectorLinea, est.lectorLineaObj, dt, 70);

  // maquina de escribir del lector
  if (est.pantalla === PANTALLA.LECTOR) {
    const lineas = partirTexto(CARTAS[est.selCarta].texto, 19);
    const total = lineas.reduce((a, l) => a + l.length, 0);
    if (est.lectorRevelado < total) {
      est.lectorRevelado = Math.min(total, est.lectorRevelado + dt * 0.055);
    }
  }

  // reproduccion
  if (est.reproduciendo) {
    est.transcurrido += dt / 1000;
    const dur = duracionCancion(est.pista);
    // El pin BUSY es lo que manda. La duracion del JSON es solo un respaldo
    // por si ese cable no esta; las canciones agregadas despues no traen
    // duracion, asi que ahi BUSY es la unica senial.
    const termino =
      (est.tiempo > est.ignorarBusyHasta && est.transcurrido > 2 && !audio.ocupado()) ||
      (dur > 0 && est.transcurrido >= dur);
    if (termino) {
      if (est.repetir === 1) {
        est.transcurrido = 0;
        est.ignorarBusyHasta = est.tiempo + 700;
        audio.reproducirPista(est.pista + 1);
      } else if (est.repetir === 2) ponerPista(est.pista + 1);
      else if (est.pista + 1 < nCanciones) ponerPista(est.pista + 1);
      else {
        est.reproduciendo = false;
        if (dur > 0) est.transcurrido = dur;
        audio.pausar();
      }
    }
  }

  // barritas del espectro
  est.tBarras += dt;
  if (est.tBarras > 70) {
    est.tBarras = 0;
    for (let i = 0; i < 16; i++) {
      est.barrasObj[i] = est.reproduciendo ? 1 + (aleatorio() % 7) : 1;
    }
  }
  for (let i = 0; i < 16; i++) {
    est.barras[i] = acercar(est.barras[i], est.barrasObj[i], dt, 55);
  }
}

export function dibujar() {
  if (est.pantalla === PANTALLA.ARRANQUE) {
    dibujarArranque(est.tiempo);
    return;
  }

  g.limpiar();
  switch (est.pantalla) {
    case PANTALLA.MENU: dibujarMenu(); break;
    case PANTALLA.CANCIONES: dibujarListaCanciones(); break;
    case PANTALLA.REPRODUCTOR: dibujarReproductor(); break;
    case PANTALLA.CARTAS: dibujarListaCartas(); break;
    case PANTALLA.LECTOR: dibujarLector(); break;
    case PANTALLA.AJUSTES: dibujarAjustes(); break;
    case PANTALLA.MEMORIA: dibujarMemoria(); break;
    case PANTALLA.ACERCA: dibujarAcerca(); break;
  }

  // transicion de entrada: una cortina que se abre
  if (est.tiempo < est.transicionHasta) {
    const p = 1 - t01(est.transicionHasta - est.tiempo, 0, DUR_TRANSICION);
    const h = Math.round(32 * (1 - suaveSalida(p)));
    if (h > 0) {
      g.caja(0, 0, 128, h, g.APAGAR);
      g.caja(0, 64 - h, 128, h, g.APAGAR);
      g.lineaH(0, h, 128);
      g.lineaH(0, 63 - h, 128);
    }
  }
}

export const DURACION_ARRANQUE = A_FIN;
export { MS_PULSO_LARGO, MS_REPETICION };
