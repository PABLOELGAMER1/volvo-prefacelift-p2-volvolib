#ifndef VOLVO_LCD_BUFFER_H
#define VOLVO_LCD_BUFFER_H
// Copia en memoria de las 2 primeras lineas (16 caracteres) de la LCD de SimHub.
// La rellena SHI2CLcd_PCF8574AT.h / SHI2CLcd_PCF8574T.h (versiones modificadas)
// y SHCustomProtocol.h la manda a la pantalla de texto del DIM.
#include <Arduino.h>
static char VolvoLCD_buf[2][17] = {"                ", "                "};
static bool VolvoLCD_cambiado = false;   // hay texto nuevo para el cuadro
static bool VolvoLCD_usado = false;      // SimHub ha escrito alguna vez
static inline void VolvoLCD_poner(uint8_t r, uint8_t c, char ch) {
  if (r < 2 && c < 16) {
    if (ch < 32 || ch > 126) ch = ' ';
    if (VolvoLCD_buf[r][c] != ch) { VolvoLCD_buf[r][c] = ch; VolvoLCD_cambiado = true; }
  }
}
static inline void VolvoLCD_borrar() {
  for (uint8_t r = 0; r < 2; r++)
    for (uint8_t c = 0; c < 16; c++) VolvoLCD_poner(r, c, ' ');
}
#endif
