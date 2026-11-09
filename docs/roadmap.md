# TOMMI.exe — Roadmap di implementazione (gioco)

## Stato
Completata: è l'ordine in cui il gioco è stato costruito, tenuto come storico. Il lavoro successivo è in [`piano-espansione.md`](piano-espansione.md).

Tutto si sviluppa e si verifica nel **simulatore PC**: la scheda non serve fino al momento indicato sotto.
Le tappe hardware (A2, A3, E) restano in [`PIANO.md`](PIANO.md). **A2 va fatta appena c'è la scheda, al più tardi prima di M8**, per misurare le prestazioni prima di riempire il gioco di contenuti.

Nessun blocco. Le decisioni ancora aperte (grafica definitiva, melodie, `SETTINGS`) non servono fino a M9–M11.

**Cosa serve installare (Bia)**: Tiled (`sudo pacman -S tiled`), prima di M3.

## Dipendenze

```
M1 strumenti di conversione ─┬─ M2 scene + font + box ─┬─ M4 script + dialoghi ─ M5 salvataggio ─ M6 vertical slice ─ M8 capitoli II–III ─ M9 finale ─ M10 companion
                             └─ M3 stanze + movimento ─┘          │                                                                                           
                                                       M7 audio ──┘ (le voci servono in M4; la musica può arrivare dopo)
M11 grafica definitiva: in qualsiasi momento dopo M3, ogni volta che arrivano dei PNG
```

Corrispondenza con `PIANO.md`:

| Tappa del piano | Milestone |
|---|---|
| B1 | M2 |
| B2 | M3 |
| B3 | M4 |
| B4 | M5 |
| B5 | M7 |
| C1 | M6 |
| D3 | M8 + M9 |
| D4 | M9 |
| C2 + D5 | M10 |
| D2 | M11 |

---

## M1 — Strumenti di conversione delle risorse
### Obiettivo
Un PNG messo in `assets/` compare nel simulatore senza passaggi manuali.

### Attività
1. Creare `tools/` come progetto uv (Python ≥3.11, Pillow con lockfile), con `build_assets.py` e `images.py`: PNG → 8 bit indicizzato con palette RGB565 e controlli (vedi "Sprite e ritratti" nella specifica tecnica).
2. Creare `scripts/prebuild.py` come `extra_scripts = pre:` per tutti gli ambienti. Rigenera solo se le sorgenti sono più recenti. Aggiungere `src/generated/` a `.gitignore`.
3. Creare `engine/image.{h,cpp}`: disegno con ritaglio ai bordi, specchiamento e trasparenza sul canvas.
4. Creare le risorse provvisorie generate da script (`tools/make_placeholders.py`):
   - Tommi, Bia, gatto e NPC come sagome colorate con un'iniziale;
   - un tileset di 8 tile;
   - un ritratto per personaggio.
5. Cambiare la demo di `main.cpp`: il quadrato diventa lo sprite provvisorio di Tommi.

### Verifica
- `uv run --project tools pytest`: PNG semitrasparente rifiutato, troppi colori rifiutati, conversione corretta.
- Modificare il PNG, rilanciare `pio run -e native -t exec` e vedere la modifica.
- `pio run -e esp32` compila.

### Completato quando
Le risorse arrivano dal PNG al simulatore in automatico, e i test di `tools` passano.

### Dipendenze
Nessuna.

---

## M2 — Scene, font e box di dialogo statico
### Obiettivo
È la tappa B1 del piano, più le fondamenta dello stile Undertale.

### Attività
1. Creare `engine/game_loop`: 30 Hz, al massimo 3 tick di recupero. Spostare la logica fuori da `main.cpp`.
2. Creare `engine/scene` + `SceneManager`, con dissolvenza.
3. Creare `font.py` e `engine/font`, con il font di partenza (licenza verificata o font originale) e i caratteri della specifica.
4. Creare `engine/text_layout`: a capo, pagine, rientro di `* `, comandi `{…}`.
5. Creare `engine/dialog_box`: geometria, ritratto e indicatore, con testo statico e senza voce.
6. Aggiungere `[env:test]` e i test Unity di `TextLayout` e `Input`.
7. Scena di prova: schermata nera "TOMMI.exe" → A → dissolvenza → box con una battuta di Bia, con ritratto provvisorio e accenti.

### Verifica
- `pio test -e test` (TextLayout, Input).
- Controllo visivo nel simulatore: bordi, rientro, `è`, `♡`.

### Completato quando
Si passa da una scena all'altra con la dissolvenza, e il box mostra correttamente testo su 3 righe e su più pagine.

### Dipendenze
M1.

---

## M3 — Stanze di Tiled e movimento
### Obiettivo
È la tappa B2 del piano: Tommi cammina in una stanza disegnata con Tiled.

### Attività
1. Creare `maps.py`: `.tmj`/`.tsj` → dati, con i controlli sugli oggetti (la verifica che gli script esistano viene aggiunta in M4).
2. Creare `engine/room`: due livelli di tile e collisioni.
3. Creare `engine/actor` + `sprites.toml`: 4 direzioni, camminata, ordine di disegno per y.
4. Il gatto segue Tommi lungo la sua scia.
5. Uscite tra due stanze provvisorie (`HUB`, `LIBRARY`), con dissolvenza.
6. Strumento F1: mostra collisioni e oggetti.

### Verifica
- pytest su `maps.py`: proprietà mancante → errore; tile specchiato → errore.
- Nel simulatore: niente attraversamento dei muri, si va da una stanza all'altra e si torna indietro dalla porta giusta.

### Completato quando
Si gira tra HUB e LIBRARY con il gatto al seguito.

### Dipendenze
M1. Tiled installato.

---

## M4 — Script, dialoghi animati e voci
### Obiettivo
È la tappa B3 del piano: parlare con Bia nell'HUB, con la scelta del bacino, nello stile completo.

### Attività
1. Creare `story/defs.toml` e `storyc.py`, con tutti i controlli della specifica, e i test pytest.
2. Creare `engine/script_vm` + `ScriptHost`, con i test Unity e un host finto.
3. `DialogBox` animato: velocità, pause, `{shake}`, B per completare, A per avanzare.
4. Creare `engine/choice_menu` con il cuore come cursore.
5. **Prima parte di M7**: `Synth` con la sola voce dei blip, `audio_begin` nel simulatore, `sfx.toml` con le voci dei personaggi.
6. Collegare `npc`/`interact` → script. In `maps.py` aggiungere la verifica che gli script esistano.
7. Scrivere `story/hub.story` con l'incontro con Bia (STORIA §3), usando i flag `kiss_1`.

### Verifica
- `pio test -e test` (VM), pytest (`storyc`).
- A orecchio: voci di Bia e del gatto diverse tra loro; pausa sulla punteggiatura; `NOT NOW` e poi una nuova richiesta funzionano.

### Completato quando
L'incontro con Bia funziona come in STORIA §3, con voci e scelte.

### Dipendenze
M2, M3.

---

## M5 — Salvataggio, checkpoint e pausa
### Obiettivo
È la tappa B4 del piano: lo stato sopravvive al riavvio.

### Attività
1. Creare `SaveData`: CRC, `content_hash`, migrazione per nome, conservazione di `cat_name` e `companion_unlocked`.
2. Implementare `save_read`/`save_write` per PC (file temporaneo + rinomina) ed ESP32 (Preferences).
3. Smistamento all'avvio (FR-01). `checkpoint` e `room` salvano.
4. Pausa (MENU): `RESUME / ITEMS / SOUND`.
5. Strumenti `--room`, `--set`, `--fresh`, `--label` e F2.

### Verifica
- Test Unity di `SaveData` (vedi la tabella nella specifica tecnica).
- Manuale: accettare il bacino, chiudere la finestra, riaprire → `kiss_1` ricordato e si riparte dall'ultima stanza.

### Completato quando
CA-01 è soddisfatto per tutto ciò che esiste a questo punto.

### Dipendenze
M4.

---

## M6 — Vertical slice: prologo, HUB e Biblioteca
### Obiettivo
È la tappa C1 del piano e la "vertical slice" di STORIA §14.

### Attività
1. `boot.story`: prologo con occhi su sfondo nero, scelta P01, dissolvenza verso l'HUB.
2. HUB completo: porta 0/3, specchio, terminale, tre icone dei sigilli che si accendono a seconda dei flag.
3. `library.story` + mappa LIBRARY:
   - Librarian, registro e nota tecnica riesaminabili;
   - L-PUZZLE con `library_errors` e suggerimenti di Bia dopo 2 e 4 errori;
   - L02, sigillo, checkpoint;
   - easter egg G5 al ritorno.
4. LED viola con Bia (FR-14).
5. Inizio del test di **playthrough** (Unity): `@boot` → sigillo 1, risposte sbagliate comprese.

### Verifica
- Il test di playthrough passa.
- Manuale: partita completa della slice, chiusura e riapertura dopo il sigillo → si riprende con `memory_1` e l'icona accesa.

### Completato quando
La slice si gioca dall'inizio alla fine, e CA-03 è soddisfatto per L-PUZZLE.
👉 **Punto di controllo**: provarla insieme prima di continuare (ritmo, voci, dimensione del testo).

### Dipendenze
M5.

---

## M7 — Audio completo
### Obiettivo
Effetti e musica, sul PC e nel codice per l'ESP32.

### Attività
1. `Synth` a 4 voci, coda di comandi lock-free, mixer.
2. `audio.py`: `.mus` → note, con la verifica della durata delle battute; `sfx.toml` → effetti.
3. Comandi `music`/`sfx` nella VM, impostazione del sonoro salvata.
4. ESP32: I2S DAC con il controllo dell'amplificatore su IO4. Deve compilare; la prova sulla scheda avviene con A2.
5. Tre musiche provvisorie (calma, biblioteca/stazione, Observer).

### Verifica
- pytest su `audio.py`.
- A orecchio nel simulatore: nessun click al cambio di musica, `music stop` dà il silenzio vero.

### Completato quando
FR-13 è soddisfatto nel simulatore.

### Dipendenze
La prima parte è dentro M4. Il resto può andare in parallelo con M5 e M6.

---

## M8 — Capitoli II e III
### Obiettivo
È la tappa D3 del piano, prima parte.

### Attività
1. Stanza della stazione:
   - pioggia, fatta con poche linee animate nel livello `over` o con un effetto disegnato;
   - Clockkeeper e terminale meteo;
   - C-PUZZLE come tre scelte in sequenza, con azzeramento se sbagliate, e `clock_errors`;
   - disegno e scelta C01 (`saw_heart`), bacino 2, easter egg del mercatino.
2. Stanza dell'Observer:
   - O01 con `trusted_bia`, O02 con `observer_errors`;
   - `{shake}` sull'Observer;
   - LED rosso al reveal; bacino 3.
3. `ITEMS` mostra il disegno.
4. Playthrough esteso fino al sigillo 3.

### Verifica
- Il playthrough passa.
- Manuale: entrambi i rami di C01 e di O01.

### Completato quando
I tre sigilli si ottengono, e CA-03 è soddisfatto per C e O.

### Dipendenze
M6. A2 fatta, oppure il rischio sulle prestazioni accettato esplicitamente.

---

## M9 — Porta, finale, nome ed epilogo
### Obiettivo
È la tappa D3/D4 del piano: la storia si gioca fino in fondo.

### Attività
1. HUB con i tre sigilli e H02. Finale F01, scena del disegno (con il cuore se `saw_heart`), F02 `NOT YET` in loop.
2. `NameEntryScene`: validazione FR-10, `EDIT` senza perdita del testo, scrittura unica e rilettura di controllo.
3. Epilogo:
   - variante del segreto se `kiss_1..3`;
   - schermata finale, poi `story_completed` + passaggio al companion.
4. Test Unity della validazione del nome. Playthrough completo (CA-04).

### Verifica
- `pio test -e test` (nome, playthrough).
- Manuale CA-01 sulla conferma del nome: chiudere la finestra subito prima e subito dopo `CONFIRM`.

### Completato quando
CA-01, CA-04 e CA-05 sono soddisfatti.

### Dipendenze
M8.

---

## M10 — Companion Mode
### Obiettivo
Sono le tappe C2 e D5 del piano.

### Attività
1. Occhi disegnati con primitive e i 9 stati, ammiccamento casuale.
2. Reazioni ad A e B, sonno quando nessuno lo usa, e luminosità ridotta.
3. Menu `TALK / BIA / MEMORIES / SETTINGS / REPLAY`, con le battute da `companion.story` e un tempo minimo tra l'una e l'altra.
4. `REPLAY` con conferma: `replay_active`, gli altri flag azzerati, nome conservato.
5. Tocco sugli occhi → `HAPPY` (solo sulla scheda; nel simulatore con il mouse).

### Verifica
- Test Unity della transizione di `REPLAY` (quali flag restano).
- Manuale CA-06.

### Completato quando
FR-11 e CA-06 sono soddisfatti.

### Dipendenze
M9.

---

## M11 — Grafica definitiva (ricorrente)
### Obiettivo
Sostituire le risorse provvisorie appena arrivano i PNG veri (D2 del piano).

### Attività, per ogni lotto
1. Ripulire i PNG: dimensioni, niente semitrasparenze, palette.
2. Copiarli in `assets/` con gli stessi nomi.
3. Aggiornare `sprites.toml`/`portraits.toml` se cambiano fotogrammi o espressioni.

### Verifica
La build accetta i file; controllo visivo nel simulatore.

### Completato quando
Non resta nessuna risorsa provvisoria.

### Dipendenze
M3 per gli sprite, M2 per i ritratti.

---

## Verifica finale del sistema
- `pio test -e test` e `uv run --project tools pytest` passano tutti e due; `pio run -e esp32` compila.
- Una persona diversa da Tommi finisce il gioco nel simulatore (CA-07), poi sulla scheda (F1 del piano).
- Su scheda:
  - fluidità accettabile in ogni stanza;
  - spegnimento a ogni checkpoint e durante la conferma del nome (CA-01);
  - audio senza fruscio quando c'è silenzio.

## Rimandato
- Stanze con scorrimento, più slot di salvataggio, traduzioni.
- Occhi del companion come sprite al posto delle primitive.
- Easter egg sul Pokémon, sulla stampante 3D e sulla dashboard dell'auto (STORIA §11).
