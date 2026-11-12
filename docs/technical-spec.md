# TOMMI.exe — Specifica tecnica (motore e contenuti)

## Stato
Implementata. Resta il riferimento per formati e scelte; dove il codice si è evoluto, fa fede il codice. Il comportamento atteso è in [`product-spec.md`](product-spec.md), l'ordine in cui è stato costruito in [`roadmap.md`](roadmap.md).

## Fondamenta (da A1)
- **`platformio.ini`**: ambienti `native` (SDL2), `esp32` (espressif32@7.1.3, Arduino 2.0.17), `esp32_usb` (comandi dalla tastiera del PC, vedi [`prova-scheda.md`](prova-scheda.md)) e `test`; LovyanGFX@1.2.33.
- **`src/platform/platform.h`**: `init`, `display`, `buttons` (maschera di 7 bit), `millis`, `log`. Implementazioni in `platform/pc` e `platform/esp32`.
- **`src/engine/renderer`**: disegno a fasce. Lo schermo 480×320 a 16 bit (300 KB) non sta in RAM, quindi si disegnano 10 fasce da 480×32 (30 KB ciascuna), alternando due buffer: mentre una fascia va al display in DMA si disegna la successiva. Ogni funzione di disegno lavora in coordinate dello schermo intero su un `Canvas` che scarta ciò che cade fuori dalla fascia.
- **`src/engine/input.h`**: antirimbalzo di 5 ms, `poll()` a ogni giro del loop, `update()` a ogni tick, pressioni tenute in memoria fino al tick.
- **`src/main.cpp`**: crea `GameLoop`, stato e sintetizzatore; la logica gira a 30 Hz.

## Struttura

```
assets/                       sorgenti grafiche e audio (modificate da Bia)
  palette/                    (facoltativo) palette di riferimento
  tilesets/*.tsj + *.png      tileset di Tiled (32×32)
  maps/*.tmj                  stanze di Tiled (15×10)
  sprites/*.png + sprites.toml  fogli di sprite e animazioni
  portraits/*.png + portraits.toml  facce 64×64 con espressioni (32×32 provvisorie, disegnate 2×)
  images/*.png                immagini singole (sigilli, disegno di Zurigo, cuore…)
  fonts/main.png + main.toml  font pixel a larghezza variabile
  audio/music/*.mus           musiche in formato a note
  audio/sfx.toml              effetti e voci dei personaggi
story/
  defs.toml                   personaggi, flag, contatori, oggetti
  *.story                     script (un file per capitolo)
tools/                        progetto uv (Python ≥3.11, unica dipendenza: Pillow)
  build_assets.py             entry point: converte tutto in src/generated/
  storyc.py, maps.py, images.py, font.py, audio.py
  tests/                      pytest
scripts/prebuild.py           extra_script di PlatformIO che lancia tools/
src/
  platform/                   (esistente) + audio e salvataggio
  engine/                     generico, non sa nulla di TOMMI
  game/                       stanze, scenografie, scene speciali (nome, compleanno), Companion Mode
  generated/                  creato dalla build, in .gitignore
test/                         test Unity nativi (pio test -e test)
```

## Componenti

### Piattaforma (estensione di `platform.h`)
- **`audio_begin(sample_rate, fill_fn)`**: il motore fornisce una funzione che riempie un buffer di campioni `uint8_t` a 11025 Hz.
  - **PC**: dispositivo audio SDL (`SDL_InitSubSystem(SDL_INIT_AUDIO)`, callback).
  - **ESP32**: DAC integrato su IO26 attraverso il driver I2S legacy in modalità `I2S_MODE_DAC_BUILT_IN`, con l'amplificatore abilitato su IO4 (attivo basso) solo mentre c'è suono. Sulla scheda funziona: la prova con lo stesso driver I2S ha suonato (vedi [`prova-scheda.md`](prova-scheda.md)); il ripiego con timer e `dacWrite` non è servito.
- **`save_read(buf, len)` / `save_write(buf, len)`**:
  - **PC**: file `save.bin` nella cartella da cui si avvia il programma (con `pio`, la radice del repository), scritto su un file temporaneo e poi rinominato (rinomina atomica);
  - **ESP32**: `Preferences`, una sola chiave binaria. In NVS la scrittura di una chiave è atomica: dopo uno spegnimento resta il valore vecchio o quello nuovo.
- **`set_led(r, g, b)`** e **`set_backlight(0..255)`**. Sul PC il LED è un quadratino nell'angolo della finestra. Sull'ESP32 il LED RGB posteriore resta spento: i tre pin sono tenuti alti, senza PWM, e `set_led` non li modifica. Le spie degli enigmi sono disegnate sul display.
- **`args()`** (solo PC): argomenti da riga di comando per gli strumenti di sviluppo.

### Motore (`src/engine/`)

#### Game loop
- Logica a 30 Hz fissi, con al massimo 3 tick di recupero per fotogramma.
- Un solo disegno dopo i tick di ogni fotogramma.
- `Input::poll` a ogni giro del loop.

#### Scene
- Interfaccia `Scene { enter(), update(Input&), draw(Canvas&), exit() }`.
- `SceneManager` gestisce le transizioni con dissolvenza al nero: la luminosità del canvas viene scalata pixel per pixel, in 8 passi.
- Scene previste:
  - `RoomScene`: esplorazione, script, dialoghi, pausa;
  - `NameEntryScene`: tastiera per il nome;
  - `CompanionScene`.

#### Immagini
- Formato unico: 8 bit indicizzato, con palette RGB565 propria di ogni immagine. L'indice 0 è trasparente.
- Disegno con ritaglio ai bordi e specchiamento orizzontale (così "camminata a destra" si ottiene da "camminata a sinistra").
- I dati stanno in flash come `const` e non vengono mai copiati in RAM.

#### Font
- Font bitmap a larghezza variabile, letto da un'immagine PNG: celle alte 12 px, interlinea 10.
- Caratteri: ASCII stampabile più `à è é ì ò ù Ü ♡ …`.
- Il testo è UTF-8 e viene decodificato solo per questo sottoinsieme: un carattere sconosciuto diventa `?`.

#### Testo
- `TextLayout`: a capo per parole, calcolato con le larghezze reali dei caratteri, divisione in pagine da 3 righe, rientro dopo `* `.
- Comandi dentro il testo: `{p:ms}`, `{s:n}`, `{shake}…{/shake}`, `{CAT_NAME}`.
- L'impaginazione si fa **in esecuzione**, perché `{CAT_NAME}` cambia la lunghezza delle righe. La build non rifà l'impaginazione: avvisa se una battuta supera i 102 caratteri visibili (3 righe da 34), contando `{CAT_NAME}` come 10.

#### Box di dialogo (`DialogBox`)
- **Geometria** (pixel del display, 480×320; testo ingrandito 2×):
  - box x 12–467, alto 100 px; in basso (y 208), o in alto (y 12) se il giocatore ha y > 192;
  - bordo neutro bianco di 4 px; ritratto 64×64 a x+16, testo a x+96 con il ritratto e a x+16 senza.
- **Bordi contestuali**: gatto arancione frastagliato con impronte feline; Bia viola con scintille, bacini rosa con cuori; Bibliotecario pergamena con libri; Clockkeeper azzurro con orologi gialli; Observer verde acqua con occhietti; SYSTEM azzurro chiaro con parentesi. Pioggia blu con gocce, mana viola con rombi. I bordi laterali occupano al massimo 8 px; i motivi in alto e in basso arrivano a 16 px, prima del ritratto e del testo. Le scelte mantengono il bordo neutro.
- `StoryRoom` sceglie il bordo a ogni battuta: bacini di Bia, poi parole intere sul mana, identità del Clockkeeper, parole sulla pioggia, infine voce del personaggio. La battuta successiva riparte dal proprio stile; niente stato grafico nel salvataggio.
- La battuta dopo l'easter egg dei 17 DOWN usa `CatEgg`: cornice e impronte sfumano tra gli stessi colori degli occhi, con ciclo di 90 tick (3 secondi), finché il dialogo resta aperto. Il tempo avanza solo nell'update; il rendering a fasce non lo modifica. Aprire un'altra battuta reimposta lo stile e il punto iniziale del ciclo.
- **Avanzamento**: alla velocità del personaggio (lettere per tick).
- **Voce**: a ogni lettera "sonora" (lettere e numeri, ogni `voice_every` lettere) parte `Audio::blip(voice)`.
- **Tasti**: B mostra subito tutta la pagina; A, a pagina completa, passa alla successiva o chiude.
- **Indicatore**: un triangolino lampeggiante quando la pagina è completa.

#### Scelte (`ChoiceMenu`)
- Dentro lo stesso box.
- 2 opzioni affiancate (sinistra/destra), da 3 a 8 una sotto l'altra (su/giù). Si vedono quattro righe: oltre, la lista scorre con il cursore e due frecce a destra indicano le opzioni nascoste sopra o sotto.
- Cuore ♡ come cursore; A conferma; suoni di selezione e conferma.

#### Stanze (`Room`)
- Generate da Tiled. Due livelli di tile: `ground`, e `over`, disegnato sopra i personaggi.
- Le collisioni vengono dalla proprietà `solid` dei tile e dagli oggetti di tipo `wall`.
- Gli oggetti sono tipizzati (vedi "Formato delle mappe").
- Il disegno di 150 tile per livello a ogni fotogramma ha un costo trascurabile: niente buffer di sfondo in RAM.

#### Personaggi in scena (`Actor`)
- Posizione in pixel e direzione (4 direzioni).
- Animazione da `sprites.toml` (`idle_down`, `walk_down`…).
- Collisione con un rettangolo 12×8 ai piedi.
- Movimento: 3 px per tick (`kSpeed`, 90 px/s).
- Chi segue Tommi (`RoomScene::follower()`, oggi Bia) ricalca gli ultimi 10 passi di Tommi (`kTrail`). Se Tommi torna su un punto già nella scia, il giro intermedio si cancella e lei resta ferma invece di andargli incontro attraversandolo. Se le cammina addosso si scansa di lato, appena in tempo perché i piedi non si tocchino, e riprende la scia dopo che lui è passato.
- `follower_arrives_later(tick)`: entrando in una stanza chi segue resta nascosto per quei tick, poi compare sulla soglia dell'uscita più vicina allo spawn di Tommi (aspettando dietro la porta finché lui ci sta sopra) e lo insegue con il percorso a mezzi tile finché non può tornare sulla scia in linea retta. `StoryRoom` lo usa nell'HUB quando il flag salvato `bia_catching_up` è acceso (`special bia_follow_later`, fine della Biblioteca); il flag si spegne entrando nell'HUB, prima del salvataggio.
- Ordine di disegno per y.

#### Interazione
- A guarda una striscia larga quanto i piedi e profonda 18 px (`kReach`) davanti a Tommi, nella direzione in cui è girato: risponde ciò che si tocca da qualunque lato, mai ciò che sta oltre. Vince il `npc` o l'`interact` che contiene il vecchio punto davanti a Tommi (mezzo tile avanti), altrimenti quello che occupa più striscia; a pari merito l'NPC. Un NPC viene considerato solo se i suoi piedi sono davanti a Tommi: la testa di chi lo segue da dietro non basta per avviare una conversazione.
- Le `exit` scattano quando il giocatore ci entra. Tutti gli ingressi delle stanze sono `exit`: nell'HUB i passaggi chiusi sono strisce di pavimento davanti alla soglia, con `enabled_if` sul sigillo e un `trigger` gemello (`visible_if: !sigillo`) che dice il messaggio di chiusura.
- I `trigger` scattano all'ingresso, una sola volta se hanno `once`; senza `once` di nuovo a ogni nuovo ingresso. Una stanza ha al massimo 64 oggetti (`maps.py`), uno per bit della maschera dei trigger.

#### Script (`ScriptVM`)
- Esegue il bytecode generato da `storyc`.
- È **uno solo e cooperativo**: esegue istruzioni finché non incontra una che blocca (battuta, scelta, attesa, dissolvenza, movimento, cambio stanza), poi riprende al tick successivo.
- Mentre uno script è attivo, il giocatore non si muove.
- Chiede l'esecuzione delle istruzioni attraverso un'interfaccia `ScriptHost`. È questo che rende la VM testabile senza grafica.

#### Stato (`GameState`)
- Flag booleani e contatori `uint8_t`, con gli id generati da `defs.toml`.
- `cat_name` (11 byte ASCII, terminato da zero), `checkpoint` (stanza e punto di ingresso), impostazioni (sonoro).

#### Salvataggio (`SaveData`)
- Contenuto:
  - `magic`, `format_version`;
  - `content_hash` (hash dei nomi dei flag, così aggiungere un flag non rovina i salvataggi esistenti);
  - stato, CRC32.
- Lettura:
  - se il CRC è sbagliato, il salvataggio viene ignorato;
  - se `content_hash` è diverso, i flag si copiano **per nome**: la build genera una tabella nome→id, e i nomi che non esistono più si scartano.
- `cat_name` e `companion_unlocked` vengono sempre conservati.

#### Audio (`Synth`)
- 4 voci:
  - 2 a onda quadra (duty 12/25/50%);
  - 1 triangolare;
  - 1 di rumore.
- Mixer a 8 bit senza segno.
- **Blip**: brevi inviluppi (20–60 ms) sulla voce dedicata ai dialoghi, con altezza ± una variazione casuale.
- **Effetti sonori**: sweep di frequenza e inviluppo, definiti in `sfx.toml`.
- **Musica**: una melodia a note in loop sul canale triangolare, che lascia il posto agli effetti triangolari.
- **Comunicazione con il motore**: attraverso una coda di comandi lock-free (un produttore, un consumatore). Su PC la callback SDL gira in un altro thread, sull'ESP32 nell'ISR o nel task I2S.

### Gioco (`src/game/`)
- **Contenuti**: legano lo script ai contenuti generati: tabelle di stanze, personaggi, voci, ritratti.
- **`NameEntryScene`**:
  - griglia A–Z, a–z, 0–9, spazio, `⌫`, `DONE`; i tasti si toccano anche col pennino;
  - validazione secondo FR-10;
  - alla conferma: una sola `save_write` con `cat_name` e `companion_unlocked`, e verifica rileggendo. Poi ritorna allo script.
- **Schermate dei crediti**: script con immagini (`show`).

### Companion (`src/game/companion_room`)
- Macchina a stati degli occhi, guidata da timer e tasti.
- Occhi disegnati con primitive (ellissi, palpebre come rettangoli neri): nessun asset obbligatorio, che si potrà sostituire con sprite più avanti.
- Il menu riusa `DialogBox` e `ChoiceMenu`; le battute vengono dallo script (`@companion_talk_*`).

## Formati dei contenuti

### `story/defs.toml`
```toml
[speakers.BIA]
portrait = "bia"          # assets/portraits/bia_*.png
voice = "bia"             # in assets/audio/sfx.toml [voices.bia]
speed = 1                 # lettere per tick (30 Hz)
asterisk = true
show_name = false
led = "#a040ff"           # LED quando parla (facoltativo)

[speakers.SYSTEM]
voice = "system"
asterisk = false

[flags]
bool = ["memory_1", "memory_2", "memory_3", "cat_drawing", "saw_heart", "trusted_bia",
        "kiss_1", "kiss_2", "kiss_3", "companion_unlocked", "story_completed", "replay_active"]
counter = ["library_errors", "clock_errors", "observer_errors"]

[items]
cat_drawing = { image = "pink_cat_notes", name = "POST-IT ROSA" }
```

### Linguaggio `.story`
Una istruzione per riga. `#` inizia un commento. Il rientro conta solo dentro `choice`.

| Sintassi | Effetto |
|---|---|
| `@etichetta` | punto di ingresso (globale e unico) |
| `BIA: testo` / `BIA[smile]: testo` | battuta, con espressione facoltativa |
| `: testo` | descrizione, senza personaggio (voce neutra) |
| `choice` + righe `"Testo" -> etichetta [if flag]` | menu di scelta |
| `set f` / `clear f` / `inc c` / `reset c` | modifica dello stato |
| `if f -> lbl`, `if not f -> lbl`, `if c >= 2 -> lbl` | salto condizionato |
| `goto lbl` / `call lbl` / `return` / `end` | flusso |
| `wait 500` | attesa in ms |
| `fade out` / `fade in` | dissolvenza |
| `room HUB spawn_name` | cambio stanza (salva il checkpoint) |
| `move cat to spawn_name` / `move bia 2 0` / `face cat left` | personaggi |
| `walk bia to spawn_name` | l'attore cammina fino allo spawn; lo script aspetta che arrivi |
| `special bia_follow` / `special bia_stay` | Bia segue Tommi da una stanza all'altra / si ferma dov'è (flag `bia_following`) |
| `special bia_follow_later` | Bia resta nella stanza e lo raggiunge nell'HUB dopo che lui è uscito (flag `bia_catching_up`) |
| `show actor bia` / `hide actor bia` / `show image seal_book 120 40` / `hide image` | visibilità |
| `music library` / `music stop` / `sfx kiss` | audio |
| `led #ff0000` / `led off` | LED |
| `give cat_drawing` | inventario (imposta il flag dell'oggetto) |
| `checkpoint` | salvataggio immediato |
| `special name_entry` / `special companion` | passa a una scena C++ |

Il compilatore (`tools/storyc.py`) controlla e si ferma con un errore `file:riga` se trova:
- etichette mancanti o duplicate;
- personaggi, espressioni, flag, voci, suoni, immagini o stanze inesistenti;
- `choice` senza opzioni;
- codice irraggiungibile dopo `goto` o `end`.

Una battuta oltre i 102 caratteri visibili produce solo un avviso.

L'output è `src/generated/story.{h,cpp}`:
- un array `uint16_t` di bytecode;
- una tabella di stringhe UTF-8;
- una tabella etichetta→offset;
- gli enum dei flag e la tabella nome→id usata dal salvataggio.

### Mappe di Tiled
- Formato JSON, `.tmj`, con tileset esterni `.tsj`.
- Dimensioni: 15×10 tile da 32 px. Livelli tile: `ground` e `over` (facoltativo).
- Livello oggetti `objects`, con il tipo nel campo *Class* di Tiled:

| Classe | Proprietà |
|---|---|
| `spawn` | il nome dell'oggetto è il nome del punto di ingresso |
| `npc` | `actor` (es. BIA), `script`, `facing`, `visible_if` (facoltativa) |
| `interact` | `script`, `visible_if` (facoltativa) |
| `exit` | `to_room`, `to_spawn`, `enabled_if` (facoltativa) |
| `trigger` | `script`, `once` (bool) |
| `wall` | rettangolo di collisione in più; con `visible_if` vale solo finché la condizione è vera (gli oggetti di Bia, finché sono per terra) |

`maps.py` controlla che script, flag e spawn esistano. I flag dei tile (H/V) non sono supportati e producono un errore.

### Sprite e ritratti
- Gli sprite arrivano da PixelLab (128×128) e si importano con `tools/import_pixellab.py`, che li riduce di un fattore intero (1/2 per le persone, 1/3 per gatto e Clockkeeper) tenendo per ogni blocco il colore più frequente e il contorno scuro. Ogni `<nome>.png` (una riga per direzione) ha accanto `<nome>.toml` con fotogramma, punto d'appoggio dei piedi e animazioni.
- I ritratti si chiamano `bia_neutral.png`, `bia_smile.png`, …, e `portraits.toml` indica l'espressione predefinita.
- **Controlli sulle immagini**:
  - dimensioni multiple del fotogramma;
  - al massimo 255 colori più la trasparenza;
  - i pixel semitrasparenti vengono rifiutati, così si scopre subito l'arte da AI non ripulita.

### Musica `.mus`
I file in `assets/audio/music/` sono TOML. Ogni brano contiene una melodia originale in loop:

```toml
volume = 14
notes = [[262, 480], [330, 240], [0, 240]]
```

Ogni coppia indica frequenza in Hz e durata in millisecondi. Frequenza `0` significa pausa; le note usano 20–5000 Hz, durate 1–5000 ms, volume 0–127 e da 1 a 256 note. `tools/audio.py` genera le sequenze e la ricerca per nome; `storyc.py` verifica l'esistenza del brano usato da `music`.

Ogni stanza ha il suo brano: `calm` l'HUB, `library` la Biblioteca, `station` la Stazione, `aula` l'aula, `observer` l'Osservatore. Il finale e il companion restano in silenzio salvo voci ed effetti. Una richiesta dello stesso brano non lo fa ripartire. Cambio e arresto usano una breve dissolvenza di circa 10 ms. L'audio disattivato mantiene il tempo musicale.

Il mixer resta a quattro voci: la musica occupa il canale triangolare quando non è usato da un effetto; un effetto triangolare ha precedenza, mentre il tempo del brano continua. La notazione multicanale con tempo e battute resta un'eventuale estensione futura.

## Pipeline di build
- `scripts/prebuild.py` è un `extra_scripts = pre:` in tutti gli ambienti. Lancia `uv run --project tools python tools/build_assets.py`.
- Lo script rigenera `src/generated/` solo se una sorgente è più recente dell'output.
- Un errore di conversione blocca la build, con un messaggio `file:riga`.
- `uv` è già installato. Pillow viene fissato in `tools/uv.lock`.

## Strumenti di sviluppo (solo `native`)
Avvio: `pio run -e native -t exec`; per gli argomenti, `pio run -e native -t exec -a --fresh`.
- `--fresh`: parte dal prologo senza caricare `save.bin`. Il file non viene cancellato, ma il primo salvataggio della nuova partita lo sovrascrive.
- Non ancora implementati (erano previsti): `--label`, `--room`, `--set`, F1 (collisioni) e F2 (flag a schermo).

## Prestazioni e memoria
- **RAM**:
  - due fasce di schermo, 2×30 KB;
  - stato e VM sotto 2 KB;
  - stanza: indici dei tile 2×150 byte;
  - buffer audio 2×256 byte.
- **Flash**:
  - nell'ambiente `esp32` si passa a `board_build.partitions = huge_app.csv` (3 MB per l'app) appena le risorse superano 1 MB;
  - stima totale delle risorse sotto 1 MB: le immagini sono piccole e indicizzate, la musica è fatta di note.
- **Rischi da misurare in A2 sulla scheda**: il tempo di `present()` (atteso 15–25 fps) e il costo della dissolvenza per pixel. Se la dissolvenza è troppo lenta, si sostituisce con una "tendina" di righe nere.

## Strategia di test

| Cosa | Dove | Cosa deve dimostrare |
|---|---|---|
| Compilatore `.story` | pytest (`tools/tests`) | ogni errore della lista dà `file:riga`; bytecode di esempio stabile |
| Conversione delle mappe e immagini | pytest | proprietà mancanti o sbagliate rifiutate; PNG semitrasparente rifiutato |
| `TextLayout` | Unity (`pio test -e test`) | a capo, pagine, rientro di `* `, `{CAT_NAME}` lungo, UTF-8 con accenti e ♡ |
| `ScriptVM` | Unity, `ScriptHost` finto | salti, condizioni, call/return, scelte, contatori |
| `SaveData` | Unity | andata e ritorno; CRC sbagliato → ignorato; flag rinominati → migrazione per nome; `cat_name` conservato |
| Validazione del nome | Unity | regole di FR-10 |
| `Input` | Unity, `buttons()` finto | antirimbalzo, pressioni brevi tenute in memoria |
| **Playthrough** | Unity: VM + `GameState` reali, host finto | da `@boot` all'epilogo con le risposte di riferimento, comprese quelle sbagliate e i suggerimenti; flag finali come in STORIA §13 (CA-04) |
| Esperienza (box, voci, ritmo) | manuale nel simulatore | CA-08, CA-07 |

Ambiente `[env:test]`:
- `platform = native`, `build_src_filter` senza `main.cpp` e con `platform/fake/`, `test_build_src = yes`;
- la piattaforma finta è in `src/platform/fake/`, gli aiuti condivisi dei test in `test/support/`.

## Decisioni e alternative
- **Script in file di testo compilati in bytecode**, scartato C++ diretto:
  - Bia modifica le battute senza toccare il codice;
  - la validazione avviene durante la build;
  - il playthrough si testa senza grafica.
  - Costo: un compilatore Python di circa 500 righe e una VM di circa 300.
- **Compilazione in build**, scartato l'interprete di testo sulla scheda: errori prima di caricare il firmware, nessun parser e niente stringhe da analizzare sull'ESP32.
- **Una sola VM cooperativa**, scartati script paralleli: la storia è lineare e le scene non hanno animazioni simultanee indipendenti.
- **Stanze da una schermata e tile ridisegnati a ogni fotogramma**, scartati telecamera e cache dello sfondo: `STORIA.md` le prevede così, e si risparmiano RAM e complessità.
- **Immagini a 8 bit con palette per immagine**, scartate palette globale e 4 bit:
  - si possono usare subito gli sprite provvisori o da AI senza decidere ora la palette;
  - la flash basta comunque.
  - Si potrà passare a 4 bit se lo spazio si stringe.
- **Sintetizzatore al posto di campioni audio**: occupa pochissima flash, la voce di ogni personaggio è un parametro, e funziona allo stesso modo con il DAC a 8 bit.
- **TOML per i metadati**: `tomllib` è già nella libreria standard di Python, quindi non servono dipendenze.

## Blocchi tecnici aperti
Nessuno. L'uscita audio I2S è stata provata sulla scheda; il font è originale, disegnato da `tools/make_font.py`.

## Effetti delle stanze implementati

`RoomScene::draw_background` inserisce pavimento, pareti e dettagli piatti dopo i tile di base. I mobili passano da `draw_objects(canvas, min_y, max_y)`, intercalati agli attori in ordine di piedi: la base dell'oggetto determina chi gli sta davanti o dietro. Le collisioni seguono la base a pavimento, non tutta l'immagine. `draw_actor_overlay` mantiene dettagli come gli occhi del gatto nella profondità del corpo. `StationEffects` e `ObserverEffects` disegnano con le primitive del canvas e senza immagini a pieno schermo o nuove allocazioni nel ciclo di gioco. Le collisioni e le posizioni interattive restano quelle delle mappe Tiled.

Lo stato avanza soltanto in `update`, una volta per tick: il disegno delle fasce è privo di effetti sul tempo, e la pausa ferma le animazioni. La pioggia è sopra gli attori ma sotto immagini, dialoghi e scelte. In presenza di un'immagine, dialoghi e scelte usano il riquadro in basso per lasciare visibili i post-it.

- `special station_calm`: attenua la pioggia per 90 tick e avvia l'orologio centrale. Il rientro con `memory_2` ripristina subito il tempo asciutto.
- `special station_train`: attende l'arrivo del treno (72 tick) e l'apertura delle porte (18 tick) prima della battuta e del ritorno all'HUB.
- `special observer_reveal`: attiva gli effetti della stanza risolta senza cambiare l'apertura dell'occhio.
- L'occhio resta aperto dopo la soluzione, durante il saluto e al rientro; continua a sbattere la palpebra. `memory_3` ripristina gli effetti della stanza risolta, `seen_observer_exit` evita di ripetere il saluto.
- `special cat_heart` e `special bia_heart`: cuoricino che sale per 45 tick sopra la testa del gatto (a ogni `ACCAREZZA`) o di Bia (bacino accettato), in tutte le stanze.
- `special cat_purr`: dalla decima carezza il gatto si gira verso lo schermo e chiude gli occhi per tutta la battuta e altri 30 tick, accompagnato da `sfx purr`. Le palpebre si disegnano in punti fissi, quindi in quel periodo lo sprite resta fermo sul fotogramma 0 (`Actor::still`).
