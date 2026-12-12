# Instalación paso a paso (con imágenes)

*[English version](INSTALL.md)*

Esta guía instala el proyecto con SimHub en Windows usando el [paquete del release](../../../releases). Las capturas son del equipo del autor.

## 1. Conexiones

### Conector verde del DIM

![Conector verde del DIM: 12 V, masa, CAN-L, CAN-H](images/install/01-dim-pinout.jpg)

| Pin del DIM | Va a |
|---|---|
| **1** (+12 V) | Borne **NO** del relé |
| **14** (masa) | 0 V de la fuente de 12 V **y** GND del Arduino |
| **8** (CAN-H) | CAN-H del shield CAN |
| **9** (CAN-L) | CAN-L del shield CAN |

### Módulo de relé (1 canal, 5 V)

| Pin del relé | Va a | Para qué |
|---|---|---|
| **VCC** (+) | **5V** del Arduino | Alimenta la bobina del relé |
| **GND** (−) | **GND** del Arduino | Masa |
| **IN** (S, SIG) | **D7** del Arduino | Señal de encendido / apagado |
| **COM** | **+12 V** de la fuente | Entrada de corriente |
| **NO** (normalmente abierto) | **Pin 1** del DIM | Salida de corriente al DIM |
| **NC** | nada | |

```
                 ARDUINO + SHIELD CAN
                 5V   GND   D7    CAN-H  CAN-L
                 │    │     │       │      │
   RELÉ   VCC ───┘    │     │       │      └──────── pin 9  ┐
          GND ────────┤     │       └─────────────── pin 8  │
          IN  ──────────────┘                                │ DIM
          COM ─────────── +12 V fuente                       │ conector
          NO  ─────────────────────────────────────── pin 1  │ verde
                 0 V fuente ────┬─────────────────── pin 14 ┘
                                └──── GND Arduino
```

- Usa **NO**, para que el DIM esté apagado siempre que el Arduino no lo encienda: al arrancar, al subir un sketch o con el USB desconectado.
- La masa de la fuente de 12 V y la del Arduino **tienen que** estar unidas; si no, el CAN no funciona bien.
- El shield CAN va montado encima del Arduino y deja pasar los pines, así que 5V, GND y D7 se pueden coger del shield.
- Muchos relés baratos se activan con **LOW** en vez de HIGH. Si el DIM se enciende cuando debería estar apagado, cambia `VolvoDIM VolvoDIM(10, 7);` por `VolvoDIM VolvoDIM(10, 7, false);` en `SHCustomProtocol.h`.
- Si el módulo de relé tiene un puente **JD-VCC / VCC**, déjalo puesto.

## 2. Generar el sketch de SimHub

**2.1** En SimHub ve a **Arduino → My hardware → Open arduino setup tool**.

![Open arduino setup tool](images/install/02-simhub-setup-tool.png)

**2.2** Pon **Board = Arduino UNO**. Activa (**ON**) el módulo **I2C LCD**, tamaño **16x2**, y elige la librería I2C (**PCF8574AT** o **PCF8574T**).

![Configuración del sketch: placa, LCD I2C activada, 16x2, librería](images/install/03-sketch-setup.png)

**2.3** **File → Open in Arduino IDE**. SimHub genera el sketch y abre su propio Arduino IDE.

![Open in Arduino IDE](images/install/04-open-in-arduino-ide.png)

La carpeta del sketch es `C:\Program Files (x86)\SimHub\_Addons\Arduino\DisplayClientV2`:

![Carpeta DisplayClientV2](images/install/05-sketch-folder.png)

## 3. Copiar los archivos del proyecto al sketch

**3.1** Descarga el zip de **Releases** del repositorio y **descomprímelo**.

![Release de GitHub](images/install/06-github-release.png)

![Descomprimir el zip](images/install/07-extract-zip.png)

**3.2** Abre `simhub\sketch` en la carpeta descomprimida y **copia** los 4 archivos.

![Copiar los 4 archivos](images/install/08-copy-sketch-files.png)

**3.3** **Pégalos** en `DisplayClientV2` y elige **Reemplazar los archivos en el destino**.

![Pegar](images/install/09-paste-sketch-files.png)

![Reemplazar](images/install/10-replace-files.png)

Si **no tienes una LCD I2C** de verdad conectada, abre `SHI2CLcd_PCF8574AT.h` (o el de la `T`, según la que elegiste) y quita el comentario a `#define VOLVO_SIN_LCD`.

## 4. Instalar las librerías y subir el sketch

**4.1** En el Arduino IDE: **Programa → Incluir librería → Añadir biblioteca .ZIP…**

![Añadir biblioteca .ZIP](images/install/11-add-zip-library.png)

**4.2** De la carpeta `arduino` del release, elige **primero `Seeed_Arduino_CAN.zip`**. Después repite el paso 4.1 y elige **`VolvoDIM1999.zip`**.

![Elegir las librerías .zip](images/install/12-select-zip-libraries.png)

**4.3** Elige el **modelo de cuadro**. Abre la pestaña `SHCustomProtocol.h` y busca `#define VOLVO_MODELO`. Mira el **YZK P/No** en la etiqueta blanca de arriba del DIM y pon el modelo que le corresponde según la tabla del README (*Cuadros compatibles*):
- `69294-150` → `#define VOLVO_MODELO DIM_P2_1999` (por defecto)
- `69294-570T` → `#define VOLVO_MODELO DIM_P2_2001` (sin probar todavía)
- `69294-580T` → `#define VOLVO_MODELO DIM_P2_580T` (experimental, sin probar todavía)

![Elegir el modelo de cuadro](images/install/12b-select-cluster-model.png)

**4.4** **Herramientas → Placa: Arduino/Genuino Uno** y **Herramientas → Puerto**: el puerto COM de tu Arduino.

![Placa y puerto](images/install/13-board-and-port.png)

**4.5** **Cierra SimHub del todo** (también desde el icono junto al reloj) y pulsa **Subir** (→).

![Subir](images/install/14-upload.png)

Si falla con "verification error" o "Acceso denegado", SimHub o el monitor serie siguen teniendo el puerto abierto.

## 5. Configurar SimHub

**5.1** Cierra el Arduino IDE y el setup tool. Abre SimHub, ve a **Arduino → My hardware**, elige **Single arduino** y, en los ajustes del dispositivo, pulsa **EDIT** junto a **Custom protocol**.

![Custom protocol EDIT](images/install/15-custom-protocol-edit.png)

**5.2** Abre `simhub\Ncalc.txt` del release y copia **todo** su contenido…

![Ncalc.txt](images/install/16-ncalc-file.png)

**5.3** …y pégalo en **Computed value → NCalc Formula**. En *Raw result*, debajo, debería salir una lista de números separados por comas. Pulsa **Ok** y luego **Apply changes**.

![Pegar la fórmula](images/install/17-paste-formula.png)

**5.4** En la pestaña **Screens**, diseña el texto como para una LCD de 16x2; las dos primeras líneas salen en el DIM.

## 6. Opcional

- **App de control:** `simhub\app\control_dim.pyw` (Python 3), o ejecuta una vez `crear_exe.bat` para crear `control_dim.exe`.
- **Stream Deck:** doble clic en `simhub\streamdeck\VolvoDIM-P2.streamDeckPlugin` y arrastra las acciones de **DIM Volvo P2** a las teclas.
- **Calibrar las agujas:** ejemplo `calibracion` de la librería.

Qué hace cada parte: [README principal](../README.es.md).
