<p align="center">
  <img src="assets/icon.png" width="192" height="96" alt="Occhi e naso del companion">
</p>

<h1 align="center">TOMMI.exe</h1>

<p align="center">
  Un'avventura pixel art fatta per Tommi.<br>
  Quando la storia finisce, il gatto resta a vivere sullo schermo.
</p>

<p align="center">
  <a href="#avvio-rapido">Provalo su PC</a> ·
  <a href="#comandi">Comandi</a> ·
  <a href="#console-esp32">Console ESP32</a> ·
  <a href="#sviluppo">Sviluppo</a> ·
  <a href="#documenti">Documenti</a>
</p>

---

Il gioco gira su una mini console ESP32 con schermo da 4" e sul simulatore PC.
Si esplorano stanze, si parla con i personaggi e si risolvono enigmi. Dopo il
finale rimane il companion, un gatto da accarezzare e tenere sulla scrivania.

| | |
|:---:|:---:|
| ![Il prologo: la console segnala un errore e nel buio si aprono due occhi arancioni che chiamano Tommi](docs/images/prologo.webp) | ![La Stanza di Mezzo: il gatto accoglie Tommi e gli spiega dov'è la porta](docs/images/stanza-di-mezzo.webp) |
| Si accende male. | Il padrone di casa. |
| ![La Biblioteca: scaffali, leggii con le lettere, il bibliotecario, Tommi e un gatto](docs/images/biblioteca.webp) | ![Il companion: gli occhi del gatto seguono il dito, si chiudono e poi lui si dichiara leggermente annoiato](docs/images/gatto.webp) |
| La Biblioteca. | Il gatto, quando resta. |

Sono fotogrammi del gioco vero, a 480×320. Il resto della storia non si
anticipa.

## Avvio rapido

Servono [PlatformIO](https://platformio.org/), [uv](https://docs.astral.sh/uv/)
e SDL2 disponibile tramite `pkg-config`. Dalla radice del progetto:

```sh
pio run -e native -t exec
```

Per ripartire dal prologo ignorando il salvataggio:

```sh
pio run -e native -t exec -a --fresh
```

Il primo nuovo checkpoint può sovrascrivere il salvataggio precedente.
Per conservarlo, copiare prima `save.bin`.

Il simulatore salva in `save.bin`, nella cartella da cui parte il gioco.
Per azzerare il salvataggio basta eliminare quel file.

## Comandi

| Nel gioco | Tastiera PC |
|---|---|
| D-pad | Frecce |
| A | Z / Spazio |
| B | X / Backspace |
| MENU | Invio / Esc |
| Zoom | Ctrl + 1…6 |

A interagisce e fa avanzare una pagina di dialogo completa; B mostra subito
tutto il testo della pagina. MENU apre la pausa nelle stanze esplorabili,
anche durante dialoghi e scelte. La pausa contiene oggetti raccolti, audio
e `DEEP SLEEP` con conferma.

Il touch affianca i tasti: tieni il dito sullo schermo o trascinalo
per far camminare Tommi verso il punto; al rilascio si ferma. Un tocco breve
vale A. Le scelte si toccano direttamente e le frecce a destra scorrono le
liste lunghe. MENU e B si usano dai tasti fisici; B mostra subito la pagina
di dialogo o torna indietro nella pausa.

DISEGNI, nella pausa e nel menu del companion, apre un album di otto post-it
rosa. Si disegna in nero, con penna e gomma; SALVA conserva il foglio.
I pulsanti rispondono appena il dito li tocca; con i tasti, le frecce
spostano la cornice bianca da un pulsante all'altro e A lo preme.
PULISCI, l'uscita con modifiche e l'eliminazione chiedono conferma. Nell'HUB
Bia può chiedere un gatto disegnato a mano: è una quest facoltativa.
L'album rimane anche rigiocando la storia. Sul PC i fogli sono i file
`postit-0.bin` … `postit-7.bin` accanto al salvataggio.

Nel companion, A fa parlare il gatto e B lo accarezza. Il mouse nel simulatore
funziona come il touch: il gatto segue il dito, reagisce alle carezze sugli
occhi e ai giri attorno al muso. Il menu permette anche di tornare nelle stanze
o rigiocare la storia, conservando nome del gatto e preferenza audio.

Il sonno automatico riduce la luminosità dopo dieci minuti senza interazioni,
salvo quando viene rilevato il caricatore. `DEEP SLEEP` addormenta la scheda:
si riprende dall'ultimo checkpoint tenendo premuto MENU per tre secondi.
Nel simulatore questa voce chiude il programma.

## Console ESP32

<p align="center">
  <img src="hardware/case/preview/isometrica.png" width="640" alt="Anteprima 3D della scocca con orecchie da gatto, croce direzionale e tasti A, B e MENU">
</p>

La console usa una scheda ESP32-32E con display da 4" e una scocca stampabile
in 3D con orecchie da gatto. Il modello della scocca è un prototipo:
quote e montaggio da verificare sono descritti nelle
[istruzioni di stampa](hardware/case/README.md).

```sh
pio run -e esp32 -t upload       # carica il gioco via USB
pio device monitor -e esp32      # apre il log seriale
```

Per provare la scheda senza tasti fisici, con i comandi dal PC:

```sh
pio run -e esp32_usb -t upload
```

La [guida hardware](docs/hardware.md) descrive pin, caricamento del firmware,
comandi USB e gestione del sonno. Scocca e componenti sono nel
[manuale di montaggio](hardware/case/README.md).

## Sviluppo

Prima di ogni build, `scripts/prebuild.py` converte automaticamente le risorse
di `assets/` e gli script di `story/` in sorgenti C++ dentro `src/generated/`.
I convertitori Python sono in `tools/` e vengono eseguiti tramite `uv`.

### Test

```sh
# Motore, storia e stanze: test Unity senza finestra
pio test -e test

# Convertitori delle risorse e compilatore delle storie
uv run --project tools pytest -q tools/tests
```

Con `TOMMI_FRAMES=<cartella>` i test di scena salvano i fotogrammi in PPM,
per guardare una stanza senza aprire il simulatore.

### Struttura del progetto

| Cartella | Contenuto |
|---|---|
| `src/platform/` | Piattaforme ESP32, PC con SDL e piattaforma finta per i test |
| `src/engine/` | Rendering a fasce, stanze, dialoghi, VM degli script, salvataggi e audio |
| `src/game/` | Stanze, scenografie, scene speciali e companion |
| `story/` | Dialoghi e logica in `.story`; personaggi, flag e contatori in `defs.toml` |
| `assets/` | Immagini PNG, mappe Tiled, font, musiche e suoni |
| `tools/` | Convertitori Python e strumenti di sviluppo |
| `test/` | Test Unity, uno per cartella |
| `hardware/case/` | Scocca 3D parametrica, anteprime e file da stampare in `out/` |

## Documenti

| Guida | Contenuto |
|---|---|
| [Architettura e contenuti](docs/technical-spec.md) | Motore, risorse, script, salvataggi e test |
| [Hardware e firmware](docs/hardware.md) | Pin, periferiche, caricamento e comandi USB |
| [Scocca 3D](hardware/case/README.md) | Modello parametrico, stampa e montaggio |
| [Bytecode](docs/bytecode.md) | Formato compilato degli script |
