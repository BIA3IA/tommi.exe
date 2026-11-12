# TOMMI.exe — Specifica di prodotto (gioco)

## Stato
Implementata. Copre la Story Mode e la Companion Mode; l'espansione successiva (quattro memorie, enigmi più difficili) è in [`piano-espansione.md`](piano-espansione.md).
Hardware e scocca restano in [`PIANO.md`](PIANO.md). Trama e testi di riferimento sono in [`STORIA.md`](STORIA.md) (v1.2).

## Problema
La storia è scritta, ma non esiste ancora il gioco. Serve un motore piccolo e un modo di inserire i contenuti, per arrivare a un'avventura completa giocabile prima nel simulatore PC e poi sulla scheda.

## Risultato atteso
Tommi gioca *The Unwritten Name* dall'avvio al nome del gatto in 30–45 minuti, solo con i 7 tasti e senza blocchi. Dopo il finale la console resta per sempre in Companion Mode, con il nome scelto e le scelte ricordate.

## Utenti
- **Tommi**: il giocatore. Non conosce la storia e non deve mai restare bloccato.
- **Bia**: autrice dei contenuti. Modifica dialoghi, stanze e grafica senza toccare il motore.

## Perimetro
- Tutti i capitoli di `STORIA.md`: prologo, HUB, Memory I, II e III, porta, finale, nome, epilogo, Companion Mode.
- Esplorazione in stanze da **una sola schermata** (15×10 tile da 32 px, a 480×320).
- Dialoghi, scelte, oggetti esaminabili, enigmi, suggerimenti, bacini facoltativi, un oggetto in inventario (il disegno).
- Salvataggio automatico ai checkpoint, che resiste allo spegnimento.
- Effetti sonori e musica chiptune.
- Grafica provvisoria (forme colorate) finché non arriva quella definitiva. Sostituirla non deve richiedere modifiche al codice.

## Fuori perimetro
- Stanze con scorrimento o telecamera.
- Combattimenti, statistiche, game over.
- Più slot di salvataggio.
- Traduzioni: il gioco è in italiano, con dentro le espressioni inglesi che Bia e Tommi usano davvero (elenco in `STORIA.md` §0).
- Funzioni che *richiedono* il touch: il touch resta un extra facoltativo.
- Connessione al PC o a internet.
- Effetti che richiedono più di 30 fps.

## Flussi

### Avvio
1. Nessun salvataggio valido: parte il prologo `BOOT`.
2. Con `companion_unlocked` attivo e `replay_active` spento: parte la Companion Mode.
3. Negli altri casi la storia riprende dall'ultimo checkpoint.
4. Se il salvataggio è corrotto o di una versione incompatibile, si comporta come il caso 1, ma **senza mai sovrascrivere un companion già sbloccato** (vedi FR-08).

### Esplorazione
D-pad per muoversi. A interagisce con ciò che il personaggio ha davanti (NPC, oggetto, uscita). Il gatto segue Tommi. MENU apre la pausa nelle stanze esplorabili, anche durante dialoghi e scelte. Movimento, testo e script restano fermi. `RIPRENDI` o MENU tornano al punto sospeso; B torna al livello precedente del menu.

- La pausa contiene `RIPRENDI / OGGETTI / AUDIO`. Gli oggetti visibili dipendono dai flag di raccolta: post-it rosa, Kuromi, segnalibro, biglietto. I disegni si possono rivedere senza consumarli.
- La preferenza `audio_muted` è salvata subito, condivisa fra avventura e companion e ripristinata al riavvio. Cambiarla aggiorna solo questa preferenza nell’ultimo checkpoint, senza salvare una scena a metà. Nei salvataggi precedenti, senza questo flag, l'audio parte attivo.
- Prologo, finale e scene di inserimento del nome/compleanno mantengono i propri controlli; MENU nel companion apre il menu del gatto.

### Dialogo e scelte
- Il testo compare lettera per lettera. B mostra subito tutta la pagina; A, a pagina completa, passa alla successiva o chiude.
- Le scelte si fanno con il D-pad, secondo la disposizione delle opzioni, e si confermano con A. B non annulla le scelte obbligatorie.

### Enigma
- Gli indizi si possono riesaminare quando si vuole.
- Una risposta sbagliata porta a una battuta e a un nuovo tentativo, senza limite di tentativi.
- Bia dà suggerimenti in qualsiasi momento: dopo 2 errori compare il suggerimento base, dopo 4 il secondo, più esplicito.

### Nome del gatto
1. Tastiera su schermo, poi `FATTO`.
2. Anteprima, poi `CONFERMA` o `MODIFICA`. `MODIFICA` torna alla tastiera senza perdere il testo.
3. `CONFERMA` salva il nome e lo sblocco del companion in un'unica scrittura atomica, poi si passa all'epilogo.

### Companion
Occhi animati, reazioni ai tasti, menu `PARLA / BIA / MEMORIE / IMPOSTAZIONI / RIGIOCA`, sonno quando nessuno lo usa.

## Stile dei dialoghi
Ispirazione: i box di dialogo di Undertale e Deltarune. È solo un riferimento di stile: font, suoni e grafica sono originali.

- **Box**:
  - fondo nero, bordo bianco di 2 px, largo quasi tutto lo schermo e alto circa un terzo, in basso;
  - se il personaggio è in basso nella stanza, il box va in alto.
- **Faccia**:
  - ritratto 64×64 a sinistra dentro il box, con **espressioni** che si cambiano battuta per battuta (es. `BIA[smile]`);
  - per chi non ha un volto (SYSTEM, OBSERVER) il testo occupa tutta la larghezza.
- **Asterisco**: ogni battuta comincia con `* `, e le righe che vanno a capo sono rientrate sotto il testo. Si può disattivare per singolo personaggio: per esempio SYSTEM scrive come un terminale.
- **Voce**:
  - ogni personaggio ha il suo "bip" (forma d'onda, altezza, variazione casuale), suonato ogni 1–2 lettere e mai su spazi e punteggiatura;
  - voci di partenza: Bia acuta e morbida, gatto breve e secco, SYSTEM/OBSERVER metalliche, Librarian e Clockkeeper più gravi;
  - le battute senza un personaggio (descrizioni) usano una voce neutra.
- **Ritmo**:
  - velocità del testo propria di ogni personaggio;
  - pausa automatica dopo `. , ! ? …`;
  - comandi dentro il testo: pausa (`{p:400}`), velocità (`{s:2}`) e tremolio delle lettere (`{shake}…{/shake}`, per l'Observer e i momenti di tensione).
- **Nomi**: come nei giochi di riferimento, il nome di chi parla non compare: si riconosce dalla faccia e dalla voce. Un'opzione per personaggio permette di mostrarlo, per esempio finché i ritratti sono provvisori.
- **Scelte**: compaiono nel box. Due opzioni stanno affiancate, tre o quattro una sotto l'altra, con il cuore ♡ accanto a quella selezionata.

## Requisiti funzionali
- **FR-01 Avvio**: lo smistamento all'avvio segue il flusso "Avvio" qui sopra.
- **FR-02 Movimento**: movimento in 4 direzioni, collisioni con muri e mobili, animazione di camminata, il gatto segue a distanza.
- **FR-03 Interazione**: A sull'oggetto o NPC davanti (entro mezzo tile) avvia il suo script. Le uscite cambiano stanza con dissolvenza.
- **FR-04 Dialoghi in stile Undertale/Deltarune** (dettagli nella sezione "Stile dei dialoghi"):
  - box nero con bordo bianco, in basso, con la faccia del personaggio a sinistra;
  - testo lettera per lettera, con un "bip" con la voce del personaggio;
  - A passa alla pagina successiva, B completa subito la pagina;
  - al massimo 3 righe per box, con a capo automatico e più pagine se serve;
  - lettere accentate (à è é ì ò ù Ü) e il simbolo ♡;
  - sostituzione di `{CAT_NAME}`.
- **FR-05 Scelte**: da 2 a 8 opzioni dentro il box (oltre quattro la lista scorre), con un cuore ♡ come cursore. Un'opzione può comparire solo se è vera una condizione.
- **FR-06 Indizi**: ogni indizio di un enigma resta riesaminabile finché l'enigma non è risolto, e anche dopo.
- **FR-07 Suggerimenti**: la politica 2/4 errori vale per L, C e O-PUZZLE. Il contatore degli errori è salvato.
- **FR-08 Salvataggio**:
  - si salva ai checkpoint di `STORIA.md` §13 e a ogni cambio di stanza;
  - uno spegnimento in qualsiasi momento lascia il salvataggio precedente o quello nuovo, mai uno rovinato;
  - `RIGIOCA` riparte da `BOOT` tenendo `cat_name`, `companion_unlocked` e la preferenza audio.
- **FR-09 Bacini**: `SÌ / NON ORA`. Con `NON ORA` si può richiedere il bacino più tardi. Raccogliendone 3 si vede il segreto dell'epilogo.
- **FR-10 Nome**:
  - da 1 a 10 caratteri dopo aver tolto gli spazi all'inizio e alla fine;
  - sono ammessi A–Z, a–z, 0–9 e spazio interno;
  - il tasto backspace cancella, e un nome vuoto non può essere confermato;
  - non c'è nessun nome suggerito.
- **FR-11 Companion**:
  - stati degli occhi: `IDLE, BLINK, CURIOUS, HAPPY, SLEEPY, ASLEEP, STARTLED, RAIN, KISS`;
  - reazioni ad A e B, e il menu di FR-11/§11;
  - battute casuali con un tempo minimo tra l'una e l'altra;
  - quando nessuno lo usa, il gatto si addormenta e la retroilluminazione si abbassa.
- **FR-12 Pausa** (MENU durante la storia): `CONTINUA / OGGETTI / AUDIO SÌ-NO`. `OGGETTI` mostra il disegno dopo che è stato raccolto.
- **FR-13 Audio**: una voce di testo per ogni personaggio (vedi "Stile dei dialoghi"); suoni per selezione, conferma, errore, bacino e porta; 5 musiche in loop, una per stanza (HUB, Biblioteca, Stazione, aula, Osservatore); un silenzio voluto nel finale. L'opzione sonoro acceso/spento viene salvata.
- **FR-14 LED**: viola durante le battute di Bia, rosso per tutta la rivelazione dell’Osservatore anche quando parla Bia, spento negli altri dialoghi e al termine della scena. Il simulatore lo mostra con un piccolo indicatore.
- **FR-15 Strumenti di sviluppo** (solo nel simulatore): avvio diretto da una stanza o un'etichetta dello script, impostazione di flag, partita da zero. Nel firmware non sono inclusi.

## Vincoli
- I limiti di `STORIA.md` §0: 480×320 disegnato a fasce, niente PSRAM, 3 MB di flash per il gioco, DAC a 8 bit, testo pixel ingrandito 2×.
- Lo stesso codice di gioco gira su PC e sulla scheda: la differenza sta solo in `src/platform/`.
- Il gioco è completabile senza touch.

## Ipotesi
- La grafica definitiva arriverà come PNG nelle dimensioni di `STORIA.md` §13. Se non rispetta il formato, lo script di conversione la rifiuta con un messaggio chiaro.
- Le melodie verranno scritte nel formato a note descritto nella specifica tecnica.

## Criteri di accettazione
- **CA-01** (FR-01, FR-08): spegnendo il simulatore in un punto qualsiasi e riavviandolo, si riparte dall'ultimo checkpoint con gli stessi flag. Vale anche durante la conferma del nome: o si torna al nome, o si entra nel companion.
- **CA-02** (FR-04, FR-05): ogni battuta di `story/` sta nel box senza uscire dai bordi. Il controllo della build segnala le righe singole troppo lunghe.
- **CA-03** (FR-06, FR-07): ogni enigma si risolve anche sbagliando apposta; dopo 2 e 4 errori compaiono i suggerimenti giusti.
- **CA-04** (tutta la storia): il test automatico di playthrough arriva da `BOOT` all'epilogo con le scelte di riferimento e controlla i flag finali.
- **CA-05** (FR-10): nomi vuoti, di soli spazi o con più di 10 caratteri non si possono confermare; `MODIFICA` conserva il testo.
- **CA-06** (FR-11, FR-08): dopo lo sblocco, ogni avvio porta al companion; `RIGIOCA` non cancella il nome.
- **CA-08** (FR-04, FR-13):
  - ogni personaggio si riconosce a occhi chiusi dalla voce;
  - B completa la pagina e A la fa avanzare;
  - le pause sulla punteggiatura e `{p:}` si sentono;
  - `{shake}` fa tremare solo il testo racchiuso.
- **CA-07**: una persona diversa da Tommi finisce la storia nel simulatore senza aiuto (corrisponde a F1 del piano, poi da ripetere sulla scheda).

## Decisioni di prodotto ancora aperte (non bloccano l'inizio)
- Palette e grafica definitive, aspetto degli occhi del gatto: arriveranno con gli sprite.
- Melodie delle 3 musiche: chi le scrive, se tu oppure io partendo da un'indicazione di atmosfera.
- Contenuto di `IMPOSTAZIONI` nel companion (luminosità? volume?) e testi del menu `PARLA`.
- Easter egg sul Pokémon preferito di Tommi.
