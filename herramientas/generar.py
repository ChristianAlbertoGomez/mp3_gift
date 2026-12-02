# -*- coding: utf-8 -*-
"""
Generador de recursos del Soundpod.

Toma fuente.py (pixeles) y contenido/contenido.json (texto del regalo) y
escribe cuatro archivos:

    firmware/soundpod/recursos.h    fuente e iconos en PROGMEM
    firmware/soundpod/contenido.h   canciones y cartas en PROGMEM
    simulador/js/recursos.js        los mismos pixeles para el simulador
    simulador/js/contenido.js       el mismo texto para el simulador

Asi el simulador y el aparato real nunca se desincronizan.

Uso:  python herramientas/generar.py
"""

import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fuente import GLIFOS, ICONOS, ANCHO_GLIFO, ALTO_GLIFO  # noqa: E402

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE_CODIGO = 32  # el glifo 0 es el espacio


# --------------------------------------------------------------------------
# Conversion de arte ASCII a bytes
# --------------------------------------------------------------------------

def glifo_a_columnas(arte):
    """5 bytes, uno por columna. El bit 0 es la fila de arriba."""
    filas = arte.split("/")
    if len(filas) != ALTO_GLIFO:
        raise ValueError("el glifo debe tener %d filas, tiene %d: %r"
                         % (ALTO_GLIFO, len(filas), arte))
    for f in filas:
        if len(f) != ANCHO_GLIFO:
            raise ValueError("fila de %d caracteres en vez de %d: %r"
                             % (len(f), ANCHO_GLIFO, f))
    columnas = []
    for x in range(ANCHO_GLIFO):
        b = 0
        for y in range(ALTO_GLIFO):
            if filas[y][x] == "#":
                b |= (1 << y)
        columnas.append(b)
    return columnas


def icono_a_bytes(filas):
    """Bytes por fila, 1 byte por cada 8 pixeles. El bit 0 es el de mas a la
    izquierda de ese grupo (igual que un XBM)."""
    alto = len(filas)
    ancho = len(filas[0])
    for f in filas:
        if len(f) != ancho:
            raise ValueError("el icono tiene filas de distinto ancho")
    bytes_por_fila = (ancho + 7) // 8
    datos = []
    for y in range(alto):
        for bloque in range(bytes_por_fila):
            b = 0
            for bit in range(8):
                x = bloque * 8 + bit
                if x < ancho and filas[y][x] == "#":
                    b |= (1 << bit)
            datos.append(b)
    return ancho, alto, datos


# --------------------------------------------------------------------------
# Codificacion de texto
# --------------------------------------------------------------------------

MAPA = {}
for i, (ch, _arte) in enumerate(GLIFOS):
    MAPA[ch] = i + BASE_CODIGO

# Equivalencias para no romper nada si en el JSON se cuela un caracter
# parecido (comillas curvas, guion largo, puntos suspensivos...).
EQUIVALENTES = {
    "‘": "'", "’": "'", "“": "\"", "”": "\"",
    "–": "-", "—": "-", " ": " ", "…": "...",
    "à": "á", "è": "é", "ì": "í",
    "ò": "ó", "ù": "ú",
}

_avisados = set()


def codificar(texto):
    """Texto -> lista de codigos de byte que entiende el renderizador."""
    salida = []
    for ch in texto:
        if ch in MAPA:
            salida.append(MAPA[ch])
            continue
        sust = EQUIVALENTES.get(ch)
        if sust is not None:
            for c2 in sust:
                salida.append(MAPA.get(c2, MAPA["?"]))
            continue
        if ch not in _avisados:
            _avisados.add(ch)
            print("  aviso: el caracter %r no esta en la fuente, lo cambio "
                  "por '?'" % ch)
        salida.append(MAPA["?"])
    return salida


def cadena_c(texto):
    """Cadena de C con escapes octales para todo lo que no sea ASCII seguro."""
    partes = []
    for codigo in codificar(texto):
        if 32 <= codigo <= 126 and chr(codigo) not in ('"', "\\", "?"):
            partes.append(chr(codigo))
        else:
            partes.append("\\%03o" % codigo)
    return '"' + "".join(partes) + '"'


def cadena_js(texto):
    return json.dumps(texto, ensure_ascii=False)


# --------------------------------------------------------------------------
# Formato de salida
# --------------------------------------------------------------------------

def lista_bytes(datos, por_linea=16, sangria="  "):
    lineas = []
    for i in range(0, len(datos), por_linea):
        trozo = datos[i:i + por_linea]
        lineas.append(sangria + ", ".join("0x%02X" % b for b in trozo))
    return ",\n".join(lineas)


def escribir(ruta, texto):
    ruta_abs = os.path.join(RAIZ, ruta)
    os.makedirs(os.path.dirname(ruta_abs), exist_ok=True)
    with open(ruta_abs, "w", encoding="utf-8", newline="\n") as f:
        f.write(texto)
    print("  escrito  %s  (%d bytes)" % (ruta, len(texto.encode("utf-8"))))


# --------------------------------------------------------------------------
# recursos.h / recursos.js
# --------------------------------------------------------------------------

def generar_recursos():
    datos_fuente = []
    for ch, arte in GLIFOS:
        datos_fuente.extend(glifo_a_columnas(arte))

    iconos = {}
    for nombre, filas in ICONOS.items():
        iconos[nombre] = icono_a_bytes(filas)

    n_glifos = len(GLIFOS)
    aviso = ("// ARCHIVO GENERADO por herramientas/generar.py.\n"
             "// No lo edites a mano: edita herramientas/fuente.py y vuelve\n"
             "// a correr el generador.\n")

    # ---- C ----
    h = [aviso, "#pragma once", "#include <Arduino.h>", "",
         "#define FUENTE_ANCHO   %d" % ANCHO_GLIFO,
         "#define FUENTE_ALTO    %d" % ALTO_GLIFO,
         "#define FUENTE_AVANCE  %d  // ancho + 1 pixel de separacion"
         % (ANCHO_GLIFO + 1),
         "#define FUENTE_BASE    %d" % BASE_CODIGO,
         "#define FUENTE_GLIFOS  %d" % n_glifos,
         "",
         "// %d glifos x %d columnas. El bit 0 de cada byte es la fila de arriba."
         % (n_glifos, ANCHO_GLIFO),
         "const uint8_t FUENTE5x7[] PROGMEM = {",
         lista_bytes(datos_fuente, por_linea=ANCHO_GLIFO * 4),
         "};", ""]

    # Codigos de los simbolos que el firmware necesita nombrar. Se generan
    # para que no queden numeros magicos regados si cambia la fuente.
    simbolos = {
        "CORAZON": "♥", "NOTA": "♪", "FLECHA_D": "→",
        "FLECHA_I": "←", "VINIETA": "•", "GRADO": "°",
    }
    h.append("// codigos de los simbolos dentro de la fuente")
    for nombre, ch in simbolos.items():
        h.append("#define CHR_%s %d" % (nombre, MAPA[ch]))
    h.append("")

    for nombre in sorted(iconos):
        ancho, alto, datos = iconos[nombre]
        may = nombre.upper()
        h.append("#define ICO_%s_W %d" % (may, ancho))
        h.append("#define ICO_%s_H %d" % (may, alto))
        h.append("const uint8_t ICO_%s[] PROGMEM = {" % may)
        h.append(lista_bytes(datos, por_linea=8))
        h.append("};")
        h.append("")
    escribir("firmware/soundpod/recursos.h", "\n".join(h))

    # ---- JS ----
    j = [aviso.replace("//", "//"), "",
         "export const FUENTE_ANCHO  = %d;" % ANCHO_GLIFO,
         "export const FUENTE_ALTO   = %d;" % ALTO_GLIFO,
         "export const FUENTE_AVANCE = %d;" % (ANCHO_GLIFO + 1),
         "export const FUENTE_BASE   = %d;" % BASE_CODIGO,
         "export const FUENTE_GLIFOS = %d;" % n_glifos,
         "",
         "export const FUENTE5x7 = new Uint8Array([",
         lista_bytes(datos_fuente, por_linea=ANCHO_GLIFO * 4),
         "]);", "",
         "// caracter -> codigo interno que usa dibujarTexto()",
         "export const MAPA_CARACTERES = {"]
    for ch, _arte in GLIFOS:
        j.append("  %s: %d," % (json.dumps(ch, ensure_ascii=False), MAPA[ch]))
    j.append("};")
    j.append("")
    j.append("export const EQUIVALENTES = {")
    for a, b in EQUIVALENTES.items():
        j.append("  %s: %s," % (json.dumps(a), json.dumps(b, ensure_ascii=False)))
    j.append("};")
    j.append("")
    j.append("export const ICONOS = {")
    for nombre in sorted(iconos):
        ancho, alto, datos = iconos[nombre]
        j.append("  %s: { w: %d, h: %d, datos: new Uint8Array([" % (nombre, ancho, alto))
        j.append(lista_bytes(datos, por_linea=8, sangria="    "))
        j.append("  ]) },")
    j.append("};")
    escribir("simulador/js/recursos.js", "\n".join(j))


# --------------------------------------------------------------------------
# contenido.h / contenido.js
# --------------------------------------------------------------------------

def generar_contenido():
    ruta = os.path.join(RAIZ, "contenido", "contenido.json")
    with open(ruta, encoding="utf-8") as f:
        c = json.load(f)

    canciones = c["canciones"]
    cartas = c["cartas"]
    if not canciones:
        raise ValueError("contenido.json no tiene canciones")
    if len(canciones) > 99:
        raise ValueError("maximo 99 canciones (limite de una carpeta del DFPlayer)")

    aviso = ("// ARCHIVO GENERADO por herramientas/generar.py.\n"
             "// No lo edites a mano: edita contenido/contenido.json y vuelve\n"
             "// a correr el generador.\n")

    # ---- C ----
    h = [aviso, "#pragma once", "#include <Arduino.h>", "",
         "#define TOTAL_CANCIONES %d" % len(canciones),
         "#define TOTAL_CARTAS    %d" % len(cartas),
         "",
         "const char TXT_PARA[]   PROGMEM = %s;" % cadena_c(c["para"]),
         "const char TXT_DE[]     PROGMEM = %s;" % cadena_c(c["de"]),
         "const char TXT_FRASE[]  PROGMEM = %s;" % cadena_c(c["fraseArranque"]),
         "",
         "#define VOLUMEN_INICIAL     %d" % int(c.get("volumenInicial", 18)),
         "#define ECUALIZADOR_INICIAL %d" % int(c.get("ecualizadorInicial", 0)),
         ""]

    for i, s in enumerate(canciones):
        h.append("const char CAN_T%02d[] PROGMEM = %s;" % (i, cadena_c(s["titulo"])))
        h.append("const char CAN_A%02d[] PROGMEM = %s;" % (i, cadena_c(s["artista"])))
    h.append("")
    h.append("struct Cancion { const char* titulo; const char* artista; uint16_t duracion; };")
    h.append("const Cancion CANCIONES[TOTAL_CANCIONES] PROGMEM = {")
    for i, s in enumerate(canciones):
        h.append("  { CAN_T%02d, CAN_A%02d, %d }," % (i, i, int(s["duracion"])))
    h.append("};")
    h.append("")

    for i, l in enumerate(cartas):
        h.append("const char CAR_T%02d[] PROGMEM = %s;" % (i, cadena_c(l["titulo"])))
        h.append("const char CAR_X%02d[] PROGMEM = %s;" % (i, cadena_c(l["texto"])))
    h.append("")
    h.append("struct Carta { const char* titulo; const char* texto; };")
    h.append("const Carta CARTAS[TOTAL_CARTAS] PROGMEM = {")
    for i, _l in enumerate(cartas):
        h.append("  { CAR_T%02d, CAR_X%02d }," % (i, i))
    h.append("};")
    escribir("firmware/soundpod/contenido.h", "\n".join(h))

    # ---- JS ----
    j = [aviso, "",
         "export const PARA  = %s;" % cadena_js(c["para"]),
         "export const DE    = %s;" % cadena_js(c["de"]),
         "export const FRASE = %s;" % cadena_js(c["fraseArranque"]),
         "export const VOLUMEN_INICIAL = %d;" % int(c.get("volumenInicial", 18)),
         "export const ECUALIZADOR_INICIAL = %d;" % int(c.get("ecualizadorInicial", 0)),
         "",
         "export const CANCIONES = ["]
    for s in canciones:
        j.append("  { titulo: %s, artista: %s, duracion: %d }," % (
            cadena_js(s["titulo"]), cadena_js(s["artista"]), int(s["duracion"])))
    j.append("];")
    j.append("")
    j.append("export const CARTAS = [")
    for l in cartas:
        j.append("  { titulo: %s, texto: %s }," % (
            cadena_js(l["titulo"]), cadena_js(l["texto"])))
    j.append("];")
    escribir("simulador/js/contenido.js", "\n".join(j))

    # Resumen util para preparar la microSD
    print("")
    print("  Archivos que debe tener la microSD, en la carpeta 01:")
    for i, s in enumerate(canciones):
        print("    %03d.mp3  ->  %s" % (i + 1, s["titulo"]))


# --------------------------------------------------------------------------
# Geometria del corazon de la animacion de arranque
# --------------------------------------------------------------------------
#
# Se calcula aqui una sola vez y se guarda como tablas, para que el Arduino
# no tenga que hacer senos ni cosenos (es lento y come memoria de programa).
#
#   PUNTOS_CORAZON  48 puntos repartidos por el contorno, para dibujarlo y
#                   para que las "estrellas" del arranque aterricen en el.
#   FILAS_CORAZON   por cada renglon, los tramos horizontales rellenos. El
#                   corazon tiene dos tramos arriba (el hueco entre los dos
#                   lobulos) y uno solo del hueco para abajo.
#
# Todo esta en el tamanio natural; en tiempo real se escala con un factor
# 8.8 (256 = tamanio natural), que es lo que hace que lata.

N_PUNTOS_CORAZON = 48
ESCALA_CORAZON = 1.42


def _curva_corazon(t):
    x = 16.0 * math.sin(t) ** 3
    y = -(13.0 * math.cos(t) - 5.0 * math.cos(2 * t)
          - 2.0 * math.cos(3 * t) - math.cos(4 * t))
    return x * ESCALA_CORAZON, y * ESCALA_CORAZON


def _puntos_equiespaciados(n):
    """n puntos repartidos por longitud de arco, no por angulo: asi quedan
    parejitos en la punta de abajo, que es donde la curva corre mas rapido."""
    muestras = 2000
    crudos = [_curva_corazon(2 * math.pi * i / muestras) for i in range(muestras + 1)]
    acumulado = [0.0]
    for i in range(1, len(crudos)):
        dx = crudos[i][0] - crudos[i - 1][0]
        dy = crudos[i][1] - crudos[i - 1][1]
        acumulado.append(acumulado[-1] + math.hypot(dx, dy))
    total = acumulado[-1]
    puntos = []
    j = 0
    for k in range(n):
        objetivo = total * k / n
        while j < len(acumulado) - 1 and acumulado[j + 1] < objetivo:
            j += 1
        puntos.append((int(round(crudos[j][0])), int(round(crudos[j][1]))))
    return puntos


def _tramos_corazon():
    """Rasteriza el poligono y saca los tramos llenos de cada renglon."""
    contorno = [_curva_corazon(2 * math.pi * i / 720) for i in range(720)]
    ys = [p[1] for p in contorno]
    y_min = int(math.floor(min(ys)))
    y_max = int(math.ceil(max(ys)))
    xs = [p[0] for p in contorno]
    x_min = int(math.floor(min(xs)))
    x_max = int(math.ceil(max(xs)))

    filas = []
    for y in range(y_min, y_max + 1):
        yc = y + 0.5
        cortes = []
        for i in range(len(contorno)):
            x1, y1 = contorno[i]
            x2, y2 = contorno[(i + 1) % len(contorno)]
            if (y1 <= yc < y2) or (y2 <= yc < y1):
                t = (yc - y1) / (y2 - y1)
                cortes.append(x1 + t * (x2 - x1))
        cortes.sort()
        tramos = []
        for i in range(0, len(cortes) - 1, 2):
            a = int(math.floor(cortes[i] + 0.5))
            b = int(math.ceil(cortes[i + 1] - 0.5))
            if b >= a:
                tramos.append((a, b))
        filas.append((y, tramos))

    # Normalizamos a dos tramos por renglon: el segundo se marca vacio con
    # a > b cuando no existe.
    tabla = []
    for y, tramos in filas:
        if not tramos:
            continue
        if len(tramos) == 1:
            a0, b0 = tramos[0]
            tabla.append((a0, b0, 1, 0))
        else:
            a0, b0 = tramos[0]
            a1, b1 = tramos[-1]
            tabla.append((a0, b0, a1, b1))
    return y_min, y_max, x_min, x_max, tabla


def generar_corazon():
    puntos = _puntos_equiespaciados(N_PUNTOS_CORAZON)
    y_min, y_max, x_min, x_max, tabla = _tramos_corazon()

    aviso = ("// ARCHIVO GENERADO por herramientas/generar.py.\n"
             "// Geometria del corazon de la animacion de arranque.\n")

    datos_puntos = []
    for x, y in puntos:
        datos_puntos.append(x & 0xFF)
        datos_puntos.append(y & 0xFF)
    datos_filas = []
    for a0, b0, a1, b1 in tabla:
        datos_filas.extend([a0 & 0xFF, b0 & 0xFF, a1 & 0xFF, b1 & 0xFF])

    h = [aviso, "#pragma once", "#include <Arduino.h>", "",
         "#define COR_PUNTOS   %d" % N_PUNTOS_CORAZON,
         "#define COR_FILAS    %d" % len(tabla),
         "#define COR_Y0       (%d)   // renglon de arriba, relativo al centro" % y_min,
         "#define COR_ANCHO    %d" % (x_max - x_min + 1),
         "#define COR_ALTO     %d" % len(tabla),
         "",
         "// pares (x, y) con signo, relativos al centro del corazon",
         "const int8_t COR_CONTORNO[] PROGMEM = {",
         lista_bytes(datos_puntos, por_linea=12).replace("0x", "(int8_t)0x"),
         "};", "",
         "// por renglon: inicio y fin del tramo izquierdo, y del derecho",
         "const int8_t COR_TRAMOS[] PROGMEM = {",
         lista_bytes(datos_filas, por_linea=12).replace("0x", "(int8_t)0x"),
         "};", ""]
    escribir("firmware/soundpod/corazon.h", "\n".join(h))

    j = [aviso, "",
         "export const COR_PUNTOS = %d;" % N_PUNTOS_CORAZON,
         "export const COR_Y0     = %d;" % y_min,
         "export const COR_ANCHO  = %d;" % (x_max - x_min + 1),
         "export const COR_ALTO   = %d;" % len(tabla),
         "",
         "export const COR_CONTORNO = new Int8Array([",
         _lista_con_signo([x for p in puntos for x in p]),
         "]);", "",
         "export const COR_TRAMOS = new Int8Array([",
         _lista_con_signo([v for fila in tabla for v in fila]),
         "]);"]
    escribir("simulador/js/corazon.js", "\n".join(j))


def _lista_con_signo(valores, por_linea=12):
    lineas = []
    for i in range(0, len(valores), por_linea):
        lineas.append("  " + ", ".join("%d" % v for v in valores[i:i + por_linea]))
    return ",\n".join(lineas)


def main():
    print("Generando recursos del Soundpod...")
    generar_recursos()
    generar_corazon()
    generar_contenido()
    print("")
    print("Listo.")


if __name__ == "__main__":
    main()
