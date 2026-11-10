# HUB / la Stanza di Mezzo

Prop generati con imagegen (tool integrato, nessuna API). Prompt esatti in
`prompts.json` e `redesign_prompts.json`, originali in `originals/`.
Posizioni e collisioni stanno in `assets/maps/HUB.tmj` e in
`src/game/hub_scenery.cpp`: qui c'è solo come si ottengono i PNG.

Tre script, da lanciare in quest'ordine dalla radice:

```sh
uv run --project tools python art_src/hub/process.py           # panca, cuscino, ciotola, specchio, terminale, pianta, mensola, applique, tappeto, ciabatta
uv run --project tools python art_src/hub/process_redesign.py  # scrivania
uv run --project tools python art_src/hub/process_playtest.py  # porta finale, porta dell'aula, tacche, GPU
uv run --project tools python tools/build_assets.py
```

`process.py` e `process_redesign.py` rendono binario l'alpha (soglia 128),
ritagliano il bounding box, ridimensionano nearest-neighbor e quantizzano a
24 colori senza dithering. `process_playtest.py` invece disegna a mano con PIL
i prop rifatti dopo i playtest (per la porta finale riusa sopraluce e anta di
`originals/final_door.png`); per questo gli altri due script non li rigenerano più.

Originali scartati ma tenuti: `bowl.png` (aveva le crocchette, la ciotola
della storia è vuota: si usa `empty_bowl.png`), `rug.png` (frange troppo
chiare: si usa `rug_v2.png`), `gpus.png` (sostituito dalla versione disegnata in
`process_playtest.py`), `tower.png` e `window.png` (non usati dalla grafica attuale).

Il G5 visibile nella stanza è disegnato in `hub_scenery.cpp`, non viene da un PNG.
L'immagine pop-up originale del G5 è in `art_src/g5/`.

Per guardare la stanza senza aprire la finestra, i test salvano i fotogrammi
in PPM se `TOMMI_FRAMES` punta a una cartella:

```sh
mkdir -p /tmp/tommi-hub-frames
TOMMI_FRAMES=/tmp/tommi-hub-frames pio test -e test -f test_hub_library_visuals -f test_story_visuals
```
