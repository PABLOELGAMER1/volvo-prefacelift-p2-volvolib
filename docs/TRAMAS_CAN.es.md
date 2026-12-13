# DIM Volvo P2 (1999, conector verde): referencia CAN

*[English version](CAN_FRAMES.md)*

> Hecho con IA: esta referencia se ha escrito con un asistente de IA (Claude) a partir del desensamblado del firmware y de las pruebas del dueño en el banco.

Todo lo de esta página sale de desensamblar el firmware del propio DIM y de probarlo después en el banco con un Arduino Uno y un Seeed CAN-BUS Shield v1.2. Lo marcado como **(firmware)** sale del código pero todavía no está confirmado en el banco. Los bytes se cuentan desde 0 y el bit 0 es el de menos peso.

Las notas de trabajo originales, en español e inglés y con los callejones sin salida incluidos, están en [`firmware-notes/`](firmware-notes/). **Si no coinciden con esta página, la buena es esta.**

## 1. Lo básico del bus

| Dato | Valor |
|---|---|
| Bus | CAN de baja velocidad, **125 kbit/s**, **IDs de 29 bits (extendidos)** |
| Pines del DIM (conector verde) | 1 = +12 V, 14 = masa, **8 = CAN-H, 9 = CAN-L** (2/3 son otro par; el DIM no habla por ahí) |
| Entradas cableadas | pin 5 = nivel de líquido de frenos, pin 6 = freno de mano (+12 V = testigo apagado) |
| CPU | Motorola ZC443002 (68HC08 a medida con msCAN, registros en 0x0500) |
| Flash | AM29F010 (128 KB). Solo se usan las direcciones con A0 = A2; quitando el relleno queda la imagen de 64 KB que ve la CPU (vector de reset en 0xFFFE → 0xF01B) |

### Dos reglas para todas las tramas de estado

1. **Contador rodante.** Los bits 7-6 del byte 0 tienen que cambiar en cada trama (00, 40, 80, C0…). Si el byte 0 se repite, el DIM la descarta por duplicada (rutina 0xD217).
2. **Bits de actualización.** Cada señal tiene un bit de "actualizado" dentro de su trama. Si está a 0, el DIM no hace caso a la señal (rutina 0xD1A3). Si una señal pasa unos 200 ciclos sin un valor nuevo con el contacto puesto, el DIM saca el aviso de fallo de ese módulo.

Bits de actualización (los bits a 0 de la máscara de cada trama):

| Trama | Bits de actualización |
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

Al comparar IDs, el DIM no mira el bit 19 ni los bits 4-5, así que algunos IDs tienen alias (por ejemplo 0x00203DF8 = 0x00217FFC). Lo más seguro es mandar exactamente los IDs de abajo.

## 2. Mensajes

| Sentido | ID | Uso |
|---|---|---|
| Recibe | 0x00613FFC | Trama de servicio del CEM: keepalive y comprobación de configuración |
| Recibe | 0x00403FFC | Posición de llave, velocidad, puertas, gong |
| Recibe | 0x01301008 | RPM, temperatura del motor, temperatura exterior, freno, batería, bombillas |
| Recibe | 0x00203DF8 | Estado ABS/STC, testigo de tracción, crucero, botones del ordenador de a bordo, contador del cuentakilómetros |
| Recibe | 0x01400048 | Reloj, testigo ABS, contador de combustible gastado |
| Recibe | 0x00701008 | Brillo, intermitentes, testigos, pantalla de marchas, avisos de cambio y motor |
| Recibe | 0x00C0000A | **Nivel de gasolina** (no es una trama de "ventana") |
| Recibe | 0x0120200A | Airbag (SRS), cinturón, triángulo rojo |
| Recibe | 0x0050000A | Una señal: aviso "PROTEC. REDUCIDA" |
| Recibe | 0x00300008 | Texto propio (transporte en 5 tramas) |
| Recibe | 0x00C0200E | Abrir / cerrar la ventana de texto |
| Recibe | 0x00F03008 | Desconocida |
| Recibe | 0x000FFFFE | Diagnóstico (este proyecto no lo usa) |
| Manda | 0x01000022 | Latido (cada 65 ms) |
| Manda | 0x01500242 | Estado |
| Manda | 0x00800009 | Respuesta de diagnóstico |

## 3. Mantener el DIM despierto (sin modo diagnóstico)

| Trama | Datos | Cuándo |
|---|---|---|
| 0x00613FFC | `01 00 00 00 00 00 00 03` (alternando con `01 00 00 00 00 00 FF FC`) | cada 100 ms |
| 0x00613FFC | `10 00 00 00 00 00 00 02` | cada ~1 s: activa la pantalla de marchas (RAM 0x0A5A; 1 = desactivada). Hay que volver a mandarla tras encender |
| 0x00400008 | `9E 02 AE AA E0 0B 43 35` | una vez al encender (es simplemente "llave en posición II") |

En el keepalive, el byte 0 es el código de servicio del CEM (01 = comprobación de configuración) y los bytes 6-7 son el ID de configuración del DIM: 0x0003 en este DIM de 1999 (los de 2001 usan 0x0006 y los de 2005 en adelante 0x000C). Si no llega un código 01 correcto, salta el error DIM-E003 y el DIM se apaga a los ~5 s. Dos códigos 01 con el ID equivocado lo apagan en ~0,3 s.

## 4. Tramas de estado "todo bien" (cada 50 ms, con el contador rodante)

Son los valores por defecto de los que parte la librería:

| Trama | Datos | Significado |
|---|---|---|
| 0x0120200A | `00 00 00 00 00 04 00 00` | Airbag bien |
| 0x01301008 | `08 AA B3 55 D4 50 A0 00` | Temperatura en el centro, exterior +20 °C, 0 rpm, frenos bien |
| 0x00203DF8 | `00 40 8B 80 15 00 08 00` | ABS/STC bien, tracción apagada, texto permitido |
| 0x01400048 | `00 00 F0 00 88 00 0C 00` | Testigo ABS apagado, reloj 0:00 |
| 0x00701008 | `02 40 20 88 A8 FF 75 00` | Brillo máximo, sin alarma, pantalla de marchas activa |
| 0x00C0000A | `00 00 01 0F 00 50 00 50` | Depósito lleno |
| 0x00403FFC | `1E 42 AE AA E0 0B 28 00` | Llave en posición II, 0 km/h |

## 5. Agujas

| Aguja | Trama | Codificación | Actualización / validez |
|---|---|---|---|
| **Velocidad** | 0x00403FFC | 11 bits: `(b6 & 7) << 8 \| b7` = km/h × 4. El DIM recorta a 1040 (≈ 260-280 km/h según la calibración) | b6 bit3 = actualización; b6 bits 4-5 tienen que valer 2 → b6 = `0x28 \| alto` |
| **RPM** | 0x01301008 | 13 bits: `(b6 & 0x1F) << 8 \| b7` (máx. 8191) | b6 bit5 = actualización → b6 = `0xA0 \| alto` (b6 bit6 es el aviso "comprobar refrigerante", ver §9) |
| **Temperatura** | 0x01301008 b1 | 130 = marca de abajo, 170 = centro, 210 = arriba (no pasar de 210) | b2 bit5 = actualización; b2 bits 1-2 validez = 1 o 3 → b2 = `B3`. **Con b2 bit5 a 0 el DIM ignora el valor (la aguja se queda en reposo)** |
| **Gasolina** | 0x00C0000A | b5 + b7 = las dos cámaras del depósito, sumadas: 160 = lleno, ~10 = vacío. Suma < 26 un rato → testigo rojo de reserva | b3 = `0F` (validez), b2 bit0 = actualización. La aguja va muy amortiguada |

Las agujas son motores paso a paso y cada DIM varía un poco. La librería tiene una tabla de calibración (ejemplo `calibracion`). Medido en esta unidad, valor en bruto para cada marca de la esfera:

```
velocidad km/h: 0  20  40  60  80 100 120 140 160 180 200 220 240 260
bruto:          0  29 105 185 260 335 410 488 555 630 700 780 850 940
rpm:            0 1000 2000 3000 4000 5000 6000 7000 8000
bruto:          0  662 1734 2671 3624 4591 5563 6596 7698
```

## 6. Pantallas

### Reloj: 0x01400048
b4 bits 0-2 + b5 = minutos desde medianoche (11 bits), b4 bit3 = actualización (b4 = `0x88 | alto`). `7FF` muestra `--:--`.

### Temperatura exterior: 0x01301008
b4 bits 0-1 + b5 = valor de 10 bits con signo en **cuartos de °C**. b4 bit2 = actualización; b4 bits 3-4 = 2 (válido), así que la base es `D4`.
Ejemplos: +12 °C = `D4 30`, -12 °C = `D7 D0`, +20 °C = `D4 50`. El DIM solo deja que suba con el coche en marcha (> ~2 km/h) o tras reiniciarlo, como en el coche.

### Pantalla de marchas: 0x00701008
Primero hay que activarla con la trama 0x00613FFC `10 … 02` (§3).

| Mostrar | b6 | Otro byte |
|---|---|---|
| Números 1-5 | `77` (bit1 = 1) | b3 = `0x88 \| n` (el 5 hace también de S) |
| Letras | `75` | b2 = `E0 \| x`: 0 nada, 1 P, 2 R, 3 N, 4 D, 5-8 = 4 3 2 1 |
| W (invierno) | `7D` (bit3) | b2 = `E5` |

La tabla de caracteres está en 0x3B41 y la rutina en 0x721D. No hay L ni M.

### Texto propio: 0x00300008 (2 líneas × 16 caracteres, ASCII en mayúsculas)
Requisitos: 0x00203DF8 b4 bit2 = 1 (texto permitido) y la ventana abierta con 0x00C0200E `C0 00 00 00 00 00 00 05` (se cierra con `… 00`).

```
A7 00 c0  c1  c2  c3  c4  c5
21 c6 c7  c8  c9  c10 c11 c12
22 c13 c14 c15 d0  d1  d2  d3
23 d4 d5  d6  d7  d8  d9  d10
65 d11 d12 d13 d14 d15 00 00        (c = línea 1, d = línea 2)
```

Las cinco tramas se mandan **separadas unos 20 ms**; seguidas, el texto sale mal. Se refresca más o menos cada segundo. Rutina del firmware: 0x9E19. En los coches de 2001 el texto iba por 0x00400008; en este DIM ese ID es la posición de llave, así que nunca mandes texto por ahí.

### Brillo: 0x00701008 b5
De 0x00 a 0xFF.

## 7. Testigos

| Testigo | Trama | Campo |
|---|---|---|
| ABS | 0x01400048 | b2 bits 5-6: 3 apagado, 1 parpadeo, 0 fijo |
| Tracción (STC) | 0x00203DF8 | b2 bits 0-2: 3 apagado, 4 parpadeo, 0/1 fijo |
| Intermitentes | 0x00701008 | b3 bits 5-6: 0 nada, 1 / 2 un lado, 3 emergencia (actualización b3 bit7). El DIM no parpadea solo: alterna valor / 0 cada ~450 ms. También mueve el relé que hace el tic-tac |
| Remolque "<\|>" | 0x00701008 | b0 bits 2-4 = 1 |
| Antiniebla | 0x00701008 | b3 bit4 |
| Presión de aceite | 0x00701008 | b2 bit4 (actualización b2 bit5) |
| Largas | 0x00701008 | b4 bit4 (b4 `A8` → `B8`) |
| Triángulo naranja | 0x00701008 | b1 bits 4-5: 1 parpadeo, 3 fijo **(firmware)**, 0 apagado (actualización b1 bit6). Solo el testigo, sin mensaje |
| Batería | 0x01301008 | b3 bit1 (actualización b3 bit2) |
| Freno (!) | 0x01301008 | b4 bit7: **0 = encendido**, 1 = apagado |
| Crucero ("CRUISE" en la pantalla derecha) | 0x00203DF8 | b2 bit6 |
| Cinturón | 0x0120200A | b7 bit7 |
| Triángulo rojo | 0x0120200A | b7 bit6 |

**No van por CAN:** los LED de lambda (no del todo seguro), fallo de motor y service están en la placa, pero el microcontrolador nunca los enciende; el testigo del freno de mano va por cable al pin 6.

## 8. Gong (evitar)
0x00403FFC b3 bits 0-1 = 0 junto con su bit de actualización (b3 bit6) da un **gong continuo** (rutina 0xC7C9 → 0x0187 → zumbador en 0x47A1). Deja b3 en `AA`. 0x01301008 b3 bit5 también hace sonar un aviso.

## 9. Mensajes originales del DIM (salen en el idioma del cuadro)
El firmware tiene 78 mensajes (textos en 0x200C, de 32 bytes) y una función de condición por mensaje (tabla de punteros en 0x12B8; la función devuelve 0 = mostrar). Los registros de 6 bytes de 0x29EE dicen qué testigo acompaña a cada mensaje (1 triángulo rojo, 2 naranja, 4 airbag, 5 freno). Mensajes encontrados leyendo esas condiciones:

| Mensaje | Trama | Campo |
|---|---|---|
| Puerta abierta: conductor / pasajero / trasera izq. / trasera dcha. / maletero | 0x00403FFC | b5 bits 0-4 = 1 / 2 / 4 / 8 / 16, **b5 bit6 = actualización** (b5 = `0x40 \| puertas`) |
| Conducir despacio, servicio motor, emisiones, próximo servicio motor, servicio sistema motor, **parar y volver a arrancar**, **tapón de combustible**, **sistema motor servicio urgente** | 0x00701008 | b7 bits 0…7 (actualización b6 bit0) |
| Transmisión: 1 urgente, 2 servicio necesario, 3 próximo servicio, 4 temperatura de aceite alta, 5 cambiar aceite | 0x00701008 | b1 bits 0-3 |
| Inmovilizador: 4 arranque impedido, 2 ver manual, 1 sin inmovilizador | 0x00701008 | b4 bits 0-2 (actualización b4 bit3) |
| Bombilla fundida: 1 intermitente izq., 2 dcho., 3 cruce, 4/5 posición, 6 antiniebla trasero, 7 freno | 0x01301008 | b0 bits 0-2 (actualización b0 bit3) |
| Batería baja (con el bit del testigo de batería pasa a "sistema eléctrico, servicio") | 0x01301008 | b3 bit3 |
| Comprobar refrigerante | 0x01301008 | b6 bit6 |
| Fallo de frenos; servicio ABS; servicio STC; derrape; STC apagado | 0x00203DF8 | b7 bit0; b7 bit6; b7 bit7 + b6 bit0; b6 bit1; b6 bit2 (actualización b6 bit3) |
| SRS airbag servicio urgente | 0x0120200A | b7 & 0x1F = 1 o 2 |
| Rellenar líquido limpiaparabrisas (+ triángulo naranja) | 0x01301008 | b3 bit7 (actualización b2 bit0). En las notas antiguas este bit salía como "triángulo naranja fijo" |
| Precalentamiento diésel | 0x01301008 | b2 bit6 |
| Dirección asistida, servicio (+ triángulo naranja) | 0x01301008 | b4 bit5 |
| Pila del mando a distancia (+ triángulo naranja) | 0x00403FFC | b1 bit5 |
| Protección reducida, consulte manual | 0x0050000A | `00 00 00 03 …` |

Probados en el banco: precalentamiento diésel, dirección asistida, pila del mando, protección reducida y líquido limpiaparabrisas. El resto es **(firmware)**.

## 10. Ordenador de a bordo

### Rueda del mando: 0x00203DF8 b1 (un encoder, rutina 0x8527)
Bits 1-5 = posición de la rueda de 0 a 31 (da la vuelta), bit0 = sentido (1 sube, 0 baja), bit6 = actualización. El DIM avanza tantas pantallas como haya cambiado la posición. Para pasar una pantalla, suma 1 a la posición con bit0 = 1. Mandar un valor y luego volver a 0 se lee como un salto de 31 posiciones: por eso una "pulsación" ingenua recorre todas las pantallas.

### Botones: 0x00203DF8 (rutinas 0x8451-0x8514)
- **RESET = b4 bit5.** El DIM cuenta cuántas veces lo ve pulsado. Soltado entre 3 y 99 comprobaciones = pulsación corta (evento 3). Al llegar a 100 = pulsación larga (evento 4), que **pone a cero la media que se ve** en las pantallas de velocidad media y consumo medio (salvo que el byte de configuración 0x0A58 valga 1; entonces solo deja la pantalla en blanco). En esta unidad la pulsación larga tarda unos 5 s.
- **READ = b6 bit7** (evento 2, la misma rutina en todas las pantallas: leer / quitar avisos).
- **Ciclo de pantallas.** Mientras 0x00203DF8 b4 bit2 (texto permitido, RAM 0x0B53) vale 1, el ciclo incluye una pantalla con el último texto propio recibido (en blanco si nunca se mandó). La librería quita ese bit cuando no hay texto propio. Hay además una posición en blanco (la rutina 0x85BD llena la pantalla de espacios) que pone el propio DIM.
- Máquina de estados: tabla en 0x1178, con índice estado (RAM 0x029B) × 16 + evento × 2.

### Distancia: 0x00203DF8 b5
Contador de 8 bits que solo avanza (da la vuelta). El DIM suma la diferencia con la trama anterior × un factor de su EEPROM (palabra de configuración 0x0A54 / 100) al total, a los parciales y al ordenador de a bordo. Necesita b4 bit0 = actualización. Medido en esta unidad: **500 cuentas por km**.

### Combustible gastado: 0x01400048 b1
Contador de 8 bits que solo avanza (rutina 0xA27F); actualización b6 bit3. El DIM lo usa para el consumo instantáneo, el consumo medio y la autonomía. Las cuentas por litro dependen de la configuración del DIM (la librería usa 1000 por defecto; hay que calibrarlo).

### Guardado (importante)
Las medias y los parciales están en RAM. Cuando la posición de llave (0x00403FFC b0 bits 0-2) pasa de 6/7 (contacto) a menos de 6, el DIM empieza una cuenta atrás de 55 pasos de ~2 s (RAM 0x032A, rutina 0x1BAB) y después graba 56 bytes desde la RAM 0x0267 en su EEPROM (0x8D8E / 0x8E13). **Si se corta la corriente con la llave puesta, o antes de que acaben los ~110 s, al encender vuelven los valores viejos.** La librería manda la llave quitada y deja el DIM alimentado 130 s antes de cortar el relé.

Una orden de diagnóstico (0x000FFFFE `FF 86 00 00 00 00 00 00`) fuerza el mismo guardado y luego se queda en un bucle (`bra *` en 0x4C19) para que el watchdog reinicie el DIM: agujas y pantalla se apagan alrededor de un segundo. La librería puede mandarla cada 60 s con `enableDiagSave(true)` (apagado por defecto; campo 28 de SimHub / interruptor "GUARDADO" de la app). Gasta la EEPROM: el firmware reparte el guardado entre 5 bloques.

### Posición de llave: 0x00403FFC b0 bits 0-2
4 = posición 0, 5 = I, 6 = II, 7 = arranque. Solo se acepta si b4 bits 5-6 = 1 o 3; actualización b0 bit3.

## 11. Política del cuentakilómetros en este proyecto
La librería **solo puede sumar** distancia, a partir de la velocidad que le pases, y solo si lo activas. Nunca manda nada que baje el cuentakilómetros. Bajar el cuentakilómetros es ilegal en la mayoría de países y nada de este repositorio lo permite.

## 12. Mapa del firmware (imagen de 64 KB)

| Dirección | Qué es |
|---|---|
| 0x38C7 | Tabla de tramas CAN (26 bytes por trama) |
| 0x3100-0x3480 | Descriptores de señal: `[tipo][desplaz.][índ. máscara][modo][ptr16][máscara act.][ptr16 act.]` |
| 0x17AF | Tabla de máscaras `FF 7F 3F 1F 0F 07 03 01` (se aplica **antes** del desplazamiento) |
| 0xD555 / 0xD669 | Rutinas de lectura de señal (8 / 16 bits) |
| 0x14A2 | Tabla de flags de actualización |
| 0x200C | 78 textos de mensaje × 32 bytes |
| 0x12B8 | Punteros a las funciones de condición de los mensajes |
| 0x29EE | Registros de atributos de los mensajes (6 bytes) |
| 0x1178 | Máquina de estados del ordenador de a bordo |
| 0x3B41 / 0x721D | Tabla de caracteres de marchas / rutina |
| 0x4557 | Salida de testigos (0 apagado, 1 encendido, 2 parpadeo) |
| 0x90F0 (tabla 0x1432) | Códigos de servicio del CEM (keepalive) |
| 0x9E19 | Transporte del texto |
| 0xC7C9 / 0x47A1 | Gong / zumbador |

## 13. El DIM de 2001 (firmware del V70 2001, `DIM_P2_2001`)

Sale del firmware `V70-2001-DIM.bin` (60 KB, **68HC12**, la imagen empieza en 0x1000, vector de reset 0xF200). Mismo formato de señales que el de 1999 (descriptores, contador rodante, bits de actualización); sobre todo cambian los IDs. **Sin probar en el banco**, salvo la alternancia del keepalive.

| Qué | 1999 | 2001 |
|---|---|---|
| Keepalive (código 01) | 0x00613FFC, ID `00 03` | 0x00613FFC, ID `00 06` **alternando con `FF F9` en cada trama** (estado 0x0291; repetir el ID = fallo al instante, 0x69E1) |
| Llave + velocidad | 0x00403FFC | 0x00513FFC (misma disposición; velocidad 11 bits b6-b7, b6 bits 4-5 = 2/3) |
| RPM | 0x01301008 b6-b7 | 0x01601008 b6-b7 (13 bits, actualización b6 bit5) |
| Temperatura motor | 0x01301008 b1 | **0x01213408 b4** (actualización b0 bit3, b2 bits 6-7 = 1/3, máx. 210; rutina 0x4DA4) |
| Gasolina | 0x00C0000A b5 + b7 | **0x0101102A b6 + b7** (b4 = `0F` validez, actualización b2 bit3; rutina 0x3EA5) |
| Estado ABS/STC, mensaje de fallo de frenos | 0x00203DF8 | 0x00313DF8 (bits de mensajes b6-b7 como en 1999; fallo de frenos = b7 bit0) |
| Testigo ABS, reloj, combustible gastado | 0x01400048 | 0x01800048 |
| Airbag | 0x0120200A | 0x0190000A |
| Testigo de airbag | (b7 bit7 es aquí el del cinturón) | 0x0190000A **b7 bit7** (probado en el banco en un 570T; `enableAirbag()`) |
| Testigo del cinturón | 0x0120200A b7 bit7 | **sin localizar** (lo busca `examples/buscar_testigo_2001`) |
| Testigo de batería | 0x01301008 b3 bit1 | mismo bit: en un 570T saca el aviso de "tensión baja" con el triángulo |
| Trama de testigos (brillo, intermitentes, aceite…) | 0x00701008 | 0x01213408 (aquí el b4 es la temperatura) |
| Testigo de freno | 0x01301008 b4 bit7 (0 = encendido) | 0x01601008 b4 bit7 (0 = encendido) |
| Pantalla de marchas | 0x00701008 | **0x01601008 b1** (rutina 0x5805, caracteres en 0xBAFC, **firmware, sin probar en el banco**). Se activa una vez con 0x00613FFC `10 00 00 00 00 00 00 02` (en este DIM se graba en la EEPROM 0x0CC1). Automático (0x01213408 b6 bit1 = 0): b1 bits 0-3 = 0 nada, 1 P, 2 R, 3 N, 4 D, 5 4, 6 3, 7 2, 8 1, 9 L, con 0x01601008 b2 bits 1-2 = 3; 0x01213408 b6 bit3 = W. Manual (b6 bit1 = 1): b1 bits 4-6 = 1-5. Actualización 0x01213408 b6 bits 2 y 4 |
| Texto | 0x00300008 | **0x00400008**, el mismo transporte de 5 tramas (rutina 0x5E48, buffer RAM 0x0242; un carácter 00 lo termina; el tipo C0 del byte 0 es una trama de cursor, no mandarla). Ventana: 0x00C0200E b7 = 05 / 04 como en el de 1999. **Firmware, sin probar en el banco** |
| Pila del mando | 0x00403FFC b1 bit5 | **0x00A1100A b2 bit2** (actualización b2 bit3) |
| Protección reducida | 0x0050000A | **0x01403028 b3 bit2** (actualización b3 bit3): 1 reducida, 0 total, el aviso sale al cambiar |
| Freno de mano | patilla 6 | patilla de entrada PORTB bit4; la librería fuerza su LED (0x0020) con el control de salidas por diagnosis |
| Cinturón | 0x0120200A b7 bit7 (testigo) | **sin testigo**: 0x00313DF8 b4 bit6 (actualización b4 bit7) solo da el gong recordatorio del cinturón |
| Botones del ordenador de a bordo | 0x00203DF8 b1 / b4 bit5 / b6 bit7 | **0x0110300A** (rutina 0x483A): b7 bits 1-5 posición de la ruedecilla + bit0 sentido (actualización b7 bit6), el mismo codificador que en el 1999; b4 bit5 READ (al soltar); b4 bit6 RESET: soltado tras 3-16 cuentas = corto, 50 cuentas = largo (pone a cero la media en las pantallas de velocidad media / consumo medio). **Firmware, sin probar en el banco** |
| Luces largas | 0x00701008 b4 bit4 | **0x01213408 b2 bit2** (actualización b2 bit3): patilla PORTB1 del micro, la única salida de testigo fuera del chip de LED (las largas del 1999 tampoco van en la palabra de LED). **Firmware, sin probar en el banco** |

En esa unidad los mensajes están en sueco (tabla hacia 0x1D58, funciones de condición en 0xBB58). Tabla de tramas recibidas en 0x1A3F.

**Unidad de la temperatura exterior (°C / °F).** No va por CAN: es el parámetro 0x0A de la EEPROM del DIM (0x0CC8, que al arrancar se copia a la RAM 0x03F7 junto con 0x0CB0-0x0CD1 → 0x03DF). 1 = °F (rutina 0x5440: cuartos de grado × 9 / 20 + 32; símbolo en 0x5515), cualquier otro valor = °C; de fábrica 2 (ROM 0xBB3C). Se puede escribir por diagnosis, sin acceso de seguridad: `0x000FFFFE  CC 51 B8 0A 02` (Celsius) o `… 01` (Fahrenheit). Byte 0 = 0xC8 + bytes que siguen, 0x51 = DIM, B8 = escribir parámetro local (tabla 0xBD0B; los parámetros 09/0A/0B/10 no aceptan 0, máximo en ROM 0xBC75 = 2). El DIM contesta en **0x00800009** (byte 2 = F8 aceptado, 7F = rechazado). **Funciona en un 570T (probado en el banco).** Librería: `writeTempUnit(true)`, ejemplo `temp_celsius_2001`. Escríbelo una vez: cada petición es una escritura en la EEPROM.

**Palabra de LED de los testigos (DIM 2001).** El DIM manda una palabra de 16 bits (RAM 0x0087-0x0088, byte de orden 0x82, el mismo chip de LED que el de 1999) a sus controladores de LED. Probado en el banco en un 570T forzando cada bit con el control de salidas por diagnosis `0x000FFFFE  CE 51 B0 09|0A 01 máscara valor` (09 = byte alto, 0A = byte bajo; `CC 51 B0 09|0A 00` devuelve el control; hay que repetirlo cada ~300 ms o el DIM recupera el control solo; solo RAM): 0x0004 presión de aceite, 0x0008 batería, 0x0020 freno de mano (en el firmware sigue la patilla PORTB bit4 del micro), 0x0040 reserva de combustible, 0x0080 fallo de frenos, 0x0100 intermitente del remolque, 0x0200 antiniebla trasero, 0x0400 ABS, 0x0800 tracción (TCS), 0x1000 servicio, 0x2000 SRS, 0x4000 triángulo rojo, 0x8000 triángulo naranja. 0x0001, 0x0002 y 0x0010 aún sin dato. **Entre los 16 LED no está el del cinturón.** La única otra salida de testigo es la patilla PORTB bit1 del micro, que la activa 0x01213408 b2 bit2 (actualización b2 bit3). Ejemplo: `mapa_leds_2001`.

### Avisos de la pantalla del DIM 2001 (qué los provoca)

Sacado del firmware del V70 2001 (textos en sueco en 0x23CA, 32 bytes cada uno; funciones de condición en la tabla 0xBB68, la función *i* es la del texto *i + 1* y devuelve 0 = mostrar). **Sin probar en el banco.** "act." es el bit de actualización del descriptor: sin él, el DIM no coge el valor nuevo.

| Trama | Bits | Valor | Aviso (traducido del sueco) |
|---|---|---|---|
| 0x01213408 | b7 (act. b6 bit0) | bit0 | Conducir despacio, servicio urgente |
| | | bit1 | Servicio de motor necesario |
| | | bit2 | Emisiones, servicio necesario |
| | | bit3 | Sistema del motor, revisar en el próximo servicio |
| | | bit4 | Sistema del motor, servicio necesario |
| | | bit5 | Rendimiento reducido |
| | | bit6 | Tapón del depósito abierto / suelto |
| | | bit7 | Sistema del motor, servicio urgente |
| 0x01213408 | b1 bits 0-3 (sin act.) | 1 / 2 | Caja de cambios: servicio urgente / servicio necesario |
| | | 3 | Selector de marchas, función reducida |
| | | 4 | Caja de cambios, temperatura de aceite alta |
| | | 5 | Cambiar aceite de la caja en el próximo servicio |
| 0x01213408 | b2 bit4 (act. b2 bit5) | 1 | Sin presión de aceite: en marcha "detenerse inmediatamente", parado "parar el motor". Solo con más de 500 rpm y unos segundos después de dar contacto |
| 0x01213408 | b4 (temperatura del motor, act. b0 bit3) | ≥ 189 (≥ 178 en la variante 2) | Temperatura del motor alta: en marcha "detenerse inmediatamente", parado "parar el motor" |
| 0x01213408 | b1 bit7 (act. b0 bit1) | al cambiar | Bloqueo de guantera/maletero (valet) activado / desactivado |
| 0x01601008 | b0 bits 0-2 (act. b0 bit3) | 1 / 2 | Fallo de lámpara: intermitente izquierdo / derecho |
| | | 3 / 4 | Fallo de lámpara: luz de cruce / luz de posición |
| | | 5 / 6 | Fallo de varias lámparas / antiniebla trasero |
| | | 7 | Revisar luces de freno |
| 0x01601008 | b3 bits 1-2 (act. b3 bit3) | 1 | Tensión de batería baja |
| | | 2 | Carga demasiado alta, detenerse con seguridad |
| | | 3 | Sistema eléctrico, servicio necesario |
| 0x01601008 | b6 bit6 (act. b6 bit7) | 1 | Nivel de refrigerante bajo: en marcha "detenerse", parado "parar el motor" / "comprobar nivel" |
| 0x01601008 | b2 bit6 (act. b2 bit7) | 1 | Precalentamiento diésel |
| 0x01601008 | b3 bit7 (act. b2 bit0) | 1 | Rellenar líquido limpiaparabrisas |
| 0x01601008 | b4 bit5 (act. b4 bit6) | 1 | Dirección asistida, servicio necesario |
| 0x01601008 | trama ausente ~100 ciclos | — | Fallo de frenos, detenerse inmediatamente |
| 0x00313DF8 | b7 (act. b6 bit3) | bit0 | Fallo de frenos, servicio urgente |
| | | bit6 | ABS, servicio necesario |
| | | bit7 | DSTC, servicio necesario |
| | | bit4 al cambiar | DSTC activado (0) / desactivado (1) |
| | | bit5 al cambiar | STC activado (0) / desactivado (1) |
| 0x00313DF8 | b6 (act. b6 bit3) | bit0 | STC, servicio necesario |
| | | bit1 | DSTC desactivado, velocidad reducida |
| | | bit2 | STC desactivado, velocidad reducida |
| 0x00313DF8 | b6 bit7 (act. b1 bit3) | al cambiar | Seguro para niños activado (1) / desactivado (0) |
| 0x00513FFC | b5 (act. b5 bit6) | bit0 / bit1 | Puerta del conductor / del acompañante abierta |
| | | bit2 / bit3 | Puerta trasera izquierda / derecha abierta |
| | | bit4 | Maletero (sedán) o portón (familiar) abierto, según la configuración (RAM 0x03E0) |
| 0x00513FFC | b2 bits 0-1 (sin act.) | 1-3 | "FACTORY MODE SERVICE REQUIRED" (con 2 además graba los parciales) |
| 0x0190000A | b7 (act. b5 bit2) | bits 0-4 = 1 o 2 | SRS airbag, servicio urgente |
| | | bit7 (bits 5-6 = 0) | "SRS AIRBAG", solo si la configuración no lleva testigo propio |
| 0x0190000A | trama ausente ~100 ciclos | — | SRS airbag, servicio urgente |
| 0x01403028 | b4 bits 5-7 (act. b3 bit7) | 1 | Inmovilizador, servicio necesario |
| | | 2 | Inmovilizador eléctrico, ver manual |
| | | 4 | Arranque bloqueado, intentar de nuevo |
| 0x01403028 | b3 bit2 (act. b3 bit3) | al cambiar | Alarma: protección reducida (1) / total (0) |
| 0x0071002C | b2 bits 0-1 (act. b2 bit2) | ≠ 0 / 0 | Alarma disparada, revisar el coche / Sistema de alarma, servicio necesario (depende de un estado interno) |
| 0x00A1100A | b2 bit2 (act. b2 bit3) | 1 | Mando a distancia, cambiar la pila |
| 0x00C0200E | b5 bits 3-4 (act. b5 bit5) | 1 / 2 / 3 | ON CALL: servicio necesario / fuera de servicio / caduca pronto (solo con esa configuración) |
| 0x0101102A | b2 bit0 (act. b0 bit1) | 1 | Toma de 12 V trasera conectada (con esa configuración, al quitar el contacto) |
| 0x01800048 | b6 bits 6-7 (sin act.) | 1 / 2 / 3 | Calefactor de combustible / eléctrico / ventilación en marcha o programado (según b4 bit4 y estados internos) |
| 0x01800048 | b4 bits 5-6 (act. b4 bit7) | al cambiar | Calefactor parado: batería baja / combustible bajo |

**Sin CAN:** "Fallo de frenos, servicio urgente" sale con la patilla del MCU PTB3 (RAM 0x0801 bit3), seguramente el sensor de nivel de líquido de frenos. "Régimen máximo, bajar revoluciones" sale por las rpm (más de 6800, o de 5200 en una variante, durante un rato). GNC/GLP y ON CALL dependen de la configuración. "Aviso de derrape" y "Sin presión de aceite, comprobar nivel" nunca se muestran en este firmware, y "Puertas abiertas" tampoco (lee el bit de actualización).

## 14. El DIM 69294-580T (`DIM_P2_580T`, experimental)

Sale de un volcado del firmware de un 580T (HC12 DG128, flash por páginas, textos en francés). **Sin probar en el banco.**

- **Recepción:** el DIM solo mira **ID >> 21** (el byte alto del ID de 29 bits) para distinguir las tramas, y su filtro de entrada exige el **bit 3 del ID a 1**. El resto de bits da igual.
- **Sus propias tramas:** 0x00800009 (respuesta de diagnóstico), 0x01E01266 y 0x03A00002.

- **Agujas (de las lecturas de señales del firmware, no por equivalencia):**

| Señal | Trama (ID >> 21) | Bytes | Bit de actualización |
|---|---|---|---|
| Velocidad (11 bits) | 0x16 | b6 bits 0-2 + b7 | b6 bit3 |
| RPM (13 bits) | **0x11** | b6 bits 0-4 + b7 | b3 bit3 |
| Temp. motor | 0x11 | b4 (el firmware limita a 210) | b0 bit3 |
| Temp. exterior (10 bits) | 0x13 | b4 bits 0-1 + b5 | b4 bit2 |
| Reloj (minutos, 11 bits) | 0x1E | b4 bits 0-2 + b5 | b4 bit3 |
| Contador del cuentakilómetros | 0x03 | b5 | b4 bit0 |
| Contador de combustible gastado | 0x1E | b1 | b6 bit3 |
| Nivel de gasolina | **0x00** | b2 = nivel, válido con b6 bits 1-2 = 3 (lleno = 140 con la variante de depósito 2 = 70 l; 160 / 144 con las variantes 1 / 3) | ninguno |
| Nivel, 2º aforador (variante de depósito 4) | 0x00 | b1, válido con b5 bits 0-1 = 3 | b6 bit4 |
- **Equivalencias con el DIM de 2001** (por los bits de actualización; la librería usa `(ID>>21 << 21) | (ID de 2001 & 0x1FFFFF)`):

| ID >> 21 | Como (2001) | ID de la librería | Coincidencia |
|---|---|---|---|
| 0x16 | 0x00513FFC llave + velocidad | 0x02D13FFC | 71 % |
| 0x13 | 0x01601008 RPM, freno | 0x02601008 | 58 % |
| 0x11 | 0x01213408 testigos + temp. motor | 0x02213408 | 67 % |
| 0x1E | 0x01800048 testigo ABS, reloj | 0x03C00048 | 100 % |
| 0x1B | 0x0190000A airbag | 0x0370000A | 100 % |
| 0x03 | 0x00313DF8 ABS/STC | 0x00713DF8 | dudosa |
| 0x15 / 0x19 / 0x06 | 0x00C0200E / 0x0110300A / 0x01403028 | no se mandan | 100 / 100 / 57 % |

- **Keepalive:** trama de servicio con ID >> 21 = **0x1A** (librería: 0x03413FFC), byte 0 = 01, bytes 6-7 = ID de configuración, alternando con su complemento (misma máquina de estados que el de 2001). **ID de configuración = 0x0009** (`00 09` / `FF F6`): RAM 0x20A9, copiada al arrancar desde la ROM 0x4BBD (copia de arranque de 0x137 bytes de 0x4B14 a 0x2000). 1999 = 0x0003, 2001 = 0x0006. Si aun así se apaga, `examples/prueba_580t` prueba otros valores. El código de servicio 02 es la hora/fecha, como en 2001.
