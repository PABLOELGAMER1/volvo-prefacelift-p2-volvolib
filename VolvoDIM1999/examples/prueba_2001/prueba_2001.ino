// Guided test for the 2001 Volvo P2 DIM (V70 2001, firmware "V70-2001-DIM.bin").
// Everything comes from the firmware: NOT bench-tested yet. This sketch walks through each
// feature, one at a time, and collects your answers so you can paste one line back.
//
// Wiring: MCP2515 CAN shield (CS = pin 10, 16 MHz crystal), 125 kbps, CAN-H / CAN-L to the DIM.
// No relay in this sketch: power the DIM yourself (12 V + GND + ignition as you already do).
//
// Serial monitor: 115200 baud, line ending "Newline". For every step type:
//   y = works as described   n = doesn't work   s = skip   r = restart the step
// You can also type a note after the letter, e.g. "n needle stops at 160".
// At the end it prints a RESULT line: copy it back to us.
#include <VolvoDIM1999.h>

VolvoDIM dim(10, 0, true, DIM_P2_2001);

const byte N_STEPS = 21;
const char* const QUESTION[N_STEPS] = {
  "Does the DIM stay ON? (watch the uptime counter; answer after 60 s or when it switches off)",
  "Needle sweep: do all needles go to the end and back?",
  "Speed: 0 -> 50 -> 120 -> 200 km/h every 2 s?",
  "RPM: 0 -> 1000 -> 3000 -> 6000 every 2 s?",
  "Coolant: low -> middle -> red every 3 s? (may take a few seconds to move)",
  "Fuel: empty -> half -> full every 4 s? (fuel needle is slow)",
  "Clock shows 12:34?",
  "Outside temperature: +25 C, then -5 C every 3 s?",
  "Left blinker, then right, then hazards, every 3 s?",
  "ABS lamp: flashing -> on -> off every 3 s?",
  "Traction (STC/DSTC) lamp: flashing -> on -> off every 3 s?",
  "Brake (!) lamp on/off every 2 s?",
  "Oil pressure lamp on/off every 2 s?",
  "Fog lamp indicator on/off every 2 s?",
  "Battery (charge) lamp on/off every 2 s? (unverified on 2001)",
  "Seatbelt lamp on/off every 2 s?",
  "Red triangle on/off every 2 s?",
  "Orange triangle (steady) on/off every 2 s?",
  "Brightness: dim -> bright every 3 s?",
  "Odometer: speed set to 250 km/h, does the trip/odometer count up? (wait ~30 s)",
  "Key off / key on every 5 s: with key off the needles should drop and the DIM go to its key-off state, then come back"
};

char result[N_STEPS];
byte step = 0;
byte phase = 0;
unsigned long tStep = 0, tPhase = 0, tBoot = 0, tUptime = 0;

void resetAll() {
  dim.setIgnition(true);
  dim.setSpeed(0); dim.setRpm(0);
  dim.setCoolantTemp(50); dim.setGasLevel(50);
  dim.setTimeHM(12, 34); dim.setOutdoorTemp(20);
  dim.setBlinker(0, 0, 0);
  dim.enableAbs(0); dim.enableTraction(0);
  dim.enableBrake(0); dim.enableOil(0); dim.enableFog(0); dim.enableBattery(0);
  dim.enableSeatbelt(0); dim.enableRedTriangle(0); dim.enableOrangeTriangleSolid(0);
  dim.setTotalBrightness(256);
  dim.enableMilageTracking(0);
}

// What each step does at each phase (phase advances on a timer)
unsigned int periodo(byte s) {
  switch (s) {
    case 4: case 7: case 8: case 9: case 10: case 18: return 3000;
    case 5: return 4000;
    case 20: return 5000;   // key-off keeps the CAN running (default 130 s save delay), so it doesn't sleep
    default: return 2000;
  }
}

void aplicar(byte s, byte p) {
  bool on = p & 1;
  switch (s) {
    case 0: case 6: break;
    case 1: if (p == 0) dim.sweepGauges(); break;
    case 2: { const int v[] = {0, 50, 120, 200}; dim.setSpeed(v[p % 4]); } break;
    case 3: { const int v[] = {0, 1000, 3000, 6000}; dim.setRpm(v[p % 4]); } break;
    case 4: { const int v[] = {0, 50, 100}; dim.setCoolantTemp(v[p % 3]); } break;
    case 5: { const int v[] = {0, 50, 100}; dim.setGasLevel(v[p % 3]); } break;
    case 7: dim.setOutdoorTemp(on ? -5 : 25); break;
    case 8: { byte k = p % 3; dim.setBlinker(k == 1, k == 0, k == 2); } break;
    case 9: dim.enableAbs((p % 3) == 0 ? 1 : (p % 3) == 1 ? 2 : 0); break;
    case 10: dim.enableTraction((p % 3) == 0 ? 1 : (p % 3) == 1 ? 2 : 0); break;
    case 11: dim.enableBrake(!on); break;
    case 12: dim.enableOil(!on); break;
    case 13: dim.enableFog(!on); break;
    case 14: dim.enableBattery(!on); break;
    case 15: dim.enableSeatbelt(!on); break;
    case 16: dim.enableRedTriangle(!on); break;
    case 17: dim.enableOrangeTriangleSolid(!on); break;
    case 18: dim.setTotalBrightness(on ? 256 : 40); break;
    case 19: if (p == 0) { dim.enableMilageTracking(1); dim.setSpeed(250); } break;
    case 20: dim.setIgnition(!on); if (!on) { dim.setCoolantTemp(50); dim.setGasLevel(50); dim.setSpeed(80); dim.setRpm(2000); } break;
  }
}

void empezar(byte s) {
  resetAll();
  step = s; phase = 0;
  tStep = tPhase = millis();
  Serial.println();
  Serial.print(F("--- Step ")); Serial.print(s + 1); Serial.print('/'); Serial.println(N_STEPS);
  Serial.println(QUESTION[s]);
  Serial.println(F("Answer y / n / s (skip) / r (restart step)"));
  aplicar(s, 0);
}

void fin() {
  resetAll();
  Serial.println();
  Serial.println(F("=== DONE. Copy this line back: ==="));
  Serial.print(F("RESULT 2001: "));
  for (byte i = 0; i < N_STEPS; i++) { Serial.print(i + 1); Serial.print(result[i]); Serial.print(' '); }
  Serial.println();
  Serial.println(F("(y = works, n = doesn't, s = skipped). Plus any notes you typed above."));
  step = N_STEPS;
}

void setup() {
  Serial.begin(115200);
  for (byte i = 0; i < N_STEPS; i++) result[i] = '-';
  dim.init();                // keepalive 0x00613FFC (00 06 / FF F9 alternating) + "all OK" frames
  tBoot = millis();
  Serial.println(F("Volvo P2 2001 DIM guided test"));
  empezar(0);
}

void loop() {
  dim.simulate();            // must run all the time
  unsigned long ahora = millis();

  if (ahora - tUptime >= 10000) {   // uptime, to see when the DIM switches off
    tUptime = ahora;
    Serial.print(F("  [uptime ")); Serial.print((ahora - tBoot) / 1000); Serial.println(F(" s]"));
  }
  if (step < N_STEPS && ahora - tPhase >= periodo(step)) {
    tPhase = ahora;
    aplicar(step, ++phase);
  }

  if (!Serial.available()) return;
  String c = Serial.readStringUntil('\n');
  c.trim();
  if (!c.length() || step >= N_STEPS) return;
  char k = tolower(c[0]);
  if (k == 'r') { empezar(step); return; }
  if (k != 'y' && k != 'n' && k != 's') { Serial.println(F("? type y, n, s or r")); return; }
  result[step] = k;
  if (c.length() > 1) { Serial.print(F("  note: ")); Serial.println(c.substring(1)); }
  if (step + 1 < N_STEPS) empezar(step + 1); else fin();
}
