#!/usr/bin/env python3
"""
Puente BeamNG (OutGauge por UDP) -> Arduino (puerto serie) para el DIM Volvo P2 1999.

En el PC de BeamNG: Options > Other > Protocols > OutGauge UDP protocol
  - activado, IP = la IP de este Mac, puerto = 4444
En el Mac:  pip3 install pyserial
            python3 puente_beamng.py            (busca el Arduino solo)
            python3 puente_beamng.py /dev/cu.usbmodem1101   (o indicando el puerto)
"""
import socket, struct, sys, time, glob
import serial

PUERTO_UDP = 4444
DEPOSITO_L = 70      # capacidad del deposito en litros (BeamNG solo da el % de gasolina)
VENTANA_S = 3.0      # segundos de promedio para el consumo
# OutGauge (formato de Live for Speed que usa BeamNG)
FMT = "<I4sHBBfffffffII fff16s16s"
TAM = struct.calcsize(FMT)   # 92 (96 si lleva ID)

DL_FULLBEAM, DL_HANDBRAKE, DL_SIGNAL_L, DL_SIGNAL_R = 1 << 1, 1 << 2, 1 << 5, 1 << 6
DL_OILWARN, DL_BATTERY = 1 << 8, 1 << 9
DL_TC, DL_ABS = 1 << 4, 1 << 10


def buscar_arduino():
    cand = sorted(glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/cu.usbserial*") + glob.glob("/dev/cu.wchusbserial*"))
    if not cand:
        sys.exit("No encuentro el Arduino. Conectalo o pasa el puerto: python3 puente_beamng.py /dev/cu.xxx")
    return cand[0]


def marcha_txt(g):
    # OutGauge: 0 = R, 1 = N, 2 = 1a, 3 = 2a...
    if g == 0:
        return "R"
    if g == 1:
        return "N"
    return str(min(g - 1, 5))   # el cuadro solo tiene 1-5


def main():
    puerto = sys.argv[1] if len(sys.argv) > 1 else buscar_arduino()
    ard = serial.Serial(puerto, 115200, timeout=0)
    print(f"Arduino en {puerto}. Esperando al cuadro (5 s)...")
    time.sleep(5)   # al abrir el puerto el Arduino se reinicia y arranca el DIM
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("0.0.0.0", PUERTO_UDP))
    print(f"Escuchando OutGauge en el puerto UDP {PUERTO_UDP}. Ctrl+C para salir.")
    ultimo = 0.0
    hist = []            # (tiempo, litros restantes, km recorridos acumulados)
    km_total = 0.0
    t_prev = None
    t_txt = 0.0
    while True:
        datos, _ = s.recvfrom(256)
        if len(datos) < TAM:
            continue
        (t, coche, flags, marcha, plid, vel, rpm, turbo, temp, fuel, pres, toil,
         dash, luces, acel, freno, embr, d1, d2) = struct.unpack(FMT, datos[:TAM])
        ahora = time.time()
        # --- consumo: litros gastados / km recorridos en los ultimos segundos ---
        if t_prev is not None:
            km_total += vel * (ahora - t_prev) / 1000.0
        t_prev = ahora
        hist.append((ahora, fuel * DEPOSITO_L, km_total))
        while hist and ahora - hist[0][0] > VENTANA_S:
            hist.pop(0)
        if ahora - t_txt >= 1.0 and len(hist) > 2:
            t_txt = ahora
            dt = hist[-1][0] - hist[0][0]
            litros = max(0.0, hist[0][1] - hist[-1][1])
            km = hist[-1][2] - hist[0][2]
            if vel * 3.6 > 5 and km > 0.001:
                l1 = "CONSUMO"
                l2 = f"{litros / km * 100:5.1f} L/100KM"
            else:
                l1 = "CONSUMO PARADO"
                l2 = f"{(litros / dt * 3600 if dt > 0 else 0):5.1f} L/H"
            texto = l1[:16].ljust(16) + l2[:16].ljust(16)
            ard.write(("T," + texto + "\n").encode())
        if ahora - ultimo < 0.033:   # ~30 por segundo es suficiente
            continue
        ultimo = ahora
        kmh = max(0, min(260, round(vel * 3.6)))
        refrig = max(0, min(100, round((temp - 50) * 1.25)))   # 90 C = centro
        gas = max(0, min(100, round(fuel * 100)))
        bits = 0
        if luces & DL_FULLBEAM: bits |= 1
        if luces & DL_SIGNAL_L: bits |= 2
        if luces & DL_SIGNAL_R: bits |= 4
        if luces & DL_OILWARN: bits |= 8
        if luces & DL_BATTERY: bits |= 16
        if luces & DL_HANDBRAKE: bits |= 32
        if luces & DL_TC: bits |= 128
        if luces & DL_ABS: bits |= 256
        # BeamNG no manda la llave. Con el contacto quitado deja la bateria (512) encendida, asi que
        # contacto = motor girando o testigo de aceite encendido (sale con contacto y motor parado)
        if rpm > 50 or (luces & DL_OILWARN): bits |= 64
        cuerpo = f"V,{kmh},{round(rpm)},{refrig},{gas},{marcha_txt(marcha)},{bits}"
        suma = sum(cuerpo.encode()) & 0xFF   # suma de control: el Arduino descarta lineas rotas
        linea = f"{cuerpo}*{suma:02X}\n"
        ard.write(linea.encode())
        ard.read(ard.in_waiting or 1)   # vacia lo que mande el Arduino
        print("\r" + linea.strip().ljust(30) + ("CONTACTO" if bits & 64 else "APAGADO ") + f"  luces={luces}", end="", flush=True)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nAdios")
