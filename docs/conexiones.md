# Conexiones

Todo va soldado o en protoboard. No hace falta ningún circuito impreso.

## Antes de cablear: ¿qué Pro Mini es?

Hay dos versiones del Arduino Pro Mini y **cambia el cableado de la batería**.
Mira el reverso de la placa: trae impreso `3.3V 8MHz` o `5V 16MHz`. Si no se
alcanza a ver, mide el voltaje del pin VCC con el programador conectado.

| Versión | Qué hacer con la batería de 3.7 V |
|---|---|
| **3.3 V / 8 MHz** (la buena para este proyecto) | La batería va directo a `VCC`, **saltándose el regulador**. El ATmega328P a 8 MHz aguanta hasta 5.5 V, así que 3.7–4.2 V le quedan perfectos. |
| **5 V / 16 MHz** | A 16 MHz el chip necesita por lo menos ~4 V y la batería baja de ahí. Hay que meter un elevador a 5 V (un MT3608 chiquito, o un módulo de carga que ya traiga salida de 5 V) entre la batería y `VCC`. |

Si resulta ser la de 5 V y no quieres comprar el elevador, la otra salida es
regrabarle el gestor de arranque como "Pro Mini 3.3 V 8 MHz". Funciona, pero
hay que hacerlo con otro Arduino de programador.

### Primero: ¿qué batería es?

Antes de nada, hay que estar seguros de cuál batería es, porque hay una que
**no sirve** para esto.

| Lo que dice la batería | ¿Sirve? |
|---|---|
| **3.7 V**, tipo LiPo (la plana de bolsita) o 18650 | **Sí.** Es la de este proyecto. "3.7 V" es el voltaje nominal: en realidad va de 4.2 V llena a ~3.3 V vacía. |
| **3 V**, una pila de botón tipo CR2032 | **No.** Aguanta unos pocos miliamperios y el módulo de audio pide picos de ~200 mA. Se le cae el voltaje y el aparato se reinicia solo. |
| **3 V**, dos pilas AAA en serie | **A medias.** Arrancan, pero bajan de 3.2 V rápido y ahí el módulo de audio se apaga. Y no son recargables, así que se acaba el USB-C. |

Si la que compró es de **3 V de botón o de pilas AAA**, hay que cambiarla
por una LiPo de 3.7 V antes de seguir. No es por quisquillosos: con esas no
va a funcionar bien, y el síntoma (que se reinicie al empezar una canción)
es de los que vuelven loco a cualquiera.

### Cómo se conecta el elevador

Esto es solo si el Pro Mini es el de **5 V / 16 MHz**. El elevador va
**después** del interruptor y **antes** de todo lo demás:

```
  batería 3.7 V
       │
       ├──► B+ / B-  del módulo de carga USB-C
       │
     OUT+ ──► interruptor ──► IN+ del elevador (MT3608)
     OUT- ──────────────────► IN- del elevador
                                   │
                              OUT+ = 5 V ──┬──► VCC del Arduino
                                           ├──► VCC del DFPlayer (pin 1)
                                           └──► VCC de la OLED
                              OUT- ────────┴──► GND de todo
```

Tres cosas importantes:

1. **Ajusta el elevador ANTES de conectarle nada.** El MT3608 sale de
   fábrica en cualquier voltaje, y puede sacar hasta 28 V. Conéctale la
   batería, mide `OUT+` contra `OUT-` con un multímetro y gira el
   tornillito hasta que marque **5.0 V**. Es un potenciómetro de muchas
   vueltas: hay que darle bastante. Si le conectas el Arduino antes de
   ajustarlo y está en 20 V, lo quemas.

2. **Va a `VCC`, no a `RAW`.** `RAW` pasa por el regulador de la placa, que
   necesita más voltaje del que le estás dando y te deja sin nada.

3. **El GND es uno solo.** El negativo de la batería, el del elevador, el
   del Arduino, el del DFPlayer, el de la pantalla y el del conector de
   audífonos van todos al mismo punto.

> Lo bueno de pasar por el elevador: el DFPlayer a 5 V suena bastante más
> fuerte que a 3.7 V, y la pantalla también se ve mejor.

**Lo que no hay que hacer:** conectar la batería de 3.7 V directo a un Pro
Mini de 16 MHz. A veces prende y parece que funciona, pero el chip está
fuera de lo que el fabricante garantiza (a 3.7 V el máximo son unos
12 MHz), y falla de formas raras: se congela, se reinicia, escribe mal la
memoria. Para un regalo no vale la pena.

## Tabla de pines

| Pro Mini | Va a | Nota |
|---|---|---|
| `A4` | `SDA` de la pantalla OLED | |
| `A5` | `SCL` de la pantalla OLED | |
| `VCC` | `VCC` de la OLED y `VCC` (pin 1) del DFPlayer | |
| `GND` | `GND` de todo | |
| `D2` | botón IZQUIERDA | el otro lado del botón a `GND` |
| `D3` | botón OK | el otro lado del botón a `GND` |
| `D4` | botón DERECHA | el otro lado del botón a `GND` |
| `D11` | `RX` (pin 2) del DFPlayer | **con una resistencia de 1 kΩ en medio** |
| `D10` | `TX` (pin 3) del DFPlayer | así pregunta cuántas canciones hay en la tarjeta |
| `D5` | `BUSY` (pin 16) del DFPlayer | así sabe cuándo terminó la canción |
| `A0` | punto medio del divisor de la batería | opcional, ver abajo |

Los botones no necesitan resistencias: el firmware activa las que trae el
chip por dentro (`INPUT_PULLUP`).

## El DFPlayer y los audífonos

Pines del DFPlayer Mini, visto desde arriba con la ranura de la microSD
hacia abajo:

```
        +---------------+
  VCC  1|               |16  BUSY
   RX  2|               |15  USB-
   TX  3|               |14  USB+
DAC_R  4|   DFPlayer    |13  ADKEY_2
DAC_L  5|     Mini      |12  ADKEY_1
SPK_2  6|               |11  IO_2
  GND  7|               |10  GND
SPK_1  8|               |9   IO_1
        +---------------+
```

Los pines **14 (USB+) y 15 (USB−)** son un puerto USB de verdad: si los
conectas a las líneas de datos de un conector USB-C, la microSD aparece
como una memoria en la laptop. Eso está explicado aparte en
[agregar-canciones.md](agregar-canciones.md), porque solo funciona en
algunos módulos.

El conector de audífonos va a **DAC_L y DAC_R**, nunca a SPK_1/SPK_2:

| Conector de 3.5 mm | DFPlayer |
|---|---|
| punta (*tip*) | `DAC_L` (pin 5) |
| anillo (*ring*) | `DAC_R` (pin 4) |
| cuerpo (*sleeve*) | `GND` (pin 7) |

> **Importante:** SPK_1 y SPK_2 son la salida del amplificador interno y
> trabajan en puente, sin tierra común. Si conectas ahí los audífonos puedes
> dañar el módulo. Para bocina sí se usan esos dos, pero entonces no hay
> conector de audífonos.

Si se oye un "pop" al encender o un siseo de fondo, pon un capacitor
electrolítico de 10 µF en serie en cada canal, con el **positivo hacia el
DFPlayer**. Es opcional.

## Alimentación

```
   USB-C ──► módulo de carga ──► batería 3.7 V 1000 mAh
                   │
                 OUT+ ──► interruptor ──► VCC del Arduino
                                            │
                                            ├─► VCC del DFPlayer (pin 1)
                                            └─► VCC de la OLED
                 OUT- ──────────────────────► GND de todo
```

- La batería se conecta a `B+` y `B-` del módulo de carga.
- El interruptor va en el positivo, entre `OUT+` y el resto del circuito.
- Si el módulo solo tiene dos terminales (sin `OUT+`/`OUT-`), entonces la
  batería y el circuito comparten los mismos dos puntos; funciona igual,
  nada más que mientras carga también está alimentando.

## Indicador de batería (opcional)

El firmware trae el dibujo de la pila, pero por defecto la muestra siempre
a tres cuartos. Para que mida de verdad:

1. Suelda dos resistencias de 100 kΩ en serie entre el positivo de la
   batería y `GND`.
2. Conecta el punto de en medio a `A0`.
3. En `firmware/soundpod/config.h` pon `#define MEDIR_PILA 1`.

## La microSD

- Formateada en **FAT32**.
- Una carpeta llamada exactamente `01`.
- Dentro, los archivos nombrados `001.mp3`, `002.mp3`, `003.mp3`, …
- El número tiene que coincidir con el orden de las canciones en
  `contenido/contenido.json`. Al correr el generador te imprime la lista
  exacta de qué archivo es cuál.
- Nada de copiar los archivos en desorden: el DFPlayer los toca por el
  orden en que quedaron escritos en la tarjeta, por eso se usan carpetas
  y números.

## Para programarlo

El Pro Mini no tiene USB. Se programa con el adaptador rojo (el
USB-a-serie) que ya tienes:

| Adaptador | Pro Mini |
|---|---|
| `DTR` | `DTR` / `GRN` |
| `TX` | `RXI` |
| `RX` | `TXO` |
| `VCC` | `VCC` |
| `GND` | `GND` |

En el Arduino IDE: **Herramientas → Placa → Arduino Pro or Pro Mini**, y en
**Procesador** elige el que corresponda a tu placa (ATmega328P 3.3V 8MHz o
5V 16MHz).

El DFPlayer habla por `D10`/`D11` (puerto serie por software), no por los
pines de programación, así que no estorba al subir el código.

> Lo que sí: el DFPlayer pega jalones de corriente de hasta ~200 mA cuando
> arranca una canción, y muchos adaptadores USB-a-serie no dan tanto. Si al
> probar se reinicia solo o la pantalla parpadea, aliméntalo con la batería
> y deja el adaptador nada más para programar.

## Si algo no prende

**La pantalla se queda en negro.**
1. Revisa SDA en `A4` y SCL en `A5` (es fácil cruzarlos).
2. Algunos módulos usan la dirección `0x3D` en vez de `0x3C`. Cámbiala en
   `firmware/soundpod/config.h`, en `OLED_DIRECCION`.
3. Si con eso sigue negra, pon `#define USAR_WIRE 1` en el mismo archivo y
   vuelve a subir. Eso cambia el controlador de I2C propio por la librería
   Wire de toda la vida. **Si así sí prende**, el problema es el
   controlador propio y se queda en Wire (gasta más memoria, y el IDE te va
   a avisar, pero funciona). **Si tampoco prende**, el problema es el
   cableado o el módulo.

**Solo aparecen las canciones que venían en el firmware.**
- Falta el cable del `TX` del DFPlayer (pin 3) al `D10`. Sin él, el
  Arduino no puede preguntar cuántos archivos hay en la tarjeta y se queda
  con los que trae compilados.

**Las canciones se cortan a los dos segundos.**
- Falta el cable del `BUSY` (pin 16) al `D5`, o está en el pin equivocado.
  Si no piensas ponerlo, pon `#define USAR_PIN_BUSY 0` en `config.h`; con
  eso el firmware se guía solo por las duraciones del JSON (y entonces las
  canciones que se agreguen después no avanzan solas).

**No se oye nada.**
- Revisa que los audífonos estén en `DAC_L`/`DAC_R` y no en `SPK_1`/`SPK_2`.
- Revisa que la microSD tenga la carpeta `01` y los archivos numerados.
- Sube el volumen: arranca en 18 de 30, pero por los `DAC` el DFPlayer da
  menos nivel que por el amplificador.

**Se reinicia solo al empezar una canción.**
- Es falta de corriente. Aliméntalo con la batería, no con el adaptador
  USB-a-serie.

**Las canciones suenan en desorden.**
- El DFPlayer las toca por el orden en que se escribieron en la tarjeta, no
  por el nombre. Formatea la microSD y copia los archivos **uno por uno, en
  orden**, del `001.mp3` al último.
