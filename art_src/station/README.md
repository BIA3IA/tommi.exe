# STATION / memoria II

Prop generati con imagegen (tool integrato). Prompt esatti in `prompts.json`,
originali trasparenti in `originals/`.

La banchina è vista dall'alto: binari in alto, linea gialla, pensilina con
quattro pali solidi solo alla base, tabelloni e orologi appesi alla trave
(sotto si cammina). Quasi tutto è disegnato con primitive in
`src/game/station_effects.cpp`, comprese lancette, pioggia, treno e porte.
Dai PNG arrivano solo panchina, tavolino, oggetti smarriti, poster e orario.

```sh
uv run --project tools python art_src/station/process.py
uv run --project tools python tools/build_assets.py
```

Pipeline uguale a quella del HUB. Gli originali di board, clock, lamp, puddle,
shop, stairs, terminal, ticket e vending sono della prima versione con 14 PNG:
restano come riferimento ma non vengono più convertiti.

Fotogrammi senza finestra:

```sh
mkdir -p /tmp/tommi-station-frames
TOMMI_FRAMES=/tmp/tommi-station-frames pio test -e test \
  -f test_station_effects -f test_story_station
```
