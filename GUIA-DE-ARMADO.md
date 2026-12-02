# Guía paso a paso

Hola Camila. Esta guía es para meterle el programa al aparato y dejarlo
funcionando. **No necesitas saber programar.** Es básicamente copiar
archivos y darle a un botón.

Tómate como una hora la primera vez. Si algo no sale, al final hay una
lista de qué hacer.

> **Ojo:** esta guía es para la parte del programa. Los cables y la
> soldadura son otra cosa y están en
> [docs/conexiones.md](docs/conexiones.md). Si el aparato todavía no está
> armado, eso va primero.

---

## Lo que necesitas a la mano

- El aparato ya armado (con sus cables soldados)
- El adaptador rojo (el palito que tiene USB de un lado y patitas del otro)
- Un cable USB para conectar el adaptador a tu laptop
- La memoria microSD
- Un lector de memorias, o la ranura de tu laptop si tiene
- Tus canciones en MP3, ya descargadas en una carpeta

---

## Paso 1 — Prepara la memoria con tus canciones

El aparato es medio especial: **no lee los nombres de los archivos**. Busca
archivos que se llamen con tres números, dentro de una carpeta que se llame
con dos números. Si no, no los encuentra.

1. Mete la microSD en tu laptop.

2. Si tiene cosas, bórralas todas. Mejor empezar limpio.

3. Crea una carpeta y ponle de nombre exactamente: **`01`**
   (cero y uno, nada más, sin espacios)

4. Copia **una canción a la vez** dentro de esa carpeta, y ve
   renombrándolas así:

   | Tu canción | Cómo se tiene que llamar |
   |---|---|
   | la 1ra | `001.mp3` |
   | la 2da | `002.mp3` |
   | la 3ra | `003.mp3` |
   | la 10ma | `010.mp3` |

   Copia una, renómbrala, copia la siguiente, renómbrala. **De una por
   una.** Parece exagerado pero el aparato se confunde si las copias todas
   de golpe.

5. **Apunta en un papel** qué canción es cada número. Lo vas a necesitar en
   el paso 4.

6. Expulsa la memoria con el botón de Windows (el de "Quitar hardware de
   forma segura"), no la jales nada más.

7. Métela en el aparato.

> **El orden importa.** Pon las canciones en el orden que quieres que se
> escuchen. La `001.mp3` va a ser la primera de la lista.

---

## Paso 2 — Instala el programa en tu laptop

1. Entra a <https://www.arduino.cc/en/software>

2. Baja **Arduino IDE 2** para Windows. Es el botón grande de la derecha.
   Si te pide donar, puedes darle a "Just Download".

3. Instálalo. Dale a "Siguiente" a todo. Si Windows te pregunta si confías
   en el programa, dile que sí.

4. Ábrelo. La primera vez tarda un ratito en arrancar.

---

## Paso 3 — Baja el proyecto

1. Entra a <https://github.com/ChristianAlbertoGomez/mp3_gift>

2. Busca el botón verde que dice **`Code`** y dale clic.

3. Escoge **`Download ZIP`**.

4. Se baja un archivo comprimido. Haz clic derecho encima y escoge
   **"Extraer todo"**. Guárdalo en el Escritorio para encontrarlo fácil.

Te va a quedar una carpeta con varias carpetitas adentro.

---

## Paso 4 — Ponle los nombres a tus canciones (opcional pero bonito)

Si te saltas este paso, el aparato va a funcionar igual, nada más que en la
pantalla va a decir "Cancion 01", "Cancion 02"... en vez de los nombres de
verdad.

1. Dentro de la carpeta del proyecto, entra a **`contenido`**.

2. Abre el archivo **`contenido.json`** con el Bloc de notas (clic derecho
   → Abrir con → Bloc de notas).

3. Vas a ver algo así:

   ```json
   "para": "Sarah",
   "de": "Camila",
   "fraseArranque": "con todo el corazon",
   ```

   Cambia lo que está **entre comillas** por lo que quieras. Eso es lo que
   sale cuando se enciende.

4. Más abajo están las canciones:

   ```json
   { "titulo": "La Primera Vez", "artista": "Nuestra cancion", "duracion": 214 },
   ```

   - `titulo` es el nombre grande que sale en la pantalla
   - `artista` es el renglón chiquito de abajo (puedes poner lo que sea:
     el grupo, o algo como "Para manejar de noche")
   - `duracion` son los **segundos** que dura. Una canción de 3 minutos y
     34 segundos son `214` (3 × 60 + 34). Si no sabes, pon `0` y ya.

   **La primera de la lista es tu `001.mp3`, la segunda tu `002.mp3`**, y
   así. Por eso te dije que apuntaras cuál era cuál.

5. Más abajo están las cartas. Cambia el título y el texto por lo que le
   quieras escribir. Puedes poner más o quitar las que no quieras.

6. Guarda el archivo (Ctrl + S) y ciérralo.

### Reglas para no romper nada

- **No borres las comillas ni las comas.** Solo cambia lo que está adentro
  de las comillas.
- Puedes usar acentos y eñes, sin problema.
- Cada carta, que no pase de unas 600 letras, para que no quede larguísima.

> Este paso necesita un último empujón que viene en el Paso 7. Si solo
> cambiaste el archivo pero no haces el Paso 7, el aparato no se entera.

---

## Paso 5 — Conecta el aparato a la laptop

1. Conecta el **adaptador rojo** a las patitas del aparato. Las patitas
   tienen que coincidir una por una; si está soldado un conector, nada más
   embónalo.

2. Conecta el cable USB del adaptador a tu laptop.

3. Si es la primera vez, Windows va a instalar algo solo. Espera a que
   termine (sale un globito abajo a la derecha).

> Si el aparato tiene interruptor, déjalo **encendido**.

---

## Paso 6 — Dile a la laptop qué aparato es

En el Arduino IDE, arriba hay un menú que dice **Herramientas** (o
*Tools*). Ahí adentro:

1. **Herramientas → Placa → Arduino AVR Boards → Arduino Pro or Pro Mini**

2. **Herramientas → Procesador →** aquí hay dos opciones y tienes que
   escoger la correcta:

   - Si la placita azul dice **3.3V 8MHz** por atrás →
     `ATmega328P (3.3V, 8 MHz)`
   - Si dice **5V 16MHz** → `ATmega328P (5V, 16 MHz)`

   Voltea la placa y búscalo con la linterna del celular. Está escrito
   chiquito.

3. **Herramientas → Puerto →** escoge el que aparezca, algo como `COM3` o
   `COM5`.

   *Si no aparece ninguno:* desconecta el cable USB, vuélvelo a conectar,
   espera diez segundos y revisa otra vez.

---

## Paso 7 — Sube el programa

1. En el Arduino IDE: **Archivo → Abrir**

2. Busca la carpeta del proyecto → entra a **`firmware`** → entra a
   **`soundpod`** → selecciona el archivo **`soundpod.ino`** y ábrelo.

   Se van a abrir varias pestañas arriba. Es normal, no les hagas caso.

3. Arriba a la izquierda hay dos botones redondos. El segundo es una
   **flecha apuntando a la derecha** (→). Ese es "Subir".

4. Dale clic y espera.

   Abajo van a salir muchos renglones. Es normal. Cuando termine debe
   decir algo como **"Subida completada"** o *"Done uploading"*.

   Tarda como un minuto la primera vez.

5. Si dice **"Error"** en rojo, salta a la sección de problemas al final.

---

## Paso 8 — La prueba

1. Desconecta el adaptador rojo.

2. Enciende el aparato con su interruptor.

3. Deberías ver la animación: la pantalla prende, unas chispitas vuelan y
   forman un corazón, el corazón se llena y late, y después sale el nombre.

4. Conecta unos audífonos y prueba los botones:

   | Botón | Qué hace |
   |---|---|
   | ◀ y ▶ | moverte por el menú |
   | OK (un toque) | entrar / darle play |
   | OK (dejarlo apretado) | regresar |
   | ◀ o ▶ apretados en una canción | subir y bajar el volumen |

¡Ya está!

---

## Si algo sale mal

### "No aparece ningún puerto COM"
Desconecta y vuelve a conectar el cable. Prueba otro cable USB (hay cables
que solo cargan y no pasan datos). Prueba otro puerto de la laptop.

### Error al subir que dice algo de "not in sync" o "avrdude"
Casi siempre es una de tres:
- El **Procesador** está mal escogido (paso 6.2). Prueba con la otra
  opción.
- El adaptador está volteado. Las patitas tienen que coincidir.
- El cable no sirve para datos.

### La pantalla no prende
- Revisa que el interruptor esté encendido y la batería cargada.
- Puede ser que los cables de la pantalla estén cruzados. Eso viene en
  [docs/conexiones.md](docs/conexiones.md).

### Prende pero no se oye nada
- Revisa que la memoria esté bien metida.
- Revisa que la carpeta se llame exactamente `01` y los archivos
  `001.mp3`, `002.mp3`...
- Sube el volumen: entra a Ajustes → Volumen.

### Salen nombres equivocados
Cambiaste las canciones de la memoria pero no el archivo `contenido.json`,
o lo cambiaste y no volviste a hacer el Paso 7. Haz los dos.

### Las canciones se cortan solas a los dos segundos
Es un cable que falta (el del pin BUSY). Está en
[docs/conexiones.md](docs/conexiones.md).

---

## Para agregar canciones después

Esta es la parte buena: **para meterle canciones nuevas no tienes que
volver a programar nada.**

1. Saca la microSD (o conecta el aparato, si quedó con puerto USB).
2. Copia las canciones nuevas en la carpeta `01`, siguiendo con los
   números: si tenías hasta la `008.mp3`, la nueva es `009.mp3`.
3. Regrésala y enciende.

El aparato cuenta solo cuántas hay y las muestra. Las nuevas van a aparecer
como **"Cancion 09"** y sin la duración, pero se escuchan completas.

Si quieres que salgan con su nombre de verdad, hay que repetir el Paso 4 y
el Paso 7.

> En **Ajustes → Memoria** puedes ver cuántas canciones tienes y cuántas te
> caben todavía.
