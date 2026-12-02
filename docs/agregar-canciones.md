# Cómo le agrega canciones Camila

La idea: ella baja la música en su laptop, conecta el aparato y las pasa.
Esto explica cómo se conecta, qué hace falta y qué pasa con los nombres.

---

## 1. Cómo llegan los archivos del laptop a la microSD

La música vive en la microSD que está metida en el DFPlayer. Hay dos
maneras de llegar a ella, y conviene **hacer las dos**: una es segura y la
otra es más cómoda pero depende de qué módulo te tocó.

### Ruta A — la ranura al alcance (esta siempre funciona)

Monta el DFPlayer de modo que **la ranura de la microSD quede asomada por
una orilla de la caja**. Camila saca la tarjeta con la uña, la mete en el
lector de su laptop (o en un adaptador de $40 si no tiene lector), copia y
la regresa.

Si quieres que se vea más limpio, hay **extensores de microSD**: un cable
plano con la tarjeta de un lado y un conector del otro. Pegas la tarjeta
al ras de la caja y el DFPlayer queda donde quieras adentro.

Esta ruta no depende de nada ni se puede romper. Diseña la caja para esto
aunque también hagas la ruta B.

### Ruta B — que el aparato se vea como una memoria USB

El DFPlayer tiene dos pines, **14 (USB+) y 15 (USB−)**, que son un puerto
USB de verdad. Si los conectas a las líneas de datos del conector USB-C,
al enchufarlo a la laptop **la microSD aparece como una unidad extraíble**,
igual que una memoria. Camila arrastra los MP3 y ya.

Lo que hace falta:

- Un conector USB-C que saque **D+ y D−**, no nada más la corriente. El
  módulo de carga que compró casi seguro solo usa VBUS y GND, así que
  necesitas una **tablilla USB-C con pines de datos** (que traiga sus
  resistencias de 5.1 kΩ en CC1 y CC2, si no, una laptop con puerto C no
  le va a dar corriente).
- De esa tablilla: VBUS y GND al módulo de carga como siempre, y D+/D− a
  los pines 14 y 15 del DFPlayer.
- El interruptor **encendido** al conectarlo, porque el DFPlayer tiene que
  estar alimentado para que la laptop lo vea.

**El pero, y es importante:** esto funciona en los DFPlayer Mini con chip
**YX5200**, que son los originales. Muchos clones que venden ahora traen
MH2024K o GD3200B y **no hacen modo memoria USB**; los pines están pero no
responden. No hay forma de saberlo sin probar.

Mira el chip cuadrado grande del módulo con una lupa y busca el nombre. Si
dice YX5200, tienes buenas probabilidades. Si dice otra cosa, quédate con
la ruta A.

> Dos cosas más de la ruta B: mientras la laptop está leyendo la tarjeta,
> el Arduino sigue encendido mandándole órdenes al DFPlayer. No debería
> pasar nada malo, pero si ves cosas raras, lo prudente es copiar, expulsar
> desde Windows y apagar y prender el aparato.

---

## 2. Los archivos tienen que llamarse de cierta forma

El DFPlayer **no lee los nombres**. Busca archivos que empiecen con tres
dígitos dentro de carpetas de dos dígitos:

```
microSD
└── 01
    ├── 001.mp3
    ├── 002.mp3
    └── 003.mp3
```

Si Camila arrastra `Mi cancion favorita.mp3` tal cual, el módulo ni lo ve.
Por eso hay una herramienta que lo hace bien:

```powershell
python herramientas/preparar-sd.py
```

Sin argumentos te dice qué unidades ve, para que sepas cuál es la tarjeta.
Después:

```powershell
python herramientas/preparar-sd.py E:\ --desde "C:\Users\camila\Music\nuevas" --agregar
```

Eso:

- las acomoda en orden natural (`10.mp3` va después de `2.mp3`, no antes);
- las renombra a `001.mp3`, `002.mp3`, …;
- las escribe **una por una, en orden** (el DFPlayer se porta mejor así);
- borra la basura que deja Windows y macOS (`._algo`, `Thumbs.db`,
  `.Trashes`), que si no, el módulo la cuenta como si fueran canciones;
- te enseña el plan y pregunta antes de tocar nada.

Sin `--agregar` borra lo que había y empieza de cero.

---

## 3. Los nombres en la pantalla

Aquí está el detalle que no se puede esquivar: **los títulos viven en el
firmware, no en la tarjeta.** El Arduino no tiene manera de leer la microSD
(está conectada al DFPlayer, no a él) y no le sobra memoria para hacerlo.

Así que pasa esto:

| Situación | Qué muestra la pantalla |
|---|---|
| Canción que está en `contenido.json` | su título y su subtítulo, bien |
| Canción que Camila agregó después | `Cancion 09`, sin duración |

Una canción sin duración conocida **suena completa igual** (el firmware se
guía por el pin BUSY del DFPlayer), nada más que la barra de progreso se
mueve de un lado a otro en vez de llenarse, y donde iría la duración dice
`--:--`.

Si quiere los nombres bonitos, hay que volver a programar el Arduino. La
herramienta deja el JSON listo:

```powershell
python herramientas/preparar-sd.py E:\ --desde nuevas --agregar --actualizar-json
python herramientas/generar.py
arduino-cli compile --fqbn arduino:avr:pro:cpu=8MHzatmega328 firmware/soundpod
arduino-cli upload -p COM3 --fqbn arduino:avr:pro:cpu=8MHzatmega328 firmware/soundpod
```

Para eso hace falta que los pines de programación (`DTR`, `TXO`, `RXI`,
`VCC`, `GND`) queden alcanzables. Si vas a hacer la caja, **deja esos cinco
pines asomados o con un conector**; si no, hay que abrirla cada vez.

> Decisión de diseño que vale la pena pensar: si Camila va a agregar
> canciones seguido y no le importan los nombres, con la ranura de la
> microSD a la mano basta y la caja puede ir cerrada. Si quiere los nombres
> bien, deja también el conector de programación.

---

## 4. El aparato se entera solo de cuántas hay

Al encender, el firmware le pregunta al DFPlayer cuántos archivos hay en la
carpeta `01` (comando `0x4E`) y arma la lista con ese número. Por eso no
hay que reprogramar nada para que **aparezcan** las canciones nuevas: nada
más para ponerles nombre.

Para que esa pregunta funcione tiene que estar el cable del **`TX` del
DFPlayer (pin 3) al `D10` del Arduino**. En la tabla de conexiones venía
como opcional; con este cambio ya no lo es. Si falta, el aparato cae de
vuelta a las canciones que trae el firmware y las nuevas no aparecen.

También necesita el **pin `BUSY` (16) conectado a `D5`**, que es como sabe
que una canción terminó. El firmware es listo con esto: mientras no haya
visto nunca ese pin en bajo, no se fía de él (si no, creería que toda
canción acaba a los dos segundos). Pero sin ese cable, las canciones sin
duración conocida no avanzan solas: hay que darle al botón.

---

## 5. Probarlo sin tener el aparato

En el simulador, el panel de la derecha tiene **"Canciones en la tarjeta"**.
Súbelo de 8 a 12 y vas a ver exactamente lo que verá ella: la lista crece,
las nuevas salen como `Cancion 09`, y en el reproductor la barra de
progreso se mueve de lado a lado con `--:--`.
