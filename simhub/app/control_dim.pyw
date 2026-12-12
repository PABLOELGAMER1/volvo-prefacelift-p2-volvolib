# Control del DIM Volvo P2 (SimHub) / Volvo P2 DIM control (SimHub)
# Escribe los archivos de C:\SimHubTemp que lee la formula Ncalc.txt (la carpeta la crea sola).
# Writes the C:\SimHubTemp files read by the Ncalc.txt formula (the folder is created automatically).
# Necesita Python 3 para Windows (trae tkinter). Doble clic: se abre sin ventana negra (.pyw).
#
# Sin ventana, para Stream Deck, accesos directos o teclas (pythonw control_dim.pyw ORDEN):
# Without a window, for Stream Deck, shortcuts or hotkeys (pythonw control_dim.pyw COMMAND):
#   siguiente | reset | brillo+ | brillo- | brillo auto | brillo N (0-255)
#   pantalla simhub | pantalla abordo | pantalla avisos | km on | km off | apagar | juego
#   guardado on | guardado off   (guardar medias cada 60 s con diagnostico / save averages every 60 s)

import json
import os
import sys
import threading
import time
import tkinter as tk
import urllib.request
from tkinter import ttk

CARPETA = r"C:\SimHubTemp"
CFG = os.path.join(CARPETA, "control_dim.json")
os.makedirs(CARPETA, exist_ok=True)

ESPERA_GUARDAR = 135   # s: el DIM guarda a los ~2 min de quitar la llave / the DIM saves ~2 min after key-off
BITS_AVISOS = [1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048]

# ------------------------------------------------------------ textos / texts
T = {
    "es": {
        "titulo": "Control del cuadro", "sub": "Volvo P2 DIM 1999 · SimHub",
        "pantalla": "PANTALLA DEL CUADRO", "m_simhub": "Texto SimHub", "m_abordo": "Ordenador",
        "m_avisos": "Ordenador + avisos",
        "m_ayuda": {"1": "Muestra el texto que diseñas en SimHub → Screens.",
                    "0": "Muestra el ordenador de a bordo original del DIM.",
                    "2": "Ordenador de a bordo y, además, los mensajes originales del DIM."},
        "ordenador": "ORDENADOR DE A BORDO", "siguiente": "Siguiente pantalla  ›", "reset": "RESET media",
        "reset_ayuda": "RESET pone a cero la media que se ve (velocidad o consumo medio). Tarda 5-15 s.",
        "reset_ok": "RESET mandado a las {h}. Se pone a cero en 5-15 s.",
        "brillo": "BRILLO", "auto": "Automático (el del juego)",
        "km": "CUENTAKILÓMETROS", "km_txt": "Sumar los km del juego",
        "km_ayuda": "Total y parciales. Solo suma, nunca resta.",
        "cuadro": "MI CUADRO", "cuadro_ayuda": "Pon el mismo que en VOLVO_MODELO del sketch (SHCustomProtocol.h).",
        "guardado": "GUARDADO", "guardado_txt": "Guardar medias y parciales cada 60 s",
        "guardado_ayuda": "Usa la orden de diagnóstico FF 86: el cuadro se reinicia ~1 s cada vez y gasta su EEPROM. Apagado: guarda al quitar la llave (~2 min).",
        "contacto": "CONTACTO", "apagar": "Guardar y apagar", "juego": "Contacto del juego",
        "c_juego": "Contacto: el del juego", "c_quitado": "Contacto QUITADO a mano",
        "c_guardando": "Guardando… no apagues el PC ({s} s)", "c_listo": "Listo: ya puedes apagar el PC",
        "temp": "TEMPERATURA EXTERIOR", "temp_txt": "Usar la temperatura real",
        "lat": "Latitud", "lon": "Longitud", "temp_off": "Desactivada: 20 °C si el juego no la da.",
        "temp_ok": "{t} °C · actualizada a las {h} (cada 10 min)", "temp_err": "Sin conexión: se mantiene el último valor.",
        "avisos": "MENSAJES DEL DIM · PRUEBA", "mostrar": "Mostrar marcados", "quitar": "Quitar",
        "auto_prueba": "Prueba automática", "mandando": "Mandando {v}", "fin": "Prueba terminada",
        "juego_av": "Avisos del juego", "paso_av": "{n}  ·  6 s cada uno",
        "pie": "Archivos en {c} · los lee SimHub con la fórmula Ncalc.txt",
        "nombres": ["Puerta conductor", "Puerta pasajero", "Puerta trasera izq.", "Puerta trasera dcha.",
                    "Maletero", "Parar y volver a arrancar", "Comprobar refrigerante", "Batería baja",
                    "Sistema motor urgente", "Transmisión, servicio", "Fallo de frenos", "Tapón de combustible"],
    },
    "en": {
        "titulo": "Cluster control", "sub": "Volvo P2 DIM 1999 · SimHub",
        "pantalla": "CLUSTER DISPLAY", "m_simhub": "SimHub text", "m_abordo": "Trip computer",
        "m_avisos": "Trip computer + messages",
        "m_ayuda": {"1": "Shows the text you design in SimHub → Screens.",
                    "0": "Shows the DIM's original trip computer.",
                    "2": "Trip computer plus the DIM's original warning messages."},
        "ordenador": "TRIP COMPUTER", "siguiente": "Next screen  ›", "reset": "RESET average",
        "reset_ayuda": "RESET zeroes the average on screen (speed or consumption). Takes 5-15 s.",
        "reset_ok": "RESET sent at {h}. It zeroes in 5-15 s.",
        "brillo": "BRIGHTNESS", "auto": "Automatic (from the game)",
        "km": "ODOMETER", "km_txt": "Add the km driven in the game",
        "km_ayuda": "Total and trips. It only counts up, never down.",
        "cuadro": "MY CLUSTER", "cuadro_ayuda": "Pick the same one as VOLVO_MODELO in the sketch (SHCustomProtocol.h).",
        "guardado": "SAVING", "guardado_txt": "Save averages and trips every 60 s",
        "guardado_ayuda": "Uses the FF 86 diagnostic command: the cluster restarts for ~1 s each time and wears its EEPROM. Off: it saves at key-off (~2 min).",
        "contacto": "IGNITION", "apagar": "Save and power off", "juego": "Game ignition",
        "c_juego": "Ignition: from the game", "c_quitado": "Ignition turned OFF by hand",
        "c_guardando": "Saving… do not switch the PC off ({s} s)", "c_listo": "Done: you can switch the PC off",
        "temp": "OUTSIDE TEMPERATURE", "temp_txt": "Use the real temperature",
        "lat": "Latitude", "lon": "Longitude", "temp_off": "Off: 20 °C when the game gives none.",
        "temp_ok": "{t} °C · updated at {h} (every 10 min)", "temp_err": "No connection: keeping the last value.",
        "avisos": "DIM MESSAGES · TEST", "mostrar": "Show selected", "quitar": "Clear",
        "auto_prueba": "Automatic test", "mandando": "Sending {v}", "fin": "Test finished",
        "juego_av": "Messages from the game", "paso_av": "{n}  ·  6 s each",
        "pie": "Files in {c} · read by SimHub with the Ncalc.txt formula",
        "nombres": ["Driver door", "Passenger door", "Rear left door", "Rear right door",
                    "Boot", "Stop and restart", "Check coolant", "Low battery",
                    "Engine system urgent", "Transmission service", "Brake failure", "Fuel filler cap"],
    },
}

# ------------------------------------------------------------ colores / colours
FONDO, TARJ, BORDE, LINEA = "#0f1115", "#181b21", "#262a33", "#2f3440"
TEXTO, GRIS, TENUE = "#e8eaed", "#9aa0a6", "#5f6672"
AMBAR, AMBAR_OSC, AZUL, AZUL_OSC = "#ffb020", "#3a2c10", "#3b82f6", "#1e3a6e"
ROJO, ROJO_OSC, VERDE = "#ef4444", "#4a1a1a", "#22c55e"
F = "Segoe UI"


# ------------------------------------------------------------ archivos / files
def ruta(n):
    return os.path.join(CARPETA, n)


def escribir(n, v):
    with open(ruta(n), "w", encoding="ascii", newline="") as f:   # sin salto de linea / no newline
        f.write(str(v))


def leer(n, defecto):
    try:
        with open(ruta(n), encoding="ascii") as f:
            return f.read().strip()
    except OSError:
        return defecto


def borrar(n):
    try:
        os.remove(ruta(n))
    except OSError:
        pass


def sumar(n):
    try:
        v = int(leer(n, "0"))
    except ValueError:
        v = 0
    escribir(n, (v + 1) % 100)


def cargar_cfg():
    try:
        with open(CFG, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def guardar_cfg(c):
    with open(CFG, "w", encoding="utf-8") as f:
        json.dump(c, f)


# ------------------------------------------------------------ widgets
class Boton(tk.Label):
    """Boton plano con hover / flat button with hover."""

    def __init__(self, padre, texto, accion, color=AZUL, oscuro=AZUL_OSC, ancho=None):
        super().__init__(padre, text=texto, bg=oscuro, fg=TEXTO, font=(F, 10, "bold"),
                         padx=14, pady=8, cursor="hand2", width=ancho)
        self.c, self.o = color, oscuro
        self.bind("<Enter>", lambda e: self.config(bg=self.c))
        self.bind("<Leave>", lambda e: self.config(bg=self.o))
        self.bind("<Button-1>", lambda e: accion())


class Interruptor(tk.Canvas):
    """Interruptor tipo movil / phone-style switch."""

    def __init__(self, padre, var, accion, bg=TARJ):
        super().__init__(padre, width=46, height=24, bg=bg, highlightthickness=0, cursor="hand2")
        self.var, self.accion = var, accion
        self.bind("<Button-1>", self.pulsar)
        tid = var.trace_add("write", lambda *a: self.dibujar())
        self.bind("<Destroy>", lambda e: var.trace_remove("write", tid) if e.widget is self else None)
        self.dibujar()

    def dibujar(self):
        self.delete("all")
        on = self.var.get()
        c = AMBAR if on else LINEA
        self.create_oval(2, 2, 22, 22, fill=c, outline=c)
        self.create_oval(24, 2, 44, 22, fill=c, outline=c)
        self.create_rectangle(12, 2, 34, 22, fill=c, outline=c)
        x = 34 if on else 12
        self.create_oval(x - 8, 4, x + 8, 20, fill=TEXTO if on else GRIS, outline="")

    def pulsar(self, _=None):
        self.var.set(not self.var.get())
        self.accion()


class Segmentos(tk.Frame):
    """Selector de varias opciones / segmented control."""

    def __init__(self, padre, opciones, var, accion):
        super().__init__(padre, bg=BORDE)
        self.var, self.accion, self.lb = var, accion, {}
        for i, (valor, texto) in enumerate(opciones):
            l = tk.Label(self, text=texto, font=(F, 10, "bold"), padx=12, pady=7, cursor="hand2")
            l.grid(row=0, column=i, padx=(0 if i == 0 else 1, 0), sticky="nsew")
            self.columnconfigure(i, weight=1)
            l.bind("<Button-1>", lambda e, v=valor: self.elegir(v))
            self.lb[valor] = l
        tid = var.trace_add("write", lambda *a: self.pintar())
        self.bind("<Destroy>", lambda e: var.trace_remove("write", tid) if e.widget is self else None)
        self.pintar()

    def elegir(self, v):
        self.var.set(v)
        self.accion()

    def pintar(self):
        for v, l in self.lb.items():
            sel = v == self.var.get()
            l.config(bg=AMBAR if sel else TARJ, fg=FONDO if sel else GRIS)


# ------------------------------------------------------------ app
class App(tk.Tk):
    def __init__(self):
        super().__init__()
        self.cfg = cargar_cfg()
        self.lang = self.cfg.get("lang", "es")
        self.title("Volvo P2 DIM")
        self.configure(bg=FONDO)
        self.resizable(False, False)

        st = ttk.Style(self)
        st.theme_use("clam")
        st.configure("A.Horizontal.TScale", background=TARJ, troughcolor=LINEA, bordercolor=TARJ,
                     lightcolor=AMBAR, darkcolor=AMBAR, sliderthickness=18)
        st.map("A.Horizontal.TScale", background=[("disabled", TARJ)])
        st.configure("A.Horizontal.TProgressbar", troughcolor=LINEA, background=AMBAR,
                     bordercolor=TARJ, lightcolor=AMBAR, darkcolor=AMBAR, thickness=8)

        # estado (sobrevive al cambio de idioma) / state (survives a language change)
        self.v_pant = tk.StringVar(value=leer("pantalla.txt", "1"))
        self.v_km = tk.BooleanVar(value=leer("km.txt", "0") == "1")
        self.v_guardado = tk.BooleanVar(value=leer("guardado.txt", "0") == "1")
        self.v_cuadro = tk.StringVar(value=self.cfg.get("cuadro", "1999"))   # 1999 | 2001 | 580t
        self.v_auto = tk.BooleanVar(value=not os.path.exists(ruta("brillo.txt")))
        try:
            b = int(leer("brillo.txt", "255"))
        except ValueError:
            b = 255
        self.v_brillo = tk.IntVar(value=max(0, min(255, b)))
        self.v_temp = tk.BooleanVar(value=self.cfg.get("temp_real", False))
        self.v_lat = tk.StringVar(value=self.cfg.get("lat", "40.9701"))   # Salamanca
        self.v_lon = tk.StringVar(value=self.cfg.get("lon", "-5.6635"))
        self.v_av = [tk.BooleanVar() for _ in BITS_AVISOS]
        self.cuenta = 0
        self.paso_aviso = None
        self.after_temp = self.after_av = self.after_ap = None
        self.msg = {"reset": None, "temp": None, "av": None}   # (clave, args)

        self.v_pant.trace_add("write", lambda *a: self.ayuda_pantalla())
        self.construir()
        if self.v_temp.get():
            self.pedir_temperatura()
        self.after(2000, self.sincronizar)

    def t(self, k):
        return T[self.lang][k]

    # ---------------- construccion / layout
    def construir(self):
        for w in self.winfo_children():
            w.destroy()
        raiz = tk.Frame(self, bg=FONDO, padx=18, pady=14)
        raiz.pack(fill="both")

        # cabecera / header
        cab = tk.Frame(raiz, bg=FONDO)
        cab.pack(fill="x", pady=(0, 12))
        tk.Label(cab, text="●", fg=AMBAR, bg=FONDO, font=(F, 18)).pack(side="left", padx=(0, 8))
        tt = tk.Frame(cab, bg=FONDO)
        tt.pack(side="left")
        tk.Label(tt, text=self.t("titulo"), fg=TEXTO, bg=FONDO, font=(F, 16, "bold")).pack(anchor="w")
        tk.Label(tt, text=self.t("sub"), fg=GRIS, bg=FONDO, font=(F, 9)).pack(anchor="w")
        idi = tk.Frame(cab, bg=FONDO)
        idi.pack(side="right")
        self.v_lang = tk.StringVar(value=self.lang)
        Segmentos(idi, [("es", "ES"), ("en", "EN")], self.v_lang, self.cambia_idioma).pack()

        cuerpo = tk.Frame(raiz, bg=FONDO)
        cuerpo.pack(fill="x")
        izq = tk.Frame(cuerpo, bg=FONDO)
        der = tk.Frame(cuerpo, bg=FONDO)
        izq.grid(row=0, column=0, sticky="n", padx=(0, 10))
        der.grid(row=0, column=1, sticky="n")

        self.tarjeta_cuadro(izq)
        self.tarjeta_pantalla(izq)
        self.tarjeta_brillo(izq)
        self.tarjeta_contacto(izq)
        self.tarjeta_ordenador(der)
        self.tarjeta_km(der)
        if self.v_cuadro.get() == "1999":   # FF 86 solo existe en el DIM de 1999 / only on the 1999 DIM
            self.tarjeta_guardado(der)
        self.tarjeta_temp(der)
        self.tarjeta_avisos(raiz)

        tk.Label(raiz, text=self.t("pie").format(c=CARPETA), fg=TENUE, bg=FONDO,
                 font=(F, 8)).pack(pady=(10, 0))
        self.pintar_mensajes()

    def tarjeta(self, padre, titulo, ancho=380):
        f = tk.Frame(padre, bg=TARJ, highlightbackground=BORDE, highlightthickness=1, padx=14, pady=12,
                     width=ancho)
        f.pack(fill="x", pady=(0, 10))
        tk.Label(f, text=titulo, fg=AMBAR, bg=TARJ, font=(F, 9, "bold")).pack(anchor="w", pady=(0, 8))
        return f

    def etiqueta(self, padre, texto="", color=GRIS, tam=9, **kw):
        l = tk.Label(padre, text=texto, fg=color, bg=TARJ, font=(F, tam), justify="left", **kw)
        return l

    def tarjeta_pantalla(self, p):
        f = self.tarjeta(p, self.t("pantalla"))
        Segmentos(f, [("1", self.t("m_simhub")), ("0", self.t("m_abordo")), ("2", self.t("m_avisos"))],
                  self.v_pant, lambda: escribir("pantalla.txt", self.v_pant.get())).pack(fill="x")
        self.l_pant = self.etiqueta(f, wraplength=360)
        self.l_pant.pack(anchor="w", pady=(8, 0))
        self.ayuda_pantalla()

    def ayuda_pantalla(self):
        try:
            self.l_pant.config(text=self.t("m_ayuda").get(self.v_pant.get(), ""))
        except tk.TclError:
            pass

    def tarjeta_ordenador(self, p):
        f = self.tarjeta(p, self.t("ordenador"))
        b = tk.Frame(f, bg=TARJ)
        b.pack(anchor="w")
        Boton(b, self.t("siguiente"), lambda: sumar("boton.txt")).pack(side="left", padx=(0, 8))
        Boton(b, self.t("reset"), self.reset, AMBAR, AMBAR_OSC).pack(side="left")
        self.l_reset = self.etiqueta(f, wraplength=360)
        self.l_reset.pack(anchor="w", pady=(8, 0))

    def reset(self):
        sumar("reset.txt")
        self.msg["reset"] = ("reset_ok", {"h": time.strftime("%H:%M:%S")})
        self.pintar_mensajes()

    def tarjeta_brillo(self, p):
        f = self.tarjeta(p, self.t("brillo"))
        fila = tk.Frame(f, bg=TARJ)
        fila.pack(fill="x")
        tk.Label(fila, text="☀", fg=GRIS, bg=TARJ, font=(F, 12)).pack(side="left")
        self.esc = ttk.Scale(fila, from_=0, to=255, length=250, variable=self.v_brillo,
                             command=self.cambia_brillo, style="A.Horizontal.TScale")
        self.esc.pack(side="left", padx=8)
        self.l_brillo = tk.Label(fila, fg=TEXTO, bg=TARJ, font=(F, 12, "bold"), width=4)
        self.l_brillo.pack(side="left")
        fila2 = tk.Frame(f, bg=TARJ)
        fila2.pack(fill="x", pady=(8, 0))
        Interruptor(fila2, self.v_auto, self.cambia_auto).pack(side="left")
        self.etiqueta(fila2, self.t("auto"), TEXTO, 10).pack(side="left", padx=8)
        self.cambia_auto(escribir_archivo=False)

    def cambia_brillo(self, _=None):
        v = int(float(self.v_brillo.get()))
        self.l_brillo.config(text=str(v))
        if not self.v_auto.get():
            escribir("brillo.txt", v)

    def cambia_auto(self, escribir_archivo=True):
        if self.v_auto.get():
            self.esc.state(["disabled"])
            self.l_brillo.config(text="AUTO", fg=GRIS)
            if escribir_archivo:
                borrar("brillo.txt")
        else:
            self.esc.state(["!disabled"])
            self.l_brillo.config(fg=TEXTO)
            self.cambia_brillo()

    def tarjeta_km(self, p):
        f = self.tarjeta(p, self.t("km"))
        fila = tk.Frame(f, bg=TARJ)
        fila.pack(fill="x")
        Interruptor(fila, self.v_km, lambda: escribir("km.txt", 1 if self.v_km.get() else 0)).pack(side="left")
        self.etiqueta(fila, self.t("km_txt"), TEXTO, 10).pack(side="left", padx=8)
        self.etiqueta(f, self.t("km_ayuda")).pack(anchor="w", pady=(6, 0))

    def tarjeta_cuadro(self, p):
        f = self.tarjeta(p, self.t("cuadro"))
        Segmentos(f, [("1999", "150 · 1999"), ("2001", "570T · 2001"), ("580t", "580T")],
                  self.v_cuadro, self.cambia_cuadro).pack(fill="x")
        self.etiqueta(f, self.t("cuadro_ayuda")).pack(anchor="w", pady=(6, 0))

    def cambia_cuadro(self):
        if self.v_cuadro.get() != "1999" and self.v_guardado.get():
            self.v_guardado.set(False)
            escribir("guardado.txt", 0)
        self.guardar()
        self.after_idle(self.construir)

    def tarjeta_guardado(self, p):
        f = self.tarjeta(p, self.t("guardado"))
        fila = tk.Frame(f, bg=TARJ)
        fila.pack(fill="x")
        Interruptor(fila, self.v_guardado,
                    lambda: escribir("guardado.txt", 1 if self.v_guardado.get() else 0)).pack(side="left")
        self.etiqueta(fila, self.t("guardado_txt"), TEXTO, 10).pack(side="left", padx=8)
        self.etiqueta(f, self.t("guardado_ayuda")).pack(anchor="w", pady=(6, 0))

    def tarjeta_contacto(self, p):
        f = self.tarjeta(p, self.t("contacto"))
        b = tk.Frame(f, bg=TARJ)
        b.pack(anchor="w")
        Boton(b, "⏻  " + self.t("apagar"), self.apagar, ROJO, ROJO_OSC).pack(side="left", padx=(0, 8))
        Boton(b, self.t("juego"), self.contacto_juego).pack(side="left")
        self.pb = ttk.Progressbar(f, length=350, maximum=ESPERA_GUARDAR, style="A.Horizontal.TProgressbar")
        self.pb.pack(anchor="w", pady=(10, 6))
        self.pb["value"] = ESPERA_GUARDAR - self.cuenta if self.cuenta > 0 else 0
        self.l_cont = self.etiqueta(f, tam=10)
        self.l_cont.pack(anchor="w")
        self.pintar_contacto()

    def pintar_contacto(self):
        if self.cuenta > 0:
            self.l_cont.config(text="● " + self.t("c_guardando").format(s=self.cuenta), fg=AMBAR)
        elif self.cuenta == -1:
            self.l_cont.config(text="● " + self.t("c_listo"), fg=VERDE)
        elif leer("contacto.txt", "") == "0":
            self.l_cont.config(text="● " + self.t("c_quitado"), fg=ROJO)
        else:
            self.l_cont.config(text="● " + self.t("c_juego"), fg=GRIS)

    def apagar(self):
        escribir("contacto.txt", 0)
        self.cuenta = ESPERA_GUARDAR + 1
        if self.after_ap:
            self.after_cancel(self.after_ap)
        self.tic_apagar()

    def tic_apagar(self):
        self.cuenta -= 1
        self.pb["value"] = ESPERA_GUARDAR - self.cuenta
        if self.cuenta > 0:
            self.after_ap = self.after(1000, self.tic_apagar)
        else:
            self.cuenta = -1
        self.pintar_contacto()

    def contacto_juego(self):
        self.cuenta = 0
        if self.after_ap:
            self.after_cancel(self.after_ap)
            self.after_ap = None
        borrar("contacto.txt")
        self.pb["value"] = 0
        self.pintar_contacto()

    def tarjeta_temp(self, p):
        f = self.tarjeta(p, self.t("temp"))
        fila = tk.Frame(f, bg=TARJ)
        fila.pack(fill="x")
        Interruptor(fila, self.v_temp, self.cambia_temp).pack(side="left")
        self.etiqueta(fila, self.t("temp_txt"), TEXTO, 10).pack(side="left", padx=8)
        fila2 = tk.Frame(f, bg=TARJ)
        fila2.pack(fill="x", pady=(8, 0))
        for txt, var in ((self.t("lat"), self.v_lat), (self.t("lon"), self.v_lon)):
            self.etiqueta(fila2, txt).pack(side="left")
            e = tk.Entry(fila2, textvariable=var, width=10, bg=FONDO, fg=TEXTO, insertbackground=TEXTO,
                         relief="flat", highlightthickness=1, highlightbackground=LINEA,
                         highlightcolor=AMBAR, font=(F, 10))
            e.pack(side="left", padx=(6, 14), ipady=3)
            e.bind("<FocusOut>", lambda ev: self.guardar())
        self.l_temp = self.etiqueta(f, wraplength=360)
        self.l_temp.pack(anchor="w", pady=(8, 0))

    def guardar(self):
        self.cfg.update(lat=self.v_lat.get(), lon=self.v_lon.get(), temp_real=self.v_temp.get(), lang=self.lang,
                        cuadro=self.v_cuadro.get())
        guardar_cfg(self.cfg)

    def cambia_temp(self):
        self.guardar()
        if self.v_temp.get():
            self.pedir_temperatura()
        else:
            if self.after_temp:
                self.after_cancel(self.after_temp)
                self.after_temp = None
            borrar("temperatura.txt")
            self.msg["temp"] = ("temp_off", {})
            self.pintar_mensajes()

    def pedir_temperatura(self):
        self.guardar()
        lat, lon = self.v_lat.get().replace(",", "."), self.v_lon.get().replace(",", ".")

        def trabajo():   # en otro hilo / in another thread
            try:
                url = (f"https://api.open-meteo.com/v1/forecast?latitude={lat}"
                       f"&longitude={lon}&current=temperature_2m")
                with urllib.request.urlopen(url, timeout=10) as r:
                    t = round(json.load(r)["current"]["temperature_2m"])
                escribir("temperatura.txt", t)
                m = ("temp_ok", {"t": t, "h": time.strftime("%H:%M")})
            except Exception:
                m = ("temp_err", {})
            self.after(0, lambda: (self.msg.__setitem__("temp", m), self.pintar_mensajes()))

        threading.Thread(target=trabajo, daemon=True).start()
        if self.after_temp:
            self.after_cancel(self.after_temp)
        self.after_temp = self.after(600000, self.pedir_temperatura)

    def tarjeta_avisos(self, p):
        f = self.tarjeta(p, self.t("avisos"))
        g = tk.Frame(f, bg=TARJ)
        g.pack(fill="x")
        for i, nombre in enumerate(self.t("nombres")):
            c = tk.Checkbutton(g, text=nombre, variable=self.v_av[i], bg=TARJ, fg=TEXTO, selectcolor=FONDO,
                               activebackground=TARJ, activeforeground=AMBAR, font=(F, 10),
                               highlightthickness=0, bd=0, cursor="hand2", anchor="w", width=24)
            c.grid(row=i // 3, column=i % 3, sticky="w", pady=2)
        b = tk.Frame(f, bg=TARJ)
        b.pack(fill="x", pady=(10, 0))
        Boton(b, self.t("mostrar"), self.mostrar).pack(side="left", padx=(0, 8))
        Boton(b, self.t("quitar"), self.quitar, LINEA, BORDE).pack(side="left", padx=(0, 8))
        Boton(b, "▶  " + self.t("auto_prueba"), self.prueba_auto, AMBAR, AMBAR_OSC).pack(side="left")
        self.l_av = self.etiqueta(b, tam=10)
        self.l_av.pack(side="left", padx=12)

    def pintar_mensajes(self):
        for k, l in (("reset", self.l_reset), ("temp", self.l_temp), ("av", self.l_av)):
            m = self.msg[k]
            if k == "reset" and m is None:
                m = ("reset_ayuda", {})
            if k == "temp" and m is None:
                m = ("temp_off", {}) if not self.v_temp.get() else ("temp_err", {})
            if m is None:
                l.config(text="")
                continue
            clave, args = m
            if clave == "paso_av":
                args = {"n": f"{BITS_AVISOS[args['i']]}: {self.t('nombres')[args['i']]}"}
            l.config(text=self.t(clave).format(**args),
                     fg=ROJO if clave == "temp_err" else (TEXTO if clave in ("temp_ok", "paso_av", "mandando") else GRIS))

    # ---------------- avisos
    def modo_avisos(self):
        if self.v_pant.get() != "2":
            self.v_pant.set("2")
            escribir("pantalla.txt", 2)

    def parar_auto(self):
        self.paso_aviso = None
        if self.after_av:
            self.after_cancel(self.after_av)
            self.after_av = None

    def mostrar(self):
        self.parar_auto()
        s = sum(bit for bit, v in zip(BITS_AVISOS, self.v_av) if v.get())
        self.modo_avisos()
        escribir("avisos.txt", s)
        self.msg["av"] = ("mandando", {"v": s})
        self.pintar_mensajes()

    def quitar(self, clave="juego_av"):
        self.parar_auto()
        borrar("avisos.txt")
        self.msg["av"] = (clave, {})
        self.pintar_mensajes()

    def prueba_auto(self):
        self.parar_auto()
        self.modo_avisos()
        self.paso_aviso = 0
        self.tic_aviso()

    def tic_aviso(self):
        if self.paso_aviso is None:
            return
        if self.paso_aviso >= len(BITS_AVISOS):
            self.quitar("fin")
            return
        escribir("avisos.txt", BITS_AVISOS[self.paso_aviso])
        self.msg["av"] = ("paso_av", {"i": self.paso_aviso})
        self.pintar_mensajes()
        self.paso_aviso += 1
        self.after_av = self.after(6000, self.tic_aviso)

    # ---------------- idioma / language
    def cambia_idioma(self):
        self.lang = self.v_lang.get()
        self.guardar()
        self.construir()

    # ---------------- sincronizar con cambios de fuera (Stream Deck, .bat)
    def sincronizar(self):
        p = leer("pantalla.txt", "1")
        if p != self.v_pant.get():
            self.v_pant.set(p)
        km = leer("km.txt", "0") == "1"
        if km != self.v_km.get():
            self.v_km.set(km)
        g = leer("guardado.txt", "0") == "1"
        if g != self.v_guardado.get():
            self.v_guardado.set(g)
        auto = not os.path.exists(ruta("brillo.txt"))
        if auto != self.v_auto.get():
            self.v_auto.set(auto)
            self.cambia_auto(escribir_archivo=False)
        if not auto:
            try:
                b = int(leer("brillo.txt", "255"))
                if b != int(float(self.v_brillo.get())):
                    self.v_brillo.set(b)
                    self.l_brillo.config(text=str(b))
            except ValueError:
                pass
        if self.cuenta == 0:
            self.pintar_contacto()
        self.after(2000, self.sincronizar)


# ------------------------------------------------------------ ordenes sin ventana / commands without window
def orden(args):
    a = [x.lower() for x in args]
    cmd, arg = a[0], (a[1] if len(a) > 1 else "")
    if cmd in ("siguiente", "next"):
        sumar("boton.txt")
    elif cmd == "reset":
        sumar("reset.txt")
    elif cmd in ("brillo+", "brillo-", "brightness+", "brightness-") or (cmd in ("brillo", "brightness") and arg):
        if arg == "auto":
            borrar("brillo.txt")
            return
        try:
            b = int(leer("brillo.txt", "255"))
        except ValueError:
            b = 255
        if cmd.endswith("+"):
            b += 32
        elif cmd.endswith("-"):
            b -= 32
        else:
            b = int(arg)
        escribir("brillo.txt", max(0, min(255, b)))
    elif cmd in ("pantalla", "display"):
        escribir("pantalla.txt", {"simhub": 1, "abordo": 0, "trip": 0, "avisos": 2, "messages": 2}.get(arg, 1))
    elif cmd in ("km", "odometer"):
        escribir("km.txt", 1 if arg == "on" else 0)
    elif cmd in ("guardado", "save"):
        escribir("guardado.txt", 1 if arg == "on" else 0)
    elif cmd in ("apagar", "off"):
        escribir("contacto.txt", 0)
    elif cmd in ("juego", "game"):
        borrar("contacto.txt")
    else:
        raise SystemExit(f"orden desconocida / unknown command: {cmd}")


if __name__ == "__main__":
    if len(sys.argv) > 1:
        orden(sys.argv[1:])
    else:
        App().mainloop()
