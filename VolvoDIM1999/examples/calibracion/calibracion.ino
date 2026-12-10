// CALIBRACION de las agujas de velocidad y RPM del DIM Volvo P2 de 1999.
// Ajustas a mano cada punto hasta que la aguja quede justo en la raya, y se guarda
// en la EEPROM del Arduino. Despues VolvoDIM1999 la usa sola en setSpeed()/setRpm().
//
// Monitor serie 115200, fin de linea "Nueva linea". Comandos:
//   v        -> calibrar VELOCIDAD (0, 20, 40 ... 260 km/h)
//   r        -> calibrar RPM (0, 1000 ... 8000)
//   durante la calibracion:
//     +  -     -> sube/baja 1        +10  -25  -> sube/baja esa cantidad
//     =300     -> pone ese valor bruto directamente
//     o        -> la aguja esta en su raya: guardar el punto y pasar al siguiente
//     q        -> salir (lo ajustado hasta ahi se queda en memoria)
//   g        -> GUARDAR en la EEPROM        p -> imprimir las tablas
//   b        -> borrar la calibracion (vuelve a las formulas)
//   tv 120   -> probar: pone 120 km/h ya calibrado      tr 3000 -> igual con RPM
#include <VolvoDIM1999.h>

VolvoDIM dim(10, 7);   // CS del shield v1.2, rele en D7

// Lee una linea del monitor sin dejar de mantener vivo el cuadro
String leerLinea() {
  String s = "";
  while (true) {
    dim.simulate();
    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') { if (s.length()) { s.trim(); return s; } }
      else s += c;
    }
  }
}

// Ajuste interactivo de un punto. Devuelve false si se pulsa q.
bool ajustar(bool esVel, int objetivo, unsigned int &valor) {
  Serial.print(F("\n>> Pon la aguja en ")); Serial.print(objetivo);
  Serial.println(esVel ? F(" km/h") : F(" rpm"));
  while (true) {
    if (esVel) dim.setSpeedRaw(valor); else dim.setRpmRaw(valor);
    Serial.print(F("   valor bruto = ")); Serial.print(valor); Serial.println(F("   (+ - +N -N =N, o = vale, q = salir)"));
    String s = leerLinea();
    if (s == "o" || s == "O") return true;
    if (s == "q" || s == "Q") return false;
    long v = valor;
    if (s == "+") v += 1;
    else if (s == "-") v -= 1;
    else if (s[0] == '+') v += s.substring(1).toInt();
    else if (s[0] == '-') v -= s.substring(1).toInt();
    else if (s[0] == '=') v = s.substring(1).toInt();
    else { Serial.println(F("   ?")); continue; }
    long tope = esVel ? 2047 : 8191;
    if (v < 0) v = 0;
    if (v > tope) v = tope;
    valor = v;
  }
}

void calibrar(bool esVel) {
  byte n = esVel ? VolvoDIM::CAL_NV : VolvoDIM::CAL_NR;
  int paso = esVel ? 20 : 1000;
  unsigned int *tabla = esVel ? dim.calSpeed : dim.calRpm;
  if (!dim.calOk) {   // punto de partida: las formulas por defecto
    for (byte i = 0; i < VolvoDIM::CAL_NV; i++) dim.calSpeed[i] = i * 20 * 4;
    for (byte i = 0; i < VolvoDIM::CAL_NR; i++) { long r = i * 1000L; dim.calRpm[i] = r > 200 ? (r - 200) * 100 / 105 : r; }
  }
  Serial.println(esVel ? F("=== CALIBRAR VELOCIDAD ===") : F("=== CALIBRAR RPM ==="));
  Serial.println(F("Espera a que la aguja se pare antes de decidir (va amortiguada)."));
  for (byte i = 0; i < n; i++) {
    unsigned int v = tabla[i];
    if (!ajustar(esVel, i * paso, v)) { Serial.println(F(">> Salida. Usa g para guardar lo ajustado.")); break; }
    tabla[i] = v;
    // propaga la diferencia a los puntos siguientes para empezar mas cerca
    if (i + 1 < n && tabla[i + 1] < v) tabla[i + 1] = v + (esVel ? 80 : 950);
  }
  if (esVel) dim.setSpeed(0); else dim.setRpm(0);
  dim.calOk = true;   // usa ya la tabla (aun sin guardar)
  Serial.println(F(">> Hecho. Escribe g para guardarlo en la EEPROM."));
}

void imprimir() {
  Serial.println(dim.calOk ? F("Calibracion ACTIVA") : F("Sin calibracion (formulas por defecto)"));
  Serial.print(F("velocidad: "));
  for (byte i = 0; i < VolvoDIM::CAL_NV; i++) { Serial.print(i * 20); Serial.print('='); Serial.print(dim.calSpeed[i]); Serial.print(' '); }
  Serial.print(F("\nrpm:       "));
  for (byte i = 0; i < VolvoDIM::CAL_NR; i++) { Serial.print(i * 1000); Serial.print('='); Serial.print(dim.calRpm[i]); Serial.print(' '); }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("=== CALIBRACION DIM 1999 === v = velocidad, r = rpm, g = guardar, p = ver, b = borrar, tv N / tr N = probar"));
  dim.init();
  imprimir();
}

void loop() {
  String s = leerLinea();
  char c = tolower(s[0]);
  if (c == 'v') calibrar(true);
  else if (c == 'r') calibrar(false);
  else if (c == 'g') { dim.saveCalibration(); Serial.println(F(">> Guardado en la EEPROM")); imprimir(); }
  else if (c == 'p') imprimir();
  else if (c == 'b') { dim.clearCalibration(); Serial.println(F(">> Calibracion borrada")); }
  else if (c == 't' && s.length() > 2) {
    int x = s.substring(2).toInt();
    if (tolower(s[1]) == 'v') { dim.setSpeed(x); Serial.print(F(">> velocidad ")); Serial.println(x); }
    else { dim.setRpm(x); Serial.print(F(">> rpm ")); Serial.println(x); }
  }
}
