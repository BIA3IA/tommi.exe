# AULA / La lezione che non era la nostra

Scenografia originale generata con la skill `imagegen` e il tool integrato.
Il prompt esatto è in `prompts.json`, l'atlante RGBA originale 1536×1024 è in
`originals/props.png`. Nessuna nuova dipendenza. `process.py` ritaglia gli otto
prop, rende binario l'alpha (soglia 128), ridimensiona nearest-neighbor e
quantizza senza dithering a 24 colori. Conserva il canale alpha originale.
Il telaio della porta è riutilizzato anche in `assets/images/hub_aula_door.png`.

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

| Oggetto / script | Rettangolo x,y,w,h | Punto di lettura x,y / direzione |
| --- | --- | --- |
| `aula_projector` | 192,0,96,48 | 240,72 / su |
| `aula_lectern` | 128,56,64,32 | 160,102 / su |
| `aula_sign` | 288,288,128,32 | 336,284 / giù |
| `aula_poster` | 448,192,32,48 | 432,220 / destra |
| `aula_desk_1L` | 64,96,128,32 | 214,118 / sinistra |
| `aula_desk_1R` | 288,96,128,32 | 266,118 / destra |
| `aula_desk_2L` | 64,144,128,32 | 214,166 / sinistra |
| `aula_desk_2R` | 288,144,128,32 | 266,166 / destra |
| `aula_desk_3L` | 64,192,128,32 | 214,214 / sinistra |
| `aula_desk_3R` | 288,192,128,32 | 266,214 / destra |
| `aula_desk_4L` | 64,240,128,32 | 214,262 / sinistra |
| `aula_desk_4R` | 288,240,128,32 | 266,262 / destra |
| `aula_bia` / `bia_aula` | punto 48,176 | 48,198 / su |
| `cat` / `cat_interact` | punto 384,80 | 352,80 / destra |

Ogni banco ha collisione a x,y+8,128,24; la cattedra a 128,64,64,24.
`from_hub` è a (240,280), dentro il trigger `aula_arrival` (208,264,64,32),
`once=true`, visibile finché `!seen_aula_arrival`. La porta in fondo conserva
pavimento continuo: `to_hub` (224,304,32,16) porta a `HUB from_aula` (176,88).
Il gatto è stato spostato dal fondo alla zona della cattedra dopo che il test
di cammino ha mostrato che stringeva il passaggio est. Bia non occupa il 3R.

| Asset `aula_*.png` | Dimensioni | Posizione |
| --- | --- | --- |
| `desk` | 128×32 | Otto istanze, coordinate dei banchi sopra |
| `projector` | 96×48 | 192,0 |
| `lectern` | 64×32 | 128,56 |
| `clock` | 32×32 | 352,12 |
| `window` | 32×64 | 0,80 |
| `board` | 96×40 | 64,8 |
| `poster` | 32×48 | 448,192 |
| `exit` | 32×32 | 224,288 |

`draw_aula_background(canvas, const AulaState&)` legge otto booleani `pc_on`,
in ordine 1L,1R,2L,2R,3L,3R,4L,4R, tutti spenti di default. In StoryRoom non
vengono ancora collegati allo stato dell'enigma. Ogni schermo è il rettangolo
(x del banco+25,y del banco+3,52,9); accendere un PC cambia solo quei 468 pixel.
La musica della stanza è `memory`. Non sono stati modificati i file story.

Il fondale non alloca memoria, framebuffer o cache. I prop vengono ritagliati
alla fascia da `draw_image`; banchi, etichette e pavimento usano `Canvas::touches`.
Le otto istanze dei banchi visitano 32.768 pixel indicizzati per fotogramma;
tutti i prop AULA ne visitano al massimo 48.896. I nove PNG nuovi, compresa la porta HUB, occupano 21.582 byte di pixel e
palette RGB565 (16–24 colori opachi per immagine), oltre ai descrittori.
I dati immagine sono riutilizzati,
quindi otto banchi costano una sola immagine in Flash. Nessuna misura FPS hardware.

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
