# VolvoDIM1999

Arduino library for the **Volvo P2 DIM from 1999 (green connector)**. It is an adaptation of [VolvoDIMLib](https://github.com/FlybrickS60R/VolvoDIMLib) to the IDs and signals found in this DIM's firmware. The class and most function names are the same, so existing sketches only need the `#include` changed.

*Librería de Arduino para el DIM Volvo P2 de 1999 (conector verde). Adaptación de VolvoDIMLib a los IDs y señales del firmware de este cuadro. Los comentarios del código están en español.*

Requires **Seeed Arduino CAN** (`mcp2515_can.h`). License: GPL-3.0. Install and usage: see the [main README](../README.md). CAN details: [docs/CAN_FRAMES.md](../docs/CAN_FRAMES.md).

```cpp
#include <VolvoDIM1999.h>
VolvoDIM dim(10, 7);        // CS of the shield v1.2, relay on D7 (HIGH = on), 1999 DIM
// VolvoDIM dim(10, 7, true, DIM_P2_2001);   // 2001 DIM (V70 2001), untested
void setup() { dim.init(); }
void loop()  { dim.simulate(); }   // always, as often as possible
```

### Cluster models

| Model | Constructor | Status |
|---|---|---|
| P2 1999, green connector | `VolvoDIM dim(10, 7)` (default) | Bench-tested, everything below |
| P2 2001 (V70 2001 firmware) | `VolvoDIM dim(10, 7, true, DIM_P2_2001)` | From the firmware, **not tested**. Keepalive, needles, clock, outside temperature, ABS/SRS/brake and most lamps. **Not yet:** gear display, custom text, trip-computer buttons, high beam. Test sketch: `examples/prueba_2001` |

| Function | Units / notes |
|---|---|
| `init()`, `simulate()` | start; call `simulate()` in every `loop()` |
| `setIgnition(bool)` | `false` = key off, waits for the DIM to save (~2 min), then cuts the relay. `true` = on |
| `setShutdownDelay(ms)` | wait before cutting the relay (default 130000; 0 = cut at once, nothing is saved) |
| `setSpeed(kmh)`, `setRpm(rpm)` | no software limit; the DIM itself clamps speed at about 260-280 km/h |
| `setCoolantTemp(0-100)`, `setGasLevel(0-100)` | 50 = centre; %. Not sent after waking until you set them |
| `setTimeHM(h, m)`, `setOutdoorTemp(°C)` | clock, outside temperature |
| `setGearPosText("P"/"R"/"N"/"D"/"W"/"1".."5")` | gear display |
| `setCustomText(txt)`, `clearCustomText()` | 32 characters (2 × 16) |
| `setTotalBrightness(0-255)` | |
| `setBlinker(r, l, hazard)`, `setBlinkerDirect(l, r)` | the library blinks / follows the game exactly |
| `enableHighBeam`, `enableFog`, `enableOil`, `enableBattery`, `enableBrake`, `enableCruise`, `enableSeatbelt`, `enableRedTriangle`, `enableOrangeTriangle`, `enableOrangeTriangleSolid`, `enableTrailer`, `washerFluid` | 0/1 |
| `enableAbs(m)`, `enableTraction(m)` | 0 off, 1 flashing, 2 steady |
| `setDimMessages(bits)` | original DIM messages, `VolvoDIM::AV_*` constants |
| `tripButton()`, `tripButtonBack()` | next / previous trip-computer screen |
| `tripReset(true)` | long RESET: zeroes the average on screen |
| `readButton()` | READ button |
| `enableMilageTracking(1)`, `setOdometerPulsesPerKm(500)` | odometer and trips count up from the speed. **Never down** |
| `addFuelUsed(litres)`, `setFuelCountsPerLiter(1000)` | consumption and range on the trip computer |
| `setSpeedRaw`, `setRpmRaw`, `saveCalibration`, `loadCalibration`, `clearCalibration` | needle calibration (example `calibracion`) |
