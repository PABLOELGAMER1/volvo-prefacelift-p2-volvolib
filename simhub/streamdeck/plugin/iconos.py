import math, os, sys
import cairocffi as cairo

OUT = sys.argv[1]
FONDO = (0.07, 0.07, 0.08)
AMBAR = (1.0, 0.69, 0.125)
GRIS = (0.45, 0.45, 0.48)
ROJO = (0.94, 0.27, 0.27)
VERDE = (0.13, 0.77, 0.37)
BLANCO = (1, 1, 1)


def sol(c, signo=None):
    c.arc(0.5, 0.5, 0.16, 0, 2 * math.pi); c.stroke()
    for i in range(8):
        a = i * math.pi / 4
        c.move_to(0.5 + 0.25 * math.cos(a), 0.5 + 0.25 * math.sin(a))
        c.line_to(0.5 + 0.36 * math.cos(a), 0.5 + 0.36 * math.sin(a))
    c.stroke()
    if signo:
        c.save(); c.set_line_width(c.get_line_width() * 0.9)
        c.move_to(0.42, 0.5); c.line_to(0.58, 0.5)
        if signo == "+":
            c.move_to(0.5, 0.42); c.line_to(0.5, 0.58)
        c.stroke(); c.restore()


def g_sig(c):
    for dx in (0.0, 0.2):
        c.move_to(0.3 + dx, 0.25); c.line_to(0.52 + dx, 0.5); c.line_to(0.3 + dx, 0.75)
    c.stroke()


def g_reset(c):
    c.arc(0.5, 0.52, 0.27, math.radians(-60), math.radians(240)); c.stroke()
    a = math.radians(-60); x, y = 0.5 + 0.27 * math.cos(a), 0.52 + 0.27 * math.sin(a)
    c.move_to(x - 0.13, y - 0.02); c.line_to(x, y); c.line_to(x + 0.01, y - 0.14); c.stroke()
    c.arc(0.5, 0.52, 0.07, 0, 2 * math.pi); c.stroke()


def g_pantalla(c):
    c.rectangle(0.16, 0.24, 0.68, 0.46); c.stroke()
    for y in (0.37, 0.47, 0.57):
        c.move_to(0.26, y); c.line_to(0.74 if y != 0.57 else 0.55, y)
    c.stroke()
    c.move_to(0.38, 0.8); c.line_to(0.62, 0.8); c.stroke()


def g_km(c):
    c.arc(0.5, 0.6, 0.32, math.radians(180), math.radians(360)); c.stroke()
    for i in range(5):
        a = math.radians(180 + i * 45)
        c.move_to(0.5 + 0.25 * math.cos(a), 0.6 + 0.25 * math.sin(a))
        c.line_to(0.5 + 0.32 * math.cos(a), 0.6 + 0.32 * math.sin(a))
    c.stroke()
    a = math.radians(300)
    c.move_to(0.5, 0.6); c.line_to(0.5 + 0.22 * math.cos(a), 0.6 + 0.22 * math.sin(a)); c.stroke()
    c.rectangle(0.36, 0.72, 0.28, 0.1); c.stroke()


def g_disco(c):
    c.move_to(0.2, 0.2); c.line_to(0.68, 0.2); c.line_to(0.8, 0.32); c.line_to(0.8, 0.8)
    c.line_to(0.2, 0.8); c.close_path(); c.stroke()
    c.rectangle(0.32, 0.2, 0.32, 0.18); c.stroke()
    c.rectangle(0.3, 0.54, 0.4, 0.26); c.stroke()


def g_llave(c):
    c.arc(0.32, 0.5, 0.15, 0, 2 * math.pi); c.stroke()
    c.move_to(0.47, 0.5); c.line_to(0.84, 0.5)
    c.move_to(0.74, 0.5); c.line_to(0.74, 0.62)
    c.move_to(0.64, 0.5); c.line_to(0.64, 0.6); c.stroke()


GLIFOS = {"siguiente": g_sig, "reset": g_reset, "brillo_mas": lambda c: sol(c, "+"),
          "brillo_menos": lambda c: sol(c, "-"), "brillo_auto": sol, "pantalla": g_pantalla,
          "km": g_km, "guardado": g_disco, "contacto": g_llave}


def png(ruta, tam, glifo, color, fondo=None, zona=1.0):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, tam, tam)
    c = cairo.Context(s)
    if fondo:
        c.set_source_rgb(*fondo); c.paint()
    c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND)
    # glifo en la parte de arriba de la tecla / glyph in the upper part of the key
    lado = tam * zona
    c.translate((tam - lado) / 2, tam * 0.08 if fondo else 0)
    c.scale(lado, lado)
    c.set_line_width(0.075 if not fondo else 0.065)
    c.set_source_rgb(*color)
    GLIFOS[glifo](c)
    s.write_to_png(ruta)


def todo():
    a = os.path.join(OUT, "imgs", "actions"); os.makedirs(a, exist_ok=True)
    p = os.path.join(OUT, "imgs", "plugin"); os.makedirs(p, exist_ok=True)
    estados = {"km": [("off", GRIS), ("on", AMBAR)], "guardado": [("off", GRIS), ("on", AMBAR)],
               "contacto": [("juego", VERDE), ("off", ROJO)]}
    for g in GLIFOS:
        png(f"{a}/{g}.png", 20, g, BLANCO); png(f"{a}/{g}@2x.png", 40, g, BLANCO)
        for suf, col in estados.get(g, [("", AMBAR)]):
            n = f"{g}_{suf}" if suf else g
            png(f"{a}/{n}_key.png", 72, g, col, FONDO, 0.58)
            png(f"{a}/{n}_key@2x.png", 144, g, col, FONDO, 0.58)
    png(f"{p}/categoria.png", 28, "km", BLANCO); png(f"{p}/categoria@2x.png", 56, "km", BLANCO)
    png(f"{p}/icono.png", 256, "km", AMBAR, FONDO, 0.8); png(f"{p}/icono@2x.png", 512, "km", AMBAR, FONDO, 0.8)


todo()
