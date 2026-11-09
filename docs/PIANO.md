# TOMMI.exe — Piano di progetto

> Una mini console da scrivania con un'avventura pixel art creata apposta per Tommi.
> Quando il gioco finisce, il gatto del gioco resta a vivere sullo schermo.
> **Il gioco finisce, ma il regalo rimane.** 💜

---

## 1. Cosa stiamo costruendo

| Parte | Descrizione |
|---|---|
| **Console** | Scheda ESP32 con display 4" già integrato, tasti meccanici, speaker, scocca 3D con orecchie da gatto |
| **Story Mode** | Avventura 2D pixel art di 20–40 minuti: esplorazione, dialoghi, scelte, enigmi investigativi alla Death Note, finale personale |
| **Companion Mode** | Si sblocca dopo il finale: schermo nero con due grandi occhi da gatto espressivi che reagiscono ai tasti e ricordano le scelte fatte |

---

## 2. Hardware (deciso)

### Scheda: ESP32-32E 4.0" (E32R40T, diymore)

| Componente | Dettaglio | Conseguenza |
|---|---|---|
| MCU | ESP32-WROOM-32E, 4 MB flash, **niente PSRAM** | Lo schermo intero non sta in RAM: si disegna **a fasce** di 32 righe, a risoluzione piena 480×320 |
| Display | ST7796, 480×320, SPI | Da 15 a 25 fps a schermo intero: va bene per un RPG |
| Touch | Resistivo XPT2046 + pennino | Solo per momenti speciali (es. scrivere sul Death Note) |
| Audio | DAC su IO26 + amplificatore, enable su IO4 | Basta collegare uno speaker |
| Altro | LED RGB (22/16/17), microSD, tasto BOOT (IO0) | Il LED resta spento: le spie degli enigmi sono disegnate sullo schermo |

### Tasti: switch meccanici da tastiera

Ogni switch va tra un GPIO e GND. Nel codice si usa `INPUT_PULLUP` (premuto = `LOW`).

| Tasto | GPIO | Note |
|---|---|---|
| SU | 25 | |
| GIÙ | 32 | |
| SINISTRA | 21 | |
| DESTRA | 18 | |
| A (conferma) | 19 | |
| B (indietro) | 23 | |
| MENU | 35 | Serve una resistenza da 10 kΩ verso 3,3 V (non ha il pull-up interno) |

I pin 18, 19 e 23 sono condivisi con la microSD, quindi **la SD non si usa**: le risorse stanno nella flash.
Alternativa, se servirà la SD: un modulo PCF8574 collegato all'I2C (25/32) che gestisce tutti i tasti.

### Da comprare

- [ ] 7 switch meccanici + 7 keycap (meglio da 1u)
- [ ] Speaker 8 Ω, 1–2 W, con connettore compatibile
- [ ] Resistenza da 10 kΩ, cavetti e Dupont
- [ ] Filamento o servizio di stampa 3D per la scocca

---

## 3. Tecnologie (deciso)

| Cosa | Strumento |
|---|---|
| Linguaggio | C++ |
| Build | PlatformIO (VS Code) |
| Grafica | LovyanGFX |
| Simulatore PC | LovyanGFX + SDL2: lo stesso codice gira in una finestra, si gioca con la tastiera |
| Pixel art | Aseprite o Piskel → PNG |
| Mappe | Tiled → JSON |
| Storia e dialoghi | File di testo `story/*.story`, compilati in bytecode durante la build |
| Stile dei dialoghi | Box e voci "alla Undertale/Deltarune" (suoni sintetizzati, originali) |
| Conversione risorse | Script Python in `tools/` (da PNG/JSON a dati C) |
| Salvataggi | NVS (`Preferences`) sull'ESP32, file sul PC |

---

## 4. Architettura del codice

```
game/
├── platformio.ini          # due ambienti: [esp32] e [native] (simulatore PC)
├── src/
│   ├── platform/           # l'unica parte diversa tra ESP32 e PC
│   │   ├── esp32/          #   display, tasti, audio, salvataggio
│   │   └── pc/             #   finestra SDL, tastiera, audio PC, file
│   ├── engine/             # motore generico, senza nulla di specifico della storia
│   │   ├── game_loop       #   ciclo a tempo fisso (30 Hz logica)
│   │   ├── input           #   antirimbalzo, "appena premuto"/"tenuto"
│   │   ├── renderer        #   disegno a fasce 480×32, DMA
│   │   ├── tilemap         #   mappe a tile 32×32, collisioni
│   │   ├── sprite          #   animazioni a fotogrammi
│   │   ├── text            #   font pixel con lettere accentate, box dialoghi
│   │   ├── scene           #   gestione delle scene/stanze e delle transizioni
│   │   └── save            #   flag e progressi
│   ├── game/               # TOMMI.exe: stanze, personaggi, dialoghi, enigmi
│   └── companion/          # occhi del gatto, umori, comportamenti
├── assets/                 # sorgenti: PNG, mappe Tiled, suoni
├── tools/                  # script di conversione delle risorse
└── docs/                   # questo piano, trama, design degli enigmi
```

**Regola d'oro:** `engine/`, `game/` e `companion/` non sanno se girano sull'ESP32 o sul PC.
Solo `platform/` lo sa.

### Concetti del motore

- **Scena**: una stanza o una schermata (titolo, menu, stanza, companion). Ha `enter()`, `update()`, `draw()` ed `exit()`.
- **Flag**: interruttori sì/no e contatori salvati (`ha_parlato_col_gatto`, `scelta_capitolo2 = 1`…). Guidano la storia e la memoria del gatto.
- **Script di eventi**: sequenze semplici del tipo "mostra dialogo → aspetta → muovi personaggio → imposta flag", per evitare di scrivere codice ad hoc per ogni scena.

---

## 5. Contenuto del gioco (perimetro)

Per restare realistici:

| Elemento | Quantità indicativa |
|---|---|
| Ambienti / stanze | 6–8 piccoli |
| Personaggi con dialoghi | 4–6 + il gatto |
| Enigmi | 3–5 (deduzione, contraddizioni, indizi nascosti) |
| Scelte che contano | 2–3, ricordate anche dal gatto |
| Finali | 1 principale (+ eventuale variante) |
| Brani musicali | 2–4 brevi in loop |
| Durata | 20–40 minuti |

La sceneggiatura (v1.2, *The Unwritten Name*) è in [`docs/STORIA.md`](STORIA.md), già adattata alla scheda ESP32-32E.

---

## 6. Tappe, passo per passo

> Il dettaglio di come si costruisce il gioco (fasi B–D) è in [`product-spec.md`](product-spec.md), [`technical-spec.md`](technical-spec.md) e [`roadmap.md`](roadmap.md).

Ogni tappa ha un **"fatto quando"**: non si passa alla successiva finché non è soddisfatto.

### Fase A — Fondamenta

| # | Tappa | Fatto quando |
|---|---|---|
| A1 | Struttura del progetto + simulatore PC | Si apre una finestra 480×320 sul PC con un quadrato che si muove con le frecce |
| A2 | Primo avvio sulla scheda | Lo stesso codice gira sul display; colori e rotazione corretti; fps misurati |
| A3 | Tasti fisici | I 7 switch collegati e letti senza rimbalzi; touch calibrato |

### Fase B — Motore

| # | Tappa | Fatto quando |
|---|---|---|
| B1 | Game loop + scene | Si passa da schermata titolo a stanza con dissolvenza |
| B2 | Tilemap + personaggio | Tommi cammina in una stanza disegnata con Tiled, con collisioni e animazione |
| B3 | Dialoghi | Box con testo lettera per lettera, accenti, ritratti, scelte multiple |
| B4 | Interazioni + flag + salvataggio | Parli con un personaggio, la scelta viene ricordata anche dopo il riavvio |
| B5 | Audio | Effetti sonori (passi, testo, conferma) e una musica in loop |

### Fase C — Prototipo verticale

| # | Tappa | Fatto quando |
|---|---|---|
| C1 | Una stanza completa | Una stanza "vera" con un personaggio, un dialogo e un enigma risolvibile dall'inizio alla fine |
| C2 | Companion prototipo | Occhi del gatto con almeno 5 espressioni, ammiccamento e reazione ai tasti |

> Qui ci fermiamo e verifichiamo: fluidità, memoria libera, spazio in flash. Se qualcosa non va, si corregge **prima** di produrre i contenuti.

### Fase D — Storia e contenuti

| # | Tappa | Fatto quando |
|---|---|---|
| D1 | Trama + personaggi + enigmi su carta | `docs/STORIA.md` completo: capitoli, dialoghi chiave, soluzioni, finale |
| D2 | Pixel art definitiva | Tileset, sprite dei personaggi, ritratti e schermata titolo |
| D3 | Tutte le stanze | Il gioco è giocabile dall'inizio alla fine |
| D4 | Finale + sblocco Companion | Dopo i titoli di coda, la console passa per sempre alla modalità gatto |
| D5 | Companion completo | Umori, comportamenti autonomi, messaggi nascosti, memoria delle scelte |

### Fase E — Oggetto fisico

| # | Tappa | Fatto quando |
|---|---|---|
| E1 | Scocca 3D | Modello con orecchie, inclinazione, fori 14×14 mm per gli switch e spazio per lo speaker |
| E2 | Montaggio | Tutto dentro la scocca, funziona solo con il cavo USB-C |

### Fase F — Rifinitura

| # | Tappa | Fatto quando |
|---|---|---|
| F1 | Playtest completo | Qualcun altro (non Tommi!) lo finisce senza aiuto |
| F2 | Confezione | Pronto da regalare 🎁 |

---

## 7. Decisioni ancora aperte

- [x] Data del compleanno: **17 novembre**, Tommi compie **25 anni** (riferimento per il calendario delle tappe)
- [x] Trama, personaggi e finale → `docs/STORIA.md` (v1.2, 30–45 minuti)
- [ ] Stile grafico preciso (palette, dimensione dei personaggi)
- [ ] Nome e aspetto del gatto
- [x] Design della scocca → [`hardware/case/`](../hardware/case/README.md)
