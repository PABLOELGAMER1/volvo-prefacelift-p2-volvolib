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
| Airbag lamp | (b7 bit7 is the seatbelt lamp here) | 0x0190000A **b7 bit7** (bench-tested on a 570T; `enableAirbag()`) |
| Seatbelt lamp | 0x0120200A b7 bit7 | **not found yet** (`examples/buscar_testigo_2001` searches it) |
| Battery lamp | 0x01301008 b3 bit1 | same bit: on a 570T it gives the "low voltage" message with the triangle |
| Lamps frame (brightness, blinkers, oil…) | 0x00701008 | 0x01213408 (b4 is coolant here) |
| Brake lamp | 0x01301008 b4 bit7 (0 = on) | 0x01601008 b4 bit7 (0 = on) |
| Gear display | 0x00701008 | **0x01601008 b1** (routine 0x5805, glyphs 0xBAFC, **firmware, not bench-tested**). Enable once with 0x00613FFC `10 00 00 00 00 00 00 02` (saved to EEPROM 0x0CC1 on this DIM). Automatic (0x01213408 b6 bit1 = 0): b1 bits 0-3 = 0 blank, 1 P, 2 R, 3 N, 4 D, 5 4, 6 3, 7 2, 8 1, 9 L, with 0x01601008 b2 bits 1-2 = 3; 0x01213408 b6 bit3 = W. Manual (b6 bit1 = 1): b1 bits 4-6 = 1-5. Update bits 0x01213408 b6 bits 2 and 4 |
| Text | 0x00300008 | **0x00400008**, same 5-frame transport (routine 0x5E48, buffer RAM 0x0242; a 00 char ends it; byte-0 type C0 is a cursor frame, do not send). Window: 0x00C0200E b7 = 05 / 04 as on the 1999 DIM. **Firmware, not bench-tested** |
| Remote control battery | 0x00403FFC b1 bit5 | **0x00A1100A b2 bit2** (update b2 bit3) |
| Reduced guard | 0x0050000A | **0x01403028 b3 bit2** (update b3 bit3): 1 reduced, 0 full protection, shown on change |
| Parking brake | pin 6 | input pin PORTB bit4; the library forces its LED (0x0020) with the diagnostic output control |
| Seatbelt | 0x0120200A b7 bit7 (lamp) | **no lamp**: 0x00313DF8 b4 bit6 (update b4 bit7) only drives the seatbelt reminder chime |
| Trip computer buttons | 0x00203DF8 b1 / b4 bit5 / b6 bit7 | **0x0110300A** (routine 0x483A): b7 bits 1-5 thumbwheel position + bit0 direction (update b7 bit6), same encoder as 1999; b4 bit5 READ (on release); b4 bit6 RESET: released after 3-16 counts = short, 50 counts = long (zeroes the average on the average-speed / average-consumption screens). **Firmware, not bench-tested** |
| High beam | 0x00701008 b4 bit4 | **0x01213408 b2 bit2** (update b2 bit3): MCU pin PORTB1, the only lamp output outside the LED driver (the 1999 high beam is not in the LED word either). **Firmware, not bench-tested** |

Messages are stored in Swedish on that unit (table around 0x1D58, condition functions at 0xBB58). RX frame table at 0x1A3F.

**Outside temperature unit (°C / °F).** It is not a CAN signal: it is setting 0x0A in the DIM's EEPROM (0x0CC8, copied at start-up to RAM 0x03F7 together with 0x0CB0-0x0CD1 → 0x03DF). 1 = °F (routine 0x5440: quarter-degrees × 9 / 20 + 32; symbol at 0x5515), any other value = °C; factory default 2 (ROM 0xBB3C). It can be written by diagnosis, without security access: `0x000FFFFE  CC 51 B8 0A 02` (Celsius) or `… 01` (Fahrenheit). Byte 0 = 0xC8 + bytes that follow, 0x51 = DIM, B8 = write local parameter (table 0xBD0B; parameters 09/0A/0B/10 reject 0, maximum in ROM 0xBC75 = 2). The DIM answers on **0x00800009** (byte 2 = F8 accepted, 7F = rejected). **Works on a 570T (bench-tested).** Library: `writeTempUnit(true)`, example `temp_celsius_2001`. Write it once: every request is an EEPROM write.

**Warning-lamp LED word (2001 DIM).** The DIM sends a 16-bit LED word (RAM 0x0087-0x0088, command byte 0x82, same LED driver as the 1999 DIM) to its LED drivers. Bench-tested on a 570T by forcing each bit with the diagnostic output control `0x000FFFFE  CE 51 B0 09|0A 01 mask value` (09 = high byte, 0A = low byte; `CC 51 B0 09|0A 00` gives control back; repeat every ~300 ms or the DIM takes control back by itself; RAM only): 0x0004 oil pressure, 0x0008 battery, 0x0020 parking brake (in the firmware it follows MCU pin PORTB bit4), 0x0040 low fuel, 0x0080 brake failure, 0x0100 trailer turn signal, 0x0200 rear fog, 0x0400 ABS, 0x0800 traction (TCS), 0x1000 service, 0x2000 SRS, 0x4000 red triangle, 0x8000 orange triangle. 0x0001, 0x0002 and 0x0010 not reported yet. **No seatbelt lamp among the 16 LEDs.** The only other lamp output is MCU pin PORTB bit1, switched by 0x01213408 b2 bit2 (update b2 bit3). Example: `mapa_leds_2001`.

### Display messages of the 2001 DIM (what triggers them)

From the V70 2001 firmware (Swedish texts at 0x23CA, 32 bytes each; condition functions in the table at 0xBB68, function *i* belongs to text *i + 1* and returns 0 = show). **Not bench-tested.** "upd." is the descriptor's update bit: without it the DIM ignores the new value.

| Frame | Bits | Value | Message (translated from Swedish) |
|---|---|---|---|
| 0x01213408 | b7 (upd. b6 bit0) | bit0 | Drive slowly, service urgent |
| | | bit1 | Engine service required |
| | | bit2 | Emissions, service required |
| | | bit3 | Engine system, check at next service |
| | | bit4 | Engine system, service required |
| | | bit5 | Reduced performance |
| | | bit6 | Fuel cap open / loose |
| | | bit7 | Engine system, service urgent |
| 0x01213408 | b1 bits 0-3 (no upd.) | 1 / 2 | Transmission: service urgent / service required |
| | | 3 | Gear selector, reduced function |
| | | 4 | Transmission oil temperature high |
| | | 5 | Change transmission oil at next service |
| 0x01213408 | b2 bit4 (upd. b2 bit5) | 1 | No oil pressure: moving "stop immediately", stopped "stop engine". Only above 500 rpm and a few seconds after key-on |
| 0x01213408 | b4 (engine temperature, upd. b0 bit3) | ≥ 189 (≥ 178 in variant 2) | High engine temperature: moving "stop immediately", stopped "stop engine" |
| 0x01213408 | b1 bit7 (upd. b0 bit1) | on change | Valet lock on / off |
| 0x01601008 | b0 bits 0-2 (upd. b0 bit3) | 1 / 2 | Bulb failure: left / right turn signal |
| | | 3 / 4 | Bulb failure: low beam / position light |
| | | 5 / 6 | Bulb failure: several bulbs / rear fog light |
| | | 7 | Check brake lights |
| 0x01601008 | b3 bits 1-2 (upd. b3 bit3) | 1 | Low battery voltage |
| | | 2 | Charging too high, stop safely |
| | | 3 | Electrical system, service required |
| 0x01601008 | b6 bit6 (upd. b6 bit7) | 1 | Low coolant level: moving "stop", stopped "stop engine" / "check level" |
| 0x01601008 | b2 bit6 (upd. b2 bit7) | 1 | Diesel preheating |
| 0x01601008 | b3 bit7 (upd. b2 bit0) | 1 | Fill washer fluid |
| 0x01601008 | b4 bit5 (upd. b4 bit6) | 1 | Power steering, service required |
| 0x01601008 | frame missing ~100 cycles | — | Brake failure, stop immediately |
| 0x00313DF8 | b7 (upd. b6 bit3) | bit0 | Brake failure, service urgent |
| | | bit6 | ABS, service required |
| | | bit7 | DSTC, service required |
| | | bit4 on change | DSTC on (0) / off (1) |
| | | bit5 on change | STC on (0) / off (1) |
| 0x00313DF8 | b6 (upd. b6 bit3) | bit0 | STC, service required |
| | | bit1 | DSTC off, reduced speed |
| | | bit2 | STC off, reduced speed |
| 0x00313DF8 | b6 bit7 (upd. b1 bit3) | on change | Child lock on (1) / off (0) |
| 0x00513FFC | b5 (upd. b5 bit6) | bit0 / bit1 | Driver / passenger door open |
| | | bit2 / bit3 | Left / right rear door open |
| | | bit4 | Trunk (sedan) or tailgate (wagon) open, depending on configuration (RAM 0x03E0) |
| 0x00513FFC | b2 bits 0-1 (no upd.) | 1-3 | "FACTORY MODE SERVICE REQUIRED" (2 also saves the trip data) |
| 0x0190000A | b7 (upd. b5 bit2) | bits 0-4 = 1 or 2 | SRS airbag, service urgent |
| | | bit7 (bits 5-6 = 0) | "SRS AIRBAG", only if the configuration has no separate lamp |
| 0x0190000A | frame missing ~100 cycles | — | SRS airbag, service urgent |
| 0x01403028 | b4 bits 5-7 (upd. b3 bit7) | 1 | Immobiliser, service required |
| | | 2 | Electric immobiliser, see manual |
| | | 4 | Start blocked, try again |
| 0x01403028 | b3 bit2 (upd. b3 bit3) | on change | Alarm: reduced (1) / full (0) protection |
| 0x0071002C | b2 bits 0-1 (upd. b2 bit2) | ≠ 0 / 0 | Alarm triggered, check car / Alarm system, service required (depends on an internal state) |
| 0x00A1100A | b2 bit2 (upd. b2 bit3) | 1 | Remote control, replace battery |
| 0x00C0200E | b5 bits 3-4 (upd. b5 bit5) | 1 / 2 / 3 | ON CALL: service required / out of order / expires soon (only with that configuration) |
| 0x0101102A | b2 bit0 (upd. b0 bit1) | 1 | Rear 12 V socket in use (with that configuration, at key-off) |
| 0x01800048 | b6 bits 6-7 (no upd.) | 1 / 2 / 3 | Fuel-fired / electric heater / ventilation on or timer set (depends on b4 bit4 and internal states) |
| 0x01800048 | b4 bits 5-6 (upd. b4 bit7) | on change | Heater stopped: low battery / low fuel |

**Not CAN:** "Brake failure, service urgent" comes from MCU pin PTB3 (RAM 0x0801 bit3), probably the brake-fluid level switch. "Max engine speed, lower rpm" comes from the rpm (above 6800, or 5200 in one variant, for a while). CNG/LPG and ON CALL depend on the configuration. "Skid warning" and "No oil pressure, check level" are never shown by this firmware, and neither is "Doors open" (it reads the update bit).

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
