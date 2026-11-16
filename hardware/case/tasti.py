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
    offset,
)
from shapely.geometry import Point
from shapely.geometry import Polygon as SPoly
from shapely.geometry import box as sbox
from shapely.ops import unary_union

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

# Stelo del keycap (croce come in KeyV2 di rsheldiii)
CROCE_ORIZZONTALE = (4.03, 1.25)
CROCE_VERTICALE = (1.15, 4.23)
GIOCO_STELO = 0.2  # si sceglie col provino: 0,15 / 0,20 / 0,25
STELO_DIAMETRO = 5.5  # tondo come nei keycap commerciali: a fine corsa entra nell'apertura dello switch
PROFONDITA_CROCE = 4.0
COLLARE = 1.0

# Keycap
QUADRO_LATO = 18.0
QUADRO_RAGGIO = 1.5  # con raggi più grandi gli angoli interni sfiorano quelli dell'alloggiamento
QUADRO_PARETE = 1.0
QUADRO_ALTEZZA = 15.4  # sommità sopra la scocca, a riposo
GONNA = 4.5  # bordo inferiore a riposo: a fine corsa resta 0,5 mm sopra la scocca
SPESSORE_CIELO = 1.8
SMUSSO_CIMA = 0.8

TONDO_DIAMETRO = 23.42  # la gonna gira attorno agli angoli dell'alloggiamento MX; A e B distano 24 mm
TONDO_PARETE = 0.8  # due perimetri da 0,4: più spessa, A e B si toccherebbero
TONDO_ALTEZZA = 17.2
MENU_LATO = 18.0
MENU_RAGGIO = 1.5
MENU_ALTEZZA = 16.6
PROVINO_SOTTO = MX_ALLOGGIO_ALTEZZA + MX_CORSA + 0.4

INCISIONE = 0.6
PASSO_PIATTO = 26.0

# Cornice incollata sul frontale: la gonna ci scende dentro e nasconde la parte bassa dello switch
CORNICE_ALTEZZA = GONNA + 0.5
CORNICE_GIOCO = 0.4
CORNICE_PARETE = 2.0
CORNICE_GRUPPI = {"croce": ("SU", "GIU", "SINISTRA", "DESTRA"), "ab": ("A", "B"), "menu": ("MENU",)}

Z_STELO = MX_STELO_RIPOSO - MX_INNESTO


def _croce(gioco: float, altezza: float) -> Part:
    h = (CROCE_ORIZZONTALE[0] + gioco, CROCE_ORIZZONTALE[1] + gioco / 3)
    v = (CROCE_VERTICALE[0] + gioco / 3, CROCE_VERTICALE[1] + gioco / 3)
    return Box(*h, altezza, align=(Align.CENTER, Align.CENTER, Align.MIN)) + Box(
        *v, altezza, align=(Align.CENTER, Align.CENTER, Align.MIN)
    )


def stelo(z_attacco: float, gioco: float = GIOCO_STELO) -> Part:
    """Stelo da Z_STELO fino al corpo del tasto, con colletto conico alla base."""
    corpo = Pos(0, 0, Z_STELO) * extrude(Circle(STELO_DIAMETRO / 2), z_attacco - Z_STELO + 0.01)
    # il colletto si allarga verso il corpo: rinforza e a testa in giù non ha sbalzi
    colletto = Pos(0, 0, z_attacco + 0.01) * extrude(Circle(STELO_DIAMETRO / 2 + COLLARE), -COLLARE, taper=45)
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


def _con_gonna(esterno: Sketch, interno: Sketch, z_cima: float, smusso: float, segno: Sketch) -> tuple[Part, Part]:
    """Keycap cavo: la gonna scende attorno all'alloggiamento e lo nasconde."""
    cielo = z_cima - SPESSORE_CIELO
    t = Pos(0, 0, GONNA) * extrude(esterno, z_cima - GONNA)
    t = t.chamfer(smusso, None, t.edges().filter_by_position(Axis.Z, z_cima - 0.01, z_cima + 0.01))
    t -= Pos(0, 0, GONNA - 0.01) * extrude(interno, cielo - GONNA + 0.01)
    t += stelo(cielo)
    return _incidi(t, segno, z_cima)


def _quadrato(lato: float, raggio: float) -> tuple[Sketch, Sketch]:
    interno = lato - 2 * QUADRO_PARETE
    return RectangleRounded(lato, lato, raggio), RectangleRounded(interno, interno, raggio - QUADRO_PARETE)


def tasto(nome: str) -> tuple[Part, Part]:
    """Restituisce keycap e legenda, centrati sull'asse dello switch."""
    if nome in ("SU", "GIU", "SINISTRA", "DESTRA"):
        return _con_gonna(*_quadrato(QUADRO_LATO, QUADRO_RAGGIO), QUADRO_ALTEZZA, SMUSSO_CIMA, freccia(nome))
    if nome in ("A", "B"):
        tondo = Circle(TONDO_DIAMETRO / 2), Circle(TONDO_DIAMETRO / 2 - TONDO_PARETE)
        return _con_gonna(*tondo, TONDO_ALTEZZA, 1.0, lettera(nome))
    return _con_gonna(*_quadrato(MENU_LATO, MENU_RAGGIO), MENU_ALTEZZA, SMUSSO_CIMA, zampa(1.0))


def contorno_tasto(nome: str):
    x, y = case.TASTI[nome]
    if nome in ("A", "B"):
        return Point(x, y).buffer(TONDO_DIAMETRO / 2, 64)
    lato = MENU_LATO if nome == "MENU" else QUADRO_LATO
    raggio = MENU_RAGGIO if nome == "MENU" else QUADRO_RAGGIO
    meta = lato / 2 - raggio
    return sbox(x - meta, y - meta, x + meta, y + meta).buffer(raggio, 64)


def _sagoma(nome: str) -> Sketch:
    x, y = case.TASTI[nome]
    if nome in ("A", "B"):
        return Pos(x, y) * Circle(TONDO_DIAMETRO / 2)
    lato, raggio = (MENU_LATO, MENU_RAGGIO) if nome == "MENU" else (QUADRO_LATO, QUADRO_RAGGIO)
    return Pos(x, y) * RectangleRounded(lato, lato, raggio)


def cornice(gruppo: str) -> Part:
    """Cornice in posizione di montaggio, appoggiata sulla faccia frontale (z = 0)."""
    sagome = [_sagoma(n) for n in CORNICE_GRUPPI[gruppo]]
    # unione e sottrazione in 3D: i profili della croce si sovrappongono e in 2D il solido esce non valido
    c = Part() + [extrude(offset(s, CORNICE_GIOCO + CORNICE_PARETE), CORNICE_ALTEZZA) for s in sagome]
    if gruppo == "croce":  # pieno al centro, altrimenti resta un'isola di scocca chiusa tra le quattro frecce
        c += Pos(*case.DPAD) * Box(case.PASSO_DPAD, case.PASSO_DPAD, CORNICE_ALTEZZA, align=(Align.CENTER, Align.CENTER, Align.MIN))
    return c - [Pos(0, 0, -0.01) * extrude(offset(s, CORNICE_GIOCO), CORNICE_ALTEZZA + 0.02) for s in sagome]


def cornici_piatto() -> Part:
    pezzi, x = [], 0.0
    for gruppo in CORNICE_GRUPPI:
        c = cornice(gruppo)
        bb = c.bounding_box()
        pezzi.append(Pos(x - bb.min.X, -bb.center().Y, 0) * c)
        x += bb.size.X + 5
    return Compound(pezzi)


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
        base = Pos(0, 0, PROVINO_SOTTO) * extrude(Circle(7.0), 2.0)
        for k in range(i + 1):
            base -= Pos(-1.6 + k * 1.6, 7.0, PROVINO_SOTTO + 1.0) * Box(0.8, 1.6, 2.2)
        t = base + stelo(PROVINO_SOTTO, g)
        pezzi.append(Pos((i - 1) * 17, 0, 0) * _a_testa_in_giu(t, PROVINO_SOTTO + 2.0))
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
            "Keycap stampati: distanza tra tasti", gap >= 0.5, f"minimo {gap:.2f} mm, il movimento è solo verticale"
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

    corsa_gonna = GONNA - MX_CORSA
    h = MX_ALLOGGIO_LATO / 2
    giochi = [TONDO_DIAMETRO / 2 - TONDO_PARETE - math.hypot(h, h)]
    for lato, raggio in ((QUADRO_LATO, QUADRO_RAGGIO), (MENU_LATO, MENU_RAGGIO)):
        lati = lato / 2 - QUADRO_PARETE - h
        c = lato / 2 - raggio  # centro dell'arco interno: se cade dentro l'alloggiamento, l'angolo lo sfiora
        giochi.append(min(lati, raggio - QUADRO_PARETE - math.dist((c, c), (h, h))) if c < h else lati)
    esiti.append(
        case.Esito(
            "Gonne: a fine corsa restano sopra la scocca e attorno all'alloggiamento",
            corsa_gonna >= 0.5 and min(giochi) >= 0.3,
            f"gonna a {corsa_gonna:.1f} mm dalla scocca, gioco minimo {min(giochi):.2f} mm",
        )
    )
    sotto_cornice = CORNICE_ALTEZZA - GONNA
    esiti.append(
        case.Esito(
            "Cornici: a riposo la gonna è già dentro il foro",
            sotto_cornice >= 0.3,
            f"gonna {sotto_cornice:.1f} mm sotto il bordo della cornice, alta {CORNICE_ALTEZZA:.1f} mm",
        )
    )
    cornici = unary_union([forme[n].buffer(CORNICE_GIOCO + CORNICE_PARETE, 64) for n in case.TASTI])
    dentro = contorno.boundary.distance(cornici) if contorno.contains(cornici) else -1.0
    schermo = cornici.distance(sbox(-fw, -fh, fw, fh))
    esiti.append(
        case.Esito(
            "Cornici dentro il frontale e lontane dallo schermo",
            dentro >= 0.8 and schermo >= 1.0,
            f"dal bordo {dentro:.1f} mm, dalla finestra {schermo:.1f} mm",
        )
    )
    margine = PROFONDITA_CROCE - MX_INNESTO
    cielo_ok = min(QUADRO_ALTEZZA, MENU_ALTEZZA, TONDO_ALTEZZA) - SPESSORE_CIELO >= Z_STELO + PROFONDITA_CROCE - 0.01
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
