// Recibe del Mac (puente_beamng.py) una linea por puerto serie y mueve el cuadro.
// Formato:  V,kmh,rpm,refrig(0-100),gasolina(0-100),marcha,luces\n
//   marcha: R, N, 1..5, P, D        luces (bits): 1 largas, 2 intermit. izq, 4 dcha,
//   8 aceite, 16 bateria, 32 freno de mano/freno (!), 64 contacto puesto,
//   128 control de traccion, 256 ABS
// Y ademas:  T,texto de 32 caracteres\n  -> pantalla de texto (el Mac manda el consumo)
#include <VolvoDIM1999.h>

VolvoDIM dim(10, 7);   // CS del shield v1.2, rele en D7
char buf[72];
byte n = 0;
unsigned long tUlt = 0;

unsigned long tSinContacto = 0;   // desde cuando llegan lineas sin contacto

// Comprueba la suma de control que pone el Mac al final: "...,luces*SS" (SS = suma de bytes & 0xFF en hex)
bool lineaValida(char *s) {
  char *ast = strrchr(s, '*');
  if (!ast) return false;
  byte suma = 0;
  for (char *c = s; c < ast; c++) suma += (byte)*c;
  byte esperada = (byte)strtol(ast + 1, NULL, 16);
  *ast = 0;   // quita la suma para el resto del analisis
  return suma == esperada;
}

void aplicar(char *s) {
  // V,kmh,rpm,refrig,gasolina,marcha,luces*SS
  if (!lineaValida(s)) return;   // linea rota (p. ej. bytes perdidos): se ignora
  if (s[0] != 'V' || s[1] != ',') return;
  char *campos[6];
  byte n = 0;
  char *p = strtok(s + 2, ",");
  while (p && n < 6) { campos[n++] = p; p = strtok(NULL, ","); }
  if (n < 6) return;
  int luces = atoi(campos[5]);
  tUlt = millis();

  // contacto: se enciende al momento, pero solo se apaga tras 1,5 s seguidos sin contacto
  if (luces & 64) {
    tSinContacto = 0;
    if (!dim.ignition()) {
      dim.setIgnition(true);                       // tarda ~2 s en despertar
      while (Serial.available()) Serial.read();    // tira lo que se acumulo mientras
      return;
    }
  } else {
    if (tSinContacto == 0) tSinContacto = millis();
    if (dim.ignition() && millis() - tSinContacto > 1500) dim.setIgnition(false);
    return;
  }

  dim.setSpeed(atoi(campos[0]));
  dim.setRpm(atoi(campos[1]));
  dim.setCoolantTemp(atoi(campos[2]));
  dim.setGasLevel(atoi(campos[3]));
  dim.setGearPosText(campos[4][0]);
  dim.enableHighBeam(luces & 1);
  dim.setBlinkerDirect(luces & 2, luces & 4);   // BeamNG ya manda el parpadeo hecho
  dim.enableOil(luces & 8);
  dim.enableBattery(luces & 16);
  dim.enableBrake(luces & 32);
  dim.enableTraction((luces & 128) ? 1 : 0);   // parpadea mientras actua
  dim.enableAbs((luces & 256) ? 1 : 0);
}

void setup() {
  Serial.begin(115200);
  dim.init();
  dim.setCustomText("    BeamNG          ESPERANDO   ");
}

void loop() {
  dim.simulate();
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      buf[n] = 0;
      bool antes = tUlt != 0;
      if (n) aplicar(buf);
      if (!antes && tUlt) dim.clearCustomText();   // primera linea buena: quita "ESPERANDO"
      n = 0;
    }
    else if (n < sizeof(buf) - 1) buf[n++] = c;
  }
  if (tUlt && millis() - tUlt > 2000) {   // sin datos: agujas a 0
    dim.setSpeed(0); dim.setRpm(0); tUlt = 0;
    dim.setCustomText("    BeamNG          ESPERANDO   ");
  }
}
