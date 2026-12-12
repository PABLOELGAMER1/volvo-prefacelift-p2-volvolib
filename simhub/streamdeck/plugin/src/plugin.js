// Plugin de Stream Deck para el DIM Volvo P2 / Stream Deck plugin for the Volvo P2 DIM.
// Escribe los mismos archivos de C:\SimHubTemp que la app control_dim y los .bat;
// la formula Ncalc.txt de SimHub los lee y se los manda al Arduino.
// Writes the same C:\SimHubTemp files as the control_dim app and the .bat files;
// SimHub's Ncalc.txt formula reads them and sends them to the Arduino.
import streamDeck, { SingletonAction } from "@elgato/streamdeck";
import fs from "node:fs";
import path from "node:path";

const CARPETA = "C:\\SimHubTemp";
const ID = "com.tinito.volvodim";

// ------------------------------------------------------------ archivos / files
const ruta = (n) => path.join(CARPETA, n);

function escribir(n, v) {
	fs.mkdirSync(CARPETA, { recursive: true });
	fs.writeFileSync(ruta(n), String(v), "ascii"); // sin salto de linea / no newline
}

function leer(n, defecto) {
	try {
		return fs.readFileSync(ruta(n), "ascii").trim();
	} catch {
		return defecto;
	}
}

function borrar(n) {
	try {
		fs.unlinkSync(ruta(n));
	} catch {
		/* no existe / does not exist */
	}
}

function sumar(n) {
	const v = parseInt(leer(n, "0"), 10) || 0;
	escribir(n, (v + 1) % 100);
}

function brillo() {
	if (!fs.existsSync(ruta("brillo.txt"))) return null; // automatico / automatic
	const b = parseInt(leer("brillo.txt", "255"), 10);
	return Number.isNaN(b) ? 255 : Math.max(0, Math.min(255, b));
}

// ------------------------------------------------------------ textos / texts
const TXT = {
	es: { auto: "AUTO", simhub: "SIMHUB", abordo: "A BORDO", avisos: "AVISOS", si: "SÍ", no: "NO", juego: "JUEGO", off: "QUITADO" },
	en: { auto: "AUTO", simhub: "SIMHUB", abordo: "TRIP", avisos: "MESSAGES", si: "ON", no: "OFF", juego: "GAME", off: "OFF" },
};
const t = (k) => (TXT[streamDeck.info.application.language] ?? TXT.en)[k];

// ------------------------------------------------------------ acciones / actions
class Accion extends SingletonAction {
	constructor(sufijo) {
		super();
		this.manifestId = `${ID}.${sufijo}`;
	}
	// estado/titulo que muestra la tecla segun los archivos / key look from the files
	pintar() {
		return { titulo: "" };
	}
	async refrescar() {
		const { titulo, estado } = this.pintar();
		for (const a of this.actions) {
			if (!a.isKey()) continue;
			const clave = `${titulo}|${estado}`;
			if (a.__ultimo === clave) continue; // no repintar si no cambia / skip if unchanged
			a.__ultimo = clave;
			if (estado !== undefined) await a.setState(estado);
			await a.setTitle(titulo);
		}
	}
	async onWillAppear(ev) {
		ev.action.__ultimo = undefined;
		await this.refrescar();
	}
	async onKeyDown(ev) {
		try {
			this.pulsar();
			for (const a of this.actions) a.__ultimo = undefined;
			await this.refrescar();
			if (this.confirmar) await ev.action.showOk();
		} catch (e) {
			streamDeck.logger.error(`${this.manifestId}: ${e}`);
			await ev.action.showAlert();
		}
	}
}

class Siguiente extends Accion {
	constructor() { super("siguiente"); this.confirmar = true; }
	pulsar() { sumar("boton.txt"); }
}

class Reset extends Accion {
	constructor() { super("reset"); this.confirmar = true; }
	pulsar() { sumar("reset.txt"); }
}

class Brillo extends Accion {
	constructor(sufijo, paso) { super(sufijo); this.paso = paso; }
	pulsar() {
		if (this.paso === 0) return borrar("brillo.txt");
		const b = brillo() ?? 255;
		escribir("brillo.txt", Math.max(0, Math.min(255, b + this.paso)));
	}
	pintar() {
		const b = brillo();
		return { titulo: b === null ? t("auto") : `${Math.round((b * 100) / 255)}%` };
	}
}

// simhub (1) -> a bordo (0) -> avisos (2) -> simhub ...
class Pantalla extends Accion {
	constructor() { super("pantalla"); }
	pulsar() {
		const sig = { 1: 0, 0: 2, 2: 1 }[leer("pantalla.txt", "1")] ?? 1;
		escribir("pantalla.txt", sig);
	}
	pintar() {
		const p = leer("pantalla.txt", "1");
		return { titulo: t({ 0: "abordo", 2: "avisos" }[p] ?? "simhub") };
	}
}

class Interruptor extends Accion {
	constructor(sufijo, archivo) { super(sufijo); this.archivo = archivo; }
	activo() { return leer(this.archivo, "0") === "1"; }
	pulsar() { escribir(this.archivo, this.activo() ? 0 : 1); }
	pintar() {
		const on = this.activo();
		return { estado: on ? 1 : 0, titulo: on ? t("si") : t("no") };
	}
}

// estado 0 = contacto del juego (sin archivo), 1 = quitado a mano (contacto.txt = 0)
// state 0 = game ignition (no file), 1 = turned off by hand (contacto.txt = 0)
class Contacto extends Accion {
	constructor() { super("contacto"); }
	quitado() { return leer("contacto.txt", "") === "0"; }
	pulsar() { this.quitado() ? borrar("contacto.txt") : escribir("contacto.txt", 0); }
	pintar() {
		const q = this.quitado();
		return { estado: q ? 1 : 0, titulo: q ? t("off") : t("juego") };
	}
}

const acciones = [
	new Siguiente(),
	new Reset(),
	new Brillo("brillo-mas", 32),
	new Brillo("brillo-menos", -32),
	new Brillo("brillo-auto", 0),
	new Pantalla(),
	new Interruptor("km", "km.txt"),
	new Interruptor("guardado", "guardado.txt"),
	new Contacto(),
];
acciones.forEach((a) => streamDeck.actions.registerAction(a));

// Sigue los cambios hechos desde la app o los .bat / follow changes made from the app or the .bat files
setInterval(() => acciones.forEach((a) => a.refrescar().catch(() => {})), 1500);

streamDeck.connect();
