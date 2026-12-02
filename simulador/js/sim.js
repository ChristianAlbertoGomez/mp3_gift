// Simulador: hace de "hardware" para la interfaz.
//
// Aqui vive todo lo que en el aparato real seria fisico: la pantalla OLED,
// los tres botones y el modulo de audio DFPlayer. La interfaz (ui.js) no
// sabe que corre en una computadora.

import * as g from "./gfx.js";
import * as ui from "./ui.js";
import { CANCIONES } from "./contenido.js";
import { FUENTE_GLIFOS, FUENTE_BASE } from "./recursos.js";

// ------------------------------------------------------- pantalla (OLED) ---

const lienzo = document.getElementById("pantalla");
const ctx = lienzo.getContext("2d", { alpha: false });
const ESCALA = 5;
lienzo.width = g.ANCHO * ESCALA;
lienzo.height = g.ALTO * ESCALA;

const PALETAS = {
  azul:   { on: "#8ff0ff", brillo: "#2ad4ff" },
  blanco: { on: "#eef4ff", brillo: "#9fc8ff" },
  ambar:  { on: "#ffc266", brillo: "#ff9b1a" },
  verde:  { on: "#9dff9d", brillo: "#2fdd5a" },
};
let paleta = PALETAS.azul;
let brilloPct = 0.92;

function pintar() {
  // fondo del panel: un negro que no es negro del todo, como el OLED real
  ctx.fillStyle = "#07090d";
  ctx.fillRect(0, 0, lienzo.width, lienzo.height);

  // rejilla sutil entre pixeles
  ctx.globalAlpha = brilloPct;
  ctx.fillStyle = paleta.on;
  ctx.shadowColor = paleta.brillo;
  ctx.shadowBlur = ESCALA * 1.6;

  const d = ESCALA - 1;
  for (let y = 0; y < g.ALTO; y++) {
    const fila = (y >> 3) * g.ANCHO;
    const mascara = 1 << (y & 7);
    for (let x = 0; x < g.ANCHO; x++) {
      if (g.buffer[fila + x] & mascara) {
        ctx.fillRect(x * ESCALA, y * ESCALA, d, d);
      }
    }
  }
  ctx.shadowBlur = 0;
  ctx.globalAlpha = 1;
}

// ---------------------------------------------------- audio (DFPlayer) ----

const registro = document.getElementById("registro");
let lineasRegistro = [];

function anotar(texto) {
  const t = (reloj / 1000).toFixed(1).padStart(5, " ");
  lineasRegistro.push(`<span class="t">${t}s</span>  ${texto}`);
  if (lineasRegistro.length > 60) lineasRegistro.shift();
  registro.innerHTML = lineasRegistro.join("\n");
  registro.scrollTop = registro.scrollHeight;
}

/** Cuanto dura de verdad la pista i (la del archivo, no la del JSON). */
function duracionRealDe(i) {
  if (i < CANCIONES.length) return CANCIONES[i].duracion;
  return 150 + ((i * 37) % 110);   // una cancion que el JSON no conoce
}

const audioFalso = {
  durReal: 0,
  tocado: 0,       // ms que lleva sonando
  tRef: 0,
  sonando: false,

  _avanzar() {
    if (this.sonando) { this.tocado += reloj - this.tRef; this.tRef = reloj; }
  },
  reproducirPista(n) {
    const nombre = n - 1 < CANCIONES.length
      ? CANCIONES[n - 1].titulo : "sin nombre en el JSON";
    anotar(`0x0F  reproducir  carpeta 01 / ${String(n).padStart(3, "0")}.mp3`
           + `   (${nombre})`);
    this.durReal = duracionRealDe(n - 1);
    this.tocado = 0;
    this.tRef = reloj;
    this.sonando = true;
  },
  pausar() { this._avanzar(); this.sonando = false; anotar("0x0E  pausa"); },
  reanudar() { this.tRef = reloj; this.sonando = true; anotar("0x0D  reanudar"); },
  ponerVolumen(v) { anotar(`0x06  volumen = ${v}`); },
  ponerEcualizador(e) { anotar(`0x07  ecualizador = ${e}`); },
  ponerBrillo(b) { anotar(`      contraste del OLED = ${b}`); },

  /** En el aparato real esto es leer el pin BUSY del DFPlayer. */
  ocupado() {
    this._avanzar();
    return this.sonando && this.tocado < this.durReal * 1000;
  },
};
ui.conectarAudio(audioFalso);

// ------------------------------------------------------------- botones ----

// Misma logica que botones.cpp en el firmware:
//   - soltar antes de 400 ms          -> "corto"
//   - OK sostenido 550 ms             -> "largo" (atras)
//   - izq/der sostenidos desde 400 ms -> "repite" cada 160 ms
const MS_CORTO_MAX = 400;
const MS_LARGO = 550;
const MS_REPETICION = 160;

const botones = {
  izq: { abajo: false, t0: 0, yaEmitio: false, tRepite: 0 },
  der: { abajo: false, t0: 0, yaEmitio: false, tRepite: 0 },
  ok:  { abajo: false, t0: 0, yaEmitio: false, tRepite: 0 },
};

function presionar(nombre) {
  const b = botones[nombre];
  if (b.abajo) return;
  b.abajo = true; b.t0 = reloj; b.yaEmitio = false; b.tRepite = reloj + MS_CORTO_MAX;
  document.querySelector(`[data-boton="${nombre}"]`)?.classList.add("presionado");
}

function soltar(nombre) {
  const b = botones[nombre];
  if (!b.abajo) return;
  b.abajo = false;
  if (!b.yaEmitio) ui.evento(nombre, "corto");
  document.querySelector(`[data-boton="${nombre}"]`)?.classList.remove("presionado");
}

function atenderBotones() {
  for (const nombre of ["izq", "der", "ok"]) {
    const b = botones[nombre];
    if (!b.abajo) continue;
    const sostenido = reloj - b.t0;
    if (nombre === "ok") {
      if (!b.yaEmitio && sostenido >= MS_LARGO) {
        b.yaEmitio = true;
        ui.evento("ok", "largo");
      }
    } else if (sostenido >= MS_CORTO_MAX && reloj >= b.tRepite) {
      b.yaEmitio = true;
      b.tRepite = reloj + MS_REPETICION;
      ui.evento(nombre, "repite");
    }
  }
}

for (const el of document.querySelectorAll("[data-boton]")) {
  const nombre = el.dataset.boton;
  el.addEventListener("pointerdown", (e) => { e.preventDefault(); presionar(nombre); });
  el.addEventListener("pointerup", () => soltar(nombre));
  el.addEventListener("pointerleave", () => soltar(nombre));
  el.addEventListener("contextmenu", (e) => e.preventDefault());
}

const TECLAS = {
  ArrowLeft: "izq", ArrowRight: "der",
  Enter: "ok", " ": "ok", a: "izq", d: "der", s: "ok",
};
addEventListener("keydown", (e) => {
  const b = TECLAS[e.key];
  if (!b) return;
  e.preventDefault();
  presionar(b);
});
addEventListener("keyup", (e) => {
  const b = TECLAS[e.key];
  if (!b) return;
  e.preventDefault();
  soltar(b);
});

// -------------------------------------------------------- panel lateral ---

document.getElementById("color").addEventListener("change", (e) => {
  paleta = PALETAS[e.target.value];
});
document.getElementById("brillo").addEventListener("input", (e) => {
  brilloPct = e.target.value / 100;
});
let fpsObjetivo = 30;
document.getElementById("fps").addEventListener("change", (e) => {
  fpsObjetivo = Number(e.target.value);
});
document.getElementById("reiniciar").addEventListener("click", () => {
  reiniciar();
  document.activeElement?.blur();
});

let verFuente = false;
document.getElementById("fuente").addEventListener("click", () => {
  verFuente = !verFuente;
  document.activeElement?.blur();
});

function consultarTarjeta(n) {
  ui.ponerTotalCanciones(n);
  anotar(`0x4E  cuantos archivos hay en la carpeta 01  ->  ${ui.totalCanciones()}`);
}

function reiniciar() {
  ui.est.tiempo = 0;
  ui.est.tPantalla = 0;
  ui.est.pantalla = ui.PANTALLA.ARRANQUE;
  ui.est.reproduciendo = false;
  ui.est.transcurrido = 0;
  ui.est.arranqueTerminado = false;
  lineasRegistro = [];
  registro.innerHTML = "";
  anotar("encendido");
}

/** Pantalla de prueba: todos los glifos de la fuente, para revisarlos. */
function dibujarTablaFuente() {
  g.limpiar();
  let i = 0;
  for (let fila = 0; fila < 8; fila++) {
    for (let col = 0; col < 21; col++) {
      if (i >= FUENTE_GLIFOS) break;
      g.caracter(col * 6 + 1, fila * 8, FUENTE_BASE + i, 1);
      i++;
    }
  }
}

// ---------------------------------------------------------------- bucle ---

let reloj = 0;           // ms simulados desde el encendido
let ultimoReal = performance.now();
let acumulado = 0;

let pausado = false;

function cuadro(ahora) {
  requestAnimationFrame(cuadro);
  let dt = ahora - ultimoReal;
  ultimoReal = ahora;
  if (pausado) return;
  if (dt > 100) dt = 100;      // si la pestania estuvo en segundo plano

  acumulado += dt;
  const paso = 1000 / fpsObjetivo;
  if (acumulado < paso) return;
  const dtSim = Math.min(acumulado, 100);
  acumulado = 0;

  reloj += dtSim;
  atenderBotones();
  ui.actualizar(dtSim);

  if (verFuente) dibujarTablaFuente();
  else ui.dibujar();

  pintar();
}

const campoN = document.getElementById("ncanciones");
campoN.value = ui.totalCanciones();
campoN.addEventListener("change", () => {
  const n = Math.max(1, Math.min(99, Number(campoN.value) || 1));
  campoN.value = n;
  consultarTarjeta(n);
  campoN.blur();
});

anotar("encendido");
anotar(`0x06  volumen = ${ui.est.volumen}`);
anotar(`0x4E  cuantos archivos hay en la carpeta 01  ->  ${ui.totalCanciones()}`);
requestAnimationFrame(cuadro);

// Gancho para revisar la interfaz desde la consola del navegador:
//   SIM.saltarA(3200)  -> adelanta la animacion hasta el milisegundo 3200
//   SIM.paso(33)       -> avanza un cuadro
//   SIM.pulsar("der")  -> simula un toque de boton
window.SIM = {
  ui, g,
  paso(ms = 33) {
    reloj += ms;
    ui.actualizar(ms);
    if (verFuente) dibujarTablaFuente(); else ui.dibujar();
    pintar();
  },
  pausar() { pausado = true; },
  reanudar() { pausado = false; ultimoReal = performance.now(); },
  saltarA(ms, dt = 20) {
    pausado = true;
    reiniciar();
    reloj = 0;
    while (ui.est.tiempo + dt <= ms) { ui.actualizar(dt); reloj += dt; }
    const resto = ms - ui.est.tiempo;
    if (resto > 0) { ui.actualizar(resto); reloj += resto; }
    ui.dibujar();
    pintar();
    return ui.est.tiempo;
  },
  pulsar(boton, tipo = "corto") { ui.evento(boton, tipo); this.paso(1); },
  reiniciar,
  verFuente(v = true) { verFuente = v; this.paso(1); },
};
