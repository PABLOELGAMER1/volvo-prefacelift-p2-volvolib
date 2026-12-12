// Test for the Volvo P2 DIM YZK 69294-580T (68HC12 DG128 firmware). NOT bench-tested.
// Profile DIM_P2_580T: IDs and signals come from the firmware. Keepalive config ID = 0x0009
// (from the firmware's RAM init image). If the DIM still switches off, 'h' tries other values.
//
// Wiring: MCP2515 CAN shield (CS = pin 10, 16 MHz crystal), 125 kbps. No relay (pin 0): power the DIM yourself.
// Serial monitor 115200, line ending "Newline":
//   h        hunt: tries each candidate config ID for 15 s. Note the ID on screen when the DIM stays on.
//   c0004    set the config ID by hand (hex)       x   stop hunting
//   s        sweep needles      v120 speed      r3000 rpm      t50 coolant 0-100      g75 fuel %
#include <VolvoDIM1999.h>

VolvoDIM dim(10, 0, true, DIM_P2_580T);

const unsigned int CANDIDATES[] = {0x0009, 0x0000, 0x0004, 0x0005, 0x0003, 0x0006, 0x0001, 0x0002,
                                   0x0007, 0x0008, 0x000A, 0x000B, 0x000C, 0x000D, 0x000E, 0x000F};
const byte N = sizeof(CANDIDATES) / sizeof(CANDIDATES[0]);
bool hunting = false;
byte idx = 0;
unsigned long tHunt = 0;

void useId(unsigned int id) {
  dim.setConfigId(id);
  Serial.print(F("config ID = 0x"));
  if (id < 0x1000) Serial.print('0');
  if (id < 0x100) Serial.print('0');
  if (id < 0x10) Serial.print('0');
  Serial.println(id, HEX);
}

void setup() {
  Serial.begin(115200);
  dim.init();
  dim.setCoolantTemp(50);
  dim.setGasLevel(50);
  Serial.println(F("Volvo DIM 580T test. h = hunt config ID, c<hex> = set it, s/v/r/t/g = gauges"));
  useId(CANDIDATES[0]);
}

void loop() {
  dim.simulate();
  if (hunting && millis() - tHunt >= 15000) {
    tHunt = millis();
    idx = (idx + 1) % N;
    Serial.print(F("next -> "));
    useId(CANDIDATES[idx]);
  }
  if (!Serial.available()) return;
  String c = Serial.readStringUntil('\n');
  c.trim();
  if (!c.length()) return;
  char k = c[0];
  long n = c.substring(1).toInt();
  switch (k) {
    case 'h': hunting = true; idx = 0; tHunt = millis(); Serial.print(F("hunting, 15 s each. ")); useId(CANDIDATES[0]); break;
    case 'x': hunting = false; Serial.println(F("hunt stopped")); break;
    case 'c': hunting = false; useId((unsigned int)strtol(c.substring(1).c_str(), NULL, 16)); break;
    case 's': dim.sweepGauges(); break;
    case 'v': dim.setSpeed(n); break;
    case 'r': dim.setRpm(n); break;
    case 't': dim.setCoolantTemp(n); break;
    case 'g': dim.setGasLevel(n); break;
    default: Serial.println(F("?"));
  }
}
