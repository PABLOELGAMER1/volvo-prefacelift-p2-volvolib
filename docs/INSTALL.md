# Step-by-step installation (with pictures)

*[Versión en español](INSTALACION.es.md)*

This guide installs the project with SimHub on Windows, using the [release package](../../../releases). Pictures are from the author's setup (Windows in Spanish); the menus are in the same places in English.

## 1. Wiring

### DIM green connector

![DIM green connector: 12 V, GND, CAN-L, CAN-H](images/install/01-dim-pinout.jpg)

| DIM pin | Goes to |
|---|---|
| **1** (+12 V) | Relay **NO** terminal |
| **14** (GND) | 0 V of the 12 V supply **and** GND of the Arduino |
| **8** (CAN-H) | CAN-H of the CAN shield |
| **9** (CAN-L) | CAN-L of the CAN shield |

### Relay module (1 channel, 5 V)

| Relay pin | Goes to | What for |
|---|---|---|
| **VCC** (+) | Arduino **5V** | Powers the relay coil |
| **GND** (−) | Arduino **GND** | Ground |
| **IN** (S, SIG) | Arduino **D7** | On/off signal |
| **COM** | **+12 V** of the supply | Power in |
| **NO** (normally open) | DIM **pin 1** | Power out to the DIM |
| **NC** | nothing | |

```
                 ARDUINO + CAN SHIELD
                 5V   GND   D7    CAN-H  CAN-L
                 │    │     │       │      │
  RELAY   VCC ───┘    │     │       │      └──────── pin 9  ┐
          GND ────────┤     │       └─────────────── pin 8  │
          IN  ──────────────┘                                │ DIM
          COM ─────────── +12 V supply                       │ green
          NO  ─────────────────────────────────────── pin 1  │ connector
                 0 V supply ────┬─────────────────── pin 14 ┘
                                └──── Arduino GND
```

- Use **NO**, so the DIM stays off whenever the Arduino is not switching it on (booting, uploading, USB unplugged).
- The 12 V supply ground and the Arduino ground **must** be connected, or CAN will not work reliably.
- The CAN shield plugs on top of the Arduino and passes the pins through, so 5V / GND / D7 can be taken from the shield.
- Many cheap relay modules switch on with **LOW** instead of HIGH. If the DIM is on when it should be off, change `VolvoDIM VolvoDIM(10, 7);` to `VolvoDIM VolvoDIM(10, 7, false);` in `SHCustomProtocol.h`.
- If your relay module has a **JD-VCC / VCC** jumper, leave it fitted.

## 2. Generate the SimHub sketch

**2.1** In SimHub go to **Arduino → My hardware → Open arduino setup tool**.

![Open arduino setup tool](images/install/02-simhub-setup-tool.png)

**2.2** Set **Board = Arduino UNO**. Switch the **I2C LCD** module **ON**, LCD size **16x2**, and pick the I2C library (**PCF8574AT** or **PCF8574T**).

![Sketch setup: board, I2C LCD on, 16x2, library](images/install/03-sketch-setup.png)

**2.3** **File → Open in Arduino IDE**. SimHub writes the sketch and opens its own Arduino IDE.

![Open in Arduino IDE](images/install/04-open-in-arduino-ide.png)

The sketch folder is `C:\Program Files (x86)\SimHub\_Addons\Arduino\DisplayClientV2`:

![DisplayClientV2 folder](images/install/05-sketch-folder.png)

## 3. Copy the project files into the sketch

**3.1** Download the zip from the repository's **Releases** and **extract** it.

![GitHub release](images/install/06-github-release.png)

![Extract the zip](images/install/07-extract-zip.png)

**3.2** Open `simhub\sketch` in the extracted folder and **copy** the 4 files.

![Copy the 4 files](images/install/08-copy-sketch-files.png)

**3.3** **Paste** them into `DisplayClientV2` and choose **Replace the files in the destination**.

![Paste](images/install/09-paste-sketch-files.png)

![Replace](images/install/10-replace-files.png)

If you have **no real I2C LCD** connected, open `SHI2CLcd_PCF8574AT.h` (or the `T` one, whichever you chose) and uncomment `#define VOLVO_SIN_LCD`.

## 4. Install the libraries and upload

**4.1** In the Arduino IDE: **Sketch → Include Library → Add .ZIP Library…**

![Add .ZIP library](images/install/11-add-zip-library.png)

**4.2** From the release's `arduino` folder pick **`Seeed_Arduino_CAN.zip` first**. Then repeat 4.1 and pick **`VolvoDIM1999.zip`**.

![Pick the zip libraries](images/install/12-select-zip-libraries.png)

**4.3** Choose your **cluster model**. Open the `SHCustomProtocol.h` tab and find `#define VOLVO_MODELO`. Read the **YZK P/No** on the white label on top of the DIM and set the matching model from the table in the README (*Supported clusters*):
- `69294-150` → `#define VOLVO_MODELO DIM_P2_1999` (default)
- `69294-570T` → `#define VOLVO_MODELO DIM_P2_2001` (not tested yet)
- `69294-580T` → `#define VOLVO_MODELO DIM_P2_580T` (experimental, not tested yet)

![Select the cluster model](images/install/12b-select-cluster-model.png)

**4.4** **Tools → Board: Arduino/Genuino Uno**, and **Tools → Port**: your Arduino's COM port.

![Board and port](images/install/13-board-and-port.png)

**4.5** **Close SimHub completely** (also from the tray icon), then press **Upload** (→).

![Upload](images/install/14-upload.png)

If it fails with "verification error" or "access denied", SimHub or the serial monitor still has the port open.

## 5. Configure SimHub

**5.1** Close the Arduino IDE and the setup tool. Open SimHub, go to **Arduino → My hardware**, choose **Single arduino**, and in the device settings click **EDIT** next to **Custom protocol**.

![Custom protocol EDIT](images/install/15-custom-protocol-edit.png)

**5.2** Open `simhub\Ncalc.txt` from the release, copy **all** of it…

![Ncalc.txt](images/install/16-ncalc-file.png)

**5.3** …and paste it in **Computed value → NCalc Formula**. The *Raw result* line below should show a list of numbers separated by commas. Press **Ok**, then **Apply changes**.

![Paste the formula](images/install/17-paste-formula.png)

**5.4** In the **Screens** tab, design the text like for a 16x2 LCD; the first two lines appear on the DIM.

## 6. Optional

- **Control app:** `simhub\app\control_dim.pyw` (Python 3), or run `crear_exe.bat` once to build `control_dim.exe`.
- **Stream Deck:** double-click `simhub\streamdeck\VolvoDIM-P2.streamDeckPlugin` and drag the **Volvo P2 DIM** actions onto keys.
- **Needle calibration:** example `calibracion` of the library.

See the [main README](../README.md) for what each part does.
