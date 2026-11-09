# LIBRARY / Biblioteca dei Nomi

Prop generati con imagegen (tool integrato). Prompt esatti in `prompts.json`,
originali in `originals/`. Palette noce, ottone, prugna, salvia e carta
ingiallita, più scura dei personaggi. La stanza la compone
`src/game/library_scenery.cpp`.

```sh
uv run --project tools python art_src/library/process.py
uv run --project tools python tools/build_assets.py
```

Stessa pipeline del HUB (alpha binario a 128, bounding box, nearest-neighbor,
24 colori senza dithering). Due eccezioni: il tappeto viene desaturato (0,65) e
scurito (0,75) prima della quantizzazione, perché il bordo dorato rubava
l'occhio agli indizi; i fogli dei testimoni e il registro LOG vengono ripuliti
per lasciare posto alle lettere, che disegna il codice con il font del gioco.

Convenzione della stanza vista dall'alto: solo il muro nord mostra la faccia,
degli altri si vede il bordo e oltre c'è il vuoto. Per questo sono stati tolti
scala, lampade e pile di libri: i loro originali (`ladder`, `lamp`, `books`,
`high_shelf`, `exit`) restano in `originals/` ma non vengono convertiti.

Originali scartati: `bookend.png` (il fermalibri doveva essere un componente
elettronico) e `return_slot.png` (nella fessura c'è un foglietto, non un libro).
Il build usa le versioni `_v2`.

Fotogrammi senza finestra:

```sh
mkdir -p /tmp/tommi-library-frames
TOMMI_FRAMES=/tmp/tommi-library-frames pio test -e test \
  -f test_library_scenery -f test_story_library -f test_hub_library_visuals
```
