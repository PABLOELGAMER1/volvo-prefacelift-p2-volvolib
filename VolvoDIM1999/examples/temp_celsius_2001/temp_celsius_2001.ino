// Volvo P2 DIM, 2001 profile (YZK 69294-570T): outside temperature unit on the display, Celsius or Fahrenheit.
//
// Wiring: MCP2515 CAN shield (CS = pin 10, 16 MHz crystal), 125 kbps, CAN-H / CAN-L to the DIM.
// Serial monitor: 115200 baud, line ending "Newline".
//
// The unit is a setting stored in the DIM's EEPROM (parameter 0x0A, EEPROM 0x0CC8: 1 = F, 2 = C).
// This sketch writes it ONCE per command with a diagnostic request (0x000FFFFE  CC 51 B8 0A 02/01).
// The DIM keeps it after power-off. Don't send it over and over: every command is an EEPROM write.
//
// Commands:  c = Celsius   f = Fahrenheit   t = outside temperature +20 / -5 C (to check the display)
// The DIM answers on 0x00800009; the sketch prints the answer: byte 2 = F8 means "accepted".

#include <VolvoDIM1999.h>

VolvoDIM dim(10, 0, true, DIM_P2_2001);

unsigned long tUp = 0, tSent = 0;
bool waiting = false;
bool cold = false;

void setup() {
  Serial.begin(115200);
  dim.init();
  dim.setIgnition(true);
  dim.setSpeed(0); dim.setRpm(800);
  dim.setCoolantTemp(50); dim.setGasLevel(50);
  dim.setOutdoorTemp(20);
  Serial.println(F("Volvo DIM 2001 - temperature unit"));
  Serial.println(F("c = Celsius, f = Fahrenheit, t = toggle +20 / -5 C"));
  Serial.println(F("Wait ~5 s after power-on before sending c or f."));
}

void send(bool celsius) {
  dim.writeTempUnit(celsius);
  Serial.print(F("Sent: 000FFFFE  CC 51 B8 0A "));
  Serial.println(celsius ? F("02  (Celsius)") : F("01  (Fahrenheit)"));
  tSent = millis(); waiting = true;
}

void loop() {
  dim.simulate();

  byte r[8];
  if (dim.diagReply(r)) {
    Serial.print(F("DIM answer 00800009: "));
    for (byte i = 0; i < 8; i++) { if (r[i] < 0x10) Serial.print('0'); Serial.print(r[i], HEX); Serial.print(' '); }
    if (r[2] == 0xF8) Serial.println(F(" -> ACCEPTED"));
    else if (r[2] == 0x7F) { Serial.print(F(" -> REJECTED, code ")); Serial.println(r[4], HEX); }
    else Serial.println();
    waiting = false;
  }
  if (waiting && millis() - tSent > 2000) {
    Serial.println(F("No answer from the DIM in 2 s. Look at the display anyway and tell us what it shows."));
    waiting = false;
  }

  if (Serial.available()) {
    char k = tolower(Serial.read());
    if (k == 'c') send(true);
    else if (k == 'f') send(false);
    else if (k == 't') {
      cold = !cold;
      dim.setOutdoorTemp(cold ? -5 : 20);
      Serial.println(cold ? F("Outside temperature: -5 C (23 F)") : F("Outside temperature: +20 C (68 F)"));
    }
  }

  if (millis() - tUp >= 10000) { tUp = millis(); Serial.print(F("  [uptime ")); Serial.print(millis() / 1000); Serial.println(F(" s]")); }
}
