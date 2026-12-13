/*
  VolvoDIM1999.cpp - Control del cuadro (DIM) Volvo P2 de 1999, conector verde, y (sin probar)
  del DIM P2 de 2001 (DIM_P2_2001).
  Basado en VolvoDIMLib (Andrew J. Gabler 2021, fork de Flybrick_S60R 2025).
  Senales sacadas del firmware del propio DIM (ver DIM_P2_1999_descubrimientos.txt).
*/
#include "VolvoDIM1999.h"
#include <EEPROM.h>

static const int CAL_DIR = 0;              // direccion en la EEPROM
static const byte CAL_MAGIC[2] = {0x56, 0x31};   // "V1"

// ---- IDs (29 bits, 125 kbps) ----
static const unsigned long ID_KEEPALIVE = 0x00613FFCUL;   // red: [01 .. 00 03] / [01 .. FF FC] cada 100 ms
static const unsigned long ID_WAKE      = 0x00400008UL;   // despertar (una vez al encender)
static const unsigned long ID_TEXTO     = 0x00300008UL;   // texto propio
static const unsigned long ID_VENTANA   = 0x00C0200EUL;   // ventana de texto
static const unsigned long ID_GUARD     = 0x0050000AUL;   // "PROTEC. REDUCIDA"

// Las 7 tramas de estado ("todo bien"), por modelo de cuadro. El byte 0 lleva el contador en los bits 7-6.
// [0] = DIM P2 1999 (conector verde, firmware 68HC08, probado en el banco)
// [1] = DIM P2 2001 (V70 2001, firmware 68HC12 "V70-2001-DIM.bin"; sacado del firmware, SIN PROBAR)
enum { T_SRS = 0, T_ABS, T_ESP, T_LLAVE, T_ESTADO, T_GASOL, T_VEL };
static const unsigned long IDS[3][7] PROGMEM = {
  { 0x0120200AUL,   // 0 airbag/cinturon/triangulo rojo (byte5 bit2 = actualizacion)
    0x01301008UL,   // 1 frenos, RPM (b6-b7), temp. motor (b1), temp. exterior (b4-b5), bateria
    0x00203DF8UL,   // 2 ABS, CRUISE, texto permitido, odometro (b5)
    0x01400048UL,   // 3 testigo ABS, reloj (b4-b5), combustible gastado (b1)
    0x00701008UL,   // 4 brillo, intermitentes, largas, antiniebla, aceite, marcha, remolque
    0x00C0000AUL,   // 5 gasolina (b5 + b7)
    0x00403FFCUL }, // 6 llave + velocidad (b6-b7). OJO: byte3 bits 0-1 = 0 con bit6 -> gong
  { 0x0190000AUL,   // 0 airbag
    0x01601008UL,   // 1 frenos, RPM (b6-b7), temp. exterior (b4-b5). b1 = marcha (no temperatura)
    0x00313DF8UL,   // 2 ABS/STC, traccion, odometro (b5)
    0x01800048UL,   // 3 testigo ABS, reloj, combustible gastado
    0x01213408UL,   // 4 brillo, intermitentes, antiniebla, aceite... y TEMPERATURA DEL MOTOR (b4)
    0x0101102AUL,   // 5 gasolina (b6 + b7)
    0x00513FFCUL }, // 6 llave + velocidad (b6-b7)
  // 69294-580T (68HC12 DG128). El DIM solo mira el byte alto del ID (ID >> 21) y que el bit 3 sea 1;
  // los bits bajos se dejan como en 2001. Equivalencias por los bits de actualizacion y por las lecturas
  // de senales del firmware (velocidad 0x16 b6-b7, RPM 0x11 b6-b7, temp. motor 0x11 b4, reloj 0x1E b4-b5,
  // temp. exterior 0x13 b4-b5, cuentakilometros 0x03 b5, combustible gastado 0x1E b1). SIN PROBAR.
  { 0x0370000AUL,   // 0 airbag            (ID>>21 = 0x1B, como 0x0190000A)
    0x02601008UL,   // 1 freno, temp. exterior (0x13, como 0x01601008; aqui sin RPM)
    0x00713DF8UL,   // 2 ABS/STC           (0x03, como 0x00313DF8; equivalencia dudosa)
    0x03C00048UL,   // 3 testigo ABS, reloj, combustible gastado (0x1E, como 0x01800048)
    0x02213408UL,   // 4 testigos + temp. motor + RPM (0x11, como 0x01213408)
    0x0001102AUL,   // 5 gasolina (ID>>21 = 0x00): b2 = nivel (b6 bits 1-2 = 3 valido), b1 = 2o aforador (b5 bits 0-1 = 3)
    0x02D13FFCUL }  // 6 llave + velocidad (0x16, como 0x00513FFC)
};
static const byte INI[3][7][8] PROGMEM = {
  { {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00},
    {0x08, 0xAA, 0xB3, 0x55, 0xD4, 0x50, 0xA0, 0x00},   // temp. motor centro, exterior +20 C, RPM 0
    {0x00, 0x40, 0x8B, 0x80, 0x15, 0x00, 0x08, 0x00},
    {0x00, 0x00, 0xF0, 0x00, 0x88, 0x00, 0x0C, 0x00},   // reloj 0:00
    {0x02, 0x40, 0x20, 0x88, 0xA8, 0xFF, 0x75, 0x00},   // brillo maximo
    {0x00, 0x00, 0x01, 0x0F, 0x00, 0x50, 0x00, 0x50},   // deposito lleno
    {0x1E, 0x42, 0xAE, 0xAA, 0xE0, 0x0B, 0x28, 0x00} }, // llave en marcha, 0 km/h
  { {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00},
    {0x08, 0x00, 0xB3, 0x49, 0xD4, 0x50, 0xA0, 0x00},   // b3: actualizacion en bits 0,3,6; b1 = marcha (0)
    {0x00, 0x0C, 0x0B, 0x80, 0x81, 0x00, 0x08, 0x00},   // traccion apagada, mensajes de frenos a 0
    {0x00, 0x00, 0xF0, 0x00, 0x88, 0x00, 0x0C, 0x00},
    {0x0B, 0x40, 0xE8, 0x88, 0xAA, 0xFF, 0x75, 0x00},   // b4 = temp. motor (centro); b2 bits 6-7 = valida
    {0x0A, 0x08, 0x18, 0x00, 0x0F, 0x00, 0x50, 0x50},   // b4 = validez, b6 + b7 = deposito lleno
    {0x1E, 0x42, 0xAE, 0xAA, 0xE0, 0x0B, 0x28, 0x00} }
  ,
  { {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00},
    {0x08, 0x00, 0xB3, 0x49, 0xD4, 0x50, 0xA0, 0x00},   // b3: actualizacion en bits 0,3,6; b1 = marcha (0)
    {0x00, 0x0C, 0x0B, 0x80, 0x81, 0x00, 0x08, 0x00},   // traccion apagada, mensajes de frenos a 0
    {0x00, 0x00, 0xF0, 0x00, 0x88, 0x00, 0x0C, 0x00},
    {0x0B, 0x40, 0xE8, 0x88, 0xAA, 0xFF, 0x40, 0x00},   // 580T: b6 bits 0-4 + b7 = RPM (0); b3 bit3 = su actualizacion
    {0x00, 0x46, 0x46, 0x00, 0x00, 0x03, 0x16, 0x00},   // 580T: b2/b1 = nivel (140 = lleno), b5/b6 = validos, b6 bit4 = actualizacion
    {0x1E, 0x42, 0xAE, 0xAA, 0xE0, 0x0B, 0x28, 0x00} }   // 580T: igual que 2001
};
// ID de configuracion del keepalive (0x00613FFC codigo 01, bytes 6-7). Se alterna con su complemento
// en tramas seguidas: el de 2001 lo exige (si se repite el mismo, fallo y apagado al instante).
static const unsigned int CFG_ID[3] = { 0x0003, 0x0006, 0x0009 };   // 580T: RAM 0x20A9, copiada al arrancar de la ROM 0x4BBD
// Trama de servicio (codigo 01 = keepalive). En el 580T es la del byte alto 0x1A.
static const unsigned long ID_KA[3] = { 0x00613FFCUL, 0x00613FFCUL, 0x03413FFCUL };

VolvoDIM::VolvoDIM(int SPI_CS_PIN, int relayPin, bool releActivoAlto, byte modelo)
{
  _m = modelo > DIM_P2_580T ? DIM_P2_1999 : modelo;
  _cfgId = CFG_ID[_m];
  _diagSave = false; _diagMs = 60000UL; _tDiag = 0; _tReWake = 0;
  _diagNueva = false; memset(_diagResp, 0, 8);
  _marchaCfg = 0; _tMarchaCfg = 0;
  memset(_ex, 0, sizeof(_ex)); _exOn = 0; _ledMask = 0; _ledVal = 0; _tLed = 0; _batLamp = _batMsg = false;
  _ex[0][2] = 0x08;   // 0x00A1100A b2 bit3 = actualizacion de "pila del mando"
  _ex[1][3] = 0x88;   // 0x01403028 b3 bit3 (proteccion alarma) y bit7 (inmovilizador = 0, OK) = actualizacion
  _ex[2][7] = 0x40;   // 0x0110300A b7 bit6 = actualizacion de la ruedecilla
  _can = new mcp2515_can(SPI_CS_PIN);
  _relayPin = relayPin;
  _releAlto = releActivoAlto;
  _errSerial = false;
  _cnt = 0; _cfgImpar = false;
  _tKa = _tFon = _tTxt = _tCfg = 0;
  _rueda = 0; _tReset = 0; _tApagar = 0; _msGuardar = 130000UL; _litrosResto = 0; _cuentasLitro = 1000.0;
  _sinTemp = _sinGasol = true;
  _triFijo = _triParpadeo = false;
  _odoOn = false; _odoPulsosKm = 500.0; _odoResto = 0; _kmh = 0;
  _blinker = 0; _blinkerFijo = false;
  _texto[0] = 0; _textoOn = false; _reducedGuard = false;
  calOk = false;
  _contacto = true;
  _txtPaso = 7; _ventanaPend = false; _tTxtF = 0;
  cargarTramas();
}

void VolvoDIM::cargarTramas()
{
  for (byte t = 0; t < 7; t++)
    for (byte b = 0; b < 8; b++) _f[t][b] = pgm_read_byte(&INI[_m][t][b]);
}

void VolvoDIM::err(const __FlashStringHelper* m) { if (_errSerial) Serial.println(m); }

void VolvoDIM::enviar(unsigned long id, const byte* d) { _can->sendMsgBuf(id, 1, 8, (byte*)d); }

void VolvoDIM::enviar8(unsigned long id, byte b0, byte b1, byte b2, byte b3, byte b4, byte b5, byte b6, byte b7)
{
  byte d[8] = {b0, b1, b2, b3, b4, b5, b6, b7};
  enviar(id, d);
}

void VolvoDIM::setBit(byte t, byte b, byte mask, bool on)
{
  if (on) _f[t][b] |= mask; else _f[t][b] &= ~mask;
}

// ------------------------------------------------------------------ arranque
// Al despertar el cuadro, la temperatura y la gasolina no se mandan hasta que el programa
// las ponga (setCoolantTemp / setGasLevel): la temperatura va sin su bit de actualizacion
// (0x01301008 byte2 bit5), asi que el DIM no la toma y la aguja se queda en reposo; la
// trama de la gasolina (0x00C0000A) no se envia, asi las agujas no saltan a valores viejos.
void VolvoDIM::esperarDatos() { _sinTemp = _sinGasol = true; }

void VolvoDIM::powerOn()
{
  if (_relayPin > 0) { pinMode(_relayPin, OUTPUT); digitalWrite(_relayPin, _releAlto ? HIGH : LOW); }
}

void VolvoDIM::powerOff()
{
  if (_relayPin > 0) { pinMode(_relayPin, OUTPUT); digitalWrite(_relayPin, _releAlto ? LOW : HIGH); }
}

void VolvoDIM::despertar()
{
  unsigned long t0 = millis();
  while (millis() - t0 < 300) simulate();
  if (_m == DIM_P2_1999) enviar8(ID_WAKE, 0x9E, 0x02, 0xAE, 0xAA, 0xE0, 0x0B, 0x43, 0x35);   // en 2001 este ID es otra cosa
  t0 = millis();
  while (millis() - t0 < 1500) simulate();
  _tCfg = 0;   // manda ya la config de la pantalla de marchas
  if (_textoOn) { _ventanaPend = true; mandarTexto(); }
}

void VolvoDIM::init()
{
  while (CAN_OK != _can->begin(CAN_125KBPS, MCP_16MHz)) delay(100);
  loadCalibration();
  esperarDatos();
  powerOn();
  despertar();
}

// Al quitar el contacto no se corta el rele en el momento: primero se manda la llave en
// posicion 0 (0x00403FFC byte0 bits 0-2) unos segundos. Asi el DIM guarda en su EEPROM las medias
// del ordenador de a bordo y los parciales (firmware 0x8FE2 -> 0x8D8E -> 0x8E13: cuenta atras de
// 55 ciclos con la llave quitada y luego graba 56 bytes desde 0x0267). Cada ciclo de esa cuenta
// atras son ~2 s (rutina 0x1BAB, llamada cada 200 pasadas), asi que tarda casi 2 minutos, como
// en el coche. Si se corta antes, al encender vuelven los valores viejos.
void VolvoDIM::setIgnition(bool on)
{
  if (on == _contacto) return;
  _contacto = on;
  if (on) {
    bool encendido = _tApagar != 0;   // estaba guardando: el rele sigue encendido
    _tApagar = 0;
    _f[T_VEL][0] = pgm_read_byte(&INI[_m][T_VEL][0]);   // llave en marcha
    if (!encendido) { esperarDatos(); powerOn(); despertar(); }
  } else {
    _f[T_VEL][0] = pgm_read_byte(&INI[_m][T_VEL][0]) & ~0x07;   // llave quitada
    setSpeed(0); setRpm(0);
    _tApagar = millis() + _msGuardar; if (!_tApagar) _tApagar = 1;
  }
}

bool VolvoDIM::ignition() { return _contacto; }

void VolvoDIM::gaugeReset()
{
  powerOff();
  delay(2000);
  powerOn();
  despertar();
}

// ------------------------------------------------------------------ bucle
void VolvoDIM::simulate()
{
  unsigned long ahora = millis();
  if (_tApagar && (long)(ahora - _tApagar) >= 0) {   // ya ha guardado: se corta el rele
    _tApagar = 0;
    powerOff();
    _f[T_VEL][0] = pgm_read_byte(&INI[_m][T_VEL][0]);
  }
  if (!_contacto && !_tApagar) {   // cuadro apagado: no se manda nada
    recibir();
    return;
  }

  // guardado periodico por diagnostico (opcional, solo 1999): FF 86 -> graba 56 bytes y se reinicia
  if (_diagSave && _m == DIM_P2_1999 && _contacto) {
    if (_tDiag == 0) _tDiag = ahora;
    if (ahora - _tDiag >= _diagMs) {
      _tDiag = ahora;
      enviar8(0x000FFFFEUL, 0xFF, 0x86, 0, 0, 0, 0, 0, 0);
      _tReWake = ahora + 400;   // tras el reinicio vuelve a despertar pantalla y testigos
      if (_tReWake == 0) _tReWake = 1;
    }
  }
  if (_tReWake && (long)(ahora - _tReWake) >= 0) {
    _tReWake = 0;
    enviar8(ID_WAKE, 0x9E, 0x02, 0xAE, 0xAA, 0xE0, 0x0B, 0x43, 0x35);
  }

  // keepalive de red (sin el, el DIM se apaga a los ~5 s)
  if (ahora - _tKa >= 100) {
    _tKa = ahora;
    unsigned int id = _cfgImpar ? (unsigned int)~_cfgId : _cfgId;
    enviar8(ID_KA[_m], 0x01, 0, 0, 0, 0, 0, id >> 8, id & 0xFF);
    _cfgImpar = !_cfgImpar;
  }

  // config de red: activa la pantalla de marchas (variable 0x0A5A del DIM = 2)
  if (_m == DIM_P2_1999 && (_tCfg == 0 || ahora - _tCfg >= 1000)) {
    _tCfg = ahora;
    enviar8(ID_KEEPALIVE, 0x10, 0, 0, 0, 0, 0, 0, 0x02);
    if (_reducedGuard) enviar8(ID_GUARD, 0, 0, 0, 0x03, 0, 0, 0, 0);
  }
  // 2001: la misma orden activa la pantalla de marchas, pero la GRABA en la EEPROM (0x0CC1, RAM 0x03F0;
  // 1 = apagada, 2 = encendida). Se manda solo 3 veces (1 por segundo) tras el primer setGearPos.
  // 2001: LED forzados por diagnosis (B0 0A 01 mascara valor); hay que repetirlo o el DIM recupera el control
  if (_m == DIM_P2_2001 && _ledMask && _contacto && ahora - _tLed >= 300) {
    _tLed = ahora;
    enviar8(0x000FFFFEUL, 0xCE, 0x51, 0xB0, 0x0A, 0x01, _ledMask, _ledVal, 0x00);
  }
  if (_m == DIM_P2_2001 && _marchaCfg && _contacto && ahora - _tMarchaCfg >= 1000) {
    _tMarchaCfg = ahora;
    _marchaCfg--;
    enviar8(ID_KEEPALIVE, 0x10, 0, 0, 0, 0, 0, 0, 0x02);
  }

  // tramas de estado cada 50 ms, con contador rodante (el DIM descarta las repetidas)
  if (ahora - _tFon >= 50) {
    _tFon = ahora;
    bool fase = (ahora / 450) & 1;   // intermitentes ~67 destellos/min
    for (byte t = 0; t < 7; t++) {
      if (t == T_GASOL && _sinGasol) continue;   // sin dato de gasolina todavia
      byte d[8];
      memcpy(d, _f[t], 8);
      if (_sinTemp) {   // sin dato de temperatura: sin bit de actualizacion, el DIM no la toma
        if (_m == DIM_P2_1999 && t == T_ABS) d[2] &= ~0x20;
        if (_m != DIM_P2_1999 && t == T_ESTADO) d[0] &= ~0x08;
      }
      d[0] = (d[0] & 0x3F) | (_cnt << 6);
      if (t == T_ESTADO) {
        byte bl = (_blinkerFijo || fase) ? _blinker : 0;
        d[3] = (d[3] & 0x9F) | (bl << 5);
      }
      enviar(pgm_read_dword(&IDS[_m][t]), d);
    }
    // 2001: tramas que la libreria solo manda si se ha usado su funcion (despues ya no se dejan de mandar)
    if (_m == DIM_P2_2001) {
      static const unsigned long EXID[3] = { 0x00A1100AUL, 0x01403028UL, 0x0110300AUL };
      for (byte k = 0; k < 3; k++) if (_exOn & (1 << k)) {
        byte d[8]; memcpy(d, _ex[k], 8); d[0] = (d[0] & 0x3F) | (_cnt << 6);
        enviar(EXID[k], d);
      }
    }
    _cnt = (_cnt + 1) & 3;

    // cuentakilometros: byte5 de 0x00203DF8 es un contador de distancia de 8 bits que solo avanza;
    // el DIM suma la diferencia con la trama anterior. Se avanza segun la velocidad (cada 50 ms).
    if (_odoOn && _kmh > 0) {
      _odoResto += (float)_kmh * _odoPulsosKm * 0.05f / 3600.0f;
      byte n = _odoResto > 100 ? 100 : (byte)_odoResto;   // como mucho 100 por trama (no da la vuelta)
      _odoResto -= n;
      _f[T_ESP][5] += n;
    }
    if (_litrosResto >= 1) {
      byte n = _litrosResto > 100 ? 100 : (byte)_litrosResto;
      _litrosResto -= n;
      _f[T_LLAVE][1] += n;
    }
  }

  // boton del ordenador de a bordo: se suelta a los 250 ms

  // boton RESET del ordenador de a bordo: se suelta solo
  if (_tReset && (long)(ahora - _tReset) >= 0) {
    _tReset = 0;
    if (_m == DIM_P2_1999) { _f[T_ESP][6] &= 0x7F; _f[T_ESP][4] &= ~0x20; }
    else _ex[2][4] &= ~0x60;   // 2001: suelta READ / RESET
  }

  // texto propio: se refresca cada segundo; las tramas salen de una en una cada 20 ms
  if (_textoOn && ahora - _tTxt >= 1000) { _tTxt = ahora; mandarTexto(); }
  if (_txtPaso < 7 && ahora - _tTxtF >= 20) { _tTxtF = ahora; pasoTexto(_txtPaso); _txtPaso++; }

  // vaciar lo recibido (guarda las respuestas de diagnosis)
  recibir();
}

void VolvoDIM::recibir()
{
  while (_can->checkReceive() == CAN_MSGAVAIL) {
    byte l = 0, b[8] = {0};
    _can->readMsgBuf(&l, b);
    if ((_can->getCanId() & 0x1FFFFFFFUL) == 0x00800009UL) { memcpy(_diagResp, b, 8); _diagNueva = true; }
  }
}

// Firmware 2001 (V70 2001): servicio B8 = escribir parametro local (tabla 0xBD0B, sin acceso de seguridad).
// Parametro 0x0A -> RAM 0x03F7 -> EEPROM 0x0CC8. 1 = Fahrenheit (rutina 0x5440: q*9/20+32), 2 = Celsius
// (valor de fabrica, ROM 0xBB3C). El cuadro solo acepta 1 o 2 (maximo en ROM 0xBC75; 0 da error 0x31).
// Trama de una sola parte: byte0 = 0xC8 + numero de bytes que siguen (51 B8 0A valor = 4) -> 0xCC; 0x51 = DIM.
bool VolvoDIM::writeTempUnit(bool celsius)
{
  if (_m != DIM_P2_2001) return false;
  _diagNueva = false;
  enviar8(0x000FFFFEUL, 0xCC, 0x51, 0xB8, 0x0A, celsius ? 0x02 : 0x01, 0, 0, 0);
  return true;
}

unsigned long VolvoDIM::frameId(byte t) { return t < 7 ? pgm_read_dword(&IDS[_m][t]) : 0; }
byte VolvoDIM::rawByte(byte t, byte b) { return (t < 7 && b < 8) ? _f[t][b] : 0; }
void VolvoDIM::rawBit(byte t, byte b, byte mask, bool on) { if (t < 7 && b < 8) setBit(t, b, mask, on); }
void VolvoDIM::sendRaw(unsigned long id, const byte d[8]) { enviar(id, d); }

bool VolvoDIM::diagReply(byte d[8])
{
  if (!_diagNueva) return false;
  _diagNueva = false;
  memcpy(d, _diagResp, 8);
  return true;
}

void VolvoDIM::sweepGauges()
{
  for (int i = 0; i <= 200; i++) {
    int p = (i <= 100) ? i : 200 - i;
    setSpeed(p * 260 / 100);
    setRpm(p * 80);
    setCoolantTemp(p);
    setGasLevel(p);
    unsigned long t0 = millis();
    while (millis() - t0 < 15) simulate();
  }
}

// ------------------------------------------------------------------ agujas
// interpolacion lineal en una tabla de puntos equiespaciados
static long interpolar(const unsigned int* tabla, byte n, long paso, long x)
{
  if (x <= 0) return tabla[0];
  long i = x / paso;
  if (i >= n - 1) i = n - 2;                         // por encima del ultimo punto: extrapola con el ultimo tramo
  long r = x - i * paso;
  return (long)tabla[i] + ((long)tabla[i + 1] - (long)tabla[i]) * r / paso;
}

void VolvoDIM::setSpeedRaw(unsigned int v)
{
  if (v > 2047) v = 2047;
  _f[T_VEL][6] = 0x28 | ((v >> 8) & 0x07);           // bit5 = velocidad valida, bit3 = actualizacion
  _f[T_VEL][7] = v & 0xFF;
}

void VolvoDIM::setSpeed(int kmh)
{
  if (kmh < 0) kmh = 0;
  _kmh = kmh;
  long v = calOk ? interpolar(calSpeed, CAL_NV, 20, kmh) : (long)kmh * 4;   // por defecto km/h x 4
  setSpeedRaw(v < 0 ? 0 : (v > 2047 ? 2047 : v));   // 2047 = maximo que cabe en la trama (11 bits)
}

void VolvoDIM::setRpmRaw(unsigned int v)
{
  if (v > 8191) v = 8191;
  if (_m == DIM_P2_580T) {   // 580T: RPM en la trama de testigos (ID>>21 0x11) b6 bits 0-4 + b7; actualizacion b3 bit3
    _f[T_ESTADO][6] = (_f[T_ESTADO][6] & 0xC0) | ((v >> 8) & 0x1F);
    _f[T_ESTADO][7] = v & 0xFF;
    return;
  }
  _f[T_ABS][6] = (_f[T_ABS][6] & 0x40) | 0xA0 | ((v >> 8) & 0x1F);   // bit5 = actualizacion; bit6 = aviso refrigerante
  _f[T_ABS][7] = v & 0xFF;
}

void VolvoDIM::setRpm(int rpm)
{
  if (rpm < 0) rpm = 0;
  long v;
  if (calOk) v = interpolar(calRpm, CAL_NR, 1000, rpm);
  else v = (rpm > 200) ? ((long)(rpm - 200) * 100L) / 105L : rpm;   // la esfera marca ~1,05 x valor + 200
  setRpmRaw(v < 0 ? 0 : (v > 8191 ? 8191 : v));     // 8191 = maximo que cabe en la trama (13 bits)
}

bool VolvoDIM::loadCalibration()
{
  calOk = false;
  if (EEPROM.read(CAL_DIR) != CAL_MAGIC[0] || EEPROM.read(CAL_DIR + 1) != CAL_MAGIC[1]) return false;
  int a = CAL_DIR + 2;
  for (byte i = 0; i < CAL_NV; i++, a += 2) calSpeed[i] = EEPROM.read(a) | (EEPROM.read(a + 1) << 8);
  for (byte i = 0; i < CAL_NR; i++, a += 2) calRpm[i]   = EEPROM.read(a) | (EEPROM.read(a + 1) << 8);
  calOk = true;
  return true;
}

void VolvoDIM::saveCalibration()
{
  int a = CAL_DIR + 2;
  for (byte i = 0; i < CAL_NV; i++, a += 2) { EEPROM.update(a, calSpeed[i] & 0xFF); EEPROM.update(a + 1, calSpeed[i] >> 8); }
  for (byte i = 0; i < CAL_NR; i++, a += 2) { EEPROM.update(a, calRpm[i] & 0xFF);   EEPROM.update(a + 1, calRpm[i] >> 8); }
  EEPROM.update(CAL_DIR, CAL_MAGIC[0]);
  EEPROM.update(CAL_DIR + 1, CAL_MAGIC[1]);
  calOk = true;
}

void VolvoDIM::clearCalibration()
{
  EEPROM.update(CAL_DIR, 0xFF);
  calOk = false;
}

void VolvoDIM::setCoolantTemp(int range)
{
  if (range < 0) range = 0;
  if (range > 100) range = 100;
  _sinTemp = false;
  byte v = 130 + (range * 80) / 100;                 // 130 = minimo, 170 = centro, 210 = maximo
  if (_m != DIM_P2_1999) _f[T_ESTADO][4] = v;        // 2001: 0x01213408 byte4 (firmware 0x4DA4)
  else _f[T_ABS][1] = v;
}

void VolvoDIM::setGasLevel(int level)
{
  if (level < 0) level = 0;
  if (level > 100) level = 100;
  _sinGasol = false;
  if (_m == DIM_P2_580T) {   // 580T: b2 = aforador que usa el DIM (variantes de deposito 1-3), b1 = el de la variante 4
    byte n = (level * 140) / 100;                    // lleno = 140 (variante 2 = 70 l, la de la EEPROM del volcado; 160/144 en otras)
    _f[T_GASOL][2] = n;
    _f[T_GASOL][1] = n;
    return;
  }
  byte v = (level * 80) / 100;                       // byte5 + byte7 = 160 -> lleno
  _f[T_GASOL][_m != DIM_P2_1999 ? 6 : 5] = v;       // 2001: 0x0101102A b6 + b7 (firmware 0x3EA5)
  _f[T_GASOL][7] = v;
}

// ------------------------------------------------------------------ pantallas
void VolvoDIM::setTime(int minutos)
{
  if (minutos < 0 || minutos > 1439) { err(F("VolvoDIM: hora fuera de rango")); return; }
  _f[T_LLAVE][4] = (_f[T_LLAVE][4] & 0xF0) | 0x08 | ((minutos >> 8) & 0x07);
  _f[T_LLAVE][5] = minutos & 0xFF;
}

void VolvoDIM::setTimeHM(int hora, int minuto) { setTime(hora * 60 + minuto); }

int VolvoDIM::clockToDecimal(int hour, int minute, int PM)
{
  if (hour < 0 || hour > 12 || minute < 0 || minute > 59) return 0;
  int h = hour % 12;
  if (PM) h += 12;
  return h * 60 + minute;
}

double VolvoDIM::celsToFahr(double temp) { return temp * 9.0 / 5.0 + 32.0; }

void VolvoDIM::setOutdoorTemp(int gradosC)
{
  if (gradosC < -40) gradosC = -40;
  if (gradosC > 80) gradosC = 80;
  unsigned int q = (unsigned int)(gradosC * 4) & 0x3FF;   // 10 bits con signo, cuartos de grado
  _f[T_ABS][4] = (_f[T_ABS][4] & 0xE0) | 0x14 | ((q >> 8) & 0x03);   // bits 3-4 = valida, bit2 = actualizacion
  _f[T_ABS][5] = q & 0xFF;
  // Ojo: el cuadro filtra; solo deja SUBIR la temperatura con el coche en marcha (o al reiniciar).
}

// DIM 2001 (firmware 0x5805, glifos en 0xBAFC). Necesita 0x00613FFC 10 .. 02 una vez (ver simulate).
//  automatico (0x01213408 b6 bit1 = 0): 0x01601008 b1 bits 0-3 = 0 nada, 1 P, 2 R, 3 N, 4 D, 5 '4', 6 '3', 7 '2', 8 '1', 9 L;
//      0x01601008 b2 bits 1-2 = 3 (valido); 0x01213408 b6 bit3 = 1 -> W (con D..L)
//  manual (0x01213408 b6 bit1 = 1): 0x01601008 b1 bits 4-6 = 1-5 -> numeros 1-5
//  actualizaciones: 0x01213408 b6 bit2 (del bit1) y bit4 (del bit3)
void VolvoDIM::marcha2001(char g)
{
  byte &a1 = _f[T_ABS][1], &a2 = _f[T_ABS][2], &e6 = _f[T_ESTADO][6];
  if (_tMarchaCfg == 0 && _marchaCfg == 0) _marchaCfg = 3;   // solo la primera vez
  a2 |= 0x06;
  e6 |= 0x14;
  if (g >= '1' && g <= '5') {
    e6 = (e6 & ~0x08) | 0x02;
    a1 = (a1 & 0x8F) | ((g - '0') << 4);
    return;
  }
  byte v = 0;
  bool w = false;
  if (g == 'P') v = 1;
  else if (g == 'R') v = 2;
  else if (g == 'N') v = 3;
  else if (g == 'D') v = 4;
  else if (g == 'L') v = 9;
  else if (g == 'W') { v = 4; w = true; }
  e6 &= ~0x02;
  if (w) e6 |= 0x08; else e6 &= ~0x08;
  a1 = (a1 & 0xF0) | v;
}

void VolvoDIM::setGearPosText(char g)
{
  g = toupper(g);
  if (_m == DIM_P2_2001) { marcha2001(g); return; }
  if (_m != DIM_P2_1999) { err(F("VolvoDIM: marchas aun no soportadas en este cuadro")); return; }
  byte &b2 = _f[T_ESTADO][2], &b3 = _f[T_ESTADO][3], &b6 = _f[T_ESTADO][6];
  if (g >= '1' && g <= '5') {                        // numeros: selector byte6 bit1 = 1
    b6 = (b6 & ~0x08) | 0x02;
    b3 = (b3 & 0xF0) | 0x08 | (g - '0');
    return;
  }
  byte x = 0;                                        // letras: byte2 bits 6-7 = 11, bits 0-3
  bool w = false;
  if (g == 'P') x = 1;
  else if (g == 'R') x = 2;
  else if (g == 'N') x = 3;
  else if (g == 'D') x = 4;
  else if (g == 'W') { x = 5; w = true; }
  b6 = (b6 & ~0x02);
  if (w) b6 |= 0x08; else b6 &= ~0x08;
  b2 = (b2 & 0x30) | 0xC0 | x;                       // mantiene aceite (bit4) y actualizacion (bit5)
}

void VolvoDIM::setGearPosText(const char* gear) { setGearPosText(gear && gear[0] ? gear[0] : ' '); }

void VolvoDIM::setGearPosInt(int gear)
{
  if (gear < 0) setGearPosText('R');
  else if (gear == 0) setGearPosText('N');
  else if (gear <= 5) setGearPosText((char)('0' + gear));
  else err(F("VolvoDIM: solo hay marchas 1-5"));
}

void VolvoDIM::ventana(bool on)
{
  if (on) {
    enviar8(ID_VENTANA, 0xC0, 0, 0, 0, 0, 0, 0, 0x05);
    enviar8(ID_VENTANA, 0xC0, 0, 0, 0, 0, 0, 0, 0x00);
  } else {
    enviar8(ID_VENTANA, 0x00, 0, 0, 0, 0, 0, 0, 0x04);
  }
}

void VolvoDIM::mandarTexto()
{
  _txtPaso = _ventanaPend ? 0 : 2;   // 0-1 = ventana, 2-6 = texto
  _ventanaPend = false;
}

void VolvoDIM::pasoTexto(byte i)
{
  if (i == 0) { enviar8(ID_VENTANA, 0xC0, 0, 0, 0, 0, 0, 0, 0x05); return; }
  if (i == 1) { enviar8(ID_VENTANA, 0xC0, 0, 0, 0, 0, 0, 0, 0x00); return; }
  char a[32];
  bool fin = false;
  for (byte k = 0; k < 32; k++) {
    if (!_texto[k]) fin = true;
    a[k] = fin ? ' ' : (char)toupper(_texto[k]);
  }
  // 2001: el mismo transporte en 0x00400008 (firmware 0x5E48; buffer 0x0242, se muestra con 0x00C0200E b7 bit0)
  const unsigned long ID_TXT = _m == DIM_P2_2001 ? 0x00400008UL : ID_TEXTO;
  if (i == 2) enviar8(ID_TXT, 0xA7, 0x00, a[0], a[1], a[2], a[3], a[4], a[5]);
  if (i == 3) enviar8(ID_TXT, 0x21, a[6], a[7], a[8], a[9], a[10], a[11], a[12]);
  if (i == 4) enviar8(ID_TXT, 0x22, a[13], a[14], a[15], a[16], a[17], a[18], a[19]);
  if (i == 5) enviar8(ID_TXT, 0x23, a[20], a[21], a[22], a[23], a[24], a[25], a[26]);
  if (i == 6) enviar8(ID_TXT, 0x65, a[27], a[28], a[29], a[30], a[31], 0x00, 0x00);
}

void VolvoDIM::setCustomText(const char* text)
{
  if (!text || !text[0]) { clearCustomText(); return; }
  if (_m == DIM_P2_580T) { err(F("VolvoDIM: texto aun no soportado en este cuadro")); return; }
  strncpy(_texto, text, 32);
  _texto[32] = 0;
  if (!_textoOn) { _textoOn = true; _ventanaPend = true; }
  if (_m == DIM_P2_1999) _f[T_ESP][4] |= 0x04;   // texto permitido: el ordenador de a bordo incluye la pantalla de texto
  _tTxt = millis();
  mandarTexto();
}

// Ordenador de a bordo: la rueda del mando es un encoder (firmware 0x8527).
// 0x00203DF8 byte1: bits 1-5 = posicion de la rueda (0-31, da la vuelta), bit0 = sentido
// (1 = sube, 0 = baja), bit6 = actualizacion. El DIM avanza tantas pantallas como cambie la
// posicion; por eso antes (2 y luego 0) daba la vuelta entera a las pantallas.
// 2001 (firmware 0x483A): botones del ordenador de a bordo en la trama 0x0110300A, que la libreria manda
// desde la primera pulsacion. b7 bits 1-5 = ruedecilla, bit0 = sentido (1 adelante), bit6 = actualizacion;
// b4 bit5 = READ (evento 2 al soltar); b4 bit6 = RESET (soltado tras 3-16 cuentas = corto; 50 = largo, pone la media a cero).
void VolvoDIM::tripButton()
{
  if (_m == DIM_P2_580T) return;
  _rueda = (_rueda + 1) & 31;
  if (_m == DIM_P2_1999) { _f[T_ESP][1] = (_f[T_ESP][1] & 0xC0) | (_rueda << 1) | 1; return; }
  _exOn |= 4; _ex[2][7] = 0x40 | (_rueda << 1) | 1;
}
void VolvoDIM::tripButtonBack()
{
  if (_m == DIM_P2_580T) return;
  _rueda = (_rueda - 1) & 31;
  if (_m == DIM_P2_1999) { _f[T_ESP][1] = (_f[T_ESP][1] & 0xC0) | (_rueda << 1); return; }
  _exOn |= 4; _ex[2][7] = 0x40 | (_rueda << 1);
}

// Botones del mando (firmware 0x8496-0x8514):
//  RESET = 0x00203DF8 byte4 bit5. El DIM cuenta cuantas veces lo ve pulsado: soltado entre 3 y 99
//          comprobaciones = pulsacion corta (evento 3); al llegar a 100 = pulsacion larga (evento 4),
//          que en las pantallas de velocidad media y consumo medio pone la media a cero.
//  READ  = 0x00203DF8 byte6 bit7 (evento 2, el mismo en todas las pantallas: leer/quitar avisos).
void VolvoDIM::setShutdownDelay(unsigned long ms) { _msGuardar = ms; }

void VolvoDIM::tripReset(bool larga)
{
  if (_m == DIM_P2_2001) { _exOn |= 4; _ex[2][4] |= 0x40; _tReset = millis() + (larga ? 6000 : 400); if (!_tReset) _tReset = 1; return; }
  if (_m != DIM_P2_1999) return;
  _f[T_ESP][4] |= 0x20;
  _tReset = millis() + (larga ? 15000 : 800); if (!_tReset) _tReset = 1;
}
void VolvoDIM::readButton()
{
  if (_m == DIM_P2_2001) { _exOn |= 4; _ex[2][4] |= 0x20; _tReset = millis() + 400; if (!_tReset) _tReset = 1; return; }
  if (_m != DIM_P2_1999) return;
  _f[T_ESP][6] |= 0x80;
  _tReset = millis() + 400; if (!_tReset) _tReset = 1;
}

// Consumo: 0x01400048 byte1 es un contador de combustible de 8 bits que solo avanza
// (firmware 0xA27F: el DIM suma la diferencia con la trama anterior; act. byte6 bit3).
void VolvoDIM::addFuelUsed(float litros)        { if (litros > 0) _litrosResto += litros * _cuentasLitro; }
void VolvoDIM::setFuelCountsPerLiter(float c)   { if (c > 0) _cuentasLitro = c; }

// Mensajes originales del DIM (sacado del firmware: tabla de 78 mensajes en 0x200C y sus
// funciones de condicion en 0x12B8). Ver setDimMessages() en el .h para los bits.
void VolvoDIM::setDimMessages(unsigned int m)
{
  _f[T_VEL][5]    = 0x40 | (m & 0x1F);                                    // 0x00403FFC b5: puertas/maletero (bit6 = actualizacion)
  if (_m != DIM_P2_580T)   // en el 580T ese byte es la RPM
    _f[T_ESTADO][7] = ((m & AV_PARAR) ? 0x20 : 0) | ((m & AV_TAPON) ? 0x40 : 0) | ((m & AV_MOTOR) ? 0x80 : 0);   // 0x00701008 b7
  setBit(T_ABS, 6, 0x40, (m & AV_REFRIGERANTE) != 0);                       // 0x01301008 b6 bit6
  if (_m == DIM_P2_1999) setBit(T_ABS, 3, 0x08, (m & AV_BATERIA) != 0);   // 0x01301008 b3 bit3 (en 2001 es un bit de actualizacion)
  else { _batMsg = (m & AV_BATERIA) != 0; setBit(T_ABS, 3, 0x02, _batLamp || _batMsg); }   // 2001: b3 bits 1-2 = 1 tension baja
  _f[T_ESTADO][1] = (_f[T_ESTADO][1] & 0xF0) | ((m & AV_CAMBIO) ? 0x02 : 0);   // 0x00701008 b1 bits 0-3
  setBit(T_ESP, 7, 0x01, (m & AV_FRENOS) != 0);                             // 0x00203DF8 b7 bit0
}

void VolvoDIM::displayText(const char* text) { setCustomText(text); }

void VolvoDIM::clearCustomText()
{
  _texto[0] = 0;
  // Sin texto propio se quita el "texto permitido" (0x00203DF8 byte4 bit2): si no, el ordenador de
  // a bordo mete en su ciclo una pantalla con el ultimo texto recibido (firmware 0x85FC / 0x86E2,
  // variable 0x0B53).
  if (_m == DIM_P2_1999) _f[T_ESP][4] &= ~0x04;
  if (_textoOn) { _textoOn = false; _txtPaso = 7; ventana(false); }
}

// ------------------------------------------------------------------ iluminacion
void VolvoDIM::setTotalBrightness(int value)
{
  if (value < 0) value = 0;
  if (value > 255) value = 255;
  _f[T_ESTADO][5] = value;                           // byte6 bit5 = actualizacion (ya puesto)
}
void VolvoDIM::setLcdBrightness(int value) { setTotalBrightness(value); }
void VolvoDIM::setOverheadBrightness(int value) { setTotalBrightness(value); }

// ------------------------------------------------------------------ intermitentes
void VolvoDIM::setLeftBlinker(int s)  { _blinker = s ? (_blinker | 1) : (_blinker & ~1); _blinkerFijo = false; }
void VolvoDIM::setRightBlinker(int s) { _blinker = s ? (_blinker | 2) : (_blinker & ~2); _blinkerFijo = false; }
void VolvoDIM::setLeftBlinkerSolid(int s)  { _blinker = s ? (_blinker | 1) : (_blinker & ~1); _blinkerFijo = s; }
void VolvoDIM::setRightBlinkerSolid(int s) { _blinker = s ? (_blinker | 2) : (_blinker & ~2); _blinkerFijo = s; }
void VolvoDIM::setBlinker(int right, int left, int hazard)
{
  _blinkerFijo = false;
  _blinker = hazard ? 3 : ((left ? 1 : 0) | (right ? 2 : 0));
}
void VolvoDIM::setBlinkerDirect(int left, int right)
{
  _blinkerFijo = true;
  _blinker = (left ? 1 : 0) | (right ? 2 : 0);
}
void VolvoDIM::setConfigId(unsigned int id) { _cfgId = id; }
void VolvoDIM::enableDiagSave(bool on, unsigned long intervalMs)
{
  if (intervalMs < 10000UL) intervalMs = 10000UL;   // nunca mas a menudo que cada 10 s
  if (on && !_diagSave) _tDiag = 0;
  _diagSave = on;
  _diagMs = intervalMs;
}

void VolvoDIM::enableTrailer(int e)
{
  byte borra = _m == DIM_P2_1999 ? 0x1C : 0x04;      // en 2001 el bit3 es la actualizacion de la temperatura
  _f[T_ESTADO][0] = (_f[T_ESTADO][0] & ~borra) | (e ? 0x04 : 0);
}

// ------------------------------------------------------------------ testigos
// 2001: 0x01213408 b2 bit2 (act. b2 bit3) es la unica salida de testigo fuera del chip de LED (patilla PORTB1 del micro),
// como las largas del 1999, que tampoco van en la palabra de LED. Sacado del firmware, sin probar.
void VolvoDIM::enableHighBeam(int e)
{
  if (_m == DIM_P2_1999) setBit(T_ESTADO, 4, 0x10, e);
  else if (_m == DIM_P2_2001) setBit(T_ESTADO, 2, 0x04, e);
}
void VolvoDIM::enableFog(int e)            { setBit(T_ESTADO, 3, 0x10, e); }
void VolvoDIM::enableOil(int e)            { setBit(T_ESTADO, 2, 0x10, e); }
// Triangulo naranja: 0x00701008 byte1 bits 4-5 (firmware 0xC923): 1 = parpadeo, 3 = fijo, 0 = apagado.
// Solo enciende el testigo, sin mensaje. (0x01301008 byte3 bit7, que antes se usaba como "fijo",
// es en realidad el aviso "RELLENAR LIQUIDO LIMPIAPARABRISAS" con su triangulo.)
void VolvoDIM::pintarTriangulo()
{
  byte v = _triFijo ? 0x30 : (_triParpadeo ? 0x10 : 0x00);
  _f[T_ESTADO][1] = (_f[T_ESTADO][1] & ~0x30) | v;
}
void VolvoDIM::enableOrangeTriangle(int e)      { _triParpadeo = e; pintarTriangulo(); }   // parpadeante
void VolvoDIM::enableOrangeTriangleSolid(int e) { _triFijo = e; pintarTriangulo(); }       // fijo
void VolvoDIM::washerFluid(int e)               { setBit(T_ABS, 3, 0x80, e); }   // "RELLENAR LIQUIDO LIMPIAPARABRISAS"
void VolvoDIM::enableBrake(int e)          { setBit(T_ABS, 4, 0x80, !e); }      // 0 = encendido
void VolvoDIM::enableBattery(int e)        { _batLamp = e; setBit(T_ABS, 3, 0x02, _batLamp || (_m != DIM_P2_1999 && _batMsg)); }
void VolvoDIM::enableCruise(int e)         { if (_m == DIM_P2_1999) setBit(T_ESP, 2, 0x40, e); }   // el firmware de 2001 no lee ningun testigo de crucero
// En el DIM de 2001 (570T) b7 bit7 enciende el testigo del AIRBAG, no el del cinturon (probado en el banco).
void VolvoDIM::enableSeatbelt(int e)       { if (_m == DIM_P2_1999) setBit(T_SRS, 7, 0x80, e); }
void VolvoDIM::enableAirbag(int e)         { if (_m != DIM_P2_1999) setBit(T_SRS, 7, 0x80, e); }
void VolvoDIM::enableRedTriangle(int e)    { setBit(T_SRS, 7, 0x40, e); }
// Probado en el banco: el campo de 0x01400048 enciende el testigo de ABS y el de 0x00203DF8 el de traccion.
// ABS (0x01400048 b2 bits 5-6): 3 = apagado, 1 = parpadeo, 0 = fijo.  e: 0 apagado, 1 parpadeo, 2 fijo
void VolvoDIM::enableAbs(int e)            { _f[T_LLAVE][2] = (_f[T_LLAVE][2] & ~0x60) | (e == 0 ? 0x60 : e == 1 ? 0x20 : 0x00); }
// Traccion (0x00203DF8 b2 bits 0-2): 3 = apagado, 4 = parpadeo, 0/1 = fijo.  e: 0 apagado, 1 parpadeo, 2 fijo
void VolvoDIM::enableTraction(int e)       { _f[T_ESP][2] = (_f[T_ESP][2] & ~0x07) | (e == 0 ? 0x03 : e == 1 ? 0x04 : 0x00); }

// ------------------------------------------------------------------ avisos de texto
void VolvoDIM::dieselPreheat(int on)        { setBit(T_ABS, 2, 0x40, on); }
void VolvoDIM::powerSteeringService(int on) { setBit(T_ABS, 4, 0x20, on); }
// 2001: 0x00A1100A b2 bit2 (actualizacion b2 bit3), trama que la libreria solo manda desde aqui
void VolvoDIM::remoteControlBattery(int on)
{
  if (_m == DIM_P2_1999) { setBit(T_VEL, 1, 0x20, on); return; }
  if (_m != DIM_P2_2001) return;
  _exOn |= 1;
  if (on) _ex[0][2] |= 0x04; else _ex[0][2] &= ~0x04;
}

void VolvoDIM::setAuxHeater(byte tipo, bool enMarcha)
{
  if (_m != DIM_P2_2001) return;
  _f[T_LLAVE][6] = (_f[T_LLAVE][6] & 0x3F) | ((tipo & 3) << 6);   // 0x01800048 b6 bits 6-7
  setBit(T_LLAVE, 4, 0x10, enMarcha);                             // 0x01800048 b4 bit4
}
void VolvoDIM::reducedGuard(int on)
{
  if (_m == DIM_P2_2001) {   // 0x01403028 b3 bit2: 1 proteccion reducida, 0 total (aviso al cambiar)
    _exOn |= 2;
    if (on) _ex[1][3] |= 0x04; else _ex[1][3] &= ~0x04;
    return;
  }
  if (_m != DIM_P2_1999) return;
  _reducedGuard = on;
  if (!on) enviar8(ID_GUARD, 0, 0, 0, 0x02, 0, 0, 0, 0);
}

// ------------------------------------------------------------------ compatibilidad
void VolvoDIM::setError(int)                      { err(F("VolvoDIM: setError no disponible en el DIM de 1999")); }
void VolvoDIM::engineServiceRequiredOrange(int)   { err(F("VolvoDIM: aviso no localizado en el DIM de 1999")); }
void VolvoDIM::reducedBrakePerformanceOrange(int) { err(F("VolvoDIM: aviso no localizado en el DIM de 1999")); }
void VolvoDIM::fuelFillerCapLoose(int)            { err(F("VolvoDIM: aviso no localizado en el DIM de 1999")); }
void VolvoDIM::engineSystemServiceUrgentRed(int)  { err(F("VolvoDIM: aviso no localizado en el DIM de 1999")); }
void VolvoDIM::brakePerformanceReducedRed(int)    { err(F("VolvoDIM: aviso no localizado en el DIM de 1999")); }
void VolvoDIM::reducedEnginePerformanceRed(int)   { err(F("VolvoDIM: aviso no localizado en el DIM de 1999")); }
void VolvoDIM::slowDownOrShiftUpOrange(int)       { err(F("VolvoDIM: aviso no localizado en el DIM de 1999")); }
void VolvoDIM::reducedEnginePerformanceOrange(int){ err(F("VolvoDIM: aviso no localizado en el DIM de 1999")); }
void VolvoDIM::enableParkingBrake(int e)
{
  if (_m != DIM_P2_2001) { err(F("VolvoDIM: el freno de mano va por cable (pin 6)")); return; }
  _ledMask |= 0x20;                                  // LED 0x0020 (probado en el 570T forzandolo)
  if (e) _ledVal |= 0x20; else _ledVal &= ~0x20;
  _tLed = 0;
}
void VolvoDIM::clearServiceMessage(int)           { }
void VolvoDIM::enableMilageTracking(int on)       { _odoOn = on; if (!on) _odoResto = 0; }   // solo suma, nunca resta
void VolvoDIM::setOdometerPulsesPerKm(float p)    { if (p > 0) _odoPulsosKm = p; }
void VolvoDIM::enableDisableDingNoise(int)        { }
void VolvoDIM::enableSerialErrorMessages()        { _errSerial = true; }
void VolvoDIM::disableSerialErrorMessages()       { _errSerial = false; }
void VolvoDIM::sendCANMessage(unsigned long canId, byte data[8]) { enviar(canId, data); }
