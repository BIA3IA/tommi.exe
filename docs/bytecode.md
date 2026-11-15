# Bytecode degli script, versione 1

`tools/storyc.py` compila `story/defs.toml` e i file `story/*.story` in
`src/generated/story.h` e `story.cpp`. Questa pagina definisce il contratto
fra compilatore, `ScriptVM` e `ScriptHost`. Non serve un parser
di script sul dispositivo. I test Python fissano anche sequenze numeriche
di bytecode, indipendenti dagli enum del compilatore.

## Parole, indici e ordine

- `kCode` contiene parole `uint16_t`, non byte. `pc`, indirizzi di salto,
  indirizzi di ritorno e offset delle etichette sono **indici di parole**.
  L'array è C++ compilato per la piattaforma: non ha un ordine dei byte
  serializzato da decodificare.
- Ogni istruzione inizia con un opcode. Tutti gli operandi occupano una
  parola e hanno dimensione fissa, salvo la lista di opzioni di `CHOICE`.
- `kCodeSize` è il numero di parole valide, senza sentinella. Il limite è
  65535 parole. `pc == kCodeSize` termina lo script; può essere la posizione
  di un'etichetta alla fine del programma. `pc > kCodeSize`, opcode
  sconosciuti e istruzioni troncate sono errori di esecuzione.
- I valori con segno sono interi a 16 bit in complemento a due: per esempio
  `-2` è `0xFFFE`. Una decodifica portabile è
  `int32_t(w) - ((w & 0x8000) ? 65536 : 0)`.
- `kNone = 0xFFFF` significa «assente» negli indici facoltativi. Per gli
  indici di stringa e gli id di stato/personaggi/oggetti sono validi
  `0..65534`; per gli offset del codice è valido anche `65535`, se coincide
  con la fine del programma. Non interpretare un offset come `kNone`.
- Le stringhe sono deduplicate, distinguendo maiuscole/minuscole, in ordine
  di primo utilizzo: prima le definizioni, poi gli script.
- `defs.toml` conserva l'ordine di dichiarazione. Flag, contatori, speaker
  e oggetti hanno ciascuno il proprio spazio di id, a partire da zero.
- I file `.story` vengono concatenati in ordine lessicografico del nome.
  Le etichette sono globali e uniche, con riferimenti in avanti e fra file.
  Dentro un file un'etichetta non interrompe il flusso: si prosegue nella
  successiva. Alla fine di ogni file il compilatore aggiunge un `END`, a meno
  che l'ultima istruzione sia già `end`, `return`, `goto` o `choice`.
- `choice` è un'istruzione terminale come `goto`: quello che segue va messo
  sotto un'etichetta.

## Opcode

`str` indica un indice in `kStrings`; `target` un offset assoluto in
`kCode`; `speaker`, `flag`, `counter` e `item` sono indici nelle rispettive
tabelle. La colonna «operandi» elenca le parole **dopo** l'opcode.

| Valore | `Op` | Operandi | Effetto |
|---:|---|---|---|
| 1 | `DIALOGUE` | `speaker, expression:str, text:str` | Mostra una battuta. `speaker = kNone` è narrazione. L'espressione è il nome breve (`smile`), già risolto al valore predefinito dal compilatore; è `kNone` senza ritratto. |
| 2 | `CHOICE` | `count`, poi `count × (text:str, target, condition, flag)` | Menu di 2–8 opzioni; vedi sotto. |
| 3 | `SET` | `flag` | Imposta il flag a vero. |
| 4 | `CLEAR` | `flag` | Imposta il flag a falso. |
| 5 | `INC` | `counter` | Incrementa il contatore `uint8_t`, saturando a 255. |
| 6 | `RESET` | `counter` | Azzera il contatore. |
| 7 | `IF_FLAG` | `flag, expected, target` | Salta se il flag vale `expected` (`0` o `1`). |
| 8 | `IF_COUNTER` | `counter, comparison, value, target` | Salta se il confronto è vero; `value` è `0..255`. |
| 9 | `GOTO` | `target` | Salto incondizionato. |
| 10 | `CALL` | `target` | Impila l'indirizzo dopo l'istruzione, poi salta. |
| 11 | `RETURN` | nessuno | Riprende dall'indirizzo impilato; senza chiamante termina lo script. |
| 12 | `END` | nessuno | Termina lo script e svuota lo stack delle chiamate. |
| 13 | `WAIT` | `milliseconds` | Attende `0..65535` ms. |
| 14 | `FADE` | `direction` | Dissolvenza: `0 = out`, `1 = in`. |
| 15 | `ROOM` | `room:str, spawn:str` | Cambia stanza e salva il checkpoint di ingresso. |
| 16 | `MOVE_TO` | `actor:str, spawn:str` | Sposta subito l'attore su uno spawn della stanza attuale. |
| 17 | `MOVE_BY` | `actor:str, dx:i16, dy:i16` | Movimento relativo in pixel, con coordinate firmate. |
| 18 | `FACE` | `actor:str, direction` | `0 = up`, `1 = down`, `2 = left`, `3 = right`. |
| 19 | `SHOW_ACTOR` | `actor:str` | Rende visibile l'attore. |
| 20 | `HIDE_ACTOR` | `actor:str` | Nasconde l'attore. |
| 21 | `SHOW_IMAGE` | `image:str, x:i16, y:i16` | Mostra l'immagine alle coordinate indicate. |
| 22 | `HIDE_IMAGE` | nessuno | Nasconde l'immagine mostrata dallo script. |
| 23 | `MUSIC` | `music:str` | Avvia la musica; `kNone` la interrompe. |
| 24 | `SFX` | `sound:str` | Riproduce l'effetto. |
| 25 | `LED` | `red, green, blue` | Componenti `0..255`; `led off` è `(0,0,0)`. |
| 26 | `GIVE` | `item` | Aggiunge l'oggetto impostando il suo flag booleano. |
| 27 | `CHECKPOINT` | nessuno | Salvataggio immediato dello stato corrente. |
| 28 | `SPECIAL` | `scene:str` | Invoca l'azione C++ identificata dal nome: una scena, un effetto o un'altra operazione dell'host. |
| 29 | `WALK_TO` | `actor:str, spawn:str` | Come `MOVE_TO`, ma l'attore cammina fino allo spawn e lo script aspetta l'arrivo. |

`IF_COUNTER.comparison` usa questa mappatura stabile:

| Valore | Confronto |
|---:|---|
| 0 | `==` |
| 1 | `!=` |
| 2 | `<` |
| 3 | `<=` |
| 4 | `>` |
| 5 | `>=` |

Per ogni opzione di `CHOICE`, `condition` vale `0` per nessuna condizione,
`1` per `[if flag]`, `2` per `[if not flag]`. Quando vale `0`, l'operando
`flag` è `kNone`. Le condizioni si valutano quando si apre il menu; solo le
opzioni abilitate sono selezionabili, mantenendo l'ordine originale.
Il risultato del menu deve identificare l'opzione originale, anche se il
menu filtra quelle disabilitate. Alla conferma `pc` diventa il suo `target`.
La dimensione totale è `2 + 4 × count` parole. Nessuna opzione abilitata
è un errore di esecuzione: non selezionare automaticamente una scelta vietata.

### Esecuzione cooperativa

La VM esegue le istruzioni immediate finché il suo `ScriptHost` avvia un'azione
che richiede altri tick: battuta, scelta, attesa, dissolvenza, movimento,
cambio stanza o scena speciale. L'host gestisce rendering, input, audio,
registri delle risorse e salvataggi. La VM mantiene `pc`, stack di chiamata e
azione pendente. Deve emettere l'azione una sola volta, poi attendere la sua
conclusione. Per le azioni normali riprende dall'istruzione successiva;
per `CHOICE` riprende dal target scelto. Lo stack deve avere un limite
esplicito e un overflow deve interrompere lo script con una diagnostica.
Un limite di istruzioni immediate per tick evita che un ciclo di soli salti
blocchi il game loop. Questi limiti non cambiano il formato del bytecode.

## API C++ generata

L'header richiede solo `<cstdint>` e `<cstddef>` ed è compatibile C++17.
Tutti i simboli sono in `namespace gen::story`.

```cpp
inline constexpr uint16_t kNone = 0xFFFF;
inline constexpr uint16_t kBytecodeVersion = 1;
enum class Op : uint16_t;       // valori nella tabella sopra
enum class Flag : uint16_t;     // F_<nome>, id di stato
enum class Counter : uint16_t;  // C_<nome>, id di stato
enum class Label : uint16_t;    // L_<nome>, offset nel codice

struct LabelEntry { const char* name; uint16_t offset; };
struct StateName { const char* name; uint16_t id; };
struct Speaker {
  const char* name;
  uint16_t portrait, voice, default_expression, speed;
  bool asterisk, show_name;
  int32_t led;
};
struct Item { const char* name; uint16_t image, display_name, flag; };

extern const uint16_t kCode[];
extern const std::size_t kCodeSize;
extern const char* const kStrings[];
extern const std::size_t kStringCount;
extern const LabelEntry kLabels[];
extern const std::size_t kLabelCount;
extern const StateName kFlagNames[];
inline constexpr std::size_t kFlagCount = /* quanti flag */;
extern const StateName kCounterNames[];
inline constexpr std::size_t kCounterCount = /* quanti contatori */;
extern const Speaker kSpeakers[];
extern const std::size_t kSpeakerCount;
extern const Item kItems[];
extern const std::size_t kItemCount;
extern const uint32_t kContentHash;
```

Ogni array vuoto ha un elemento sentinella compilabile; il relativo conteggio
è zero e la sentinella non va letta. `kCode` vuoto contiene fisicamente `0`,
che **non** è un opcode valido. Gli enum vuoti non hanno enumeratori.

I nomi simbolici rimangono nelle tabelle come `const char*`. I riferimenti
alle risorse sono invece indici di stringa, compresi `Speaker.portrait`,
`Speaker.voice`, `Speaker.default_expression` e `Item.image`.
`Item.display_name` è anch'esso un indice di stringa. Per ottenere il nome
del ritratto o `nullptr`:

```cpp
const Speaker& speaker = kSpeakers[speaker_id];
const char* portrait = speaker.portrait == kNone
    ? nullptr : kStrings[speaker.portrait];
```

`portrait` è il nome base (`cat`), non un percorso o un id grafico.
L'espressione di `DIALOGUE` dà il suffisso: `cat` + `_` + `smile`.
Il binding al registro grafico può quindi cercare `portraits/cat_smile`.
Analogamente, i nomi per immagini (`drawing`), stanze (`HUB`), voci e audio
non includono directory o estensioni. Gli attori non sono necessariamente
speaker: un attore muto è valido. Spawn, attori e scene speciali vengono
risolti dall'host; qui gli spawn non vengono verificati dentro le mappe.

### Definizioni e valori predefiniti

I flag vengono da `[flags].bool`, i contatori da `[flags].counter`. Un nome
non può appartenere a entrambe le liste. Ogni oggetto `[items].<nome>` deve
avere `image` e `name`, e richiede un flag booleano dello stesso nome:
`GIVE` imposta `kItems[item].flag`. Non vengono creati flag impliciti, che
altererebbero gli id dichiarati.

I default degli speaker sono `speed = 1`, `asterisk = true`,
`show_name = false`, `led = -1` (nessun colore esplicito), nessuna voce e
nessun ritratto (`kNone`). Il LED esplicito è `0xRRGGBB` in `int32_t`;
`speed` è nell'intervallo `1..65535` lettere per tick.
La narrazione usa impostazioni neutre dell'host, senza nome o ritratto.
Il compilatore non aggiunge `* ` al testo: è `Speaker.asterisk` a richiederne
la visualizzazione al layout.

Il file facoltativo `assets/portraits/portraits.toml` usa questa forma, con
fallback a `neutral` per un ritratto non elencato o senza `default`:

```toml
[portraits.cat]
default = "neutral"

[portraits.bia]
default = "smile"
```

Il ritratto predefinito, le voci e le immagini degli oggetti sono verificati
anche per definizioni mai usate negli script. Per `CAT[smile]` deve esistere
`assets/portraits/cat_smile.png`. Specificare un'espressione per uno speaker
senza ritratto è un errore.

Gli identificatori accettati seguono `[A-Za-z_][A-Za-z0-9_-]*`, con
distinzione fra maiuscole e minuscole. Negli enum i caratteri non alfanumerici
diventano `_` tramite `common.c_identifier`; i prefissi `F_`, `C_` e `L_`
evitano conflitti con parole riservate C++. Collisioni come `a-b` e `a_b`
nello stesso enum vengono rifiutate.

### Hash dello schema e salvataggi

`kContentHash` è FNV-1a a 32 bit: valore iniziale `2166136261`, quindi
per ogni byte `h = ((h XOR byte) * 16777619) modulo 2^32`.
L'ingresso è la concatenazione dei nomi in ordine di dichiarazione,
prima i flag poi i contatori. Ogni flag contribuisce `b"F" + UTF8(nome) + b"\0"`;
ogni contatore contribuisce `b"C" + UTF8(nome) + b"\0"`.
I prefissi distinguono i tipi; gli zero distinguono i confini dei nomi.
Senza nomi l'hash è `0x811C9DC5`.

Cambiare il testo non cambia l'hash; aggiungere, rimuovere, riordinare o
rinominare stato lo cambia. L'hash descrive lo schema dello stato, non
l'integrità del bytecode.

Il formato attuale in [`save.cpp`](../src/engine/save.cpp) non scrive né
consulta `kContentHash`: salva direttamente i nomi dei flag veri e dei
contatori non nulli, poi li risolve con `kFlagNames` e `kCounterNames` al
caricamento. Nomi sconosciuti si scartano; nuovi flag e contatori partono da
zero. Il nome del gatto è un campo separato e `companion_unlocked` viene
conservato come gli altri flag dichiarati. Firma `TMS1` e CRC32 controllano
il formato e l'integrità del salvataggio.

## Testo, commenti e diagnostica

- Una riga è un commento solo se il primo carattere non bianco è `#`.
  Non ci sono commenti a fine istruzione. `CAT: led #ff0000` conserva `#`.
  Le righe vuote vengono ignorate. Gli spazi ai bordi della riga si eliminano;
  dopo `:` si elimina al massimo uno spazio di separazione.
- Il rientro è significativo solo per `choice`: tutte le opzioni devono
  essere più rientrate della riga `choice` e alla stessa profondità.
  Sono consentite righe vuote e commenti fra le opzioni. Le stringhe delle
  opzioni supportano `\"` e `\\`, decodificati in virgolette e backslash;
  gli altri escape sono errori. Il testo dei dialoghi non usa escape.
- `{p:ms}` (`0..65535`), `{s:n}` (`1..65535`), `{shake}`, `{/shake}` e
  `{CAT_NAME}` vengono conservati nelle stringhe UTF-8. I comandi sono
  verificati anche nelle opzioni. Shake deve essere bilanciato sulla stessa
  riga, senza annidamento; comandi sconosciuti o parentesi graffe isolate
  sono errori. I byte NUL non sono ammessi nelle stringhe C.
- Il compilatore stampa su stderr un warning per una battuta oltre **102
  caratteri** nel caso peggiore: `{CAT_NAME}` vale 10 caratteri, gli altri
  comandi inline non contribuiscono. Non è un errore e non calcola il vero
  a capo. Il limite è una soglia prudenziale di 3 × 34; l'impaginazione vera
  avviene durante l'esecuzione. Il prefisso grafico
  `* ` non viene aggiunto al conteggio; un prefisso presente nel testo conta.
- Sono errori `common.BuildError(path, line, message)` le istruzioni
  malformate, risorse/dichiarazioni inesistenti, tipi di stato scambiati,
  etichette mancanti o duplicate e istruzioni dopo `goto`, `end`, `return` o
  `choice` fino alla prossima etichetta nello stesso file. I commenti non
  ripristinano la raggiungibilità. L'analisi è locale, senza dimostrazione dei
  percorsi condizionali.
- Le opzioni con errore indicano la propria riga; un numero errato di opzioni
  indica la riga `choice`. Gli errori di definizione indicano `defs.toml`;
  un TOML invalido indica il file TOML e la posizione del parser.

`build(root: Path, out_dir: Path) -> list[Path]` restituisce, ordinati e
senza duplicati, i percorsi delle sorgenti e delle risorse consultate.
L'esistenza dei file grafici/mappe/musica viene verificata qui; il loro
contenuto appartiene agli altri convertitori. Le uscite si scrivono solo
dopo la validazione completa, con `common.write_if_changed`. Nessun percorso
assoluto o timestamp viene inserito nei file generati.

## Esempio numerico

Con `[flags] bool = ["ready"]` e `counter = ["errors"]`:

```text
@boot
: Ciao ♡
set ready
if ready -> done
inc errors
goto boot
@done
end
```

La stringa `Ciao ♡` ha indice `0`; `boot` ha offset `0`, `done` offset `14`.
`kCodeSize` vale 15:

```text
1, 65535, 65535, 0,    # DIALOGUE: narrazione
3, 0,                # SET ready
7, 0, 1, 14,         # IF_FLAG ready == true -> done
5, 0,                # INC errors
9, 0,                # GOTO boot
12                   # END
```

Per convertire un valore dell'enum etichetta in `pc`, usare per esempio
`static_cast<uint16_t>(gen::story::Label::L_boot)`; gli id degli altri enum
si convertono nello stesso modo per accedere allo stato.
