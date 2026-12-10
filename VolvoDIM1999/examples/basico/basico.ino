// Ejemplo basico para el DIM Volvo P2 de 1999 (conector verde)
// Arduino Uno + Seeed CAN-BUS Shield v1.2 (CS = 10) + rele en D7 (HIGH = encendido)
// CAN a los pines 8 (H) y 9 (L) del DIM, +12 V al pin 1, masa al 14.
#include <VolvoDIM1999.h>

VolvoDIM dim(10, 7);   // CS del shield, pin del rele

void setup() {
  Serial.begin(115200);
  dim.enableSerialErrorMessages();
  dim.init();                 // enciende, despierta y mantiene vivo el cuadro
  dim.sweepGauges();          // barrido de agujas
  dim.setTimeHM(20, 30);
  dim.setOutdoorTemp(12);     // grados C
  dim.setCoolantTemp(50);     // centro
  dim.setGasLevel(75);
  dim.setTotalBrightness(255);
  dim.setGearPosText("D");
  dim.setCustomText("HOLA DESDE LA   LIBRERIA 1999   ");
}

void loop() {
  dim.simulate();             // llamar siempre, lo mas a menudo posible
  // ejemplo: sube y baja la velocidad y las rpm
  static unsigned long t = 0;
  if (millis() - t > 50) {
    t = millis();
    int p = (millis() / 50) % 200; if (p > 100) p = 200 - p;
    dim.setSpeed(p * 2);      // 0-200 km/h
    dim.setRpm(800 + p * 50); // 800-5800 rpm
  }
}
