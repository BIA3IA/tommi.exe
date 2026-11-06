# AULA / La lezione che non era la nostra

Scenografia originale generata con la skill `imagegen` e il tool integrato.
Il prompt esatto è in `prompts.json`, l'atlante RGBA originale 1536×1024 è in
`originals/props.png`. Nessuna nuova dipendenza. `process.py` ritaglia gli otto
prop, rende binario l'alpha (soglia 128), ridimensiona nearest-neighbor e
quantizza senza dithering a 24 colori. Conserva il canale alpha originale.
Il telaio della porta marca solo il varco AULA; nel HUB gli altri passaggi sono
aperture senza ante, come richiesto dal successivo feedback del proprietario.

```sh
uv run --project tools python art_src/aula/process.py
uv run --project tools python tools/build_assets.py
```

La mappa usa `ground` e `objects`, il tileset esistente e collisioni rettangolari
`wall` per i mobili. Corridoio centrale x=192..287, passaggi laterali x=32..63
e x=416..447. La parete frontale ha collisione (32,32,416,24). Fra i banchi restano 16 pixel; il test cammina con l'impronta reale
dei piedi del gioco, dall'ingresso fino a ogni punto di interazione. Le etichette
1L..4R sono relative a chi guarda la cattedra: L è a sinistra dello schermo.
La penultima fila a destra è quindi `aula_desk_3R`.

Ogni fila ha due gruppi di tre banchi separati, ciascuno con monitor e tastiera:
24 postazioni visibili in tutto. In ciascun gruppo solo il PC accanto al
corridoio centrale è collegato e contrassegnato da forma e puntino. Gli altri
16 PC mostrano un cavo staccato e rispondono con `aula_unplugged_pc`, senza
accendere il PC vicino o far avanzare la sequenza. Le otto aree attive sono
larghe 40 pixel: x=152 a sinistra, x=288 a destra. Le collisioni conservano
l'impronta dell'intero gruppo: le fessure fra i tre piccoli banchi sono visive.

| Oggetto / script | Rettangolo x,y,w,h | Punto di lettura x,y / direzione |
| --- | --- | --- |
| `aula_projector` | 192,0,96,48 | 240,72 / su |
| `aula_lectern` | 128,56,64,32 | 160,102 / su |
| `aula_sign` | 288,288,128,32 | 336,284 / giù |
| `aula_poster` | 300,0,76,48 | 338,72 / su |
| `aula_desk_1L` | 152,96,40,32 | 214,118 / sinistra |
| `aula_desk_1R` | 288,96,40,32 | 266,118 / destra |
| `aula_desk_2L` | 152,144,40,32 | 214,166 / sinistra |
| `aula_desk_2R` | 288,144,40,32 | 266,166 / destra |
| `aula_desk_3L` | 152,192,40,32 | 214,214 / sinistra |
| `aula_desk_3R` | 288,192,40,32 | 266,214 / destra |
| `aula_desk_4L` | 152,240,40,32 | 214,262 / sinistra |
| `aula_desk_4R` | 288,240,40,32 | 266,262 / destra |
| `aula_bia` / `bia_aula` | punto 264,280 | 264,306 / su |
| `cat` / `cat_interact` | punto 392,80 | 360,80 / destra |

Ogni banco ha collisione a x,y+8,128,24; la cattedra a 128,64,64,24.
`from_hub` è a (240,280), dentro il trigger `aula_arrival` (208,264,64,32),
`once=true`, visibile finché `!seen_aula_arrival`. La porta in fondo conserva
pavimento continuo: `to_hub` (224,304,32,16) porta a `HUB from_aula` (176,88).
Il gatto è stato spostato dal fondo alla zona della cattedra dopo che il test
di cammino ha mostrato che stringeva il passaggio est. Bia parte dal fondo
del corridoio centrale, a destra di Tommi: anche la sagoma visibile dello sprite
resta fra i banchi, senza sovrapporsi ai mobili o alla parete laterale.

| Asset `aula_*.png` | Dimensioni | Posizione |
| --- | --- | --- |
| `desk` | 128×32 | La parte bassa alimenta 24 banchi da 40×32, tre per gruppo |
| `projector` | 96×48 | 192,0 |
| `lectern` | 64×32 | 128,56 |
| `clock` | 32×32 | 400,12 |
| `window` | 32×64 (righe 0..39 e 55..62) | 36,4 |
| `board` | 96×40 | 76,8 |
| `poster` | 76×48, disegnato in codice (lo sprite non è più usato) | 300,5 |
| `exit` | 32×32 | 224,288 |

`draw_aula_background(canvas, const AulaState&)` legge otto booleani `pc_on`,
in ordine 1L,1R,2L,2R,3L,3R,4L,4R, tutti spenti di default e collegati
ai flag dell'enigma da StoryRoom. Ogni schermo attivo è largo 28 pixel e alto 5,
a x=158 per il gruppo sinistro o x=294 per il destro, y della fila+2.
Accendere un PC cambia solo quei 140 pixel. Le forme e i puntini da 9×9 pixel
restano visibili sia a schermo spento sia acceso. La musica della stanza è `aula`.

Il fondale non alloca memoria, framebuffer o cache. I prop vengono ritagliati
alla fascia da `draw_image`; banchi, etichette e pavimento usano `Canvas::touches`.
I banchi riutilizzano un ritaglio 40×18 dell'immagine originale e monitor
disegnati con le primitive Canvas; le 24 istanze visitano 17.280 pixel indicizzati
per fotogramma. Non servono nuovi PNG o palette per moltiplicare le postazioni.
Le misure di memoria e i log più sotto appartengono alla verifica originaria;
non sono una nuova misura della build corrente. Nessuna misura FPS hardware.

Snapshot generati dallo stesso rendering a fasce del gioco con `TOMMI_FRAMES`:

```sh
mkdir -p /tmp/tommi-aula-frames
TOMMI_FRAMES=/tmp/tommi-aula-frames pio test -e test \
  -f test_story_aula -f test_aula_scenery -f test_hub_scenery \
  -f test_hub_library_visuals
uv run --project tools python - <<'PY'
from pathlib import Path
from PIL import Image
for path in Path('/tmp/tommi-aula-frames').glob('*.ppm'):
    if path.name.startswith('aula_'):
        target = Path('art_src/aula/after')
    elif path.name.startswith('hub_'):
        target = Path('art_src/hub/after')
    else:
        continue
    Image.open(path).save(target / (path.stem + '.png'))
PY
```

`after/aula_arrival.png` mostra l'arrivo con dialogo; `aula_room.png` la stanza
libera; `aula_desk_dialogue.png` il dialogo di un banco; `aula_scenery_off.png`
e `aula_scenery_on.png` il fondale nei due stati. Nel HUB sono documentati
0/4 e 4/4, con e senza dialogo. I PNG sono ispezionati alla risoluzione finale.

I test verificano otto schermi indipendenti, tutte le 256 combinazioni di PC
con fasce da 32/64/320 pixel, cammino reale e script esatto di tutti i 14 punti,
arrivo una volta sola, uscita e spawn di ritorno, porta HUB chiusa prima di
`memory_2` e aperta dopo. I test HUB coprono tutti i 16 stati dei sigilli,
contatore, soglie, pausa e rientro.

La working tree è condivisa: le misure complessive comprendono modifiche
concorrenti a storia e motore. Baseline prima del task: Flash 997.829/3.145.728
byte (31,7%). I risultati finali e il delta sono in fondo a questo documento.

## Verifica finale e consegna (6 novembre 2026)

Build isolate con `PLATFORMIO_BUILD_DIR=/tmp/tommi-aula-build`: evita che gli
altri `pio test -e test` concorrenti riscrivano lo stesso eseguibile. Le prime
prove condivise avevano mostrato proprio un `Permission denied` sull'eseguibile
in corso di link. Nessun file degli altri agenti è stato corretto per questo.

- `pio test -e test`, con `TOMMI_FRAMES` e directory di build separata:
  riepilogo esatto **287 test cases: 1 failed, 285 succeeded**, 151,152 s.
  Tutte le suite di HUB/AULA e grafica passano. L'unico fallimento è
  `test_story_journey/test_story_journey.cpp:170`: attende `memory_3=1`, ma
  `observer_monitors` ora richiede `observer_mana` e il test del viaggio non
  risolve ancora il nuovo impianto. Dopo l'assert il processo termina con SIGHUP.
  `story/observer.story` e il test del viaggio appartengono al lavoro concorrente.
- Verifica mirata finale delle sei suite HUB/AULA/visuali: **26/26 passati**,
  14,235 s, nella directory isolata. Log `verification/focused-tests.log`.
- `uv run --project tools pytest -q tools/tests`: **200 passati**, 15,24 s.
- `pio run -e native`: **riuscito**, 33,993 s nella build isolata iniziale.
  Ricontrollo incrementale finale riuscito in 1,885 s.
  Il warning `-Wsequence-point` è in LovyanGFX SDL, `Panel_sdl.inl:116`.
- `pio run -e esp32 -j 2`: **riuscito**, 23,439 s. La prima compilazione
  parallela dei tre ambienti aveva terminato cc1plus; il limite a due job ha
  completato la build. Nessuna modifica al toolchain o alle dipendenze.
- `git diff --check`: **riuscito**.

Log completi in `verification/`, compresa la baseline ESP32. Il conteggio
PlatformIO del test completo è riportato letteralmente: oltre ai casi Unity,
il fallimento della suite produce anche l'errore del processo.

| Budget working tree condivisa | Prima | Dopo | Delta |
| --- | ---: | ---: | ---: |
| Flash / 3.145.728 | 997.829 (31,7%) | 1.056.577 (33,6%) | +58.748 byte |
| RAM / 327.680 | 54.544 | 55.096 | +552 byte |

Il delta include storia, follower, Biblioteca, Stazione e Osservatore concorrenti,
quindi non è attribuibile al solo task. Gli otto PNG AULA costano 20.524 byte di
pixel e palette; porta alta e scrivania HUB 6.478 byte: **27.002 byte** attribuibili
ai dieci nuovi PNG, prima di descrittori/nomi. L'object file ESP32 di
`aula_scenery` contiene 1.524 byte di codice e zero data/bss. Il HUB ridisegnato
visita al massimo 41.216 pixel indicizzati per fotogramma. Nessun framebuffer,
cache o allocazione aggiunta. Non verificati display ESP32 fisico e FPS hardware.

Revisione locale avversariale con `find-bugs`: letti completamente i renderer
HUB/AULA, header, mappe (tutti gli oggetti e i tile), pipeline Python, prompt,
README e suite nuove/modificate del task, oltre ai pochi agganci AULA/quarta
memoria in StoryRoom e al renderer immagini. Ispezionati tutti i dieci PNG nuovi
e gli snapshot finali a 480×320, inclusi stati 0/4, 4/4, arrivo/dialogo AULA,
monitor accesi e dialogo G5. Nessun problema significativo nel perimetro.
Controllati stato dei flag, limiti degli array/coordinate, collisioni, alpha,
palette, purezza e rendering a fasce; nessuna mutazione di stato nel disegno.
Input esterni, query, auth, CSRF, crittografia, segreti e rete non sono coinvolti.
Restano il fallimento concorrente del viaggio e la verifica hardware sopra.

File del task, inclusi quelli che possono essere stati integrati dall'orchestratore
mentre il lavoro era in corso:

- `assets/maps/AULA.tmj`, `assets/maps/HUB.tmj`;
- `src/game/aula_scenery.cpp/.h`, `src/game/hub_scenery.cpp/.h`;
- `src/game/story_room.cpp/.h`: solo wiring AULA, musica `memory` e passaggio
  aggiuntivo di `memory_aula` al disegno HUB, autorizzato esplicitamente;
- otto `assets/images/aula_*.png`, `hub_final_door.png`, `hub_desk.png`;
  rimosso il PNG intermedio `hub_aula_door.png`, sostituito dall'apertura;
- `art_src/aula/`, aggiunte in `art_src/hub/` e snapshot aggiornati;
- nuove suite `test_aula_scenery`, `test_story_aula`, `test_hub_collisions`;
- modifiche HUB in `test_hub_scenery`, `test_hub_library_visuals`,
  `test_story_visuals` (nuove coordinate G5 e area confrontata durante il dialogo).

Non ho modificato story, STORIA.md o sorgenti degli altri agenti, né eseguito
comandi Git mutanti. Le modifiche rimangono disponibili per la revisione.

Suggerimenti, senza operazioni Git:

- Branch: `feat/aula-hub-scenery`
- Conventional Commit: `feat(game): add aula scenery and redesign hub passages`
- Titolo PR: `Aggiunge l'AULA e ridisegna porta, passaggi e collisioni del HUB`

Descrizione PR pronta da incollare:

> Aggiunge l'aula del primo bacio con quattro file di PC, corridoio centrale,
> arrivo/uscita, tutti i punti interattivi e prop originali. Il renderer espone
> otto schermi indipendenti, ancora spenti nel gioco, per il successivo enigma.
>
> Il HUB mostra quattro sigilli e il contatore 0/4..4/4. La porta finale è alta,
> i sigilli stanno sulle pareti ai lati e gli altri passaggi sono aperture con
> barriere rimovibili. Sistemati scrivania, specchio e cavi del G5; i prop sul
> pavimento hanno collisioni complete. Panca, cuscino e ciotola conservano la grafica.
>
> Verifica: suite HUB/AULA e visuali passate; 200 test Python passati; build
> PC/ESP32 riuscite; Flash 33,6%. La suite completa ha un fallimento nel test
> del viaggio, ancora da aggiornare al nuovo impianto dell'Osservatore concorrente.
> Snapshot, coordinate, pipeline e log in art_src/aula e art_src/hub.
