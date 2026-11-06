# STATION / memoria II

Pixel art originale prodotta con la skill imagegen e il tool integrato. Gli
originali trasparenti sono in `originals/`, i 14 prompt esatti in `prompts.json`;
`props.png` mostra i PNG finali ingranditi. Nessuna API o dipendenza aggiunta.

## Impronte e scena

`assets/maps/STATION.tmj` è invariata, così come tutti gli script, gli attori,
le collisioni, gli spawn e i punti d'interazione. I PNG interattivi hanno le
dimensioni dei rispettivi oggetti della mappa; le decorazioni non aggiungono
solidi. Legno e rame riprendono il HUB, con ombre prugna e vetri teal. Il centro
resta libero e scuro per dare contrasto ai personaggi.

| PNG in `assets/images/` | Posizione x,y | Dimensioni | Contenuto |
| --- | --- | --- | --- |
| `station_board.png` | 64,32 / 192,32 / 320,32 | 96×32 | Tabellone in rame, riutilizzato per MILANO / ZÜRICH / MILANO |
| `station_clock.png` | 96,64 / 224,64 / 352,64 | 32×32 | Quadrante chiaro e cornice in ottone; lancette nel codice |
| `station_bench.png` | 32,96 | 32×64 | Panchina vuota verticale in legno e ferro |
| `station_lost_property.png` | 32,224 | 32×32 | Scaffale con ombrello, guanto e collare con medaglietta |
| `station_puddle.png` | 64,256 | 32×32 | Acqua con riflessi ambrati e increspature teal |
| `station_table.png` | 224,224 | 32×32 | Tavolino vuoto; carta rosa disegnata sopra dal codice |
| `station_terminal.png` | 416,96 | 32×32 | CRT meteo con nuvola/pioggia e pulsanti |
| `station_ticket.png` | 416,128 | 32×32 | Biglietteria con fessura e biglietto |
| `station_vending.png` | 416,160 | 32×32 | Distributore di snack, vetro e pulsante |
| `station_shop.png` | 352,224, ingombro interattivo | 96×64 | Vetrina con due vecchi computer, RAM e SSD; centro libero |
| `station_stairs.png` | 0,160 | 32×64 | Scala d'uscita senza barriera verticale |
| `station_lamp.png` | 48,66 / 166,66 / 294,66 / 400,66 | 16×24 | Applique ambrata, riutilizzata quattro volte |
| `station_poster.png` | 3,108 / 453,236 | 24×32 | Poster ferroviario con montagna e lago |
| `station_timetable.png` | 453,112 | 24×32 | Orario cartaceo in cornice |

La vetrina conserva la sagoma visiva precedente, da y=198 a y=288, per includere
la testa di Bia (i piedi restano a 400,262). Il PNG 96×64 viene diviso in una
cimasa di 12 righe a y=198 e una base di 52 righe a y=236, col vetro intermedio
disegnato con primitive. Il primo snapshot aveva una traversa sul corpo di Bia:
questa disposizione la elimina senza ingrandire il PNG né cambiare la mappa.

Pavimento bagnato, riflessi attenuati, rotaie, traversine e linea gialla sono
primitive. Quattro coni di luce usano pochi gradini opachi. Le scritte dei
cartelli restano font del gioco. Gli orologi mostrano 17:11; dopo la soluzione
solo quello centrale muove la lancetta dei secondi, lasciando leggibile l'ora
ricordata. Pioggia, attenuazione in 90 tick, arrivo del treno in 72 tick e apertura
porte in 18 tick sono invariati. Il treno aggiunge ruote, giunti e riflessi ai
finestrini; il suo disegno resta confinato nella striscia superiore.

## Conversione e costo

Dalla radice:

```sh
uv run --project tools python art_src/station/process.py
uv run --project tools python tools/build_assets.py
```

Stesso pipeline del HUB: alpha binario alla soglia 128, ritaglio del bounding
box, nearest-neighbor, quantizzazione a 24 colori senza dithering, incollaggio
sul canvas trasparente finale. Le palette RGB565 effettive contano 14–23 colori.
Tutti i PNG finali hanno solo alpha 0 o 255; `tools/images.py` li valida.
L'indice 0 viene saltato da `engine::draw_image`, che legge soltanto le righe
della fascia corrente.

Pixel e palette: 22.962 byte. I 14 descrittori immagini ESP32 aggiungono 448 byte,
per 23.410 byte di simboli immagini, esclusi stringhe e lookup condiviso.
L'object `station_effects.cpp.o` passa da 3.430 a 4.107 byte (+677).
La componente misurata attribuibile alla stazione è quindi +24.087 byte,
più nomi, lookup e allineamenti del linker. Nessun nuovo buffer o allocazione;
32.512 pixel indicizzati visitati per fotogramma, contando tutti i riusi.
Lancette, riflessi, luci e pioggia saltano le fasce non interessate.

Build ESP32 iniziale della working tree: Flash 916.085/3.145.728 byte (29,1%),
RAM 54.544/327.680 byte (16,6%). Build finale misurata: Flash 953.853 byte
(30,3%), RAM 54.544 byte. Delta complessivo +37.768 byte Flash, +0 byte RAM:
include anche il lavoro concorrente sull'OBSERVER e non è il delta della sola
stazione. Nessuna misura FPS o prova su display fisico.

## Snapshot prima/dopo

16 PNG 480×320 per cartella in `before/` e `after/`, prodotti con `TOMMI_FRAMES`
usando il renderer a fasce, convertiti dai PPM con Pillow e ispezionati.

- `station_arrival.png`: scena d'arrivo, dialogo aperto.
- `station_room.png`, `station_rain_room.png`: stanza con personaggi e pioggia.
- `station_clock_dialogue.png`: dialogo sull'ora ferma.
- `station_solved.png`: subito dopo la soluzione; `station_return_table.png`:
  rientro calmo e asciutto, giocatore davanti al tavolino.
- `station_effects_rain.png`, `station_effects_dry.png`: scenografia isolata.
- `station_effects_train_arriving.png`, `station_effects_train_closed.png`,
  `station_effects_train.png`: arrivo, fermata e porte aperte.
- `station_cards_choice.png`, `station_ticket_choice.png`: menu sovrapposti.
- `station_exit.png`: accesso alla scala.
- `station_kuromi_dialogue.png`, `station_kuromi_left.png`: disegno durante
  l'interazione e stanza dopo averlo lasciato.

Riproduzione:

```sh
mkdir -p /tmp/tommi-station-frames
TOMMI_FRAMES=/tmp/tommi-station-frames pio test -e test \
  -f test_station_effects -f test_story_station
uv run --project tools python - <<'PY'
from pathlib import Path
from PIL import Image
for path in Path('/tmp/tommi-station-frames').glob('station_*.ppm'):
    Image.open(path).save(path.with_suffix('.png'))
PY
```

Limite del perimetro: Kuromi resta l'immagine originale mostrata dallo script
durante l'interazione, non un foglietto persistente sulla superficie del tavolo.
`StationEffects` riceve solo `solved`; non riceve `cat_drawing`,
`seen_station_exit` o `kuromi_kept`. La comparsa e rimozione persistente in base
ai flag richiedono un collegamento da `story_room.*`, esplicitamente escluso
dal task. Non sono stati aggiunti surrogati basati sui tempi, che mostrerebbero
il foglio anche dopo la raccolta. I disegni esistenti restano leggibili sopra
la scena e le scelte continuano a funzionare.

## Verifica del 6 novembre 2026

- `pio test -e test`: 220 casi, 219 passati, 1 saltato, 27 suite, 73,874 s.
  Il solo skip è `test_dump_voice_samples`, perché `TOMMI_FRAMES` non è impostata.
- Focus STATION con snapshot: 25/25 passati, 5,213 s.
- `uv run --project tools pytest -q tools/tests`: 200 passati, 1,81 s.
- `pio run -e native`: riuscito, 4,873 s, nessun warning.
- `pio run -e esp32`: riuscito, 8,381 s, nessun warning.
- `git diff --check` sui file del task: riuscito.
- Mappa STATION, story/station.story e station_effects.h invariati.

Una prova intermedia è fallita mentre `observer_effects.cpp` usava ancora PNG
non presenti nei generati. Dopo l'arrivo degli asset concorrenti tutte le
verifiche richieste sono riuscite; nessun file OBSERVER è stato modificato.
I test conservano pioggia deterministica, spegnimento graduale, solo orologio
centrale dinamico, porte e stato del treno, equivalenza delle fasce 32/64/320,
raggiungibilità di tutti gli oggetti, camminabilità e interazioni Kuromi.

Revisione avversariale locale con la skill find-bugs, limitata al diff del task:
letti completamente station_effects.cpp, process.py, prompts.json, le due suite
STATION e i PNG finali. Controllati limiti delle immagini, trasparenza, fasce,
stati e costi dei cicli. Nessun problema significativo oltre al limite Kuromi
esplicitato sopra. Nessun input esterno, query, autenticazione, sessione, rete
o crittografia coinvolti; injection, XSS, CSRF e disclosure non applicabili.

File del task: `src/game/station_effects.cpp`, 14 `assets/images/station_*.png`,
`art_src/station/`, `test/test_station_effects/test_station_effects.cpp`,
`test/test_story_station/test_story_station.cpp`. Il lavoro concorrente è
preservato; nessun comando Git mutante è stato eseguito.

Metadati suggeriti, senza pubblicazione:

- Branch: `feat/station-pixel-scenery`
- Conventional Commit: `feat(station): add original pixel art scenery`
- Titolo PR: `Decorate the rainy station with original pixel art`
- Descrizione PR pronta da incollare:

```text
Replace the station's rectangle props with 14 original pixel-art assets using
the HUB processing pipeline. Add warm lighting, wet-floor reflections, posters,
a timetable and detailed rails while preserving collision and interaction data.
Keep rain, the central clock and train/doors animated; record before/after scenes.
Persistent Kuromi placement still needs story_room flag plumbing outside this scope.

Validation: pio test -e test (219 passed, 1 optional snapshot test skipped),
200 Python tests, native and ESP32 builds. ESP32 working-tree flash is 30.3%;
the total +37,768-byte delta includes concurrent room work.
```
