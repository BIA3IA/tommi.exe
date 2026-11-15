"""Scocca stampabile di TOMMI.exe per la scheda E32R40T (ESP32-32E, 4.0").

Origine al centro dell'area visibile dello schermo, X verso destra, Y verso l'alto,
Z verso chi guarda. La faccia frontale è a z = 0, tutto il resto è a z negativa.

    uv run make              # STL/STEP in out/ + controllo degli ingombri
    uv run make --scheda ref/E32R40T_3D.step
"""

from __future__ import annotations

import math
import os
import sys
import tomllib
import zipfile
from dataclasses import dataclass
from pathlib import Path

import numpy as np
from build123d import (
    Align,
    Axis,
    Box,
    Circle,
    Compound,
    Cylinder,
    Edge,
    Ellipse,
    Face,
    Location,
    Part,
    Plane,
    Polygon,
    Pos,
    Rectangle,
    RectangleRounded,
    Rot,
    Sketch,
    SlotCenterToCenter,
    Vector,
    Wire,
    export_step,
    export_stl,
    extrude,
    import_step,
    mirror,
    offset,
    scale,
    sweep,
)
from shapely import affinity
from shapely.geometry import MultiPoint
from shapely.geometry import Polygon as SPoly
from shapely.geometry import box as sbox
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

QUI = Path(__file__).resolve().parent
OUT = QUI / "out"

# Corpo
LARGHEZZA = 218.0
ALTEZZA = 84.0
RAGGIO_ANGOLI_SU = 14.0
RAGGIO_ANGOLI_GIU = 28.0
PARETE = 2.4
SPESSORE_FRONTALE = 2.5
SPESSORE_RETRO = 2.0
SMUSSO_FRONTE = 1.2
SMUSSO_RETRO = 2.2  # smusso e non raccordo: sul piatto non crea sbalzi
PROFONDITA = 23.7
Z_DIVISIONE = -9.5  # piano tra guscio frontale e posteriore, sull'asse dell'USB-C
LABBRO = (1.2, 2.0)  # spessore, altezza del bordino di centraggio sul retro
GIOCO = 0.2

# Orecchie da gatto (centro x, larghezza base, altezza sopra il bordo, inclinazione)
ORECCHIE_X = 38.0
ORECCHIE_BASE = 32.0
ORECCHIE_ALTEZZA = 22.0
ORECCHIE_INCLINAZIONE = 7.0  # la punta va verso l'esterno
ORECCHIE_PANCIA = 3.2  # quanto è curvo il lato esterno
ORECCHIE_RAGGIO_PUNTA = 2.6  # deve restare più grande dello smusso del retro
ORECCHIE_RAGGIO_ATTACCO = 4.0
# Interno dell'orecchio: incavo sul fronte che accoglie un inserto di un altro colore
ORECCHIE_INTERNO = (15.0, 13.0, 1.2)  # base, altezza, profondità dell'incavo
ORECCHIE_INTERNO_GIOCO = 0.15

# Scheda E32R40T (disegno LCDwiki E32R40T_Size.pdf)
SCHEDA = (111.11, 60.88)
SCHEDA_FORI_INTERASSE = (104.11, 53.28)
SCHEDA_PCB = 1.6
SCHEDA_PILA_SCHERMO = 4.05  # dal fronte del touch alla faccia anteriore del PCB
TOUCH_VISIBILE = (85.22, 56.88)
TOUCH_VISIBILE_DAL_BORDO = 10.27  # lato antenna, quello opposto all'USB-C
TOUCH_ESTERNO = (93.87, 60.48)
TOUCH_ESTERNO_DAL_BORDO = 8.47
LCD = (94.57, 60.88)
LCD_DAL_BORDO = 8.27
GIOCO_VETRO = 0.3  # aria tra cornice e touch: la cornice non deve premere sul resistivo
FINESTRA_MARGINE = 0.6
FINESTRA_SMUSSO = 1.0

# Switch MX
MX_FORO = 14.0
MX_PLACCA = 1.5
MX_TASCA = 16.4  # sotto la placca, per le clip e il corpo da 15.6
MX_CORPO = 15.6
MX_CORPO_PROFONDITA = 5.0
MX_CAVI_PROFONDITA = 11.0
KEYCAP = 18.0
PASSO_DPAD = 19.0
DPAD = (-76.5, 8.0)
TASTO_B = (64.5, 9.5)
TASTO_A = (85.0, 22.0)
TASTO_MENU = (80.0, -21.0)

# Prolunga corta, misurata: i due terminali sono uguali, 27 × 13 × 6,5 mm più un
# passacavo tondo; il maschio è misurato fuori dalla presa della scheda.
USB_MASCHIO = (27.0, 13.0, 7.0)
USB_FEMMINA = (27.0, 13.0, 7.5)  # sede alta fino a 7,5: il fermo scende sul corpo da 6,5
USB_PASSACAVO = (6.0, 7.6)  # lunghezza, diametro
USB_PORTA_Z = -17.6
USB_PORTA_Y = -15.5
USB_PORTA_DAL_BORDO = 2.0
USB_APERTURA = (10.4, 5.2)
USB_ACCESSO = (17.0, 11.0)
USB_BATTUTA = 0.8
USB_GIOCO = 0.3
USB_VITI = ((86.0, -26.0), (101.0, -5.0))  # la seconda oltre il passacavo del maschio
USB_FERMO_SPESSORE = 1.6
USB_BOSS_CIMA = -15.7
USB_VITE = 8.0
USB_CAVO_DIAMETRO = 7.0  # poco meno del passacavo, arrotondato per eccesso
USB_CAVO_LUNGHEZZA = 100.0  # tratto morbido tra i due passacavi
USB_CURVA_RAGGIO = 10.0  # curva stretta all'uscita del maschio
USB_CAVO_DISCESA = 50.0  # tratto in cui il cavo scende dall'asse del maschio a quello della femmina

# VEXUNGA B0CSJTHZHR, variante Mini 2 Pin-Nero: foro dichiarato 13 x 9 mm.
INTERRUTTORE_X = 70.0
INTERRUTTORE_FORO = (13.0, 9.0)
INTERRUTTORE_CORNICE = (15.0, 10.0)
INTERRUTTORE_CORPO_PROFONDITA = 21.0  # disegno venditore: 18 mm con terminali, più spazio per i fili
INTERRUTTORE_PANNELLO = 1.6
INTERRUTTORE_Z = -15.5

# Ingombro massimo dichiarato nell'annuncio B0HBQBDXJ5; variante da confermare.
BATTERIA = (65.0, 35.0, 10.0)
BATTERIA_CENTRO = (5.0, 0.0)  # libera il modulo ESP32 sul retro del PCB
BATTERIA_GIOCO = 1.0
BATTERIA_NERVATURE = 6.0

# Altoparlante a scatoletta chiusa (kit Waveshare ESP32-C6-LCD-1.69), da misurare:
# il foro del suono va contro la griglia, da qualunque lato sia.
ALTOPARLANTE_CENTRO = (-76.5, 8.0)
ALTOPARLANTE = (22.0, 16.0, 7.0)  # lunghezza, larghezza, spessore
ALTOPARLANTE_GIOCO = 0.3
ALTOPARLANTE_PARETE = 1.2
ALTOPARLANTE_DENTE = 0.6  # dentini a scatto sui lati lunghi, niente colla
ALTOPARLANTE_PASSACAVO = 4.0
GRIGLIA_MARGINE = 1.2
GRIGLIA_CAMERA = 0.5  # spazio acustico interno, senza alzare lo speaker
GRIGLIA_APPOGGIO = 1.8

# Viti M3 che si filettano da sole nella plastica, senza inserti.
# Il foro stampato esce di solito 0,1-0,2 mm più stretto: 2,7 a disegno è circa 2,5-2,6 reale.
FORO_PILOTA_M3 = 2.7
PILOTA_COLONNINA = 6.5  # M3x12: 5,5 mm di filetto, 1 mm di margine sul fondo
PILOTA_SCHEDA = 5.5  # M3x6 attraverso il PCB: 4,4 mm di filetto
VITE_M3_PASSANTE = 3.4
TESTA_M3 = (6.4, 7.7)  # svaso dal retro: diametro e profondità
STRATO_PONTE = 0.2  # altezza layer consigliata: i due gradini sopra lo svaso valgono uno strato ciascuno
VITE_SCHEDA = 6.0
VITE_CHIUSURA = 12.0
COLONNINA = 7.5
COLONNINA_RETRO = 9.0  # più grossa perché contiene lo svaso della testa
TORRETTA_SCHEDA = 8.0
COLONNINE = [(-100.0, -26.0), (-98.0, 30.0), (98.0, 30.0), (98.0, -27.0), (-25.0, -36.5), (-45.0, 36.5)]

# Fori per RESET e BOOT (si premono con una graffetta)
FORO_PULSANTI = 2.5

TESTO_RETRO = ""  # retro liscio, senza cuore, scritta o zampina decorativa
TESTO_DIMENSIONE = 10.0
TESTO_INCLINAZIONE = 12.0  # gradi, sale verso destra guardando il retro
TESTO_CENTRO = (0.0, 0.0)  # centro dell'intero gruppo sul corpo, guardando il retro
TESTO_PROFONDITA = 1.0  # cinque layer da 0,2: inserti a colori o cambio filamento
FONT_GIOCO = QUI.parents[1] / "assets" / "fonts" / "main.toml"
CUORE_SCALA = 1.5
ZAMPA_SCALA = 1.4
INCASTRO_GIOCO = 0.15
TESTO_FONT = [
    "/usr/share/fonts/TTF/JetBrainsMonoNerdFont-Bold.ttf",
    "/usr/share/fonts/noto/NotoSans-Bold.ttf",
    "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
]

# Supporto da scrivania
SUPPORTO_ANGOLO = 65.0
SUPPORTO_LARGHEZZA = 100.0
SUPPORTO_SPESSORE = 4.0
SUPPORTO_SCHIENALE = 55.0
SUPPORTO_LABBRO = 6.5
SUPPORTO_GIOCO = 0.8

PIATTI = {"220 x 220": 220.0, "256 x 256": 256.0}
MARGINE_PIATTO = 5.0

Z_TOUCH = -(SPESSORE_FRONTALE + GIOCO_VETRO)
Z_PCB = Z_TOUCH - SCHEDA_PILA_SCHERMO
Z_RETRO_INTERNO = -PROFONDITA + SPESSORE_RETRO
SCHEDA_X0 = -(TOUCH_VISIBILE_DAL_BORDO + TOUCH_VISIBILE[0] / 2)
SCHEDA_X1 = SCHEDA_X0 + SCHEDA[0]
SCHEDA_Y0 = -SCHEDA[1] / 2
FORI_SCHEDA = [
    (SCHEDA_X0 + SCHEDA[0] / 2 + sx * SCHEDA_FORI_INTERASSE[0] / 2, sy * SCHEDA_FORI_INTERASSE[1] / 2)
    for sx in (-1, 1)
    for sy in (-1, 1)
]
USB_Z = Z_PCB - 2.675  # centro del connettore mid-mount, dal modello STEP

TASTI = {
    "SU": (DPAD[0], DPAD[1] + PASSO_DPAD),
    "GIU": (DPAD[0], DPAD[1] - PASSO_DPAD),
    "SINISTRA": (DPAD[0] - PASSO_DPAD, DPAD[1]),
    "DESTRA": (DPAD[0] + PASSO_DPAD, DPAD[1]),
    "A": TASTO_A,
    "B": TASTO_B,
    "MENU": TASTO_MENU,
}

# Ingombri sul retro della scheda misurati sullo STEP del produttore:
# (x0, x1, y0, y1, z0, z1) da bordo antenna, bordo inferiore, faccia anteriore del PCB.
COMPONENTI = {
    "componenti bassi": (0.0, 111.11, 0.0, 60.88, -3.3, -1.6),
    "modulo ESP32": (7.15, 24.75, 21.85, 37.65, -4.8, -1.6),
    "USB-C": (103.9, 111.48, 25.97, 34.91, -4.85, -0.5),
    "JST I2C": (14.62, 21.37, 56.17, 60.37, -5.0, -1.6),
    "JST SPI": (37.62, 44.37, 56.17, 60.37, -5.0, -1.6),
    "JST altoparlante": (59.1, 66.75, 56.49, 60.09, -6.3, -1.6),
    "JST IO35": (79.55, 83.8, 56.18, 60.38, -5.0, -1.6),
    "JST UART": (62.82, 69.57, 0.51, 4.71, -5.0, -1.6),
    "JST batteria": (83.52, 87.77, 3.09, 7.29, -5.0, -1.6),
    "RESET": (106.25, 109.45, 43.42, 47.62, -4.1, -1.6),
    "BOOT": (106.25, 109.45, 13.3, 17.5, -4.1, -1.6),
}
# Spine e fili che escono dai connettori laterali
SPINE = {
    "spina I2C": (14.0, 22.0, 60.4, 67.9, -5.5, -1.0),
    "spina SPI": (37.0, 45.0, 60.4, 67.9, -5.5, -1.0),
    "spina altoparlante": (58.6, 67.2, 60.1, 67.9, -6.8, -1.0),
    "spina IO35": (78.9, 84.4, 60.4, 67.9, -5.5, -1.0),
    "spina batteria": (83.0, 88.3, -7.0, 3.1, -5.5, -1.0),
}
PULSANTI_RETRO = {
    k: ((v[0] + v[1]) / 2 + SCHEDA_X0, (v[2] + v[3]) / 2 + SCHEDA_Y0)
    for k, v in COMPONENTI.items()
    if k in ("RESET", "BOOT")
}


def da_scheda(b):
    x0, x1, y0, y1, z0, z1 = b
    return (x0 + SCHEDA_X0, x1 + SCHEDA_X0, y0 + SCHEDA_Y0, y1 + SCHEDA_Y0, z0 + Z_PCB, z1 + Z_PCB)


def scatola(x0, x1, y0, y1, z0, z1) -> Part:
    return Pos((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * Box(x1 - x0, y1 - y0, z1 - z0)


def cilindro(x, y, d, z0, z1) -> Part:
    return Pos(x, y, z0) * Cylinder(d / 2, z1 - z0, align=(Align.CENTER, Align.CENTER, Align.MIN))


def prisma(sk, z0, z1) -> Part:
    return extrude(Pos(0, 0, z0) * sk, z1 - z0)


def _orecchio(cx: float, verso: int, base: float, alto: float, inclinazione: float, pancia: float, y0: float) -> Face:
    """Lato interno quasi dritto, lato esterno gonfio: curve di Bézier quadratiche."""
    y_cima = ALTEZZA / 2
    b_in = Vector(cx - verso * base / 2, y0)
    b_out = Vector(cx + verso * base / 2, y0)
    punta = Vector(cx + verso * inclinazione, y_cima + alto)

    def controllo(a: Vector, b: Vector, gonfio: float) -> Vector:
        d = b - a
        n = Vector(d.Y, -d.X).normalized()
        if n.X * verso < 0:
            n = -n
        return (a + b) * 0.5 + n * gonfio

    c_out = controllo(b_out, punta, pancia)
    c_in = controllo(punta, b_in, -1.0)
    # sempre in senso antiorario, altrimenti l'orecchio sinistro non si fonde col corpo
    if verso > 0:
        lati = [Edge.make_line(b_in, b_out), Edge.make_bezier(b_out, c_out, punta), Edge.make_bezier(punta, c_in, b_in)]
    else:
        lati = [Edge.make_line(b_out, b_in), Edge.make_bezier(b_in, c_in, punta), Edge.make_bezier(punta, c_out, b_out)]
    return Face(Wire(lati))


def contorno_corpo() -> Face:
    corpo = Rectangle(LARGHEZZA, ALTEZZA).faces()[0]
    corpo = corpo.fillet_2d(RAGGIO_ANGOLI_SU, corpo.vertices().filter_by(lambda v: v.Y > 0))
    return corpo.fillet_2d(
        RAGGIO_ANGOLI_GIU, corpo.vertices().filter_by(lambda v: v.Y < 0 and abs(v.X) > LARGHEZZA / 2 - 1)
    )


def contorno() -> Sketch:
    y = ALTEZZA / 2
    forma = Sketch() + contorno_corpo()
    for cx, v in ((-ORECCHIE_X, -1), (ORECCHIE_X, 1)):
        forma += _orecchio(cx, v, ORECCHIE_BASE, ORECCHIE_ALTEZZA, ORECCHIE_INCLINAZIONE, ORECCHIE_PANCIA, y - 6)
    f = forma.faces()[0]
    f = f.fillet_2d(ORECCHIE_RAGGIO_PUNTA, f.vertices().filter_by(lambda v: v.Y > y + 5))
    attacchi = f.vertices().filter_by(lambda v: abs(v.Y - y) < 0.5 and abs(abs(v.X) - ORECCHIE_X) < ORECCHIE_BASE)
    f = f.fillet_2d(ORECCHIE_RAGGIO_ATTACCO, attacchi)
    return Sketch() + f


def interno_orecchio(cx: float, verso: int, gioco: float = 0.0) -> Sketch:
    base, alto, _ = ORECCHIE_INTERNO
    y = ALTEZZA / 2
    f = _orecchio(cx + verso * 1.0, verso, base, alto, ORECCHIE_INCLINAZIONE * 0.8, ORECCHIE_PANCIA * 0.5, y - 1.0)
    f = f.fillet_2d(1.4, f.vertices().filter_by(lambda v: v.Y > y))
    f = f.fillet_2d(1.0, f.vertices().filter_by(lambda v: v.Y <= y))
    sk = Sketch() + f
    return offset(sk, -gioco) if gioco else sk


def interni_orecchie(gioco: float = 0.0) -> list[Sketch]:
    return [interno_orecchio(cx, v, gioco) for cx, v in ((-ORECCHIE_X, -1), (ORECCHIE_X, 1))]


def guscio_esterno(z0: float, z1: float, smusso_fronte: float = 0, smusso_retro: float = 0) -> Part:
    s = prisma(contorno(), z0, z1)
    if smusso_fronte:
        s = s.chamfer(smusso_fronte, None, s.edges().filter_by_position(Axis.Z, z1 - 0.01, z1 + 0.01))
    if smusso_retro:
        s = s.chamfer(smusso_retro, None, s.edges().filter_by_position(Axis.Z, z0 - 0.01, z0 + 0.01))
    return s


def interno_2d() -> Sketch:
    # le orecchie restano piene: la cavità segue solo il corpo
    return offset(Sketch() + contorno_corpo(), -PARETE)


def cavita(z0: float, z1: float) -> Part:
    return prisma(interno_2d(), z0, z1)


def finestra() -> Part:
    w = TOUCH_VISIBILE[0] + 2 * FINESTRA_MARGINE
    h = TOUCH_VISIBILE[1] + 2 * FINESTRA_MARGINE
    dritta = prisma(RectangleRounded(w, h, 1.5), -SPESSORE_FRONTALE - 1, 1)
    c = FINESTRA_SMUSSO
    svaso = prisma(RectangleRounded(w + 2 * c, h + 2 * c, 1.5 + c), -c, 1)
    svaso = svaso.chamfer(c * 0.999, None, svaso.edges().filter_by_position(Axis.Z, -c - 0.01, -c + 0.01))
    return dritta + svaso


def foro_mx(x: float, y: float) -> Part:
    passante = Pos(x, y, -SPESSORE_FRONTALE / 2) * Box(MX_FORO, MX_FORO, SPESSORE_FRONTALE + 2)
    tasca = scatola(
        x - MX_TASCA / 2, x + MX_TASCA / 2, y - MX_TASCA / 2, y + MX_TASCA / 2, -SPESSORE_FRONTALE - 1, -MX_PLACCA
    )
    return passante + tasca


def usb_apertura() -> Part:
    w, h = USB_APERTURA
    sk = Rot(0, 90, 0) * SlotCenterToCenter(w - h, h, rotation=90)
    fronte = LARGHEZZA / 2 - USB_PORTA_DAL_BORDO
    foro = Pos(fronte - 1, USB_PORTA_Y, USB_PORTA_Z) * extrude(sk, USB_PORTA_DAL_BORDO + 2)
    accesso = scatola(
        fronte + USB_BATTUTA,
        LARGHEZZA / 2 + 1,
        USB_PORTA_Y - USB_ACCESSO[0] / 2,
        USB_PORTA_Y + USB_ACCESSO[0] / 2,
        USB_PORTA_Z - USB_ACCESSO[1] / 2,
        USB_PORTA_Z + USB_ACCESSO[1] / 2,
    )
    b = volume_usb_femmina()
    sede = scatola(b[0] - USB_GIOCO, b[1], b[2] - USB_GIOCO, b[3] + USB_GIOCO, b[4] - USB_GIOCO, b[5] + USB_GIOCO)
    return foro + accesso + sede


def guscio_frontale() -> Part:
    g = guscio_esterno(Z_DIVISIONE, 0, smusso_fronte=SMUSSO_FRONTE) - cavita(Z_DIVISIONE - 1, -SPESSORE_FRONTALE)

    for x, y in FORI_SCHEDA:
        g += cilindro(x, y, TORRETTA_SCHEDA, Z_PCB, -SPESSORE_FRONTALE + 0.01)
    for x, y in COLONNINE:
        g += cilindro(x, y, COLONNINA, Z_DIVISIONE, -SPESSORE_FRONTALE + 0.01)

    g -= finestra()
    for x, y in TASTI.values():
        g -= foro_mx(x, y)
    for x, y in FORI_SCHEDA:
        g -= cilindro(x, y, FORO_PILOTA_M3, Z_PCB - 1, Z_PCB + PILOTA_SCHEDA)
    for x, y in COLONNINE:
        g -= cilindro(x, y, FORO_PILOTA_M3, Z_DIVISIONE - 1, Z_DIVISIONE + PILOTA_COLONNINA)
    for sk in interni_orecchie():
        g -= prisma(sk, -ORECCHIE_INTERNO[2], 1)
    return g


def griglia_2d() -> Sketch:
    zampa = zampa_2d()
    bb = zampa.bounding_box()
    fattore = min(
        (ALTOPARLANTE[0] - 2 * GRIGLIA_MARGINE) / bb.size.X, (ALTOPARLANTE[1] - 2 * GRIGLIA_MARGINE) / bb.size.Y
    )
    return scale(zampa, fattore, about=(0, 0, 0))


def appoggi_altoparlante_2d() -> Sketch:
    dx = ALTOPARLANTE[0] / 2 - GRIGLIA_APPOGGIO / 2 - 0.4
    dy = ALTOPARLANTE[1] / 2 - GRIGLIA_APPOGGIO / 2 - 0.4
    return Sketch() + [Pos(sx * dx, sy * dy) * Circle(GRIGLIA_APPOGGIO / 2) for sx in (-1, 1) for sy in (-1, 1)]


def alloggio_altoparlante() -> Part:
    """Recinto con due dentini: la scatoletta entra a scatto con il foro verso la griglia."""
    l, w, h = ALTOPARLANTE
    il, iw = l + 2 * ALTOPARLANTE_GIOCO, w + 2 * ALTOPARLANTE_GIOCO
    p = ALTOPARLANTE_PARETE
    d = ALTOPARLANTE_DENTE
    z0 = Z_RETRO_INTERNO - 0.01
    z_cima = Z_RETRO_INTERNO + h + 0.2
    recinto = prisma(RectangleRounded(il + 2 * p, iw + 2 * p, 1.0 + p), z0, z_cima + 0.8) - prisma(
        RectangleRounded(il, iw, 1.0), z0 - 1, z_cima + 2
    )
    for sy in (-1, 1):
        # sbalzo di soli 0,6 mm: si stampa senza supporti
        recinto += scatola(-l / 4, l / 4, *sorted((sy * iw / 2, sy * (iw / 2 - d))), z_cima, z_cima + 0.8)
    # passacavo sul lato corto verso la scheda
    recinto -= scatola(
        il / 2 - 1,
        il / 2 + p + 1,
        -ALTOPARLANTE_PASSACAVO / 2,
        ALTOPARLANTE_PASSACAVO / 2,
        Z_RETRO_INTERNO + 1.5,
        z_cima + 2,
    )
    return recinto


def interruttore_foro() -> Part:
    w, h = INTERRUTTORE_FORO
    y_est = ALTEZZA / 2
    return scatola(
        INTERRUTTORE_X - w / 2,
        INTERRUTTORE_X + w / 2,
        y_est - PARETE - 2,
        y_est + 1,
        INTERRUTTORE_Z - h / 2,
        INTERRUTTORE_Z + h / 2,
    )


def interruttore_tasca() -> Part:
    # parete assottigliata perché le alette a scatto agganciano pannelli sottili
    w, h = INTERRUTTORE_CORNICE
    y_int = ALTEZZA / 2 - INTERRUTTORE_PANNELLO
    return scatola(
        INTERRUTTORE_X - w / 2 - 0.5,
        INTERRUTTORE_X + w / 2 + 0.5,
        y_int - PARETE,
        y_int,
        INTERRUTTORE_Z - h / 2 - 0.5,
        INTERRUTTORE_Z + h / 2 + 0.5,
    )


def sede_usb() -> Part:
    x0, x1, y0, y1, _, _ = volume_usb_femmina()
    guida = Part()
    for ya, yb in ((y0 - USB_GIOCO - 1.4, y0 - USB_GIOCO), (y1 + USB_GIOCO, y1 + USB_GIOCO + 1.4)):
        guida += scatola(x0 - 1.2, x1 + 0.1, ya, yb, Z_RETRO_INTERNO - 0.1, USB_BOSS_CIMA)
    for x, y in viti_usb():
        guida += cilindro(x, y, 7.0, Z_RETRO_INTERNO - 0.1, USB_BOSS_CIMA)
        guida -= cilindro(x, y, FORO_PILOTA_M3, -21.5, USB_BOSS_CIMA + 0.1)
    battuta = scatola(x0 - 1.2, x0, y0 - 1.7, y1 + 1.7, Z_RETRO_INTERNO - 0.1, USB_PORTA_Z + USB_FEMMINA[2] / 2)
    tacca = USB_PASSACAVO[1] / 2 + 0.4
    battuta -= scatola(x0 - 2, x0 + 1, USB_PORTA_Y - tacca, USB_PORTA_Y + tacca, Z_RETRO_INTERNO - 1, Z_DIVISIONE + 1)
    return guida + battuta


def viti_usb() -> list[tuple[float, float]]:
    return list(USB_VITI)


def fermo_usb() -> Part:
    z0 = USB_PORTA_Z + USB_FEMMINA[2] / 2
    (xa, ya), (xb, yb) = viti_usb()
    angolo = math.degrees(math.atan2(yb - ya, xb - xa))
    profilo = Pos((xa + xb) / 2, (ya + yb) / 2) * SlotCenterToCenter(math.dist((xa, ya), (xb, yb)), 7.0, rotation=angolo)
    fermo = prisma(profilo, z0, z0 + USB_FERMO_SPESSORE)
    for x, y in viti_usb():
        fermo -= cilindro(x, y, VITE_M3_PASSANTE, z0 - 1, z0 + USB_FERMO_SPESSORE + 1)
    return fermo


def percorso_usb() -> Edge:
    """Giro a U del cavo morbido: esce dal maschio verso il bordo, passa sotto A,
    rientra sotto B e la scheda e arriva da dietro alla femmina."""
    r = USB_CAVO_DIAMETRO / 2
    xm, zm = volume_usb_passacavo_maschio()[1], USB_Z
    xf, yf, zf = volume_usb_passacavo_femmina()[0], USB_PORTA_Y, USB_PORTA_Z
    _, x_int, y_int, *_ = volume_interruttore()
    y_libero = y_int - r - 0.4  # sotto l'interruttore
    x_libero = x_int + 0.5
    r1 = USB_CURVA_RAGGIO

    def discesa_minima(x_s):
        u = (xm - x_libero) / (xm - x_s)
        return (2 * r1 - y_libero) / ((1 - math.cos(math.pi * u)) / 2)

    def punti(x_s, discesa):
        y_alto = 2 * r1 - discesa
        r2 = (y_alto - yf) / 2
        pp = [(xm + r1 * math.sin(a), r1 - r1 * math.cos(a)) for a in np.linspace(0, math.pi, 32)]
        for u in np.linspace(0, 1, 24)[1:]:
            pp.append((xm + (x_s - xm) * u, 2 * r1 - discesa * (1 - math.cos(math.pi * u)) / 2))
        yc = (y_alto + yf) / 2
        pp += [(x_s - r2 * math.sin(a), yc + r2 * math.cos(a)) for a in np.linspace(0, math.pi, 32)[1:]]
        pp += [(x, yf) for x in np.linspace(x_s, xf, max(4, round(xf - x_s) + 2))[1:]]
        pp = [q for k, q in enumerate(pp) if k == 0 or math.dist(pp[k - 1], q) > 0.05]
        s, out = 0.0, []
        for k, (x, y) in enumerate(pp):
            if k:
                s += math.dist(pp[k - 1], (x, y))
            t = min(s / USB_CAVO_DISCESA, 1)
            out.append((x, y, zm + (zf - zm) * t * t * (3 - 2 * t)))
        return out

    def spline(x_s, discesa):
        return Edge.make_spline(punti(x_s, discesa), tangents=((1, 0, 0), (1, 0, 0)))

    def risolvi(f, a, b):
        # f crescente in [a, b]: cerca f = 0, o l'estremo più vicino
        for _ in range(40):
            m = (a + b) / 2
            a, b = (m, b) if f(m) < 0 else (a, m)
        return (a + b) / 2

    # Il cavo è più lungo del giro minimo: allarga la curva verso sinistra.
    # È più corto: scende prima, stringendo il giro sotto la scheda.
    x_s = xf - 1
    d0 = discesa_minima(x_s)
    if spline(x_s, d0).length < USB_CAVO_LUNGHEZZA:
        x_s = risolvi(lambda x: USB_CAVO_LUNGHEZZA - spline(x, discesa_minima(x)).length, xf - 30, xf - 1)
        return spline(x_s, discesa_minima(x_s))
    d = risolvi(lambda d: USB_CAVO_LUNGHEZZA - spline(x_s, d).length, d0, 2 * r1 - yf - 8)
    return spline(x_s, d)


def raggio_minimo(e: Edge) -> float:
    # campioni a circa 1 mm: più fitti, il rumore dei tratti dritti sembra una piega
    pts = [np.array(tuple(e @ t)) for t in np.linspace(0, 1, max(3, round(e.length)))]
    raggi = []
    for a, b, c in zip(pts, pts[1:], pts[2:]):
        area = np.linalg.norm(np.cross(b - a, c - a)) / 2
        if area > 1e-4:
            raggi.append(np.linalg.norm(b - a) * np.linalg.norm(c - b) * np.linalg.norm(c - a) / (4 * area))
    return min(raggi)


def cavo_usb() -> Part:
    percorso = percorso_usb()
    sezione = Plane(origin=percorso @ 0, z_dir=percorso % 0) * Circle(USB_CAVO_DIAMETRO / 2)
    return sweep(sezione, percorso, is_frenet=True)


def viti_fermo_usb() -> Part:
    z = USB_PORTA_Z + USB_FEMMINA[2] / 2 + USB_FERMO_SPESSORE
    return Compound([cilindro(x, y, 3, z - USB_VITE, z) + cilindro(x, y, 5.6, z, z + 3) for x, y in viti_usb()])


def provino_usb() -> Part:
    x0 = volume_usb_passacavo_femmina()[0] - 3
    zona = scatola(
        x0,
        LARGHEZZA / 2 + 1,
        USB_PORTA_Y - 18,
        USB_PORTA_Y + 18,
        -PROFONDITA - 1,
        Z_DIVISIONE + LABBRO[1] + 0.1,
    )
    return guscio_posteriore() & zona


def zampa_2d(scala: float = 1.0) -> Sketch:
    """Impronta felina: cuscinetto a tre lobi e quattro dita ovali inclinate."""
    lati = [
        ((0, 0.9), (-1.0, 0.9), (-1.2, -0.6), (-2.3, -1.5)),
        ((-2.3, -1.5), (-3.6, -2.6), (-3.7, -3.7), (-2.7, -4.2)),
        ((-2.7, -4.2), (-1.8, -4.65), (-0.9, -3.85), (0, -3.85)),
        ((0, -3.85), (0.9, -3.85), (1.8, -4.65), (2.7, -4.2)),
        ((2.7, -4.2), (3.7, -3.7), (3.6, -2.6), (2.3, -1.5)),
        ((2.3, -1.5), (1.2, -0.6), (1.0, 0.9), (0, 0.9)),
    ]
    s = Sketch() + Face(Wire([Edge.make_bezier(*punti) for punti in lati]))
    for verso in (-1, 1):
        s += Pos(verso * 3.85, 1.35) * Ellipse(1.0, 1.5, rotation=-verso * 25)
        s += Pos(verso * 1.65, 3.75) * Ellipse(1.1, 1.65, rotation=-verso * 12)
    centro = s.bounding_box().center()
    return scale(Pos(-centro.X, -centro.Y) * s, scala, about=(0, 0, 0))


def cuore_2d(scala: float = 1.0) -> Sketch:
    s = Pos(-1.2 * scala, 0.6 * scala) * Circle(1.4 * scala) + Pos(1.2 * scala, 0.6 * scala) * Circle(1.4 * scala)
    # antiorario, altrimenti la punta si fonde al contrario
    s += Polygon((-2.5 * scala, 0.2 * scala), (0, -2.7 * scala), (2.5 * scala, 0.2 * scala), align=None)
    return s


def testo_gioco_2d(testo: str, altezza: float) -> Sketch:
    """Vettorizza i pixel e gli avanzamenti del font usato dal titolo del gioco."""
    from matplotlib.image import imread

    font = tomllib.loads(FONT_GIOCO.read_text(encoding="utf-8"))
    alpha = imread(FONT_GIOCO.parent / font["image"])[:, :, 3]
    glifi = {g["char"]: g for g in font["glyphs"]}
    pixel, penna = [], 0
    for c in testo:
        g = glifi[c]
        for y in range(font["cell_height"]):
            for x in range(g["w"]):
                if alpha[g["y"] + y, g["x"] + x] > 0:
                    pixel.append(sbox(penna + x, -y - 1, penna + x + 1, -y))
        penna += g["advance"]
    if not pixel:
        raise ValueError("La scritta del retro deve contenere almeno un pixel del font")
    sagoma = unary_union(pixel)
    x0, y0, x1, y1 = sagoma.bounds
    sagoma = affinity.translate(sagoma, -(x0 + x1) / 2, -(y0 + y1) / 2)
    scala = altezza / (y1 - y0)
    sagoma = affinity.scale(sagoma, scala, scala, origin=(0, 0))
    poligoni = [sagoma] if isinstance(sagoma, SPoly) else sagoma.geoms
    facce = []
    for p in poligoni:
        p = orient(p, sign=1.0)
        f = Polygon(*list(p.exterior.coords)[:-1], align=None)
        for foro in p.interiors:
            f -= Polygon(*reversed(list(foro.coords)[:-1]), align=None)
        facce.extend(f.faces())
    return Sketch() + facce


def segni_retro_2d() -> dict[str, Sketch]:
    """Cuore, scritta e zampa centrati come gruppo, ognuno con il suo colore."""
    if not TESTO_RETRO:
        return {}
    t = testo_gioco_2d(TESTO_RETRO, TESTO_DIMENSIONE)
    meta = t.bounding_box().size.X / 2
    segni = {
        "cuore": Pos(-meta - 3.2 - 2.5 * CUORE_SCALA, 0.3) * cuore_2d(CUORE_SCALA),
        "scritta": t,
        "zampa": Pos(meta + 3.0 + 3.4 * ZAMPA_SCALA, 0.0) * zampa_2d(ZAMPA_SCALA),
    }
    segni = {k: Rot(0, 0, TESTO_INCLINAZIONE) * v for k, v in segni.items()}
    centro = Compound(list(segni.values())).bounding_box().center()
    posa = Pos(TESTO_CENTRO[0] - centro.X, TESTO_CENTRO[1] - centro.Y)
    # Visti da dietro l'asse x è rovesciato.
    return {k: mirror(posa * v, Plane.YZ) for k, v in segni.items()}


def scritta_retro_2d() -> Sketch | None:
    segni = list(segni_retro_2d().values())
    if not segni:
        return None
    tutto = segni[0]
    for s_ in segni[1:]:
        tutto += s_
    return tutto


def segno_retro(sk: Sketch, gioco: float = 0.0) -> Part:
    if gioco:
        sk = offset(sk, -gioco)
    return Pos(0, 0, -PROFONDITA) * extrude(sk, TESTO_PROFONDITA)


def testo_retro() -> Part | None:
    sk = scritta_retro_2d()
    if sk is None:
        return None
    return Pos(0, 0, -PROFONDITA - 0.01) * extrude(sk, TESTO_PROFONDITA + 0.01)


def guscio_posteriore() -> Part:
    g = guscio_esterno(-PROFONDITA, Z_DIVISIONE, smusso_retro=SMUSSO_RETRO) - cavita(Z_RETRO_INTERNO, Z_DIVISIONE + 1)

    l, h = LABBRO
    corpo = Sketch() + contorno_corpo()
    dentro = prisma(offset(corpo, -PARETE - GIOCO - l), Z_DIVISIONE - 4, Z_DIVISIONE + h + 1)
    # sotto il piano di divisione il labbro è fuso con la parete, sopra resta staccato di GIOCO
    sporgenza = GIOCO + l + 0.05
    labbro = prisma(offset(corpo, -PARETE + 0.05), Z_DIVISIONE - 3 - sporgenza, Z_DIVISIONE) + prisma(
        offset(corpo, -PARETE - GIOCO), Z_DIVISIONE - 0.01, Z_DIVISIONE + h
    )
    # sotto, la sporgenza scende a 45° verso la parete: stampato a testa in giù sarebbe un gradino nel vuoto
    scivolo = extrude(
        Pos(0, 0, Z_DIVISIONE - 3) * offset(corpo, -PARETE - GIOCO - l), sporgenza + 0.5, (0, 0, -1), taper=-45
    )
    labbro -= dentro + scivolo
    for x, y in COLONNINE:
        labbro -= cilindro(x, y, COLONNINA_RETRO + 1.0, Z_DIVISIONE - 1, Z_DIVISIONE + h + 1)
    g += labbro

    for x, y in COLONNINE:
        g += cilindro(x, y, COLONNINA_RETRO, Z_RETRO_INTERNO - 0.01, Z_DIVISIONE)

    # quattro squadrette agli angoli della batteria
    bx, by = BATTERIA_CENTRO
    w = BATTERIA[0] / 2 + BATTERIA_GIOCO
    hh = BATTERIA[1] / 2 + BATTERIA_GIOCO
    z0, z1 = Z_RETRO_INTERNO - 0.01, Z_RETRO_INTERNO + BATTERIA_NERVATURE
    for sx in (-1, 1):
        for sy in (-1, 1):
            cx, cy = bx + sx * w, by + sy * hh
            g += scatola(*sorted((cx, cx + sx * 1.2)), *sorted((cy - sy * 8, cy + sy * 1.2)), z0, z1)
            g += scatola(*sorted((cx - sx * 8, cx + sx * 1.2)), *sorted((cy, cy + sy * 1.2)), z0, z1)

    ax, ay = ALTOPARLANTE_CENTRO
    g += Pos(ax, ay) * alloggio_altoparlante()

    g += sede_usb()

    for x, y in COLONNINE:
        g -= cilindro(x, y, VITE_M3_PASSANTE, -PROFONDITA - 1, Z_DIVISIONE + 1)
        g -= cilindro(x, y, TESTA_M3[0], -PROFONDITA - 1, -PROFONDITA + TESTA_M3[1])
        # Sopra lo svaso, fessura e poi quadrato: ogni strato è un ponte appoggiato su due lati.
        # Un anello piatto attorno al foro avrebbe il bordo interno sospeso, che Bambu rifiuta.
        z = -PROFONDITA + TESTA_M3[1]
        mezzo = VITE_M3_PASSANTE / 2
        fessura = scatola(x - TESTA_M3[0] / 2, x + TESTA_M3[0] / 2, y - mezzo, y + mezzo, z - 0.01, z + STRATO_PONTE)
        g -= fessura & cilindro(x, y, TESTA_M3[0], z - 0.02, z + STRATO_PONTE + 0.01)
        g -= scatola(x - mezzo, x + mezzo, y - mezzo, y + mezzo, z - 0.01, z + 2 * STRATO_PONTE)
    g -= Pos(ax, ay) * prisma(griglia_2d(), -PROFONDITA - 1, Z_RETRO_INTERNO + 0.01)
    # Una camera interna collega l'intera faccia dello speaker alle cinque aperture.
    camera = RectangleRounded(ALTOPARLANTE[0], ALTOPARLANTE[1], 0.8)
    g -= Pos(ax, ay) * prisma(camera, Z_RETRO_INTERNO - GRIGLIA_CAMERA, Z_RETRO_INTERNO + 0.01)
    g += Pos(ax, ay) * prisma(appoggi_altoparlante_2d(), Z_RETRO_INTERNO - GRIGLIA_CAMERA - 0.01, Z_RETRO_INTERNO)
    for x, y in PULSANTI_RETRO.values():
        g -= cilindro(x, y, FORO_PULSANTI, -PROFONDITA - 1, Z_RETRO_INTERNO + 1)
    g -= interruttore_tasca()
    g -= interruttore_foro()
    g -= usb_apertura()
    t = testo_retro()
    if t is not None:
        g -= t
    return g


def _profilo_supporto() -> tuple[Sketch, float]:
    a = math.radians(SUPPORTO_ANGOLO)
    d = (math.cos(a), math.sin(a))  # lungo la console, dal basso verso l'alto
    n = (-math.sin(a), math.cos(a))  # dal retro verso lo schermo
    t = SUPPORTO_SPESSORE
    D = PROFONDITA + SUPPORTO_GIOCO

    def p(s, q):
        return (s * d[0] + q * n[0], s * d[1] + q * n[1])

    schienale = [p(0, 0), p(SUPPORTO_SCHIENALE, 0), p(SUPPORTO_SCHIENALE, -t), p(-t, -t)]
    fondo = [p(-t, -t), p(-t, D + t), p(0, D + t), p(0, -t)]
    labbro = [p(-t, D), p(SUPPORTO_LABBRO, D), p(SUPPORTO_LABBRO, D + t), p(-t, D + t)]
    vertici = schienale + fondo + labbro
    v_min = min(v[1] for v in vertici)
    terra = [(u, v_min) for u, _ in vertici]

    pieno = MultiPoint(vertici + terra).convex_hull
    console = SPoly([p(0, 0), p(ALTEZZA, 0), p(ALTEZZA, D), p(0, D)])
    pieno = pieno.difference(console)
    # alleggerimento sotto lo schienale
    vuoto = SPoly(
        [
            p(t + 6, -t - 3),
            p(SUPPORTO_SCHIENALE - 8, -t - 3),
            (p(SUPPORTO_SCHIENALE - 8, -t - 3)[0], v_min + t + 1),
            (p(t + 6, -t - 3)[0] + 4, v_min + t + 1),
        ]
    )
    if vuoto.is_valid and vuoto.area > 50:
        pieno = pieno.difference(vuoto.buffer(-1).buffer(1))
    pieno = pieno.buffer(0.6, join_style=1).buffer(-0.6, join_style=1)
    coords = list(pieno.exterior.coords)[:-1]
    sk = Sketch() + Polygon(*[(u, v - v_min) for u, v in coords], align=None)
    for hole in pieno.interiors:
        sk -= Polygon(*[(u, v - v_min) for u, v in list(hole.coords)[:-1]], align=None)
    return sk, v_min


def supporto() -> Part:
    sk, _ = _profilo_supporto()
    # profilo nel piano YZ (u = Y verso il retro, v = Z), estruso lungo X
    pezzo = extrude(Plane.YZ * sk, SUPPORTO_LARGHEZZA)
    return Pos(-pezzo.bounding_box().center().X, 0, 0) * pezzo


def posa_su_supporto() -> Location:
    """Porta la console dalle coordinate di progetto alla posizione sul supporto."""
    _, v_min = _profilo_supporto()
    return Pos(0, 0, -v_min) * Rot(SUPPORTO_ANGOLO, 0, 0) * Pos(0, ALTEZZA / 2, PROFONDITA)


def provino() -> Part:
    p = Box(96, 26, SPESSORE_FRONTALE, align=(Align.CENTER, Align.CENTER, Align.MIN))
    p -= Pos(-34, 0, SPESSORE_FRONTALE) * foro_mx(0, 0)
    for i, d in enumerate((2.5, 2.7, 2.9)):
        x = -12 + i * 9
        p += Pos(x, 0, 0) * Cylinder(COLONNINA / 2, 8, align=(Align.CENTER, Align.CENTER, Align.MIN))
        p -= Pos(x, 0, 8 - PILOTA_COLONNINA) * Cylinder(
            d / 2, PILOTA_COLONNINA + 1, align=(Align.CENTER, Align.CENTER, Align.MIN)
        )
        # tacche sul lato per riconoscere i tre fori: 1, 2, 3
        for k in range(i + 1):
            p -= Pos(x - 2 + k * 2, -COLONNINA / 2, 7.5) * Box(0.8, 1.2, 1.2)
    for i, (w, h) in enumerate((INTERRUTTORE_FORO, (13.4, 9.4))):
        x = 24 + i * 17
        p -= Pos(x, 0, INTERRUTTORE_PANNELLO) * Box(w + 3, h + 3, 5, align=(Align.CENTER, Align.CENTER, Align.MIN))
        p -= Pos(x, 0, -1) * Box(w, h, 10, align=(Align.CENTER, Align.CENTER, Align.MIN))
    return p


@dataclass
class Esito:
    nome: str
    ok: bool
    dettaglio: str = ""


def _vol(a: Part, b: Part) -> float:
    try:
        r = a & b
        return sum(s.volume for s in r.solids()) if r else 0.0
    except Exception:  # noqa: BLE001 - un'intersezione che OCCT non sa calcolare non deve fermare gli altri controlli
        return float("nan")


def _urta(a: Part, b: Part) -> bool:
    v = _vol(a, b)
    return not math.isfinite(v) or v > 0.01


def _sovrapposte(b1, b2, margine=0.0) -> bool:
    return all(b1[2 * i] < b2[2 * i + 1] + margine and b2[2 * i] < b1[2 * i + 1] + margine for i in range(3))


def volumi_tasti() -> dict[str, tuple]:
    v = {}
    for nome, (x, y) in TASTI.items():
        m = MX_CORPO / 2
        v[f"{nome} corpo"] = (x - m, x + m, y - m, y + m, -MX_CORPO_PROFONDITA, -MX_PLACCA)
        # perno centrale, piedini (verso +Y) e saldature
        v[f"{nome} piedini"] = (x - 4.6, x + 3.3, y - 2.2, y + 5.9, -MX_CAVI_PROFONDITA, -MX_CORPO_PROFONDITA)
    return v


def volumi_scheda() -> dict[str, tuple]:
    v = {
        "PCB": (SCHEDA_X0, SCHEDA_X1, SCHEDA_Y0, -SCHEDA_Y0, Z_PCB - SCHEDA_PCB, Z_PCB),
        "LCD e touch": (
            SCHEDA_X0 + LCD_DAL_BORDO,
            SCHEDA_X0 + LCD_DAL_BORDO + LCD[0],
            -LCD[1] / 2,
            LCD[1] / 2,
            Z_PCB,
            Z_TOUCH,
        ),
    }
    for k, b in {**COMPONENTI, **SPINE}.items():
        v[k] = da_scheda(b)
    return v


def volume_usb_maschio() -> tuple:
    l, w, h = USB_MASCHIO
    return (
        SCHEDA_X1 + 0.4,
        SCHEDA_X1 + 0.4 + l,
        -w / 2,
        w / 2,
        USB_Z - h / 2,
        USB_Z + h / 2,
    )


def volume_usb_femmina() -> tuple:
    l, w, h = USB_FEMMINA
    x1 = LARGHEZZA / 2 - USB_PORTA_DAL_BORDO
    return (x1 - l, x1, USB_PORTA_Y - w / 2, USB_PORTA_Y + w / 2, USB_PORTA_Z - h / 2, USB_PORTA_Z + h / 2)


def volume_usb_passacavo_femmina() -> tuple:
    l, d = USB_PASSACAVO
    x1 = volume_usb_femmina()[0]
    return (x1 - l, x1, USB_PORTA_Y - d / 2, USB_PORTA_Y + d / 2, USB_PORTA_Z - d / 2, USB_PORTA_Z + d / 2)


def volume_usb_passacavo_maschio() -> tuple:
    l, d = USB_PASSACAVO
    x0 = volume_usb_maschio()[1]
    return (x0, x0 + l, -d / 2, d / 2, USB_Z - d / 2, USB_Z + d / 2)


def volume_batteria() -> tuple:
    bx, by = BATTERIA_CENTRO
    return (
        bx - BATTERIA[0] / 2,
        bx + BATTERIA[0] / 2,
        by - BATTERIA[1] / 2,
        by + BATTERIA[1] / 2,
        Z_RETRO_INTERNO,
        Z_RETRO_INTERNO + BATTERIA[2],
    )


def volume_interruttore() -> tuple:
    w, h = INTERRUTTORE_FORO
    y_int = ALTEZZA / 2 - INTERRUTTORE_PANNELLO
    return (
        INTERRUTTORE_X - w / 2,
        INTERRUTTORE_X + w / 2,
        y_int - INTERRUTTORE_CORPO_PROFONDITA,
        y_int,
        INTERRUTTORE_Z - h / 2,
        INTERRUTTORE_Z + h / 2,
    )


def volume_altoparlante() -> tuple:
    ax, ay = ALTOPARLANTE_CENTRO
    l, w, h = ALTOPARLANTE
    m = ALTOPARLANTE_GIOCO + ALTOPARLANTE_PARETE
    return (ax - l / 2 - m, ax + l / 2 + m, ay - w / 2 - m, ay + w / 2 + m, Z_RETRO_INTERNO, Z_RETRO_INTERNO + h + 1.0)


def volumi_colonnine() -> dict[str, tuple]:
    r = COLONNINA_RETRO / 2
    v = {
        f"colonnina {i + 1}": (x - r, x + r, y - r, y + r, Z_RETRO_INTERNO, -SPESSORE_FRONTALE)
        for i, (x, y) in enumerate(COLONNINE)
    }
    t = TORRETTA_SCHEDA / 2
    for i, (x, y) in enumerate(FORI_SCHEDA):
        v[f"torretta scheda {i + 1}"] = (x - t, x + t, y - t, y + t, Z_PCB, -SPESSORE_FRONTALE)
    return v


def controlla(parti: dict[str, Part], scheda_step: Part | None = None) -> list[Esito]:
    esiti: list[Esito] = []
    vt, vs, vc = volumi_tasti(), volumi_scheda(), volumi_colonnine()

    def poly_multi(sk: Sketch):
        pezzi = []
        for f in sk.faces():
            ext = [(v.X, v.Y) for v in f.outer_wire().positions([i / 300 for i in range(300)])]
            fori = [[(v.X, v.Y) for v in w.positions([i / 200 for i in range(200)])] for w in f.inner_wires()]
            pezzi.append(SPoly(ext, fori).buffer(0))
        return unary_union(pezzi)

    def poly(sk: Sketch) -> SPoly:
        pts = [(v.X, v.Y) for v in sk.faces()[0].outer_wire().positions([i / 400 for i in range(400)])]
        return SPoly(pts)

    interno = poly(interno_2d())

    sch = sbox(SCHEDA_X0, SCHEDA_Y0, SCHEDA_X1, -SCHEDA_Y0)
    gap = interno.exterior.distance(sch) if interno.contains(sch) else -1
    esiti.append(Esito("Scheda dentro la cavità", gap >= 0.5, f"distanza minima dalle pareti {gap:.1f} mm"))
    spine = [sbox(*[b[0], b[2], b[1], b[3]]) for k, b in vs.items() if k.startswith("spina")]
    ok = all(interno.contains(s) for s in spine)
    esiti.append(Esito("Spine JST e fili dentro la cavità", ok, "7 mm oltre il bordo della scheda"))
    dentro_labbro = interno.buffer(-(GIOCO + LABBRO[0]))
    ok = all(dentro_labbro.contains(s) for s in spine)
    esiti.append(Esito("Spine JST lontane dal labbro di centraggio", ok))

    fw = TOUCH_VISIBILE[0] + 2 * FINESTRA_MARGINE
    fh = TOUCH_VISIBILE[1] + 2 * FINESTRA_MARGINE
    t0 = SCHEDA_X0 + TOUCH_ESTERNO_DAL_BORDO
    sovr = min(-fw / 2 - t0, t0 + TOUCH_ESTERNO[0] - fw / 2, (TOUCH_ESTERNO[1] - fh) / 2)
    esiti.append(
        Esito(
            "Finestra >= area visibile del touch",
            fw >= TOUCH_VISIBILE[0] and fh >= TOUCH_VISIBILE[1],
            f"finestra {fw:.2f} x {fh:.2f}, visibile {TOUCH_VISIBILE[0]} x {TOUCH_VISIBILE[1]}",
        )
    )
    esiti.append(Esito("Cornice copre i bordi del touch", sovr >= 0.8, f"sovrapposizione minima {sovr:.2f} mm"))

    nomi = list(TASTI)
    peggiore = 99.0
    for i in range(len(nomi)):
        for j in range(i + 1, len(nomi)):
            (x1, y1), (x2, y2) = TASTI[nomi[i]], TASTI[nomi[j]]
            peggiore = min(peggiore, max(abs(x1 - x2), abs(y1 - y2)) - KEYCAP)
    esiti.append(
        Esito(
            "Keycap 18 mm senza collisioni",
            peggiore >= 1.0,
            f"spazio minimo tra keycap {peggiore:.2f} mm (diagonali comprese)",
        )
    )
    caps_ok = all(
        interno.buffer(PARETE).contains(sbox(x - KEYCAP / 2, y - KEYCAP / 2, x + KEYCAP / 2, y + KEYCAP / 2))
        for x, y in TASTI.values()
    )
    corpi_ok = all(interno.contains(sbox(b[0], b[2], b[1], b[3])) for k, b in vt.items() if k.endswith("corpo"))
    esiti.append(Esito("Switch e keycap dentro il contorno", caps_ok and corpi_ok))

    def urti(gruppo_a: dict, gruppo_b: dict, margine=0.3, salta=lambda a, b: False):
        out = []
        for ka, ba in gruppo_a.items():
            for kb, bb in gruppo_b.items():
                if ka != kb and not salta(ka, kb) and _sovrapposte(ba, bb, margine):
                    out.append(f"{ka} / {kb}")
        return out

    ext = {
        "batteria": volume_batteria(),
        "interruttore": volume_interruttore(),
        "altoparlante": volume_altoparlante(),
        "USB maschio": volume_usb_maschio(),
        "USB femmina": volume_usb_femmina(),
        "USB femmina passacavo": volume_usb_passacavo_femmina(),
        "USB maschio passacavo": volume_usb_passacavo_maschio(),
    }
    stesso_terminale = lambda a, b: a.split()[:2] == b.split()[:2]
    stesso_tasto = lambda a, b: a.split()[0] == b.split()[0]
    u = urti(vt, vt, 0.3, stesso_tasto)
    esiti.append(Esito("Switch tra loro", not u, ", ".join(u)))
    u = urti(vt, vs)
    esiti.append(Esito("Switch / scheda e connettori", not u, ", ".join(u)))
    u = urti(vt, vc) + urti(vt, ext)
    esiti.append(Esito("Switch / colonnine, batteria, altoparlante, prolunga USB", not u, ", ".join(u)))
    u = urti(vc, {k: b for k, b in vs.items() if k != "PCB"})
    esiti.append(Esito("Colonnine / scheda, connettori e spine", not u, ", ".join(u)))
    u = urti(ext, vc) + urti(ext, ext, salta=stesso_terminale)
    esiti.append(Esito("Batteria, interruttore, altoparlante, prolunga USB tra loro e colonnine", not u, ", ".join(u)))
    u = urti({k: b for k, b in ext.items() if k.startswith("USB ")}, {k: b for k, b in vs.items() if k != "USB-C"})
    esiti.append(Esito("Terminali della prolunga liberi dalla scheda (ingombri ipotizzati)", not u, ", ".join(u)))

    ostacoli = {**vt, **vs, **vc, **ext}
    gusci = Compound([parti[n] for n in ("frontale", "posteriore")])
    terminali = [n for n in ext if n.startswith("USB ") and _urta(scatola(*ext[n]), gusci)]
    esiti.append(Esito("Terminali USB senza compenetrazioni nei gusci", not terminali, ", ".join(terminali)))
    percorso = percorso_usb()
    lunghezza, raggio = percorso.length, raggio_minimo(percorso)
    esiti.append(
        Esito(
            f"Cavo USB: {lunghezza:.0f} mm di percorso per {USB_CAVO_LUNGHEZZA:.0f} mm di cavo",
            abs(lunghezza - USB_CAVO_LUNGHEZZA) <= 2,
            f"raggio minimo {raggio:.1f} mm",
        )
    )
    cavo = cavo_usb()
    solidi_cavo = {
        "gusci": gusci,
        "viti fermo USB": viti_fermo_usb(),
        **({"fermo USB": parti["fermo_usb"]} if "fermo_usb" in parti else {}),
    }
    ostacoli_cavo = {k: b for k, b in ostacoli.items() if "passacavo" not in k}
    cavo_urti = [n for n, b in ostacoli_cavo.items() if _urta(cavo, scatola(*b))]
    cavo_urti += [n for n, solido in solidi_cavo.items() if _urta(cavo, solido)]
    esiti.append(
        Esito(
            f"Cavo USB libero (diametro di progetto {USB_CAVO_DIAMETRO:.1f} mm)",
            cavo.is_valid and not cavo_urti,
            ", ".join(cavo_urti),
        )
    )
    if "fermo_usb" in parti:
        fermo = parti["fermo_usb"]
        contatti = [n for n, b in ostacoli.items() if _urta(fermo, scatola(*b))]
        if _urta(fermo, gusci):
            contatti.append("gusci")
        esiti.append(Esito("Fermo USB libero da componenti e gusci", not contatti, ", ".join(contatti)))
        viti = viti_fermo_usb()
        urti_viti = [n for n, b in ostacoli.items() if _urta(viti, scatola(*b))]
        if _urta(viti, parti["frontale"]):
            urti_viti.append("frontale")
        esiti.append(
            Esito("Viti M3 x 8 del fermo USB libere da componenti e frontale", not urti_viti, ", ".join(urti_viti))
        )

    sk = scritta_retro_2d()
    if sk is not None:
        ostacoli = [Pos(x, y) * Circle(TESTA_M3[0] / 2 + 1.0) for x, y in COLONNINE]
        ostacoli += [Pos(x, y) * Circle(FORO_PULSANTI / 2 + 1.0) for x, y in PULSANTI_RETRO.values()]
        ax, ay = ALTOPARLANTE_CENTRO
        b = volume_altoparlante()
        ostacoli.append(Pos(ax, ay) * Rectangle(b[1] - b[0] + 2, b[3] - b[2] + 2))
        urto = sum((sk & o).area for o in ostacoli)
        fuori = (sk - offset(contorno(), -SMUSSO_RETRO - 1.0)).area
        esiti.append(
            Esito(
                "Scritta sul retro libera da viti, fori RESET/BOOT, griglia e smusso",
                urto < 0.01 and fuori < 0.01,
                f"area in conflitto {urto + fuori:.2f} mm²",
            )
        )

    cont = poly(contorno())
    pareti_orecchie = min(cont.exterior.distance(poly(sk)) for sk in interni_orecchie())
    esiti.append(
        Esito(
            "Orecchie piene, incavo interno lontano dal bordo",
            pareti_orecchie >= 1.5 and ORECCHIE_BASE >= 3.0,
            f"parete attorno all'incavo {pareti_orecchie:.2f} mm, orecchie piene alla base ({ORECCHIE_BASE:.0f} mm di larghezza, {PROFONDITA} mm di spessore)",
        )
    )

    # segni sul retro: tratti e creste stampabili con ugello da 0,4
    segni = segni_retro_2d()
    if segni:
        righe, ok = [], True
        for k, sk in segni.items():
            p = poly_multi(sk)
            tratti = p.buffer(-0.4).buffer(0.4).area / p.area
            creste = p.area / p.buffer(0.4).buffer(-0.4).area
            ok &= tratti >= 0.85 and creste >= 0.85
            righe.append(f"{k} {tratti:.0%}/{creste:.0%}")
        esiti.append(
            Esito(
                "Cuore, scritta e zampa: tratti e spazi >= 0,8 mm",
                ok,
                "area che resta con tratti/spazi da 0,8: " + ", ".join(righe),
            )
        )
        dist = min(
            poly_multi(a).distance(poly_multi(b))
            for i, a in enumerate(segni.values())
            for b in list(segni.values())[i + 1 :]
        )
        esiti.append(
            Esito("Cuore, scritta e zampa separati (inserti distinti)", dist >= 0.8, f"distanza minima {dist:.2f} mm")
        )

    griglia = griglia_2d()
    aperture = [poly_multi(Sketch() + f) for f in griglia.faces()]
    spazio = min(a.distance(b) for i, a in enumerate(aperture) for b in aperture[i + 1 :])
    vano = sbox(-ALTOPARLANTE[0] / 2, -ALTOPARLANTE[1] / 2, ALTOPARLANTE[0] / 2, ALTOPARLANTE[1] / 2)
    dentro = all(vano.contains(a) and vano.boundary.distance(a) >= GRIGLIA_MARGINE - 0.01 for a in aperture)
    area_minima = 0.18 * ALTOPARLANTE[0] * ALTOPARLANTE[1]
    esiti.append(
        Esito(
            "Griglia felina: cinque aperture separate dentro il vano speaker",
            len(aperture) == 5 and dentro and spazio >= 0.8 and griglia.area >= area_minima,
            f"apertura {griglia.area:.1f} mm², ponti minimi {spazio:.2f} mm",
        )
    )
    pelle = SPESSORE_RETRO - GRIGLIA_CAMERA
    appoggi = appoggi_altoparlante_2d()
    liberi = (appoggi & griglia).area < 0.01 and vano.contains(poly_multi(appoggi))
    esiti.append(
        Esito(
            "Camera acustica con quattro appoggi mantiene lo speaker alla quota prevista",
            0 < GRIGLIA_CAMERA and pelle >= 1.2 and len(appoggi.faces()) == 4 and liberi,
            f"camera {GRIGLIA_CAMERA:.1f} mm, parete residua {pelle:.1f} mm, appoggi Ø {GRIGLIA_APPOGGIO:.1f} mm",
        )
    )

    punta = Z_PCB - SCHEDA_PCB + VITE_SCHEDA
    fondo = Z_PCB + PILOTA_SCHEDA
    filetto = punta - Z_PCB
    ok = filetto >= 4.0 and punta <= fondo - 0.5 and -fondo >= 1.0
    esiti.append(
        Esito(
            "Viti scheda M3 x 6 nelle torrette",
            ok,
            f"filetto {filetto:.2f} mm, margine sul fondo {fondo - punta:.2f}, pelle frontale {-fondo:.2f}",
        )
    )
    punta = -PROFONDITA + TESTA_M3[1] + VITE_CHIUSURA
    fondo = Z_DIVISIONE + PILOTA_COLONNINA
    filetto = punta - Z_DIVISIONE
    ok = filetto >= 4.5 and punta <= fondo - 0.5 and -fondo >= 2.0
    esiti.append(
        Esito(
            "Viti di chiusura M3 x 12 nelle colonnine",
            ok,
            f"filetto {filetto:.2f} mm, margine sul fondo {fondo - punta:.2f}, pelle frontale {-fondo:.2f}",
        )
    )
    pareti = {
        "torretta scheda": (TORRETTA_SCHEDA - FORO_PILOTA_M3) / 2,
        "colonnina frontale": (COLONNINA - FORO_PILOTA_M3) / 2,
        "svaso colonnina retro": (COLONNINA_RETRO - TESTA_M3[0]) / 2,
    }
    ok = (
        min(TORRETTA_SCHEDA, COLONNINA) >= 7.0
        and pareti["torretta scheda"] >= 2.0
        and pareti["colonnina frontale"] >= 2.0
        and pareti["svaso colonnina retro"] >= 1.2
    )
    esiti.append(
        Esito(
            "Pareti attorno ai fori pilota (Ø esterno >= 7 mm)",
            ok,
            ", ".join(f"{k} {v:.2f} mm" for k, v in pareti.items()),
        )
    )

    batt_su = volume_batteria()[5]
    sotto = [
        b
        for k, b in vs.items()
        if k not in ("LCD e touch",) and _sovrapposte(volume_batteria()[:4] + (-99, 99), b[:4] + (-99, 99))
    ]
    spazio = min(b[4] for b in sotto) - batt_su
    esiti.append(Esito("Batteria sotto la scheda", spazio >= 0.5, f"aria tra batteria e componenti {spazio:.2f} mm"))

    # torrette e componenti sul fronte del PCB (solo con lo STEP)
    if scheda_step is not None:
        tor = Compound([cilindro(x, y, TORRETTA_SCHEDA, Z_PCB + 0.05, -SPESSORE_FRONTALE) for x, y in FORI_SCHEDA])
        teste = Compound(
            [cilindro(x, y, 5.6, Z_PCB - SCHEDA_PCB - 3.0, Z_PCB - SCHEDA_PCB - 0.05) for x, y in FORI_SCHEDA]
        )
        vt_solidi = Compound([scatola(*b) for b in vt.values()])
        guscio = parti["frontale"] + parti["posteriore"]
        risultati = {"torrette": 0.0, "teste viti": 0.0, "switch": 0.0, "gusci": 0.0}
        for s in scheda_step.solids():
            bb = s.bounding_box()
            for chiave, altro in (("torrette", tor), ("teste viti", teste), ("switch", vt_solidi), ("gusci", guscio)):
                ob = altro.bounding_box()
                if (
                    bb.min.X < ob.max.X
                    and ob.min.X < bb.max.X
                    and bb.min.Y < ob.max.Y
                    and ob.min.Y < bb.max.Y
                    and bb.min.Z < ob.max.Z
                    and ob.min.Z < bb.max.Z
                ):
                    risultati[chiave] += _vol(s, altro)
        for k, v in risultati.items():
            dettaglio = f"volume in comune {v:.3f} mm³" if math.isfinite(v) else "intersezione non calcolabile"
            esiti.append(Esito(f"STEP scheda / {k}", math.isfinite(v) and v < 0.05, dettaglio))

    if "supporto" in parti:
        sup = parti["supporto"]
        console = posa_su_supporto() * guscio_esterno(-PROFONDITA, 0, SMUSSO_FRONTE, SMUSSO_RETRO)
        v = _vol(sup, console)
        esiti.append(
            Esito("Console appoggiata sul supporto senza compenetrazioni", v < 1.0, f"volume in comune {v:.2f} mm³")
        )
        sx = sup.bounding_box()
        ax = volume_altoparlante()[1]
        libero = sx.max.X < LARGHEZZA / 2 - 20 and sx.min.X > ax
        esiti.append(
            Esito(
                "Supporto lascia liberi USB-C (lato destro) e griglia altoparlante",
                libero,
                f"supporto da x {sx.min.X:.0f} a {sx.max.X:.0f}",
            )
        )

    for nome, parte in parti.items():
        esiti.append(
            Esito(
                f"{nome}: solido valido", parte.is_valid and len(parte.solids()) >= 1, f"{len(parte.solids())} solidi"
            )
        )
    return esiti


def impronta(parte: Part) -> SPoly:
    """Inviluppo convesso della pianta: vertici più punti lungo i lati curvi."""
    pts = [(v.X, v.Y) for v in parte.vertices()]
    for e in parte.edges():
        pts += [(p.X, p.Y) for p in e.positions([i / 12 for i in range(13)])]
    # Da array numpy shapely crea i punti in blocco, invece di un oggetto Point alla volta.
    return MultiPoint(np.array(pts)).convex_hull


def ingombro_su_piatto(hull: SPoly, lato: float) -> tuple[bool, str]:
    utile = lato - 2 * MARGINE_PIATTO
    migliore = None
    for a in range(0, 90, 1):
        r = affinity.rotate(hull, a, origin="centroid")
        x0, y0, x1, y1 = r.bounds
        w, h = x1 - x0, y1 - y0
        if migliore is None or max(w, h) < migliore[1]:
            migliore = (a, max(w, h), w, h)
        if w <= utile and h <= utile:
            return True, f"{w:.0f} x {h:.0f} mm" + (f" ruotato di {a}°" if a else "")
    return False, f"serve almeno {migliore[1] + 2 * MARGINE_PIATTO:.0f} mm"


# Parti che si stampano nello stesso sistema di riferimento di un'altra.
# Quelle "a registro" devono anche condividere l'origine, per essere caricate
# insieme come un unico oggetto multicolore.
RIFERIMENTO = {
    "frontale_orecchie": "frontale",
    "orecchie_interno": "frontale",
    "posteriore_cuore": "posteriore",
    "posteriore_scritta": "posteriore",
    "posteriore_zampa": "posteriore",
    "incastro_cuore": "posteriore",
    "incastro_zampa": "posteriore",
    "tasti_legende": "tasti",
}
A_REGISTRO = {"frontale_orecchie", "posteriore_cuore", "posteriore_scritta", "posteriore_zampa", "tasti_legende"}
MULTICOLORE = {
    "frontale_multicolore": ["frontale", "frontale_orecchie"],
    "posteriore_multicolore": ["posteriore", "posteriore_cuore", "posteriore_scritta", "posteriore_zampa"],
    "tasti_multicolore": ["tasti", "tasti_legende"],
}


def per_stampa(nome: str, p: Part) -> Part:
    nome = RIFERIMENTO.get(nome, nome)
    if nome == "frontale":
        return Rot(180, 0, 0) * p  # faccia frontale sul piatto
    if nome == "posteriore":
        return Pos(0, 0, PROFONDITA) * p
    return p


def costruisci() -> dict[str, Part]:
    return {
        "frontale": guscio_frontale(),
        "posteriore": guscio_posteriore(),
        "supporto": supporto(),
        "provino": provino(),
        "fermo_usb": fermo_usb(),
        "provino_usb": provino_usb(),
        **parti_tasti(),
        **parti_colori(),
    }


def parti_colori() -> dict[str, Part]:
    parti = {
        "frontale_orecchie": Compound([prisma(sk, -ORECCHIE_INTERNO[2], 0) for sk in interni_orecchie()]),
        "orecchie_interno": Compound(
            [prisma(sk, -ORECCHIE_INTERNO[2], 0) for sk in interni_orecchie(ORECCHIE_INTERNO_GIOCO)]
        ),
    }
    segni = segni_retro_2d()
    for k, sk in segni.items():
        parti[f"posteriore_{k}"] = segno_retro(sk)
    for k in ("cuore", "zampa"):
        if k in segni:
            parti[f"incastro_{k}"] = segno_retro(segni[k], INCASTRO_GIOCO)
    return parti


def centratura(parti: dict[str, Part], nome: str) -> Location:
    base = RIFERIMENTO[nome] if nome in A_REGISTRO else nome
    bb = per_stampa(base, parti[base]).bounding_box()
    return Pos(-bb.center().X, -bb.center().Y, -bb.min.Z)


def parti_tasti() -> dict[str, Part]:
    import tasti  # importa case: dentro la funzione per evitare il ciclo

    piatto, legende = tasti.piatto()
    return {"tasti": piatto, "tasti_legende": legende, "provino_tasti": tasti.provino_tasti()}


def scrivi_3mf(percorso: Path, parti: dict[str, Part]) -> None:
    """Un oggetto per parte, anche se fatto di più pezzi (lettere, dita della zampa):
    lo slicer mostra così una riga per colore. Mesher ne creerebbe uno per solido.
    Le parti sono componenti di un unico oggetto: caricate come oggetti separati, lo slicer
    vede l'incavo delle orecchie come vuoto sospeso e le orecchie come un pezzo che urta."""
    oggetti, componenti = [], []
    for i, (nome, parte) in enumerate(parti.items(), start=1):
        vertici, triangoli = parte.tessellate(0.01, 0.15)
        v = "".join(f'<vertex x="{p.X:.4f}" y="{p.Y:.4f}" z="{p.Z:.4f}"/>' for p in vertici)
        t = "".join(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a, b, c in triangoli)
        oggetti.append(
            f'<object id="{i}" name="{nome}" type="model"><mesh><vertices>{v}</vertices><triangles>{t}</triangles></mesh></object>'
        )
        componenti.append(f'<component objectid="{i}"/>')
    insieme = len(parti) + 1
    oggetti.append(
        f'<object id="{insieme}" name="{percorso.stem}" type="model"><components>{"".join(componenti)}</components></object>'
    )
    elementi = [f'<item objectid="{insieme}"/>']
    modello = (
        '<?xml version="1.0" encoding="UTF-8"?>'
        '<model unit="millimeter" xml:lang="it-IT" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">'
        f"<resources>{''.join(oggetti)}</resources><build>{''.join(elementi)}</build></model>"
    )
    tipi = (
        '<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
        '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
        '<Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>'
    )
    rels = (
        '<?xml version="1.0" encoding="UTF-8"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
        '<Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>'
    )
    with zipfile.ZipFile(percorso, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml", tipi)
        z.writestr("_rels/.rels", rels)
        z.writestr("3D/3dmodel.model", modello)


def carica_scheda(percorso: str | None) -> Part | None:
    candidati = [percorso, os.environ.get("TOMMI_SCHEDA_STEP"), str(QUI / "ref" / "E32R40T_3D.step")]
    for c in candidati:
        if c and os.path.exists(c):
            s = import_step(c)
            # STEP: bordo antenna a x = -173.29, centro y = 59.70, fronte touch a z = 4.05
            return Pos(SCHEDA_X0 + 173.29, -59.70, Z_TOUCH - 4.05) * s
    return None


def scrivi_step(parte: Part, percorso: Path) -> None:
    export_step(parte, percorso)
    riletta = import_step(percorso)
    if (
        not riletta.is_valid
        or len(riletta.solids()) != len(parte.solids())
        or not math.isclose(riletta.volume, parte.volume, rel_tol=1e-6, abs_tol=1e-5)
    ):
        raise RuntimeError(f"STEP non valido dopo l'esportazione: {percorso}")


def main(argv: list[str] | None = None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    step = argv[argv.index("--scheda") + 1] if "--scheda" in argv else None
    OUT.mkdir(exist_ok=True)

    parti = costruisci()
    stampe = {}
    for nome, p in parti.items():
        stampe[nome] = centratura(parti, nome) * per_stampa(nome, p)
        export_stl(stampe[nome], str(OUT / f"{nome}.stl"), tolerance=0.01, angular_tolerance=0.15)
        # Le superfici estruse dai profili offset degli inserti perdono facce nello STEP.
        # Si converte solo la copia da esportare, con tolleranza molto più piccola di quella di stampa.
        parte_step = p.to_splines(tolerance=1e-7, nurbs=True) if nome == "orecchie_interno" else p
        scrivi_step(parte_step, OUT / f"{nome}.step")
    for nome in RIFERIMENTO:
        if nome not in stampe:
            for estensione in ("stl", "step"):
                (OUT / f"{nome}.{estensione}").unlink(missing_ok=True)
    for file, nomi in MULTICOLORE.items():
        colori = {n: stampe[n] for n in nomi if n in stampe}
        if len(colori) > 1:
            scrivi_3mf(OUT / f"{file}.3mf", colori)
        else:
            (OUT / f"{file}.3mf").unlink(missing_ok=True)
    assemblata = [parti[n] for n in ("frontale", "posteriore", "fermo_usb") if n in parti]
    scrivi_step(Compound(assemblata), OUT / "console_assemblata.step")

    scheda = carica_scheda(step)
    esiti = controlla(parti, scheda)
    import tasti

    esiti += tasti.controlla()

    tot = (parti["frontale"] + parti["posteriore"]).bounding_box()
    print("\nTOMMI.exe — scocca")
    print(
        f"  console: {tot.size.X:.1f} x {tot.size.Y:.1f} x {tot.size.Z:.1f} mm (orecchie comprese; corpo {LARGHEZZA:.0f} x {ALTEZZA:.0f})"
    )
    print(f"  guscio frontale {abs(Z_DIVISIONE):.1f} mm, posteriore {PROFONDITA + Z_DIVISIONE:.1f} mm")
    for nome, p in parti.items():
        stampa = per_stampa(nome, p)
        b = stampa.bounding_box()
        riga = f"  {nome:<17} {b.size.X:6.1f} x {b.size.Y:6.1f} x {b.size.Z:5.1f} mm"
        hull = impronta(stampa)
        for piatto, lato in PIATTI.items():
            ok, info = ingombro_su_piatto(hull, lato)
            riga += f" | {piatto}: {'sì' if ok else 'no'} ({info})"
        print(riga)
    print(f"  scheda STEP: {'caricata' if scheda is not None else 'assente, controlli sugli ingombri misurati'}")
    print()
    falliti = 0
    for e in esiti:
        falliti += not e.ok
        print(f"  [{'ok' if e.ok else 'NO'}] {e.nome}" + (f" — {e.dettaglio}" if e.dettaglio else ""))
    print(f"\n  file in {OUT}")
    return 1 if falliti else 0


if __name__ == "__main__":
    raise SystemExit(main())
