// Volvo P2 DIM, 2001 profile (YZK 69294-570T): which symbol is on each LED output of the cluster.
//
// Wiring: MCP2515 CAN shield (CS = pin 10, 16 MHz crystal), 125 kbps, CAN-H / CAN-L to the DIM.
// Serial monitor: 115200 baud, line ending "Newline".
//
// The DIM drives its warning lamps with a 16-bit LED word. With the diagnostic "output control"
// request (0x000FFFFE  CE 51 B0 09|0A 01 mask value) the sketch switches ON one LED at a time,
// whatever the CAN data says. This only changes RAM, nothing is written to the EEPROM, and
// control goes back to normal at the end (B0 .. 00) or after a few seconds without requests.
//
// For every LED, write down which symbol lights up (or "nothing").
//   p = pause / resume    n = next LED    b = previous LED    r = release all LEDs and stop

#include <VolvoDIM1999.h>

VolvoDIM dim(10, 0, true, DIM_P2_2001);

const unsigned long DIAG = 0x000FFFFEUL;
const unsigned int HOLD_MS = 3000;

int led = 0;              // 0..15 -> LED bit 0x0001 .. 0x8000
bool paused = false, stopped = false;
unsigned long tStep = 0, tRefresh = 0;

// id 0x09 = high byte of the LED word (0x0100-0x8000), id 0x0A = low byte (0x0001-0x0080)
void force(int n) {
  byte id = n >= 8 ? 0x09 : 0x0A;
  byte m = 1 << (n & 7);
  byte d[8] = { 0xCE, 0x51, 0xB0, id, 0x01, m, m, 0x00 };   // CE = C8 + 6 bytes; 51 = DIM; mask, value
  dim.sendRaw(DIAG, d);
}

void releaseAll() {
  byte a[8] = { 0xCC, 0x51, 0xB0, 0x09, 0x00, 0, 0, 0 };   // control option 00 = back to normal
  byte b[8] = { 0xCC, 0x51, 0xB0, 0x0A, 0x00, 0, 0, 0 };
  dim.sendRaw(DIAG, a);
  delay(30);
  dim.sendRaw(DIAG, b);
}

void show(int n) {
  releaseAll();
  delay(30);
  force(n);
  unsigned int w = 1u << n;
  Serial.print(F("LED ")); Serial.print(n + 1); Serial.print(F("/16   bit 0x"));
  if (w < 0x1000) Serial.print('0'); if (w < 0x100) Serial.print('0'); if (w < 0x10) Serial.print('0');
  Serial.print(w, HEX);
  Serial.println(F("   -> which symbol is lit?"));
  tStep = tRefresh = millis();
}

void setup() {
  Serial.begin(115200);
  dim.init();
  dim.setIgnition(true);
  dim.setSpeed(0); dim.setRpm(800);
  dim.setCoolantTemp(50); dim.setGasLevel(50);
  dim.setOutdoorTemp(20);
  Serial.println(F("Volvo DIM 2001 - LED map"));
  Serial.println(F("p = pause/resume | n / b = next / previous | r = release and stop"));
  Serial.println(F("Starting in 8 s (wait until the start-up lamp check is over)..."));
  unsigned long t0 = millis();
  while (millis() - t0 < 8000) dim.simulate();
  show(led);
}

void loop() {
  dim.simulate();
  unsigned long now = millis();

  byte r[8];
  if (dim.diagReply(r) && r[2] == 0x7F) {
    Serial.print(F("   DIM rejected the request, code 0x")); Serial.println(r[4], HEX);
  }

  if (!stopped) {
    if (now - tRefresh >= 300) { tRefresh = now; force(led); }   // keeps the diagnostic control alive
    if (!paused && now - tStep >= HOLD_MS) {
      if (led < 15) show(++led);
      else { releaseAll(); stopped = true; Serial.println(F("=== Done. LEDs released. Copy back your notes. ===")); }
    }
  }

  if (Serial.available()) {
    String c = Serial.readStringUntil('\n'); c.trim(); c.toLowerCase();
    if (c == "p") { paused = !paused; tStep = now; Serial.println(paused ? F("Paused.") : F("Running.")); }
    else if (c == "n" && led < 15) { paused = true; stopped = false; show(++led); }
    else if (c == "b" && led > 0) { paused = true; stopped = false; show(--led); }
    else if (c == "r") { releaseAll(); stopped = true; Serial.println(F("Released. Reset the Arduino to start again.")); }
  }
}
