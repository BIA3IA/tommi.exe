"""Keycap stampabili per i sette switch MX di TOMMI.exe.

Quote in coordinate di montaggio: z = 0 è la faccia frontale della scocca, che
coincide con il piano su cui appoggia lo switch. Le stampe vanno a testa in giù.
"""

from __future__ import annotations

import math
import os

from build123d import (
    Align,
    Axis,
    Box,
    Circle,
    Compound,
    Part,
    Polygon,
    Pos,
    Rectangle,
    RectangleRounded,
    Rot,
    Sketch,
    Text,
    extrude,
)
from shapely.geometry import Point
from shapely.geometry import Polygon as SPoly
from shapely.geometry import box as sbox

import case

FONT_LEGENDE = [
    "/usr/share/fonts/TTF/JetBrainsMonoNerdFont-Bold.ttf",
    "/usr/share/fonts/noto/NotoSans-Bold.ttf",
    "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
]

# Switch MX (dati Cherry: alloggiamento 11,6 mm sopra il PCB, placca a 5 mm, stelo 3,6 mm)
MX_ALLOGGIO_ALTEZZA = 6.6
MX_ALLOGGIO_LATO = 15.0
MX_STELO_RIPOSO = 10.2
MX_CORSA = 4.0
MX_INNESTO = 3.6

# Stelo del keycap (croce e ingombro esterno come in KeyV2 di rsheldiii)
CROCE_ORIZZONTALE = (4.03, 1.25)
CROCE_VERTICALE = (1.15, 4.23)
GIOCO_STELO = 0.2  # si sceglie col provino: 0,15 / 0,20 / 0,25
STELO_ESTERNO = (7.2, 5.5)
PROFONDITA_CROCE = 4.0
COLLARE = 1.0

# Keycap
QUADRO_LATO = 18.0
QUADRO_RAGGIO = 1.5  # con raggi più grandi gli angoli interni sfiorano quelli dell'alloggiamento
QUADRO_PARETE = 1.0
QUADRO_ALTEZZA = 12.4  # sommità sopra la scocca, a riposo
QUADRO_GONNA = 4.8  # bordo inferiore a riposo
SPESSORE_CIELO = 1.8
SMUSSO_CIMA = 0.8

TONDO_DIAMETRO = 22.4  # copre anche gli angoli del corpo MX da 15,6 mm
TONDO_ALTEZZA = 14.2
MENU_LATO = 18.0
MENU_RAGGIO = 1.5
MENU_ALTEZZA = 13.6
SOSPESO_SOTTO = MX_ALLOGGIO_ALTEZZA + MX_CORSA + 0.4  # i tasti senza gonna passano sopra l'alloggiamento

INCISIONE = 0.6
PASSO_PIATTO = 23.0

Z_STELO = MX_STELO_RIPOSO - MX_INNESTO


def _croce(gioco: float, altezza: float) -> Part:
    h = (CROCE_ORIZZONTALE[0] + gioco, CROCE_ORIZZONTALE[1] + gioco / 3)
    v = (CROCE_VERTICALE[0] + gioco / 3, CROCE_VERTICALE[1] + gioco / 3)
    return Box(*h, altezza, align=(Align.CENTER, Align.CENTER, Align.MIN)) + Box(
        *v, altezza, align=(Align.CENTER, Align.CENTER, Align.MIN)
    )


def stelo(z_attacco: float, gioco: float = GIOCO_STELO) -> Part:
    """Stelo da Z_STELO fino al corpo del tasto, con colletto conico alla base."""
    w, h = STELO_ESTERNO
    corpo = Pos(0, 0, Z_STELO) * extrude(RectangleRounded(w, h, 1.0), z_attacco - Z_STELO + 0.01)
    # il colletto si allarga verso il corpo: rinforza e a testa in giù non ha sbalzi
    colletto = Pos(0, 0, z_attacco + 0.01) * extrude(
        RectangleRounded(w + 2 * COLLARE, h + 2 * COLLARE, 1.0 + COLLARE), -COLLARE, taper=45
    )
    s = corpo + colletto
    s -= Pos(0, 0, Z_STELO - 0.01) * _croce(gioco, PROFONDITA_CROCE + 0.01)
    # invito a 45° all'imbocco: la croce dello switch trova da sola la strada
    h = (CROCE_ORIZZONTALE[0] + gioco + 0.6, CROCE_ORIZZONTALE[1] + gioco / 3 + 0.6)
    v = (CROCE_VERTICALE[0] + gioco / 3 + 0.6, CROCE_VERTICALE[1] + gioco / 3 + 0.6)
    s -= Pos(0, 0, Z_STELO - 0.01) * extrude(Rectangle(*h) + Rectangle(*v), 0.3, taper=45)
    return s


def _incidi(tasto: Part, segno: Sketch, z_cima: float) -> tuple[Part, Part]:
    corpo = Pos(0, 0, z_cima - INCISIONE) * extrude(segno, INCISIONE + 0.01)
    return tasto - corpo, Pos(0, 0, z_cima - INCISIONE) * extrude(segno, INCISIONE)


def freccia(direzione: str) -> Sketch:
    p = Polygon((-3.6, -1.8), (3.6, -1.8), (0, 3.2), align=None)
    f = p.faces()[0]
    f = f.fillet_2d(0.5, f.vertices())
    angolo = {"SU": 0, "SINISTRA": 90, "GIU": 180, "DESTRA": -90}[direzione]
    return Rot(0, 0, angolo) * (Pos(0, 1.2) * (Sketch() + f))


def zampa(scala: float) -> Sketch:
    return case.zampa_2d(scala)


def lettera(c: str) -> Sketch:
    font = next((f for f in FONT_LEGENDE if os.path.exists(f)), None)
    t = Text(c, font_size=10, font_path=font) if font else Text(c, font_size=10)
    bb = t.bounding_box()
    return Pos(-bb.center().X, -bb.center().Y) * t


def _quadro(direzione: str) -> tuple[Part, Part]:
    esterno = RectangleRounded(QUADRO_LATO, QUADRO_LATO, QUADRO_RAGGIO)
    interno = RectangleRounded(
        QUADRO_LATO - 2 * QUADRO_PARETE, QUADRO_LATO - 2 * QUADRO_PARETE, QUADRO_RAGGIO - QUADRO_PARETE
    )
    cielo = QUADRO_ALTEZZA - SPESSORE_CIELO
    t = Pos(0, 0, QUADRO_GONNA) * extrude(esterno, QUADRO_ALTEZZA - QUADRO_GONNA)
    t = t.chamfer(SMUSSO_CIMA, None, t.edges().filter_by_position(Axis.Z, QUADRO_ALTEZZA - 0.01, QUADRO_ALTEZZA + 0.01))
    t -= Pos(0, 0, QUADRO_GONNA - 0.01) * extrude(interno, cielo - QUADRO_GONNA + 0.01)
    t += stelo(cielo)
    return _incidi(t, freccia(direzione), QUADRO_ALTEZZA)


def _sospeso(forma: Sketch, z_cima: float, smusso: float, segno: Sketch) -> tuple[Part, Part]:
    t = Pos(0, 0, SOSPESO_SOTTO) * extrude(forma, z_cima - SOSPESO_SOTTO)
    t = t.chamfer(smusso, None, t.edges().filter_by_position(Axis.Z, z_cima - 0.01, z_cima + 0.01))
    t += stelo(SOSPESO_SOTTO)
    return _incidi(t, segno, z_cima)


def tasto(nome: str) -> tuple[Part, Part]:
    """Restituisce keycap e legenda, centrati sull'asse dello switch."""
    if nome in ("SU", "GIU", "SINISTRA", "DESTRA"):
        return _quadro(nome)
    if nome in ("A", "B"):
        return _sospeso(Circle(TONDO_DIAMETRO / 2), TONDO_ALTEZZA, 1.0, lettera(nome))
    return _sospeso(RectangleRounded(MENU_LATO, MENU_LATO, MENU_RAGGIO), MENU_ALTEZZA, 0.8, zampa(1.0))


def contorno_tasto(nome: str):
    x, y = case.TASTI[nome]
    if nome in ("A", "B"):
        return Point(x, y).buffer(TONDO_DIAMETRO / 2, 64)
    lato = MENU_LATO if nome == "MENU" else QUADRO_LATO
    raggio = MENU_RAGGIO if nome == "MENU" else QUADRO_RAGGIO
    meta = lato / 2 - raggio
    return sbox(x - meta, y - meta, x + meta, y + meta).buffer(raggio, 64)


def _a_testa_in_giu(p: Part, z_cima: float) -> Part:
    return Pos(0, 0, z_cima) * (Rot(180, 0, 0) * p)


def _altezza(nome: str) -> float:
    return TONDO_ALTEZZA if nome in ("A", "B") else MENU_ALTEZZA if nome == "MENU" else QUADRO_ALTEZZA


def piatto_pezzi() -> list[tuple[str, Part, Part]]:
    ordine = ["SU", "SINISTRA", "DESTRA", "GIU", "A", "B", "MENU"]
    pezzi = []
    for i, nome in enumerate(ordine):
        x = (i % 4 - 1.5) * PASSO_PIATTO
        y = (0.5 - i // 4) * PASSO_PIATTO
        t, l = tasto(nome)
        z = _altezza(nome)
        pezzi.append((nome, Pos(x, y, 0) * _a_testa_in_giu(t, z), Pos(x, y, 0) * _a_testa_in_giu(l, z)))
    return pezzi


def piatto() -> tuple[Part, Part]:
    pezzi = piatto_pezzi()
    return Compound([t for _, t, _ in pezzi]), Compound([l for _, _, l in pezzi])


def provino_tasti() -> Part:
    pezzi = []
    for i, g in enumerate((GIOCO_STELO - 0.05, GIOCO_STELO, GIOCO_STELO + 0.05)):
        base = Pos(0, 0, SOSPESO_SOTTO) * extrude(Circle(7.0), 2.0)
        for k in range(i + 1):
            base -= Pos(-1.6 + k * 1.6, 7.0, SOSPESO_SOTTO + 1.0) * Box(0.8, 1.6, 2.2)
        t = base + stelo(SOSPESO_SOTTO, g)
        pezzi.append(Pos((i - 1) * 17, 0, 0) * _a_testa_in_giu(t, SOSPESO_SOTTO + 2.0))
    return Compound(pezzi)


def controlla() -> list[case.Esito]:
    esiti = []
    cuscinetti = []
    for faccia in zampa(1.0).faces():
        bordo = faccia.outer_wire().positions([i / 300 for i in range(300)])
        cuscinetti.append(SPoly([(p.X, p.Y) for p in bordo]))
    ponti = min(a.distance(b) for i, a in enumerate(cuscinetti) for b in cuscinetti[i + 1 :])
    esiti.append(
        case.Esito(
            "Zampa MENU: cinque cuscinetti separati e stampabili",
            len(cuscinetti) == 5 and ponti >= 0.8,
            f"ponte minimo {ponti:.2f} mm",
        )
    )

    forme = {n: contorno_tasto(n) for n in case.TASTI}
    nomi = list(forme)
    gap = min(forme[a].distance(forme[b]) for i, a in enumerate(nomi) for b in nomi[i + 1 :])
    esiti.append(
        case.Esito(
            "Keycap stampati: distanza tra tasti", gap >= 0.8, f"minimo {gap:.2f} mm, il movimento è solo verticale"
        )
    )

    m = case.MX_CORPO / 2
    margini = []
    for n, (x, y) in case.TASTI.items():
        corpo = sbox(x - m, y - m, x + m, y + m)
        margini.append(forme[n].boundary.distance(corpo) if forme[n].contains(corpo) else -1.0)
    esiti.append(
        case.Esito(
            "Keycap coprono gli angoli del corpo MX",
            min(margini) >= 0.1,
            f"margine minimo {min(margini):.2f} mm in vista frontale",
        )
    )

    bordo = case.contorno_corpo().outer_wire().positions([i / 400 for i in range(400)])
    contorno = SPoly([(p.X, p.Y) for p in bordo])
    margine = min(contorno.boundary.distance(f) if contorno.contains(f) else -1.0 for f in forme.values())
    esiti.append(
        case.Esito(
            "Keycap stampati dentro il corpo della console",
            margine >= 0.8,
            f"distanza minima dal bordo {margine:.2f} mm",
        )
    )

    fw = case.TOUCH_VISIBILE[0] / 2 + case.FINESTRA_MARGINE + case.FINESTRA_SMUSSO
    fh = case.TOUCH_VISIBILE[1] / 2 + case.FINESTRA_MARGINE + case.FINESTRA_SMUSSO
    dist = min(f.distance(sbox(-fw, -fh, fw, fh)) for f in forme.values())
    esiti.append(case.Esito("Keycap lontani dalla cornice dello schermo", dist >= 2.0, f"minimo {dist:.1f} mm"))

    corsa_gonna = QUADRO_GONNA - MX_CORSA
    interno = QUADRO_LATO - 2 * QUADRO_PARETE
    c = QUADRO_LATO / 2 - QUADRO_RAGGIO  # centro dell'arco interno
    angolo = (
        math.dist((c, c), (MX_ALLOGGIO_LATO / 2, MX_ALLOGGIO_LATO / 2)) + 0.3 <= QUADRO_RAGGIO - QUADRO_PARETE
        or c >= MX_ALLOGGIO_LATO / 2
    )
    ok = corsa_gonna >= 0.5 and interno - MX_ALLOGGIO_LATO >= 0.6 and angolo
    esiti.append(
        case.Esito(
            "Croce: a fine corsa la gonna resta sopra la scocca e attorno all'alloggiamento",
            ok,
            f"gonna a {corsa_gonna:.1f} mm dalla scocca, gioco laterale {(interno - MX_ALLOGGIO_LATO) / 2:.2f} mm",
        )
    )
    sotto = SOSPESO_SOTTO - MX_CORSA - MX_ALLOGGIO_ALTEZZA
    esiti.append(case.Esito("A, B, MENU: a fine corsa passano sopra l'alloggiamento", sotto >= 0.3, f"{sotto:.2f} mm"))
    margine = PROFONDITA_CROCE - MX_INNESTO
    cielo_ok = (
        QUADRO_ALTEZZA - SPESSORE_CIELO >= Z_STELO + PROFONDITA_CROCE - 0.01
        and SOSPESO_SOTTO >= Z_STELO + PROFONDITA_CROCE
    )
    esiti.append(
        case.Esito(
            "Croce dello stelo profonda abbastanza",
            margine >= 0.2 and cielo_ok,
            f"innesto {MX_INNESTO} mm, croce {PROFONDITA_CROCE} mm",
        )
    )
    esiti.append(
        case.Esito(
            "Altezza dei keycap sopra la scocca",
            True,
            f"croce {QUADRO_ALTEZZA}, MENU {MENU_ALTEZZA}, A/B {TONDO_ALTEZZA} mm a riposo; {QUADRO_ALTEZZA - MX_CORSA:.1f}-{TONDO_ALTEZZA - MX_CORSA:.1f} a fine corsa",
        )
    )
    return esiti
