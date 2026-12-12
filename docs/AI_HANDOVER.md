# AI handover

The project was built together with an AI assistant (Claude); this file is for an AI assistant or a developer who picks up this project with no prior context. Read it before changing anything.

## 1. What the project is

A Volvo S80 P2 instrument cluster (DIM, **1999, green connector**) runs on a desk as a sim-racing dashboard. An Arduino Uno with a Seeed CAN-BUS Shield v1.2 (MCP2515, CS D10, 16 MHz) talks CAN to the DIM: pins 8 (H) and 9 (L), +12 V on pin 1 through a relay on D7 (HIGH = on), ground on pin 14. In daily use, SimHub on a Windows PC feeds the Arduino over USB serial (custom protocol). An older path runs BeamNG on a Mac through a Python UDP bridge.

All signals were found by **disassembling the DIM firmware** (68HC08, capstone `CS_MODE_M680X_6808`) and then confirmed on the bench by the owner, step by step.

## 2. Owner preferences and hard rules (respect these)

- Communication in **Spain Spanish**. Code comments are in Spanish. Repository docs are in English and Spanish.
- In guided bench diagnostics, give **one step per reply** and wait for the result.
- **Never** implement odometer rollback or reduction. The odometer may only count up from speed, and only when enabled (`enableMilageTracking`).
- **No diagnostic mode** (0x000FFFFE) by default. The only exception is the optional `enableDiagSave()` switch (off by default, 1999 DIM only): it sends `FF 86` every 60 s, which saves averages/trips and resets the DIM through its watchdog (checked in the emulator: the save routine 0x8D8E runs, then `bra *` at 0x4C19 and a watchdog reset; the library re-sends the wake frame 400 ms later). It wears the EEPROM (the firmware rotates 5 blocks). SimHub field 28, app switch "GUARDADO", `guardado_on/off.bat`.
- **No chimes.** Never set 0x00403FFC b3 bits 0-1 = 0 together with its update bit (continuous gong).
- The owner does not want to buy a CEM or other parts, or to desolder anything.
- Verify claims against the firmware before stating them. The owner explicitly asks for that and will push back on guesses.

## 3. Current state (Dec 2026)

**Working on the bench:**
- Speed, RPM, coolant and fuel needles, with a calibration table in EEPROM.
- Gear display, clock, outside temperature, custom text (SimHub Screens mirrored), and all lamps listed in `CAN_FRAMES.md` §7.
- Brightness.
- Trip computer:
  - wheel encoder;
  - long RESET zeroes the average (about 5 s);
  - instant consumption and range from the fuel counter;
  - average speed, correct after calibration: 201 km/h at 200;
  - averages are saved after about 2 min of key-off.
- Odometer counting at **500 counts/km**.
- SimHub pipeline with 28 positional CSV fields (see `simhub/sketch/SHCustomProtocol.h`). Control app `control_dim.pyw` and `.bat` scripts write `C:\SimHubTemp\*.txt`, and `simhub/Ncalc.txt` reads them with `readtextfile()`.

**Written but not yet confirmed on the bench (check first if something misbehaves):**
- Original DIM messages via `setDimMessages()`: doors, stop/restart, check coolant, low battery, engine urgent, transmission, brake failure, fuel cap. The battery lamp together with low battery probably changes the text to "electrical system service".
- Steady orange triangle now uses 0x00701008 b1 bits 4-5 = 3 (lamp only, from firmware routine 0xC923). The old bit 0x01301008 b3 bit7 turned out to be the "fill washer fluid" message (seen on the bench when the engine stalled); it is now `washerFluid()`.
- `VOLVO_CUENTAS_LITRO` (fuel counts per litre) is still the 1000 guess; average consumption needs calibrating against the game.
- After power-up, coolant and fuel are held until the first real value arrives: the coolant update bit is cleared, and the fuel frame is not sent. The owner reported the coolant needle still moving with the first attempt (value 130); the second attempt (clearing the update bit) is untested. Without the fuel frame, the DIM might eventually raise a low-fuel lamp or warning.
- With SimHub, the trip counter did not rise with an old formula and sketch pair. It does rise with `examples/prueba_km`. Re-test with the current matching pair.
- `control_dim.pyw` (window and the command-line mode for Stream Deck, e.g. `pythonw control_dim.pyw siguiente`) was tested headless on Linux only, not on Windows yet.
- The lambda LED: no firmware code drives it as far as was found, but the owner is not fully sure it is impossible.

**Known impossible over CAN:** the lambda, check-engine and service LEDs (the MCU never drives them) and the parking brake lamp (hard-wired to pin 6).

## 4. Key technical facts (details in `CAN_FRAMES.md`)

- 125 kbit/s, 29-bit IDs.
- Every status frame needs a **rolling counter** in b0 bits 7-6 and the signal's **update bit**.
- Keepalive: 0x00613FFC `01 … 00 03` every 100 ms. Gear display enable: `10 … 00 02` every second.
- Signal descriptors: `[type][shift][maskidx][mode][ptr16][updmask][updptr16]`. The mask (table 0x17AF) is applied **before** the shift. Value = `(byte & mask) >> shift`.
- To find what drives a message:
  1. Look up its condition function (pointer table 0x12B8, index = message number).
  2. See which RAM variable that function reads.
  3. Find the `sta` that writes that variable.
  4. In that code, find the descriptor loaded with `ldhx #addr` before `jsr $D555` / `$D669`.
- Trip-computer buttons are counters and encoders, not plain bits. The wheel is a 5-bit position; RESET is a held-count button. Any "press" needs the right timing (the trip task runs roughly every 100 ms).
- The DIM saves averages and trips only after key-off plus about 110 s. The library delays the relay cut by 130 s.
- Text: 5 frames on 0x00300008, about 20 ms apart. The window is 0x00C0200E. 0x00C0000A is the **fuel** frame.

## 5. Files

| Path | Role |
|---|---|
| `VolvoDIM1999/src/VolvoDIM1999.{h,cpp}` | The library. The 7 status frames are `_f[7][8]`, starting from `INI[][]`; `simulate()` sends them every 50 ms |
| `simhub/sketch/SHCustomProtocol.h` | Parses the SimHub CSV line and maps it to the library. Field order must match `Ncalc.txt` |
| `simhub/sketch/SHI2CLcd_*.h`, `VolvoLCDBuffer.h` | Modified SimHub LCD classes that mirror Screens text into a buffer the DIM displays |
| `simhub/Ncalc.txt` | SimHub NCalc formula, game-aware (BeamNG / AC / ETS2) |
| `simhub/app/control_dim.pyw` | Tkinter control app (writes the `C:\SimHubTemp` files) |
| `beamng/puente_beamng.py` + `examples/beamng` | OutGauge UDP bridge (Mac) and its serial protocol, with a checksum |
| `tools/firmware` | `Volvo_29f010_compactado_64k.bin` (the 64 KB CPU image of this DIM), `compactar.py` (128 KB → 64 KB, checks reset vector 0xF01B) and `d68.py` (disassembler) |
| `docs/firmware-notes/` | Raw chronological notes. Some early entries are wrong and were corrected later; `CAN_FRAMES.md` is authoritative |

## 6. Gotchas learned the hard way

- SimHub must be fully closed to upload, otherwise you get "verification error" or "access denied" on the COM port.
- Regenerating the sketch in SimHub's setup tool overwrites the modified files.
- In *Multiple arduinos* mode, Screens content goes to module N. The DIM Arduino must be the module that holds the screen.
- SimHub's portable IDE needs **Seeed Arduino CAN** installed in its own `portable\sketchbook\libraries`.
- A Windows `.bat` must write files without a newline (`<nul set /p "=1" > file`), because the text is inserted raw into the CSV line.
- NCalc `format()` uses the PC's locale (decimal comma in Spain), so send integers, for example fuel in millilitres.
- A loose stepper spring or touching coil wires once made the speed needle drop at around 100 km/h. That was hardware, not CAN.
- The ABS and traction lamps were swapped in the early notes. The correct mapping is in `CAN_FRAMES.md`.

## 6b. Second cluster profile: DIM_P2_2001
The 2001 P2 DIM (YZK 69294-570T, V70 firmware, 68HC12) was mapped by analogy with the 1999 one: same descriptor format, different IDs (see CAN_FRAMES.md §13). The library takes a 4th constructor argument `DIM_P2_2001`: per-model ID and "all OK" tables, keepalive config ID 0x0006 alternating with 0xFFF9 (a repeated ID makes it fault at once), coolant in 0x01213408 b4, fuel in 0x0101102A b6+b7. Gear display, text, trip-computer buttons and high beam are disabled for that model until mapped. Not bench-tested. Test sketch: `examples/prueba_2001`.

## 6c. Third profile: DIM_P2_580T (experimental)
Firmware of a 69294-580T (MC9S12/HC12 DG128, paged: pages 0/1/2 at 0x8000, fixed 0x4000 and 0xC000; French texts; EEPROM at 0x0800). Same family as a 69294-630T dump (S60 2002) that shares most code. See CAN_FRAMES.md §14. RX frames are told apart only by ID >> 21 (lookup table at 0x4790, records at 0x48E3, 14 bytes) and the acceptance filter needs ID bit 3 = 1. Signal layouts match the 2001 DIM by update bits, so the profile reuses the 2001 tables with IDs = (key << 21) | (2001 ID & 0x1FFFFF). Keepalive = service frame with key 0x1A, code 01 (switch at page 1 0xB787, handler 0xB7C0, state 0x2528); the expected config ID is RAM 0x20A9 = **0x0009**, initialised at start-up from ROM 0x4BBD (init struct at 0x4140 copies 0x137 bytes from 0x4B14 to 0x2000); `setConfigId()` overrides it and `examples/prueba_580t` can hunt other values. 16-bit signal descriptors were not located; speed/RPM/fuel assume the 2001 byte positions. Not bench-tested.

## 7. Ideas not done yet
- A SimHub C# plugin, so the `C:\SimHubTemp` files are not needed.
- A cruise-control state for BeamNG through a Lua mod.
- A wheel or keyboard button mapped to the trip-computer screen and RESET.
- A low-fuel / range sanity check once `VOLVO_CUENTAS_LITRO` is calibrated.
