# OBSERVER / la stanza che guarda

Cinque prop generati con imagegen (tool integrato): monitor CRT, rack, console,
sedia girevole e cestino di mele. Prompt esatti in `prompts.json`, originali
con alpha in `originals/`.

```sh
uv run --project tools python art_src/observer/process.py
uv run --project tools python tools/build_assets.py
```

Pipeline uguale a quella del HUB. Lo stesso monitor è riusato per tutti i CRT;
quello che mostrano gli schermi lo disegna il codice.

L'occhio non è un PNG: è procedurale in `src/game/observer_effects.cpp`
(mandorla, sclera giada, iride con fibre dorate, pupilla verticale). La prima
versione aveva la sclera lime del vecchio occhio e si confondeva con l'iride,
per questo è stata raffreddata. Anche pavimento tecnico, cavi e griglia del
mana sono primitive.

Fotogrammi senza finestra:

```sh
mkdir -p /tmp/tommi-observer-frames
TOMMI_FRAMES=/tmp/tommi-observer-frames pio test -e test \
  -f test_story_observer -f test_observer_effects
```
