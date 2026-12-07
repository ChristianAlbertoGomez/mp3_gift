# Soundpod

Un reproductor de MP3 hecho a mano, con pantalla OLED, menú propio, cartas
que se leen en la pantalla y una animación de encendido con un corazón que
se arma solo y late.

<img src="docs/capturas/07-arranque-nombre.png" width="440" alt="Pantalla de encendido">

Corre en un Arduino Pro Mini con un DFPlayer Mini y una pantalla de
128×64 píxeles. Y **también corre en la computadora**: hay un simulador que
dibuja exactamente los mismos píxeles que la pantalla real, para ir viendo
cómo queda sin soldar nada.

| | |
|---|---|
| **¿Vas a armarlo?** | Empieza por la [guía paso a paso](GUIA-DE-ARMADO.md) |
| **¿Vas a cablearlo?** | [docs/conexiones.md](docs/conexiones.md) |
| **¿Qué falta comprar?** | [docs/lo-que-falta.md](docs/lo-que-falta.md) |

---

## Probarlo ahora mismo, sin hardware

```powershell
python -m http.server 8080 --directory simulador
```

Abre <http://localhost:8080>.

**Controles:** `←` y `→` para moverte, `Enter` para aceptar, `Enter`
sostenido para regresar. En el reproductor, `←`/`→` sostenidos cambian el
volumen.

El panel de la derecha muestra, en hexadecimal, los comandos que el Arduino
le estaría mandando al módulo de audio. Y el control "Canciones en la
tarjeta" te deja simular que alguien copió canciones nuevas a la microSD.

---

## Recorrido por las pantallas

### Encendido

Unos cinco segundos de animación cada vez que se prende. Cualquier botón se
la salta.

<img src="docs/capturas/arranque.gif" width="440" alt="La animación de encendido completa">

*Así se ve en movimiento, a los mismos 20 cuadros por segundo que da el
aparato de verdad.* Cuadro por cuadro:

| | |
|---|---|
| <img src="docs/capturas/01-arranque-encendido.png" width="330"> | **1. Prende como tele vieja.** Un punto crece hasta volverse una línea, la línea se abre hasta llenar la pantalla, y después la pantalla se abre al negro desde el centro. |
| <img src="docs/capturas/02-arranque-estrellas.png" width="330"> | **2. Las estrellas.** Veinte estrellitas entran volando desde los bordes, cada una con su estela, y van frenando conforme se acercan a su lugar. Atrás, un cielo de estrellas quietas que titilan. |
| <img src="docs/capturas/03-arranque-constelacion.png" width="330"> | **3. La constelación.** Cuando llegan todas, por un momento el corazón es nada más un montón de estrellitas colgadas en el aire. |
| <img src="docs/capturas/04-arranque-contorno.png" width="330"> | **4. Se cierra el corazón.** Los puntos eran el contorno: las líneas que faltaban se van trazando entre ellos hasta cerrar la figura. |
| <img src="docs/capturas/05-arranque-llenado.png" width="330"> | **5. Se llena.** De abajo hacia arriba, como si le estuvieran echando agua. La superficie ondula mientras sube. |
| <img src="docs/capturas/06-arranque-latido.png" width="330"> | **6. Late.** Dos latidos, cada uno soltando una onda que se expande y se va despintando. |
| <img src="docs/capturas/07-arranque-nombre.png" width="330"> | **7. La dedicatoria.** El corazón sube y se achica mientras el nombre se escribe letra por letra, con cursor parpadeando. La frase de abajo aparece difuminándose. Después una cortina abre el menú. |

### Menú principal

Tres tarjetas que se deslizan con `←` y `→`. Los puntitos de abajo dicen en
cuál vas.

| | |
|---|---|
| <img src="docs/capturas/08-menu-canciones.png" width="330"> | **Canciones.** La música que trae la microSD. |
| <img src="docs/capturas/09-menu-cartas.png" width="330"> | **Cartas.** Los mensajes escritos, para leer en la pantalla. |
| <img src="docs/capturas/10-menu-ajustes.png" width="330"> | **Ajustes.** Volumen, sonido, pantalla y la pantalla de memoria. |

Arriba siempre está la barra de estado: un corazoncito que late despacio,
el nombre de donde estás, el ícono de volumen y la pila.

### Canciones

| | |
|---|---|
| <img src="docs/capturas/11-lista-canciones.png" width="330"> | **La lista.** Numeradas, con el recuadro de selección deslizándose suave de un renglón a otro. A la derecha hay una barrita que dice por dónde vas. El título seleccionado se desliza solo si no cabe (y se queda quieto un segundo antes, para que se alcance a leer). |
| <img src="docs/capturas/12-lista-canciones-abajo.png" width="330"> | **Desplazándose.** La lista se recorre sola para seguir a la selección. |
| <img src="docs/capturas/13-reproductor.png" width="330"> | **El reproductor.** Título grande, subtítulo, barritas de espectro que se mueven mientras suena, barra de progreso y los tiempos. Arriba a la izquierda, en cuál vas de cuántas. `◀`/`▶` cambian de canción, `OK` pausa, `OK` sostenido regresa. |
| <img src="docs/capturas/14-volumen.png" width="330"> | **Volumen.** Si dejas apretado `◀` o `▶` en el reproductor, aparece este globo con una barra de quince segmentos. Se va solo después de un segundo. |

### Canciones que se agregaron después

El aparato le pregunta al módulo de audio cuántos archivos hay de verdad en
la tarjeta, así que las canciones nuevas aparecen **sin tener que
reprogramar nada**.

| | |
|---|---|
| <img src="docs/capturas/15-lista-con-nuevas.png" width="330"> | **En la lista.** Las que no están en el archivo de contenido salen como "Cancion 09". |
| <img src="docs/capturas/16-reproductor-sin-nombre.png" width="330"> | **En el reproductor.** Como no se sabe cuánto duran, la barra de progreso se mueve de un lado a otro en vez de llenarse, y donde iría la duración dice `--:--`. La canción se escucha completa igual. |

### Cartas

| | |
|---|---|
| <img src="docs/capturas/17-lista-cartas.png" width="330"> | **La lista de cartas.** Igual que la de canciones. |
| <img src="docs/capturas/18-carta-escribiendose.png" width="330"> | **Se escribe sola.** La primera vez que abres una carta, el texto aparece como máquina de escribir. Un botón se lo salta. |
| <img src="docs/capturas/19-carta-completa.png" width="330"> | **Completa.** El texto se parte solo en renglones. Con `◀` y `▶` se recorre, y la barrita de la derecha dice cuánto falta. |

### Ajustes

| | |
|---|---|
| <img src="docs/capturas/20-ajustes.png" width="330"> | **La lista.** Volumen, ecualizador, repetición, brillo de la pantalla, memoria y "Acerca de". |
| <img src="docs/capturas/21-ajustes-editando.png" width="330"> | **Editando.** Al darle `OK` a un ajuste, el valor se marca al revés y salen flechitas. `◀` y `▶` lo cambian, `OK` confirma. Todo se guarda y se recuerda al apagar. |
| <img src="docs/capturas/22-memoria.png" width="330"> | **Memoria.** Cuántas canciones hay y cuántas caben todavía (el módulo de audio aguanta 99 por carpeta), cuántas cartas, y cuánta memoria libre le queda al chip. |
| <img src="docs/capturas/23-acerca-de.png" width="330"> | **Acerca de.** La dedicatoria, con el corazón latiendo. |

### Y además

- Después de 45 segundos sin tocar nada **la pantalla se apaga sola** para
  no gastar batería. La música sigue sonando y cualquier botón la
  despierta.
- El volumen, el ecualizador, la repetición y el brillo **se guardan** y
  siguen igual la próxima vez que lo prendas.
- Acentos y eñes funcionan: la fuente los trae.

---

## Personalizarlo

Todo lo que cambia de persona a persona vive en **un solo archivo**:
[`contenido/contenido.json`](contenido/contenido.json).

```jsonc
{
  "para": "Sarah",                      // el nombre que sale al encender
  "de": "Camila",
  "fraseArranque": "con todo el corazon",

  "canciones": [
    { "titulo": "La Primera Vez", "artista": "Nuestra cancion", "duracion": 214 }
  ],

  "cartas": [
    { "titulo": "Lee esto primero", "texto": "..." }
  ]
}
```

Después de editarlo:

```powershell
python herramientas/generar.py
```

Eso regenera a la vez los archivos del simulador y los del firmware, así
que los dos quedan siempre con el mismo contenido. Además te imprime qué
archivo `.mp3` tiene que ser cada canción en la microSD.

- `duracion` va en segundos y es solo para la barra de progreso. Si le
  pones un número que no es, la canción se oye completa igual: el firmware
  se guía por el pin BUSY del módulo de audio.
- Los títulos largos no son problema: se deslizan solos.
- Las cartas se parten solas en renglones de 19 caracteres.

---

## Agregar canciones

La microSD se puede sacar, o el aparato se puede conectar a la computadora
como si fuera una memoria USB. Y los archivos tienen que llamarse de cierta
forma, porque el módulo de audio no lee nombres.

Hay una herramienta que lo hace bien (los ordena, los renombra, los escribe
en orden y limpia la basura que deja Windows):

```powershell
python herramientas/preparar-sd.py                       # qué unidades hay
python herramientas/preparar-sd.py E:\ --desde nuevas --agregar
```

Todo el asunto está explicado en
[docs/agregar-canciones.md](docs/agregar-canciones.md).

---

## Cómo está hecho

### El simulador y el firmware son gemelos

No es una maqueta aparte. El simulador tiene un buffer de 128×64 en el
formato nativo del controlador de la pantalla, las mismas rutinas de
dibujo, la misma fuente y la misma máquina de estados. `gfx.js` y
`gfx.cpp` están escritos línea por línea en paralelo, igual que `ui.js` y
`ui.cpp`.

Lo que no se duplica a mano son los datos: la fuente, los íconos, la
geometría del corazón y el contenido salen de un generador que escribe las
dos versiones de una sola fuente de verdad.

Hay un detalle fino que costó encontrar: **JavaScript redondea donde C++
trunca**. `Math.round(x)` y `(int)x` no son lo mismo, y con coordenadas
negativas la diferencia se ve en el contorno del corazón. El firmware usa
tres ayudantes (`red`, `redDiv`, `esc256`) para caer en el mismo píxel.

### Casi nada de librerías

Nada de U8g2, ni de DFRobotDFPlayerMini, ni siquiera de Wire. El Pro Mini
tiene 2 KB de RAM y el buffer de la pantalla ya se come 1 KB; las librerías
genéricas se llevaban casi todo lo que quedaba (Wire sola reserva ~165
bytes en buffers que aquí no sirven, porque a la pantalla nunca se le lee).

Escritos a mano para este proyecto:

- **Fuente de 5×7** con acentos, eñes y símbolos, dibujada en arte ASCII
- **Controlador del SSD1306**, unas 80 líneas
- **I2C por hardware** sobre los registros TWI, unas 50 líneas, con topes
  de espera para que no se cuelgue si la pantalla no está conectada
- **Controlador del DFPlayer**, unas 40 líneas: el módulo solo entiende
  tramas de 10 bytes
- **Antirrebote y pulsación larga** de los botones
- **Codificador de PNG** para las capturas de este README

Lo único que queda de librería es `SoftwareSerial`, que sí vale la pena
porque acertarle a los tiempos de 9600 baudios a mano es pedir problemas.

### El truco para que no vaya lento

Mandar el buffer completo por I2C a 200 kHz son unos 46 ms: 21 cuadros por
segundo. Para que se sienta más suave, el controlador calcula una firma de
cada franja de 8 píxeles y **solo manda las que cambiaron**. En las
pantallas normales cambian dos o tres franjas.

### Cómo queda la memoria

```
Programa:  27 184 de 30 720 bytes  (88 %)
RAM:        1 487 de  2 048 bytes  (72 %), quedan 561 libres
```

> Si compilas y te salen números distintos, usa `--clean`. Sin eso
> `arduino-cli` reutiliza objetos viejos de la caché y te puede reportar
> memoria de una configuración que ya cambiaste.

---

## Herramientas usadas

**Para el firmware**
- `arduino-cli` 1.6 para compilar y subir desde la terminal
- Núcleo `arduino:avr` 1.8.8, que trae `avr-gcc` 7.3 y `avrdude`
- Arduino IDE 2 como alternativa para quien prefiera botones
- `avr-nm` para medir qué símbolo se está comiendo la RAM, en vez de
  adivinar

**Para el simulador**
- JavaScript puro con módulos ES, sin frameworks ni empaquetadores
- Canvas 2D para pintar el buffer con pinta de pantalla real
- HTML y CSS escritos a mano
- El servidor de archivos de Python (`python -m http.server`)

**Para las herramientas**
- Python 3.12 para el generador de recursos y para preparar la microSD
- Node.js 22 para el script de capturas: escribe los PNG con el `zlib` que
  ya trae, y el GIF animado con un compresor LZW hecho para esto

**Para el proyecto**
- Git y GitHub
- Markdown para toda la documentación

---

## Estructura

```
contenido/contenido.json     lo único que se edita para personalizarlo
herramientas/
  fuente.py                  la fuente de 5x7 y los iconos, en arte ASCII
  generar.py                 convierte lo anterior en código, para los dos lados
  preparar-sd.py             copia canciones a la microSD como el módulo las quiere
  capturas.mjs               genera las imágenes y el GIF de este README
simulador/                   la versión que corre en la computadora
  js/gfx.js                  dibujo      (gemelo de firmware/soundpod/gfx.cpp)
  js/ui.js                   pantallas   (gemelo de firmware/soundpod/ui.cpp)
  js/sim.js                  hace de hardware: pantalla, botones, módulo de audio
firmware/soundpod/           lo que se sube al Arduino
  soundpod.ino               setup y loop
  config.h                   pines y opciones  <- aquí se cambian los pines
  gfx.cpp  ui.cpp            las dos piezas gemelas del simulador
  oled.cpp                   controlador del SSD1306
  i2c.cpp                    I2C por hardware, mínimo
  dfplayer.cpp               controlador del módulo de audio
  botones.cpp                antirrebote y pulsación larga
  recursos.h contenido.h corazon.h    <- GENERADOS, no editar
docs/
  conexiones.md              cómo se cablea todo, y qué hacer si algo falla
  agregar-canciones.md       cómo se le meten canciones nuevas
  lo-que-falta.md            lo que hay que comprar todavía
  capturas/                  las imágenes de este README
GUIA-DE-ARMADO.md            paso a paso, para quien no programa
```

---

## Compilar y subir desde la terminal

```powershell
arduino-cli compile --clean --fqbn arduino:avr:pro:cpu=8MHzatmega328 firmware/soundpod
```

Cambia `8MHzatmega328` por `16MHzatmega328` si la placa es la de 5 V.

```powershell
arduino-cli upload -p COM3 --fqbn arduino:avr:pro:cpu=8MHzatmega328 firmware/soundpod
```

El puerto se averigua con `arduino-cli board list`.
