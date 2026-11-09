# Prima prova sulla scheda, senza tasti

La modalità `esp32_usb` riceve i sette comandi dalla tastiera del PC via seriale.
Il gioco gira sul display della scheda; sul PC si apre soltanto una finestra di
comando. In questa modalità gli ingressi GPIO dei tasti vengono esclusi, compreso
IO35 che senza resistenza esterna resterebbe flottante.

## Collegamento e caricamento

La porta USB-C della E32R40T serve sia per l'alimentazione sia per caricare i
programmi, secondo la [documentazione del produttore](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display).
Per il collegamento al PC occorre un cavo che trasporti anche dati.

Con un cavo C → C, se la scheda resta spenta, provare a girare di 180° il
connettore sul lato della scheda. Nello [schema pubblicato](https://www.lcdwiki.com/res/E32R40T/4.0inch_ESP32-32E_E32R40T_E32N40T_Schematic.pdf)
CC1 è lasciato aperto e solo CC2 ha la resistenza da 5,1 kΩ verso massa: questo
può rendere l'alimentazione dipendente dal verso del connettore.

1. Collegare la scheda direttamente a una porta USB del PC.
2. Controllare la porta seriale:

   ```sh
   pio device list
   ```

3. Caricare la versione senza tasti, usando la porta effettivamente rilevata.
   In questo esempio è `/dev/ttyUSB0`:

   ```sh
   pio run -e esp32_usb -t upload --upload-port /dev/ttyUSB0
   ```

4. Terminato il caricamento, aprire i comandi dal terminale nella radice del progetto:

   ```sh
   python3 tools/usb_controls.py /dev/ttyUSB0
   ```

Se è presente una sola porta USB seriale, si può omettere l'argomento. Lo strumento
è per Linux e usa Python e Tkinter già disponibili su questa macchina, senza
pacchetti aggiuntivi. Anche i pulsanti della finestra rispondono al mouse.

| Tastiera PC | Comando sulla scheda |
| --- | --- |
| Frecce o WASD | Movimento / selezione |
| Z o Spazio | A, conferma / interagisci |
| X o Backspace | B |
| Invio o Esc | MENU |
| Ctrl+Q | Chiude la finestra dei comandi |

La finestra deve avere il fuoco per leggere la tastiera. Passando a un'altra
finestra i comandi vengono rilasciati. Se il collegamento si interrompe, il
firmware azzera i tasti entro 250 ms; anche un tocco breve viene conservato per
superare il debounce durante un fotogramma lento.

Se si scollega e ricollega l'USB, la finestra attende la scheda e tenta di
riconnettersi ogni secondo sulla stessa porta. I tasti tenuti prima dello
scollegamento vengono rilasciati: dopo la riconnessione occorre premerli di nuovo.

Chiudere il programma dei comandi prima di ricaricare il firmware o aprire un
monitor seriale: la porta viene occupata in esclusiva. La versione normale per
i tasti cablati resta `pio run -e esp32 -t upload --upload-port PORTA`.

## Verifica del 9 novembre 2026

- Build `esp32_usb` e `esp32` riuscite.
- **11 test C++ passati**, su input e protocollo USB: pacchetti spezzati/invalidi,
  combinazioni di tasti, heartbeat, timeout, tap breve e rollover del tempo.
- **207 test Python passati**, inclusi trasporto seriale binario su pseudoterminale
  e finestra Tk con combinazioni di tasti, perdita del fuoco e chiusura.
- `git diff --check` riuscito.
- Firmware USB: **1.168.385 byte Flash (37,1%)**, RAM statica **55.760 byte (17,0%)**.

La prima connessione C → C non alimentava la scheda. Girare il connettore lato
scheda ha acceso la retroilluminazione. Il PC ha poi rilevato il convertitore
CH340 `1a86:7523` su `/dev/ttyUSB0`, con percorso stabile
`/dev/serial/by-id/usb-1a86_USB_Serial-if00-port0`.

**Caricamento fisico riuscito il 9 novembre:** profilo `esp32_usb`, chip rilevato
ESP32-D0WD-V3 revisione 3.1, verifica degli hash della Flash riuscita e riavvio.
Il log seriale conferma l'avvio con comandi USB attivi; `save NOT_FOUND` è il
salvataggio assente al primo avvio. Bia ha confermato sul display la schermata
`TOMMI.exe / premi A`, l'inizio del prologo premendo Z e la risposta dei comandi
dalla finestra PC. La finestra è stata lasciata aperta per giocare.

Audio, calibrazione touch, leggibilità di tutti gli indizi e misure FPS sulla
scheda non sono ancora stati verificati in questa prova.

Una successiva disconnessione USB ha lasciato la vecchia finestra dei comandi
aperta senza porta seriale. Riaprirla ha ripristinato i comandi, come confermato
da Bia. La riconnessione automatica è coperta da due nuovi test: errore in lettura
e in scrittura, scheda assente e poi disponibile, senza ripetere tasti rimasti
premuti. Tutti i **209 test Python** passano, inclusi i cinque dei comandi USB;
`git diff --check` è pulito. La finestra aggiornata è stata riaperta sulla porta
fisica, senza ricaricare il firmware. La riconnessione dopo un ulteriore
scollegamento fisico non è ancora stata provata. La successiva prova audio è descritta qui sotto.

Per la sola correzione della riconnessione:

- Commit suggerito: `fix(tools): reconnect USB controls after board disconnects`.
- Titolo PR suggerito: `Ripristina i comandi dopo una disconnessione USB`.
- Descrizione PR: «La finestra restava aperta senza comunicare con la scheda dopo
  aver scollegato l'USB. Ora ritenta la stessa porta ogni secondo, rilasciando i
  tasti precedenti e ignorando le pressioni durante la disconnessione. Verifica:
  due regressioni prima fallivano e ora passano; suite Python completa 209/209 e
  controllo del diff riusciti. Comandi ripristinati sulla scheda, audio ancora
  da diagnosticare.»

Log locali: `/tmp/tommi-usb-controls-builds.log`,
`/tmp/tommi-usb-controls-tests.log`, `/tmp/tommi-usb-controls-python.log`,
`/tmp/tommi-first-hardware-upload.log`, `/tmp/tommi-first-hardware-boot.log`.

## Prova audio e impostazioni della console

Bia ha confermato i tre bip sia nel test A (DAC diretto su GPIO26) sia nel test B
(stesso driver I2S del gioco): altoparlante e amplificatore funzionano in entrambe
le prove. Il test era temporaneo, sotto `/tmp/tommi-audio-probe`, e non è rimasto
sulla scheda. Il firmware del gioco è stato ripristinato con verifica degli hash.

Su richiesta di Bia, l'audio è stato disattivato dal menu del gioco. La lettura
successiva della NVS conferma un nuovo checkpoint della Biblioteca con
`audio_muted=true`; gli altri progressi sono conservati. L'audio del gioco in
esecuzione resta da verificare quando Bia vorrà riattivarlo. Il LED RGB fisico
posteriore resta spento dalla nuova build; i tre GPIO sono alti e non usano PWM.
Le spie a schermo necessarie agli enigmi restano visibili.

I server nell'Osservatore sono ora solo NAYRU, FARORE e DIN, con tre rack e due
server inattivi. La Biblioteca mantiene NAYRU. Rimosso il quarto rack inventato;
la griglia, i contatori salvati e la soluzione dell'enigma del mana non cambiano.
FARORE è scritto per intero sulla targhetta, riducendo soltanto la spaziatura.

Verifica finale: **72 test C++ distinti passati** (Osservatore, collisioni,
Biblioteca e percorso completo), **209 test Python passati**, build `esp32` e
`esp32_usb` riuscite e `git diff --check` pulito. Frame dell'Osservatore ispezionato
in `/tmp/tommi-server-names-frames/observer_effects_registry.png`.

Firmware USB aggiornato caricato sulla scheda: verifica hash riuscita e avvio
confermato dal log seriale, senza errori di inizializzazione audio. Scritta solo
la partizione applicazione a `0x10000`, lasciando la preferenza audio spenta e i
progressi nella NVS. Finestra dei comandi riaperta e porta seriale occupata dal
programma corretto. La conferma visiva del LED fisico dopo questo caricamento
resta a Bia.

Log: `/tmp/tommi-server-names-tests.log`,
`/tmp/tommi-server-names-journey.log`, `/tmp/tommi-server-names-build-final.log`,
`/tmp/tommi-server-names-upload.log`, `/tmp/tommi-server-names-boot.log`.

Commit suggerito per questi ultimi cambiamenti:
`fix(game): use Tommi's server names and keep the rear RGB LED off`.

Titolo PR suggerito: `Corregge i server di Tommi e spegne il LED posteriore`.

Descrizione PR pronta:

```text
Usa solo Nayru, Farore e Din nell'Osservatore e aggiorna il numero di server
negli indizi. Rimuove il quarto rack inventato e mantiene FARORE leggibile per
intero. La soluzione dell'enigma e i salvataggi restano compatibili.
Il LED RGB fisico posteriore resta spento senza configurare canali PWM;
le spie sul display continuano a funzionare.

Verifica: 72 test C++ distinti e 209 test Python passati, build dei due profili
ESP32 riuscite, frame ispezionato e diff pulito. Firmware USB caricato sulla
scheda con verifica hash e avvio riusciti. Audio lasciato spento su richiesta;
altoparlante verificato con test DAC diretto e driver I2S.
```

## Suggerimenti per la revisione

Branch: `feat/usb-hardware-test`

Conventional Commit:
`feat(esp32): add USB keyboard controls for buttonless testing`

Titolo PR: `Permette la prova su ESP32 con la tastiera del PC via USB`

Descrizione pronta da incollare:

```text
Aggiunge il profilo esp32_usb per provare il gioco sulla scheda senza switch.
La tastiera PC invia lo stato dei sette comandi tramite una finestra Python/Tk
senza nuove dipendenze. Gli ingressi dei tasti non cablati sono esclusi; perdita
del fuoco e disconnessione rilasciano i comandi. Il profilo ESP32 normale resta
disponibile per i tasti fisici.

Verifica: build dei due profili ESP32 riuscite, 11 test C++ e 207 Python passati,
git diff --check pulito. Firmware caricato e verificato sulla scheda via CH340;
schermata titolo, avvio del prologo e comandi USB confermati da Bia. Audio,
touch e misure di prestazioni restano da verificare.
```

Nessun commit, push o PR eseguito. Modifiche lasciate nella working tree per la
revisione. Firmware caricato sulla scheda di prova su richiesta di Bia.
