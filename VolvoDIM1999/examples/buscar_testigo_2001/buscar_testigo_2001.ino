// Volvo P2 DIM, 2001 profile (YZK 69294-570T): find the CAN bit of a lamp (first target: SEATBELT).
//
// Wiring: MCP2515 CAN shield (CS = pin 10, 16 MHz crystal), 125 kbps, CAN-H / CAN-L to the DIM.
// Serial monitor: 115200 baud, line ending "Newline".
//
// The sketch flips ONE bit at a time, holds it 1.5 s, puts it back and goes to the next one.
// It prints every bit it tests. Watch the cluster:
//   y  = the seatbelt lamp is ON right now -> the sketch pauses and prints the last bits it tested
//   p  = pause / resume            n = next bit (while paused)     b = previous bit (while paused)
//   j0 ... j12 = jump to frame number (see the list printed at start)
// Other lamps, messages or the needles may react to some bits: that's normal, you can write them down too.
// The first frame tested (airbag frame) is the most likely one. It takes about 1.5 min per frame.

#include <VolvoDIM1999.h>

VolvoDIM dim(10, 0, true, DIM_P2_2001);

// Frames 0-6: the ones the library always sends (bits flipped inside the library frames).
// Frames 7-12: frames the 2001 DIM listens to but the library never sends (sent here with one bit set).
const byte N_LIB = 7, N_EXTRA = 6, N_FRAMES = N_LIB + N_EXTRA;
const unsigned long EXTRA[N_EXTRA] = { 0x0071002CUL, 0x00A1100AUL, 0x00C0200EUL, 0x0110300AUL, 0x01403028UL, 0x00400008UL };
const byte ORDER[N_LIB] = { 0, 1, 2, 3, 4, 5, 6 };   // 0 = airbag frame first

const unsigned int HOLD_MS = 1500;

byte frame = 0;      // 0..N_FRAMES-1
byte bitNo = 0;      // 0..63 (byte * 8 + bit)
bool paused = false;
bool flipped = false;
byte savedByte = 0;
unsigned long tStep = 0, tExtra = 0;
byte cnt = 0;
int hist[3] = { -1, -1, -1 };   // last tested (frame*64 + bit)

unsigned long idOf(byte f) { return f < N_LIB ? dim.frameId(ORDER[f]) : EXTRA[f - N_LIB]; }

// bits never touched: rolling counter (byte0 bits 6-7) and, in the key/speed frame, byte3 bits 0,1,6 (chime)
bool skip(byte f, byte n) {
  byte by = n >> 3, bi = n & 7;
  if (by == 0 && bi >= 6) return true;
  if (f < N_LIB && ORDER[f] == 6 && by == 3 && (bi == 0 || bi == 1 || bi == 6)) return true;
  return false;
}

void printBit(byte f, byte n, bool now) {
  Serial.print(now ? F("TEST  ") : F("      "));
  Serial.print(F("frame ")); Serial.print(f); Serial.print(F("  ID 0x"));
  unsigned long id = idOf(f);
  for (int s = 28; s >= 0; s -= 4) Serial.print((id >> s) & 0xF, HEX);
  Serial.print(F("  byte ")); Serial.print(n >> 3);
  Serial.print(F("  bit ")); Serial.print(n & 7);
  Serial.print(F("  (mask 0x")); byte m = 1 << (n & 7); if (m < 0x10) Serial.print('0'); Serial.print(m, HEX); Serial.println(')');
}

void unflip() {
  if (!flipped) return;
  if (frame < N_LIB) {
    byte t = ORDER[frame], by = bitNo >> 3, m = 1 << (bitNo & 7);
    dim.rawBit(t, by, m, savedByte & m);
  } else {
    // frame not normally sent: send it all-zero a few times so the DIM doesn't keep the last bit
    for (byte i = 0; i < 3; i++) {
      byte d[8] = { 0 };
      d[0] = cnt << 6; cnt = (cnt + 1) & 3;
      dim.sendRaw(EXTRA[frame - N_LIB], d);
      delay(20);
    }
  }
  flipped = false;
}

void flip() {
  if (frame < N_LIB) {
    byte t = ORDER[frame], by = bitNo >> 3, m = 1 << (bitNo & 7);
    savedByte = dim.rawByte(t, by);
    dim.rawBit(t, by, m, !(savedByte & m));
  }
  flipped = true;
  hist[2] = hist[1]; hist[1] = hist[0]; hist[0] = frame * 64 + bitNo;
  printBit(frame, bitNo, true);
  tStep = millis();
}

// moves to the next (dir = +1) or previous (dir = -1) testable bit
void advance(int dir) {
  unflip();
  int f = frame, n = bitNo;
  do {
    n += dir;
    if (n > 63) { n = 0; f++; }
    if (n < 0) { n = 63; f--; }
    if (f >= N_FRAMES) { Serial.println(F("=== All frames done. Copy back everything you noted. ===")); paused = true; frame = N_FRAMES - 1; bitNo = 63; return; }
    if (f < 0) { f = 0; n = 0; break; }
  } while (skip(f, n));
  if (f != frame && dir > 0) { Serial.print(F("--- frame ")); Serial.println(f); }
  frame = f; bitNo = n;
  flip();
}

void listFrames() {
  Serial.println(F("Frames:"));
  for (byte f = 0; f < N_FRAMES; f++) {
    Serial.print(F("  ")); Serial.print(f); Serial.print(F(" = 0x"));
    unsigned long id = idOf(f);
    for (int s = 28; s >= 0; s -= 4) Serial.print((id >> s) & 0xF, HEX);
    Serial.println(f < N_LIB ? F("") : F("  (not normally sent)"));
  }
}

void setup() {
  Serial.begin(115200);
  dim.init();
  dim.setIgnition(true);
  dim.setSpeed(0); dim.setRpm(800);
  dim.setCoolantTemp(50); dim.setGasLevel(50);
  dim.setOutdoorTemp(20);
  Serial.println(F("Volvo DIM 2001 - lamp finder (seatbelt)"));
  Serial.println(F("y = seatbelt lamp ON now | p = pause/resume | n / b = next / previous (paused) | jN = jump to frame N"));
  listFrames();
  Serial.println(F("Starting in 5 s..."));
  unsigned long t0 = millis();
  while (millis() - t0 < 5000) dim.simulate();
  frame = 0; bitNo = 0;
  while (skip(frame, bitNo)) bitNo++;
  flip();
}

void loop() {
  dim.simulate();
  unsigned long now = millis();

  // frames the library doesn't send: only the tested bit set, with the rolling counter, every 50 ms
  if (frame >= N_LIB && flipped && now - tExtra >= 50) {
    tExtra = now;
    byte d[8] = { 0 };
    d[bitNo >> 3] |= 1 << (bitNo & 7);
    d[0] = (d[0] & 0x3F) | (cnt << 6);
    cnt = (cnt + 1) & 3;
    dim.sendRaw(EXTRA[frame - N_LIB], d);
  }

  if (!paused && now - tStep >= HOLD_MS) advance(+1);

  if (Serial.available()) {
    String c = Serial.readStringUntil('\n'); c.trim(); c.toLowerCase();
    if (c == "y") {
      paused = true;
      Serial.println(F(">>> PAUSED. Lamp seen while testing one of these (newest first):"));
      for (byte i = 0; i < 3; i++) if (hist[i] >= 0) printBit(hist[i] / 64, hist[i] % 64, false);
      Serial.println(F(">>> Use b / n to step and check which one lights it, then p to continue."));
    } else if (c == "p") {
      paused = !paused;
      Serial.println(paused ? F("Paused (the current bit stays flipped).") : F("Running."));
      tStep = now;
    } else if (c == "n") { paused = true; advance(+1); }
    else if (c == "b") { paused = true; advance(-1); }
    else if (c.length() > 1 && c[0] == 'j') {
      int f = c.substring(1).toInt();
      if (f >= 0 && f < N_FRAMES) {
        unflip(); frame = f; bitNo = 0;
        while (skip(frame, bitNo)) bitNo++;
        Serial.print(F("--- frame ")); Serial.println(f);
        flip();
      }
    }
  }
}
