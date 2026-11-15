"""Anteprime PNG della scocca, senza GPU: rasterizzazione con matplotlib.

uv run render [--scheda ref/E32R40T_3D.step] [--out cartella]
"""

from __future__ import annotations

import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import trimesh
from build123d import Box, Compound, Cylinder, Location, Pos, Rot
from matplotlib.collections import PolyCollection

import case
import tasti

COLORI = {
    "frontale": (0.30, 0.50, 0.82),
    "posteriore": (0.25, 0.43, 0.74),
    "supporto": (0.86, 0.84, 0.80),
    "keycap": (0.97, 0.96, 0.93),
    "switch": (0.25, 0.25, 0.28),
    "schermo": (0.08, 0.10, 0.16),
    "pcb": (0.15, 0.38, 0.22),
    "componenti": (0.62, 0.62, 0.66),
    "cavo": (0.20, 0.20, 0.22),
    "batteria": (0.86, 0.74, 0.36),
    "rosa": (0.96, 0.58, 0.72),
    "bianco": (0.97, 0.96, 0.93),
    "lilla": (0.72, 0.62, 0.92),
    "legenda_blu": (0.22, 0.42, 0.80),
}

# piano colori suggerito, lo stesso del README
COLORE_TASTO = {"A": "rosa", "B": "rosa", "MENU": "bianco"}
COLORE_LEGENDA = {"A": "bianco", "B": "bianco", "MENU": "rosa"}
COLORE_SEGNO = {"cuore": "rosa", "scritta": "bianco", "zampa": "lilla"}


def colore_tasto(nome: str) -> str:
    return COLORE_TASTO.get(nome, "keycap")


def colore_legenda(nome: str) -> str:
    return COLORE_LEGENDA.get(nome, "legenda_blu")


def segni_retro():
    return [(case.segno_retro(sk), COLORE_SEGNO[k]) for k, sk in case.segni_retro_2d().items()]


def orecchie_interno():
    return [(case.prisma(sk, -case.ORECCHIE_INTERNO[2], 0.01), "rosa") for sk in case.interni_orecchie()]


def interni():
    batt = case.scatola(*case.volume_batteria())
    ax, ay = case.ALTOPARLANTE_CENTRO
    l, w, h = case.ALTOPARLANTE
    alto = case.scatola(ax - l / 2, ax + l / 2, ay - w / 2, ay + w / 2, case.Z_RETRO_INTERNO, case.Z_RETRO_INTERNO + h)
    x0, x1, y0, y1, z0, z1 = case.volume_interruttore()
    rocker = case.scatola(x0, x1, y0 + 4, y1, z0, z1)
    return [(batt, "batteria"), (alto, "switch"), (rocker, "switch")]


def cavo():
    # Tratto esterno del caricatore, collegato alla femmina della prolunga.
    x0 = case.LARGHEZZA / 2 - 4
    dritto = Pos(x0 + 14, case.USB_PORTA_Y, case.USB_PORTA_Z) * (Rot(0, 90, 0) * Cylinder(2.0, 28))
    giu = Pos(x0 + 28, case.USB_PORTA_Y - 20, case.USB_PORTA_Z) * (Rot(90, 0, 0) * Cylinder(2.0, 40))
    return dritto + giu


def mesh(shape, tol=0.08, lato_max=3.0):
    v, t = shape.tessellate(tol, 0.3)
    v = np.array([(p.X, p.Y, p.Z) for p in v], float)
    t = np.array(t, int)
    if len(t) and lato_max:
        # triangoli lunghi e sottili rompono l'ordinamento per profondità
        v, t = trimesh.remesh.subdivide_to_size(v, t, max_edge=lato_max, max_iter=12)
    return v, t


def keycaps(posa: Location | None = None):
    parti = []
    for nome, (x, y) in case.TASTI.items():
        cap, legenda = tasti.tasto(nome)
        corpo = Pos(x, y, tasti.MX_ALLOGGIO_ALTEZZA / 2) * Box(14.5, 14.5, tasti.MX_ALLOGGIO_ALTEZZA)
        # la legenda riempie l'incisione: leggermente sollevata per vincere il pareggio di profondità
        parti += [
            (corpo, "switch"),
            (Pos(x, y) * cap, colore_tasto(nome)),
            (Pos(x, y, 0.01) * legenda, colore_legenda(nome)),
        ]
    if posa is not None:
        parti = [(posa * p, c) for p, c in parti]
    return parti


def scheda_parti(scheda, posa: Location | None = None):
    if scheda is None:
        w, h = case.TOUCH_ESTERNO
        x0 = case.SCHEDA_X0 + case.TOUCH_ESTERNO_DAL_BORDO + w / 2
        p = [(Pos(x0, 0, case.Z_TOUCH - 1) * Box(w, h, 2), "schermo")]
    else:
        schermo, pcb, altro = [], [], []
        for s in scheda.solids():
            bb = s.bounding_box()
            if bb.size.X > 80 and bb.min.Z > case.Z_PCB - 0.01:
                schermo.append(s)
            elif bb.size.X > 100:
                pcb.append(s)
            elif bb.size.X * bb.size.Y > 4:
                altro.append(s)
        p = [(Compound(schermo), "schermo"), (Compound(pcb), "pcb"), (Compound(altro), "componenti")]
    if posa is not None:
        p = [(posa * s, c) for s, c in p]
    return p


def disegna(oggetti, vista, su, file, titolo="", dimensione=(12, 7), luce=None, sfondo="#eef1f5"):
    vista = np.asarray(vista, float)
    vista /= np.linalg.norm(vista)  # direzione da cui si guarda (dalla scena verso la camera)
    su = np.asarray(su, float)
    destra = np.cross(su, vista)
    destra /= np.linalg.norm(destra)
    alto = np.cross(vista, destra)
    luce = np.asarray(luce if luce is not None else vista + 0.6 * alto + 0.4 * destra, float)
    luce /= np.linalg.norm(luce)

    polys, colori, prof = [], [], []
    for shape, colore in oggetti:
        if shape is None:
            continue
        v, t = mesh(shape)
        if len(t) == 0:
            continue
        tri = v[t]
        n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        ln = np.linalg.norm(n, axis=1)
        ok = ln > 1e-12
        tri, n = tri[ok], n[ok] / ln[ok, None]
        fronte = n @ vista > 0
        tri, n = tri[fronte], n[fronte]
        diff = np.clip(n @ luce, 0, 1)
        riemp = np.clip(n @ vista, 0, 1)
        k = 0.38 + 0.50 * diff + 0.12 * riemp
        base = np.array(COLORI[colore])
        c = np.clip(base[None, :] * k[:, None], 0, 1)
        p2 = np.stack([tri @ destra, tri @ alto], axis=-1)
        polys.append(p2)
        colori.append(c)
        prof.append((tri @ vista).mean(axis=1))
    P = np.concatenate(polys)
    C = np.concatenate(colori)
    D = np.concatenate(prof)
    ordine = np.argsort(D)
    fig, ax = plt.subplots(figsize=dimensione, dpi=140)
    fig.patch.set_facecolor(sfondo)
    ax.set_facecolor(sfondo)
    ax.add_collection(
        PolyCollection(P[ordine], facecolors=C[ordine], edgecolors="none", linewidths=0, antialiased=False)
    )
    xy = P.reshape(-1, 2)
    m = 6
    ax.set_xlim(xy[:, 0].min() - m, xy[:, 0].max() + m)
    ax.set_ylim(xy[:, 1].min() - m, xy[:, 1].max() + m)
    ax.set_aspect("equal")
    ax.axis("off")
    if titolo:
        ax.set_title(titolo, fontsize=13, color="#333")
    fig.tight_layout()
    fig.savefig(file, facecolor=sfondo)
    plt.close(fig)
    print(f"  {file}")


def main(argv: list[str] | None = None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    step = argv[argv.index("--scheda") + 1] if "--scheda" in argv else None
    cartella = Path(argv[argv.index("--out") + 1]) if "--out" in argv else case.QUI / "preview"
    cartella.mkdir(parents=True, exist_ok=True)

    parti = case.costruisci()
    scheda = case.carica_scheda(step)
    fr, retro = parti["frontale"], parti["posteriore"]
    caps = keycaps()
    orecchie = orecchie_interno()
    sch = scheda_parti(scheda)

    viste = []
    viste.append(
        ("fronte", [(fr, "frontale"), (retro, "posteriore"), *sch, *caps, *orecchie], (0, 0, 1), (0, 1, 0), "Fronte")
    )
    viste.append(
        (
            "retro",
            [
                (fr, "frontale"),
                (retro, "posteriore"),
                *interni(),
                *[(Pos(0, 0, -0.01) * p, c) for p, c in segni_retro()],
            ],
            (0, 0, -1),
            (0, 1, 0),
            "Retro",
        )
    )
    viste.append(
        (
            "isometrica",
            [(fr, "frontale"), (retro, "posteriore"), *sch, *caps, *orecchie],
            (0.45, 0.5, 1.0),
            (0, 1, 0),
            "Isometrica",
        )
    )
    viste.append(("interno_frontale", [(fr, "frontale")], (0.25, 0.35, -1), (0, 1, 0), "Guscio frontale, interno"))
    viste.append(
        ("interno_posteriore", [(retro, "posteriore")], (0.25, 0.45, 1), (0, 1, 0), "Guscio posteriore, interno")
    )
    if "fermo_usb" in parti:
        zona = case.scatola(69, 112, case.USB_PORTA_Y - 20, case.USB_PORTA_Y + 20, -25, 0)
        viste.append(
            (
                "presa_usb",
                [
                    (retro & zona, "posteriore"),
                    (case.scatola(*case.volume_usb_femmina()), "componenti"),
                    (case.scatola(*case.volume_usb_passacavo_femmina()), "componenti"),
                    (Pos(0, 0, 12) * parti["fermo_usb"], "switch"),
                ],
                (0.85, -0.6, 1),
                (0, 1, 0),
                "USB: sede e fermo sollevato; ingombro della presa da confermare",
            )
        )
        viste.append(
            (
                "cavo_usb",
                [
                    (retro, "posteriore"),
                    *interni(),
                    (case.cavo_usb(), "cavo"),
                    (case.scatola(*case.volume_usb_maschio()), "componenti"),
                    (case.scatola(*case.volume_usb_passacavo_maschio()), "componenti"),
                    (case.scatola(*case.volume_usb_femmina()), "componenti"),
                    (case.scatola(*case.volume_usb_passacavo_femmina()), "componenti"),
                    (parti["fermo_usb"], "switch"),
                ],
                (0.1, -0.3, 1),
                (0, 1, 0),
                "Prolunga da 10 cm: percorso del cavo, da provare con il cavo vero",
            )
        )

    posa = case.posa_su_supporto()
    sup = parti["supporto"]
    su_supporto = [
        (sup, "supporto"),
        (posa * fr, "frontale"),
        (posa * retro, "posteriore"),
        *scheda_parti(scheda, posa),
        *keycaps(posa),
        *[(posa * p, c) for p, c in orecchie],
        (posa * cavo(), "cavo"),
    ]
    viste.append(("supporto", su_supporto, (0.55, -1.0, 0.45), (0, 0, 1), "Sul supporto da scrivania"))
    viste.append(("supporto_lato", su_supporto, (1, 0, 0), (0, 0, 1), "Supporto, di lato"))

    esplosa = [
        *[(Pos(0, 0, 45) * k, c) for k, c in caps],
        (Pos(0, 0, 22) * fr, "frontale"),
        *sch,
        (Pos(0, 0, -30) * retro, "posteriore"),
        *[(Pos(0, 0, -30) * s, c) for s, c in interni()],
    ]
    viste.append(("esplosa", esplosa, (0.5, -0.9, 0.55), (0, 0, 1), "Vista esplosa"))

    pezzi = tasti.piatto_pezzi()
    viste.append(
        (
            "tasti_piatto",
            [(t, colore_tasto(n)) for n, t, _ in pezzi],
            (0.35, -0.6, 1.0),
            (0, 1, 0),
            "Keycap sul piatto di stampa (a testa in giù)",
        )
    )
    sopra = [(t, colore_tasto(n)) for n, t, _ in pezzi] + [
        (Pos(0, 0, -0.01) * l, colore_legenda(n)) for n, _, l in pezzi
    ]
    viste.append(("tasti_sopra", sopra, (0, 0, -1), (0, -1, 0), "Keycap dal lato delle legende"))
    vicino = [(fr, "frontale"), *caps, *orecchie]
    viste.append(("tasti_console", vicino, (0.55, -0.55, 1.0), (0, 1, 0), "Keycap montati"))

    # primo piano delle orecchie: solo la parte alta della console
    alto = Pos(0, case.ALTEZZA / 2 + 6, -case.PROFONDITA / 2) * Box(150, 50, case.PROFONDITA + 2)
    viste.append(
        (
            "orecchie",
            [(fr & alto, "frontale"), (retro & alto, "posteriore"), *orecchie],
            (0.35, 0.25, 1.0),
            (0, 1, 0),
            "Orecchie con l'interno rosa",
        )
    )

    for nome, oggetti, vista, su, titolo in viste:
        disegna(oggetti, vista, su, cartella / f"{nome}.png", titolo)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
