# LIBRARY / Biblioteca dei Nomi

Scenografia originale generata con la skill imagegen e il tool integrato.
I 18 prompt esatti sono in `prompts.json`, i 18 originali in `originals/`;
16 PNG finali sono in `assets/images/library_*.png`. Nessuna API esterna,
nuova dipendenza o modifica ai file story. Palette noce, ottone, prugna,
salvia e carta ingiallita, coerente con il HUB e più scura dei personaggi.

`src/game/library_scenery.cpp` sostituisce i vecchi mobili rettangolari con
prop separati. `assets/maps/LIBRARY.tmj` è invariata: collisioni, punti NPC,
interazioni, trigger, spawn e uscita restano identici. Bia è ancora a (432,62)
sul ripiano alto. La scala è sulla parete opposta, perché il dialogo chiede
come sia arrivata lassù. I libri decorativi sono lungo il bordo inferiore;
nessuna aggiunta occupa i punti da cui si leggono gli indizi.

| Asset `library_*.png` | Posizione x,y | Dimensioni | Contenuto / impronta |
| --- | --- | --- | --- |
| `shelf` | 32,0; 192,0; 352,0 | 160×64 | Due file di libri; l'ultima istanza usa solo 64×64 pixel del PNG |
| `high_shelf` | 416,0 | 32×64 | Nicchia e ripiano su cui resta Bia |
| `witness` | 96,128; 224,128; 352,128 | 32×32 | Tre leggii con lettere A/B/C disegnate dal codice |
| `ledger_closed` / `ledger_open` | 224,64 | 32×32 ciascuno | Registro nero con lucchetto / pagine aperte sul leggio |
| `bookend` | 352,32 | 32×32 | Vecchio componente elettronico usato come fermalibri |
| `log` | 448,64 | 32×32 | Registro accessi incorniciato; LOG disegnato dal codice |
| `note` | 448,96 | 32×32 | Avviso tecnico con sigillo di ceralacca |
| `return_slot` | 448,128 | 32×32 | Fessura d'ottone con foglietto incastrato |
| `catalogue` | 448,224 | 32×64 | Schedario in noce, otto cassettini con maniglie d'ottone |
| `cart` | 32,192 | 32×32 | Carrello di libri su due ruote |
| `exit` | 448,160 | 32×64 | Stipiti aperti e intestazione HUB disegnata dal codice |
| `lamp` | 0,96; 448,24 | 32×32 | Due lampade da lettura, ottone e paralume verde |
| `ladder` | 0,224 | 32×64 | Scala di servizio contro la parete sinistra |
| `books` | 64,256; 320,256 | 64×32 | Pile di volumi con boccetta d'inchiostro |
| `rug` | 160,192 | 160×64 | Tappeto prugna con bordo rame e motivo vegetale attenuato |

L'interazione `library_shelf_names` copre 160×32 pixel a (32,32): il PNG
si estende verso l'alto fino a y=0, mantenendo le due file di scaffali già
presenti nel fondale originale. L'uscita usa gli stessi 32×64 pixel del vecchio
disegno; il rettangolo di transizione resta largo 16 pixel, a x=464.
Pavimento in legno, venature, boiserie e dieci particelle di polvere ferme
sono primitive leggere. Il varco est conserva pavimento continuo, senza anta
o soglia che lo facciano sembrare bloccato.

Il registro sceglie il PNG a ogni disegno dal valore corrente di `memory_1`.
Il lucchetto viene disegnato solo nello stato chiuso. Le lettere e le etichette
usano il font del gioco per essere leggibili a 32 pixel. Non sono stati aggiunti
stati o modificati dialoghi, salvataggi e comportamento degli oggetti.

Rigenerazione dalla radice:

```sh
uv run --project tools python art_src/library/process.py
uv run --project tools python tools/build_assets.py
```

`process.py` riprende la pipeline di `art_src/hub/process.py`: alpha binario
con soglia 128, bounding box, ridimensionamento nearest-neighbor, palette di
24 colori senza dithering e canvas trasparente dell'esatta impronta finale.
Sul solo tappeto attenua saturazione a 0,65 e luminosità a 0,75 prima della
quantizzazione: nella prima prova il bordo dorato attirava troppo l'occhio.
I PNG finali hanno 11–24 colori RGB565 e nessun alpha intermedio; sono stati
validati dal convertitore standard `tools/images.py`.

`originals/bookend.png` e `originals/return_slot.png` sono proposte scartate:
il fermalibri deve essere elettronico, e nella fessura c'è un foglietto, non
un volume. Il build usa i rispettivi originali `_v2.png`; entrambe le revisioni
e i loro prompt sono conservati. Dopo la prima lettura dei fotogrammi sono
stati attenuati tappeto e venature e spostata la seconda pila di libri dalla
boiserie al pavimento.

Gli snapshot 480×320 provengono da `TOMMI_FRAMES` con lo stesso rendering a
fasce del gioco, convertiti da PPM a PNG con Pillow. `before/` conserva la
baseline precedente a qualsiasi modifica; `after/` conserva i fotogrammi finali:

- `library_arrival.png`: arrivo con dialogo e ripiano ancora vuoto prima della comparsa di Bia.
- `library_room.png`: stanza libera con tutti i personaggi.
- `library_new_before.png` / `library_new_solved.png`: prima e dopo la soluzione effettiva.
- `library_dialogue_locked.png` / `library_dialogue_open.png`: dialogo del registro nei due stati (solo `after/`).
- `library_scenery_locked.png` / `library_scenery_open.png`: solo fondale nei due stati.
- `library_puzzle_choice.png`, `library_cart_choice.png`, `library_catalogue_choice.png`: menu della stanza.

Sono stati guardati criticamente i fotogrammi iniziali e finali di arrivo,
stanza libera e soluzione, più i due dialoghi finali. Le lettere, il registro,
l'uscita e i personaggi restano distinti; Bia non è coperta dal ripiano e la
scala resta lontana da lei. Il tappeto non compete più con gli indizi.

Per riprodurre i PNG finali:

```sh
mkdir -p /tmp/tommi-library-frames
TOMMI_FRAMES=/tmp/tommi-library-frames pio test -e test \
  -f test_library_scenery -f test_story_library -f test_hub_library_visuals
uv run --project tools python - <<'PY'
from pathlib import Path
from PIL import Image
for path in Path('/tmp/tommi-library-frames').glob('library_*.ppm'):
    Image.open(path).save(Path('art_src/library/after') / path.with_suffix('.png').name)
PY
```

Verifica del 6 novembre 2026:

- Baseline mirata: 20/20 test, 9,787 s.
- Verifica mirata finale: 21/21 test, 8,715 s.
- `pio test -e test`: 220 passati, 1 saltato, 27 suite, 58,697 s.
  Il solo test saltato è `test_dump_voice_samples`, perché `TOMMI_FRAMES`
  non è impostata nella verifica completa; le acquisizioni mirate usano invece
  esplicitamente questa variabile.
- `uv run --project tools pytest -q tools/tests`: 200 passati, 1,60 s.
- `pio run -e native`: riuscito, 5,366 s.
- `pio run -e esp32`: riuscito, 8,350 s.
- `git diff --check` sui file modificati del task: riuscito.
- Nessun warning o errore nelle tre verifiche C++.

I test esistenti controllano che solo i 32×32 pixel del registro cambino con
`memory_1`, che il disegno sia identico con fasce 32/64/320 e che ogni oggetto
risponda dai punti calpestabili. La parte Library di `test_hub_library_visuals`
verifica soluzione, checkpoint e ripristino; ora controlla anche pausa/ripresa
e conservazione di scaffali e registro durante i dialoghi in entrambi gli stati.
Le modifiche HUB già presenti nello stesso file sono state conservate.

Budget ESP32 misurato prima/dopo nella working tree condivisa:

| | Prima | Dopo | Delta complessivo |
| --- | ---: | ---: | ---: |
| Flash | 916.085 / 3.145.728 (29,1%) | 995.317 / 3.145.728 (31,6%) | +79.232 byte |
| RAM | 54.544 / 327.680 (16,6%) | 54.544 / 327.680 (16,6%) | 0 byte |

Il delta complessivo include anche il lavoro concorrente di STATION e OBSERVER.
Per la sola Biblioteca, pixel e palette aggiungono esattamente 40.548 byte;
i 16 descrittori Image aggiungono 512 byte. L'object file di `library_scenery`
scende da 2.834 a 2.594 byte (-240), senza sezioni data/bss. Vanno aggiunti
i nomi (362 byte) e le voci del registro immagini (128 byte): il delta della
sola Biblioteca è 41.310 byte prima dell'allineamento del linker, circa 41,3 KB
Flash, non l'intero delta della working tree.

I prop separati evitano un fondale da 153.600 byte. Le istanze, inclusi riusi
e ritaglio dell'ultima libreria, visitano al massimo 58.368 pixel indicizzati
per fotogramma. `engine::draw_image` ritaglia la fascia prima di leggere i pixel;
venature, polvere, leggii e registro usano `Canvas::touches`. Non ci sono nuove
allocazioni, framebuffer, cache o stato persistente. Non sono stati misurati
FPS sul display fisico dell'ESP32.

Revisione locale con find-bugs: letti interamente `library_scenery.cpp`,
`process.py`, `prompts.json`, questo README e le aggiunte Library alla suite
condivisa; letti mappa, test Library esistenti e renderer immagini. Verificati
PNG finali, alpha, palette, dimensioni, coordinate, stato dinamico e limiti per
fascia. Nessun problema significativo rilevato. Input esterni, query, auth,
CSRF, crittografia, segreti e rete non sono coinvolti; la scenografia legge
solo un booleano e non muta lo stato. Nessun file degli altri task è stato
corretto o ripulito.

File del task: `src/game/library_scenery.cpp`, sole aggiunte Library in
`test/test_hub_library_visuals/test_hub_library_visuals.cpp`, i 16 PNG
`assets/images/library_*.png` e questa cartella. Nessuna modifica a mappe,
`library_scenery.h`, story, `docs/STORIA.md`, `story_room.*` o `hub_scenery.*`.

Metadati suggeriti, senza operazioni Git:

- Branch: `feat/library-pixel-art`
- Commit: `feat(library): decorate the Biblioteca dei Nomi with pixel art`
- Titolo PR: `Decorate the Biblioteca dei Nomi with original pixel art`
- Descrizione PR pronta da incollare:

```markdown
Replace the Library's flat scenery with 16 original pixel-art props, warm wood
flooring and restrained decoration. Preserve map geometry and interactions;
the black ledger still switches live after memory_1. Include originals,
prompts, reproducible processing and before/after snapshots.

Validation: 220 C++ tests passed (1 skipped), 200 Python tests passed; native
and ESP32 builds passed. Library image data adds 40,548 bytes; total shared-tree
ESP32 Flash is 995,317 bytes (31.6%) and RAM is 54,544 bytes (16.6%).
```

Working tree lasciata per revisione; nessun commit, push, PR, merge o deploy.
