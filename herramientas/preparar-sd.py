# -*- coding: utf-8 -*-
"""
Copia canciones a la microSD del Soundpod, con los nombres y el orden que
el DFPlayer necesita.

Por que hace falta una herramienta y no basta con arrastrar los archivos:

  1. El DFPlayer no lee los nombres de verdad. Busca archivos que empiecen
     con tres digitos (001.mp3, 002.mp3...) dentro de carpetas de dos
     digitos (01, 02...). Si el archivo se llama "Cancion bonita.mp3", el
     modulo ni lo ve.
  2. Ademas se porta mejor si los archivos se escribieron en orden. Windows
     copia una seleccion en el orden que se le antoja.
  3. Windows y macOS dejan archivos ocultos en la tarjeta (._algo, .Trashes)
     que el modulo cuenta como si fueran canciones.

Uso:

    python herramientas/preparar-sd.py E:\\ --desde "C:\\Users\\yo\\Music\\regalo"

    python herramientas/preparar-sd.py E:\\ --desde nuevas --agregar
    python herramientas/preparar-sd.py                       (lista las unidades)

Opciones:
    --agregar          no borra lo que ya hay: acomoda las nuevas al final
    --actualizar-json  escribe los nombres en contenido/contenido.json
    --si               no pregunta nada
"""

import argparse
import json
import os
import re
import shutil
import string
import sys
import unicodedata

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARPETA = "01"
EXTENSIONES = (".mp3", ".wav", ".MP3", ".WAV")
MAX_PISTAS = 99
MAX_LARGO_TITULO = 34


# --------------------------------------------------------------- unidades --

def unidades_candidatas():
    """Unidades extraibles donde podria estar la microSD."""
    salida = []
    if hasattr(os, "listdrives"):
        unidades = os.listdrives()
    else:
        unidades = ["%s:\\" % l for l in string.ascii_uppercase]
    for u in unidades:
        if u.upper().startswith("C:"):
            continue
        try:
            total, _usado, libre = shutil.disk_usage(u)
        except OSError:
            continue
        salida.append((u, total, libre))
    return salida


def mostrar_unidades():
    cand = unidades_candidatas()
    if not cand:
        print("No vi ninguna unidad aparte de C:. Mete la microSD y vuelve")
        print("a correr esto.")
        return
    print("Unidades donde podria estar la microSD:")
    for u, total, libre in cand:
        print("  %-6s  %5.1f GB en total, %5.1f GB libres"
              % (u, total / 1e9, libre / 1e9))
    print("")
    print("Corre otra vez poniendo la que sea, por ejemplo:")
    print("  python herramientas/preparar-sd.py %s --desde <carpeta con mp3>"
          % cand[0][0])


# ------------------------------------------------------------- utilidades --

def orden_natural(nombre):
    """Para que 'pista2' quede antes que 'pista10'."""
    partes = re.split(r"(\d+)", nombre.lower())
    return [int(p) if p.isdigit() else p for p in partes]


def titulo_desde_nombre(nombre):
    """Convierte 'Los_Angeles - 03. Cancion.mp3' en algo presentable."""
    t = os.path.splitext(nombre)[0]
    t = re.sub(r"^\s*\d+\s*[-._)]\s*", "", t)   # numero de pista al inicio
    t = t.replace("_", " ")
    t = re.sub(r"\s+", " ", t).strip()
    if len(t) > MAX_LARGO_TITULO:
        t = t[:MAX_LARGO_TITULO - 1].rstrip() + "."
    return t or "Sin titulo"


def sin_acentos_raros(texto):
    """Avisa de caracteres que la pantalla no sabe dibujar."""
    malos = set()
    for ch in texto:
        if ch in " \t":
            continue
        n = unicodedata.normalize("NFC", ch)
        if ord(n) > 0x2666:
            malos.add(ch)
    return malos


def copiar_en_orden(origen, destino):
    """Copia un archivo y lo deja escrito de verdad en la tarjeta antes de
    seguir con el siguiente, para que el orden en la FAT sea el nuestro."""
    with open(origen, "rb") as f_in, open(destino, "wb") as f_out:
        shutil.copyfileobj(f_in, f_out, length=1024 * 256)
        f_out.flush()
        os.fsync(f_out.fileno())


# Solo esta basura conocida. Nada de borrar cualquier archivo que empiece
# con punto, no vaya a ser que alguien apunte esto a la carpeta equivocada.
BASURA = (".trashes", ".spotlight-v100", ".fseventsd", ".ds_store",
          "thumbs.db", "desktop.ini")


def limpiar_basura(ruta):
    """Borra los archivos ocultos que el DFPlayer contaria como canciones."""
    borrados = []
    if not os.path.isdir(ruta):
        return borrados
    for nombre in os.listdir(ruta):
        completo = os.path.join(ruta, nombre)
        if not os.path.isfile(completo):
            continue
        if nombre.startswith("._") or nombre.lower() in BASURA:
            try:
                os.remove(completo)
                borrados.append(nombre)
            except OSError:
                pass
    return borrados


def pistas_actuales(ruta):
    """Los NNN.mp3 que ya estan en la carpeta, en orden."""
    encontradas = []
    if not os.path.isdir(ruta):
        return encontradas
    for nombre in sorted(os.listdir(ruta)):
        m = re.match(r"^(\d{3})\.(mp3|wav)$", nombre, re.IGNORECASE)
        if m:
            encontradas.append((int(m.group(1)), nombre))
    encontradas.sort()
    return encontradas


# ------------------------------------------------------------------ main ---

def main():
    ap = argparse.ArgumentParser(add_help=True, description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("destino", nargs="?",
                    help="la unidad de la microSD, por ejemplo E:\\")
    ap.add_argument("--desde", help="carpeta con los mp3 a copiar")
    ap.add_argument("--agregar", action="store_true",
                    help="conservar lo que ya hay y poner las nuevas al final")
    ap.add_argument("--actualizar-json", action="store_true",
                    help="escribir tambien los nombres en contenido.json")
    ap.add_argument("--si", action="store_true", help="no preguntar")
    args = ap.parse_args()

    if not args.destino:
        mostrar_unidades()
        return 0

    destino_raiz = args.destino
    absoluto = os.path.abspath(destino_raiz)
    unidad, resto = os.path.splitdrive(absoluto)
    unidad_sistema = os.path.splitdrive(os.environ.get("SystemRoot", "C:"))[0]
    if resto.strip("\\/") == "" and unidad.upper() == unidad_sistema.upper():
        print("Eso es la raiz del disco donde vive Windows, no la microSD.")
        print("Me niego.")
        return 1
    if not os.path.isdir(destino_raiz):
        print("No encuentro %s. Revisa que la tarjeta este metida." % destino_raiz)
        return 1

    carpeta_destino = os.path.join(destino_raiz, CARPETA)

    # --- que vamos a copiar ---
    nuevos = []
    if args.desde:
        if not os.path.isdir(args.desde):
            print("No encuentro la carpeta %s" % args.desde)
            return 1
        for nombre in sorted(os.listdir(args.desde), key=orden_natural):
            if nombre.endswith(EXTENSIONES):
                nuevos.append(os.path.join(args.desde, nombre))
        if not nuevos:
            print("En %s no hay ningun .mp3" % args.desde)
            return 1

    existentes = pistas_actuales(carpeta_destino)
    # Reemplazar solo tiene sentido si de verdad vamos a copiar algo. Sin
    # --desde esto es una revision y no debe tocar nada.
    reemplazar = bool(nuevos) and not args.agregar
    if args.agregar:
        primera = (existentes[-1][0] + 1) if existentes else 1
    else:
        primera = 1

    total_final = (len(existentes) if args.agregar else 0) + len(nuevos)
    if total_final > MAX_PISTAS:
        print("Son %d canciones y el DFPlayer solo maneja %d por carpeta."
              % (total_final, MAX_PISTAS))
        return 1

    # --- plan ---
    print("")
    print("microSD:  %s" % destino_raiz)
    print("Carpeta:  %s" % carpeta_destino)
    if existentes:
        print("Ya hay %d cancion(es) en la tarjeta." % len(existentes))
        if reemplazar:
            print("  Se van a BORRAR (usa --agregar si no quieres eso).")
    print("")
    if nuevos:
        print("Se van a copiar:")
        for i, origen in enumerate(nuevos):
            print("  %03d.mp3  <-  %s" % (primera + i, os.path.basename(origen)))
    else:
        print("No diste --desde, asi que solo voy a limpiar y revisar.")
    print("")

    if not args.si and (nuevos or reemplazar):
        try:
            if input("Le damos? [s/N] ").strip().lower() not in ("s", "si", "y"):
                print("Cancelado, no toque nada.")
                return 0
        except EOFError:
            print("No hay quien conteste; usa --si si lo corres sin terminal.")
            return 1

    # --- manos a la obra ---
    os.makedirs(carpeta_destino, exist_ok=True)

    if reemplazar:
        for _n, nombre in existentes:
            os.remove(os.path.join(carpeta_destino, nombre))

    basura = limpiar_basura(carpeta_destino)
    basura += limpiar_basura(destino_raiz)
    if basura:
        print("Borre %d archivo(s) oculto(s) que el modulo contaria como "
              "canciones." % len(basura))

    for i, origen in enumerate(nuevos):
        numero = primera + i
        nombre_destino = "%03d%s" % (numero, os.path.splitext(origen)[1].lower())
        print("  copiando %s ..." % nombre_destino, end="", flush=True)
        copiar_en_orden(origen, os.path.join(carpeta_destino, nombre_destino))
        print(" listo")

    final = pistas_actuales(carpeta_destino)
    print("")
    print("En la tarjeta quedaron %d cancion(es)." % len(final))

    # --- cuanto espacio queda ---
    # El aparato no puede saber esto: el DFPlayer solo sabe contar archivos.
    # Desde aqui si se ve, asi que lo decimos.
    try:
        _total, _usado, libre = shutil.disk_usage(destino_raiz)
        ocupado = sum(
            os.path.getsize(os.path.join(carpeta_destino, n))
            for _i, n in final) if final else 0
        promedio = (ocupado / len(final)) if final else 4 * 1024 * 1024
        caben_espacio = int(libre / promedio) if promedio else 0
        caben_limite = MAX_PISTAS - len(final)
        caben = min(caben_espacio, caben_limite)

        print("Espacio libre: %.0f MB." % (libre / 1e6), end=" ")
        if caben_limite <= 0:
            print("Ya llegaste al limite de %d por carpeta." % MAX_PISTAS)
        elif caben_espacio < caben_limite:
            print("Caben como %d canciones mas (por espacio)." % caben)
        else:
            print("Caben %d canciones mas (limite del DFPlayer)." % caben)
    except OSError:
        pass

    # --- nombres bonitos en el JSON ---
    if args.actualizar_json and nuevos:
        ruta_json = os.path.join(RAIZ, "contenido", "contenido.json")
        with open(ruta_json, encoding="utf-8") as f:
            datos = json.load(f)
        if not args.agregar:
            datos["canciones"] = []
        for origen in nuevos:
            titulo = titulo_desde_nombre(os.path.basename(origen))
            malos = sin_acentos_raros(titulo)
            if malos:
                print("  aviso: %r tiene caracteres que la pantalla no "
                      "dibuja: %s" % (titulo, " ".join(sorted(malos))))
            datos["canciones"].append({
                "titulo": titulo,
                "artista": "",
                "duracion": 0,
            })
        with open(ruta_json, "w", encoding="utf-8", newline="\n") as f:
            json.dump(datos, f, ensure_ascii=False, indent=2)
            f.write("\n")
        print("")
        print("Actualice contenido/contenido.json con los nombres.")
        print("Revisalos (y ponles 'artista' y 'duracion' si quieres), luego:")
        print("  python herramientas/generar.py")
        print("y vuelve a subir el firmware para que salgan los nombres.")
    elif nuevos:
        conocidos = 0
        ruta_json = os.path.join(RAIZ, "contenido", "contenido.json")
        try:
            with open(ruta_json, encoding="utf-8") as f:
                conocidos = len(json.load(f).get("canciones", []))
        except (OSError, ValueError):
            pass

        print("")
        if args.agregar:
            print("Ojo con los nombres: el firmware solo conoce las primeras")
            print("%d canciones. De la %02d en adelante la pantalla va a decir"
                  % (conocidos, conocidos + 1))
            print("'Cancion %02d' y no va a saber cuanto duran (la barra de"
                  % (conocidos + 1))
            print("progreso se mueve de un lado a otro en vez de llenarse).")
        else:
            print("OJO: cambiaste las canciones de la tarjeta pero no los")
            print("nombres. El firmware todavia cree que la 001 se llama como")
            print("decia antes, asi que la pantalla va a mostrar nombres")
            print("EQUIVOCADOS para las primeras %d." % min(len(final), conocidos))
        print("")
        print("Para que salgan bien, corre esto otra vez agregando")
        print("--actualizar-json, y despues:")
        print("  python herramientas/generar.py")
        print("  arduino-cli compile --fqbn arduino:avr:pro:cpu=8MHzatmega328 firmware/soundpod")
        print("  arduino-cli upload -p COM3 --fqbn arduino:avr:pro:cpu=8MHzatmega328 firmware/soundpod")

    # Un ultimo vistazo: que el JSON y la tarjeta cuenten lo mismo.
    try:
        with open(os.path.join(RAIZ, "contenido", "contenido.json"),
                  encoding="utf-8") as f:
            en_json = len(json.load(f).get("canciones", []))
        if en_json > len(final):
            print("")
            print("Aviso: contenido.json tiene %d canciones y en la tarjeta"
                  % en_json)
            print("hay %d. El aparato se guia por la tarjeta, asi que las %d"
                  % (len(final), en_json - len(final)))
            print("de mas del JSON simplemente no apareceran.")
    except (OSError, ValueError):
        pass

    print("")
    print("Saca la tarjeta con 'Expulsar' de Windows, no la jales de golpe.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
