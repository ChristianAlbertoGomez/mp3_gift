#include "ui.h"
#include <EEPROM.h>
#include "config.h"
#include "gfx.h"
#include "recursos.h"
#include "contenido.h"
#include "corazon.h"
#include "dfplayer.h"

using namespace gfx;

// Simbolos del enlazador, para medir cuanta RAM queda libre de verdad.
// Van fuera del namespace a proposito: son del arranque de C.
extern "C" char __heap_start;
extern "C" void* __brkval;

namespace ui {

// ------------------------------------------------------------ constantes --

static const uint8_t BARRA_ALTO = 13;
static const uint8_t FILA_ALTO = 12;
static const uint8_t FILAS_VISIBLES = 4;
static const uint8_t LISTA_Y = 15;
static const uint8_t ANCHO_LECTOR = 19;   // caracteres por renglon
static const uint8_t LINEAS_LECTOR = 6;

static const uint16_t DUR_TRANSICION = 220;
static const uint16_t DUR_OVERLAY_VOL = 1100;

static const uint8_t TOTAL_AJUSTES = 6;

static const char AJ_0[] PROGMEM = "Volumen";
static const char AJ_1[] PROGMEM = "Ecualizador";
static const char AJ_2[] PROGMEM = "Repetir";
static const char AJ_3[] PROGMEM = "Brillo";
static const char AJ_4[] PROGMEM = "Memoria";
static const char AJ_5[] PROGMEM = "Acerca de";
static PGM_P const NOMBRES_AJUSTES[] PROGMEM = { AJ_0, AJ_1, AJ_2, AJ_3, AJ_4, AJ_5 };

static const char EQ_0[] PROGMEM = "Normal";
static const char EQ_1[] PROGMEM = "Pop";
static const char EQ_2[] PROGMEM = "Rock";
static const char EQ_3[] PROGMEM = "Jazz";
static const char EQ_4[] PROGMEM = "Clasico";
static const char EQ_5[] PROGMEM = "Bajos";
static PGM_P const NOMBRES_EQ[] PROGMEM = { EQ_0, EQ_1, EQ_2, EQ_3, EQ_4, EQ_5 };

static const char RP_0[] PROGMEM = "No";
static const char RP_1[] PROGMEM = "Una";
static const char RP_2[] PROGMEM = "Todas";
static PGM_P const NOMBRES_REPETIR[] PROGMEM = { RP_0, RP_1, RP_2 };

static const char BR_0[] PROGMEM = "Bajo";
static const char BR_1[] PROGMEM = "Medio";
static const char BR_2[] PROGMEM = "Alto";
static const char BR_3[] PROGMEM = "Maximo";
static PGM_P const NOMBRES_BRILLO[] PROGMEM = { BR_0, BR_1, BR_2, BR_3 };

static const char MN_0[] PROGMEM = "Canciones";
static const char MN_1[] PROGMEM = "Cartas";
static const char MN_2[] PROGMEM = "Ajustes";
static PGM_P const NOMBRES_MENU[] PROGMEM = { MN_0, MN_1, MN_2 };
static const uint8_t TOTAL_MENU = 3;

static const char TIT_INICIO[]    PROGMEM = "INICIO";
static const char TIT_CANCIONES[] PROGMEM = "CANCIONES";
static const char TIT_CARTAS[]    PROGMEM = "CARTAS";
static const char TIT_AJUSTES[]   PROGMEM = "AJUSTES";
static const char TIT_ACERCA[]    PROGMEM = "ACERCA DE";
static const char TXT_VOLUMEN[]   PROGMEM = "VOLUMEN";
static const char TXT_CANCION_N[] PROGMEM = "Cancion ";
static const char TXT_SIN_NOMBRE[] PROGMEM = "Sin nombre";
static const char TXT_SIN_TIEMPO[] PROGMEM = "--:--";
static const char TIT_MEMORIA[]   PROGMEM = "MEMORIA";
static const char TXT_CANCIONES_[] PROGMEM = "Canciones";
static const char TXT_CARTAS_[]   PROGMEM = "Cartas";
static const char TXT_RAM[]       PROGMEM = "RAM libre";
static const char TXT_CABEN[]     PROGMEM = "Te caben ";
static const char TXT_MAS[]       PROGMEM = " mas";
static const char TXT_LLENA[]     PROGMEM = "Ya no caben mas";
static const char TXT_PARA_[]     PROGMEM = "PARA";
static const char TXT_DE_[]       PROGMEM = "de ";
static const char TXT_VERSION[]   PROGMEM = "v1.0";

// --------------------------------------------------------------- estado ---

struct Estado {
  Pantalla pantalla;
  uint32_t tiempo;
  uint32_t tPantalla;
  uint32_t tMarquesina;

  uint8_t menuSel;
  float menuSelAnim;

  uint8_t selCancion, selCarta, selAjuste;
  bool editandoAjuste;

  float desplazamiento, desplazamientoObj;
  float resalte, resalteObj;

  uint8_t pista;
  bool reproduciendo;
  float transcurrido;

  uint8_t volumen, ecualizador, repetir, brillo;

  float lectorLinea;
  uint8_t lectorLineaObj;
  float lectorRevelado;

  uint32_t overlayVolHasta;
  uint32_t transicionHasta;
  uint32_t ignorarBusyHasta;   // al arrancar o reanudar, BUSY tarda en bajar

  float barras[16];
  uint8_t barrasObj[16];
  uint16_t tBarras;
};

static Estado est;
static bool ajustesSucios = false;

// Cuantas canciones hay en la microSD. Se le pregunta al DFPlayer al
// arrancar, asi que Camila puede copiar canciones nuevas sin volver a
// programar nada. Si el modulo no contesta, se usan las del JSON.
static uint8_t nCanciones = TOTAL_CANCIONES;
static char buf[44];     // buffer compartido para armar textos
static char buf2[24];

// ------------------------------------------------------------ utilidades --

static inline int8_t lim8(int v, int8_t a, int8_t b) {
  return v < a ? a : (v > b ? b : v);
}

static float t01(uint32_t t, uint32_t ini, uint32_t fin) {
  if (t <= ini) return 0.0f;
  if (t >= fin) return 1.0f;
  return (float)(t - ini) / (float)(fin - ini);
}

static float suaveSalida(float t) { float u = 1.0f - t; return 1.0f - u * u * u; }
static float suaveEntrada(float t) { return t * t * t; }
static float suave(float t) {
  if (t < 0.5f) return 4.0f * t * t * t;
  float u = -2.0f * t + 2.0f;
  return 1.0f - (u * u * u) * 0.5f;
}

// JavaScript redondea (Math.round) donde C++ trunca. Estos ayudantes hacen
// que las dos versiones caigan exactamente en el mismo pixel.
static inline int red(float v) { return (int)floorf(v + 0.5f); }

static inline int redDiv(int32_t num, int32_t den) {
  int32_t q = num + den / 2;
  return (int)(q >= 0 ? q / den : -((-q + den - 1) / den));
}

/** v escalado por un factor 8.8, redondeado. */
static inline int esc256(int32_t v, int escala) {
  return (int)((v * (int32_t)escala + 128) >> 8);
}

static float acercar(float actual, float objetivo, uint16_t dt, uint16_t tau) {
  float k = (float)dt / (float)tau;
  if (k > 1.0f) k = 1.0f;
  float v = actual + (objetivo - actual) * k;
  return fabs(v - objetivo) < 0.05f ? objetivo : v;
}

static uint16_t semilla = 0x2545;
static uint16_t aleatorio() {
  semilla ^= semilla << 7;
  semilla ^= semilla >> 9;
  semilla ^= semilla << 8;
  return semilla;
}
static void sembrar(uint16_t s) { semilla = s; }

/** "3:07" a partir de los segundos. */
static void tiempoTexto(uint16_t seg, char* dest) {
  uint16_t m = seg / 60, s = seg % 60;
  dest[0] = 0;
  utoa(m, dest, 10);
  uint8_t n = strlen(dest);
  dest[n++] = ':';
  dest[n++] = '0' + (s / 10);
  dest[n++] = '0' + (s % 10);
  dest[n] = 0;
}

static void dosDigitos(uint8_t v, char* dest) {
  dest[0] = '0' + (v / 10);
  dest[1] = '0' + (v % 10);
  dest[2] = 0;
}

// --- acceso al contenido, que vive en memoria de programa ---
static inline PGM_P canTitulo(uint8_t i)  { return (PGM_P)pgm_read_word(&CANCIONES[i].titulo); }
static inline PGM_P canArtista(uint8_t i) { return (PGM_P)pgm_read_word(&CANCIONES[i].artista); }
static inline uint16_t canDur(uint8_t i)  { return pgm_read_word(&CANCIONES[i].duracion); }
static inline PGM_P carTitulo(uint8_t i)  { return (PGM_P)pgm_read_word(&CARTAS[i].titulo); }
static inline PGM_P carTexto(uint8_t i)   { return (PGM_P)pgm_read_word(&CARTAS[i].texto); }
static inline PGM_P deTabla(PGM_P const* tabla, uint8_t i) {
  return (PGM_P)pgm_read_word(&tabla[i]);
}

// --------------------------------------------- partir texto en renglones --
//
// Si dest es nulo, solo cuenta. Devuelve el total de renglones.

static const uint8_t ANCHO_MAX_LINEA = 22;

static uint8_t recorrerLineas(PGM_P texto, uint8_t ancho, uint8_t objetivo,
                              char* dest, uint16_t* caracteres) {
  if (ancho > ANCHO_MAX_LINEA) ancho = ANCHO_MAX_LINEA;
  char linea[ANCHO_MAX_LINEA + 2];
  uint8_t nLinea = 0, lar = 0;
  uint16_t p = 0, total = 0;
  if (dest) dest[0] = 0;

  for (;;) {
    char c = pgm_read_byte(texto + p);
    while (c == ' ' || c == '\n' || c == '\t') { p++; c = pgm_read_byte(texto + p); }
    if (!c) break;

    uint16_t ini = p;
    uint8_t largoPalabra = 0;
    while (c && c != ' ' && c != '\n' && c != '\t') {
      p++; largoPalabra++; c = pgm_read_byte(texto + p);
    }

    uint16_t resto = ini;
    uint8_t restoLar = largoPalabra;
    while (restoLar > 0) {
      uint8_t espacio = (lar == 0) ? ancho : (uint8_t)(ancho - lar - 1);
      if (lar > 0 && ancho <= lar + 1) espacio = 0;

      if (restoLar <= espacio) {
        if (lar) linea[lar++] = ' ';
        for (uint8_t k = 0; k < restoLar; k++)
          linea[lar++] = pgm_read_byte(texto + resto + k);
        restoLar = 0;
      } else if (lar == 0) {
        // palabra mas larga que el renglon: se parte
        for (uint8_t k = 0; k < ancho; k++)
          linea[lar++] = pgm_read_byte(texto + resto + k);
        resto += ancho; restoLar -= ancho;
      }
      // cerrar el renglon si quedo lleno o si la palabra no cupo
      if (restoLar > 0 || lar >= ancho) {
        linea[lar] = 0;
        total += lar;
        if (dest && nLinea == objetivo) strcpy(dest, linea);
        nLinea++; lar = 0;
      }
    }
  }
  if (lar) {
    linea[lar] = 0;
    total += lar;
    if (dest && nLinea == objetivo) strcpy(dest, linea);
    nLinea++;
  }
  if (caracteres) *caracteres = total;
  return nLinea;
}

static uint8_t contarLineas(PGM_P texto, uint8_t ancho, uint16_t* caracteres) {
  return recorrerLineas(texto, ancho, 0xFF, nullptr, caracteres);
}

// ------------------------------------------------------------- corazon ----

static void corazonRelleno(int cx, int cy, int escala, uint8_t color = ENCENDER,
                           int yCorte = -32768) {
  int yIni = cy + esc256(COR_Y0, escala);
  int yFin = cy + esc256(COR_Y0 + COR_ALTO - 1, escala);
  for (int sy = yIni; sy <= yFin; sy++) {
    if (sy < yCorte) continue;
    int fila = redDiv((int32_t)(sy - cy) * 256, escala) - COR_Y0;
    if (fila < 0 || fila >= COR_ALTO) continue;
    int8_t a0 = (int8_t)pgm_read_byte(&COR_TRAMOS[fila * 4 + 0]);
    int8_t b0 = (int8_t)pgm_read_byte(&COR_TRAMOS[fila * 4 + 1]);
    int8_t a1 = (int8_t)pgm_read_byte(&COR_TRAMOS[fila * 4 + 2]);
    int8_t b1 = (int8_t)pgm_read_byte(&COR_TRAMOS[fila * 4 + 3]);
    int x0 = cx + esc256(a0, escala);
    int x1 = cx + esc256(b0, escala);
    lineaH(x0, sy, x1 - x0 + 1, color);
    if (a1 <= b1) {
      x0 = cx + esc256(a1, escala);
      x1 = cx + esc256(b1, escala);
      lineaH(x0, sy, x1 - x0 + 1, color);
    }
  }
}

static inline int8_t corX(uint8_t i) { return (int8_t)pgm_read_byte(&COR_CONTORNO[i * 2]); }
static inline int8_t corY(uint8_t i) { return (int8_t)pgm_read_byte(&COR_CONTORNO[i * 2 + 1]); }

static void corazonContorno(int cx, int cy, int escala, uint8_t segmentos,
                            uint8_t color = ENCENDER) {
  for (uint8_t i = 0; i < segmentos; i++) {
    uint8_t a = i % COR_PUNTOS, b = (uint8_t)((i + 1) % COR_PUNTOS);
    linea(cx + esc256(corX(a), escala), cy + esc256(corY(a), escala),
          cx + esc256(corX(b), escala), cy + esc256(corY(b), escala), color);
  }
}

static float pulso(uint32_t t, uint32_t inicio, uint16_t dur) {
  float u = t01(t, inicio, inicio + dur);
  if (u <= 0.0f || u >= 1.0f) return 0.0f;
  if (u < 0.28f) return suaveSalida(u / 0.28f) * 0.22f;
  if (u < 0.45f) return 0.22f - suaveSalida((u - 0.28f) / 0.17f) * 0.12f;
  if (u < 0.62f) return 0.10f + suaveSalida((u - 0.45f) / 0.17f) * 0.08f;
  return 0.18f * (1.0f - suave((u - 0.62f) / 0.38f));
}

// -------------------------------------------- animacion de encendido -----

static const uint16_t A_TELE      = 420;
static const uint16_t A_ESTRELLAS = 1500;
static const uint16_t A_CONTORNO  = 2150;
static const uint16_t A_RELLENO   = 2950;
static const uint16_t A_LATIDOS   = 4150;
static const uint16_t A_TEXTO     = 5300;
static const uint16_t A_FIN       = 5600;
static const uint8_t N_ESTRELLAS  = 20;

static const int8_t ONDA[8] PROGMEM = { 0, 1, 1, 1, 0, -1, -1, -1 };

static const uint8_t N_FONDO = 14;   // estrellitas quietas que titilan

/**
 * Una estrellita: un punto con brazos. Sin los brazos se ve como una
 * basurita en la pantalla; con ellos se lee como estrella.
 *   tam 0 = un punto
 *   tam 1 = cruz de 3x3
 *   tam 2 = cruz de 5x5, para el destello de llegada
 */
static void destello(int x, int y, uint8_t tam) {
  punto(x, y);
  if (tam == 0) return;
  punto(x - 1, y); punto(x + 1, y);
  punto(x, y - 1); punto(x, y + 1);
  if (tam == 1) return;
  punto(x - 2, y); punto(x + 2, y);
  punto(x, y - 2); punto(x, y + 2);
}

static void dibujarArranque(uint32_t t) {
  limpiar();

  if (t < A_TELE) {
    if (t < 170) {
      int w = red(128.0f * suaveSalida(t01(t, 0, 170)));
      lineaH(64 - (w >> 1), 32, w);
    } else if (t < 300) {
      int h = red(64.0f * suaveSalida(t01(t, 170, 300)));
      if (h < 1) h = 1;
      caja(0, 32 - (h >> 1), 128, h);
    } else {
      caja(0, 0, 128, 64);
      float p = suaveEntrada(t01(t, 300, A_TELE));
      caja(64 - red(64 * p), 32 - red(32 * p),
           red(128 * p), red(64 * p), APAGAR);
    }
    return;
  }

  const int cx = 64;
  int cy = 34;
  int escala = 256;

  uint16_t nada;
  uint8_t lineasFrase = contarLineas(TXT_FRASE, 21, &nada);
  if (lineasFrase > 2) lineasFrase = 2;
  bool dosLineas = (lineasFrase > 1);
  int cyFinal = dosLineas ? 15 : 18;
  int escFinal = dosLineas ? 96 : 112;
  int yPara = dosLineas ? 27 : 32;
  int yNombre = dosLineas ? 34 : 40;
  int yFrase = dosLineas ? 49 : 57;

  if (t >= A_LATIDOS) {
    float p = suave(t01(t, A_LATIDOS, A_LATIDOS + 520));
    cy = red(34 + (cyFinal - 34) * p);
    escala = red(256 + (escFinal - 256) * p);
  }

  // --- las estrellas vuelan y arman el contorno ---
  if (t < A_ESTRELLAS) {
    // Cielo de fondo: estrellitas quietas que titilan. Aparecen de a poco
    // al principio y se apagan cuando las otras ya van llegando.
    float entran = t01(t, A_TELE, A_TELE + 400);
    float salen = 1.0f - t01(t, A_ESTRELLAS - 320, A_ESTRELLAS);
    float vivas = entran < salen ? entran : salen;
    sembrar(0x7C3F);
    for (uint8_t i = 0; i < N_FONDO; i++) {
      uint8_t bx = 3 + (aleatorio() % 122);
      uint8_t by = 3 + (aleatorio() % 58);
      uint16_t fase = aleatorio() % 1600;
      if (i >= N_FONDO * vivas) continue;
      uint16_t u = (uint16_t)((t + fase) % 1600);
      if (u > 800) continue;                     // mitad del tiempo apagada
      destello(bx, by, u < 160 ? 1 : 0);         // de vez en cuando brilla mas
    }

    // Las que vuelan a formar el corazon.
    sembrar(0x2545);
    for (uint8_t i = 0; i < N_ESTRELLAS; i++) {
      uint16_t r = aleatorio();
      uint8_t lado = r & 3;
      uint8_t pos = aleatorio() % 128;
      int x0, y0;
      if (lado == 0) { x0 = pos; y0 = -4; }
      else if (lado == 1) { x0 = pos; y0 = 68; }
      else if (lado == 2) { x0 = -4; y0 = pos % 64; }
      else { x0 = 132; y0 = pos % 64; }

      uint8_t idx = (uint8_t)(((uint16_t)i * COR_PUNTOS) / N_ESTRELLAS);
      int dx = cx + corX(idx), dy = cy + corY(idx);

      float p = suaveSalida(t01(t, A_TELE + i * 16, A_TELE + 760 + i * 16));
      int x = red(x0 + (dx - x0) * p);
      int y = red(y0 + (dy - y0) * p);

      if (p <= 0.02f) continue;                  // todavia no sale del borde
      if (p >= 1.0f) { destello(dx, dy, 0); continue; }

      // estela corta hacia atras, para que se sienta el movimiento
      float pa = p - 0.05f;
      if (pa < 0) pa = 0;
      pa = suaveSalida(pa);
      linea(red(x0 + (dx - x0) * pa), red(y0 + (dy - y0) * pa), x, y);
      // y la cabeza, que es lo que la hace parecer estrella y no rayita
      destello(x, y, p > 0.88f ? 2 : 1);
    }
    return;
  }

  // --- se cierra el contorno ---
  if (t < A_CONTORNO) {
    for (uint8_t i = 0; i < N_ESTRELLAS; i++) {
      uint8_t idx = (uint8_t)(((uint16_t)i * COR_PUNTOS) / N_ESTRELLAS);
      punto(cx + corX(idx), cy + corY(idx));
    }
    uint8_t n = (uint8_t)red(COR_PUNTOS * suave(t01(t, A_ESTRELLAS, A_CONTORNO)));
    corazonContorno(cx, cy, 256, n);
    return;
  }

  // --- se llena de abajo hacia arriba ---
  if (t < A_RELLENO) {
    corazonContorno(cx, cy, 256, COR_PUNTOS);
    float p = suave(t01(t, A_CONTORNO, A_RELLENO));
    int abajo = cy + COR_Y0 + COR_ALTO;
    int nivel = red(abajo - (COR_ALTO + 2) * p);
    corazonRelleno(cx, cy, 256, ENCENDER, nivel + 1);
    uint8_t fase = (uint8_t)(t / 45);
    for (int8_t x = -24; x <= 24; x++) {
      int sy = nivel + (int8_t)pgm_read_byte(&ONDA[(uint8_t)(x + fase) & 7]);
      int fila = sy - cy - COR_Y0;
      if (fila < 0 || fila >= COR_ALTO) continue;
      int8_t a0 = (int8_t)pgm_read_byte(&COR_TRAMOS[fila * 4 + 0]);
      int8_t b0 = (int8_t)pgm_read_byte(&COR_TRAMOS[fila * 4 + 1]);
      int8_t a1 = (int8_t)pgm_read_byte(&COR_TRAMOS[fila * 4 + 2]);
      int8_t b1 = (int8_t)pgm_read_byte(&COR_TRAMOS[fila * 4 + 3]);
      if ((x >= a0 && x <= b0) || (a1 <= b1 && x >= a1 && x <= b1))
        punto(cx + x, sy, INVERTIR);
    }
    return;
  }

  // --- los latidos ---
  float extra = 0.0f;
  if (t < A_LATIDOS) {
    extra = pulso(t, A_RELLENO + 60, 520) + pulso(t, A_RELLENO + 660, 520);
    const uint16_t inicios[2] = { (uint16_t)(A_RELLENO + 140), (uint16_t)(A_RELLENO + 740) };
    for (uint8_t k = 0; k < 2; k++) {
      float u = t01(t, inicios[k], inicios[k] + 600);
      if (u <= 0.0f || u >= 1.0f) continue;
      int r = red(20 + 22 * suaveSalida(u));
      if (u < 0.45f) circulo(cx, cy, r);
      else if (u < 0.75f) circuloPunteado(cx, cy, r, 2);
      else circuloPunteado(cx, cy, r, 4);
    }
  }
  corazonRelleno(cx, cy, red(escala * (1.0f + extra)));

  // --- la dedicatoria ---
  if (t >= (uint32_t)A_LATIDOS + 300) {
    uint8_t esc = (anchoTextoP(TXT_PARA, 2) - 2) <= 126 ? 2 : 1;
    textoCentradoP(yPara, TXT_PARA_, 1);
    uint8_t total = strlen_P(TXT_PARA);
    float avance = t01(t, A_LATIDOS + 420, A_LATIDOS + 420 + (uint32_t)total * 70);
    uint8_t mostrados = (uint8_t)(total * avance);
    if (mostrados > total) mostrados = total;
    if (mostrados > 0) {
      strncpy_P(buf2, TXT_PARA, mostrados);
      buf2[mostrados] = 0;
      int wTotal = anchoTextoP(TXT_PARA, esc) - esc;
      int x0 = 64 - wTotal / 2;
      texto(x0, yNombre, buf2, esc);
      if (mostrados < total && ((t / 120) & 1) == 0)
        caja(x0 + anchoTexto(buf2, esc), yNombre, esc == 2 ? 8 : 4, 7 * esc);
    }
  }
  if (t >= (uint32_t)A_TEXTO - 500) {
    float p = t01(t, A_TEXTO - 500, A_TEXTO);
    for (uint8_t i = 0; i < lineasFrase; i++) {
      recorrerLineas(TXT_FRASE, 21, i, buf, nullptr);
      int w = anchoTexto(buf, 1) - 1;
      texto(64 - w / 2, yFrase + i * 8, buf, 1);
    }
    difuminar(0, yFrase - 1, 128, lineasFrase * 8 + 2, (uint8_t)red(p * 17));
  }

  // --- la cortina para entrar al menu ---
  if (t >= (uint32_t)A_FIN - 200) {
    float p = suaveEntrada(t01(t, A_FIN - 200, A_FIN));
    int h = red(32 * p);
    caja(0, 0, 128, h, APAGAR);
    caja(0, 64 - h, 128, h, APAGAR);
  }
}

// -------------------------------------------------------- piezas comunes --

static uint8_t nivelPila() {
#if MEDIR_PILA
  uint16_t crudo = analogRead(PIN_PILA);
  // el divisor parte el voltaje a la mitad; la referencia es la propia VCC
  uint32_t mv = ((uint32_t)crudo * 3300UL * 2UL) / 1023UL;
  if (mv <= PILA_VACIA_MV) return 0;
  if (mv >= PILA_LLENA_MV) return 4;
  return (uint8_t)(((mv - PILA_VACIA_MV) * 4UL) / (PILA_LLENA_MV - PILA_VACIA_MV));
#else
  return 3;
#endif
}

static void barraEstado(PGM_P titulo, bool conCorazon = true) {
  if (conCorazon) {
    uint16_t u = est.tiempo % 1600;
    bitmapP(2, 3, ICO_CORAZONMINI_W, ICO_CORAZONMINI_H, ICO_CORAZONMINI);
    if (u < 128 || (u > 224 && u < 352)) marco(1, 2, 10, 10);
  }
  if (titulo) textoP(14, 3, titulo, 1);

  const int x = 116;
  marco(x, 3, 10, 7);
  lineaV(x + 10, 5, 3);
  uint8_t n = nivelPila();
  if (n > 0) caja(x + 2, 5, n * 2, 3);

  if (est.volumen == 0) bitmapP(104, 2, ICO_MUDO_W, ICO_MUDO_H, ICO_MUDO);
  else bitmapP(104, 2, ICO_BOCINA_W, ICO_BOCINA_H, ICO_BOCINA);

  lineaH(0, BARRA_ALTO, 128);
}

/**
 * Texto que se desliza solo si no cabe. Siempre recorta, incluso cuando
 * cabe: si no, un renglon a medio salir de una lista se dibujaria encima
 * de la barra de estado. clipY/clipAlto permiten recortar por una ventana
 * mas chica que el texto. Deja el recorte en pantalla llena.
 */
static void marquesina(int x, int y, int w, const char* s, uint8_t escala,
                       uint8_t color = ENCENDER,
                       int clipY = -32768, int clipAlto = -32768) {
  int cy = (clipY == -32768) ? y : clipY;
  int ch = (clipAlto == -32768) ? 7 * escala : clipAlto;
  if (ch <= 0 || w <= 0) return;

  int tw = anchoTexto(s, escala) - escala;
  recortar(x, cy, w, ch);
  if (tw <= w) {
    texto(x, y, s, escala, color);
  } else {
    const uint16_t ESPERA = 1300, MS_POR_PIXEL = 38;
    uint32_t ciclo = tw + 20;
    uint32_t periodo = ESPERA + ciclo * MS_POR_PIXEL;
    uint32_t tt = est.tMarquesina % periodo;
    int off = tt < ESPERA ? 0 : (int)((tt - ESPERA) / MS_POR_PIXEL);
    texto(x - off, y, s, escala, color);
    if (off > 0) texto(x - off + ciclo, y, s, escala, color);
  }
  sinRecorte();
}

static void barraDesplazamiento(uint8_t total, uint8_t visibles, float primero) {
  if (total <= visibles) return;
  const int x = 125;
  int alto = 64 - LISTA_Y - 1;
  lineaV(x + 1, LISTA_Y, alto);
  int h = redDiv((int32_t)alto * visibles, total);
  if (h < 4) h = 4;
  int y = LISTA_Y + red(((alto - h) * primero) / (total - visibles));
  caja(x, y, 3, h);
}

typedef void (*FnTexto)(uint8_t i, char* dest);

static void dibujarLista(uint8_t total, uint8_t sel, FnTexto textoDe,
                         FnTexto valorDe, bool resaltarValor) {
  int desp = red(est.desplazamiento);
  int yResalte = LISTA_Y + red(est.resalte) - desp;
  cajaRedonda(1, yResalte, 122, FILA_ALTO - 1, 3);

  for (uint8_t i = 0; i < total; i++) {
    int y = LISTA_Y + i * FILA_ALTO - desp;
    if (y + FILA_ALTO < LISTA_Y || y > 63) continue;
    bool seleccionado = (i == sel);
    uint8_t color = seleccionado ? APAGAR : ENCENDER;

    textoDe(i, buf);
    buf2[0] = 0;
    if (valorDe) valorDe(i, buf2);
    bool editando = resaltarValor && seleccionado && est.editandoAjuste;
    int anchoVal = buf2[0] ? anchoTexto(buf2, 1) - 1 : 0;
    int anchoTxt = 118 - (buf2[0] ? (editando ? anchoVal + 16 : anchoVal + 3) : 0);

    // el renglon puede estar saliendose por arriba: la ventana de recorte
    // se queda dentro de la lista para no pintar sobre la barra de estado
    int cy = max(y + 2, (int)LISTA_Y);
    int ch = min(y + 9, 64) - cy;
    if (seleccionado) {
      marquesina(5, y + 2, anchoTxt, buf, 1, color, cy, ch);
    } else if (ch > 0) {
      recortar(5, cy, anchoTxt, ch);
      texto(5, y + 2, buf, 1, color);
    }
    recortar(0, LISTA_Y, 128, 64 - LISTA_Y);

    if (buf2[0]) {
      if (editando) {
        // el renglon ya esta en blanco: el valor se marca al reves, con las
        // flechitas dentro del recuadro para que nunca se salgan del borde
        int wTot = anchoVal + 14;
        int x0 = 121 - wTot;
        caja(x0 - 1, y + 1, wTot + 3, FILA_ALTO - 3, APAGAR);
        caracter(x0, y + 2, CHR_FLECHA_I, 1, ENCENDER);
        texto(x0 + 7, y + 2, buf2, 1, ENCENDER);
        caracter(x0 + 9 + anchoVal, y + 2, CHR_FLECHA_D, 1, ENCENDER);
      } else {
        textoDerecha(121, y + 2, buf2, 1, color);
      }
    }
    sinRecorte();
  }
  barraDesplazamiento(total, FILAS_VISIBLES, est.desplazamiento / FILA_ALTO);
}

// ------------------------------------------------------------ pantallas ---

static void dibujarMenu() {
  barraEstado(TIT_INICIO);
  float base = -est.menuSelAnim * 128.0f;
  for (uint8_t i = 0; i < TOTAL_MENU; i++) {
    int x = red(base + i * 128);
    if (x <= -128 || x >= 128) continue;
    recortar(0, BARRA_ALTO + 1, 128, 64 - BARRA_ALTO - 1);
    if (i == 0) bitmapP(x + 56, 18, ICO_NOTA_W, ICO_NOTA_H, ICO_NOTA);
    else if (i == 1) bitmapP(x + 56, 18, ICO_CARTA_W, ICO_CARTA_H, ICO_CARTA);
    else bitmapP(x + 56, 18, ICO_ENGRANE_W, ICO_ENGRANE_H, ICO_ENGRANE);
    PGM_P nombre = deTabla(NOMBRES_MENU, i);
    int w = anchoTextoP(nombre, 1) - 1;
    textoP(x + 64 - w / 2, 40, nombre, 1);
    sinRecorte();
  }
  for (uint8_t i = 0; i < TOTAL_MENU; i++) {
    int x = 64 - (TOTAL_MENU * 8) / 2 + i * 8 + 4;
    if (i == est.menuSel) disco(x, 56, 2);
    else punto(x, 56);
  }
}

/** Las canciones que vienen en el JSON tienen nombre; las que Camila
 *  agregue despues salen como "Cancion 09". */
static void nombreCancion(uint8_t i, char* dest) {
  if (i < TOTAL_CANCIONES) {
    strncpy_P(dest, canTitulo(i), 40);
    dest[40] = 0;
  } else {
    strcpy_P(dest, TXT_CANCION_N);
    dosDigitos(i + 1, dest + 8);
  }
}

static void artistaCancion(uint8_t i, char* dest) {
  strncpy_P(dest, i < TOTAL_CANCIONES ? canArtista(i) : TXT_SIN_NOMBRE, 40);
  dest[40] = 0;
}

/** 0 = no sabemos cuanto dura (cancion agregada despues). */
static uint16_t duracionCancion(uint8_t i) {
  return i < TOTAL_CANCIONES ? canDur(i) : 0;
}

static void textoCancion(uint8_t i, char* dest) {
  dosDigitos(i + 1, dest);
  dest[2] = ' '; dest[3] = ' ';
  nombreCancion(i, dest + 4);
}

static void textoCarta(uint8_t i, char* dest) {
  strncpy_P(dest, carTitulo(i), 40);
  dest[40] = 0;
}

static void textoAjuste(uint8_t i, char* dest) {
  strncpy_P(dest, deTabla(NOMBRES_AJUSTES, i), 40);
  dest[40] = 0;
}

static uint8_t valorAjuste(uint8_t i) {
  switch (i) {
    case 0: return est.volumen;
    case 1: return est.ecualizador;
    case 2: return est.repetir;
    case 3: return est.brillo;
    default: return 0;
  }
}

static void ponerAjuste(uint8_t i, int v) {
  switch (i) {
    case 0: est.volumen = lim8(v, 0, 30); df::volumen(est.volumen); break;
    case 1: est.ecualizador = lim8(v, 0, 5); df::ecualizador(est.ecualizador); break;
    case 2: est.repetir = lim8(v, 0, 2); break;
    case 3: est.brillo = lim8(v, 0, 3); break;
    default: return;
  }
  ajustesSucios = true;
}

static void valorDeAjuste(uint8_t i, char* dest) {
  switch (i) {
    case 0: utoa(est.volumen, dest, 10); break;
    case 1: strncpy_P(dest, deTabla(NOMBRES_EQ, est.ecualizador), 20); dest[20] = 0; break;
    case 2: strncpy_P(dest, deTabla(NOMBRES_REPETIR, est.repetir), 20); dest[20] = 0; break;
    case 3: strncpy_P(dest, deTabla(NOMBRES_BRILLO, est.brillo), 20); dest[20] = 0; break;
    default: dest[0] = CHR_FLECHA_D; dest[1] = 0; break;   // Memoria, Acerca de
  }
}

static void dibujarOverlayVolumen() {
  if (est.tiempo > est.overlayVolHasta) return;
  uint32_t restante = est.overlayVolHasta - est.tiempo;
  float ap = suaveSalida(t01(DUR_OVERLAY_VOL - restante, 0, 120));
  int w = red(96 * ap), h = red(34 * ap);
  if (w < 8 || h < 8) return;
  int x = 64 - (w >> 1), y = 32 - (h >> 1);
  cajaRedonda(x, y, w, h, 4, APAGAR);
  marcoRedondo(x, y, w, h, 4);
  if (w < 90) return;
  if (est.volumen == 0) bitmapP(x + 6, y + 5, ICO_MUDO_W, ICO_MUDO_H, ICO_MUDO);
  else bitmapP(x + 6, y + 5, ICO_BOCINA_W, ICO_BOCINA_H, ICO_BOCINA);
  textoP(x + 20, y + 6, TXT_VOLUMEN, 1);
  uint8_t llenos = (uint8_t)(((uint16_t)est.volumen * 15 + 15) / 30);
  for (uint8_t i = 0; i < 15; i++) {
    if (i < llenos) caja(x + 7 + i * 6, y + 18, 4, 9);
    else caja(x + 7 + i * 6, y + 23, 4, 4);
  }
}

static void dibujarReproductor() {
  dosDigitos(est.pista + 1, buf2);
  buf2[2] = '/';
  dosDigitos(nCanciones, buf2 + 3);
  barraEstado(nullptr);
  texto(14, 3, buf2, 1);

  nombreCancion(est.pista, buf);
  marquesina(2, 16, 124, buf, 2);
  artistaCancion(est.pista, buf);
  marquesina(2, 32, 124, buf, 1);

  if (est.reproduciendo) bitmapP(3, 40, ICO_PLAY_W, ICO_PLAY_H, ICO_PLAY);
  else bitmapP(3, 40, ICO_PAUSA_W, ICO_PAUSA_H, ICO_PAUSA);
  if (est.repetir != 0) bitmapP(116, 40, ICO_REPETIR_W, ICO_REPETIR_H, ICO_REPETIR);

  for (uint8_t i = 0; i < 16; i++) {
    int h = est.reproduciendo ? red(est.barras[i]) : 1;
    if (h > 0) caja(32 + i * 4, 47 - h, 3, h);
  }

  uint16_t dur = duracionCancion(est.pista);
  marco(2, 50, 124, 4);
  if (dur > 0) {
    float p = est.transcurrido / (float)dur;
    if (p > 1.0f) p = 1.0f;
    if (p < 0.0f) p = 0.0f;
    caja(3, 51, red(122 * p), 2);
  } else {
    // no sabemos cuanto dura: un bloque que va y viene
    const uint16_t CICLO = 2400;
    uint16_t tt = est.tiempo % CICLO;
    float u = tt < CICLO / 2 ? tt / (CICLO / 2.0f)
                             : 1.0f - (tt - CICLO / 2) / (CICLO / 2.0f);
    caja(3 + red((122 - 24) * u), 51, 24, 2);
  }

  tiempoTexto((uint16_t)est.transcurrido, buf2);
  texto(2, 56, buf2, 1);
  if (dur > 0) { tiempoTexto(dur, buf2); textoDerecha(126, 56, buf2, 1); }
  else textoDerechaP(126, 56, TXT_SIN_TIEMPO, 1);

  dibujarOverlayVolumen();
}

static void dibujarLector() {
  barraEstado(nullptr, false);
  strncpy_P(buf, carTitulo(est.selCarta), 40); buf[40] = 0;
  recortar(0, 0, 122, BARRA_ALTO);
  marquesina(2, 3, 120, buf, 1);
  sinRecorte();
  lineaH(0, BARRA_ALTO, 128);

  PGM_P txt = carTexto(est.selCarta);
  uint16_t totalChars;
  uint8_t nLineas = contarLineas(txt, ANCHO_LECTOR, &totalChars);
  uint16_t mostrados = (uint16_t)est.lectorRevelado;

  recortar(0, LISTA_Y, 123, 64 - LISTA_Y);
  for (uint8_t i = 0; i < nLineas; i++) {
    if (mostrados == 0) break;
    recorrerLineas(txt, ANCHO_LECTOR, i, buf, nullptr);
    uint8_t largo = strlen(buf);
    if (mostrados < largo) buf[mostrados] = 0;
    mostrados = (mostrados > largo) ? (mostrados - largo) : 0;
    int y = LISTA_Y + red((i - est.lectorLinea) * 8.0f);
    if (y > 63 || y < LISTA_Y - 8) continue;
    texto(2, y, buf, 1);
  }
  sinRecorte();

  if (nLineas > LINEAS_LECTOR) {
    const int x = 125;
    int alto = 64 - LISTA_Y - 1;
    lineaV(x + 1, LISTA_Y, alto);
    int h = redDiv((int32_t)alto * LINEAS_LECTOR, nLineas);
    if (h < 4) h = 4;
    int y = LISTA_Y + red(((alto - h) * est.lectorLinea) / (nLineas - LINEAS_LECTOR));
    caja(x, y, 3, h);
  }
}

/** Cuantos bytes de RAM le quedan libres al Arduino ahorita mismo. */
static int ramLibre() {
  char tope;
  return (int)&tope - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

static void dibujarMemoria() {
  barraEstado(TIT_MEMORIA);

  // --- canciones: lo unico que de verdad se puede quedar sin espacio ---
  textoP(2, 16, TXT_CANCIONES_, 1);
  dosDigitos(nCanciones, buf2);
  buf2[2] = '/';
  buf2[3] = '9'; buf2[4] = '9'; buf2[5] = 0;
  textoDerecha(126, 16, buf2, 1);

  marco(2, 26, 124, 7);
  int lleno = ((int32_t)(nCanciones)*122 + 49) / 99;
  if (lleno > 0) caja(3, 27, lleno, 5);

  uint8_t libres = nCanciones >= 99 ? 0 : (uint8_t)(99 - nCanciones);
  if (libres == 0) {
    textoCentradoP(37, TXT_LLENA, 1);
  } else {
    // "Te caben 88 mas", armado a mano para centrarlo bien
    strcpy_P(buf, TXT_CABEN);
    utoa(libres, buf + strlen(buf), 10);
    strcat_P(buf, TXT_MAS);
    int w = anchoTexto(buf, 1) - 1;
    texto(64 - w / 2, 37, buf, 1);
  }

  lineaH(2, 45, 124);

  textoP(2, 48, TXT_CARTAS_, 1);
  utoa(TOTAL_CARTAS, buf2, 10);
  textoDerecha(126, 48, buf2, 1);

  textoP(2, 57, TXT_RAM, 1);
  int libre = ramLibre();
  if (libre < 0) libre = 0;
  utoa((unsigned)libre, buf2, 10);
  strcat(buf2, " b");
  textoDerecha(126, 57, buf2, 1);
}

static void dibujarAcerca() {
  barraEstado(TIT_ACERCA);
  uint16_t u = est.tiempo % 1200;
  float uu = u / 1200.0f;
  float extra = uu < 0.18f ? suaveSalida(uu / 0.18f) * 0.25f
              : (uu < 0.40f ? 0.25f * (1.0f - suave((uu - 0.18f) / 0.22f)) : 0.0f);
  corazonRelleno(22, 38, red(110 * (1.0f + extra)));
  textoP(44, 22, PSTR("Para"), 1);
  textoP(44, 32, TXT_PARA, 1);
  textoP(44, 44, TXT_DE_, 1);
  textoP(44 + 3 * FUENTE_AVANCE, 44, TXT_DE, 1);
  textoP(44, 54, TXT_VERSION, 1);
}

// ------------------------------------------------------------ navegacion --

static void ajustarScroll(uint8_t sel, uint8_t total) {
  est.tMarquesina = 0;
  est.resalteObj = sel * FILA_ALTO;
  int maxDesp = (int)total * FILA_ALTO - FILAS_VISIBLES * FILA_ALTO;
  if (maxDesp < 0) maxDesp = 0;
  int d = (int)est.desplazamientoObj;
  if (sel * FILA_ALTO < d) d = sel * FILA_ALTO;
  if ((sel + 1) * FILA_ALTO > d + FILAS_VISIBLES * FILA_ALTO)
    d = (sel + 1) * FILA_ALTO - FILAS_VISIBLES * FILA_ALTO;
  if (d < 0) d = 0;
  if (d > maxDesp) d = maxDesp;
  est.desplazamientoObj = d;
}

static void irA(Pantalla p) {
  est.pantalla = p;
  est.tPantalla = 0;
  est.tMarquesina = 0;
  est.transicionHasta = est.tiempo + DUR_TRANSICION;
  if (p == P_CANCIONES) ajustarScroll(est.selCancion, nCanciones);
  if (p == P_CARTAS) ajustarScroll(est.selCarta, TOTAL_CARTAS);
  if (p == P_AJUSTES) ajustarScroll(est.selAjuste, TOTAL_AJUSTES);
  if (p == P_LECTOR) { est.lectorLinea = 0; est.lectorLineaObj = 0; est.lectorRevelado = 0; }
}

static void ponerPista(int n, bool reproducir = true) {
  est.tMarquesina = 0;
  while (n < 0) n += nCanciones;
  est.pista = n % nCanciones;
  est.selCancion = est.pista;
  est.transcurrido = 0;
  est.reproduciendo = reproducir;
  est.ignorarBusyHasta = est.tiempo + 700;
  if (reproducir) df::reproducirCarpeta(CARPETA_SD, est.pista + 1);
}

static void cambiarVolumen(int8_t d) {
  est.volumen = lim8((int)est.volumen + d, 0, 30);
  df::volumen(est.volumen);
  est.overlayVolHasta = est.tiempo + DUR_OVERLAY_VOL;
  ajustesSucios = true;
}

static void terminarArranque() {
  est.pantalla = P_MENU;
  est.tPantalla = 0;
  est.transicionHasta = est.tiempo + DUR_TRANSICION;
}

void evento(uint8_t boton, uint8_t tipo) {
  if (est.pantalla == P_ARRANQUE) { terminarArranque(); return; }
  bool atras = (boton == BOTON_OK && tipo == PULSO_LARGO);

  switch (est.pantalla) {
    case P_MENU:
      if (boton == BOTON_IZQ && tipo != PULSO_LARGO)
        est.menuSel = (est.menuSel + TOTAL_MENU - 1) % TOTAL_MENU;
      else if (boton == BOTON_DER && tipo != PULSO_LARGO)
        est.menuSel = (est.menuSel + 1) % TOTAL_MENU;
      else if (boton == BOTON_OK && tipo == PULSO_CORTO) {
        if (est.menuSel == 0) irA(P_CANCIONES);
        else if (est.menuSel == 1) irA(P_CARTAS);
        else irA(P_AJUSTES);
      }
      break;

    case P_CANCIONES:
      if (atras) { irA(P_MENU); break; }
      if (boton == BOTON_IZQ && est.selCancion > 0) est.selCancion--;
      if (boton == BOTON_DER && est.selCancion < nCanciones - 1) est.selCancion++;
      if (boton == BOTON_IZQ || boton == BOTON_DER)
        ajustarScroll(est.selCancion, nCanciones);
      if (boton == BOTON_OK && tipo == PULSO_CORTO) {
        ponerPista(est.selCancion);
        irA(P_REPRODUCTOR);
      }
      break;

    case P_REPRODUCTOR:
      if (atras) { irA(P_CANCIONES); break; }
      if (tipo == PULSO_REPITE) { cambiarVolumen(boton == BOTON_IZQ ? -1 : +1); break; }
      if (boton == BOTON_IZQ && tipo == PULSO_CORTO) {
        if (est.transcurrido > 3.0f) {
          est.transcurrido = 0;
          est.ignorarBusyHasta = est.tiempo + 700;
          df::reproducirCarpeta(CARPETA_SD, est.pista + 1);
        } else ponerPista((int)est.pista - 1);
      }
      if (boton == BOTON_DER && tipo == PULSO_CORTO) ponerPista((int)est.pista + 1);
      if (boton == BOTON_OK && tipo == PULSO_CORTO) {
        est.reproduciendo = !est.reproduciendo;
        if (est.reproduciendo) {
          // al reanudar, el pin BUSY tarda un poco en volver a bajar
          est.ignorarBusyHasta = est.tiempo + 700;
          df::reanudar();
        } else df::pausar();
      }
      break;

    case P_CARTAS:
      if (atras) { irA(P_MENU); break; }
      if (boton == BOTON_IZQ && est.selCarta > 0) est.selCarta--;
      if (boton == BOTON_DER && est.selCarta < TOTAL_CARTAS - 1) est.selCarta++;
      if (boton == BOTON_IZQ || boton == BOTON_DER)
        ajustarScroll(est.selCarta, TOTAL_CARTAS);
      if (boton == BOTON_OK && tipo == PULSO_CORTO) irA(P_LECTOR);
      break;

    case P_LECTOR: {
      if (atras) { irA(P_CARTAS); break; }
      uint16_t totalChars;
      uint8_t nLineas = contarLineas(carTexto(est.selCarta), ANCHO_LECTOR, &totalChars);
      if (est.lectorRevelado < totalChars) { est.lectorRevelado = totalChars; break; }
      uint8_t maxLinea = nLineas > LINEAS_LECTOR ? nLineas - LINEAS_LECTOR : 0;
      if (boton == BOTON_IZQ && est.lectorLineaObj > 0) est.lectorLineaObj--;
      if (boton == BOTON_DER && est.lectorLineaObj < maxLinea) est.lectorLineaObj++;
      break;
    }

    case P_AJUSTES:
      if (atras) { est.editandoAjuste = false; irA(P_MENU); break; }
      if (est.editandoAjuste) {
        if (boton == BOTON_IZQ) ponerAjuste(est.selAjuste, (int)valorAjuste(est.selAjuste) - 1);
        if (boton == BOTON_DER) ponerAjuste(est.selAjuste, (int)valorAjuste(est.selAjuste) + 1);
        if (boton == BOTON_OK && tipo == PULSO_CORTO) est.editandoAjuste = false;
      } else {
        if (boton == BOTON_IZQ && est.selAjuste > 0) est.selAjuste--;
        if (boton == BOTON_DER && est.selAjuste < TOTAL_AJUSTES - 1) est.selAjuste++;
        if (boton == BOTON_IZQ || boton == BOTON_DER)
          ajustarScroll(est.selAjuste, TOTAL_AJUSTES);
        if (boton == BOTON_OK && tipo == PULSO_CORTO) {
          if (est.selAjuste == 4) irA(P_MEMORIA);
          else if (est.selAjuste == 5) irA(P_ACERCA);
          else est.editandoAjuste = true;
        }
      }
      break;

    case P_MEMORIA:
    case P_ACERCA:
      if (atras || (boton == BOTON_OK && tipo == PULSO_CORTO)) irA(P_AJUSTES);
      break;

    default: break;
  }
}

// ----------------------------------------------------------------- ciclo --

void actualizar(uint16_t dt) {
  est.tiempo += dt;
  est.tPantalla += dt;
  est.tMarquesina += dt;

  if (est.pantalla == P_ARRANQUE) {
    if (est.tiempo >= A_FIN) terminarArranque();
    return;
  }

  est.menuSelAnim = acercar(est.menuSelAnim, est.menuSel, dt, 90);
  est.desplazamiento = acercar(est.desplazamiento, est.desplazamientoObj, dt, 70);
  est.resalte = acercar(est.resalte, est.resalteObj, dt, 60);
  est.lectorLinea = acercar(est.lectorLinea, est.lectorLineaObj, dt, 70);

  if (est.pantalla == P_LECTOR) {
    uint16_t totalChars;
    contarLineas(carTexto(est.selCarta), ANCHO_LECTOR, &totalChars);
    if (est.lectorRevelado < totalChars) {
      est.lectorRevelado += dt * 0.055f;
      if (est.lectorRevelado > totalChars) est.lectorRevelado = totalChars;
    }
  }

  if (est.reproduciendo) {
    est.transcurrido += dt / 1000.0f;
    uint16_t dur = duracionCancion(est.pista);
    // El pin BUSY es lo que manda. La duracion del JSON es solo un respaldo
    // por si ese cable no esta; para las canciones que Camila agregue
    // despues no hay duracion, asi que ahi BUSY es la unica senial.
    bool termino = (est.tiempo > est.ignorarBusyHasta &&
                    est.transcurrido > 2.0f && !df::ocupado()) ||
                   (dur > 0 && est.transcurrido >= dur);
    if (termino) {
      if (est.repetir == 1) {
        est.transcurrido = 0;
        est.ignorarBusyHasta = est.tiempo + 700;
        df::reproducirCarpeta(CARPETA_SD, est.pista + 1);
      } else if (est.repetir == 2) {
        ponerPista((int)est.pista + 1);
      } else if (est.pista + 1 < nCanciones) {
        ponerPista((int)est.pista + 1);
      } else {
        est.reproduciendo = false;
        if (dur > 0) est.transcurrido = dur;
        df::pausar();
      }
    }
  }

  est.tBarras += dt;
  if (est.tBarras > 70) {
    est.tBarras = 0;
    for (uint8_t i = 0; i < 16; i++)
      est.barrasObj[i] = est.reproduciendo ? 1 + (aleatorio() % 7) : 1;
  }
  for (uint8_t i = 0; i < 16; i++)
    est.barras[i] = acercar(est.barras[i], est.barrasObj[i], dt, 55);
}

void dibujar() {
  if (est.pantalla == P_ARRANQUE) { dibujarArranque(est.tiempo); return; }

  limpiar();
  switch (est.pantalla) {
    case P_MENU: dibujarMenu(); break;
    case P_CANCIONES:
      barraEstado(TIT_CANCIONES);
      dibujarLista(nCanciones, est.selCancion, textoCancion, nullptr, false);
      break;
    case P_REPRODUCTOR: dibujarReproductor(); break;
    case P_CARTAS:
      barraEstado(TIT_CARTAS);
      dibujarLista(TOTAL_CARTAS, est.selCarta, textoCarta, nullptr, false);
      break;
    case P_LECTOR: dibujarLector(); break;
    case P_AJUSTES:
      barraEstado(TIT_AJUSTES);
      dibujarLista(TOTAL_AJUSTES, est.selAjuste, textoAjuste, valorDeAjuste, true);
      break;
    case P_MEMORIA: dibujarMemoria(); break;
    case P_ACERCA: dibujarAcerca(); break;
    default: break;
  }

  if (est.tiempo < est.transicionHasta) {
    float p = 1.0f - t01(est.transicionHasta - est.tiempo, 0, DUR_TRANSICION);
    int h = red(32 * (1.0f - suaveSalida(p)));
    if (h > 0) {
      caja(0, 0, 128, h, APAGAR);
      caja(0, 64 - h, 128, h, APAGAR);
      lineaH(0, h, 128);
      lineaH(0, 63 - h, 128);
    }
  }
}

// ------------------------------------------------------------- arranque ---

#define EE_MARCA 0
#define EE_VOL   1
#define EE_EQ    2
#define EE_REP   3
#define EE_BRI   4
#define MARCA_VALIDA 0x5A

void guardarAjustes() {
#if GUARDAR_AJUSTES
  EEPROM.update(EE_MARCA, MARCA_VALIDA);
  EEPROM.update(EE_VOL, est.volumen);
  EEPROM.update(EE_EQ, est.ecualizador);
  EEPROM.update(EE_REP, est.repetir);
  EEPROM.update(EE_BRI, est.brillo);
#endif
  ajustesSucios = false;
}

bool hayCambiosPorGuardar() { return ajustesSucios; }
Pantalla pantallaActual() { return est.pantalla; }
uint8_t brilloActual() { return est.brillo; }

void iniciar() {
  memset(&est, 0, sizeof(est));
  est.pantalla = P_ARRANQUE;
  est.volumen = VOLUMEN_INICIAL;
  est.ecualizador = ECUALIZADOR_INICIAL;
  est.repetir = 2;
  est.brillo = 2;
  for (uint8_t i = 0; i < 16; i++) { est.barras[i] = 1; est.barrasObj[i] = 1; }

#if GUARDAR_AJUSTES
  if (EEPROM.read(EE_MARCA) == MARCA_VALIDA) {
    est.volumen = min((uint8_t)EEPROM.read(EE_VOL), (uint8_t)30);
    est.ecualizador = min((uint8_t)EEPROM.read(EE_EQ), (uint8_t)5);
    est.repetir = min((uint8_t)EEPROM.read(EE_REP), (uint8_t)2);
    est.brillo = min((uint8_t)EEPROM.read(EE_BRI), (uint8_t)3);
  }
#endif

#if SALTAR_ARRANQUE
  est.pantalla = P_MENU;
#endif

  // el DFPlayer arranca en su volumen de fabrica: hay que decirle el nuestro
  df::volumen(est.volumen);
  df::ecualizador(est.ecualizador);

  // cuantos archivos hay de verdad en la microSD
  int16_t detectado = df::consultarCantidad(CARPETA_SD);
  if (detectado > 0) nCanciones = detectado > 99 ? 99 : (uint8_t)detectado;
  else nCanciones = TOTAL_CANCIONES;   // el modulo no contesto
}

}  // namespace ui
