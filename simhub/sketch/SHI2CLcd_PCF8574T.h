#ifndef __I2CLCD_H__
#define __I2CLCD_H__

// ============================================================================
//  Version modificada para el DIM Volvo 1999: ademas de la LCD I2C, copia las
//  2 primeras lineas (16 caracteres) a la pantalla de texto del cuadro.
//  Sustituye al SHI2CLcd_PCF8574T.h original de la carpeta del sketch de SimHub.
//  Si NO tienes pantalla I2C conectada, descomenta la linea de abajo:
// ============================================================================
//#define VOLVO_SIN_LCD

#include <Arduino.h>
#include "SHI2CLcdBase.h"
#include "VolvoLCDBuffer.h"

#include <Wire.h>
#include "LiquidCrystal_PCF8574.h"

class SHI2CLcd : public SHI2CLcdBase {
private:
	LiquidCrystal_PCF8574 * I2CLCD;
	int _x = 0, _y = 0;

public:
	void begin(LiquidCrystal_PCF8574 * I2CLCDInstance, int width, int height, bool test) {
		SHI2CLcdBase::begin(width, height, test);
		I2CLCD = I2CLCDInstance;
#ifndef VOLVO_SIN_LCD
		I2CLCD->begin(width, height); // initialize the lcd
		I2CLCD->setBacklight(255);

		I2CLCD->print("Hello world...");

		if (!test)
			I2CLCD->clear();
#endif
		VolvoLCD_borrar();
	}

	void setCursor(int x, int y) {
		_x = x; _y = y;
#ifndef VOLVO_SIN_LCD
		I2CLCD->setCursor(x, y);
#endif
	}

	void print(String s) {
		for (unsigned int i = 0; i < s.length(); i++) VolvoLCD_poner(_y, _x + i, s[i]);
		_x += s.length();
		VolvoLCD_usado = true;
#ifndef VOLVO_SIN_LCD
		I2CLCD->print(s);
#endif
	}
};

#endif
