/*
  VolvoDIM1999.h - Control del cuadro (DIM) Volvo P2 de 1999, conector verde.

  Adaptacion de VolvoDIMLib (Andrew J. Gabler, 2021; fork de Flybrick_S60R, 2025)
  a los IDs y senales sacados del firmware del DIM de 1999.
  Licencia: GPL-3.0 (igual que la libreria original).
  Misma clase (VolvoDIM) y mismos nombres de funciones para que los sketches
  existentes funcionen cambiando solo el #include.

  Diferencias con la libreria original:
   - setSpeed() en km/h, setOutdoorTemp() en grados C.
   - El cuentakilometros solo suma si se activa (enableMilageTracking) y nunca resta.
   - Sin modo diagnostico: el cuadro se mantiene despierto con el keepalive normal.
   - Freno de mano (P), check-engine, lambda y service no van por CAN en este cuadro.
*/
#ifndef VolvoDIM1999_h
#define VolvoDIM1999_h

#include <Arduino.h>
#include <SPI.h>
#include "mcp2515_can.h"

enum { DIM_P2_1999 = 0, DIM_P2_2001 = 1, DIM_P2_580T = 2 };   // modelos de cuadro
// Por el YZK P/No de la etiqueta del DIM / by the YZK P/No on the DIM label
enum { DIM_YZK_150 = DIM_P2_1999, DIM_YZK_570T = DIM_P2_2001, DIM_YZK_580T = DIM_P2_580T };

class VolvoDIM
{
  public:
    // csPin: CS del shield (10 en el Seeed v1.2). relayPin: rele que alimenta el DIM (0 = sin rele).
    // releActivoAlto: true si el rele se activa con HIGH.
    // modelo: DIM_P2_1999 (por defecto, probado) o DIM_P2_2001 (sin probar; sin marchas, texto ni botones
    // del ordenador de a bordo de momento)
    VolvoDIM(int SPI_CS_PIN, int relayPin = 0, bool releActivoAlto = true, byte modelo = DIM_P2_1999);
    byte modelo() { return _m; }
    // ID de configuracion del keepalive (bytes 6-7 de la trama de servicio, codigo 01).
    // 1999 = 0x0003, 2001 = 0x0006; 580T = 0x0009 (del firmware). Se puede cambiar en cualquier momento.
    void setConfigId(unsigned int id);

    // --- arranque y bucle ---
    void init();                 // inicia el CAN, enciende el rele y despierta el cuadro
    void simulate();             // llamar en loop() lo mas a menudo posible
    void powerOn();
    void powerOff();
    void gaugeReset();           // corta la corriente 2 s y vuelve a arrancar
    void sweepGauges();          // barrido de agujas (sin diagnostico, ~3 s)
    void setIgnition(bool on);   // false = quita la llave, espera a que el DIM guarde (~2 min) y corta el rele; true = enciende
    void setShutdownDelay(unsigned long ms);   // espera antes de cortar el rele (por defecto 130000 ms; 0 = corta ya, no guarda)
    bool ignition();

    // --- agujas ---
    void setSpeed(int kmh);      // km/h, sin limite (por encima de 260 extrapola)
    void setRpm(int rpm);        // rpm, sin limite (por encima de 8000 extrapola)
    void setCoolantTemp(int range);  // 0-100 (0 = frio, 50 = centro, 100 = rojo)
    void setGasLevel(int level); // 0-100 %

    // --- calibracion (tablas guardadas en la EEPROM con el ejemplo "calibracion") ---
    static const byte CAL_NV = 14;           // velocidad: 0, 20, 40 ... 260 km/h
    static const byte CAL_NR = 9;            // rpm: 0, 1000 ... 8000
    void setSpeedRaw(unsigned int v);        // valor en bruto (sin calibrar), 0-2047
    void setRpmRaw(unsigned int v);          // valor en bruto, 0-8191
    bool loadCalibration();                  // la lee init() solo; true si habia calibracion
    void saveCalibration();
    void clearCalibration();                 // vuelve a las formulas por defecto
    unsigned int calSpeed[CAL_NV];           // valor bruto para cada punto de velocidad
    unsigned int calRpm[CAL_NR];             // valor bruto para cada punto de rpm
    bool calOk;

    // --- pantallas ---
    void setTime(int minutos);   // minutos desde medianoche (0-1439)
    void setTimeHM(int hora, int minuto);
    int  clockToDecimal(int hour, int minute, int PM);   // compatible con la original (12 h)
    void setOutdoorTemp(int gradosC);   // -40..+80
    double celsToFahr(double temp);
    void setGearPosText(const char* gear);   // "P","R","N","D","W","1".."5", "" = nada; en 2001 tambien "L"
    void setGearPosText(char gear);
    void setGearPosInt(int gear);            // 0 = N, 1-5, -1 = R
    void setCustomText(const char* text);    // hasta 32 caracteres (2 lineas de 16)
    void displayText(const char* text);      // igual que setCustomText (compatibilidad Simhub)
    void clearCustomText();
    // Mensajes originales del DIM (salen en el idioma del cuadro). Suma de bits:
    static const unsigned int AV_PUERTA_COND = 1, AV_PUERTA_PAS = 2, AV_PUERTA_TI = 4, AV_PUERTA_TD = 8,
      AV_MALETERO = 16, AV_PARAR = 32 /* "parar vehic. volver a arrancar" */, AV_REFRIGERANTE = 64 /* comprobar refrigerante */,
      AV_BATERIA = 128 /* bateria baja (con el testigo de bateria: sistema electrico) */, AV_MOTOR = 256 /* sistema motor servicio urgente */,
      AV_CAMBIO = 512 /* transmision servicio necesario */, AV_FRENOS = 1024 /* fallo de frenos */, AV_TAPON = 2048 /* tapon combustible abierto */;
    void setDimMessages(unsigned int m);     // 0 = ninguno
    void tripButton();                       // siguiente pantalla del ordenador de a bordo
    void tripButtonBack();                   // pantalla anterior
    void tripReset(bool larga = false);      // boton RESET (corta ~0,8 s; larga ~15 s = pone a cero la media que se ve)
    void readButton();                       // boton READ (avisos)
    // consumo (ordenador de a bordo): combustible gastado; el DIM calcula l/100 km y autonomia
    void addFuelUsed(float litros);
    void setFuelCountsPerLiter(float c);     // calibracion (por defecto 1000)
    // cuentakilometros (total y parciales): suma segun la velocidad de setSpeed(). Nunca resta.
    void enableMilageTracking(int on);       // 1 = suma km, 0 = quieto
    // Guardado periodico de medias y parciales con la orden de diagnostico 0x000FFFFE [FF 86] (solo DIM 1999).
    // El DIM graba en su EEPROM y se REINICIA (watchdog): agujas y pantalla se apagan ~1 s cada vez.
    // Desgasta la EEPROM (rota 5 bloques). Apagado por defecto; sin el, solo guarda al quitar la llave.
    void enableDiagSave(bool on, unsigned long intervalMs = 60000UL);
    // Unidad de la temperatura exterior en la pantalla (solo DIM 2001 / 570T). Escribe UNA vez la EEPROM del
    // cuadro por diagnosis: 0x000FFFFE [CC 51 B8 0A 02/01]. No llamar en cada loop (desgasta la EEPROM).
    // Devuelve false si el perfil no es DIM_P2_2001. La respuesta llega con diagReply().
    bool writeTempUnit(bool celsius);
    // Ultima respuesta de diagnosis del cuadro (ID 0x00800009). true si ha llegado una nueva; d = 8 bytes.
    // Byte 2: 0xF8 = escritura aceptada; 0x7F = rechazada (byte 3 = servicio, byte 4 = codigo).
    bool diagReply(byte d[8]);

    // --- acceso en bruto (para buscar senales): t = 0-6 (airbag, ABS, ESP, llave, estado, gasolina, velocidad) ---
    unsigned long frameId(byte t);
    byte rawByte(byte t, byte b);
    void rawBit(byte t, byte b, byte mask, bool on);
    void sendRaw(unsigned long id, const byte d[8]);
    void setOdometerPulsesPerKm(float p);    // calibracion: pulsos del contador por km (por defecto 500, medido en el banco)

    // --- iluminacion ---
    void setTotalBrightness(int value);      // 0-256
    void setLcdBrightness(int value);
    void setOverheadBrightness(int value);

    // --- intermitentes ---
    void setLeftBlinker(int state);
    void setRightBlinker(int state);
    void setLeftBlinkerSolid(int state);
    void setRightBlinkerSolid(int state);
    void setBlinker(int right, int left, int hazard);
    void setBlinkerDirect(int left, int right);   // sin parpadeo propio: sigue tal cual lo que manda el juego
    void enableTrailer(int enabled);

    // --- testigos ---
    void enableHighBeam(int enabled);
    void enableFog(int enabled);
    void enableBrake(int enabled);           // testigo (!) de freno
    void enableOil(int enabled);
    void enableBattery(int enabled);
    void enableCruise(int enabled);
    void enableSeatbelt(int enabled);        // 1999: 0x0120200A b7 bit7. 2001: aun sin localizar (no hace nada)
    void enableAirbag(int enabled);          // 2001/580T: trama de airbag b7 bit7 (probado en el 570T)
    void enableRedTriangle(int enabled);
    void enableOrangeTriangle(int enabled);  // parpadeante
    void enableOrangeTriangleSolid(int enabled);  // fijo (sin mensaje)
    void enableAbs(int mode);                // 0 apagado, 1 parpadeo, 2 fijo
    void enableTraction(int mode);           // 0 apagado, 1 parpadeo, 2 fijo

    // --- avisos de texto conocidos ---
    void dieselPreheat(int on);              // "PRECALENT. DIESEL"
    void powerSteeringService(int on);       // "DIR. ASIST. NECES. INTERV."
    void remoteControlBattery(int on);       // "MANDO DISTANCIA CAMBIAR PILA"
    void reducedGuard(int on);               // "PROTEC. REDUCIDA CONSULTE MANUAL"
    void washerFluid(int on);                // "RELLENAR LIQUIDO LIMPIAPARABRISAS" + triangulo

    // --- compatibilidad con la original (en este cuadro no hacen nada) ---
    void setError(int error);
    void engineServiceRequiredOrange(int on);
    void reducedBrakePerformanceOrange(int on);
    void fuelFillerCapLoose(int on);
    void engineSystemServiceUrgentRed(int on);
    void brakePerformanceReducedRed(int on);
    void reducedEnginePerformanceRed(int on);
    void slowDownOrShiftUpOrange(int on);
    void reducedEnginePerformanceOrange(int on);
    void enableParkingBrake(int enabled);    // 1999: va por cable (pin 6). 2001: se fuerza su LED por diagnosis
    // 2001: calefactor auxiliar. tipo 1 combustible, 2 electrico, 3 ventilacion; enMarcha -> aviso "<tipo> ON"
    void setAuxHeater(byte tipo, bool enMarcha);
    void clearServiceMessage(int enabled);
    void enableDisableDingNoise(int on);
    void enableSerialErrorMessages();
    void disableSerialErrorMessages();
    void sendCANMessage(unsigned long canId, byte data[8]);

  private:
    mcp2515_can* _can;
    int  _relayPin;
    bool _releAlto;
    bool _errSerial;
    byte _f[7][8];               // las 7 tramas de estado
    byte _cnt;                   // contador rodante (byte0 bits 7-6)
    bool _cfgImpar;
    byte _m; unsigned int _cfgId; bool _sinTemp, _sinGasol; void esperarDatos();
    bool _triFijo, _triParpadeo; void pintarTriangulo();
    bool _odoOn; float _odoPulsosKm; float _odoResto; int _kmh;
    byte _rueda; unsigned long _tReset, _tApagar, _msGuardar; float _litrosResto, _cuentasLitro;
    unsigned long _tKa, _tFon, _tTxt, _tCfg;
    bool _diagSave; unsigned long _diagMs, _tDiag, _tReWake;
    bool _diagNueva; byte _diagResp[8]; void recibir();
    byte _ex[3][8]; byte _exOn;                  // 2001: tramas extra (0x00A1100A mando, 0x01403028 alarma, 0x0110300A botones)
    byte _ledMask, _ledVal; unsigned long _tLed; // 2001: LED forzados por diagnosis (byte bajo de la palabra)
    bool _batLamp, _batMsg;
    byte _marchaCfg; unsigned long _tMarchaCfg;   // 2001: veces que falta mandar 0x00613FFC 10 .. 02
    byte _blinker;               // 0 nada, 1 izq, 2 dcha, 3 emergencia
    bool _blinkerFijo;
    char _texto[33];
    bool _textoOn;
    bool _reducedGuard;
    bool _contacto;
    byte _txtPaso;               // 0-6: envio escalonado de ventana + texto (7 = nada)
    bool _ventanaPend;
    unsigned long _tTxtF;
    void pasoTexto(byte i);
    void marcha2001(char g);
    void enviar(unsigned long id, const byte* d);
    void enviar8(unsigned long id, byte b0, byte b1, byte b2, byte b3, byte b4, byte b5, byte b6, byte b7);
    void cargarTramas();
    void despertar();
    void mandarTexto();
    void ventana(bool on);
    void setBit(byte t, byte b, byte mask, bool on);
    void err(const __FlashStringHelper* m);
};
#endif
