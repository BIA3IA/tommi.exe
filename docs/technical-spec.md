# Architettura e contenuti

Il gioco condivide motore e contenuti fra ESP32, simulatore PC e test nativi.
Le istruzioni di avvio sono nel [README](../README.md); pin e caricamento del
firmware nella [guida hardware](hardware.md).

## Organizzazione

| Area | Responsabilità |
|---|---|
| `src/platform/` | Display, tasti, touch, audio, persistenza e gestione del sonno |
| `src/engine/` | Ciclo di gioco, rendering, scene, attori, dialoghi e VM |
| `src/game/` | Stanze, scenografie, enigmi, pausa, nome del gatto e companion |
| `story/` | Dialoghi e logica degli eventi in `.story`; definizioni in `defs.toml` |
| `assets/` | Risorse grafiche, mappe, font e audio usati dalla build |
| `tools/` | Convertitori Python e relativi test |
| `src/generated/` | Sorgenti C++ generati dalla build, esclusi da Git |
| `test/` | Test Unity con piattaforma finta e aiuti condivisi in `support/` |

La piattaforma espone il contratto in
[`platform.h`](../src/platform/platform.h). Le implementazioni sono `pc/`
(SDL2), `esp32/` e `fake/` per i test. La configurazione di compilazione è in
[`platformio.ini`](../platformio.ini): C++17, LovyanGFX e quattro ambienti,
`native`, `esp32`, `esp32_usb` e `test`.

## Ciclo di gioco e rendering

`GameLoop` aggiorna la logica ogni `1000 / 30` millisecondi, con un massimo di
tre tick di recupero prima del disegno. Il rendering copre uno schermo 480×320
con dieci fasce alte 32 pixel. Due buffer RGB565 da 30 KiB si alternano:
mentre una fascia viene inviata al display via DMA, si prepara la successiva.

Ogni funzione disegna in coordinate dello schermo intero su un `Canvas` che
ritaglia alla fascia corrente. Il disegno non deve far avanzare timer,
contatori o numeri casuali: viene richiamato una volta per fascia. Lo stato
delle animazioni avanza in `update()`.

Il touch distingue il contatto iniziale, il click al rilascio e il trascinamento.
Uno spostamento oltre 12 pixel o una pressione di almeno 180 ms avvia il
movimento; il rilascio ferma Tommi e non produce un click dopo un trascinamento.
Il movimento usa le stesse collisioni dei tasti. Il tap vale A, mentre le
scelte usano le hitbox del proprio layout. MENU e B sul margine destro si
spostano sotto il riquadro quando il dialogo occupa la parte alta.

`Input` conserva le pressioni fra due tick. I tasti hanno un debounce di 5 ms
e vengono letti anche fra le fasce; il touch richiede 80 ms senza contatto
prima di considerare un rilascio.

`SceneManager` gestisce `enter`, `update`, `draw` ed `exit`, con dissolvenze
al nero. Durante una transizione la scena continua ad aggiornarsi senza input.
Le scene del gioco sono titolo, `StoryRoom`, `NameEntryScene`, `BirthdayScene`
e `CompanionRoom`.

## Stanze e personaggi

Le mappe comprendono `HUB`, `LIBRARY`, `STATION`, `AULA`, `OBSERVER` e `VOID`.
Quest'ultima ospita prologo, finale e companion su sfondo nero. La storia
attraversa quattro memorie; i relativi flag sono `memory_1`, `memory_2`,
`memory_aula` e `memory_3`.

`RoomScene` gestisce tile, collisioni, movimento e interazioni. Gli attori si
muovono di 3 pixel per tick, con collisioni ai piedi. A interagisce con una
striscia davanti al personaggio; uscite e trigger si attivano entrando nella
loro area. Bia può seguire la scia di Tommi, fermarsi nella stanza o raggiungerlo
più tardi. Le posizioni interattive e i muri sono nelle mappe Tiled.

`StoryRoom` collega la stanza alla VM e allo stato persistente. Le scenografie
in `src/game/` disegnano pavimenti e pareti dopo i tile, poi intercalano mobili
e attori secondo la loro posizione verticale. Pioggia, treno, magia ed effetti
dell'Osservatore usano le primitive del canvas.

Le letture successive degli oggetti sono gestite da `ObjectBarks`, dal catalogo
[`object_bark_catalog.h`](../src/game/object_bark_catalog.h) e da
[`object_repeats.story`](../story/object_repeats.story). Le varianti usano un
mazzo senza ripetizioni immediate e non cambiano la progressione. Il mazzo è
locale alla sessione; i flag di prima lettura sono persistenti.

## Dialoghi e scelte

`TextLayout` calcola a capo e pagine durante l'esecuzione, usando le larghezze
reali del font e il nome del gatto scelto dal giocatore. I dialoghi mostrano
fino a tre righe per pagina, con ritratto facoltativo. B completa la pagina;
A passa alla successiva o chiude una pagina già completa.

I comandi inline sono `{p:ms}`, `{s:n}`, `{shake}…{/shake}` e `{CAT_NAME}`.
I bordi dipendono dal personaggio, dal testo o dall'oggetto esaminato.
`ChoiceMenu` accetta da due a otto opzioni: due affiancate, le altre in una
lista verticale con scorrimento oltre quattro righe.

La pausa è disponibile nelle stanze esplorabili, anche durante dialoghi e
scelte, e ferma l'avanzamento della stanza. Contiene `RIPRENDI`, `OGGETTI`,
`AUDIO` e `DEEP SLEEP`. Prologo, finale, nome e companion gestiscono i propri
controlli.

## Script e definizioni

[`story/defs.toml`](../story/defs.toml) dichiara personaggi, voci, ritratti,
flag booleani, contatori `uint8_t` e oggetti. I dialoghi eseguibili sono nei
file `.story`; le etichette sono globali fra tutti i file.

```text
@esempio
BIA: Una battuta. {p:400}Con una pausa.
choice
  "CONTINUA" -> esempio_fine
  "RIPETI" -> esempio

@esempio_fine
end
```

`tools/storyc.py` compila gli script in bytecode. La sintassi delle istruzioni,
i valori degli opcode e le tabelle C++ sono descritti nel
[riferimento del bytecode](bytecode.md). Una riga è un commento solo se il
primo carattere non bianco è `#`; i commenti a fine istruzione non sono ammessi.

| Istruzione | Uso |
|---|---|
| `BIA: testo` / `: testo` | Battuta di un personaggio / narrazione |
| `choice` | Opzioni rientrate nella forma `"Testo" -> etichetta [if flag]` |
| `set f` / `clear f` / `inc c` / `reset c` | Flag e contatori |
| `if f -> lbl` / `if not f -> lbl` / `if c >= 2 -> lbl` | Salti condizionati |
| `goto lbl` / `call lbl` / `return` / `end` | Flusso dello script |
| `wait 500` / `fade out` / `fade in` | Attesa in ms e dissolvenze |
| `room HUB start` | Cambio stanza e checkpoint |
| `move bia to spawn` / `move bia 2 0` / `face bia left` | Posizione e direzione di un attore |
| `walk bia to spawn` | Cammino verso uno spawn o un altro attore, attendendo l'arrivo |
| `show actor bia` / `hide actor bia` | Visibilità degli attori |
| `show image pink_cat_notes 128 40` / `hide image` | Immagine sopra la stanza |
| `music library` / `music stop` / `sfx kiss` | Audio |
| `led #ff0000` / `led off` | Indicatore RGB |
| `give cat_drawing` / `checkpoint` | Raccolta di un oggetto / salvataggio |
| `special name_entry` | Azione C++ del gioco |

La VM è cooperativa: esegue le istruzioni immediate e aspetta l'host per
battute, scelte, attese e altre azioni. Lo stack delle chiamate ha otto livelli;
dopo 256 istruzioni immediate restituisce il controllo al gioco, così anche
un ciclo senza attese non blocca il tick.
`ScriptHost` permette di provare la stessa VM senza grafica.

`special` chiama un'azione C++ del gioco. Può aprire una scena, attivare un
effetto o modificare un enigma. I gestori sono in `StoryRoom` e `CompanionRoom`;
i nomi non sono verificati dal compilatore degli script.

## Formati delle risorse

### Immagini e animazioni

`tools/images.py` converte i PNG direttamente nelle cartelle `sprites/`,
`portraits/`, `images/` e `tilesets/` di `assets/`. Ogni immagine usa indici a
8 bit e una palette RGB565 propria. L'indice zero è trasparente; sono ammessi
al massimo 255 colori opachi e solo alpha 0 o 255.

Un PNG può avere accanto un TOML con lo stesso nome per descrivere fotogrammi,
punto di appoggio dei piedi, durata e animazioni. Per i fogli direzionali le
righe sono `down`, `right`, `up`, `left`. I fotogrammi vengono memorizzati per
tratti opachi di ogni riga; fotogrammi identici condividono i dati.

I ritratti seguono il nome `<personaggio>_<espressione>.png`. Il compilatore
usa `neutral` come espressione predefinita; un eventuale
`assets/portraits/portraits.toml` può cambiarla per personaggio.

`assets/icon.png` è l'icona del README, fuori dalle cartelle convertite per il
gioco. Il font è una risorsa separata in `assets/fonts/main.png` e `main.toml`:
pixel bianchi opachi o trasparenti, riquadri e avanzamenti per carattere.

### Mappe Tiled

`tools/maps.py` legge mappe JSON `.tmj` da 15×10 tile di 32 pixel, con un solo
tileset esterno `.tsj`. `ground` è obbligatorio; `over` e `objects` sono
facoltativi. Non sono supportati tile ruotati o specchiati. Il tileset
`placeholder` è ancora referenziato da tutte le mappe e serve alla build.

| Tipo di oggetto | Proprietà obbligatorie | Proprietà facoltative |
|---|---|---|
| `spawn` | Nome dell'oggetto | |
| `npc` | `actor`, `script` | `facing`, `visible_if` |
| `interact` | `script` | `visible_if` |
| `exit` | `to_room`, `to_spawn` | `enabled_if` |
| `trigger` | `script` | `once`, `visible_if` |
| `wall` | Rettangolo dell'oggetto | `visible_if` |

Le condizioni accettano un flag oppure `!flag`. Il convertitore controlla
etichette degli script, flag, stanze e spawn delle uscite. Ogni stanza ammette
al massimo 64 oggetti, compatibili con la maschera dei trigger del motore.

### Audio

`Synth` produce campioni mono a 8 bit senza segno, a 11025 Hz. Le quattro voci
usano onde quadre, triangolari e rumore; dialoghi ed effetti passano da una
coda di comandi con un produttore e un consumatore. Il PC usa una callback
SDL; l'ESP32 un task I2S con uscita DAC su IO26.

`assets/audio/sfx.toml` definisce voci ed effetti. I file `.mus` in
`assets/audio/music/` sono TOML con volume e coppie frequenza/durata:

```toml
volume = 14
notes = [[262, 480], [330, 240], [0, 240]]
```

La frequenza zero è una pausa. I brani si ripetono sul canale triangolare,
cedendo il suono agli effetti che usano quel canale senza fermare il tempo
musicale. Le cinque stanze hanno brani distinti; finale e companion non
hanno musica di sottofondo.

Ogni stanza ha una melodia autonoma: aula lenta e discendente in Re minore,
hub come una ninna nanna in Fa maggiore a tre tempi, biblioteca arpeggiata
in Re maggiore in 6/8, stazione sincopata in Sol maggiore e Observer con
frasi cromatiche irregolari. I loop durano 24–32 secondi circa e terminano
con una pausa; registro, ritmo e contorno cambiano già dall'apertura.

Le voci usano `waveform = "triangle"` oppure `"pulse"` sul proprio canale
dedicato: una voce triangolare non occupa il canale degli effetti triangle
e non nasconde la musica. Il default resta pulse per compatibilità.
I preset del parlato privilegiano la triangolare a 196–440 Hz, con blip
da 24–32 ms, ogni lettera o cifra (`every = 1`). Spazi e punteggiatura
restano muti, le pause seguono il testo e il salto della pagina non genera
blip arretrati. Non viene effettuata alcuna divisione in sillabe.
Il sistema mantiene una pulse al 50%, a volume più basso.
Conferma e oggetti interrompono
brevemente la melodia; l'apparizione lo fa intenzionalmente più a lungo.
I picchi nominali combinati degli asset arrivano al massimo a 100 su 127,
considerando la sostituzione fra musica ed effetto triangle.

Per esportare WAV dal vero `Synth::fill()`, con blocchi da 128 campioni:

```sh
mkdir -p /tmp/tommi-audio
TOMMI_FRAMES=/tmp/tommi-audio pio test -e test -f test_synth -f test_music -f test_story
```

La cartella deve esistere. Si ottengono cinque loop ripetuti per almeno due
minuti ciascuno, otto effetti ripetuti tre volte e sette voci sulla stessa
frase ripetuta, a un carattere per tick con pause sulla punteggiatura.
Le voci sono provini della sintesi con cadenza controllata, non registrazioni
di una scena del gioco. I WAV sono PCM mono, 8 bit, 11025 Hz, senza
normalizzazione: permettono di confrontare anche il bilanciamento.
L'export e il test del margine di mix non certificano il suono sulla cassa:
restano da ascoltare su PC e sul dispositivo nel contenitore finale.

## Post-it

`DrawingScene` è una side scene condivisa dalla pausa, dalla quest e dal
companion. `Postit` contiene una bitmap da 96×96 pixel, un bit per pixel,
mostrata a scala 2 su carta rosa. Penna nera e gomma lavorano sulla bitmap;
i tratti vengono interpolati fra letture consecutive del touch. Uno stacco
fisico o l'uscita dalla carta interrompe il tratto.

`PostitAlbum` conserva otto fogli in record separati: firma PI, versione 1,
indicatore di presenza, 1152 byte di bitmap e checksum FNV-1a a 32 bit.
Un record ha 1160 byte. L'eliminazione scrive un record valido vuoto, senza
spostare gli altri fogli. Un record danneggiato resta distinguibile da uno
spazio libero e richiede un'eliminazione esplicita per riutilizzarlo.

Il PC usa `postit-N.bin`, con temporaneo e rinomina; l'ESP32 le chiavi
`postit0` … `postit7` nel namespace NVS `tommi`. L'album non usa il formato
TMS1 e non viene azzerato da RIGIOCA o `--fresh`. Non cambia la tabella
partizioni. Errori di scrittura lasciano aperto il disegno e non impostano
il flag di successo della quest.

La quest in `story/postit.story` registra `postit_drawn`, `postit_given` e
`postit_slot`. Il disegno non viene valutato: basta un foglio non vuoto.
Prima della consegna si verifica che il foglio sia ancora leggibile.
Se viene eliminato, si può disegnare di nuovo. La consegna è disponibile
anche quando Bia segue Tommi in altre stanze.

## Stato e salvataggi

`GameState` contiene flag, contatori e `cat_name`, fino a dieci caratteri
ASCII più il terminatore. Il punto di ripresa è un `SavePoint` con stanza e
spawn. Un ingresso in una stanza diversa da `VOID` e l'istruzione `checkpoint`
salvano lo stato; chiudere il simulatore non crea un nuovo checkpoint.

Il formato in [`save.cpp`](../src/engine/save.cpp) contiene la firma `TMS1`,
stanza, spawn, nome, flag veri e contatori non nulli, seguiti da un CRC32.
Flag e contatori sono salvati per nome: quelli sconosciuti si ignorano,
quelli nuovi partono da zero. Il compilatore genera anche `kContentHash`,
che non viene scritto né consultato dal formato di salvataggio attuale.
Una lettura fallita lascia invariato lo stato passato a `load_game`.

Sul PC si scrive `save.bin.tmp` e lo si rinomina in `save.bin`. Sull'ESP32 si
usa la chiave binaria `save` nel namespace NVS `tommi`, tramite `Preferences`.
La preferenza audio aggiorna l'ultimo checkpoint disponibile, conservandone
il punto di ripresa anche quando viene cambiata a metà dialogo.

All'avvio compare il titolo. Dopo A si riprende il checkpoint valido; con
`companion_unlocked` e senza `replay_active` si entra nel companion. In assenza
di un salvataggio valido si avvia il prologo. Il nome viene proposto dalla
tastiera e salvato insieme allo sblocco alla scelta `CONFERMA` nello script
del finale. `RIGIOCA` azzera la storia, conserva nome, sblocco e audio e attiva
`replay_active`.

## Companion e risparmio energetico

`CompanionRoom` estende `StoryRoom`. Occhi, pupille, riflessi e naso sono
disegnati dal codice; menu e battute sono in
[`companion.story`](../story/companion.story). Il muso si sposta per lasciare
spazio ai riquadri dei dialoghi.

A fa parlare il gatto, B lo accarezza, le direzioni ne guidano lo sguardo.
Il touch gestisce tap brevi, inseguimento del dito, carezze e giri che danno
gli occhi a spirale. I menu permettono di rivedere le memorie, tornare nel
gioco, cambiare l'audio, rigiocare o entrare in deep sleep.

Senza interazioni il gatto diventa assonnato dopo otto minuti e dorme dopo
dieci, con retroilluminazione ridotta. Questo comportamento viene sospeso
quando `platform::on_charger()` rileva il caricatore; sull'ESP32 la rilevazione
è una stima dalla tensione della batteria. Il simulatore la attiva con
`--charging`.

Il sonno degli occhi conserva l'esecuzione. `DEEP SLEEP`, confermato dal menu,
spegne display e audio e perde la RAM: al risveglio si riparte dal salvataggio.
Sulla scheda si tiene premuto MENU per tre secondi; sul PC il processo termina.

## Build e verifica

`scripts/prebuild.py` viene eseguito da PlatformIO e lancia
`tools/build_assets.py` tramite `uv`. I convertitori sono `images`, `font`,
`maps`, `storyc` e `audio`. La build rigenera le risorse quando cambiano i tempi
di modifica di `assets/`, `story/` o `tools/`, o manca un output previsto.

Per forzare la conversione:

```sh
uv run --project tools python tools/build_assets.py --force
```

Le verifiche automatiche usano i comandi del repository:

```sh
uv run --project tools pytest -q tools/tests
pio test -e test
pio run -e native
pio run -e esp32
```

I test coprono convertitori, VM, layout del testo, salvataggi, input, enigmi,
percorso completo e companion. Quelli grafici confrontano anche fotogrammi e
collisioni. Con `TOMMI_FRAMES=<cartella>` i test di scena possono esportare
fotogrammi PPM per l'ispezione visiva. Le verifiche fisiche di cablaggio,
calibrazione del touch e montaggio richiedono la console.

Nel simulatore `--fresh` ignora la lettura del salvataggio, ma il primo nuovo
checkpoint può sovrascriverlo. Per conservarlo, copiarlo prima di avviare una
partita con questa opzione.
