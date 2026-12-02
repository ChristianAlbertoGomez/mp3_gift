// Controlador de la pantalla OLED SSD1306 de 128x64 por I2C.
//
// Mandar el buffer completo (1 KB) por I2C cuesta tiempo: a 200 kHz son unos
// 46 ms, o sea 21 cuadros por segundo. Por eso solo se mandan las paginas
// (franjas de 8 pixeles de alto) que de verdad cambiaron: se calcula una
// firma de cada pagina y se compara con la del cuadro anterior.
#pragma once
#include <Arduino.h>

namespace oled {

void iniciar();
void volcar();                 // manda a la pantalla lo que cambio
void volcarTodo();             // fuerza el refresco completo
void contraste(uint8_t v);     // 0..255
void encender(bool si);

}  // namespace oled
