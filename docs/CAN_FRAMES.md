# Volvo P2 DIM (1999, green connector): CAN reference

*[Versión en español](TRAMAS_CAN.es.md)*

> Made with AI: this reference was written with an AI assistant (Claude) from the firmware disassembly and the owner's bench tests.

Everything here was found by disassembling the DIM's own firmware and then testing it on the bench with an Arduino Uno and a Seeed CAN-BUS Shield v1.2. Items marked **(firmware)** come from the code but have not been confirmed on the bench yet. Byte numbers start at 0, and bit 0 is the least significant bit.

The raw working notes, in Spanish and English and including dead ends, are in [`firmware-notes/`](firmware-notes/). **Where they disagree, this page is the corrected version.**

## 1. Bus basics

| Item | Value |
|---|---|
| Bus | Low-speed CAN, **125 kbit/s**, **29-bit (extended) IDs** |
| DIM pins (green connector) | 1 = +12 V, 14 = ground, **8 = CAN-H, 9 = CAN-L** (pins 2/3 are another pair; the DIM does not talk there) |
| Hard-wired inputs | pin 5 = brake fluid level, pin 6 = parking brake (+12 V = lamp off) |
| CPU | Motorola ZC443002 (custom 68HC08 with msCAN, registers at 0x0500) |
| Flash | AM29F010 (128 KB). Only addresses with A0 = A2 are used; removing the padding gives the 64 KB image the CPU sees (reset vector at 0xFFFE → 0xF01B) |

### Two rules for every status frame

1. **Rolling counter.** Byte 0 bits 7-6 must change on every frame (00, 40, 80, C0, …). If byte 0 repeats, the DIM drops the frame as a duplicate (routine 0xD217).
2. **Update bits.** Each signal has an "updated" bit in its frame. If that bit is 0, the DIM ignores the signal (routine 0xD1A3). If a signal gets no fresh value for about 200 cycles with the ignition on, the DIM shows the failure warning for that module.

Update bits (the 0 bits of each frame's timeout mask):

| Frame | Update bits |
|---|---|
| 0x00203DF8 | b1 bit6; b2 bits 3,7; b3 bit7; b4 bits 0,4; b6 bit3 |
| 0x00403FFC | b0 bit3; b1 bit6; b2 bit7; b3 bit6; b5 bit6; b6 bit3 |
| 0x0050000A | b3 bit1 |
| 0x00701008 | b0 bits 1,3; b1 bit6; b2 bit5; b3 bits 3,7; b4 bits 3,5,7; b6 bits 0,2,4,5 |
| 0x00C0000A | b2 bit0 |
| 0x00F03008 | b2 bit4 |
| 0x0120200A | b5 bit2 |
| 0x01301008 | b0 bit3; b2 bits 0,4,5,7; b3 bits 0,2,4,6; b4 bits 2,6; b6 bits 5,7 |
| 0x01400048 | b2 bits 4,7; b4 bits 3,7; b6 bits 2,3 |

The DIM ignores ID bit 19 and ID bits 4-5 when matching, so some IDs have aliases (for example 0x00203DF8 = 0x00217FFC). Sending the exact IDs below is safest.

## 2. Messages

| Direction | ID | Use |
|---|---|---|
| RX | 0x00613FFC | CEM service frame: keepalive and configuration check |
| RX | 0x00403FFC | Key position, speed, doors, gong |
| RX | 0x01301008 | RPM, coolant, outside temperature, brake, battery, bulbs |
| RX | 0x00203DF8 | ABS/STC status, traction lamp, cruise, trip-computer buttons, odometer counter |
| RX | 0x01400048 | Clock, ABS lamp, fuel-used counter |
| RX | 0x00701008 | Brightness, turn signals, lamps, gear display, transmission/engine messages |
| RX | 0x00C0000A | **Fuel level** (not a window frame) |
| RX | 0x0120200A | Airbag (SRS), seatbelt, red triangle |
| RX | 0x0050000A | One signal: "REDUCED GUARD" message |
| RX | 0x00300008 | Custom text (5-frame transport) |
| RX | 0x00C0200E | Text window on/off |
| RX | 0x00F03008 | Unknown |
| RX | 0x000FFFFE | Diagnostics (not used by this project) |
| TX | 0x01000022 | Heartbeat (every 65 ms) |
| TX | 0x01500242 | Status |
| TX | 0x00800009 | Diagnostic response |

## 3. Keeping the DIM awake (no diagnostic mode)

| Frame | Data | When |
|---|---|---|
| 0x00613FFC | `01 00 00 00 00 00 00 03` (alternating with `01 00 00 00 00 00 FF FC`) | every 100 ms |
| 0x00613FFC | `10 00 00 00 00 00 00 02` | every ~1 s: enables the gear display (RAM 0x0A5A; 1 = disabled). Must be resent after power-up |
| 0x00400008 | `9E 02 AE AA E0 0B 43 35` | once after power-up (this is simply "key in position II") |

In the keepalive, byte 0 is the CEM service code (01 = configuration check) and bytes 6-7 are the DIM's configuration ID: 0x0003 for this 1999 DIM (2001 cars use 0x0006, 2005+ cars use 0x000C). If no correct code 01 arrives, error DIM-E003 is set and the DIM shuts down after about 5 s. Two code 01 frames with a wrong ID shut it down in about 0.3 s.

## 4. "All OK" status frames (send every 50 ms with the rolling counter)

These are the defaults the library starts from:

| Frame | Data | Meaning |
|---|---|---|
| 0x0120200A | `00 00 00 00 00 04 00 00` | Airbag OK |
| 0x01301008 | `08 AA B3 55 D4 50 A0 00` | Coolant centre, outside +20 °C, RPM 0, brake OK |
| 0x00203DF8 | `00 40 8B 80 15 00 08 00` | ABS/STC OK, traction lamp off, text allowed |
| 0x01400048 | `00 00 F0 00 88 00 0C 00` | ABS lamp off, clock 0:00 |
| 0x00701008 | `02 40 20 88 A8 FF 75 00` | Full brightness, no alarm, gear display on |
| 0x00C0000A | `00 00 01 0F 00 50 00 50` | Fuel tank full |
| 0x00403FFC | `1E 42 AE AA E0 0B 28 00` | Key in position II, 0 km/h |

## 5. Gauges

| Gauge | Frame | Encoding | Update / qualifier |
|---|---|---|---|
| **Speed** | 0x00403FFC | 11 bits: `(b6 & 7) << 8 \| b7` = km/h × 4. The DIM clamps at 1040 (≈ 260-280 km/h depending on calibration) | b6 bit3 = update; b6 bits 4-5 must be 2 → b6 = `0x28 \| hi` |
| **RPM** | 0x01301008 | 13 bits: `(b6 & 0x1F) << 8 \| b7` (max 8191) | b6 bit5 = update → b6 = `0xA0 \| hi` (b6 bit6 is the "check coolant" message, see §9) |
| **Coolant** | 0x01301008 b1 | 130 = bottom mark, 170 = centre, 210 = top (keep ≤ 210) | b2 bit5 = update; b2 bits 1-2 qualifier = 1 or 3 → b2 = `B3`. **Clear b2 bit5 and the DIM ignores the value (needle stays at rest)** |
| **Fuel** | 0x00C0000A | b5 + b7 = the two tank halves, added: 160 = full, about 10 = empty. Sum < 26 for a while → red low-fuel lamp | b3 = `0F` (validity), b2 bit0 = update. The needle is heavily damped |

The needles are steppers and every DIM is slightly different. The library has a calibration table (example `calibracion`). Measured on this unit, raw value for each speed or RPM mark:

```
speed km/h: 0  20  40  60  80 100 120 140 160 180 200 220 240 260
raw:        0  29 105 185 260 335 410 488 555 630 700 780 850 940
rpm:        0 1000 2000 3000 4000 5000 6000 7000 8000
raw:        0  662 1734 2671 3624 4591 5563 6596 7698
```

## 6. Displays

### Clock: 0x01400048
b4 bits 0-2 + b5 = minutes since midnight (11 bits), b4 bit3 = update (b4 = `0x88 | hi`). `7FF` shows `--:--`.

### Outside temperature: 0x01301008
b4 bits 0-1 + b5 = signed 10-bit value in **quarter °C**. b4 bit2 = update; b4 bits 3-4 = 2 (valid), so the base is `D4`.
Examples: +12 °C = `D4 30`, -12 °C = `D7 D0`, +20 °C = `D4 50`. The DIM only lets the value rise while the car is moving (> ~2 km/h) or after a restart, like the real car.

### Gear display: 0x00701008
First enable it with the 0x00613FFC `10 … 02` frame (§3).

| Show | b6 | Other byte |
|---|---|---|
| Numbers 1-5 | `77` (bit1 = 1) | b3 = `0x88 \| n` (5 doubles as S) |
| Letters | `75` | b2 = `E0 \| x`: 0 blank, 1 P, 2 R, 3 N, 4 D, 5-8 = 4 3 2 1 |
| W (winter) | `7D` (bit3) | b2 = `E5` |

The glyph table is at 0x3B41 and the routine at 0x721D. There is no L or M glyph.

### Custom text: 0x00300008 (2 lines × 16 characters, upper-case ASCII)
Requirements: 0x00203DF8 b4 bit2 = 1 (text allowed) and the window opened with 0x00C0200E `C0 00 00 00 00 00 00 05` (closed with `… 00`).

```
A7 00 c0  c1  c2  c3  c4  c5
21 c6 c7  c8  c9  c10 c11 c12
22 c13 c14 c15 d0  d1  d2  d3
23 d4 d5  d6  d7  d8  d9  d10
65 d11 d12 d13 d14 d15 00 00        (c = line 1, d = line 2)
```

Send the five frames **about 20 ms apart**; back-to-back frames garble the text. Refresh about every second. Firmware routine: 0x9E19. On 2001 cars the text used 0x00400008; on this DIM that ID is the key-position frame, so never send text there.

### Brightness: 0x00701008 b5
0x00 to 0xFF.

## 7. Lamps

| Lamp | Frame | Field |
|---|---|---|
| ABS | 0x01400048 | b2 bits 5-6: 3 off, 1 flashing, 0 steady |
| Traction (STC) | 0x00203DF8 | b2 bits 0-2: 3 off, 4 flashing, 0/1 steady |
| Turn signals | 0x00701008 | b3 bits 5-6: 0 off, 1 / 2 one side, 3 hazard (update b3 bit7). The DIM does not blink by itself: alternate value / 0 every ~450 ms. This also drives the ticking relay |
| Trailer "<\|>" | 0x00701008 | b0 bits 2-4 = 1 |
| Fog | 0x00701008 | b3 bit4 |
| Oil pressure | 0x00701008 | b2 bit4 (update b2 bit5) |
| High beam | 0x00701008 | b4 bit4 (b4 `A8` → `B8`) |
| Orange triangle | 0x00701008 | b1 bits 4-5: 1 flashing, 3 steady **(firmware)**, 0 off (update b1 bit6). Lamp only, no message |
| Battery | 0x01301008 | b3 bit1 (update b3 bit2) |
| Brake (!) | 0x01301008 | b4 bit7: **0 = on**, 1 = off |
| Cruise ("CRUISE" on the right display) | 0x00203DF8 | b2 bit6 |
| Seatbelt | 0x0120200A | b7 bit7 |
| Red triangle | 0x0120200A | b7 bit6 |

**Not on CAN:** the lambda (not fully sure), check-engine and service LEDs exist on the board but the MCU never drives them, and the parking brake lamp is hard-wired to pin 6.

## 8. Gong (avoid)
0x00403FFC b3 bits 0-1 = 0 together with the update bit (b3 bit6) gives a **continuous gong** (routine 0xC7C9 → 0x0187 → buzzer at 0x47A1). Keep b3 = `AA`. 0x01301008 b3 bit5 also triggers a warning chime.

## 9. Original DIM messages (shown in the DIM's own language)
The firmware has 78 messages (texts at 0x200C, 32 bytes each) and one condition function per message (pointer table at 0x12B8; the function returns 0 = show). The 6-byte attribute records at 0x29EE give the lamp that goes with each message (1 red triangle, 2 orange, 4 airbag, 5 brake). Messages found by reading those conditions:

| Message | Frame | Field |
|---|---|---|
| Door open: driver / passenger / rear left / rear right / boot | 0x00403FFC | b5 bits 0-4 = 1 / 2 / 4 / 8 / 16, **b5 bit6 = update** (b5 = `0x40 \| doors`) |
| Drive slowly, engine service, emissions, engine next service, engine system service, **stop safely and restart**, **fuel cap**, **engine system service urgent** | 0x00701008 | b7 bits 0…7 (update b6 bit0) |
| Transmission: 1 urgent, 2 service required, 3 next service, 4 oil temperature high, 5 change oil | 0x00701008 | b1 bits 0-3 |
| Immobilizer: 4 start prevented, 2 see manual, 1 no immobilizer | 0x00701008 | b4 bits 0-2 (update b4 bit3) |
| Bulb failure: 1 left turn, 2 right turn, 3 dipped, 4/5 position, 6 rear fog, 7 brake light | 0x01301008 | b0 bits 0-2 (update b0 bit3) |
| Low battery (with the battery lamp bit set it becomes "electrical system service") | 0x01301008 | b3 bit3 |
| Check coolant | 0x01301008 | b6 bit6 |
| Brake failure; ABS service; STC service; skid; STC off | 0x00203DF8 | b7 bit0; b7 bit6; b7 bit7 + b6 bit0; b6 bit1; b6 bit2 (update b6 bit3) |
| SRS airbag service urgent | 0x0120200A | b7 & 0x1F = 1 or 2 |
| Fill washer fluid (+ orange triangle) | 0x01301008 | b3 bit7 (update b2 bit0). Early notes called this bit "steady orange triangle" |
| Diesel preheat | 0x01301008 | b2 bit6 |
| Power steering service (+ orange triangle) | 0x01301008 | b4 bit5 |
| Remote control battery (+ orange triangle) | 0x00403FFC | b1 bit5 |
| Reduced guard, see manual | 0x0050000A | `00 00 00 03 …` |

Bench status: diesel preheat, power steering, remote battery, reduced guard and washer fluid are confirmed. The rest are **(firmware)**.

## 10. Trip computer

### Thumbwheel: 0x00203DF8 b1 (an encoder, routine 0x8527)
Bits 1-5 = wheel position 0-31 (wraps), bit0 = direction (1 up, 0 down), bit6 = update. The DIM moves as many screens as the position changed. To go one screen forward, add 1 to the position with bit0 = 1. Sending a value and then going back to 0 is read as a jump of 31 positions, which is why a naive "press" cycles through every screen.

### Buttons: 0x00203DF8 (routines 0x8451-0x8514)
- **RESET = b4 bit5.** The DIM counts how many checks it sees it pressed. Released after 3-99 checks = short press (event 3). Reaching 100 = long press (event 4), which **zeroes the average shown** on the average-speed and average-consumption screens (unless configuration byte 0x0A58 = 1, in which case it only blanks the screen). On this unit a long press takes about 5 s.
- **READ = b6 bit7** (event 2, same handler on every screen: read/acknowledge messages).
- **Screen cycle.** While 0x00203DF8 b4 bit2 (text allowed, RAM 0x0B53) is 1, the cycle includes a screen that shows the last custom text (blank if none was ever sent). The library clears that bit whenever there is no custom text. There is also a blank position (routine 0x85BD fills the display with spaces), which the DIM itself puts in the cycle.
- State machine: table at 0x1178, indexed by state (RAM 0x029B) × 16 + event × 2.

### Distance: 0x00203DF8 b5
8-bit counter that only moves forward (it wraps). The DIM adds the difference from the previous frame × a factor from its EEPROM (config word 0x0A54 / 100) to the total, the trips and the trip computer. Needs b4 bit0 = update. Measured on this unit: **500 counts per km**.

### Fuel used: 0x01400048 b1
8-bit counter that only moves forward (routine 0xA27F); update b6 bit3. The DIM uses it for instant consumption, average consumption and range. Counts per litre depend on the DIM configuration (the library default is 1000; calibrate it).

### Saving (important)
Averages and trips live in RAM. When the key position (0x00403FFC b0 bits 0-2) goes from 6/7 (on) to less than 6, the DIM starts a countdown of 55 steps of about 2 s each (RAM 0x032A, routine 0x1BAB), then writes 56 bytes from RAM 0x0267 to its EEPROM (0x8D8E / 0x8E13). **If power is cut with the key on, or before the ~110 s countdown ends, the old values come back at the next power-up.** The library sends the key-off position and keeps the DIM powered for 130 s before cutting the relay.

A diagnostic command (0x000FFFFE `FF 86 00 00 00 00 00 00`) forces the same save and then stops in a loop (`bra *` at 0x4C19) so the watchdog resets the DIM: needles and display go off for about a second. The library can send it every 60 s with `enableDiagSave(true)` (off by default; SimHub field 28 / app switch "SAVING"). It wears the EEPROM: the firmware rotates the save over 5 blocks.

### Key position: 0x00403FFC b0 bits 0-2
4 = position 0, 5 = I, 6 = II, 7 = start. Accepted only when b4 bits 5-6 = 1 or 3; update b0 bit3.

## 11. Odometer policy of this project
The library can **only add** distance, from the speed you give it, and only when you enable it. It never sends anything that lowers the odometer. Rolling back an odometer is illegal in most countries, and nothing in this repository supports it.

## 12. Firmware map (64 KB image)

| Address | What |
|---|---|
| 0x38C7 | CAN frame table (26 bytes per frame) |
| 0x3100-0x3480 | Signal descriptors: `[type][shift][maskidx][mode][ptr16][updmask][updptr16]` |
| 0x17AF | Mask table `FF 7F 3F 1F 0F 07 03 01` (applied **before** the shift) |
| 0xD555 / 0xD669 | Signal read routines (8-bit / 16-bit) |
| 0x14A2 | Update-flag table |
| 0x200C | 78 message texts × 32 bytes |
| 0x12B8 | Message condition function pointers |
| 0x29EE | Message attribute records (6 bytes) |
| 0x1178 | Trip-computer state machine |
| 0x3B41 / 0x721D | Gear glyph table / routine |
| 0x4557 | Lamp output (0 off, 1 on, 2 flashing) |
| 0x90F0 (table 0x1432) | CEM service-code handler (keepalive) |
| 0x9E19 | Text transport |
| 0xC7C9 / 0x47A1 | Gong / buzzer |

## 13. The 2001 DIM (V70 2001 firmware, `DIM_P2_2001`)

From the firmware `V70-2001-DIM.bin` (60 KB, **68HC12**, image starts at 0x1000, reset vector 0xF200). Same signal format as the 1999 DIM (descriptors, rolling counter, update bits); mostly the IDs change. **Not bench-tested** except the keepalive alternation.

| What | 1999 | 2001 |
|---|---|---|
| Keepalive (code 01) | 0x00613FFC, ID `00 03` | 0x00613FFC, ID `00 06` **alternating with `FF F9` on every frame** (state 0x0291; a repeated ID = instant fault, 0x69E1) |
| Key + speed | 0x00403FFC | 0x00513FFC (same layout; speed 11 bits b6-b7, b6 bits 4-5 = 2/3) |
| RPM | 0x01301008 b6-b7 | 0x01601008 b6-b7 (13 bits, update b6 bit5) |
| Coolant | 0x01301008 b1 | **0x01213408 b4** (update b0 bit3, b2 bits 6-7 = 1/3, max 210; routine 0x4DA4) |
| Fuel | 0x00C0000A b5 + b7 | **0x0101102A b6 + b7** (b4 = `0F` validity, update b2 bit3; routine 0x3EA5) |
| ABS/STC status, brake-failure message | 0x00203DF8 | 0x00313DF8 (message bits b6-b7 as in 1999; brake failure = b7 bit0) |
| ABS lamp, clock, fuel-used counter | 0x01400048 | 0x01800048 |
| Airbag | 0x0120200A | 0x0190000A |
| Lamps frame (brightness, blinkers, oil…) | 0x00701008 | 0x01213408 (b4 is coolant here) |
| Brake lamp | 0x01301008 b4 bit7 (0 = on) | 0x01601008 b4 bit7 (0 = on) |
| Gear display | 0x00701008 | 0x01601008 b1 low nibble (routine 0x5830, not mapped yet) |
| Text | 0x00300008 | 0x00400008 is an 8-byte block here (protocol not mapped yet) |

Messages are stored in Swedish on that unit (table around 0x1D58, condition functions at 0xBB58). RX frame table at 0x1A3F.

## 14. The 69294-580T DIM (`DIM_P2_580T`, experimental)

From a 580T firmware dump (HC12 DG128, paged flash, French texts). **Not bench-tested.**

- **Receive:** the DIM only looks at **ID >> 21** (the top byte of the 29-bit ID) to tell frames apart, and its acceptance filter needs **ID bit 3 = 1**. Any lower bits work.
- **Its own frames:** 0x00800009 (diagnostic answer), 0x01E01266 and 0x03A00002.

- **Needles (from the firmware's signal reads, not from equivalences):**

| Signal | Frame (ID >> 21) | Bytes | Update bit |
|---|---|---|---|
| Speed (11 bits) | 0x16 | b6 bits 0-2 + b7 | b6 bit3 |
| RPM (13 bits) | **0x11** | b6 bits 0-4 + b7 | b3 bit3 |
| Coolant | 0x11 | b4 (firmware caps at 210) | b0 bit3 |
| Outside temperature (10 bits) | 0x13 | b4 bits 0-1 + b5 | b4 bit2 |
| Clock (minutes, 11 bits) | 0x1E | b4 bits 0-2 + b5 | b4 bit3 |
| Odometer counter | 0x03 | b5 | b4 bit0 |
| Fuel-used counter | 0x1E | b1 | b6 bit3 |
| Fuel level | **0x00** | b2 = level, valid when b6 bits 1-2 = 3 (full = 140 with tank variant 2 = 70 l; 160 / 144 for variants 1 / 3) | none |
| Fuel level, 2nd sender (tank variant 4) | 0x00 | b1, valid when b5 bits 0-1 = 3 | b6 bit4 |
- **Equivalences with the 2001 DIM** (matched by update bits; the library uses `(ID>>21 << 21) | (2001 ID & 0x1FFFFF)`):

| ID >> 21 | Like (2001) | Library ID | Match |
|---|---|---|---|
| 0x16 | 0x00513FFC key + speed | 0x02D13FFC | 71 % |
| 0x13 | 0x01601008 RPM, brake | 0x02601008 | 58 % |
| 0x11 | 0x01213408 lamps + coolant | 0x02213408 | 67 % |
| 0x1E | 0x01800048 ABS lamp, clock | 0x03C00048 | 100 % |
| 0x1B | 0x0190000A airbag | 0x0370000A | 100 % |
| 0x03 | 0x00313DF8 ABS/STC | 0x00713DF8 | weak |
| 0x15 / 0x19 / 0x06 | 0x00C0200E / 0x0110300A / 0x01403028 | not sent | 100 / 100 / 57 % |

- **Keepalive:** service frame with ID >> 21 = **0x1A** (library: 0x03413FFC), byte 0 = 01, bytes 6-7 = config ID, alternating with its complement (same state machine as 2001). Expected **config ID = 0x0009** (`00 09` / `FF F6`): RAM 0x20A9, copied at start-up from ROM 0x4BBD (start-up copy of 0x137 bytes from 0x4B14 to 0x2000). 1999 = 0x0003, 2001 = 0x0006. If it still switches off, `examples/prueba_580t` tries other values. Service code 02 = time/date, as in 2001.
