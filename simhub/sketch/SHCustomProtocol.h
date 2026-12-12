#ifndef __SHCUSTOMPROTOCOL_H__
#define __SHCUSTOMPROTOCOL_H__

// ============================================================================
//  SimHub -> DIM Volvo P2 1999 (conector verde) con la libreria VolvoDIM1999.
//  Basado en el ShCustomProtocol del fork de Flybrick_S60R.
//
//  Como usarlo:
//   1. SimHub > Arduino > My hardware > "Open arduino setup tool": activa "I2C LCD" (16x2)
//      y el protocolo personalizado, y abre el sketch en el Arduino IDE.
//   2. Copia en la carpeta del sketch (sustituyendo los originales): SHCustomProtocol.h,
//      VolvoLCDBuffer.h, SHI2CLcd_PCF8574AT.h y SHI2CLcd_PCF8574T.h.
//      Sin pantalla I2C conectada: descomenta  #define VOLVO_SIN_LCD  en el SHI2CLcd_ que uses.
//   3. En el .ino de SimHub activa  #define INCLUDE_SHCUSTOMPROTOCOL  (y nada mas).
//   4. Sube el sketch al Arduino (conectado al PC de SimHub).
//   5. SimHub > Arduino > Custom protocol: pega la formula de Ncalc.txt.
//
//  La formula Ncalc.txt detecta el juego (BeamNG, Assetto Corsa, ETS2) y saca de cada uno sus luces.
//
//  Campos (separados por comas, en este orden; el texto va el ultimo):
//   1 temp. motor 0-100   2 km/h   3 rpm   4 gasolina %   5 temp. exterior C
//   6 marcha (P R N D 1-5)   7 hora 0-23   8 minuto   9 contacto 0/1
//   10 brillo 0-255   11 largas   12 antinieblas   13 freno (!)   14 intermitente dcho
//   15 intermitente izq   16 emergencia   17 ABS   18 control traccion   19 aceite
//   20 bateria   21 crucero   22 pantalla: 1 = texto de SimHub, 0 = ordenador de a bordo del DIM,
//      2 = ordenador de a bordo + mensajes originales del DIM (puertas, motor, frenos...)
//   23 boton ordenador de a bordo: contador; cada vez que cambia pasa a la siguiente pantalla
//   24 avisos (suma de bits, ver VolvoDIM::AV_... en VolvoDIM1999.h)
//   25 cuentakilometros: 1 = suma km con la velocidad, 0 = quieto
//   26 combustible en el deposito en mililitros (para el consumo del ordenador de a bordo)
//   27 RESET del ordenador de a bordo: contador; cada vez que cambia hace un RESET largo
//      (pone a cero la media que se este viendo: velocidad media o consumo medio)
//   28 guardado periodico: 1 = graba medias y parciales cada 60 s con la orden de diagnostico
//      FF 86 (el DIM se reinicia ~1 s cada vez), 0 = solo al quitar la llave (por defecto)
//   29 texto (hasta 32 caracteres, sin comas)
//
//  Cambiar de pantalla: pantalla_simhub.bat / pantalla_cuadro.bat escriben 1 o 0 en
//  C:\SimHubTemp\pantalla.txt, que lee la formula (sin el archivo: texto de SimHub).
//  Brillo: brillo_mas.bat / brillo_menos.bat cambian C:\SimHubTemp\brillo.txt (0-255);
//  brillo_auto.bat lo borra y vuelve al del juego.
//  Motor roto o calado (contacto puesto y menos de VOLVO_RPM_MOTOR_PARADO rpm): bateria,
//  aceite y triangulo naranja, como en el coche de verdad.
//  pantalla_avisos.bat pone el modo 2; prueba_avisos.bat enseña los mensajes uno a uno.
//  Cuentakilometros: km_on.bat / km_off.bat (C:\SimHubTemp\km.txt). Sin el archivo: quieto.
//  Contacto: guardar_y_apagar.bat quita el contacto aunque el juego siga (C:\SimHubTemp\contacto.txt = 0)
//  y avisa cuando el DIM ya ha guardado; contacto_juego.bat vuelve a usar el del juego.
//  RESET: reset_media.bat (C:\SimHubTemp\reset.txt) pone a cero la media que se ve en pantalla.
//  Guardado cada 60 s: guardado_on.bat / guardado_off.bat (C:\SimHubTemp\guardado.txt). Sin el archivo: no.
//  Siguiente pantalla del ordenador de a bordo: siguiente_pantalla.bat suma 1 en
//  C:\SimHubTemp\boton.txt.
// ============================================================================
#include <Arduino.h>
#include <VolvoDIM1999.h>
#include "VolvoLCDBuffer.h"   // texto de SimHub > Screens (LCD falsa o espejo de una real)

#define VOLVO_ESPERA_GUARDAR 130000UL   // ms con la llave quitada antes de cortar el rele (el DIM guarda a los ~2 min)
#define VOLVO_RPM_MOTOR_PARADO 300   // por debajo, con contacto: motor parado/roto
#define VOLVO_CUENTAS_LITRO 1000.0   // calibracion del consumo: si marca el doble de lo real, pon la mitad
#define VOLVO_PULSOS_KM 500.0        // calibracion del cuentakilometros: si sube el doble de lo real, pon la mitad

// MODELO DE CUADRO: mira la etiqueta blanca de arriba del DIM (YZK P/No 69294-xxx)
//   DIM_P2_1999 -> 69294-150  (probado)
//   DIM_P2_2001 -> 69294-570T (sin probar)
//   DIM_P2_580T -> 69294-580T (experimental, sin probar)
#define VOLVO_MODELO DIM_P2_1999

VolvoDIM VolvoDIM(10, 7, true, VOLVO_MODELO);   // CS del shield v1.2, rele en D7 (HIGH = encendido), modelo de cuadro

class SHCustomProtocol {
private:
  unsigned long tSinContacto = 0;
  String textoActual = "";
  int ultimoBoton = -1;
  long ultimoMl = -1;
  int ultimoReset = -1;

public:
  void setup() {
    VolvoDIM.init();
    VolvoDIM.setOdometerPulsesPerKm(VOLVO_PULSOS_KM);
    VolvoDIM.setFuelCountsPerLiter(VOLVO_CUENTAS_LITRO);
    VolvoDIM.setShutdownDelay(VOLVO_ESPERA_GUARDAR);
  }

  void read() {
    int coolant      = FlowSerialReadStringUntil(',').toInt();
    int kmh          = FlowSerialReadStringUntil(',').toInt();
    int rpm          = FlowSerialReadStringUntil(',').toInt();
    int fuel         = FlowSerialReadStringUntil(',').toInt();
    int outTemp      = FlowSerialReadStringUntil(',').toInt();
    String gear      = FlowSerialReadStringUntil(',');
    int hour         = FlowSerialReadStringUntil(',').toInt();
    int minute       = FlowSerialReadStringUntil(',').toInt();
    int ignition     = FlowSerialReadStringUntil(',').toInt();
    int brightness   = FlowSerialReadStringUntil(',').toInt();
    int highbeam     = FlowSerialReadStringUntil(',').toInt();
    int fog          = FlowSerialReadStringUntil(',').toInt();
    int brake        = FlowSerialReadStringUntil(',').toInt();
    int rightBlinker = FlowSerialReadStringUntil(',').toInt();
    int leftBlinker  = FlowSerialReadStringUntil(',').toInt();
    int hazard       = FlowSerialReadStringUntil(',').toInt();
    int abs          = FlowSerialReadStringUntil(',').toInt();
    int tc           = FlowSerialReadStringUntil(',').toInt();
    int oil          = FlowSerialReadStringUntil(',').toInt();
    int battery      = FlowSerialReadStringUntil(',').toInt();
    int cruise       = FlowSerialReadStringUntil(',').toInt();
    int pantalla     = FlowSerialReadStringUntil(',').toInt();
    int boton        = FlowSerialReadStringUntil(',').toInt();
    unsigned int avisos = FlowSerialReadStringUntil(',').toInt();
    int odometro     = FlowSerialReadStringUntil(',').toInt();
    long ml          = FlowSerialReadStringUntil(',').toInt();
    int reset        = FlowSerialReadStringUntil(',').toInt();
    int guardado     = FlowSerialReadStringUntil(',').toInt();
    String text      = FlowSerialReadStringUntil('\n');

    // contacto: se enciende al momento; se quita tras 1,5 s seguidos sin contacto. Al quitarlo la
    // libreria manda la llave en 0 y espera ~2 min a que el DIM guarde medias y parciales;
    // despues corta el rele. Si vuelve el contacto antes, sigue encendido sin cortar.
    if (ignition) {
      tSinContacto = 0;
      if (!VolvoDIM.ignition()) VolvoDIM.setIgnition(true);
    } else {
      if (tSinContacto == 0) tSinContacto = millis();
      if (VolvoDIM.ignition() && millis() - tSinContacto > 1500) VolvoDIM.setIgnition(false);
      return;
    }

    VolvoDIM.setCoolantTemp(coolant);
    VolvoDIM.setSpeed(kmh);
    VolvoDIM.enableMilageTracking(odometro);
    VolvoDIM.enableDiagSave(guardado == 1, 60000UL);   // solo hace algo con el DIM de 1999
    // consumo: lo que baja el deposito (si sube es que has repostado; saltos de mas de 1 l se ignoran)
    if (ultimoMl >= 0 && ml < ultimoMl && ultimoMl - ml < 1000 && rpm >= VOLVO_RPM_MOTOR_PARADO)
      VolvoDIM.addFuelUsed((ultimoMl - ml) / 1000.0);
    ultimoMl = ml;
    VolvoDIM.setRpm(rpm);
    VolvoDIM.setGasLevel(fuel);
    VolvoDIM.setOutdoorTemp(outTemp);
    // el cuadro solo tiene P R N D W y 1-5: de la 6.a en adelante (camiones) se muestra D
    gear.trim();
    if (gear.length() > 1 || (gear.length() == 1 && gear[0] > '5' && gear[0] <= '9')) VolvoDIM.setGearPosText('D');
    else VolvoDIM.setGearPosText(gear.c_str());
    VolvoDIM.setTimeHM(hour, minute);
    VolvoDIM.setTotalBrightness(brightness);
    VolvoDIM.enableHighBeam(highbeam);
    VolvoDIM.enableFog(fog);
    VolvoDIM.enableBrake(brake);
    // SimHub manda el intermitente ya parpadeando (blink() en la formula)
    if (hazard) VolvoDIM.setBlinkerDirect(1, 1);
    else VolvoDIM.setBlinkerDirect(leftBlinker, rightBlinker);
    VolvoDIM.enableAbs(abs ? 1 : 0);
    VolvoDIM.enableTraction(tc ? 1 : 0);
    bool motorParado = rpm < VOLVO_RPM_MOTOR_PARADO;
    VolvoDIM.enableOil(oil || motorParado);
    VolvoDIM.enableBattery(battery || motorParado);
    VolvoDIM.enableOrangeTriangleSolid(motorParado);

    // modo 2: mensajes originales del DIM
    if (pantalla == 2) {
      if (motorParado && kmh > 5) avisos |= VolvoDIM::AV_PARAR;     // calado en marcha
      if (battery && !motorParado) avisos |= VolvoDIM::AV_BATERIA;  // carga mal con el motor en marcha
      VolvoDIM.setDimMessages(avisos);
      // aviso de bateria baja: tambien el testigo de bateria
      // (OJO: con el testigo encendido el DIM puede cambiar el texto a "sistema electrico, servicio")
      if (avisos & VolvoDIM::AV_BATERIA) VolvoDIM.enableBattery(1);
    } else VolvoDIM.setDimMessages(0);
    VolvoDIM.enableCruise(cruise);

    // boton del ordenador de a bordo: pulsa cuando cambia el contador (no al arrancar)
    if (ultimoBoton >= 0 && boton != ultimoBoton) VolvoDIM.tripButton();
    ultimoBoton = boton;
    if (ultimoReset >= 0 && reset != ultimoReset) VolvoDIM.tripReset(true);   // RESET largo (~15 s)
    ultimoReset = reset;

    text.trim();
    if (pantalla != 1) {   // ordenador de a bordo del DIM (0 y 2): se quita el texto de SimHub
      VolvoLCD_cambiado = true;   // al volver a modo SimHub se reenvia lo que haya
      textoActual = ""; VolvoDIM.clearCustomText();   // tambien quita la pantalla de texto del ciclo
      return;
    }
    if (text.length() == 0 && VolvoLCD_usado) {   // sin texto en la formula: lo de SimHub > Screens
      if (!VolvoLCD_cambiado) return;
      VolvoLCD_cambiado = false;
      char t[33];
      memcpy(t, VolvoLCD_buf[0], 16);
      memcpy(t + 16, VolvoLCD_buf[1], 16);
      t[32] = 0;
      text = String(t);
      bool vacio = true;
      for (byte i = 0; i < 32; i++) if (t[i] != ' ') { vacio = false; break; }
      if (vacio) text = "";
    }
    if (text != textoActual) {   // solo se toca la pantalla si cambia el texto
      textoActual = text;
      if (text.length()) VolvoDIM.setCustomText(text.c_str());
      else VolvoDIM.clearCustomText();
    }
  }

  void loop() { VolvoDIM.simulate(); }
  void idle() { VolvoDIM.simulate(); }
};

#endif
