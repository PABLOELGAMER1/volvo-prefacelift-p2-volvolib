# Thanks so much to Jiwe for helping me

# Volvo P2 DIM on the bench: CAN control for sim racing (YZK P/No 69294-150, 69294-570T and 69294-580T)

*[Versión en español](README.es.md)*
> **Made with AI.** The firmware reverse engineering, the code and this documentation were produced with an AI assistant (Claude, by Anthropic). The owner tested everything on the bench, step by step. Items not yet confirmed on the bench are marked as such in the docs.
This project drives a **Volvo S80 P2 instrument cluster (DIM) from 1999, green connector** from an Arduino over CAN. You can use it as a working dashboard for BeamNG.drive, Assetto Corsa, Euro Truck Simulator 2 and any other game SimHub supports.

Every signal was found by disassembling the DIM's own firmware and checking it on the bench. Nothing needs a CEM, a car or diagnostic mode.

**What works:**
- **Needles:** speed, RPM, coolant temperature and fuel, with per-unit calibration.
- **Displays:** gear (P R N D W 1-5), clock, outside temperature and two lines of custom text, mirrored from SimHub *Screens*.
- **Lamps:** turn signals and hazards, high beam, fog, oil, battery, brake, ABS, traction, cruise, seatbelt, red and orange triangles, trailer, and brightness.
- **Original DIM messages**, in the cluster's own language: doors open, stop and restart, check coolant, brake failure, and others.
- **Trip computer:** screen change, RESET of the averages, instant and average consumption, range, average speed.
- **Odometer and trips:** they count the km you drive in the game. They can only go up and are off by default.
- **Clean shutdown:** the DIM saves its averages and trips before the power is cut.
- **Control app:** a small Windows app (Python) to switch screens and set brightness, the odometer, shutdown, real outside temperature and message tests.

## Supported clusters

The model is on the **white label on top of the DIM**: `YZK P/No 69294-xxx`. Only the number after the `-` matters; a cluster with a different number may use other IDs.

| YZK P/No | VCC P/No | Library profile | Status |
|---|---|---|---|
| **69294-150** | 9472449 | `VolvoDIM dim(10, 7)` (default, `DIM_P2_1999`) | **Tested** on the bench |
| **69294-570T** | 9499668 | `VolvoDIM dim(10, 7, true, DIM_P2_2001)` | **Not tested** yet (from the firmware). Test sketch: `examples/prueba_2001` |
| **69294-580T** | 9499671 | `VolvoDIM dim(10, 7, true, DIM_P2_580T)` | **Experimental, not tested** (from its firmware, keepalive config ID 0x0009). Test sketch: `examples/prueba_580t` |

**Not supported yet, but feel free to try** (prefacelift P2 numbers found online; some may be facelift or XC90 units): -160, -440T, -450T, -460, -590T, -600T, -610T, -620T, -630T, -640T, -650T, -660T, -670T, -680T, -690T, -700T, -710T, -720T, -730T, -740T, -750T, -760T.
If you have one of these, a firmware dump or a bench test helps to add it.

The full CAN reference is in **[docs/CAN_FRAMES.md](docs/CAN_FRAMES.md)**. **Installing? Follow the [step-by-step guide with pictures](docs/INSTALL.md).** If you are an AI or a developer taking over the project, start with **[docs/AI_HANDOVER.md](docs/AI_HANDOVER.md)**.

---

## 1. Hardware

| Part | Notes |
|---|---|
| Volvo P2 DIM, 1999, **green connector** | Other years use other IDs and configuration codes (see the CAN reference) |
| Arduino Uno (ATmega328P) | Any Uno or clone. SimHub sees it on a COM port |
| Seeed CAN-BUS Shield **v1.2** (MCP2515, 16 MHz, CS on **D10**) | Other MCP2515 boards work if you change the CS pin and the crystal |
| Relay module on **D7** (HIGH = on) | Switches the DIM's +12 V, so the Arduino can turn it on and off |
| 12 V power supply (1 A is plenty) | |

### Wiring

```
DIM green connector         Arduino + CAN shield         12 V supply
pin 8  CAN-H  ------------- CAN-H
pin 9  CAN-L  ------------- CAN-L
pin 14 GND    ------------- GND ----------------------- 0 V
pin 1  +12 V  ---- relay NO/COM ----------------------- +12 V
                   relay IN  <- D7, VCC <- 5 V, GND <- GND
```

- The ground of the 12 V supply and the Arduino ground must be connected.
- Pin 6 is the parking brake lamp and is hard-wired: +12 V = lamp off. Leave it unconnected and the lamp stays on.
- The bus is low-speed CAN at 125 kbit/s. Keep the shield's 120 Ω termination jumper on, because the DIM is the only other node.

**Relay module pins:** VCC → Arduino 5V, GND → Arduino GND, IN → Arduino D7, COM → +12 V of the supply, NO → DIM pin 1, NC → nothing. Many cheap modules switch on with LOW: if yours does, use `VolvoDIM dim(10, 7, false);`.

**Step-by-step guide with pictures:** [docs/INSTALL.md](docs/INSTALL.md).

## 2. Repository layout

```
VolvoDIM1999/            Arduino library (copy it to your libraries folder)
  src/                   VolvoDIM1999.h / .cpp
  examples/basico        minimal sketch
  examples/calibracion   needle calibration (saved in the Arduino EEPROM)
  examples/beamng        serial protocol for the BeamNG bridge (Mac/Linux)
  examples/prueba_km     odometer / trip computer test without SimHub
simhub/
  sketch/                files that replace SimHub's own sketch files
  Ncalc.txt              the "Custom protocol" formula for SimHub
  app/control_dim.pyw    control app (Windows, Python 3)
  scripts/               the same controls as .bat files (older way)
beamng/puente_beamng.py  BeamNG OutGauge UDP -> Arduino bridge, without SimHub
tools/firmware           firmware image of this DIM and helpers to disassemble it
docs/                    CAN reference (EN/ES), AI handover, raw firmware notes
```

## 3. Install the library

1. Install the **Seeed Arduino CAN** library (it provides `mcp2515_can.h`), from the Library Manager or from https://github.com/Seeed-Studio/Seeed_Arduino_CAN.
2. Copy the **`VolvoDIM1999`** folder into your Arduino `libraries` folder, or zip it and use *Sketch → Include Library → Add .ZIP Library*.
3. Open *File → Examples → VolvoDIM1999 → basico* and upload it. The cluster should wake up, show 0:00 and keep running.

```cpp
#include <VolvoDIM1999.h>
VolvoDIM dim(10, 7);              // CS of the shield, relay pin

void setup() { dim.init(); }      // starts CAN, switches the relay on, wakes the DIM
void loop() {
  dim.simulate();                 // call as often as possible
  dim.setSpeed(120);              // km/h
  dim.setRpm(3000);
  dim.setCoolantTemp(50);         // 0-100, 50 = centre
  dim.setGasLevel(75);            // %
}
```

The main functions are listed in [`VolvoDIM1999/README.md`](VolvoDIM1999/README.md) and every function is documented in `VolvoDIM1999.h`.

### Needle calibration (optional, recommended)
Upload `examples/calibracion`. Follow the serial monitor at 115200 baud to set each mark of the speedometer and the rev counter. The table is saved in the Arduino EEPROM and loaded automatically by `init()`.

## 4. Use it with SimHub (Windows)

SimHub comes with its own portable Arduino IDE 1.6.13. Everything below uses that IDE.

1. **Install the libraries in SimHub's IDE.** Put *Seeed Arduino CAN* and the `VolvoDIM1999` folder in
   `C:\Program Files (x86)\SimHub\_Addons\Arduino\ArduinoIDE\arduino-1.6.13\portable\sketchbook\libraries\`.
2. **Create the sketch.** In SimHub go to *Arduino → My hardware → Open arduino setup tool*. Choose your board, enable **Custom protocol** and an **I2C LCD** (PCF8574T or PCF8574AT), and generate the sketch in the IDE.
3. **Replace four files** in the sketch folder (`...\_Addons\Arduino\DisplayClientV2\`) with the ones in [`simhub/sketch/`](simhub/sketch/): `SHCustomProtocol.h`, `SHI2CLcd_PCF8574AT.h`, `SHI2CLcd_PCF8574T.h` and `VolvoLCDBuffer.h`.
   - With no real LCD connected, uncomment `#define VOLVO_SIN_LCD` in the `SHI2CLcd_` file you use.
   - If you generate the sketch again with the setup tool, SimHub overwrites these files, so copy them again.
4. **Close SimHub completely** (also from the tray icon) and upload from the Arduino IDE. If SimHub is open, the upload fails with "verification error" or "access denied".
5. **Configure SimHub.**
   - *My hardware*: choose **Single arduino**, or make sure the DIM Arduino is module 1.
   - Device settings → *Custom protocol* → **EDIT**: paste the whole content of [`simhub/Ncalc.txt`](simhub/Ncalc.txt). The formula and the sketch must be from the same version, because the fields are positional.
   - *Screens*: design the text as for a 16×2 LCD. The first two lines appear on the DIM.
6. **Play.** The DIM switches on with the game's ignition. When the ignition goes off, it shows key-off, saves its averages and trips (about 2 min) and then the relay cuts the power.

### Control app
[`simhub/app/control_dim.pyw`](simhub/app/control_dim.pyw) needs Python 3 for Windows (from python.org, tkinter included). Double-click it. It writes small files in `C:\SimHubTemp`, which the formula reads. The folder is created automatically.

| Section | What it does |
|---|---|
| Cluster display | SimHub text / trip computer / trip computer + original DIM messages |
| Trip computer | Next screen, RESET (zeroes the average on screen) |
| Brightness | 0-255, or automatic (from the game) |
| Odometer | Add the km driven in the game (off by default; never subtracts) |
| Ignition / shutdown | *Save and power off*: key off, waits ~2 min so the DIM saves, then you can switch the PC off |
| Real outside temperature | From Open-Meteo for your latitude / longitude when the game gives none |
| DIM messages (test) | Show any original message, or run through all of them |

The `.bat` files in `simhub/scripts/` do the same things one by one.

### Stream Deck plugin
Double-click **[`simhub/streamdeck/VolvoDIM-P2.streamDeckPlugin`](simhub/streamdeck/)** and the Stream Deck app installs it. The actions appear under **Volvo P2 DIM** in the action list (in Spanish if the Stream Deck app is in Spanish). It needs Stream Deck 6.5 or later on Windows, and it does not need Python: it writes the `C:\SimHubTemp` files itself.

| Action | What the key does |
|---|---|
| Next screen | next trip-computer screen |
| Reset average | long RESET (zeroes the average on screen) |
| Brightness + / - / auto | brightness; the key shows the % or AUTO |
| Display mode | SimHub → trip computer → messages; the key shows the current one |
| Odometer | on/off; the key is lit while it counts |
| Save every 60 s | on/off (1999 DIM only, see the warning in the app) |
| Ignition | game ignition ↔ turned off by hand |

The keys follow changes made from the app or the `.bat` files within 1.5 s. The plugin source is in `simhub/streamdeck/plugin/` (`npm install`, then `npm run pack`).

### Shortcuts / hotkeys
The app also takes commands without opening its window, so any shortcut or hotkey can drive the DIM. The window, if open, picks up the change within 2 s.

```
pythonw "C:\path\to\simhub\app\control_dim.pyw" siguiente
```

| Command | Action |
|---|---|
| `siguiente` | next trip-computer screen |
| `reset` | long RESET (zeroes the average on screen) |
| `brillo+` / `brillo-` / `brillo 128` / `brillo auto` | brightness |
| `pantalla simhub` / `pantalla abordo` / `pantalla avisos` | cluster display mode |
| `km on` / `km off` | odometer counting |
| `guardado on` / `guardado off` | save every 60 s (1999 DIM only) |
| `apagar` / `juego` | ignition off (save and power off) / back to the game's ignition |

The `.bat` files in `simhub/scripts/` run these same commands.

### What each game provides
- **BeamNG.drive:** no cruise state and no doors (OutGauge has no such fields). The ignition is derived from the engine.
- **Assetto Corsa:** lights and gearbox damage come through CSP. There is no coolant temperature, so the needle stays in the centre.
- **ETS2:** blinkers, dashboard backlight, warnings, engine/transmission wear and air pressure.

## 5. BeamNG without SimHub (Mac/Linux)
Upload `examples/beamng`. In BeamNG enable *Options → Other → OutGauge*, with port 4444 and the IP of the computer running the bridge. Then:

```bash
pip3 install pyserial
python3 beamng/puente_beamng.py            # finds the Arduino by itself
```

## 6. Important behaviour
- **Saving before power-off.** The DIM keeps averages and trips in RAM and only writes them to EEPROM about 110 s after the key goes off. Cut the power earlier and the old values come back. The library handles this with a 130 s delay (`setShutdownDelay()`).
- **Odometer.** It only counts up, from the speed you send, and only with `enableMilageTracking(1)`. Calibration: 500 counts/km on the author's unit. Rolling an odometer back is illegal and is not supported.
- **No diagnostic mode** is used anywhere. The DIM is kept awake with the normal CEM keepalive.
- **Gong.** One field of frame 0x00403FFC starts a continuous gong. The library never sets it.
- **Not possible over CAN on this DIM:** the lambda (not fully sure), check-engine and service LEDs (the MCU never drives them) and the parking brake lamp (hard-wired to pin 6).

## 7. Credits and license
- The library is an adaptation of [VolvoDIMLib](https://github.com/FlybrickS60R/VolvoDIMLib) (Andrew J. Gabler, fork by Flybrick_S60R) and keeps its **GPL-3.0** license. The whole repository is GPL-3.0; see [LICENSE](LICENSE).
- The text transport idea comes from the *Volvo-P2-informer* project.
- The files in `simhub/sketch/` modify files from SimHub's Arduino sketch (© SimHub / Wotever) and are meant to be used with it.
- `tools/firmware/` contains the firmware image read from this DIM, for research and interoperability. Its copyright belongs to Volvo Cars; it is not covered by the GPL-3.0 license of this repository.
- This is a hobby project with no affiliation to Volvo Cars. Use it at your own risk.
