# Thanks so much to Jiwe for helping me

# DIM Volvo P2 en el banco: control por CAN para simracing (YZK P/No 69294-150, 69294-570T y 69294-580T)

*[English version](README.md)*

> **Hecho con IA.** La ingeniería inversa del firmware, el código y esta documentación se han hecho con un asistente de IA (Claude, de Anthropic). El dueño lo ha probado todo en el banco, paso a paso. Lo que todavía no está confirmado en el banco viene indicado en la documentación.

Con este proyecto se maneja desde un Arduino, por CAN, el **cuadro de instrumentos (DIM) de un Volvo S80 P2 de 1999 con conector verde**. Sirve como cuadro de verdad para BeamNG.drive, Assetto Corsa, Euro Truck Simulator 2 y cualquier juego que admita SimHub.

Todas las señales salen de desensamblar el firmware del propio DIM y se han comprobado en el banco. No hace falta CEM, ni coche, ni modo diagnóstico.

**Qué funciona:**
- **Agujas:** velocidad, revoluciones, temperatura del motor y gasolina, con calibración para tu cuadro.
- **Pantallas:** marchas (P R N D W 1-5), reloj, temperatura exterior y dos líneas de texto propio, copiadas de *Screens* de SimHub.
- **Testigos:** intermitentes y emergencia, largas, antiniebla, aceite, batería, freno, ABS, tracción, crucero, cinturón, triángulos rojo y naranja, remolque, y el brillo.
- **Mensajes originales del DIM**, en su idioma: puertas abiertas, parar y volver a arrancar, comprobar refrigerante, fallo de frenos y otros.
- **Ordenador de a bordo:** cambio de pantalla, RESET de las medias, consumo instantáneo y medio, autonomía y velocidad media.
- **Cuentakilómetros y parciales:** cuentan los km que haces en el juego. Solo suben y vienen desactivados.
- **Apagado limpio:** el DIM guarda las medias y los parciales antes de cortarle la corriente.
- **App de control:** una pequeña app de Windows (Python) para cambiar de pantalla y ajustar el brillo, el cuentakilómetros, el apagado, la temperatura exterior real y la prueba de mensajes.

## Cuadros compatibles

El modelo está en la **etiqueta blanca de arriba del DIM**: `YZK P/No 69294-xxx`. Lo que importa es el número después del `-`; un cuadro con otro número puede usar otros IDs.

| YZK P/No | VCC P/No | Perfil de la librería | Estado |
|---|---|---|---|
| **69294-150** | 9472449 | `VolvoDIM dim(10, 7)` (por defecto, `DIM_P2_1999`) | **Probado** en el banco |
| **69294-570T** | 9499668 | `VolvoDIM dim(10, 7, true, DIM_P2_2001)` | **Sin probar** todavía (sacado del firmware). Sketch de prueba: `examples/prueba_2001` |
| **69294-580T** | 9499671 | `VolvoDIM dim(10, 7, true, DIM_P2_580T)` | **Experimental, sin probar** (sacado de su firmware, ID de configuración del keepalive 0x0009). Sketch de prueba: `examples/prueba_580t` |

**Aún no compatibles, pero puedes probar** (números de P2 prefacelift encontrados en internet; alguno puede ser facelift o de XC90): -160, -440T, -450T, -460, -590T, -600T, -610T, -620T, -630T, -640T, -650T, -660T, -670T, -680T, -690T, -700T, -710T, -720T, -730T, -740T, -750T, -760T.
Si tienes uno de estos, un volcado del firmware o una prueba en el banco ayuda a añadirlo.

La referencia CAN completa está en **[docs/TRAMAS_CAN.es.md](docs/TRAMAS_CAN.es.md)**. **¿Vas a instalarlo? Sigue la [guía paso a paso con imágenes](docs/INSTALACION.es.md).** Si eres una IA o alguien que coge el proyecto, empieza por **[docs/AI_HANDOVER.md](docs/AI_HANDOVER.md)** (en inglés).

---

## 1. Hardware

| Pieza | Notas |
|---|---|
| DIM Volvo P2 de 1999, **conector verde** | Otros años usan otros IDs y códigos de configuración (ver la referencia CAN) |
| Arduino Uno (ATmega328P) | Vale cualquier Uno o clon. SimHub lo ve en un puerto COM |
| Seeed CAN-BUS Shield **v1.2** (MCP2515, 16 MHz, CS en **D10**) | Otras placas MCP2515 valen cambiando el pin CS y el cristal |
| Módulo de relé en **D7** (HIGH = encendido) | Corta los +12 V del DIM para que el Arduino pueda encenderlo y apagarlo |
| Fuente de 12 V (con 1 A sobra) | |

### Conexiones

```
Conector verde del DIM      Arduino + shield CAN         Fuente 12 V
pin 8  CAN-H  ------------- CAN-H
pin 9  CAN-L  ------------- CAN-L
pin 14 masa   ------------- GND ----------------------- 0 V
pin 1  +12 V  ---- relé NO/COM ------------------------ +12 V
                   relé IN <- D7, VCC <- 5 V, GND <- GND
```

- La masa de la fuente de 12 V y la del Arduino tienen que estar unidas.
- El pin 6 es el testigo del freno de mano y va por cable: +12 V = testigo apagado. Si lo dejas sin conectar, el testigo queda encendido.
- El bus es CAN de baja velocidad a 125 kbit/s. Deja puesto el puente de la resistencia de 120 Ω del shield, porque el DIM es el único otro nodo.

**Pines del módulo de relé:** VCC → 5V del Arduino, GND → GND del Arduino, IN → D7 del Arduino, COM → +12 V de la fuente, NO → pin 1 del DIM, NC → nada. Muchos módulos baratos se activan con LOW: si el tuyo es así, usa `VolvoDIM dim(10, 7, false);`.

**Guía paso a paso con imágenes:** [docs/INSTALACION.es.md](docs/INSTALACION.es.md).

## 2. Qué hay en el repositorio

```
VolvoDIM1999/            librería de Arduino (cópiala a tu carpeta libraries)
  src/                   VolvoDIM1999.h / .cpp
  examples/basico        sketch mínimo
  examples/calibracion   calibración de agujas (se guarda en la EEPROM del Arduino)
  examples/beamng        protocolo serie del puente de BeamNG (Mac/Linux)
  examples/prueba_km     prueba del cuentakilómetros / ordenador de a bordo sin SimHub
simhub/
  sketch/                archivos que sustituyen a los del sketch de SimHub
  Ncalc.txt              la fórmula del "Custom protocol" de SimHub
  app/control_dim.pyw    app de control (Windows, Python 3)
  scripts/               los mismos controles en .bat (la forma antigua)
beamng/puente_beamng.py  puente BeamNG OutGauge UDP -> Arduino, sin SimHub
tools/firmware           imagen del firmware de este DIM y utilidades para desensamblarlo
docs/                    referencia CAN (ES/EN), traspaso para IA, notas originales del firmware
```

## 3. Instalar la librería

1. Instala la librería **Seeed Arduino CAN** (trae `mcp2515_can.h`), desde el gestor de librerías o desde https://github.com/Seeed-Studio/Seeed_Arduino_CAN.
2. Copia la carpeta **`VolvoDIM1999`** en la carpeta `libraries` de Arduino, o comprímela y usa *Programa → Incluir librería → Añadir biblioteca .ZIP*.
3. Abre *Archivo → Ejemplos → VolvoDIM1999 → basico* y súbelo. El cuadro debería despertarse, marcar 0:00 y seguir encendido.

```cpp
#include <VolvoDIM1999.h>
VolvoDIM dim(10, 7);              // CS del shield, pin del relé

void setup() { dim.init(); }      // arranca el CAN, enciende el relé y despierta el DIM
void loop() {
  dim.simulate();                 // llamarlo lo más a menudo posible
  dim.setSpeed(120);              // km/h
  dim.setRpm(3000);
  dim.setCoolantTemp(50);         // 0-100, 50 = centro
  dim.setGasLevel(75);            // %
}
```

Las funciones principales están en [`VolvoDIM1999/README.md`](VolvoDIM1999/README.md) y todas vienen explicadas en `VolvoDIM1999.h`.

### Calibrar las agujas (opcional, recomendado)
Sube `examples/calibracion`. Sigue el monitor serie a 115200 baudios para ajustar cada marca del velocímetro y del cuentarrevoluciones. La tabla se guarda en la EEPROM del Arduino e `init()` la carga sola.

## 4. Con SimHub (Windows)

SimHub trae su propio Arduino IDE 1.6.13 portable. Todo lo de abajo se hace con ese IDE.

1. **Instala las librerías en el IDE de SimHub.** Pon *Seeed Arduino CAN* y la carpeta `VolvoDIM1999` en
   `C:\Program Files (x86)\SimHub\_Addons\Arduino\ArduinoIDE\arduino-1.6.13\portable\sketchbook\libraries\`.
2. **Crea el sketch.** En SimHub, ve a *Arduino → My hardware → Open arduino setup tool*. Elige tu placa, activa **Custom protocol** y una **LCD I2C** (PCF8574T o PCF8574AT) y genera el sketch en el IDE.
3. **Sustituye cuatro archivos** de la carpeta del sketch (`...\_Addons\Arduino\DisplayClientV2\`) por los de [`simhub/sketch/`](simhub/sketch/): `SHCustomProtocol.h`, `SHI2CLcd_PCF8574AT.h`, `SHI2CLcd_PCF8574T.h` y `VolvoLCDBuffer.h`.
   - Si no tienes una LCD de verdad conectada, quita el comentario a `#define VOLVO_SIN_LCD` en el `SHI2CLcd_` que uses.
   - Si vuelves a generar el sketch con el setup tool, SimHub sobrescribe estos archivos, así que vuelve a copiarlos.
4. **Cierra SimHub del todo** (también desde el icono junto al reloj) y sube el sketch desde el Arduino IDE. Con SimHub abierto, la subida falla con "verification error" o "Acceso denegado".
5. **Configura SimHub.**
   - En *My hardware*, elige **Single arduino**, o asegúrate de que el Arduino del DIM sea el módulo 1.
   - En los ajustes del dispositivo, *Custom protocol* → **EDIT**: pega todo el contenido de [`simhub/Ncalc.txt`](simhub/Ncalc.txt). La fórmula y el sketch tienen que ser de la misma versión, porque los campos van por posición.
   - En *Screens*, diseña el texto como para una LCD de 16×2. Las dos primeras líneas salen en el DIM.
6. **A jugar.** El DIM se enciende con el contacto del juego. Al quitar el contacto, marca la llave quitada, guarda las medias y los parciales (unos 2 min) y después el relé le corta la corriente.

### App de control
[`simhub/app/control_dim.pyw`](simhub/app/control_dim.pyw) necesita Python 3 para Windows (de python.org, ya trae tkinter). Ábrela con doble clic. Escribe unos archivos pequeños en `C:\SimHubTemp`, que lee la fórmula. La carpeta se crea sola.

| Sección | Qué hace |
|---|---|
| Pantalla del cuadro | Texto de SimHub / ordenador de a bordo / ordenador de a bordo + mensajes originales del DIM |
| Ordenador de a bordo | Siguiente pantalla, RESET (pone a cero la media que se ve) |
| Brillo | 0-255, o automático (el del juego) |
| Cuentakilómetros | Sumar los km del juego (desactivado por defecto; nunca resta) |
| Contacto / apagar | *Guardar y apagar*: quita la llave, espera ~2 min a que el DIM guarde y entonces ya puedes apagar el PC |
| Temperatura exterior real | La de Open-Meteo para tu latitud y longitud cuando el juego no la da |
| Mensajes del DIM (prueba) | Mostrar cualquier mensaje original, o pasarlos todos |

Los `.bat` de `simhub/scripts/` hacen lo mismo uno a uno.

### Plugin de Stream Deck
Haz doble clic en **[`simhub/streamdeck/VolvoDIM-P2.streamDeckPlugin`](simhub/streamdeck/)** y la app del Stream Deck lo instala. Las acciones salen en la lista bajo **DIM Volvo P2**. Necesita Stream Deck 6.5 o posterior en Windows y no necesita Python: escribe él mismo los archivos de `C:\SimHubTemp`.

| Acción | Qué hace la tecla |
|---|---|
| Siguiente pantalla | siguiente pantalla del ordenador de a bordo |
| Reset media | RESET largo (pone a cero la media que se ve) |
| Brillo + / - / automático | brillo; la tecla enseña el % o AUTO |
| Modo de pantalla | SimHub → ordenador de a bordo → avisos; la tecla enseña el actual |
| Cuentakilómetros | sí/no; la tecla se enciende mientras suma |
| Guardar cada 60 s | sí/no (solo DIM de 1999, mira el aviso de la app) |
| Contacto | contacto del juego ↔ quitado a mano |

Las teclas siguen los cambios hechos desde la app o los `.bat` en 1,5 s. El código del plugin está en `simhub/streamdeck/plugin/` (`npm install` y luego `npm run pack`).

### Accesos directos / teclas
La app también acepta órdenes sin abrir la ventana, así que cualquier acceso directo o tecla puede manejar el DIM. Si la ventana está abierta, recoge el cambio en 2 s.

```
pythonw "C:\ruta\a\simhub\app\control_dim.pyw" siguiente
```

| Orden | Qué hace |
|---|---|
| `siguiente` | siguiente pantalla del ordenador de a bordo |
| `reset` | RESET largo (pone a cero la media que se ve) |
| `brillo+` / `brillo-` / `brillo 128` / `brillo auto` | brillo |
| `pantalla simhub` / `pantalla abordo` / `pantalla avisos` | modo de la pantalla del cuadro |
| `km on` / `km off` | cuentakilómetros |
| `guardado on` / `guardado off` | guardar cada 60 s (solo DIM de 1999) |
| `apagar` / `juego` | quitar el contacto (guardar y apagar) / volver al contacto del juego |

Los `.bat` de `simhub/scripts/` lanzan estas mismas órdenes.

### Qué da cada juego
- **BeamNG.drive:** no da el crucero ni las puertas (OutGauge no tiene esos datos). El contacto se saca del motor.
- **Assetto Corsa:** luces y daño de la caja de cambios a través de CSP. No da temperatura del motor, así que la aguja se queda en el centro.
- **ETS2:** intermitentes, luz del salpicadero, avisos, desgaste de motor y transmisión y presión de aire.

## 5. BeamNG sin SimHub (Mac/Linux)
Sube `examples/beamng`. En BeamNG activa *Options → Other → OutGauge*, con el puerto 4444 y la IP del ordenador donde corre el puente. Después:

```bash
pip3 install pyserial
python3 beamng/puente_beamng.py            # busca el Arduino solo
```

## 6. Cosas importantes
- **Guardar antes de apagar.** El DIM tiene las medias y los parciales en RAM y solo los graba en su EEPROM unos 110 s después de quitar la llave. Si cortas antes, al encender vuelven los valores viejos. La librería lo resuelve con una espera de 130 s (`setShutdownDelay()`).
- **Cuentakilómetros.** Solo suma, a partir de la velocidad que mandas, y solo con `enableMilageTracking(1)`. Calibración: 500 cuentas/km en la unidad del autor. Bajar un cuentakilómetros es ilegal y no está soportado.
- **No se usa ningún modo diagnóstico.** El DIM se mantiene despierto con el keepalive normal del CEM.
- **Gong.** Un campo de la trama 0x00403FFC hace sonar un gong continuo. La librería nunca lo activa.
- **Imposible por CAN en este DIM:** los LED de lambda (no del todo seguro), fallo de motor y service (el microcontrolador nunca los enciende) y el testigo del freno de mano (va por cable al pin 6).

## 7. Créditos y licencia
- La librería es una adaptación de [VolvoDIMLib](https://github.com/FlybrickS60R/VolvoDIMLib) (Andrew J. Gabler, fork de Flybrick_S60R) y mantiene su licencia **GPL-3.0**. Todo el repositorio es GPL-3.0; ver [LICENSE](LICENSE).
- La idea del transporte de texto viene del proyecto *Volvo-P2-informer*.
- Los archivos de `simhub/sketch/` modifican archivos del sketch de Arduino de SimHub (© SimHub / Wotever) y están pensados para usarse con él.
- `tools/firmware/` contiene la imagen del firmware leída de este DIM, para investigación e interoperabilidad. Sus derechos de autor son de Volvo Cars; no está cubierta por la licencia GPL-3.0 del repositorio.
- Es un proyecto de afición, sin relación con Volvo Cars. Úsalo bajo tu responsabilidad.
