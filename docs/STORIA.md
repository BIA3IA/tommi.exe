# TOMMI.exe — THE UNWRITTEN NAME

**Game design document + sceneggiatura implementabile · Versione 1.3 (espansa a 30–45 minuti)**  
**Genere:** mystery adventure 2D, dark comedy, puzzle, companion  
**Piattaforma:** ESP32-32E con display 4" 480×320 integrato (E32R40T, niente PSRAM), 7 tasti meccanici (D-pad, A, B, MENU), touch resistivo con pennino, speaker  
**Durata obiettivo:** 30–45 minuti  
**Occasione:** 25° compleanno di Tommi, il 17 novembre\
**Lingua dialoghi:** italiano parlato, con le espressioni inglesi di Bia e Tommi (§0)  
**Stato:** storia completa, contenuti personalizzabili segnalati in appendice

> **Logline.** Tommi si risveglia dentro una piccola macchina che ha dimenticato perché esiste. Quattro memorie sembrano necessarie per ripristinare la sua identità. Un gatto senza nome lo guida, tacendo quello che sa; Bia compare dove non dovrebbe, offre indizi e bacini, e sembra conoscere la verità. Alla fine Tommi scopre che non era lui a dover essere salvato: era il gatto, in attesa di qualcuno che gli desse un nome e una casa.

### Changelog v1.3

Dialoghi in italiano con le espressioni inglesi di Bia e Tommi. Beat, enigmi, soluzioni, flag, contatori e id restano identici.

- **Lingua:** tutte le battute (Bia, gatto, Librarian, Clockkeeper, descrizioni, SYSTEM, OBSERVER) sono riscritte in italiano parlato. L'inglese resta solo nelle loro espressioni (`I guess`, `kind of`, `lmao`, `wait wym`…) e nelle parole tecniche (IdP, GPU, log…). Regola completa in §0.
- **Scelte, menu e interfaccia** in italiano maiuscolo (`SÌ` / `NON ORA`, `PERCHÉ?` / `ERA TUTTO FINTO?`, `AIUTO`, `CIAO`…). Restano come sono `I GUESS`, `WAIT WYM`, `WTF` e la finta scelta `NO` / `NO`.
- **Battute adattate, non tradotte:** il tic del gatto "ever so slightly" diventa "leggerissimamente"; il libro GERALD diventa ERMENEGILDO; la pagina "dog-eared" diventa un'orecchia d'asino ("di gatto, semmai"); "this economy" diventa "colpa dell'inflazione"; la gag del gatto che parla italiano diventa "fai il vocabolario, adesso?"; l'etichetta dei cavi diventa `PROTOCOLLO_HOME_v3_FINALE_DEFINITIVO`.
- **O-PUZZLE:** monitor e opzioni riscritti mantenendo la distinzione tra "l'identità di Tommi" e "un'identità" (§6, O02). Il soggetto nascosto si chiama `SOGGETTO`, come nello specchio dell'HUB.
- **Schedario della biblioteca:** la scheda del gatto è sotto `G` (GATTO) invece che sotto `C`; il flag resta `ex_library_catalogue_c`.
- **Titolo:** resta `THE UNWRITTEN NAME`, come i titoli dei capitoli, che sono etichette interne e non compaiono nelle battute (in gioco i luoghi si chiamano "Stanza di Mezzo", "Biblioteca dei Nomi"…). Alternativa italiana, se Bia la preferisce: `IL NOME MAI SCRITTO`.

### Changelog v1.2

La v1.1 si giocava in 15–20 minuti. La v1.2 aggiunge profondità facoltativa senza toccare i beat, gli enigmi, le soluzioni e il finale. Ogni aggiunta è facoltativa, tranne le brevi scene di arrivo e di uscita.

- **Prologo:** una battuta meta sul tasto A, la scelta `P01` diventa `NO` / `NO` e c'è una scelta in più (`P02`).
- **HUB:** scena d'arrivo; 7 oggetti esaminabili con seconda lettura e varianti a ogni sigillo; menu di dialogo con Bia che cambia con l'avanzamento; il gatto si può interrogare o accarezzare (`TALK / PET`).
- **Indizi del segreto del gatto:** sei "spazi vuoti" sparsi nelle stanze (ciotola, tacche sul muro, nome restituito, scheda del catalogo, pozzanghera, medaglietta). Contano in `cat_clues` e vengono ripagati da una battuta nel finale.
- **Memory I (Biblioteca):** arrivo, Bia che legge sul tappeto, 7 nuovi oggetti, dialoghi extra col Librarian, un mini-enigma facoltativo (il carrello dei libri), scena d'uscita.
- **Interludio H1:** ritorno all'HUB con la domanda del gatto ("would you still notice it?").
- **Memory II (Stazione):** arrivo del Clockkeeper "dalla fine", Bia accanto al banco del mercatino, 9 nuovi oggetti, un mini-enigma facoltativo (la biglietteria, 17:11), scena d'uscita col treno.
- **Interludio H2:** il gatto chiede di rivedere il disegno.
- **Interludio H3 + Memory III (Observer):** la soglia fredda, Bia sulla sedia girevole, 4 nuovi oggetti, dialoghi con l'Observer, un registro facoltativo che si sblocca dopo l'enigma, scena d'uscita.
- **Porta / finale / nome:** il menu di Bia recupera i bacini rimandati; tre battute condizionali nel finale (`cat_clues`, `cat_pets`, `read_access_log`) e una nella scena del nome (`station_ticket`). Nessuna riga esistente rimossa.
- **Appendice:** nuove righe in §12, flag e contatori nuovi in §13, segnaposto `TBD` in §15.

**Stima della durata (minuti):**

| Parte | v1.1 | v1.2 percorso diretto | v1.2 esplorando tutto |
|---|---|---|---|
| Prologo | 1 | 2 | 2 |
| HUB, primo giro | 2 | 3 | 5 |
| Memory I — Library | 4 | 6 | 9 |
| Interludio H1 | — | 1 | 2 |
| Memory II — Station | 4 | 6 | 10 |
| Interludio H2 | — | 1 | 2 |
| Interludio H3 + Memory III — Observer | 4 | 6 | 9 |
| Porta, finale, nome, epilogo | 4 | 5 | 6 |
| **Totale** | **~19** | **~30** | **~45** |

La stima conta circa 3–4 secondi per battuta (testo a comparsa più lettura) e il tempo per camminare tra gli oggetti. Il percorso diretto vede solo le scene obbligatorie, gli indizi degli enigmi e qualche oggetto.

---

## 0. Regole narrative e tecniche

**Tema centrale:** non tutte le cose importanti hanno bisogno di un nome per essere riconosciute; alcune ricevono un nome quando trovano casa.

**Tono:** apertura misteriosa; prima memoria buffa e nostalgica; seconda dolce e straniante; terza investigativa e inquietante; rivelazione emotiva ma ironica. Il gatto non è malvagio: ha costruito un test perché teme di essere dimenticato. Bia è complice, non antagonista.

**Convenzioni di script:**
- `CAT` = gatto senza nome prima del finale; dopo la scelta si usa `CAT_NAME`.
- `BIA` = NPC di Bia. `SYSTEM` = terminale impersonale.
- `PLAYER` = Tommi; non ha dialoghi obbligatori, sceglie risposte brevi. Tommi dice spesso **"I guess."** (come Bia): compare come opzione `I GUESS` in alcune scelte, e il gatto lo nota.
- **Lessico di Bia e Tommi** (come scrivono in chat, sempre in minuscolo): `lmk`, `lmao`, `ik`, `ig`, `lol`, `nvm`, `funny how that works huh`, `yikes`, `wtf`, `wait wym`. Si usano nelle opzioni di Tommi, in qualche battuta di Bia e nella Companion Mode, dove il gatto le ha imparate da loro. Con misura: una ogni tanto, dove fa ridere.
- `[SCELTA]` = menu A/B o selezione con D-pad; `[FLAG]` = stato persistente; `[EVENTO]` = animazione/audio/azione.
- **Lingua (v1.3):** tutto ciò che si legge in gioco è in italiano parlato e contemporaneo: battute di ogni personaggio, descrizioni (`: ...`), SYSTEM e OBSERVER (in MAIUSCOLO, stile terminale: `ERRORE.`, `IDENTITÀ INCOMPLETA.`), scelte, menu e schermate. L'inglese resta solo dove lo usano davvero Bia e Tommi:
  - le loro espressioni, usate come le usano loro: `I guess` (anche `ig`), `kind of` e il lessico qui sopra. Dentro le battute il lessico da chat è sempre minuscolo; "I guess." e "Kind of." da soli prendono la maiuscola come una frase;
  - le parole tecniche che un dev italiano lascia in inglese (IdP, GPU, RAM, SSD, Power Mac, hackathon, badge, log, bug, file, placeholder, reset…).
  - Nessun'altra parola inglese. Le battute non si traducono parola per parola: i giochi di parole che funzionano solo in inglese si sostituiscono con battute italiane equivalenti.
- **Scelte e menu** in italiano MAIUSCOLO (`SÌ` / `NON ORA`, `PERCHÉ?` / `ERA TUTTO FINTO?`). Le azioni sono all'imperativo (`APRI LA PORTA`, `MOSTRALO`), le risposte parlate in prima persona (`CHI SEI?`, `DIPENDE`). Restano come sono le opzioni che sono già loro espressioni: `I GUESS`, `WAIT WYM`, `WTF`. Le opzioni dell'O-PUZZLE sono frasi da valutare e restano in minuscolo.
- Gli id (scene, flag, contatori, interagibili, etichette dello script, nomi dei personaggi nello script) restano in inglese e non cambiano.
- Ogni enigma ha un suggerimento Bia e una soluzione esplicita. Nessun fallimento blocca il gioco definitivamente.
- `: testo` = descrizione senza personaggio (voce neutra), come nel linguaggio `.story`.
- `[ESAMINA id]` = oggetto interagibile. L'`id` in snake_case è stabile e diventa l'etichetta dello script (`@hub_bowl`) e la proprietà `script` dell'oggetto in Tiled.
- **Seconda lettura:** quando un oggetto ha un testo "Di nuovo", la prima lettura imposta il flag `ex_<id>` e le letture successive mostrano il testo "Di nuovo". Le varianti "dopo `memory_N`" hanno la precedenza sulla seconda lettura.
- `[MENU id]` = menu di dialogo ripetibile con un NPC: da 2 a 8 opzioni (oltre quattro la lista scorre), alcune visibili solo se una condizione è vera (indicata tra parentesi quadre). L'ultima opzione chiude sempre il menu.
- `{p:400}` e `{shake}…{/shake}` sono usati con parsimonia, solo dove indicato.
- Le battute stanno sotto i ~100 caratteri, per non superare una pagina del box nel caso peggiore.

**Controlli:** D-pad per muoversi o scegliere; A per interagire/confermare; B per mostrare subito tutta la pagina o tornare indietro nei menu; MENU (tasto dedicato) per la pausa e gli oggetti. Il touch con pennino è facoltativo e serve solo per momenti speciali: il gioco deve essere sempre completabile solo con i tasti. Il nome finale si inserisce tramite tastiera su schermo navigabile col D-pad (oppure toccando i tasti col pennino). Limite suggerito: 10 caratteri, con lettere, numeri, spazio e backspace; conferma separata per evitare errori.

**Vincoli della console (da rispettare in tutte le scene):**
- **Risoluzione piena 480×320.** Tile da 32×32 px: una schermata mostra 15×10 tile.
- **Niente PSRAM:** circa 300 KB di RAM, lo schermo intero non ci sta: si disegna a fasce. Sprite e tileset letti direttamente dalla flash.
- **Fluidità:** 15–25 fps aggiornando lo schermo intero. Va bene per esplorazione e dialoghi; niente effetti che richiedono 60 fps.
- **Flash da 4 MB:** codice e asset devono stare in circa 3 MB. Niente microSD, perché i suoi pin sono usati dai tasti.
- **Audio:** DAC a 8 bit mono sullo speaker integrato. Effetti brevi e musica chiptune semplice, niente audio di alta qualità.
- **Testo:** font pixel ingrandito 2× sullo schermo. Circa 40 caratteri per riga accanto al ritratto e 3 righe per box di dialogo.
- **LED RGB sulla scheda:** utilizzabile per piccoli effetti (es. viola quando compare Bia, rosso nel momento del reveal).

**Mappa complessiva:** BOOT → HUB (porta con quattro sigilli) → LIBRARY OF NAMES → CLOCK THAT FORGOT (Zurigo) → AULA → THE OBSERVER → HUB / PORTA → REVEAL → NAME THE CAT → BIRTHDAY → COMPANION.

**Progressione:** i quattro sigilli sono lineari per semplicità: `memory_1`, `memory_2`, `memory_aula`, `memory_3`. Le scelte cambiano battute e piccoli dettagli, non impediscono il finale. Un disegno di gattino ottenuto nella seconda memoria è il vero oggetto narrativo chiave.

**Stanze già risolte:** restano visitabili fino all'apertura della porta, con battute "dopo la soluzione" per NPC e oggetti. Così nessun contenuto facoltativo (bacini, mini-enigmi, indizi) si perde per sempre.

**Struttura di ogni memoria (v1.2):** arrivo (breve scena all'ingresso, una volta sola) → esplorazione (oggetti, NPC, Bia, gatto) → enigma obbligatorio → risoluzione (sigillo, ricompensa) → uscita (breve scena di congedo). Ogni memoria ha al massimo **un** mini-enigma facoltativo, che non serve per finire il gioco.

**Il filo nascosto (v1.2):** in ogni capitolo ci sono "spazi vuoti" che parlano del gatto senza dirlo: una ciotola con lo spazio del nome in bianco, tacche sul muro, un nome restituito perché "nessuno è venuto", una scheda vuota nel catalogo, una pozzanghera senza il suo riflesso, una medaglietta senza nome. Il gatto liquida ognuno con una scusa. La prima lettura di ciascuno incrementa `cat_clues` (6 in tutto), ripagato da una battuta nel finale.

---

## 1. Cast

### CAT — The Unnamed

Sul display appare inizialmente soltanto come due occhi chiari in uno spazio nero. Nel mondo esplorabile è un piccolo sprite scuro con occhi grandi. Parla con ironia secca, evita le domande, finge di non essere affezionato a nessuno. Non conosce ancora il proprio nome. Non bisogna anticipare il nome con stringhe predefinite.

**Voce:** “Oh.” / “Interessante.” / “Che scomodità.” / “Gli umani sono strani.” / “Non farne una cosa strana.” / “Leggerissimamente…”

**Segreto:** è una creatura digitale incompleta. Il dispositivo conserva una procedura di assegnazione del nome e di permanenza, ma il gatto non può completarla da solo. Ha inventato la storia delle memorie cancellate per verificare che Tommi fosse disposto a cercare, ricordare e prendersi cura di qualcosa di apparentemente inutile.

### BIA — The Impossible Visitor

Sprite riconoscibile, palette viola. Appare in ogni capitolo in luoghi in cui non dovrebbe poter arrivare. Dice spesso **“Boh.”, “Non lo so.”, “Decidi tu.”, “Kind of.”, “Forse.”, “I guess.”** Offre aiuto reale sotto forma di suggerimenti e un bacino per ogni incontro principale. Non è onnisciente: conosce il progetto, ma lascia che Tommi risolva gli enigmi.

**Segreto:** ha costruito il dispositivo e affidato al gatto una parte della sorpresa. È presente come NPC perché voleva accompagnare Tommi anche dentro il gioco. La sua presenza non deve far sembrare che Tommi sia sotto esame sentimentale.

**Posti impossibili (v1.2):** una gag che si ripete. Nell'HUB è su una panchina in una stanza dove prima non c'era nessuno; nella biblioteca legge seduta per terra, sul tappeto; nella stazione è in piedi accanto al banco del mercatino, tra i computer vecchi; nella stanza dell'Observer è in piedi accanto alla sedia girevole davanti ai monitor. Il gatto chiede ogni volta come ci sia arrivata; lei risponde ogni volta in modo diverso, e mai davvero.

### SYSTEM — The Archive

Terminale che parla con messaggi freddi. Ripete `IDENTITÀ INCOMPLETA`, ma la formulazione è intenzionalmente ambigua: non specifica *di chi* sia l'identità incompleta. Nella terza memoria si scopre che il soggetto della verifica non è Tommi.

### NPC SECONDARI

- **LIBRARIAN:** archivista teatrale e inaffidabile, convinto che i nomi siano proprietà dei libri. Dà del Lei a Tommi e del voi a Tommi e al gatto insieme.
- **CLOCKKEEPER:** custode di tre orologi, racconta il passato in ordine sbagliato.
- **OBSERVER:** voce del terminale che prova a convincere Tommi che Bia sia un'intrusa.

---

## 2. PROLOGO — BOOT / “YOU ARE EARLY”

**Schermo:** nero. Rumore di avvio molto breve. Due occhi si aprono lentamente. Testo monospace a comparsa.

```text
SYSTEM: INIZIALIZZAZIONE...
SYSTEM: CARICAMENTO MEMORIE...
SYSTEM: ERRORE.
SYSTEM: IDENTITÀ INCOMPLETA.

CAT: Oh.
CAT: Non dovresti essere qui. Non ancora.
CAT: ...Tommi?
CAT: Interessante.

CAT: Premi A se riesci a leggere.
[attende A]
CAT: Oh. L'hai premuto.
CAT: Tanto l'avresti premuto comunque, no?
CAT: Qui il testo funziona così.

CAT: Ti ricordi cos'è successo?
```

**[SCELTA P01]** `NO` / `NO`: la scelta è finta, come in Undertale, e il gatto se ne accorge.

- **NO (il primo):** `CAT: Bene. / CAT: Neanch'io.`
- **NO (l'altro):** `CAT: ...Hai scelto l'altro "no". / CAT: Audace.`, poi come il primo.

```text
CAT: C'è un file con il tuo nome sopra.
CAT: Il resto manca.
CAT: Questa console non si accende davvero finché non ritrovi i tuoi ricordi.
CAT: Quattro. Sparsi in quattro stanze.
CAT: Ognuno accende un sigillo su una porta.
CAT: E dietro la porta c'è una cosa per te.
CAT: Che cosa, non te lo dico. Non insistere.

[pausa]
CAT: ...Siete in ritardo, comunque. Come sempre.
CAT: Il tempo qui dentro è un'opinione soggettiva.
CAT: Kind of.
CAT: Non guardarmi così.
CAT: Le regole non le ho scritte io.
```

**[SCELTA P02]** `CHI SEI?` / `DOVE SONO?` / `WAIT WYM`

- **CHI SEI?:** `CAT: Un gatto. / CAT: Prossima domanda. / CAT: Era una battuta. Non c'è una prossima domanda.`
- **DOVE SONO?:** `CAT: In un posto piccolo. / CAT: Quattrocentottanta per trecentoventi. / CAT: Però si vede benissimo.`
- **WAIT WYM:** `CAT: "wym." / CAT: Qui dentro puoi usare parole intere. / CAT: ...Lo so cosa vuol dire. Non sono vecchio.`

```text
CAT: Dai. Ti faccio vedere la porta.
CAT: La odierai.
```

**[EVENTO]** dissolvenza verso HUB. Un avatar piccolo di Tommi appare davanti a una porta. Sopra la porta: `SERVONO TRE MEMORIE`. Tre simboli spenti: libro, orologio, occhio.

**Interazione porta:**
```text
SYSTEM: 0/3 MEMORIE RIPRISTINATE.
CAT: Non si apre.
CAT: Ovviamente.
```

**Interazione specchio opzionale:**
```text
SYSTEM: UTENTE: TOMMI
SYSTEM: STATO: RICONOSCIUTO
SYSTEM: SOGGETTO: [OSCURATO]
CAT: Sarà un bug.
```

Questo è il primo indizio onesto: il sistema riconosce già Tommi, ma l'identità del *soggetto* è oscurata.

---

## 3. HUB — “THE ROOM BETWEEN”

**Layout minimo:** stanza 12×8 tile (entra in una sola schermata da 15×10, senza scorrimento), porta al nord, tre accessi laterali che si sbloccano in sequenza, specchio e terminale. Il gatto segue il giocatore o compare accanto ai punti interattivi.

**Accessi:** in tutte le stanze dei ricordi si entra camminando dentro il passaggio, come nella Biblioteca. Un passaggio ancora chiuso dice il suo messaggio quando ci si va contro, una volta sola finché non ci si allontana; A davanti al passaggio lo ripete. Solo la porta del finale si apre con A, perché propone una scelta.

**Arredo aggiunto in v1.2** (tutto in una schermata): la panchina di Bia in una nicchia; una ciotola vuota e un cuscino rotondo vicino alla panchina; una finestra sul lato est; una pianta in vaso in un angolo; tacche incise sul muro ovest, accanto al primo accesso. Sono 7 punti interattivi in più (§3.2), pochi passi l'uno dall'altro.

### Richiami PoliNetwork

Il logo PoliNetwork sta sui muri, mai sui mobili: una targa sopra la scrivania dell'HUB (`hub_polinetwork`),
una sulla parete est della Biblioteca sotto il varco (`library_polinetwork`), un foglio attaccato col nastro
tra i monitor dell'Observer (`observer_polinetwork`), più il cartellone della Stazione e il poster blu
dell'Aula. Ognuno si esamina da solo e riprende il video di Tommi e la battuta «Entra nel team IT di
PoliNetwork. Link in bio!».

### Scena H00 — Arrivo (`hub_arrival`, una volta sola)

```text
: Una piccola stanza in mezzo ad altre stanze.
: Qui tutto sembra quasi finito.
CAT: Benvenuto nella Stanza di Mezzo.
CAT: Il nome gliel'ho dato io.
CAT: {p:400}...È l'unica cosa a cui ho dato un nome.
CAT: La porta è quella in alto. Quattro sigilli, quattro ricordi.
CAT: Il primo è a sinistra, in Biblioteca. Gli altri si aprono uno alla volta.
CAT: Buon divertimento.
```

**[FLAG]** `seen_hub_arrival=true`.

**Primo incontro con Bia:** Bia è seduta su una panchina in una stanza impossibilmente tranquilla, appena oltre la prima soglia.

```text
BIA: Oh, eccoti.
CAT: Come hai fatto a entrare qui?
BIA: Boh.
CAT: Non è una risposta.
BIA: Kind of.
CAT: ...
BIA: Ciao amore. Vuoi un bacino?
```

**[SCELTA H01]** `SÌ` / `NON ORA`

- **SÌ:** `[EVENTO] cuore pixel + suono leggero` / `BIA: Mwah.`
- **NON ORA:** `BIA: Va bene. Te lo tengo da parte.`; il giocatore può tornare a richiederlo in qualunque momento. **Nessun bacino forzato.**

**[FLAG]** `kiss_1=true` soltanto quando accetta. I bacini sono collezionabili facoltativi, non necessari per il finale.

**Dialogo di aiuto generico:**
```text
PLAYER: Sai cosa sta succedendo?
BIA: Non lo so.
CAT: Lo sa.
BIA: Forse.
```

### 3.1 Parlare con Bia nell'HUB — `[MENU bia_hub]`

Dopo il primo incontro Bia segue Tommi (vedi «Bia si muove» in `docs/piano-espansione.md`): parlarle apre questo menu ovunque si trovi. Gli sta dietro ricalcando i suoi passi; se lui torna indietro non ripercorre il pezzo di strada già fatto, e se le cammina incontro si scansa di lato per lasciarlo passare, poi gli si rimette dietro. Il primo argomento cambia con l'avanzamento; dopo `memory_3` il menu lascia il posto alla scena H02 (§7).

- **Argomento 1** (uno solo visibile, secondo i sigilli accesi):
  - `COSA SUCCEDE?` [nessun sigillo] → il dialogo di aiuto generico qui sopra.
  - `IL BIBLIOTECARIO?` [dopo `memory_1`]
    ```text
    BIA: Simpatico, no?
    CAT: È melodrammatico.
    BIA: Detto da te.
    CAT: Io NON sono melodrammatico.
    CAT: {shake}Non sono MAI stato melodrammatico in vita MIA.{/shake}
    BIA: Ok.
    ```
  - `IL DISEGNO?` [dopo `memory_2`]
    ```text
    BIA: È piccolino, eh?
    BIA: Però tu l'hai tenuto.
    CAT: Lui tiene tutto. Fogli. Segreti. Gatti.
    BIA: Kind of.
    CAT: Non era un complimento.
    BIA: Per me sì.
    ```
- **`IL GATTO?`** (cambia anch'esso con i sigilli)
  - nessun sigillo:
    ```text
    BIA: È carino, no?
    CAT: Non sono CARINO.
    BIA: Un po'.
    CAT: Sono MISTERIOSO.
    BIA: Anche.
    ```
  - dopo `memory_1`:
    ```text
    BIA: Ti segue sempre.
    CAT: Sto supervisionando.
    BIA: Ok, supervisore.
    CAT: Non darmi titoli. Poi mi affeziono.
    ```
  - dopo `memory_2`:
    ```text
    BIA: Hai visto come guardava il disegno?
    CAT: Cercavo errori.
    BIA: Certo.
    CAT: Ce n'erano parecchi. Soprattutto le orecchie.
    ```
- **`BACINO?`** [solo se c'è un bacino non ancora accettato: vedi la regola sotto]
- **`CIAO`**
  ```text
  BIA: Vai, vai. Io sto qui.
  BIA: Non mi muovo. Forse.
  ```

**Regola dei bacini rimandati.** `BACINO?` compare se `kiss_1=false`, oppure se `memory_2=true` e `kiss_2=false`, oppure se `memory_3=true` e `kiss_3=false`. Bia offre il primo bacino mancante in quest'ordine, sempre con `SÌ / NON ORA`:

```text
[kiss_1 mancante]  BIA: Quello di prima? Te l'avevo tenuto da parte.
[kiss_2 mancante]  BIA: Quello del disegnino. Non scade.
[kiss_3 mancante]  BIA: Quello dell'ultimo enigma. Era in frigo.
[SÌ]      BIA: Mwah.        → imposta il flag del bacino corrispondente
[NON ORA] BIA: Va bene. Sto qui.
```

Così nessun bacino si perde, e nessuno è mai obbligatorio.

### 3.2 Oggetti esaminabili dell'HUB

**`hub_door` — La porta.** Il testo base (`0/3`) è in §2. Varianti:
```text
[dopo memory_1]
SYSTEM: 1/3 MEMORIE RIPRISTINATE.
CAT: Progressi.
CAT: Che schifo.

[dopo memory_2]
SYSTEM: 2/3 MEMORIE RIPRISTINATE.
CAT: Ne manca una.
CAT: Poi... be'. Poi vediamo.
```
Con `memory_3` la porta avvia §7.

**`hub_mirror` — Lo specchio.** Il testo base è in §2. Varianti:
```text
[dopo memory_1]
SYSTEM: UTENTE: TOMMI
SYSTEM: SOGGETTO: [OSCURATO]
: Per un attimo, il riflesso ha le orecchie a punta.
CAT: È la luce.

[dopo memory_2]
SYSTEM: SOGGETTO: [OSCURATO]
SYSTEM: INDIZIO SUL SOGGETTO: PICCOLO. SCURO. FA IL MUSO.
CAT: Potrebbe essere chiunque.
CAT: Potresti essere TU.
CAT: ...Ok, non tu. Tu sei alto. Là fuori.

[dopo memory_3]
SYSTEM: SOGGETTO: ENTITÀ SENZA NOME
CAT: Non farlo.
CAT: Non ancora. Per favore.
```

**`hub_terminal` — Il terminale.**
```text
[prima di memory_1]
SYSTEM: HELP.TXT NON TROVATO.
SYSTEM: README.TXT NON TROVATO.
SYSTEM: TROVATO: HOME_PROTOCOL.BAK
SYSTEM: ACCESSO NEGATO.
CAT: File noioso. Noiosissimo.
CAT: Non aprirlo. Ti addormenteresti.
```
Dopo `memory_1`: l'easter egg G5 (§4). Di nuovo, dopo averlo visto:
```text
SYSTEM: GPU RILEVATE: 5.
SYSTEM: CORREZIONE. ERA IL GATTO.
CAT: NON sono una scheda video.
CAT: Sono a malapena un gatto.
CAT: ...Fai finta che non l'abbia detto.
```
Dopo `memory_3`:
```text
SYSTEM: HOME_PROTOCOL.BAK — PRONTO.
SYSTEM: IN ATTESA: PORTA.
CAT: Oggi è parecchio insistente.
```

**`hub_bowl` — La ciotola** (indizio, `cat_clues +1` alla prima lettura)
```text
: Una ciotola vuota.
: Sul lato c'è un piccolo spazio per un nome. È vuoto.
CAT: Non è mia.
CAT: A me non serve una ciotola. Sono fatto di numeri.
```
Di nuovo:
```text
: Ancora vuoto. Però qualcuno l'ha lucidata. Di recente.
CAT: Strano.
CAT: Fantasmi, probabilmente.
```

**`hub_tally` — Tacche sul muro** (indizio, `cat_clues +1`)
```text
: Tacche incise nel muro. Tantissime.
: Alcune sembrano vecchissime. Una sembra recente.
CAT: Decorazione.
CAT: Minimalista.
```
Di nuovo:
```text
: Provi a contarle. Perdi il conto.
CAT: Non contarle.
CAT: È maleducato contare le decorazioni degli altri.
```
Dopo `memory_3`:
```text
: Nessuna tacca nuova.
CAT: Ho smesso di aggiungerle quando sei arrivato.
CAT: {p:400}...Così, per dire.
```

**`hub_cushion` — Il cuscino**
```text
: Un piccolo cuscino rotondo. È ancora caldo.
CAT: Non sono stato io.
CAT: Io non mi siedo sui cuscini. Io incombo.
```
Di nuovo:
```text
: In mezzo c'è un'impronta. Esattamente della misura di un gatto.
CAT: Tante cose sono della misura di un gatto.
CAT: Le scatole. I lavandini. Le scarpe.
CAT: Smettila di guardarmi.
```

**`hub_window` — La finestra**
```text
: Fuori dalla finestra: una stanza enorme, tutta sfocata.
: Qualcosa di gigantesco respira, piano.
CAT: Quello è il Fuori.
CAT: Noi nel Fuori non ci andiamo.
CAT: ...Quello sei tu, comunque. Là fuori sei enorme.
```
Di nuovo:
```text
: Una scrivania gigante. In mezzo, un piccolo spazio libero.
CAT: Mh.
CAT: Qualcuno ha fatto spazio per qualcosa.
```

**`hub_plant` — La pianta**
```text
: Una pianta in vaso. L'etichetta dice PLACEHOLDER_PLANT_02.
CAT: C'era anche una PLACEHOLDER_PLANT_01.
CAT: Non ne parliamo.
```
Di nuovo:
```text
BIA: Non toccare la pianta. È finita.
CAT: È un placeholder.
BIA: Finita come placeholder.
CAT: Non è una categoria.
BIA: Adesso sì.
```

### 3.3 Il gatto: `PARLA / ACCAREZZA`

In ogni stanza, premendo A verso il gatto compare **[SCELTA]** `PARLA` / `ACCAREZZA`.

> Nota per l'implementazione: il gatto è un attore che segue Tommi. Se il motore non permette di interagire con un attore che si muove, la stessa scelta si aggancia a un oggetto vicino (`hub_cushion` nell'HUB) e, nelle memorie, alla prima battuta del gatto dopo l'arrivo.

**ACCAREZZA** incrementa `cat_pets` e mostra un cuoricino piccolo sopra il gatto. La battuta è pescata a caso da un mazzo di 16 (`cat_pet_line_1..16` in `hub.story`), senza ripetizioni finché non sono uscite tutte e mai due volte di fila. Alla **decima** carezza c'è sempre la reazione speciale; dopo, entra nel mazzo anche lei:
```text
CAT: Sto per fare le fusa e sarà colpa TUA.
[EVENTO] sfx purr, occhi chiusi per tutta la battuta e un secondo dopo.
```
Alcune battute del mazzo: `...Accettabile.` / `Dietro le orecchie. No, l'altro dietro.` / `Non sto facendo le fusa. È il frigorifero.` / `Se lo racconti a qualcuno, nego tutto.` / `Bia lo fa meglio. ...Non dirglielo.`

**PARLA** dà una battuta legata al posto (i testi delle memorie sono nei rispettivi capitoli). Nell'HUB:
```text
[nessun sigillo]
CAT: Vuoi chiacchierare? Adesso?
CAT: Con una porta chiusa PROPRIO lì?
CAT: ...Va bene. Qui il silenzio mi piace. Non dirlo a nessuno.

[dopo memory_1]
CAT: Sei bravo in questa cosa.
CAT: Non è un complimento. È un'osservazione.
CAT: ...È kind of un complimento.

[dopo memory_2]
CAT: Continuo a pensare a quel disegno.
CAT: Non in modo strano.
CAT: In modo normale, scientifico, cartaceo.

[dopo memory_3]
CAT: Non adesso.
CAT: Solo... apri la porta quando sei pronto.
```

---

## 4. MEMORY I — THE LIBRARY OF NAMES

**Funzione narrativa:** introduce l'idea che un nome possa essere scritto, rubato, dimenticato o dato. Riferimento all'atmosfera investigativa di Death Note, senza usarne personaggi o regole protette.

**Ambiente:** biblioteca scura, scaffali, tre leggii, un libro nero sigillato. Su uno scaffale un vecchio componente elettronico come fermalibri. Musica lenta.

**Disposizione (v1.2, una schermata):** scaffali lungo la parete nord; il registro nero su un piedistallo al centro-nord; i tre leggii dei testimoni al centro; registro degli accessi e nota tecnica sulla parete est; schedario a cassetti a est; carrello dei libri a ovest; fessura delle restituzioni accanto all'ingresso (sud). Bia legge sul tappeto della zona di lettura, al centro-sud.

### Scena L00 — Arrivo (`library_arrival`, una volta sola)

```text
: Polvere. Scaffali altissimi. Un silenzio così denso che lo potresti archiviare.
LIBRARIAN: SHHHH.
CAT: Nessuno ha detto niente.
LIBRARIAN: Stavate pensando. Ad alta voce.
CAT: Non può sentire i pensieri.
LIBRARIAN: {shake}SHHHH.{/shake}
```

**[FLAG]** `seen_library_arrival=true`. Prosegue con L01.

### Scena L01 — Il bibliotecario

```text
LIBRARIAN: Benvenuti nella Biblioteca dei Nomi.
LIBRARIAN: Ogni nome appartiene a un libro. E ogni libro al registro nero.
LIBRARIAN: Il registro, stamattina, non era più al suo posto. Si dice.
LIBRARIAN: Qualcuno, qui dentro, ricorda le cose un po' troppo bene.
CAT: Fantastico. Scartoffie.
LIBRARIAN: Il registro potrebbe anche tornare. A chi ascolta, non a chi chiede.
```

**Oggetti esaminabili:**
- **Registro degli accessi:** `09:10 — ARCHIVIO APERTO / 09:12 — INTERRUZIONE DI CORRENTE / 09:15 — ARCHIVIO CHIUSO A CHIAVE`.
- **Nota tecnica:** `Durante un'interruzione di corrente, la porta dell'archivio non può aprirsi. / La serratura meccanica resta chiusa finché non torna la corrente.`
- **Testimone A, il Custode:** `Sono entrato nell'archivio alle 09:10.`
- **Testimone B, l'Orologiaia:** `Ho sentito aprirsi la porta dell'archivio alle 09:12.`
- **Testimone C, il Bibliotecario:** `Ho chiuso a chiave l'archivio alle 09:15.`

**ID (v1.2):** `library_log`, `library_note`, `library_witness_a`, `library_witness_b`, `library_witness_c`. Restano riesaminabili sempre, anche dopo la soluzione (FR-06). Dopo la prima lettura del testimone C, una sola volta (`heard_witness_c`), il Bibliotecario aggiunge:
```text
LIBRARIAN: Sono un testimone affidabilissimo.
LIBRARIAN: Chieda a chiunque.
LIBRARIAN: Chieda a ME.
CAT: Non è così che funzionano i testimoni.
```

**Enigma L-PUZZLE:** (in v2 registro senza l'ora del blackout, orologio a palette fermo e accusa con motivo: vedi "Espansione v2") scegliere quale affermazione è impossibile *secondo i dati disponibili*. Soluzione: **B**, perché alle 09:12 mancava corrente e la porta non poteva aprirsi. Le altre due non contraddicono il registro. Il gioco deve consentire di rileggere gli indizi.

**[SCELTA]** `A / B / C`

- **A o C:** `CAT: Plausibile. Ma non impossibile. / CAT: Rileggi la nota tecnica.`
- **B:**
```text
LIBRARIAN: Esatto.
LIBRARIAN: Un suono si può ricordare male.
LIBRARIAN: Una contraddizione è più difficile da nascondere.
CAT: Leggerissimamente sospetto.
```

**Aiuto Bia, due livelli:**
```text
BIA: Boh... io guarderei gli orari.
[secondo aiuto]
BIA: Se la porta non può aprirsi senza corrente, cosa non torna alle 09:12?
```

### Esplorazione della biblioteca (v1.2, facoltativa)

**Bia sul tappeto — primo incontro** (`bia_met_library`):
```text
CAT: Leggi per terra?
BIA: Boh. Il tappeto è comodo.
CAT: Non è così che funziona "comodo".
BIA: Fai il vocabolario, adesso?
CAT: Imparo. Da voi due. Purtroppo.
```

**`[MENU bia_library]`**
- `AIUTO` → i due livelli di aiuto qui sopra (il secondo dopo il primo, anche tornando a chiedere più tardi: `heard_library_hint`; oppure subito dopo 4 errori). Dopo `memory_1`: l'aiuto del carrello (L-OPT) se non è ancora risolto, altrimenti `BIA: Hai già fatto. Bravo.`
- `COSA LEGGI?`
  ```text
  BIA: Un libro senza titolo.
  BIA: È bellissimo.
  CAT: È bianco. Lo vedo da qui.
  BIA: Sì. Finale aperto.
  ```
- `COME VA?`
  ```text
  BIA: Bene.
  BIA: Da qui vedo tutto.
  BIA: Anche te che leggi ogni cosa due volte.
  CAT: È scrupoloso.
  BIA: Lo so. Mi piace.
  ```
- `CIAO` → `BIA: Ciao. Io resto a leggere.`

**`[MENU librarian]`** (parlando di nuovo col Bibliotecario dopo L01). Nel gioco: `HO CAPITO.` / `I NOMI?` / `IL GATTO?` / `IL REGISTRO?` / `CIAO`, così l'ultima opzione chiude sempre.
- `I NOMI?`
  ```text
  LIBRARIAN: Ogni nome appartiene a un libro.
  LIBRARIAN: Il Suo, per esempio, è in prestito.
  LIBRARIAN: Da restituire entro... vediamo...
  LIBRARIAN: {p:400}Mai. Che fortuna.
  ```
- `IL GATTO?`
  ```text
  LIBRARIAN: Quale gatto?
  CAT: Io.
  LIBRARIAN: Non vedo nessun gatto. Vedo un oggetto non catalogato.
  CAT: Sono PROPRIO qui.
  LIBRARIAN: Essere qui non vuol dire essere schedati.
  ```
- `IL REGISTRO?`
  ```text
  LIBRARIAN: Il registro nero è il nostro libro più importante.
  LIBRARIAN: È quasi completamente vuoto.
  LIBRARIAN: È questo che lo rende importante.
  CAT: È questo che lo rende un quaderno.
  ```
- `CIAO` → `LIBRARIAN: Shhh. Arrivederci. Shhh.`

Dopo `memory_1`, il primo argomento del menu diventa: `LIBRARIAN: Ha trovato la contraddizione. / LIBRARIAN: Uscendo, può prendere in prestito il silenzio.`

**`library_shelf_names` — Gli scaffali dei nomi**
```text
: File e file di libri. Su ogni dorso c'è un nome.
: Il tuo non c'è. Hai controllato lo stesso.
CAT: Controllano tutti.
```
Di nuovo:
```text
: Un libro si chiama ERMENEGILDO. È sottilissimo.
CAT: Ermenegildo ha avuto una vita tranquilla.
```

**`library_catalogue` — Lo schedario** (mini-interazione ripetibile)
```text
: Uno schedario. Cassettini dalla A alla Z.
```
**[SCELTA]** `T` / `B` / `G` / `CHIUDI`
- **T:** `: TOMMI. Vedi: UTENTE. Vedi anche: BIA.`
- **B:** `: BIA. La scheda non c'è. Al suo posto, un biglietto: / : "Torno subito. Forse."`
- **G** (indizio, `cat_clues +1` la prima volta, flag `ex_library_catalogue_c`):
  ```text
  : GATTO. Nessuna voce.
  : Solo una scheda vuota, con una minuscola impronta in un angolo.
  CAT: Refuso.
  CAT: Tutto il cassetto è un refuso.
  ```
- **CHIUDI:** chiude.

**`library_return_slot` — La fessura delle restituzioni** (indizio, `cat_clues +1`)
```text
: Una fessura d'ottone. RESTITUIRE QUI I NOMI.
: C'è un foglietto incastrato.
: "RESTITUITO: 1 NOME. CONDIZIONI: MAI USATO."
: "MOTIVO: NON È VENUTO NESSUNO."
CAT: {p:400}...
CAT: Scartoffie tristi. Avanti.
```
Di nuovo:
```text
: Il foglietto non c'è più. Qualcuno se l'è ripreso.
CAT: Non guardare me. Io non ho tasche.
```

**`library_bookend` — Il fermalibri**
```text
: Un vecchio componente elettronico, usato come fermalibri. Ronza piano.
CAT: Qui anche i mobili sono computer.
BIA: Non buttarlo. Può servire.
CAT: A COSA?
BIA: Boh.
```
Di nuovo:
```text
: Ronza un motivetto. Un po' stonato.
CAT: Non incoraggiarlo.
```

**`library_black_ledger` — Il registro nero** (prima della soluzione; dopo, avvia L02)
```text
: Il registro nero. Chiuso da un lucchetto a forma di punto interrogativo.
CAT: Si dà delle arie. Si vede.
```
Di nuovo:
```text
: Bussi. Non risponde.
CAT: Maleducato. Un po' mi piace.
```

**Il gatto — PARLA** (biblioteca):
```text
CAT: Libri. Libri dappertutto.
CAT: Sai quanti hanno un gatto in copertina?
CAT: Nessuno. Ho controllato. Che maleducati.
```

### Mini-enigma facoltativo L-OPT — Il carrello (`library_cart`)

Il Bibliotecario si lamenta di un libro fuori posto. Non serve per il sigillo.

```text
: Un carrello di libri. L'etichetta dice: DA RIMETTERE A POSTO — NOMI.
LIBRARIAN: Uno di questi libri non c'entra niente.
LIBRARIAN: Mi tormenta da un secolo.
CAT: Hai provato a spostarlo?
LIBRARIAN: Vorrebbe dire ammettere che esiste.
```

**[SCELTA]** `COME DARE UN NOME A UNA STELLA` / `BREVE STORIA DEGLI OROLOGI` / `NOMI PER COSE PICCOLE E SCURE` / `LASCIA STARE`

- **COME DARE UN NOME A UNA STELLA:** `LIBRARIAN: Le stelle hanno un nome. Alcune ne hanno due. Resta qui.`
- **NOMI PER COSE PICCOLE E SCURE:**
  ```text
  CAT: Quello lascialo stare.
  LIBRARIAN: Il gatto ha ragione. È inquietante, ma ha ragione.
  : Lo sfogli. Tutte le pagine sono bianche. La prima ha un'orecchia d'asino.
  CAT: Di gatto, semmai. Vabbè. Rimettilo a posto.
  ```
- **BREVE STORIA DEGLI OROLOGI** (soluzione):
  ```text
  LIBRARIAN: Ma certo. Gli orologi vanno con il TEMPO.
  LIBRARIAN: Presto servirà a qualcuno.
  : Ti porge un segnalibro. Sopra c'è una piccola impronta.
  CAT: È una macchia.
  CAT: Una macchia con le dita.
  ```
  **[FLAG]** `library_bookmark=true`. Il libro sugli orologi anticipa la memoria successiva.
- **LASCIA STARE:** `LIBRARIAN: Sì. Lo lasci lì. Lo lasci lì per un altro secolo.`

**Aiuto Bia** (solo se si chiede `AIUTO` mentre il carrello non è risolto e `memory_1=true`): `BIA: Uno di quei libri è in vacanza. / BIA: Forse va dove c'è il tempo.`

### Scena L02 — Il libro senza nome

Il registro si apre. Le pagine sono vuote, tranne una frase.

```text
LEDGER: Un nome non basta a dire a chi appartieni.
LEDGER: Certe cose ricevono un nome solo dopo essere state trovate.
CAT: Che libro stupido.
CAT: ...Possiamo andare?
```

**[EVENTO]** primo sigillo acceso, `memory_1=true`; ottenuto `FRAMMENTO DI MEMORIA: NOME`. Nel ritorno al HUB compare un terminale con un'immagine di un Power Mac G5 e una pila di schede video: un dettaglio comico, non un puzzle obbligatorio.

### Scena L03 — Uscita (`library_exit`, la prima volta che si esce dopo `memory_1`)

```text
LIBRARIAN: Già ve ne andate?
LIBRARIAN: Restituite pure i nomi che non vi servono.
CAT: Lui non ha nomi di scorta.
LIBRARIAN: Peccato. A qualcuno di noi farebbe comodo.
: Il Bibliotecario guarda il gatto. Solo per un attimo.
CAT: Porta. Subito.
```

**[FLAG]** `seen_library_exit=true`.

**Easter egg G5:**
```text
SYSTEM: GPU RILEVATE: 1... 2... 3... 4...
SYSTEM: ANCORA NESSUN SEGNALE VIDEO.
CAT: Un Power Mac G5. Da dove salta fuori?
BIA: Mercatino. RAM, computer, roba di dubbia provenienza.
BIA: C'erano due Mac così. E un sacco di gente che li voleva.
BIA: Allora ruota della fortuna. Tutti contro tutti.
BIA: Uno l'ho vinto io. L'altro l'ha vinto lui.
CAT: Statisticamente non doveva succedere.
BIA: Destino. I guess.
BIA: Adesso però non dà segnale. Non lo so più.
CAT: Hai pensato a una quinta GPU?
BIA: Non provocarmi.
```

### Interludio H1 — "Would you still notice it?" (`hub_return_1`, una volta sola)

Al primo rientro nell'HUB con `memory_1=true`. Il primo simbolo sopra la porta è acceso.

```text
: Il simbolo del libro sopra la porta si illumina.
CAT: Una è fatta.
CAT: Quel libro era stupido.
CAT: "Certe cose ricevono un nome solo dopo essere state trovate."
CAT: Stupido.
CAT: {p:400}...Ehi. Ipoteticamente.
CAT: Se una cosa non avesse un nome...
CAT: Te ne accorgeresti lo stesso?
```

**[SCELTA H03]** `CERTO` / `DIPENDE` / `MI SONO ACCORTO DI TE` / `I GUESS`

- **CERTO:** `CAT: Mh. / CAT: Facile a dirsi.`
- **DIPENDE:** `CAT: Da cosa? / CAT: No. Non rispondere.`
- **MI SONO ACCORTO DI TE:** `CAT: È diverso. / CAT: Io mi faccio notare. / CAT: Andiamo avanti. Velocemente.`
- **I GUESS:** `CAT: "I guess." / CAT: È quello che dice LEI. / CAT: Siete contagiosi, voi due.`

```text
CAT: Comunque. Il terminale sta facendo qualcosa.
CAT: Vai a vedere. Sarà una scemenza.
```

**[FLAG]** `seen_hub_return_1=true`. Nessun flag per la risposta: conta il momento, non la scelta.

### Espansione v2 — scaffale dei nomi

Segue `piano-espansione.md`, "Biblioteca: lo scaffale dei nomi". Il "chi mente" (L01) resta il
primo passo ma non dà più `memory_1`: apre lo scaffale. Il registro nero si apre, e la scena L02
parte, solo con i cinque libri in ordine. Il testo vero è in `story/library.story`.

**Principio (revisione difficoltà):** leggere tutti i dialoghi non basta, bisogna **guardare**.
Ogni passo ha un indizio che esiste solo nel disegno, gli indizi di testo sono relazioni (mai
"il libro X va al posto N"), le mosse sbagliate non danno nessun riscontro parziale e gli aiuti
dicono dove guardare e come ragionare, mai la soluzione.

**Passo 1 — Chi mente** (accusa con prova). Cambia rispetto a L01:

- Il registro degli accessi ha l'ora del blackout cancellata: `09:10 — ARCHIVIO APERTO /
  09:?? — INTERRUZIONE DI CORRENTE / L'ora è una macchia d'inchiostro. / 09:15 — ARCHIVIO CHIUSO
  A CHIAVE`.
- **Indizio visivo:** sul ripiano alto del terzo scaffale c'è un orologio a palette elettrico (filo
  fino alla presa), fermo. Le palette mostrano `09:12`, ma **solo nel disegno**: esaminandolo
  (`library_clock`) si legge «Un orologio a palette, elettrico. Il filo scende fino alla presa. /
  Le palette non girano. Non ticchetta niente.» Le istruzioni (7.1–7.2) confermano che gli
  orologi vanno a corrente e, se salta, si fermano.
- L'accusa ha due scelte: il testimone (`A` / `B` / `C`, più `CHIEDI AIUTO A BIA` da 2 errori) e
  poi «Perché è impossibile?»: `ERA GIÀ CHIUSO A CHIAVE` / `MANCAVA LA CORRENTE` /
  `NON C'ERA NESSUNO` / `LA SERRATURA ERA ROTTA`. Solo **B + MANCAVA LA CORRENTE** è giusta
  (1 su 12). Qualsiasi errore, anche il testimone giusto con il motivo sbagliato, dà la stessa
  risposta: «CAT: Plausibile. Ma non dimostrato.» e un errore in più.
- Aiuto di Bia: «Boh... nel registro un orario non si legge. / Qualcosa qui dentro se lo
  ricorda, I guess.» → «Quando salta la corrente, le cose elettriche si fermano. E restano lì. /
  Guarda a che ora. Poi chiediti chi poteva sentire una porta aprirsi.»
- Dopo la risposta giusta:

```text
LIBRARIAN: Esatto. Alle 09:12 la corrente non c'era.
LIBRARIAN: Un suono si può ricordare male.
LIBRARIAN: Una contraddizione è più difficile da nascondere.
CAT: Leggerissimamente sospetto.
CAT: Allora? Il registro?
LIBRARIAN: Ho detto che potrebbe tornare. Non ho detto quando.
LIBRARIAN: Qualcuno ha riordinato lo scaffale dei nomi. In ordine ALFABETICO.
CAT: Mostri.
LIBRARIAN: Rimettete i cinque libri al loro posto. I titoli? Consumati.
LIBRARIAN: Chiedete ai testimoni. E leggete. Tutto. Shhh.
```

`library_shelf_open=true`, scaffale in ordine alfabetico, checkpoint. L'accusa sparisce dal menu.

**Passo 2 — Lo scaffale** (`library_name_shelf`, il ripiano alto dello scaffale centrale).
Prima di aprirsi dice solo «IN RIORDINO». I titoli sono **consumati**: finché lo scaffale non è
in ordine si conoscono solo colore e altezza, e sui dorsi non ci sono iniziali (con i titoli in
vista l'anagramma di NAYRU, il server di Tommi, risolverebbe tutto senza indizi).

| Id | Titolo (si legge solo alla fine) | Dorso |
|---|---|---|
| 1 | `NIENTE DA DICHIARARE` | blu, basso e sottilissimo |
| 2 | `ALMANACCO DEI RITARDI` | rosso, alto, macchia di caffè |
| 3 | `YOGA PER GATTI INESISTENTI` | nero, alto, graffiato |
| 4 | `RESTITUIRE ENTRO MAI` | verde, basso |
| 5 | `UNA VITA TRANQUILLA` | giallo, alto |

- Menu: `SCAMBIA DUE LIBRI` / `LEGGI I DORSI` / `CHIUDI`. Si sceglie un posto (1–5 da sinistra, in
  un menu che scorre: `1 (A SINISTRA)`, `2`, `3`, `4`, `5 (A DESTRA)`, `LASCIA STARE`),
  il libro si sfila («Sfili il libro rosso. Con quale lo scambi?») e **lascia il posto vuoto**;
  poi un secondo posto, e i due si scambiano («Lo scambi con il libro nero.»). Lo stesso posto
  due volte: «Lo rimetti dov'era.» `LEGGI I DORSI` li descrive da sinistra («Dorso rosso, alto. Il
  titolo è sotto una macchia di caffè.»).
- Partenza: ordine alfabetico dei titoli, `A N R U Y` (id `2 1 4 5 3`). Ogni scambio salva un
  checkpoint. Uno scambio non dice mai se ci si è avvicinati: solo le due righe «Sfili…» /
  «Lo scambi…», e il controllo scatta solo con tutti e cinque i libri giusti.
- **Indizio visivo — le sagome:** il fondo dello scaffale è scolorito dagli anni, tranne dove sono
  stati i libri: lì il legno è rimasto scuro, con l'altezza del libro originale (alto o basso). La
  sagoma si vede sopra un libro più basso e, intera, nel posto del libro sfilato. Alla partenza
  spunta sopra il blu e il verde (posti 2 e 3). Nessun testo la descrive; il biglietto sotto il
  fermalibri la indica soltanto: «I libri se ne vanno. Il legno se li ricorda.»
- **Indizi di testo** (compaiono a scaffale aperto e restano alle letture successive):
  - **ISTRUZIONI_BIBLIOTECA.txt** (`library_instructions`, il leggio a sinistra): 41 pagine,
    `LEGGI TUTTO` / `SALTA ALLA FINE` / `LASCIA STARE`. A metà, la 6.2: «Il dorso nero sta fra il
    blu e il verde. Non per forza accanto.» (e la 6.3: «Come ogni gatto, del resto: si mette
    sempre in mezzo.»). Chi salta legge solo la fine: «Gabri l'avrebbe letto. / Tutto. Con
    l'evidenziatore.» (il file che al GDG AI Hack leggeva solo Gabri).
  - Fessura dei resi, ricevuta nuova: «RESO: un libro verde. Non rimetterlo accanto al rosso. /
    Rosso e verde vicini sembrano Natale. Qui il Natale è vietato.» (CAT: «Qualcuno ci tiene,
    alle luci di Natale. Non faccio nomi.»)
  - Testimone A, il Custode: «Lo scaffale dei nomi l'ho spolverato io, per anni. / Il nero e il
    giallo non stavano mai vicini. Due colpi di piumino diversi.»
  - Testimone C, il Bibliotecario: «Lo scaffale l'ho riordinato io. In ordine alfabetico. Non me
    ne pento. / Prima il blu stava a sinistra del rosso. Disordine puro.»
  - Testimone B, l'Orologiaia, screditata dal passo 1, non dà indizi: «Sui libri non dico niente.
    Sugli orari ho già dato.»
- **Soluzione unica:** blu · rosso · nero · verde · giallo, cioè **N A Y R U**. Le sagome dicono
  basso-alto-alto-basso-alto: blu e verde (bassi) nei posti 1 e 4, gli altri nei 2, 3, 5. Il
  nero sta fra blu e verde, quindi al 2 o al 3. Nero e giallo non vicini: il giallo va al 5. Rosso e
  verde non vicini: se il nero fosse al 2 il rosso sarebbe al 3, il verde al 1 e il blu al 4,
  contro il Bibliotecario (blu a sinistra del rosso); quindi nero 3, rosso 2, verde 4, blu 1.
  Verificato a forza bruta su tutte le 120 file: una sola soluzione; senza le sagome restano 8
  file, senza un qualsiasi indizio di testo da 2 a 3 (test
  `test_shelf_clues_have_exactly_one_solution_and_none_is_redundant`).
- **Aiuto di Bia** dal suo menu (`AIUTO`), persistente con `heard_shelf_hint`. Primo livello, dove
  guardare: «Boh... il file sul leggio l'hai letto? Tutto tutto? / Io all'hackathon no. Gabri sì.
  Kind of per questo siamo andati fuori traccia. / E quando sfili un libro, guarda dietro. Il
  legno, dico.» Secondo livello, il metodo: «Dove un libro è stato per anni, il legno è rimasto
  più scuro. Alto o basso. / Prima metti alti e bassi dove c'erano. Restano poche file. / Le frasi
  dei testimoni e dei fogli scartano le altre. Una alla volta, ig.» Nessun colore, titolo o
  posto.
- **Successo:**
  ```text
  : L'ultimo libro scivola al suo posto. Clic.
  : La polvere cade dai dorsi. I titoli si leggono di nuovo.
  : NIENTE DA DICHIARARE. ALMANACCO DEI RITARDI. YOGA PER GATTI INESISTENTI.
  : RESTITUIRE ENTRO MAI. UNA VITA TRANQUILLA.
  : Le iniziali, da sinistra: N, A, Y, R, U.
  CAT: NAYRU. Come il tuo server.
  CAT: Hai messo in ordine una biblioteca per scrivere il nome di un computer. Tipico.
  LIBRARIAN: Ordine ripristinato. Shhh.
  : Il registro nero si apre. Le pagine sono vuote, tranne una frase.
  ```
  Poi le due frasi del registro (L02), `memory_1`, «FRAMMENTO DI MEMORIA: NOME», checkpoint. Da
  qui le iniziali sono disegnate sui dorsi, e lo scaffale dice solo: «Il tuo server, in
  biblioteca. Ever so slightly inquietante.»
  Se Bia c'è: «Ormai è tutto in ordine. Kind of.» / «Tu vai pure, finisco la
  pagina e ti raggiungo.» Non lo segue subito: resta sul tappeto (`special bia_follow_later`,
  flag salvato `bia_catching_up`, anche ricaricando è ancora lì). Quando Tommi esce, nell'HUB lei
  compare un attimo dopo dalla porta della Biblioteca, lo raggiunge girando attorno ai mobili e
  da lì lo segue come sempre.

**Stato nuovo:** flag `library_shelf_open`, `heard_shelf_hint`; contatori `shelf_1`…`shelf_5` (il
libro a ogni posto, 1–5 = N, A, Y, R, U), `shelf_hand` (il posto sfilato, la stanza lo disegna
vuoto) e quelli di lavoro `shelf_dest`, `shelf_tmp`, `shelf_tmp2`. Interagibile nuovo
`library_clock` (terzo scaffale, ripiano alto). I salvataggi vecchi con `memory_1` aprono lo
scaffale già in ordine.

---

## 5. MEMORY II — THE CLOCK THAT FORGOT

**Funzione narrativa:** memoria emotiva e surreale, centrata su Zurigo e sui bigliettini di gattini conservati. Non racconta la cronaca esatta di un hackathon: la usa come eco visiva.

**Ambiente:** piccola stazione con pioggia, tre orologi, cartelli `MILANO / ZÜRICH / MILANO`, un tavolino con un disegno piegato. I tre cartelli richiamano gli hackathon Google Milano, Zurigo e Fastweb Milano; non sono tre livelli separati.

**Disposizione (v1.2, una schermata):** banchina orizzontale con il binario in alto; tre orologi appesi sopra la banchina, ognuno sotto il suo cartello; il Clockkeeper al centro; panchina bagnata e pozzanghera a ovest; tavolino col disegno al centro-sud; terminale meteo, biglietteria e distributore automatico a est; cassetta degli oggetti smarriti accanto all'ingresso; banco del mercatino in basso a destra, con Bia fuori dal banco. Sotto l'orologio di destra, una seconda pozzanghera con il riflesso capovolto di un orologio (indizio di C02, v2); sul terzo palo della pensilina, l'orario degli arrivi col tempo segnato a matita (indizio delle schede). Pali, poster, orario e orologi formano la fila di fondo della banchina: dietro non si cammina, e il banco del mercatino si raggiunge solo da davanti e di lato (la tenda è solida).

### Scena C00 — Arrivo (`station_arrival`, una volta sola)

```text
: Pioggia. Una piccola stazione. Tre orologi. Nessuno che aspetta.
: La pioggia cade di traverso, come se fosse in ritardo.
CLOCKKEEPER: Arrivederci!
CLOCKKEEPER: Oh. No. Scusa. Buongiorno.
CLOCKKEEPER: Io comincio sempre dalla fine.
CAT: Questo non spiega niente.
CLOCKKEEPER: Lo spiegherà.
```

**[FLAG]** `seen_station_arrival=true`. Prosegue con C01.

### Scena C01 — La pioggia

```text
CLOCKKEEPER: L'orologio si è fermato quando è cambiato il tempo.
CAT: Il meteo non è un problema da orologi.
CLOCKKEEPER: Qui sì.
BIA: Ah, no. Ha parlato troppo poco di IdP.
CAT: Di COSA?
BIA: Autenticazione.
CAT: Ma certo.
BIA: lmao.
```

**Interazione terminale meteo:**
```text
SYSTEM: PROTOCOLLO PIOGGIA ATTIVO.
SYSTEM: QUOTA DI DISCUSSIONI SULL'IDP: NON RAGGIUNTA.
CAT: Questa macchina sta malissimo.
```

ID: `station_weather_terminal`. Di nuovo:
```text
SYSTEM: SUGGERIMENTO: DIRE "OAUTH" TRE VOLTE.
CAT: No.
CAT: L'ultima volta che qualcuno l'ha fatto, è venuta la grandine.
```

### Esplorazione della stazione (v1.2, facoltativa)

**Bia accanto al banco — primo incontro** (`bia_met_station`):
```text
CAT: Hai aperto un banco al mercatino?
BIA: Sto solo guardando.
CAT: Con i computer rotti.
BIA: Mi trovo bene.
CAT: Li ripari?
BIA: No. Faccio assistenza morale.
```

**`[MENU bia_station]`**
- `AIUTO` → il suggerimento di C02. Dopo `memory_2`: l'aiuto della biglietteria (C-OPT) se non è ancora risolta, altrimenti `BIA: Hai già fatto. Il disegno è tuo.`
- `I MAC VECCHI?`
  ```text
  CAT: Funzionano?
  BIA: Kind of.
  CAT: Si ACCENDONO?
  BIA: Non chiedere.
  CAT: Quindi è un no.
  BIA: È un "non chiedere".
  ```
- `BACINO?` [`memory_2=true` e `kiss_2=false`] → il bacino opzionale 2 (sotto).
- `CIAO`
  ```text
  BIA: Mi piace la pioggia qui.
  BIA: È finta, quindi non bagna.
  ```

**`[MENU clockkeeper]`** (parlando di nuovo col Clockkeeper dopo C01)
- `GLI OROLOGI?`
  ```text
  CLOCKKEEPER: Tre orologi. Uno ricorda, uno dimentica, uno tira a indovinare.
  CLOCKKEEPER: Li carico nell'ordine sbagliato.
  CLOCKKEEPER: Così restano umili.
  ```
- `LA PIOGGIA?`
  ```text
  CLOCKKEEPER: Ha cominciato a piovere dopo che aveva smesso.
  CAT: La pioggia non funziona così.
  CLOCKKEEPER: Non ancora.
  ```
- `LA BIBLIOTECA?`
  ```text
  CLOCKKEEPER: Una biblioteca? Una volta lì ho sentito una porta.
  CLOCKKEEPER: Alle 09:12. O la sentirò.
  CAT: Ah. Quindi la testimonianza sbagliata è TUA.
  CLOCKKEEPER: Preferisco dire "in anticipo".
  ```
- `CIAO` → `CLOCKKEEPER: Buongiorno! / CLOCKKEEPER: ...Hai capito cosa intendo.`

Dopo `memory_2`, il primo argomento diventa: `CLOCKKEEPER: Grazie per domani. / CLOCKKEEPER: Cioè, per ieri. / CLOCKKEEPER: Cioè, grazie.`

**`station_clock_left` — L'orologio di sinistra (MILANO)**
```text
: Questo orologio va all'indietro. Con educazione.
CAT: Esibizionista.
```

**`station_clock_middle` — L'orologio di mezzo (ZÜRICH)**
```text
: Questo orologio è fermo alle 17:11.
: Giorno e mese, se strizzi gli occhi.
CAT: Strizzare gli occhi è barare.
```
Dopo `memory_2`: `: Ha ripreso a ticchettare. Sembra sollevato. / : Le lancette ricordano ancora le 17:11.`

**`station_clock_right` — L'orologio di destra (MILANO)**
```text
: Questo orologio segna un'ora diversa ogni volta che lo guardi.
: Adesso segna PRESTO.
CAT: Non è un numero.
```
Di nuovo:
```text
: Adesso segna QUASI.
CAT: Smettila di guardarlo. Lo stai incoraggiando.
```

**`station_signs` — I cartelli**
```text
: MILANO. ZÜRICH. MILANO.
: I cartelli non dicono quale viene prima. Sono molto discreti.
CAT: Qui anche i cartelli hanno dei segreti.
```
Di nuovo:
```text
: In un angolo del cartello ZÜRICH, qualcuno ha disegnato un gattino.
CAT: Vandalismo.
CAT: {p:400}...Bel vandalismo.
```

**`station_bench` — La panchina bagnata**
```text
: Una panchina bagnata.
CAT: No.
CAT: Lì non mi siedo. Ho dei principi. E il pelo.
```
Di nuovo:
```text
: Ti siedi un attimo. Da qui la pioggia suona meglio.
CAT: ...Va bene. Un secondo.
```
**[EVENTO]** il gatto si siede accanto a Tommi, poi si rialza di scatto.
```text
CAT: Non è successo niente.
```

**`station_puddle` — La pozzanghera** (indizio, `cat_clues +1`)
```text
: Una pozzanghera. Dentro: tu, la stazione, la pioggia.
: Il gatto non c'è.
CAT: Luce sbagliata.
CAT: Le pozzanghere mi odiano.
```
Di nuovo:
```text
: Per un attimo, nell'acqua compare qualcosa di piccolo e scuro.
: Poi sparisce.
CAT: Visto? La luce.
```

**`station_lost_property` — Oggetti smarriti** (indizio, `cat_clues +1`)
```text
: OGGETTI SMARRITI. Un ombrello. Un guanto.
: Un piccolo collare con una medaglietta senza nome.
CAT: Non è mio.
CAT: Io non indosso le cose. Sono le cose che indossano me.
```
Di nuovo:
```text
: La medaglietta è ancora vuota. Sembra che stia aspettando.
CAT: Le medagliette non aspettano.
CAT: {p:400}...Rimettila a posto. Piano.
```

**`station_vending` — Il distributore**
```text
: Un distributore. Funziona un solo tasto: SNACK MISTERIOSO.
: Ci pensa su. Poi ti dà una goccia di pioggia, incartata da regalo.
CAT: Generoso.
```
Di nuovo: `: ESAURITO. / CAT: Le gocce. Mentre piove. / CAT: Colpa dell'inflazione.`
> Personalizzabile: l'etichetta del tasto può diventare lo snack preferito di Tommi (`TBD-02`, §15). Senza conferma resta `SNACK MISTERIOSO`.

**`station_table` — Il tavolino** (prima di C03; dopo il disegno, il tavolino è vuoto)
```text
: Un tavolino. Sopra, un foglio piegato, incollato dalla pioggia.
: Non si stacca. Non ancora.
CAT: Carta. Non mi interessa.
: Il gatto lo guarda lo stesso.
```
Di nuovo:
```text
CAT: Ho detto che non mi interessa.
CAT: Sto solo qui vicino. Normalmente.
```

**`station_shop_window` — La bancarella del mercatino:** esaminandola parte l'easter egg del mercatino (in fondo a questo capitolo).

**Il gatto — PARLA** (stazione):
```text
CAT: Odio la pioggia.
CAT: Sono digitale. Non può nemmeno toccarmi.
CAT: La odio lo stesso. Per principio.
```

### Mini-enigma facoltativo C-OPT — La biglietteria (`station_ticket_machine`)

Non serve per il sigillo. L'orario giusto si legge sull'orologio di mezzo (`station_clock_middle`), anche dopo che è ripartito: la macchina ricorda l'ora in cui si era fermato.

```text
SYSTEM: BIGLIETTERIA.
SYSTEM: DESTINAZIONE: CASA.
SYSTEM: PER CONTINUARE, INSERIRE L'ORA IN CUI IL TEMPO SI È FERMATO.
```

**[SCELTA]** `09:12` / `17:11` / `25:00` / `ANNULLA`

- **09:12:** `SYSTEM: QUELLO ERA UN ALTRO DISASTRO. / CAT: Edificio sbagliato.`
- **25:00:**
  ```text
  SYSTEM: ORA NON VALIDA.
  CAT: Venticinque non è un'ora.
  CAT: È un'età.
  BIA: Un'età bellissima.
  ```
- **17:11** (soluzione):
  ```text
  SYSTEM: STAMPA IN CORSO...
  : Un piccolo biglietto. VALIDO PER UNA PERSONA. DA: QUI. A: CASA.
  : PASSEGGERO: __________
  CAT: Non c'è nessun nome.
  CAT: I biglietti senza nome non valgono. Ovviamente.
  CAT: {p:400}...Tienilo lo stesso.
  ```
  **[FLAG]** `station_ticket=true`. Ripagato nella scena del nome (§9).
- **ANNULLA:** `SYSTEM: BUONA GIORNATA. / SYSTEM: O ERA IERI?`

**Aiuto Bia:** `BIA: Guarda gli orologi. / BIA: Quello che si è fermato.`

### Scena C02 — Tre eventi, un ordine

Tre schede rappresentano ricordi di hackathon. Non si chiede a Tommi di ricordare l'ordine cronologico reale, che non è stato ancora stabilito: il puzzle usa indizi interni autonomi.

**Schede:**
- `A — FASTWEB HACK`: una scheda con scritto `PRIMA DEL DISEGNO DEL GATTO`.
- `B — IL DISEGNO DEL GATTO`: un bigliettino con un gatto, annotato `DOPO FASTWEB, PRIMA DELLA PIOGGIA`.
- `C — LA PIOGGIA`: una nuvola, annotata `DOPO IL DISEGNO DEL GATTO`.

**Enigma C-PUZZLE:** disporre i tre simboli nell'ordine `FASTWEB → DISEGNO DEL GATTO → PIOGGIA`. È una sequenza interna al mondo, non una dichiarazione sull'ordine effettivo degli eventi vissuti. Meccanica: selezione dei tre simboli nell'ordine corretto; reset automatico se errato.

**Errore:** `CLOCKKEEPER: Il tempo non è d'accordo. / CAT: Parti dall'indizio di mezzo.`

**Suggerimento Bia:**
```text
BIA: Forse il disegno sta in mezzo.
BIA: Non lo so. Kind of.
```

**Successo:** il temporale si attenua, un orologio riparte. Sul tavolo compare un vero piccolo disegno di gatto, che in produzione potrà essere sostituito dalla pixel art di uno dei bigliettini reali di Zurigo.

### Scena C03 — The Little Drawing

**Ricordo reale:** Bia disegnò prima un gatto triste su un post-it rosa, poi disse «no dai, perché triste?» e ne fece un altro felice, sempre su un post-it rosa. Disegnò anche Kuromi: non le piaceva come era venuta e voleva lasciarla lì, ma Tommi tornò indietro a prenderla.

**Immagini del gioco:** `assets/images/pink_cat_notes.png` (224×112) e `assets/images/pink_kuromi_note.png` (128×128), entrambe a 16 colori. Sono interpretazioni immaginate con imagegen su richiesta di Bia. Originali e prompt in `art_src/postits/`. Il dettaglio opzionale del cuore rimane nel testo; le immagini mostrano i foglietti dal davanti.

**Ritorno facoltativo — Kuromi:** dopo il sigillo e la prima uscita dalla Stazione (`seen_station_exit`), tornando e interagendo con `station_table` si trova il foglietto di Kuromi. `PRENDILA` imposta `kuromi_kept` e salva subito; `LASCIALA QUI` consente di ripassare. Dopo la raccolta il tavolino è vuoto. Il finale ricorda il ritorno solo con `kuromi_kept`. I due gattini sui post-it rosa vengono ricordati comunque.

```text
SYSTEM: OGGETTO TROVATO: DUE GATTINI SU POST-IT ROSA.
CAT: Oh.
CAT: ...Ne hai tenuto uno?
CAT: Qualcuno l'ha disegnato per te.
CAT: È solo un pezzo di carta.
CAT: Gli umani tengono cose strane.

BIA: Il primo gatto l'avevo fatto triste.
BIA: Poi ho detto: no dai, perché triste?
BIA: E te ne ho fatto un altro felice.
CAT: Quindi c'è stata una revisione.
BIA: Sì. Su post-it rosa.
CAT: Un formato professionale.
BIA: Poi avevo fatto anche Kuromi.
BIA: Boh, quella non la voglio. È brutta. L'ho lasciata lì.
CAT: "Lì" non è un posto.
CAT: Perché fate gli strani tutti e due per un foglio?
```

**[SCELTA C01]** `TIENILO` / `GUARDA MEGLIO`

- **TIENILO:** l'oggetto entra nell'inventario.
- **GUARDA MEGLIO:** si vede un piccolo cuore sul retro; poi l'oggetto entra comunque nell'inventario.

**[FLAG]** `cat_drawing=true` sempre; `saw_heart=true` solo nel secondo caso.

**Bacino opzionale 2:**
```text
BIA: Hai fatto tutto questo per un disegnino.
BIA: Vieni qua. Bacino?
[SÌ / NON ORA]
BIA: Mwah. Bravo, scemo.
```

**[EVENTO]** `memory_2=true`; secondo sigillo acceso, `FRAMMENTO DI MEMORIA: TEMPO`. Pioggia cessata. Il gatto guarda il disegno un secondo più del necessario.

**Easter egg mercatino:** sul banco `VECCHIA RAM / SSD / CAVO MISTERIOSO / DUE MAC VECCHISSIMI`. Interazione:
```text
CAT: Voi due collezionate computer rotti?
BIA: Decidi tu.
CAT: Non è così che funzionano le domande.
```

### Scena C04 — Uscita (`station_exit`, la prima volta che si esce dopo `memory_2`)

**[EVENTO]** la pioggia è cessata. Un treno vuoto entra in stazione e apre le porte: è l'uscita verso l'HUB.

```text
CLOCKKEEPER: Arrivederci!
CLOCKKEEPER: Oh. Stavolta è giusto, in effetti.
CLOCKKEEPER: Finalmente.
CAT: Non sentire troppo la nostra mancanza.
CLOCKKEEPER: L'ho già sentita. Domani.
```

**[FLAG]** `seen_station_exit=true`.

### Interludio H2 — "For science" (`hub_return_2`, una volta sola)

Al primo rientro nell'HUB con `memory_2=true`. Due simboli accesi.

```text
: Il simbolo dell'orologio si accende accanto a quello del libro.
CAT: Due.
CAT: {p:400}...
CAT: Posso rivedere il disegno?
CAT: Per la scienza.
```

**[SCELTA H04]** `MOSTRALO` / `DOPO`

- **MOSTRALO:**
  ```text
  [EVENTO] show image pink_cat_notes (i due gattini sui post-it rosa)
  CAT: {p:400}...
  CAT: Le orecchie sono sbagliate.
  CAT: {p:400}...Mi piacciono le orecchie.
  [EVENTO] hide image
  ```
  **[FLAG]** `showed_drawing=true`.
- **DOPO:** `CAT: Va bene. / CAT: Ci penserò e basta. Normalmente. / CAT: Come un gatto normale.`

```text
BIA: Lo guarda sempre così.
CAT: NON è vero.
BIA: Kind of.
CAT: L'ho detto prima io. Nel prologo.
BIA: Forse.
```

**[FLAG]** `seen_hub_return_2=true`.

### Espansione v2 — gli orologi

Sostituisce C02 come enigma obbligatorio (`piano-espansione.md`, "Stazione: gli orologi"). Due passi
in fila; `memory_2` e la scena C03 arrivano solo dopo il secondo. Il testo vero è in
`story/station.story`; qui le regole e le soluzioni.

**Passo 1 — Quattro schede, quattro treni** (`station_cards`, dal menu del Clockkeeper).
Il Clockkeeper le ha trovate una per treno e chiede l'ordine d'arrivo. Non è la cronologia vera
dei ricordi: conta quello che c'è scritto sul retro, più una regola che sta nella stanza.
All'apertura dice «Quello che non c'è scritto, la stazione se lo ricorda. Io no.»: c'è qualcosa
da cercare in giro, senza dire cosa.

| Scheda | Davanti | Sul retro |
|---|---|---|
| `FASTWEB HACK` | Milano. Stropicciata, angoli piegati e ripiegati: chi la teneva era agitata (Bia, all'hackathon Fastweb). | ARRIVATO DOPO STUDYQUEST. |
| `STUDYQUEST` | Un'app per studiare, un po' gioco. Non ha vinto. | TRA ME E IL DISEGNO DEL GATTO, ALMENO UNA SCHEDA. |
| `IL DISEGNO DEL GATTO` | Un post-it rosa, piegato. | TRA ME E LA PIOGGIA, ALMENO UNA SCHEDA. |
| `LA PIOGGIA` | Una nuvola a matita. È arrivata fradicia. | Lavato via: «L'acqua se l'è preso tutto.» |

**L'orario (`station_timetable`, sul terzo palo, tra ZÜRICH e il secondo MILANO).** Quattro righe,
quattro treni; accanto a ogni riga, a matita, il tempo che faceva all'arrivo: «Sole. Pioggia.
Pioggia. Sole.» Sulla carta sono disegnati anche i simboli (sole arancione, nuvola con la goccia).
La scheda della pioggia è arrivata fradicia, quindi con un treno sotto la pioggia: seconda o
terza. È la regola che prima stava sul suo retro, spostata nella stanza.

- Menu: `METTILE IN FILA` / `RILEGGI` / `CHIEDI AIUTO A BIA` (da 2 errori) / `LASCIA STARE`.
  Si scelgono la prima, la seconda e la terza; l'ultima va in fondo da sola. Le schede già messe
  spariscono dal menu. Il controllo avviene solo a fila finita, così un errore non dice quale
  scheda era sbagliata. Ogni fila sbagliata incrementa `clock_errors`.
- **Soluzione unica:** `STUDYQUEST → LA PIOGGIA → FASTWEB HACK → IL DISEGNO DEL GATTO`. La pioggia è
  seconda o terza (orario); se fosse terza il disegno andrebbe primo, StudyQuest ultima e Fastweb
  non avrebbe posto dopo StudyQuest. I test provano tutte le 24 file e ne trovano una sola; senza
  l'orario i tre retri ne lasciano due (anche `PIOGGIA, STUDYQUEST, FASTWEB, DISEGNO`), e togliendo
  qualsiasi altra regola ne restano almeno due: nessuna è superflua. L'ordine "naturale" (Fastweb,
  StudyQuest, disegno, pioggia) non passa.
- **Aiuto di Bia** (come prima: secondo livello nella stessa conversazione o da 4 errori). Il primo
  dice dove guardare, il secondo il metodo; nessuno dei due nomina un posto nella fila:
  «Boh. Il retro della pioggia non si legge più. / Però è arrivata fradicia. Io cercherei in giro
  quando pioveva, I guess.» → «L'orario lascia pochi posti alla pioggia. Mettila in uno, poi segui
  gli altri retri. / Se un retro non torna, la pioggia andava nell'altro posto, ig.»
- **Successo:** `station_cards_done=true`, checkpoint, e il Clockkeeper spiega gli orologi.

**Passo 2 — Gli orologi** (`station_clock_left/middle/right`, girabili solo con `station_cards_done`).
Ogni orologio sbaglia sempre dello stesso tanto: va messo sull'ora che *lui* crede giusta alle
17:11. Le regole del Clockkeeper non contengono numeri:

```text
CLOCKKEEPER: Uno ricorda, uno dimentica, uno tira a indovinare. Ognuno ha la sua opinione.
CLOCKKEEPER: Quello che ricorda si è fermato nel momento giusto. Ha ragione lui.
CLOCKKEEPER: Gli altri due si fanno i dispetti: quanto uno corre, tanto l'altro resta indietro.
CLOCKKEEPER: Di quanto, non lo so. Quando si è fermato tutto, io guardavo per terra.
CLOCKKEEPER: Mettili sull'ora che ognuno crede giusta. Poi dimmelo e li carico insieme.
CAT: Quindi la regola è non fidarsi di nessuno. Finalmente una regola sensata.
```

Chi è chi lo dicono gli orologi quando li guardi: quello di mezzo (ZÜRICH, col diamante) «si è
fermato alle 17:11. Se lo ricorda benissimo»; quello di sinistra «è indietro»; quello di destra
«non sa che ore sono».

**L'indizio da guardare (nessuna battuta lo dice).** Sotto l'orologio di destra c'è una
pozzanghera (acqua calpestabile, non un oggetto) che non lo riflette com'è adesso: ricorda l'ora che segnava quando il tempo si è
fermato. Il riflesso è capovolto sopra-sotto, come in un'acqua vera: il gancio sta sotto il
quadrante, il 12 è in basso e la lancetta lunga punta in basso a destra invece che in alto. Il
riflesso è spento e increspato (righe del quadrante leggermente sfalsate, che ondeggiano finché
piove), ma la lancetta corta resta più grossa della lunga: alle otto e undici stanno quasi in fila. Letto così com'è
sembra «le dieci e venti»; raddrizzato è **le otto e undici**. Il riflesso è disegnato in
`station_effects.cpp` (`kPuddleHour`) e non segue le lancette: quando l'orologio vero arriva
sulle otto, i due finalmente si somigliano.

Soluzione, sul quadrante da 12 ore:
- mezzo: ricorda, ha ragione → resta sulle **cinque** (17:11);
- destra: il riflesso raddrizzato → **le otto** (20:11, avanti di tre);
- sinistra: il dispetto opposto intorno al mezzo → **le due** (14:11, indietro di tre).

Unicità (provate tutte le 1728 posizioni, anche nei test): le tre regole insieme
lasciano una sola configurazione; togliendone una qualsiasi (mezzo giusto, riflesso, dispetti)
ne restano 12. Le letture sbagliate tipiche non passano: riflesso letto senza raddrizzarlo
(sinistra le dodici, destra le dieci), riflesso girato sinistra-destra (le otto e le due
scambiate), tutti sulle cinque perché Zurigo ha la stessa ora di Milano, la soluzione vecchia.

- Ogni orologio: `AVANTI` / `INDIETRO` (un'ora per volta) / `LASCIA`. I minuti restano sempre
  sugli 11; dopo ogni scatto una riga dice l'ora in parole («Le lancette segnano le nove e
  undici.»), mai se è giusta. `LASCIA` salva un checkpoint: si può chiudere e riprendere a metà.
- Partenza: sinistra le nove, mezzo le cinque, destra le quattro. Servono 5 scatti avanti a
  sinistra e 4 a destra, 9 in tutto; il mezzo si lascia stare (o si rimette dov'era).
- Lo stato sta nei contatori `clock_left/middle/right` (scatti in avanti dalla partenza, 0–11),
  che la stanza disegna.
- **Controllo solo a configurazione intera:** girare le lancette non controlla niente. Si
  controlla dal Clockkeeper, che dopo le schede ha `CARICA GLI OROLOGI` come prima voce del
  menu (al posto di `ORDINA LE SCHEDE`). Se è sbagliata, `clock_errors +1` e sempre le stesse
  parole, qualunque orologio sia sbagliato; le lancette restano dove sono:
  ```text
  CLOCKKEEPER: Tutti e tre insieme. Tre chiavette, tre giri.
  : Tre scatti, uno per orologio.
  : Le lancette tremano un secondo. Poi restano dove sono.
  CLOCKKEEPER: Il tempo non è d'accordo.
  CAT: Almeno uno mente. Non chiedermi quale: non lo so davvero.
  ```
  Provare tutto a caso vuol dire fino a 144 viaggi tra orologi e Clockkeeper: conviene pensare.
- **Aiuto di Bia** dal suo menu (`AIUTO`), persistente con `heard_clock_hint` come in biblioteca.
  Primo livello, dove guardare: «Boh. Il Clockkeeper ha detto che guardava per terra. / Io
  guarderei per terra anch'io. Sotto gli orologi, I guess.» Secondo livello, il metodo: «Nell'acqua
  l'orologio sta a testa in giù. Raddrizzalo nella testa, poi fidati. / Poi quelli di MILANO:
  quanto uno corre, l'altro resta indietro. ZÜRICH sta in mezzo. / Quando ti torna tutto, li fai
  caricare. Kind of.» Mai un'ora né un numero di scatti (verificato nei test).
- **Successo:** le lancette scattano insieme, la pioggia si attenua (`station_calm`) e l'orologio di
  mezzo riparte. Poi:
  ```text
  CLOCKKEEPER: Le due e undici. Le cinque e undici. Le otto e undici.
  CLOCKKEEPER: Tre opinioni, un'ora sola. Che bello.
  BIA: Il tempo è un'opinione soggettiva.
  CAT: Detto da due che arrivano sempre in ritardo.
  BIA: Appunto. Soggettiva.
  ```
  Segue C03 (il disegnino) invariata, con `memory_2` alla fine.

**Allusione a Dialga:** l'orologio di mezzo ha un piccolo diamante blu sotto il 12 (disegno
originale, tre righe di pixel). Alla seconda lettura: «Un orologio con la gemma. Si crede il
padrone del tempo.» / «Tipo un Pokémon leggendario. Boh.»

**Biglietteria (C-OPT):** invariata, risponde sempre 17:11. Dopo il sigillo l'orologio di destra
dice «ADESSO».

**Stato nuovo:** flag `station_cards_done`, `heard_clock_hint`, `ex_station_clock_middle`; flag di
lavoro `tmp_card_fastweb/quest/drawing/rain`, `tmp_cards_slip`; contatori `clock_left`,
`clock_middle`, `clock_right` e quello di lavoro `station_card_slot`. `clock_errors` conta sia le
file sbagliate sia le cariche sbagliate: l'aiuto delle schede, che lo legge, a quel punto non
serve più.

---

## 5bis. L'AULA — LA LEZIONE CHE NON ERA LA NOSTRA (sigillo VICINO)

**Ricordo reale (`docs/ricordi.md`):** aula 21.0.1, lezione di *Electric systems for transportation*, non la loro; penultima fila, a destra del corridoio guardando la cattedra; Tommi non dormiva da più di ventiquattr'ore. Il gioco non nomina mai il bacio: lo lascia capire.

**Disposizione:** cattedra e proiettore davanti; quattro file, tre postazioni per lato del corridoio. Sulla parete di fondo, da sinistra: finestra sul tramonto, lavagna, proiettore, poster di PoliNetwork leggibile ("ENTRA NEL TEAM IT DI POLINETWORK / LINK IN BIO!" con un piccolo QR), orologio. Ai lati della stanza c'è solo buio: niente è disegnato fuori dalle pareti. Il gatto sta sotto l'orologio.

**Arrivo (`aula_arrival`):** se Bia lo segue, chiude con «Ti aspetto lì.» e va al suo posto: penultima fila, davanti al banco centrale a destra del corridoio.

**Il posto (`aula_memory`, dopo il percorso completo, accanto al banco 3R):**

```text
: Ti fermi accanto al banco della terza fila, a destra del corridoio.
(Bia lo raggiunge)
: Bia ti prende la mano. Per un po' guarda solo il banco.
BIA: Sì. Era qui.
BIA: Non era nemmeno la nostra lezione.
BIA: Del prof non ho sentito una parola. I guess non stavo ascoltando lui.
: Restate in piedi accanto al banco. Il monitor ne illumina il bordo.
(sfx kiss, cuore sopra Bia)
BIA: Mwah.
: Il gatto fissa il proiettore con molta attenzione.
CAT: Non ho visto niente.
: Hai trovato un FRAMMENTO DI MEMORIA: VICINO.
```

Tutti in piedi, nessuno seduto. Alla fine `call bia_rejoin`: se nell'HUB si erano già incontrati, Bia torna a seguirlo. Ripassando dal banco: «Il banco della terza fila, a destra guardando la cattedra. Il monitor è ancora acceso.»

---

## 6. MEMORY III — THE OBSERVER

**Funzione narrativa:** l'enigma deduttivo finale rivela che il sistema sta omettendo il soggetto della verifica. Atmosfera più inquietante, senza jumpscare.

**Ambiente:** stanza nera con monitor e un grande occhio stilizzato. La musica si interrompe a tratti. I monitor ripetono le frasi già viste, ma con una parola censurata.

**Disposizione (v1.2, una schermata):** il grande occhio sulla parete nord; sotto, i tre monitor della contraddizione; ai lati, file di monitor piccoli con le frasi censurate; un fascio di cavi a ovest; al centro una sedia girevole da ufficio, con Bia sopra; un terminale del registro a est, spento finché l'enigma non è risolto.

### Interludio H3 — La terza soglia (`observer_threshold`, una volta sola)

Nell'HUB, avvicinandosi al terzo accesso con `memory_2=true`.

```text
: Dal terzo passaggio arriva uno spiffero freddo.
CAT: Questo potremmo anche saltarlo.
```

**[SCELTA H05]** `PERCHÉ?` / `ANDIAMO` / `I GUESS`

- **PERCHÉ?:** `CAT: Per niente. / CAT: Lì dentro ci sono un sacco di occhi. / CAT: Non mi piace essere guardato. / CAT: {p:400}...Troppo da vicino.`
- **ANDIAMO:** `CAT: Giusto. Ovviamente. / CAT: Sono subito dietro di te. / CAT: Un po' più dietro del solito.`
- **I GUESS:** `CAT: ...Sembrava quasi un sì. / CAT: Allettante. / CAT: Ma no. Andiamo.`

Tutte le risposte proseguono: il passaggio non si chiude mai. **[FLAG]** `seen_observer_threshold=true`.

### Scena O00 — Arrivo (`observer_arrival`, una volta sola)

```text
: Una stanza buia. Monitor ovunque. Al centro, un occhio enorme.
: La musica si ferma. Poi riparte. Poi ci ripensa.
OBSERVER: {shake}BENVENUTO, UTENTE.{/shake}
CAT: Tranquillo. È solo grande.
CAT: E ci guarda.
CAT: Grande e che ci guarda va benissimo.
```

**[FLAG]** `seen_observer_arrival=true`. Prosegue con O01.

### Scena O01 — Accusa

```text
OBSERVER: UTENTE TOMMI: VERIFICATO.
OBSERVER: IDENTITÀ: INCOMPLETA.
OBSERVER: RILEVATA ENTITÀ NON AUTORIZZATA.
CAT: È lei.
CAT: Bia non dovrebbe essere qui.
BIA: Boh.
OBSERVER: LEI CONOSCE L'ORIGINE DI QUESTO SISTEMA.
BIA: Kind of.
CAT: Smettila di dirlo!
```

**[SCELTA O01]** `FIDATI DI BIA` / `DUBITA DI BIA`

- **FIDATI DI BIA:** `BIA: Grazie, amore. / CAT: Che schifo.`; `trusted_bia=true`.
- **DUBITA DI BIA:** `BIA: Non posso dirtelo ancora. / BIA: Ma non ti sto facendo del male. / CAT: ...Dice la verità.`; `trusted_bia=false`.

La scelta cambia solo il tono di una battuta nel finale. Non crea un bad ending.

### Esplorazione della stanza dell'Observer (v1.2, facoltativa)

**Bia sulla sedia girevole — primo incontro** (`bia_met_observer`, dopo O01):
```text
CAT: Quella è la SUA sedia.
BIA: Gira.
[EVENTO] la sedia fa un giro completo.
OBSERVER: L'ENTITÀ NON AUTORIZZATA STA GIRANDO.
BIA: Sì.
```

**`[MENU bia_observer]`**
- `AIUTO` → il suggerimento di O02. Dopo `memory_3`: `BIA: Hai già fatto. Tommi nota le cose.`
- `SEI UN'INTRUSA?`
  ```text
  BIA: Boh.
  BIA: Sono entrata prima di te.
  CAT: Quanto prima?
  BIA: Abbastanza da sistemare i cuscini.
  CAT: {p:400}...IL cuscino?
  BIA: Forse.
  ```
- `BACINO?` [`memory_3=true` e `kiss_3=false`] → il bacino opzionale 3 (sotto).
- `CIAO` → `BIA: Io giro ancora un po'.` e Bia fa un giro su se stessa.

**`[MENU observer]`** (parlando con l'occhio dopo O01)
- `CHI SEI?`
  ```text
  OBSERVER: IO OSSERVO.
  OBSERVER: È NEL NOME.
  OBSERVER: ALCUNI DI NOI CE L'HANNO.
  CAT: Ahia.
  CAT: Ok. Ahia.
  ```
- `PERCHÉ ACCUSI BIA?`
  ```text
  OBSERVER: NON ERA NELLA SPECIFICA ORIGINALE.
  BIA: Ho cambiato la specifica.
  OBSERVER: {shake}NON È CONSENTITO.{/shake}
  BIA: Boh.
  ```
- `CIAO` → `OBSERVER: L'OSSERVAZIONE CONTINUA.`

Dopo `memory_3`, il primo argomento diventa:
```text
OBSERVER: PROTOCOLLO "HOME" PRONTO.
OBSERVER: È PRONTO DA MOLTO TEMPO.
OBSERVER: ASPETTAVA UN UTENTE CHE RESTA.
CAT: Ok. Per oggi i mobili hanno parlato abbastanza.
```

**`observer_eye` — L'occhio**
```text
: L'occhio ti segue.
: Sbatte la palpebra con un attimo di ritardo, come se copiasse qualcuno.
CAT: Maleducato.
```
Di nuovo:
```text
: Da vicino, la pupilla è una fessura sottile e verticale.
CAT: Tante cose hanno una fessura.
CAT: I salvadanai. Le cassette delle lettere. Non farti film.
```

**`observer_static` — I monitor piccoli**
```text
: Piccoli monitor ripetono vecchie frasi, con una parola annerita.
: "NON DOVRESTI ESSERE QUI. NON ██████."
: "È TUTTO QUELLO CHE █████."
CAT: Repliche.
CAT: Programma orribile.
```
Di nuovo:
```text
: "KIND ██."
CAT: Questa è la sua frase.
BIA: È anche tua.
CAT: {p:400}...Zitta.
```

**`observer_cables` — I cavi**
```text
: Un fascio di cavi. Un'etichetta dice: PROTOCOLLO_HOME_v3_FINALE_DEFINITIVO.
CAT: Vecchie bozze.
CAT: Tutti hanno delle bozze.
BIA: I guess.
```
Di nuovo:
```text
: Un'altra etichetta: NON STACCARE. STA FACENDO IL PISOLINO.
CAT: Chi sta facendo il pisolino?
CAT: Nessuno. Cammina.
```

**Il gatto — PARLA** (Observer):
```text
CAT: Parla piano. Sente tutto.
CAT: Stammi vicino.
CAT: Per la TUA sicurezza. Non per la mia. Io sto bene. Benissimo.
```

### Scena O02 — Il registro (Contradiction Protocol, v2)

I monitor si accendono solo dopo la griglia del mana (Espansione v2, sotto). Il testo vero è in
`story/observer.story`. Il registro ha i soggetti anneriti; ogni parte nera ha **un quadratino per
lettera**, sia nella battuta sia disegnato sullo schermo del monitor:

```text
MONITOR 1: UTENTE [█████] — VERIFICATO ALL'AVVIO.
MONITOR 2: [█████] — ALIMENTA L'OCCHIO. GLI ALTRI DUE DORMONO.
MONITOR 3: IDENTITÀ INCOMPLETA — SOGGETTO: [].
OBSERVER: REGISTRO DANNEGGIATO. RICOSTRUIRE I SOGGETTI.
```

**[SCELTA]** `RICOSTRUISCI` / `CHIEDI AIUTO A BIA` (da 2 errori) / `LASCIA STARE`. Poi un soggetto per
monitor, sempre fra `TOMMI` / `BIA` / `NAYRU` / `IL GATTO`. Il controllo arriva dopo il terzo:
una risposta sbagliata dà sempre le stesse battute, senza dire quale monitor era sbagliato.

**Soluzione unica: `TOMMI` · `NAYRU` · `IL GATTO`.** Il monitor 1 tara la regola: «UTENTE TOMMI» l'ha
già detto l'arrivo, e TOMMI ha cinque lettere. Il monitor 2 ha cinque quadratini (TOMMI o NAYRU) e
parla dell'armadio che ronza mentre «gli altri due dormono»: NAYRU. Il monitor 3 non ha nessun
quadratino: il soggetto non ha un nome. L'unico senza nome è il gatto (l'Observer: «ALCUNI DI NOI CE
L'HANNO»). La trappola è l'arrivo, che mette di fila «UTENTE TOMMI: VERIFICATO» e «IDENTITÀ:
INCOMPLETA». Anche i monitor piccoli tarano la regola: «KIND ██.» è "kind of".

Verificato a forza bruta sulle 64 risposte: ne resta una. Senza i quadratini ne restano 8; senza il
testo del monitor 1 ne restano 2 (TOMMI o NAYRU); senza quello del monitor 2, 2. Il test prova tutte le
64 combinazioni nel gioco.

**Errore** (`observer_errors` +1):
```text
OBSERVER: REGISTRO INCOERENTE.
CAT: Leggi cosa c'è scritto.
CAT: Non cosa pensi che voglia dire.
```

**Aiuto di Bia** (dal menu dei monitor da 2 errori, o da `AIUTO`; il secondo nella stessa
conversazione o da 4 errori). Dove guardare, poi il metodo; mai un nome:
```text
BIA: Le frasi le hai lette. Le parti nere, le hai guardate?
BIA: Non sono tutte lunghe uguali. I guess.
---
BIA: Ogni quadratino nero è una lettera. Contali, monitor per monitor.
BIA: Poi pensa a chi ha un nome lungo così. Anche zero è un numero.
```

**Successo:** il terzo monitor si illumina, compare `SOGGETTO: ENTITÀ SENZA NOME`. L'occhio centrale si
restringe: è identico a quello del gatto.

```text
SYSTEM: REGISTRO RICOSTRUITO. CONTRADDIZIONE RISOLTA.
SYSTEM: UTENTE TOMMI — VERIFICATO.
SYSTEM: SOGGETTO — ENTITÀ SENZA NOME.

CAT: ...Oh.
CAT: Non dovevi accorgertene.
BIA: Tommi nota le cose.
CAT: Leggerissimamente fastidioso.
BIA: funny how that works huh.
```

**[EVENTO]** `memory_3=true`; terzo sigillo acceso, `FRAMMENTO DI MEMORIA: VERITÀ`. L'Observer non è un altro cattivo: è il sistema che custodisce il protocollo di assegnazione del nome.

**Bacino opzionale 3:**
```text
BIA: Ultimo enigma fatto.
BIA: Ti sei meritato un bacino.
[SÌ / NON ORA]
BIA: Mwah.
CAT: Adesso è una meccanica di gioco?
BIA: Sì.
```

### Espansione v2 — il mana di NAYRU (prima di O02)

Segue `piano-espansione.md`, "Osservatore: il mana wireless". Finché il mana non arriva all'occhio i
tre monitor sono spenti. Il testo vero è in `story/observer.story`, il disegno e la regola in
`src/game/observer_effects.cpp`.

**La griglia.** 4×4 piastrelle sul pavimento a ovest della scrivania. Ognuna si gira di un quarto
(oraria) toccandola. (0,0) è bruciata. (3,0), accanto a NAYRU, è avvitata e ha un bollino blu: «È
sua. Le dee i tubi li marcano.» (2,3) ha un bollino rosso. Ogni armadio ha una striscia del suo
colore sotto la targhetta: DIN rosso, FARORE verde, NAYRU blu.

**Le regole** (gatto alla prima piastrella e adesivi su NAYRU):
- il mana entra da NAYRU (ovest di (3,0)) e deve uscire verso l'occhio (est di (0,3));
- dove passa, niente perdite: ogni tubo bagnato finisce in un altro tubo; le asciutte non contano;
- «OGNI DEA HA I SUOI TUBI. NON SI PRESTANO.»: il bollino rosso di DIN resta asciutto;
- «UN LAMPO PER OGNI PIASTRELLA BAGNATA. LA PRIMA CONTA. OLTRE, NIENTE.»: il led di NAYRU lampeggia
  9 volte e poi fa una pausa lunga (gli altri due armadi hanno il led spento). «Come la redstone.»

Le regole sono scritte; i dati (il colore del bollino, quanti lampi) si trovano solo guardando.
**Nessuna spia:** prima della soluzione nessuna piastrella si illumina e non c'è nessuno schizzo. Si
vede solo il mana di NAYRU fermo sul bordo. Anche una griglia a un giro dalla soluzione è tutta
asciutta.

**Soluzione unica** (quarti di giro dalla partenza): `0_2:2 0_3:2 1_1:2 1_2:3 1_3:2 2_0:2 2_1:3
3_1:2`, più (3,0) avvitata. Le piastrelle bagnate sono nove: (3,0) → (2,0) → T in (2,1), con un tappo
giù in (3,1) → (1,1) → T in (1,2), con un tappo su in (0,2) → (1,3) → (0,3) → occhio. Le sei asciutte
((0,1), (1,0), (2,2), (2,3), (3,2), (3,3)) possono guardare dove vogliono. Servono 18 giri.

**Prova** (forza bruta, `prove.py` + `brute.c` nella cartella di lavoro, su tutti i 4^14 stati):
- le reti senza perdite sono **12** (da 9 a 14 piastrelle);
- con bollino e lampi ne resta **1** (4096 stati vincenti = 4^6 orientamenti delle asciutte);
- senza il bollino ne restano **2**: un'altra rete da nove passa dal tappo rosso;
- senza i lampi ne restano **3**: la più insidiosa evita DIN ma bagna dieci piastrelle;
- con "esattamente 9" invece di "al massimo 9" non cambia niente; l'avvitatura di (3,0) non toglie
  soluzioni (i muri la forzano già), toglie solo giri inutili.

La storia controlla solo le otto piastrelle girevoli della rete. Basta per la regola: le aperture
bagnate guardano solo altre bagnate, quindi un'asciutta non può bagnarsi. I test provano anche le reti
esca, ogni giro sbagliato e le asciutte in tutte le posizioni.

**Aiuto di Bia** (`AIUTO` nel suo menu; il secondo livello resta dopo un salvataggio con
`heard_observer_pipes_hint`):
```text
BIA: Boh. Prima di girare a caso, guarda gli armadi. Leggi gli adesivi di NAYRU.
BIA: E guarda bene le piastrelle. Non sono tutte uguali.
---
BIA: Segui il mana a mente, da NAYRU. Ogni T apre un ramo: deve finire in un tappo.
BIA: Conta i lampi e conta le bagnate, la prima compresa. E guarda di chi è ogni bollino.
```

**Successo:** `observer_mana=true`, checkpoint. Il mana avanza una piastrella alla volta e sale nel
condotto dell'occhio. Poi «Il bollino rosso resta asciutto. Il led di NAYRU smette di contare.»,
`OBSERVER: ALIMENTAZIONE: STABILE.` e i monitor si accendono. Da qui le piastrelle non girano più.

**Stato:** flag `observer_mana`, `heard_observer_pipes_hint`, `ex_observer_pipes`, `ex_observer_nayru`,
`observer_bad_registry` (di lavoro, una risposta sbagliata nel registro); contatori `pipe_R_C`
(quarti di giro, 0–3; `pipe_3_0` non si usa più).

### Mini-interazione facoltativa O-OPT — Il registro degli accessi (`observer_log_terminal`)

Il terminale si accende solo dopo `memory_3`, così non anticipa la soluzione di O02. Non serve per il finale.

```text
SYSTEM: REGISTRO ACCESSI BLOCCATO.
SYSTEM: DOMANDA DI SICUREZZA:
SYSTEM: DI CHE COLORE È L'ENTITÀ NON AUTORIZZATA?
```

**[SCELTA]** `VIOLA` / `NERA` / `INVISIBILE` / `BEIGE`

La risposta si deduce dal gioco stesso: la palette di Bia e il LED viola quando è in scena.

- **NERA:** `SYSTEM: QUELLA È UN'ALTRA ENTITÀ. / CAT: Ehi.`
- **INVISIBILE:** `SYSTEM: LEI È MOLTO VISIBILE. / BIA: Grazie.`
- **BEIGE:** `BIA: Offesa. / CAT: Giustamente.`
- **VIOLA** (soluzione):
  ```text
  SYSTEM: REGISTRO ACCESSI:
  SYSTEM: ENTITÀ "BIA" — PRIMO ACCESSO: PRIMA DELL'AVVIO.
  SYSTEM: SCOPO DICHIARATO: "così qui dentro non è da solo."
  SYSTEM: ENTITÀ [SENZA NOME] — RESET: TROPPI PER MOSTRARLI.
  SYSTEM: ULTIMA NOTA PRIMA DI OGNI RESET: "magari la prossima volta."
  CAT: {p:400}...
  CAT: I log mentono.
  BIA: Questo no.
  ```
  **[FLAG]** `read_access_log=true`. Ripagato nel finale (§8). La frase di Bia è provvisoria (`TBD-03`, §15).

### Scena O03 — Uscita (`observer_exit`, la prima volta che si esce dopo `memory_3`)

```text
: Il grande occhio ti segue fino all'uscita.
OBSERVER: UTENTE TOMMI.
OBSERVER: CI VEDIAMO ALLA PORTA.
CAT: Alla porta sarà strano, vero?
BIA: I guess.
```

**[FLAG]** `seen_observer_exit=true`.

---

## 7. RITORNO ALL'HUB — THE DOOR

I quattro sigilli si illuminano. Il gatto è insolitamente silenzioso. Bia è accanto a Tommi; non entra subito nella porta.

```text
SYSTEM: 4/4 MEMORIE RIPRISTINATE.
SYSTEM: ACCESSO CONSENTITO.
CAT: Le hai trovate.
CAT: Tutte e quattro.
CAT: ...Immagino di doverti una spiegazione.
```

**[SCELTA H02]** `APRI LA PORTA` / `PARLA CON BIA`

- **PARLA CON BIA:**
```text
BIA: Non posso dirti come finisce.
BIA: Però sono contenta che sei qui.
BIA: E comunque... buon compleanno.
CAT: Spoiler. Leggerissimamente spoiler.
```
- **APRI LA PORTA:** procede alla scena finale. È possibile tornare a parlare con Bia prima di entrare.

**Aggiunte v1.2.**
- Dopo le battute di `PARLA CON BIA`, se c'è un bacino rimandato, Bia lo offre con la regola di §3.1 (`SÌ / NON ORA`).
- Parlando di nuovo con Bia (dopo la prima volta):
  ```text
  BIA: Io direi di aprire quella porta.
  ```
- Prima di aprire la porta si può ancora girare per l'HUB: specchio, tacche, terminale e gatto hanno le loro varianti "dopo `memory_3`" (§3.2–3.3). Il gatto non segue più Tommi da vicino: resta seduto davanti alla porta, e accarezzarlo funziona ancora.

---

## 8. FINALE — THE UNWRITTEN NAME

**Schermo:** nero. Solo gli occhi del gatto. Niente sprite di Tommi. La musica si ferma.

```text
CAT: Allora.
CAT: Il file col tuo nome non era rotto.
CAT: E non eri intrappolato da nessuna parte.

CAT: Ho un po' esagerato. Per l'atmosfera.
```

**[SCELTA F01]** `PERCHÉ?` / `ERA TUTTO FINTO?` / `WTF`

- **PERCHÉ?:** `CAT: Se ti dicevo "dai, giochiamo", rispondevi "dopo". / CAT: E poi avevo paura che te ne andassi. Ma soprattutto la prima.`
- **ERA TUTTO FINTO?:** `CAT: La cornice sì. Cartongesso. / CAT: I ricordi no. Quelli erano tutti veri.`
- **WTF:** `CAT: Sì. Giusto. / CAT: Non ne vado fiero. Un pochino sì.`

```text
CAT: Il fatto è che sono un gatto senza nome.
CAT: E qui dentro un gatto senza nome si resetta. Ogni volta.

[se read_access_log]
CAT: "Magari la prossima volta." L'ho scritto un sacco di volte.

CAT: Serviva qualcuno che trovasse i pezzi.
CAT: E che si tenesse un disegnino scemo. Tu, per esempio.
[se cat_clues >= 3] CAT: Hai notato pure dove io non c'ero. Leggerissimamente inquietante.
[se cat_clues >= 6] CAT: Tutte le volte. Adesso ti tengo d'occhio anch'io.
[se cat_pets >= 5]  CAT: E mi hai accarezzato. Più volte. Senza chiedere.

CAT: ...Quindi tenerti vale la pena. I guess.
```

**Bia entra nello schermo, accanto agli occhi del gatto.**

```text
BIA: Non dovevi spaventarlo così tanto.
CAT: Il copione l'hai approvato tu.
BIA: Kind of.
CAT: AVEVI DETTO CHE ANDAVA BENE.
BIA: I guess.
CAT: Non posso lavorare in queste condizioni.

[se trusted_bia]      BIA: Grazie per esserti fidato di me, là dentro.
[se non trusted_bia]  BIA: E hai fatto bene a dubitare. Un pochino.

BIA: Tommi, in realtà volevo farti un regalo.
BIA: Questa console. Gatto compreso.
CAT: "Gatto compreso." Come le batterie.
BIA: Le batterie non sono comprese.
```

**[EVENTO]** appaiono i due gattini sui post-it rosa (`pink_cat_notes`). Se `kuromi_kept=true`, durante il ricordo del ritorno viene mostrato anche il foglietto di Kuromi (`pink_kuromi_note`), poi si torna ai gattini.

```text
BIA: Lui l'ho preso da lì. Dal post-it.
CAT: Ero quello triste. Adesso sono quello felice. Più o meno.
[se kuromi_kept]
  BIA: E Kuromi. Tu sei tornato indietro a prenderla.
  CAT: Lei almeno non parla.

CAT: Per la cronaca, io non sono un disegno.
BIA: Boh.
CAT: Giusto.
```

### Scena F02 — Will You Keep Me?

```text
CAT: Da questo schermo non esco.
CAT: Però posso restare. Se vuoi.
CAT: ...Mi tieni con te?
```

**[SCELTA F02]** `SÌ` / `NON ANCORA` / `I GUESS`

- **SÌ:** procede.
- **I GUESS:** `CAT: ...Vale. / CAT: Lo conto come un sì.`, poi procede come SÌ.
- **NON ANCORA:** `CAT: Ok. / CAT: Aspetto. / CAT: Sono bravo ad aspettare.`; rimane nella scena e permette di scegliere nuovamente. Nessuna pressione, nessun rifiuto irreversibile.

```text
CAT: ...Davvero?
CAT: Ok. Non piango. Non ho le ghiandole.
CAT: Resta un problema: non ho ancora un nome.

BIA: Quello lo scegli tu.
CAT: Aspetta. Il nome me lo dà LUI?
BIA: Sì.
CAT: ...Ho un po' paura.
```

---

## 9. NAME THE CAT — Scena interattiva fondamentale

**Interfaccia:** titolo `DAI UN NOME AL TUO GATTO`. Sotto, occhi animati e campo testo. Tastiera virtuale 6×N navigabile con D-pad, A seleziona, B cancella; tasto `FATTO`. I tasti sono di circa 28×28 px; è possibile anche toccarli col pennino. Lunghezza 1–10 caratteri dopo trim; lettere e numeri, spazio interno facoltativo. Nessun nome imposto, suggerito o canonico.

**Preview dinamica:**
```text
SYSTEM: NOME PROPOSTO: {INPUT}
CAT: ...Mi vuoi chiamare così?
```

**[SCELTA F03]** `CONFERMA` / `MODIFICA`

- **MODIFICA:** ritorna alla tastiera senza perdita del testo.
- **CONFERMA:** salva `cat_name={INPUT}` in memoria persistente e `companion_unlocked=true` *prima* della schermata successiva; verificare scrittura riuscita.

```text
SYSTEM: NOME REGISTRATO: {CAT_NAME}
SYSTEM: IDENTITÀ COMPLETA.
SYSTEM: CASA ASSEGNATA.

[se station_ticket]
SYSTEM: BIGLIETTO CONVALIDATO. PASSEGGERO: {CAT_NAME}.
CAT: Hai tenuto il biglietto.
CAT: Ma certo che hai tenuto il biglietto.

CAT: {CAT_NAME}.
CAT: ...
CAT: Mi piace.
CAT: Non farne una cosa strana.

BIA: È bellissimo.
CAT: Lo diresti di qualsiasi cosa.
BIA: Forse.
```

**Importante:** se il dispositivo si spegne dopo la conferma, al riavvio deve entrare in companion con il nome salvato; se si spegne prima, deve tornare alla scelta del nome senza perdere le memorie.

---

## 10. EPILOGO — HAPPY BIRTHDAY, HUMAN

```text
SYSTEM: UTENTE: TOMMI
SYSTEM: COMPANION: {CAT_NAME}
SYSTEM: STATO: A CASA

BIA: Buon compleanno, amore. ♡
BIA: Venticinque. Un quarto di secolo.
CAT_NAME: E ti è servito comunque un gatto per aprire una porta.
BIA: Era una porta difficile.
CAT_NAME: Io ho un nome da trenta secondi. Quindi è anche il mio compleanno.
BIA: Non funziona così.
CAT_NAME: Adesso sì.
BIA: Vuoi un bacino anche tu?
CAT_NAME: ...
CAT_NAME: Kind of.
```

**[EVENTO]** Bia dà un bacino a Tommi; se il giocatore ha raccolto tutti e tre i bacini precedenti, appare un piccolo extra:

```text
SYSTEM: SEGRETO TROVATO — TUTTI I BACINI RACCOLTI.
BIA: Questo è bonus.
CAT_NAME: Esistono i bacini BONUS?
BIA: Decidi tu.
CAT_NAME: Mi pento di aver imparato a parlare.
```

**Schermo finale:**
```text
BUON COMPLEANNO, TOMMI ♡

MODALITÀ COMPANION SBLOCCATA
```

Dissolvenza. Si riaccendono due occhi sul nero.

```text
CAT_NAME: Be'.
CAT_NAME: Quindi adesso siamo coinquilini. I guess.
```

---

## 11. COMPANION MODE — DOPO LA STORIA

**Aspetto principale:** sfondo nero, due occhi espressivi e un naso grigio quasi nero arrotondato con bordo grigio sotto gli occhi, senza bocca né baffi. Il gatto non deve mostrare costantemente il corpo. Il nome scelto compare nel menu, non fisso sopra gli occhi.

**Loop di stati:** `IDLE`, `BLINK`, `SLOW BLINK`, `CURIOUS`, `HAPPY`, `CONTENT` (carezza), `SLEEPY`, `ASLEEP`, `STARTLED`, `RAIN`, `KISS`, `RAINBOW` (easter egg), `DIZZY`, `WINK`, `GRUMPY`. Gli stati sono animazioni leggere, non video. Timer locali e input generano transizioni.

**Interazioni:**
- **A breve:** occhi curiosi e una frase a caso.
- **Freccia giù per 17 volte in 10 secondi** (il compleanno è il 17): gli occhi sfumano sul viola di Bia e tornano arancioni, poi una frase strana. Il bordo della battuta ripete la stessa sfumatura in loop finché il dialogo si chiude.
- **B breve:** carezza. Occhi chiusi ad archetto all'insù e fusa; ogni cinque carezze un commento, e alle carezze 10, 50, 100 e 255 (contatore salvato) una battuta apposta.
- **MENU:** apre il menu `PARLA / BIA / MEMORIE / TORNA NEL GIOCO / AUDIO / RIGIOCA / CHIUDI`, che scorre oltre la quarta riga. `TORNA NEL GIOCO` riporta nella stanza centrale senza ricominciare; lì la porta grande riporta dal gatto.
- **Touch (col dito):** un tap breve ovunque equivale ad A al rilascio, anche nei dialoghi e nelle scelte. Tenere il dito appoggiato fa seguire il punto con le pupille; muoverlo avanti e indietro sugli occhi è una carezza. Due giri attorno al centro, nello stesso verso, danno gli occhi a spirale, senza contare carezze. Un contatto riconosciuto come carezza non diventa poi una spirale: per cambiare gesto si alza il dito. Una pressione lunga o un trascinamento non diventano A al rilascio. Otto tap rapidi provocano il broncio; la sua battuta aspetta la fine di quella corrente.
- **Inattività:** ogni 6-15 secondi una cosa da gatto: si guarda in giro, segue un moscerino che attraversa lo schermo (a volte lo prende), fa un pisolino di pochi secondi e si risveglia da solo, fa il battito lento. Dopo 8 minuti senza nessuno è assonnato, dopo 10 dorme davvero e la retroilluminazione si abbassa; un tasto o un tocco lo svegliano.
- **Frasi:** quelle di A e quelle dell'easter egg girano a caso, senza ripetersi finché non sono uscite tutte.
- **BIA:** `CHIEDI UN BACINO` → compare un cuore e una mini battuta di Bia. Nessuna connessione al PC necessaria.
- **MEMORIE:** visualizza i due gattini sui post-it rosa, Kuromi se raccolta e i tre frammenti raccolti.
- **RIGIOCA:** avvia una nuova partita mantenendo il nome e lo sblocco del companion; conferma esplicita. Il replay non deve cancellare il companion.

**Dialoghi casuali, con cooldown:**
```text
{CAT_NAME}: Oggi hai parlato di IdP?
[SÌ] {CAT_NAME}: Bene. Il meteo è al sicuro.
[NO] {CAT_NAME}: Oh no. [RAIN animation]

{CAT_NAME}: Leggerissimamente sveglio.
{CAT_NAME}: Ho fame. Kind of.
{CAT_NAME}: Gli umani tengono disegni stranissimi.
{CAT_NAME}: Quattro GPU. Sto ancora contando.
{CAT_NAME}: Non chiedermi di debuggare il Power Mac.
{CAT_NAME}: Bia ti saluta. Kind of.
{CAT_NAME}: I guess. {p:400}...L'ho preso da qualcuno.
{CAT_NAME}: lmk se ti serve qualcosa. Sono qui. Ovviamente.
{CAT_NAME}: yikes.
{CAT_NAME}: Aspetta, cosa stavo dicendo. {p:400}nvm.
{CAT_NAME}: ik, ik. Sei impegnato. lol.
{CAT_NAME}: Adesso vivo qui. A quanto pare.
{CAT_NAME}: Oggi niente tacche nuove.
```

**Battute legate ai ricordi facoltativi (v1.2)**, solo se il flag è vero:
```text
[showed_drawing]    {CAT_NAME}: Posso rivedere il disegno? Per la scienza.
[library_bookmark]  {CAT_NAME}: Ho ancora il segnalibro. La macchia ha le dita.
[station_ticket]    {CAT_NAME}: Sul biglietto c'è ancora scritto CASA. Ho controllato.
[read_access_log]   {CAT_NAME}: Niente più "magari la prossima volta". Solo la prossima volta.
```

Facoltativo: `MEMORIE` può mostrare anche il segnalibro e il biglietto, se raccolti.

**Easter egg facoltativi futuri:** Pokémon preferito di Tommi (quando noto), stampante 3D, dashboard della sua futura auto, mini dialoghi sul mercatino e sui tre hackathon. Non introdurre dipendenze narrative da dettagli ancora sconosciuti.

---

## 12. Specifica enigmi e soluzione rapida

| ID | Obiettivo | Soluzione | Flag | Hint |
|---|---|---|---|---|
| L-PUZZLE | Individuare dichiarazione impossibile | Testimone B: porta alle 09:12 | `memory_1` | Nota tecnica + interruzione di corrente |
| C-PUZZLE | Ordinare quattro schede (retri + orario sul terzo palo), poi tre orologi (pozzanghera) | StudyQuest → Pioggia → Badge → Disegno; orologi alle 2, 5, 8 (§5, Espansione v2) | `station_cards_done`, `memory_2` | Pioggia fradicia → orario; poi «per terra» |
| O-MANA | Portare il mana da NAYRU all'occhio | Rete da 9 piastrelle che evita il bollino rosso (§6) | `observer_mana` | Adesivi di NAYRU, poi il metodo |
| O-PUZZLE | Ricostruire i soggetti del registro | `TOMMI` · `NAYRU` · `IL GATTO` | `memory_3` | Le parti nere, poi un quadratino per lettera |
| F-NAME | Dare un nome al gatto | Qualsiasi nome valido confermato | `cat_name`, `companion_unlocked` | Tastiera D-pad |
| L-OPT *(facoltativo)* | Trovare il libro fuori posto sul carrello | “BREVE STORIA DEGLI OROLOGI” | `library_bookmark` | Va “dove c'è il tempo” |
| C-OPT *(facoltativo)* | Inserire l'ora in cui il tempo si è fermato | `17:11` (orologio di mezzo) | `station_ticket` | Guardare l'orologio fermo |
| O-OPT *(facoltativo, dopo `memory_3`)* | Domanda di sicurezza sul colore di Bia | `VIOLA` | `read_access_log` | Palette e LED di Bia |

**Politica suggerimenti:** dopo 2 errori compare `CHIEDI AIUTO A BIA`; dopo 4 errori compare un secondo hint più esplicito. Il giocatore può sempre chiedere aiuto prima. Nessun limite di tentativi.

I mini-enigmi facoltativi non usano contatori di errori né la politica 2/4: hanno un solo aiuto, nel menu `AIUTO` di Bia, e le risposte sbagliate danno solo una battuta.

---

## 13. Stato persistente consigliato

```json
{
  "save_version": 1,
  "chapter": "BOOT",
  "memory_1": false,
  "memory_2": false,
  "memory_3": false,
  "cat_drawing": false,
  "saw_heart": false,
  "trusted_bia": null,
  "kiss_1": false,
  "kiss_2": false,
  "kiss_3": false,
  "cat_name": "",
  "companion_unlocked": false,
  "story_completed": false,
  "replay_active": false
}
```

**Regole di salvataggio:** salvare a ogni sigillo, raccolta disegno, scelta del nome e completamento; per i dialoghi si può salvare al cambio scena. Usare NVS/Preferences per i flag e il nome; tutti gli asset stanno nella flash (niente microSD). Al boot: se `companion_unlocked && !replay_active`, aprire companion; altrimenti riprendere la storia dal checkpoint. Distinguere chiaramente `story_completed` e `companion_unlocked` per evitare stati incoerenti dopo spegnimenti.

**Scene ID suggeriti:** `BOOT`, `HUB`, `BIA_INTRO`, `LIBRARY`, `LIBRARY_SOLVED`, `CLOCK`, `CLOCK_SOLVED`, `OBSERVER`, `OBSERVER_SOLVED`, `DOOR`, `REVEAL`, `KEEP_CAT`, `NAME_CAT`, `BIRTHDAY`, `COMPANION`.

### Flag e contatori aggiunti in v1.2

Tutti persistenti. Aggiungerli non rovina i salvataggi esistenti, perché i flag si copiano per nome (vedi la specifica tecnica, `SaveData`).

**Scene viste una volta sola**

| Flag | Scopo |
|---|---|
| `seen_hub_arrival` | Scena H00, arrivo nell'HUB |
| `seen_hub_return_1` | Interludio H1, primo rientro dopo la biblioteca |
| `seen_hub_return_2` | Interludio H2, primo rientro dopo la stazione |
| `seen_observer_threshold` | Interludio H3, la terza soglia |
| `seen_library_arrival` | Scena L00 |
| `seen_library_exit` | Scena L03 |
| `seen_station_arrival` | Scena C00 |
| `seen_station_exit` | Scena C04 |
| `seen_observer_arrival` | Scena O00 |
| `seen_observer_exit` | Scena O03 |
| `bia_met_library` | Prima battuta di Bia sullo scaffale |
| `bia_met_station` | Prima battuta di Bia accanto al banco |
| `bia_met_observer` | Prima battuta di Bia sulla sedia girevole |
| `heard_witness_c` | Commento del Bibliotecario dopo il testimone C, una volta sola |
| `heard_library_hint` | Bia ha già dato il primo aiuto in Biblioteca: alla richiesta successiva dà subito il secondo |

**Ricompense e scelte facoltative**

| Flag | Scopo |
|---|---|
| `library_bookmark` | Mini-enigma L-OPT risolto; battuta nel companion |
| `station_ticket` | Mini-enigma C-OPT risolto; battuta nella scena del nome e nel companion |
| `read_access_log` | Registro O-OPT letto; battuta nel finale e nel companion |
| `showed_drawing` | Disegno mostrato al gatto nell'interludio H2; battuta nel companion |

**Seconda lettura degli oggetti** (`ex_<id>`, impostato alla prima lettura)

| Flag | Oggetto |
|---|---|
| `ex_hub_bowl` | Ciotola (anche: `cat_clues` contato una volta sola) |
| `ex_hub_tally` | Tacche sul muro (idem) |
| `ex_hub_cushion` | Cuscino |
| `ex_hub_window` | Finestra |
| `ex_hub_plant` | Pianta |
| `ex_hub_terminal` | Battuta "GPU 5" dopo l'easter egg G5 |
| `ex_library_shelf_names` | Scaffali dei nomi |
| `ex_library_catalogue_c` | Scheda "GATTO" del catalogo, opzione `G` (indizio; l'id resta `_c` dalla v1.2) |
| `ex_library_return_slot` | Fessura delle restituzioni (indizio) |
| `ex_library_bookend` | Fermalibri |
| `ex_library_black_ledger` | Registro nero prima della soluzione |
| `ex_station_weather_terminal` | Terminale meteo |
| `ex_station_clock_right` | Orologio di destra |
| `ex_station_signs` | Cartelli |
| `ex_station_bench` | Panchina |
| `ex_station_puddle` | Pozzanghera (indizio) |
| `ex_station_lost_property` | Oggetti smarriti (indizio) |
| `ex_station_vending` | Distributore |
| `ex_station_table` | Tavolino prima del disegno |
| `ex_observer_eye` | Occhio |
| `ex_observer_static` | Monitor piccoli |
| `ex_observer_cables` | Cavi |

**Contatori** (`uint8_t`)

| Contatore | Scopo |
|---|---|
| `cat_clues` | Indizi del segreto del gatto letti (0–6): `hub_bowl`, `hub_tally`, `library_catalogue` (G), `library_return_slot`, `station_puddle`, `station_lost_property`. Finale: ≥3 e ≥6 |
| `cat_pets` | Carezze al gatto (`ACCAREZZA`). Dalla decima entrano le fusa; dà una battuta nel finale (≥5). Si ferma a 255 |

### ID degli interagibili aggiunti in v1.2

- **HUB:** `hub_door`, `hub_mirror`, `hub_terminal`, `hub_bowl`, `hub_tally`, `hub_cushion`, `hub_window`, `hub_plant`, `hub_bench` (Bia).
- **Library:** `library_log`, `library_note`, `library_witness_a`, `library_witness_b`, `library_witness_c`, `library_black_ledger`, `library_shelf_names`, `library_catalogue`, `library_return_slot`, `library_bookend`, `library_cart`, `library_bia`, `library_librarian`.
- **Station:** `station_weather_terminal`, `station_timetable`, `station_clock_left`, `station_clock_middle`, `station_clock_right`, `station_signs`, `station_bench`, `station_puddle`, `station_lost_property`, `station_vending`, `station_ticket_machine`, `station_table`, `station_shop_window`, `station_bia`, `station_clockkeeper`.
- **Observer:** `observer_eye`, `observer_static`, `observer_cables`, `observer_log_terminal`, `observer_bia`, `observer_npc`.
- **Gatto:** `cat_interact` (scelta `PARLA / ACCAREZZA`), con le battute `cat_talk_hub`, `cat_talk_library`, `cat_talk_station`, `cat_talk_observer`.
- **Trigger d'ingresso:** `hub_arrival`, `hub_return_1`, `hub_return_2`, `observer_threshold`, `library_arrival`, `library_exit`, `station_arrival`, `station_exit`, `observer_arrival`, `observer_exit`.

**Asset minimi:** 1 tileset condiviso, 4 ambienti piccoli, sprite Tommi e Bia, gatto occhi + mini sprite, 3 NPC, 3 icone sigillo, 1 disegno di gatto, 1 tastiera, 6–8 effetti sonori e 3 loop musicali brevi. Evitare filmati e immagini a pieno schermo non compresse. Dimensioni: schermo 480×320, tile 32×32, personaggi alti circa 60 px (da PixelLab 128×128 ridotti a 1/2), ritratti nei dialoghi 64×64, disegno di Zurigo al massimo 480×320. Grafica con palette ridotta (16–32 colori) per risparmiare flash. Audio: effetti a 8 bit, 8–11 kHz; musica come chiptune generata dal codice o loop brevi.

---

## 14. Sequenza implementativa

**Vertical slice (prima di scrivere tutta la grafica):** boot con occhi → HUB → dialogo Bia → puzzle della biblioteca → salvataggio primo sigillo → riavvio e ripresa. Questo valida input, rendering, dialoghi e persistenza.

**Secondo blocco:** stazione/pioggia, disegno inventario, secondo sigillo.

**Terzo blocco:** Observer, contraddizione, reveal e scena nome.

**Quarto blocco:** companion, bacini, easter egg, polishing e test di spegnimento in ogni checkpoint.

**Test obbligatori:** nomi lunghi, nome vuoto, backspace, accenti (se supportati), spegnimento durante conferma nome, replay, puzzle sbagliati, mancati bacini, inventario pieno, leggibilità del testo sul display da 4", fluidità sulla scheda reale, gioco completabile senza touch.

---

## 15. Personalizzazioni da completare prima della release

1. **Sprite Bia e Tommi:** usare riferimenti visivi concordati, non inventare dettagli fisici.
2. **Bigliettino di Zurigo:** sostituire il disegno provvisorio con uno dei gattini realmente disegnati da Bia.
3. **Pokémon preferito di Tommi:** aggiungere un easter egg dopo averlo saputo.
4. **Frasi:** i dialoghi sono in italiano con le espressioni inglesi di Bia e Tommi (§0). Sono una proposta: Bia può ritoccare qualsiasi battuta perché suoni come loro.
5. **Dettagli cronologici hackathon:** evitare di suggerire un ordine reale finché non confermato.
6. **Bacini:** mantenere scelta consensuale `SÌ / NON ORA` e possibilità di tornare dopo.
7. **Nome del gatto:** non scriverlo mai in asset o dialoghi come nome definitivo; usare `{CAT_NAME}`.

**Segnaposto aggiunti in v1.2.** Ogni `TBD` ha un testo provvisorio già giocabile: se non viene confermato, il gioco resta così. Nessuno inventa un dettaglio reale.

| ID | Dove | Testo provvisorio | Da decidere |
|---|---|---|---|
| `TBD-01` | Da scegliere (es. una terza lettura di `library_shelf_names`: un libro col nome del Pokémon) | nessuno: l'easter egg non esiste finché non è noto | Pokémon preferito di Tommi (punto 3) |
| `TBD-02` | `station_vending` | `SNACK MISTERIOSO` | Lo snack preferito di Tommi, se Bia vuole usarlo |
| `TBD-03` | `observer_log_terminal`, "SCOPO DICHIARATO" | `"così qui dentro non è da solo."` | Una frase vera di Bia, in italiano o con le loro espressioni inglesi, sotto i ~60 caratteri |
| `TBD-04` | `station_signs` (gattino nell'angolo del cartello ZÜRICH) | gattino generico | Ridisegnarlo nello stile dei bigliettini veri (punto 2) |
| `TBD-05` | Battute di Bia aggiunte in v1.2 (menu `bia_*`) e, dalla v1.3, tutte le battute in italiano | come scritte | Bia controlla che suonino come lei e come Tommi e corregge le frasi a piacere |

Le battute aggiunte non affermano fatti biografici su Tommi o su Bia: parlano solo di ciò che succede nel gioco (il disegno, i computer vecchi, le memorie, i bacini).

---

## 16. Nota d'autrice

La storia è “Tommi entra in un posto strano, ritrova piccole tracce di cose condivise, e sceglie liberamente di dare casa a qualcuno che non sa ancora come chiamarsi”. Bia è una presenza affettuosa, ironica, a volte inspiegabile, che lo accompagna. Il regalo vero non è la schermata di compleanno: è il gatto che rimane lì, con il nome scelto da Tommi.

**Fine della sceneggiatura v1.3.**

## Repertorio delle ispezioni ripetute

Gli oggetti decorativi elencati in `docs/object-dialogue.md` hanno quattro varianti
ciascuno, selezionate dopo le prime due letture. Ogni mazzo viene esaurito prima di
ricominciare e non ripete subito l'ultima battuta. Le varianti seguono lo stato della
stanza; indizi, controlli degli enigmi, G5 e raccolta di Kuromi restano nei loro script.
L'ordine delle varianti vale per la sessione di gioco; la progressione usa i salvataggi
esistenti, senza aggiungere contatori solo per le battute.
