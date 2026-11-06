# OBSERVER / la stanza che guarda

Prop originali generati con la skill imagegen e il tool integrato. I cinque
prompt esatti sono in `prompts.json`, i PNG originali con alpha in `originals/`.
La conversione in `process.py` segue `art_src/hub/process.py`: alpha binario a
soglia 128, bounding box, nearest-neighbor, quantizzazione senza dithering a
24 colori, canvas trasparente dell'impronta prevista. Nessuna nuova dipendenza.
Gli asset finali usano 18–22 colori RGB565; il convertitore standard ha validato
trasparenza e palette di tutti e cinque.

| Asset in `assets/images/` | Posizione x,y | Dimensioni | Uso |
| --- | --- | --- | --- |
| `observer_monitor.png` | 32/64/96/352,30; 184/220/256,90; 448,156 | 32×38 | Otto CRT, stesso asset riutilizzato; contenuti dinamici nel codice |
| `observer_rack.png` | 0/448,32 e 0/448,208 | 32×80 | Quattro rack periferici, ventole, LED e patch cord viola |
| `observer_desk.png` | 176,116 | 128×32 | Console in legno scuro, tastiera, mouse, tazza e interruttori |
| `observer_chair.png` | 216,148 | 48×48 | Sedia girevole viola e cuscino; Bia conserva sprite e piedi originali |
| `observer_apples.png` | 64,256 | 32×32 | Cestino in vimini e cinque mele rosse lucide; disegno entro 30×26 |

L'occhio resta procedurale: mandorla a punte, sclera giada desaturata, iride
circolare con fibre dorate, pupilla verticale, riflesso, palpebra e scanline.
La prima revisione aveva ancora la sclera lime del vecchio occhio: dopo aver
guardato lo snapshot è stata raffreddata per separarla dall'iride. Il rapporto
visibile aperto passa da circa 3,17:1 a circa 2,2:1. La cornice resta larga per
contenere un monitor di sorveglianza, ma l'occhio non viene stirato per riempirla.
Pavimento tecnico, pannelli, cavi etichettati, stipiti e debole luce della console
sono primitive economiche in `src/game/observer_effects.cpp`.

`reset`, `update`, `reveal`, `close_eye`, `aperture` e `eye_closed` mantengono la
logica originale: reveal in 24 tick, chiusura in 60, blink di 8 tick ogni 180,
sguardo che si sposta ogni 80 tick. `memory_3` ripristina l'occhio ristretto;
`seen_observer_exit` lo ripristina chiuso. USER e MEM restano invariati, ???
diventa --- e viola alla soluzione. Il registro accessi è nero prima di
`memory_3` e mostra righe verdi dopo. I contenuti non sono incorporati nei PNG.

L'unica variazione della mappa è l'aggiunta di `observer_apples`, id 14,
`type: interact`, rettangolo (64,256,32,32), `script: observer_apples`, con
`nextobjectid` aggiornato a 15. Ground, collisioni, spawn, trigger, uscite e tutti
i 13 oggetti preesistenti sono identici a HEAD, verificati strutturalmente.
Il nuovo oggetto non introduce collisioni. Il test cammina davvero dallo spawn
(400,60) a (79,246), guarda in basso e preme A; verifica il flag delle mele,
il dialogo, il completamento della scelta e la prima battuta esatta tramite VM:
«Un cestino di mele rosse. Lucidissime, quasi troppo.» Il punto (80,244) è
anche nella tabella delle interazioni. Nessun file `.story` è stato modificato.

Rigenerazione dalla radice del repository:

```sh
uv run --project tools python art_src/observer/process.py
uv run --project tools python tools/build_assets.py
mkdir -p art_src/observer/after
TOMMI_FRAMES=art_src/observer/after pio test -e test \
  -f test_story_observer -f test_observer_effects
uv run --project tools python - <<'PY'
from pathlib import Path
from PIL import Image
for path in Path('art_src/observer/after').glob('observer_*.ppm'):
    Image.open(path).save(path.with_suffix('.png'))
    path.unlink()
PY
```

Gli snapshot sono PNG 480×320 prodotti con `TOMMI_FRAMES` dal renderer a fasce,
senza finestra SDL. In `before/` e `after/`:

- `observer_arrival.png`: dialogo d'arrivo.
- `observer_open.png`: occhio aperto, Bia, Observer, gatto e Tommi.
- `observer_narrowed.png`: rientro con `memory_3`.
- `observer_closed.png`: rientro con `seen_observer_exit`.
- `observer_dialogue.png`: battuta dell'occhio con dialogo in basso.
- `observer_apples.png`: Tommi rivolto verso il cestino; prima mostra il punto vuoto.
- `observer_room.png`: stanza dopo la scena d'arrivo.
- `observer_effects_open/reveal/closed.png`: solo fondale e stati dell'effetto.

`after/observer_apples_dialogue.png` mostra anche la prima battuta attivata
premendo A davanti al cestino. Tutti gli snapshot della stanza dopo la revisione
sono stati aperti e ispezionati. I personaggi restano davanti allo scenario,
le mele risaltano, le etichette sono leggibili, l'ingresso nord è aperto e i
cavi non tagliano il corridoio. Il dialogo in alto alle mele è il comportamento
ordinario del motore quando Tommi si trova in basso.

Pixel e palette dei cinque PNG occupano 11.410 byte prima dei metadati C++.
I prop visitano al massimo 27.392 pixel indicizzati per fotogramma, considerando
le otto istanze CRT e i quattro rack. `draw_image` ritaglia già alla fascia;
le righe del pavimento e dell'occhio usano `Canvas::touches`. L'occhio usa solo
interi e blocchi 2×2, al massimo 53 colonne e 24 blocchi per colonna; nessuna
nuova allocazione, cache o framebuffer. I test confrontano bit per bit fasce da
32 e 64 pixel con il frame intero in tre stati e cinque fasi, incluso il blink.
Non è stata misurata la frequenza su un ESP32 fisico.

Verifica del 6 novembre 2026, log completi in `verification/`:

- `pio test -e test`: 220 casi, 219 riusciti e 1 saltato, 27 suite, 73,894 s.
  Il solo caso saltato è `test_dump_voice_samples`: richiede `TOMMI_FRAMES` e
  serve a esportare campioni vocali, non è una regressione della stanza.
- Test mirati Observer: 21/21 riusciti, 6,311 s.
- `uv run --project tools pytest -q tools/tests`: 200 passati, 1,74 s.
- `pio run -e native`: riuscito, 1,945 s.
- `pio run -e esp32`: riuscito, 3,542 s.
- `git diff --check` sui file del task: riuscito.

La prima verifica mirata si era fermata perché il codice STATION, aggiornato
in parallelo, citava PNG non ancora disponibili. Dopo l'arrivo degli asset,
la stessa verifica e tutte le build richieste sono riuscite senza intervenire
sui file STATION. I nuovi test erano stati eseguiti prima del fix: fallivano
sul rapporto 152×48 dell'occhio e sull'oggetto mele assente. Il test del blink
confronta due occhi completamente aperti nella stessa direzione dello sguardo,
per distinguere il movimento dell'iride dalla chiusura della palpebra.

Misura ESP32 iniziale: Flash 916.085/3.145.728 byte (29,1%), RAM
54.544/327.680 byte (16,6%). Misura finale: Flash 953.853 byte (30,3%), RAM
54.544 byte. Delta della working tree condivisa: **+37.768 byte Flash, 0 RAM**;
comprende anche il lavoro concorrente, quindi non è attribuibile al solo Observer.
Il modulo `observer_effects.cpp.o` passa da 2.048 a 3.882 byte (**+1.834**);
i cinque asset aggiungono **11.410 byte** di pixel/palette e 160 byte di
strutture Image, oltre a nomi, tabella e allineamento. Il nuovo oggetto mappa
aggiunge 44 byte alla tabella OBSERVER, oltre al nome. Le misure grezze sono in
`verification/resource-sizes.txt`; non sono stati conservati file oggetto binari.

Revisione locale con find-bugs: letti interamente `observer_effects.cpp/.h`,
OBSERVER.tmj, le due suite Observer, `process.py`, `prompts.json` e questo README;
controllati i PNG finali e i diff completi dei quattro file versionati modificati.
Nessun problema significativo rilevato. Controllati limiti delle coordinate,
aritmetica intera dell'occhio, assenza di allocazioni nel disegno, alpha,
immutabilità dello stato durante il rendering, ripristino dei flag e costo per
fascia. Autenticazione, dati esterni, database, CSRF, crittografia e chiamate di
rete non sono coinvolti nel codice del gioco modificato. Restano non verificati
soltanto display fisico e FPS hardware.

File del task: `src/game/observer_effects.cpp`, `assets/maps/OBSERVER.tmj`,
`assets/images/observer_{monitor,rack,desk,chair,apples}.png`,
`test/test_observer_effects/test_observer_effects.cpp`,
`test/test_story_observer/test_story_observer.cpp` e questa cartella con originali,
prompt, conversione, snapshot prima/dopo e log. Nessun file condiviso fuori
ambito è stato modificato; nessuna operazione Git mutante è stata eseguita.

Proposta di handoff, senza operazioni Git:

- Branch: `feat/observer-scenery`
- Conventional Commit: `feat(observer): decorate surveillance room and add interactive apples`
- Titolo PR: `Decorate the Observer room and fix the giant eye proportions`

Descrizione PR pronta da incollare:

```text
La stanza Observer usa ora CRT, rack, console e sedia viola con prop indicizzati
trasparenti, cavi e pavimento tecnico. L'occhio ha una forma a mandorla e un'iride
circolare, mantenendo blink, reveal, chiusura e ripristino al rientro. Un cestino
di mele rosse raggiungibile attiva lo script observer_apples già esistente.
Ground, collisioni e interazioni preesistenti sono invariati.

Verifica: pio test -e test (219 passati, 1 export vocale saltato), pytest tools
(200 passati), build native ed esp32 riuscite; test Observer 21/21 e rendering
identico con fasce 32/64/frame intero. Snapshot e pipeline in art_src/observer/.
Flash condivisa 30,3% (+37.768 byte, include lavoro concorrente); RAM invariata.
Display fisico e FPS hardware non verificati.
```
