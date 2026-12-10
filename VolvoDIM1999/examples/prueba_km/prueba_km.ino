// Prueba del ordenador de a bordo SIN SimHub: 200 km/h y 30 l/100 km fijos.
// Si con esto sube el parcial (TRIP) y cambian consumo / velocidad media,
// el fallo esta en SimHub (formula o campos); si no, esta en las tramas del DIM.
// Monitor serie (115200): s = siguiente pantalla, a = anterior, r = RESET corto, l = RESET largo,
//   e = READ, o = quitar contacto (guarda y apaga a los ~2 min), i = poner contacto (+ Enter). El RESET largo en velocidad media / consumo medio los pone a cero.
#include <VolvoDIM1999.h>

VolvoDIM dim(10, 7);

void setup() {
  Serial.begin(115200);
  dim.init();

  dim.setGearPosText("D");
  dim.enableMilageTracking(1);   // suma km
  dim.setOdometerPulsesPerKm(500);
}

void loop() {
  dim.simulate();
  static unsigned long t = 0;
  if (millis() - t >= 100) {
    t = millis();
    dim.setSpeed(200);
    dim.setRpm(3000);
    dim.setGasLevel(75);
    dim.setCoolantTemp(50);
    dim.addFuelUsed(60.0 / 36000.0);   // 30 l/100 km a 200 km/h = 60 l/h -> litros cada 100 ms
  }
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 's') { dim.tripButton();     Serial.println(F("siguiente pantalla")); }
    if (c == 'a') { dim.tripButtonBack(); Serial.println(F("pantalla anterior")); }
    if (c == 'r') { dim.tripReset(false); Serial.println(F("RESET corto")); }
    if (c == 'l') { dim.tripReset(true);  Serial.println(F("RESET largo (15 s)")); }
    if (c == 'e') { dim.readButton();     Serial.println(F("READ")); }
    if (c == 'o') { dim.setIgnition(false); Serial.println(F("contacto quitado: el DIM guarda en ~2 min y luego se corta el rele")); }
    if (c == 'i') { dim.setIgnition(true);  Serial.println(F("contacto puesto")); }
  }
}
