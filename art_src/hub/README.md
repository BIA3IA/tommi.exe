# HUB / la Stanza di Mezzo

Grafica originale generata con la skill imagegen e il tool integrato, senza API
o dipendenze aggiuntive. I prompt esatti sono in `prompts.json`; gli originali
sono in `originals/`. La panca è vuota: Bia usa il proprio sprite in piedi,
con i piedi spostati da (64, 92) a (64, 160). La sua testa parte a y=97,
appena sotto il riquadro della panca. Il nome dell'oggetto NPC `hub_bench`
resta quello esistente, con lo script `bia_hub`.

L'impronta della panca viene dai due tile solidi (1, 2) e (2, 2) della mappa;
gli altri oggetti interattivi mantengono le coordinate di `assets/maps/HUB.tmj`.
L'unica variazione della mappa è la y del punto NPC di Bia: ground, collisioni,
spawn, trigger, uscite e tutti gli altri oggetti sono identici.

| Asset in `assets/images/` | Posizione x,y | Dimensioni | Contenuto |
| --- | --- | --- | --- |
| `hub_bench.png` | 32,64 | 64×32 | Panca in legno ambrato, schienale a doghe, braccioli, due piedi e seduta lavanda |
| `hub_cushion.png` | 96,64 | 32×32 | Cuscino tondo viola, bordo imbottito e cuciture |
| `hub_empty_bowl.png` | 128,64 | 32×32 | Ciotola vuota argento/verde acqua, coerente con le battute |
| `hub_mirror.png` | 384,32 | 32×32 | Specchio ovale in ottone con riflessi freddi |
| `hub_terminal.png` | 320,32 | 32×32 | Monitor CRT beige acceso e tastiera integrata |
| `hub_window.png` | 448,96 | 32×32 | Finestra in legno, cielo notturno, luna e luci della città |
| `hub_plant.png` | 416,256 | 32×32 | Foglie verdi e vaso in terracotta |
| `hub_tally.png` | 0,128 | 32×32 | Due gruppi di cinque tacche |
| `hub_shelf.png` | 64,16 | 96×32 | Mensola con libri, pergamena e piccolo minerale |
| `hub_lamp.png` | 160,24 e 416,24 | 32×32 | Due applique ambrate, stesso asset riutilizzato |
| `hub_rug.png` | 160,128 | 160×96 | Tappeto melanzana con bordo rame/oro e motivi attenuati |
| `hub_tower.png` | 352,64 | 32×48 | Tower generico in alluminio, griglia e maniglie, nessun logo |
| `hub_gpus.png` | 352,112 | 64×32 | Quattro schede video distinguibili, due sparse e due sovrapposte |
| `hub_clutter.png` | 48,256 | 64×24 | Tastiera di ricambio, cavo arrotolato e ciabatta con tre prese |

Pavimento, venature discrete, battiscopa e cavi lungo i bordi sono primitive
economiche in `src/game/hub_scenery.cpp`. Le decorazioni non hanno collisioni.
Il terminale rimane raggiungibile frontalmente; il passaggio ovest ha pavimento
continuo e stipiti corti, senza una linea verticale che sembri chiuderlo.
Il centro della stanza è libero e il fondale scuro lascia risaltare i personaggi.

`engine::draw_image` salta l'indice di palette 0, quindi supporta la trasparenza
piena già usata dagli sprite. I prop separati evitano un fondale da 153.600 byte
e permettono di mantenere i controlli dinamici nel codice. Il renderer limita
le righe alla fascia corrente prima di leggere i pixel; le venature usano
`Canvas::touches`. Nessuna nuova allocazione, cache o framebuffer: circa 34.816
pixel indicizzati visitati per fotogramma per tutti i prop, incluse le due lampade.

Sigilli, contatore 0/3–3/3 e luci delle tre porte dipendono ancora dai flag
`memory_1..3`, valutati a ogni disegno. L'angolo G5 è sempre presente.
In `@hub_terminal_g5` sono state eliminate soltanto `show image g5_gpus 128 24`
e `hide image`: le cinque battute sono invariate. Il vecchio PNG è escluso dal
build; `art_src/g5/` conserva l'originale storico.

Rigenerazione dalla radice del repository:

```sh
uv run --project tools python art_src/hub/process.py
uv run --project tools python tools/build_assets.py
```

La conversione rende binario l'alpha (soglia 128), ritaglia il bounding box,
ridimensiona con nearest-neighbor, quantizza senza dithering a 24 colori e
incolla su un canvas trasparente dell'esatta dimensione prevista. Gli asset
finali hanno 13–24 colori RGB565, sotto il limite di 255 di `tools/images.py`.
La conversione standard ha validato tutte le immagini: nessun alpha intermedio.
Pixel e palette dei 14 PNG occupano 34.302 byte prima dei metadati C++.

`originals/bowl.png` è una prima proposta con crocchette, scartata perché la
ciotola nella storia è vuota; il build usa `empty_bowl.png`. Il primo tappeto
`originals/rug.png` aveva frange troppo chiare: il build usa `rug_v2.png`,
con motivi centrali più scuri e senza frange bianche. Il prompt della panca
precede la richiesta di spostare Bia, ma il disegno è comunque privo di persone.

Gli snapshot PNG 480×320 sono stati ottenuti con `TOMMI_FRAMES`, tramite lo
stesso disegno a fasce delle scene, poi convertiti dai PPM con Pillow. I quattro
stati prima/dopo sono in `before/` e `after/`:

- `hub_new_initial.png`: 0/3, Bia, Tommi e gatto.
- `hub_new_three_memories.png`: 3/3, gatto presso la porta e luci accese.
- `hub_dialogue_initial.png`: 0/3 con dialogo aperto in basso.
- `hub_dialogue_three_memories.png`: 3/3 con dialogo aperto in basso.

In `after/` ci sono anche `hub_g5_dialogue.png` e `hub_g5_room_props.png`:
le battute del G5 non coprono più l'angolo computer con un'immagine.
Tutti e sei gli snapshot finali sono stati ispezionati: panca vuota e leggibile,
Bia in piedi separata dalla seduta, quattro GPU, personaggi riconoscibili,
passaggio libero e sigilli visibili. Dopo il primo controllo sono stati
semplificati i riquadri delle pareti e attenuato il tappeto.

Per riprodurre gli snapshot finali senza aprire una finestra:

```sh
mkdir -p /tmp/tommi-hub-frames
TOMMI_FRAMES=/tmp/tommi-hub-frames pio test -e test \
  -f test_hub_library_visuals -f test_story_visuals
uv run --project tools python - <<'PY'
from pathlib import Path
from PIL import Image
for path in Path('/tmp/tommi-hub-frames').glob('hub_*.ppm'):
    Image.open(path).save(path.with_suffix('.png'))
PY
```

Verifica eseguita il 6 novembre 2026:

- `pio test -e test`: 216/216 test passati, 27 suite, 72,984 s.
- `uv run --project tools pytest -q tools/tests`: 200 passati, 1,74 s.
- `pio run -e native`: riuscito, ultima esecuzione 1,826 s.
- `pio run -e esp32`: riuscito, ultima esecuzione 5,974 s.
- `git diff --check`: riuscito.
- Confronto strutturale di HUB.tmj con HEAD: soltanto la y di Bia è cambiata.

I test coprono flag aggiornati dal vivo, pausa, cambio stanza, disegno identico
con fasce da 32/64/320 pixel, panca visibile durante il dialogo, posizione di Bia
fuori dalla panca, percorso effettivo di Tommi verso di lei e interazione con A,
uscita ovest, reazioni e cuoricino sopra Bia. Il test G5 verifica i pixel di tower
e GPU a 0/3 e 3/3, il completamento delle battute e l'assenza del vecchio overlay
in tutti i tick dello script. `test_cat_reactions` usa già la posizione dell'attore
e passa senza modifiche.

Il repository è condiviso con altro lavoro in corso. Misura iniziale ESP32:
Flash 913.013/3.145.728 byte (29,0%), RAM 54.448/327.680 byte (16,6%).
Prima dell'aggiornamento concorrente del Clockkeeper, dopo il HUB:
Flash 909.997 byte (28,9%), RAM 54.528 byte (16,6%).
Build finale, comprendente anche il nuovo Clockkeeper:
Flash 915.357/3.145.728 byte (29,1%), RAM 54.528/327.680 byte (16,6%).
Delta complessivo della working tree: +2.344 byte Flash e +80 byte RAM;
include le modifiche concorrenti, quindi non è attribuibile al solo HUB.
Il modulo immagini del solo HUB risparmia 4.407 byte rispetto al pop-up
(427.122 → 422.715 byte nell'object file prima del nuovo Clockkeeper);
il codice di hub_scenery passa da 2.944 a 2.728 byte (-216).

La prima build native ha segnalato un possibile troncamento di `snprintf` in
`StoryRoom::pick_cat_pet_line`, codice modificato in parallelo e fuori da questo
task; la build è riuscita. Nessun test o avviso relativo al HUB resta irrisolto.
Non è stata fatta una prova sul display ESP32 fisico né una misura FPS hardware.

Revisione locale avversariale: letti completamente hub_scenery, HUB.tmj,
process.py, prompts.json e le suite visuali modificate; controllate le modifiche
puntuali a story/hub.story, test_story_hub e al README G5, oltre ai PNG finali.
Nessun problema significativo rilevato. Input esterni, database, autenticazione,
autorizzazione, CSRF, crittografia e chiamate di rete non sono coinvolti. Verificati
limiti dei pixel, trasparenza, immutabilità dei flag durante il disegno e costo
limitato per fascia. I file concorrenti non sono stati ripuliti o sovrascritti.

File del task: `src/game/hub_scenery.cpp`, `assets/maps/HUB.tmj`, i 14 nuovi PNG
`assets/images/hub_*.png`, rimozione di `assets/images/g5_gpus.png`, le sole due
istruzioni immagine di `story/hub.story`, `art_src/g5/README.md`, questa cartella,
`test/test_hub_scenery/test_hub_scenery.cpp`,
`test/test_hub_library_visuals/test_hub_library_visuals.cpp`,
`test/test_story_visuals/test_story_visuals.cpp` e le tre righe per ricavare la
posizione di Bia in `test/test_story_hub/test_story_hub.cpp`.

## Espansione AULA (6 novembre 2026)

Quattro sigilli, in ordine NOME/TEMPO/VICINO/OCCHIO, ai punti x=194/218/242/266,
y=7, ingombro 20×22. Il nuovo simbolo VICINO è un cuore rosa. Il contatore
mostra 0/4..4/4 e legge `memory_1`, `memory_2`, `memory_aula`, `memory_3` a ogni
disegno. La porta dell'Osservatore si illumina dopo `memory_aula`.

Il nuovo `interact hub_passage_aula` è a (160,32,32,32), script omonimo;
`from_aula` è ora a (176,88), subito davanti. La luce si accende dopo `memory_2`.
Il PNG `hub_aula_door.png` riusa il telaio originale generato per l'AULA,
processato da `art_src/aula/process.py`; prompt e originale restano là.
La mensola è spostata a (48,8), la prima applique a (32,24).

Confronto con la mappa presente all'inizio del task: ground e collisioni
identici, tutti gli oggetti esistenti identici eccetto `from_aula`; aggiunto
solo `hub_passage_aula`. Le modifiche già presenti alla soglia dell'Osservatore
sono conservate. Il test cammina dall'ingresso al varco AULA e verifica il
blocco prima di `memory_2` e il passaggio dopo. Il test esistente continua a
verificare l'accesso a Bia e alla Biblioteca.

Snapshot aggiornati in `after/`: `hub_four_initial.png` (0/4),
`hub_four_complete.png` (4/4), `hub_new_initial.png`, `hub_new_four_memories.png`,
`hub_dialogue_initial.png`, `hub_dialogue_four_memories.png`,
`hub_scenery_initial.png`, `hub_scenery_complete.png`.
I vecchi file con `three_memories` conservano lo storico precedente.
Risultati di verifica e budget finali: `art_src/aula/README.md`.

## Revisione dopo il playtest: porta, varchi e collisioni

Questa revisione sostituisce la disposizione dei sigilli e la porta AULA della
prima espansione descritta sopra. L'unica anta è ora `hub_final_door.png`,
48×80, a (216,0), con cornice alta, pannelli di noce, ferramenta e sopraluce
ambrato. L'oggetto `door` copre (216,0,48,80); una collisione (216,64,48,16)
protegge anche il basamento sul pavimento. Il contatore 0/4..4/4 è sulla targa
(226,58,28,12). I sigilli sono sulle pareti ai lati, a (194,3), (194,29),
(268,3), (268,29), rispettivamente NOME, TEMPO, VICINO e OCCHIO. Cornici
incassate, bordi in ottone e icone più definite sostituiscono la riga precedente.

Station, Observer e Aula sono aperture con pavimento continuo e brevi stipiti,
come il varco ovest. Il nastro a bande oro/scuro scompare quando si sblocca il
passaggio: `memory_1` per Station, `memory_2` per Aula, `memory_aula` per Observer.
Restano interazioni con A: i tile solidi impediscono di attraversare il bordo
camminando sia prima sia dopo lo sblocco; A esegue gli script esistenti.
Oggetti e spawn dei tre varchi conservano le coordinate precedenti.

Lo specchio è a (384,16), appeso con un gancio a y=7 sulla parete. La scrivania
nuova `hub_desk.png` (64×40) è a (304,48); il CRT con tastiera riusa il PNG
esistente a (320,24). `hub_terminal` resta a (320,32), esteso in altezza fino a
96 per rispondere dal pavimento davanti alla scrivania, a (336,108).
Tower G5 a (384,80), quattro GPU a (352,128); i cavi sono sottili elementi
piatti lungo il battiscopa. Panca, cuscino e ciotola conservano tutti i pixel e
le posizioni precedenti.

I nuovi originali sono `originals/final_door.png` e `originals/desk.png`, i
prompt esatti in `redesign_prompts.json`, la conversione in `process_redesign.py`.
Generati con imagegen integrato; alpha binario, crop, nearest-neighbor e
quantizzazione a 24 colori come gli altri prop. Rigenerazione incrementale:

```sh
uv run --project tools python art_src/hub/process_redesign.py
```

Audit dei prop sul pavimento: panca (tile già solido), cuscino, ciotola,
scrivania, tower, GPU, tastiera/ciabatta, pianta (tile già solido), basamento della
porta finale. Aggiunte collisioni `wall` per tutte le impronte non ancora solide.
Il tappeto e i cavi sono piatti e restano calpestabili. Mensola, applique,
specchio, terminale, finestra e tacche sono montati su parete o scrivania.

`test_hub_collisions` elenca esplicitamente tutti i nove ingombri, verifica ogni
pixel della loro impronta nella collisione della mappa e tenta di entrarci con
l'impronta reale dei piedi. Verifica anche che camminare nei tre varchi non
cambi stanza, che A funzioni prima/dopo lo sblocco e che terminale e specchio
rispondano da pavimento libero. I test visuali G5 usano le nuove posizioni e
confrontano l'intero angolo durante i dialoghi. Gli snapshot con gli stessi
nomi in `after/` mostrano questa disposizione finale.

## Secondo playtest: pareti, porte incassate e angolo G5

Segnalazioni di Bia e correzioni, tutte disegnate a mano con PIL in
`process_playtest.py` (nessun generatore di immagini):

- Porta finale `hub_final_door.png`, 48×64 a (216,0): cornice a filo del muro,
  mazzette in ombra (chiara a sinistra, scura a destra), sopraluce e anta presi
  dall'originale generato, soglia di pietra sulla linea del battiscopa. Non
  sporge più sul pavimento: tolta la collisione `final_door_base`. Il contatore
  è una targhetta sull'anta (226,36); con 4/4 si accende la luce sotto l'anta.
- Pareti laterali: faccia nello stesso tono della parete di fondo, cappello
  scuro esterno e battiscopa interno (`side_wall`). Finestra e tacche stanno
  dentro la faccia, non più sul bordo scuro dello schermo.
- Finestra `hub_window.png` 18×32 a (454,96), dentro la parete est.
- Tacche `hub_tally.png` 18×28 a (6,130), incise sulla parete ovest.
- Aula: tolta la scritta, ora porta d'aula incassata `hub_aula_door.png`
  32×64 a (160,0) con oblò in vetro armato, maniglia, battiscopa metallico e
  targhetta "21.0.1". Bloccata: nastro a bande; dopo `memory_2` l'oblò e la
  fessura sotto l'anta si accendono. `hub_passage_aula` è invariato.
- Tolta l'applique accanto allo specchio; resta quella a sinistra.
- Pianta a (416,250), nell'angolo sud-est, con ombra a terra; nuova collisione
  `plant_collision` (416,248,32,8) che, con il tile solido, copre tutto il vaso.
- Tower G5 `hub_tower.png` nell'angolo nord-est a (416,48), collisione
  (416,64,32,32): alluminio, maniglie ad anello e griglia frontale a punti fitti
  e chiari. GPU `hub_gpus.png` sempre a (352,128): rossa, rossa e nera,
  nera e arancio scuro, nera e grigia.

`process.py` e `process_redesign.py` non rigenerano più gli asset sostituiti.
Ordine completo: `process.py`, `process_redesign.py`, `process_playtest.py`.

`test_hub_collisions` ora elenca ogni prop disegnato con la sua immagine:
ogni pixel opaco deve cadere su muro o collisione, i prop a terra devono
fermare i piedi reali, e i punti di terminale, specchio, finestra, tacche,
pianta, porta finale e aula devono essere raggiungibili a piedi dallo spawn.
Snapshot: prima in `before/playtest_*.png`, dopo in `after/` con i nomi usuali.

## Correzione del playtest: finestra rimossa e G5 riconoscibile

La finestra dell'HUB è stata rimossa dal rendering, dalla mappa e dagli script;
la parete est è continua e premere A davanti al vecchio punto non apre dialoghi.
Il vecchio flag `ex_hub_window` resta nelle definizioni per la compatibilità dei
salvataggi. L'asset sorgente della finestra resta archiviato, ma non è disegnato.

Il Power Mac G5 è disegnato in `hub_scenery.cpp` a **(416,48), 32×48**:
maniglie superiori e inferiori, fiancata in alluminio con mela, lettore ottico,
pulsante e griglia fine limitata al frontale. Sostituisce il tower generico
precedente; il suo PNG resta come sorgente storico.

Le quattro GPU riusano quattro ritagli del PNG esistente, distribuiti vicino
al case invece che in un rettangolo unico. Ogni scheda ha la propria collisione;
il passaggio est da y=160 resta libero.

| Scheda | Posizione x,y | Ritaglio sorgente x,y,w,h |
| --- | --- | --- |
| Rossa | 384,104 | 0,0,32,16 |
| Nera e grigia | 412,116 | 32,0,32,16 |
| Rossa e nera | 372,138 | 0,16,32,16 |
| Nera e arancione scuro | 412,144 | 32,16,32,16 |

Verifica: test di collisione con il movimento reale, raggiungibilità degli
oggetti interattivi, assenza del vecchio hotspot, ritagli interamente visibili,
rendering identico a fasce di 32/64/320 pixel e permanenza degli oggetti durante
il dialogo del terminale. Gli snapshot sono generati dai test con `TOMMI_FRAMES`.
