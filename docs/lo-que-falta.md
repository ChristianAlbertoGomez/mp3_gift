# Lo que falta comprar

De la lista que pasó Camila (Pro Mini, DFPlayer, jack de audífonos, OLED,
batería 3.7 V 1000 mAh, módulo de carga USB-C e interruptor) faltan tres
cosas para que el aparato funcione:

## 1. Tres botones — **imprescindible**

Botones táctiles de 6×6 mm, de los de cuatro patitas. Son los que se usan
para moverse por el menú: IZQUIERDA, OK y DERECHA. Sin ellos la pantalla
prende y se ve bonita, pero no se puede hacer nada.

No necesitan resistencias; el firmware usa las internas del chip.

> Si quieres algo más "de verdad", un *encoder* rotatorio (KY-040) también
> sirve y se siente mejor, pero hay que cambiar el archivo `botones.cpp`.
> Con los tres botones el código ya está listo tal cual.

## 2. Una microSD — **imprescindible**

El DFPlayer no tiene memoria propia: la música va en una microSD.
Con **1 GB o 2 GB sobra** (ocho canciones son unos 30 MB). Las tarjetas
grandes a veces dan problemas con este módulo; de 8 GB para abajo es lo
más seguro. Formateada en FAT32.

## 3. Una resistencia de 1 kΩ — **imprescindible**

Va entre el pin `D11` del Arduino y el `RX` del DFPlayer. Sin ella el
módulo capta ruido y se oyen chasquidos entre canciones.

---

## Depende de qué Pro Mini te haya tocado

Si tu Pro Mini es la versión de **5 V / 16 MHz**, la batería de 3.7 V no le
alcanza y hace falta además:

- un **elevador a 5 V** (módulo MT3608, o un módulo de carga USB-C que ya
  traiga salida de 5 V)

Revisa primero: viene impreso en el reverso de la placa. Está explicado en
[conexiones.md](conexiones.md).

---

## Opcionales, pero valen la pena

| Cosa | Para qué |
|---|---|
| Tablilla USB-C con pines de datos (D+/D−) | que el aparato se vea como una memoria USB al conectarlo, y Camila copie canciones sin sacar la tarjeta. Ver [agregar-canciones.md](agregar-canciones.md) |
| Extensor de microSD | sacar la ranura de la tarjeta a una orilla de la caja, sin tener que abrirla |
| 2 resistencias de 100 kΩ | medir de verdad el nivel de la batería (ahorita el dibujito de la pila está fijo) |
| 2 capacitores de 10 µF | quitar el "pop" y el siseo en los audífonos |
| Cable de silicón delgado (calibre 30) | soldar sin que quede un nido de cables |
| Una cajita impresa en 3D o de acrílico | para que no se vean las tripas |
| Espuma de doble cara delgada | pegar la pantalla a la tapa sin tornillos |
