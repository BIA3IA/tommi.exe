# AULA / La lezione che non era la nostra

Un unico atlante RGBA 1536×1024 generato con imagegen (tool integrato):
prompt in `prompts.json`, originale in `originals/props.png`.

```sh
uv run --project tools python art_src/aula/process.py
uv run --project tools python tools/build_assets.py
```

`process.py` ritaglia gli otto prop con rettangoli espliciti (così gli aloni
dell'atlante non sconfinano nelle celle vicine), poi segue la pipeline del HUB
conservando l'alpha binario. Il poster di PoliNetwork nella stanza è disegnato
in codice; `aula_poster.png` viene ancora prodotto ma non è disegnato.

Le 24 postazioni non sono 24 immagini: `src/game/aula_scenery.cpp` riusa un
ritaglio del banco e disegna monitor, forme e puntini con le primitive.
Le etichette 1L..4R si leggono guardando la cattedra (L è a sinistra dello
schermo), quindi la penultima fila a destra è `aula_desk_3R`.

Fotogrammi senza finestra:

```sh
mkdir -p /tmp/tommi-aula-frames
TOMMI_FRAMES=/tmp/tommi-aula-frames pio test -e test -f test_story_aula -f test_aula_scenery
```
