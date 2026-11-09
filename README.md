<img src="assets/icon.svg" width="64" height="64" alt="">

# TOMMI.exe

Mini console ESP32 con un'avventura pixel art fatta per Tommi. Quando la storia
finisce, il gatto del gioco resta a vivere sullo schermo.

## Cosa serve

- [PlatformIO](https://platformio.org/) (`pio`)
- SDL2 trovabile da `pkg-config`, per il simulatore e i test
- [uv](https://docs.astral.sh/uv/): prima di ogni build `scripts/prebuild.py`
  converte `assets/` e `story/` in `src/generated/` con gli script di `tools/`

## Avvio

```sh
pio run -e native -t exec              # simulatore PC
pio run -e native -t exec -a --fresh   # dal prologo, ignorando save.bin
pio run -e esp32 -t upload             # scheda ESP32-32E 4" via USB
pio run -e esp32_usb -t upload         # scheda senza tasti, comandi dal PC
pio device monitor -e esp32            # log seriale
```

Nel simulatore: frecce = D-pad, Z/Spazio = A, X/Backspace = B, Invio/Esc = MENU,
Ctrl+1…6 = zoom. Il salvataggio è `save.bin` nella cartella da cui parte il
gioco; per ricominciare basta cancellarlo. Per la scheda senza switch vedi
[`docs/prova-scheda.md`](docs/prova-scheda.md).

## Test

```sh
pio test -e test                          # motore, storia, stanze (Unity, senza finestra)
uv run --project tools pytest -q tools/tests  # conversione risorse e compilatore delle storie
```

Con `TOMMI_FRAMES=<cartella>` i test di scena salvano i fotogrammi in PPM, utile
per guardare una stanza senza aprire il simulatore.

## Struttura

| Cartella | Contenuto |
|---|---|
| `src/platform/` | l'unica parte che cambia fra ESP32, PC (SDL) e piattaforma finta dei test |
| `src/engine/` | motore generico: rendering a fasce, stanze, dialoghi, VM degli script, salvataggi, audio |
| `src/game/` | stanze, scenografie, scene speciali e companion |
| `story/` | dialoghi e logica in `.story`, flag e contatori in `defs.toml` |
| `assets/` | PNG, mappe Tiled, font, musiche e suoni: le sorgenti del gioco |
| `art_src/` | originali e prompt della grafica, con gli script che producono i PNG in `assets/` |
| `tools/` | convertitori Python (immagini, mappe, font, audio, `storyc.py`) e strumenti di sviluppo |
| `test/` | test Unity, uno per cartella |
| `hardware/case/` | scocca 3D parametrica, file da stampare in `out/` ([istruzioni](hardware/case/README.md)) |

## Documenti

- [`docs/PIANO.md`](docs/PIANO.md): hardware, pin e tappe del progetto
- [`docs/STORIA.md`](docs/STORIA.md): sceneggiatura completa
- [`docs/ricordi.md`](docs/ricordi.md): i ricordi veri da cui nascono stanze e battute
- [`docs/piano-espansione.md`](docs/piano-espansione.md): quattro memorie, enigmi nuovi ed extra
- [`docs/product-spec.md`](docs/product-spec.md), [`docs/technical-spec.md`](docs/technical-spec.md): cosa fa il gioco e come è fatto
- [`docs/bytecode.md`](docs/bytecode.md): formato compilato degli script
- [`docs/object-dialogue.md`](docs/object-dialogue.md): battute per le riletture degli oggetti
- [`docs/roadmap.md`](docs/roadmap.md): ordine in cui è stato costruito il gioco
- [`docs/playtest.md`](docs/playtest.md): percorso completo e soluzioni, per provarlo
- [`docs/prova-scheda.md`](docs/prova-scheda.md): prima prova sulla scheda
