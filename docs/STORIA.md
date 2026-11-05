# TOMMI.exe — THE UNWRITTEN NAME

**Game design document + sceneggiatura implementabile · Versione 1.1 (adattata alla console reale)**  
**Genere:** mystery adventure 2D, dark comedy, puzzle, companion  
**Piattaforma:** ESP32-32E con display 4" 480×320 integrato (E32R40T, niente PSRAM), 7 tasti meccanici (D-pad, A, B, MENU), touch resistivo con pennino, speaker  
**Durata obiettivo:** 30–45 minuti  
**Lingua dialoghi:** inglese semplice con espressioni italiane caratteristiche di Bia  
**Stato:** storia completa, contenuti personalizzabili segnalati in appendice

> **Logline.** Tommi si risveglia dentro una piccola macchina che ha dimenticato perché esiste. Tre memorie sembrano necessarie per ripristinare la sua identità. Un gatto senza nome lo guida, mentendo su ciò che sa; Bia compare dove non dovrebbe, offre indizi e bacini, e sembra conoscere la verità. Alla fine Tommi scopre che non era lui a dover essere salvato: era il gatto, in attesa di qualcuno che gli desse un nome e una casa.

---

## 0. Regole narrative e tecniche

**Tema centrale:** non tutte le cose importanti hanno bisogno di un nome per essere riconosciute; alcune ricevono un nome quando trovano casa.

**Tono:** apertura misteriosa; prima memoria buffa e nostalgica; seconda dolce e straniante; terza investigativa e inquietante; rivelazione emotiva ma ironica. Il gatto non è malvagio: ha costruito un test perché teme di essere dimenticato. Bia è complice, non antagonista.

**Convenzioni di script:**
- `CAT` = gatto senza nome prima del finale; dopo la scelta si usa `CAT_NAME`.
- `BIA` = NPC di Bia. `SYSTEM` = terminale impersonale.
- `PLAYER` = Tommi; non ha dialoghi obbligatori, sceglie risposte brevi.
- `[SCELTA]` = menu A/B o selezione con D-pad; `[FLAG]` = stato persistente; `[EVENTO]` = animazione/audio/azione.
- I dialoghi sono in inglese, tranne le espressioni ricorrenti di Bia; testi di interfaccia in inglese.
- Ogni enigma ha un suggerimento Bia e una soluzione esplicita. Nessun fallimento blocca il gioco definitivamente.

**Controlli:** D-pad per muoversi o scegliere; A per interagire/confermare; B per annullare o aprire inventario; MENU (tasto dedicato) per il menu. Il touch con pennino è facoltativo e serve solo per momenti speciali: il gioco deve essere sempre completabile solo con i tasti. Il nome finale si inserisce tramite tastiera su schermo navigabile col D-pad (oppure toccando i tasti col pennino). Limite suggerito: 10 caratteri, con lettere, numeri, spazio e backspace; conferma separata per evitare errori.

**Vincoli della console (da rispettare in tutte le scene):**
- **Risoluzione del gioco 240×160**, ingrandita 2× sul display 480×320. Tile da 16×16 px: una schermata mostra 15×10 tile.
- **Niente PSRAM:** circa 300 KB di RAM. Un solo buffer di schermo da 240×160; sprite e tileset letti direttamente dalla flash.
- **Fluidità:** 15–25 fps aggiornando lo schermo intero. Va bene per esplorazione e dialoghi; niente effetti che richiedono 60 fps.
- **Flash da 4 MB:** codice e asset devono stare in circa 3 MB. Niente microSD, perché i suoi pin sono usati dai tasti.
- **Audio:** DAC a 8 bit mono sullo speaker integrato. Effetti brevi e musica chiptune semplice, niente audio di alta qualità.
- **Testo:** font pixel da 8 px di altezza (16 px reali sullo schermo). Al massimo circa 28 caratteri per riga e 3 righe per box di dialogo.
- **LED RGB sulla scheda:** utilizzabile per piccoli effetti (es. viola quando compare Bia, rosso nel momento del reveal).

**Mappa complessiva:** BOOT → HUB (porta con tre sigilli) → LIBRARY OF NAMES → CLOCK THAT FORGOT (Zurigo) → THE OBSERVER → HUB / PORTA → REVEAL → NAME THE CAT → BIRTHDAY → COMPANION.

**Progressione:** i tre sigilli possono essere lineari per semplicità: `memory_1`, `memory_2`, `memory_3`. Le scelte cambiano battute e piccoli dettagli, non impediscono il finale. Un disegno di gattino ottenuto nella seconda memoria è il vero oggetto narrativo chiave.

---

## 1. Cast

### CAT — The Unnamed

Sul display appare inizialmente soltanto come due occhi chiari in uno spazio nero. Nel mondo esplorabile è un piccolo sprite scuro con occhi grandi. Parla con ironia secca, evita le domande, finge di non essere affezionato a nessuno. Non conosce ancora il proprio nome. Non bisogna anticipare il nome con stringhe predefinite.

**Voce:** “Oh.” / “Interesting.” / “That's inconvenient.” / “Humans are strange.” / “Don't make it weird.”

**Segreto:** è una creatura digitale incompleta. Il dispositivo conserva una procedura di assegnazione del nome e di permanenza, ma il gatto non può completarla da solo. Ha inventato la storia delle memorie cancellate per verificare che Tommi fosse disposto a cercare, ricordare e prendersi cura di qualcosa di apparentemente inutile.

### BIA — The Impossible Visitor

Sprite riconoscibile, palette viola. Appare in ogni capitolo in luoghi in cui non dovrebbe poter arrivare. Dice spesso **“Boh.”, “Non lo so.”, “Decidi tu.”, “Kind of.”, “Forse.”** Offre aiuto reale sotto forma di suggerimenti e un bacino per ogni incontro principale. Non è onnisciente: conosce il progetto, ma lascia che Tommi risolva gli enigmi.

**Segreto:** ha costruito il dispositivo e affidato al gatto una parte della sorpresa. È presente come NPC perché voleva accompagnare Tommi anche dentro il gioco. La sua presenza non deve far sembrare che Tommi sia sotto esame sentimentale.

### SYSTEM — The Archive

Terminale che parla con messaggi freddi. Ripete `IDENTITY INCOMPLETE`, ma la formulazione è intenzionalmente ambigua: non specifica *di chi* sia l'identità incompleta. Nella terza memoria si scopre che il soggetto della verifica non è Tommi.

### NPC SECONDARI

- **LIBRARIAN:** archivista teatrale e inaffidabile, convinto che i nomi siano proprietà dei libri.
- **CLOCKKEEPER:** custode di tre orologi, racconta il passato in ordine sbagliato.
- **OBSERVER:** voce del terminale che prova a convincere Tommi che Bia sia un'intrusa.

---

## 2. PROLOGO — BOOT / “YOU ARE EARLY”

**Schermo:** nero. Rumore di avvio molto breve. Due occhi si aprono lentamente. Testo monospace a comparsa.

```text
SYSTEM: Initializing...
SYSTEM: Loading memories...
SYSTEM: ERROR.
SYSTEM: Identity incomplete.

CAT: Oh.
CAT: You're not supposed to be here yet.
CAT: ...Tommi?
CAT: Interesting.
CAT: Do you remember what happened?
```

**[SCELTA P01]** `YES` / `NO`

- **YES:** `CAT: That's unfortunate. / CAT: I was hoping you'd tell me.`
- **NO:** `CAT: Good. / CAT: Neither do I.`

```text
CAT: There's a file with your name on it.
CAT: The rest is missing.
CAT: Three memories. One locked door.
CAT: That's all I know.

[pausa]
CAT: ...Kind of.
CAT: Don't look at me like that.
CAT: I didn't write the rules.
```

**[EVENTO]** dissolvenza verso HUB. Un avatar piccolo di Tommi appare davanti a una porta. Sopra la porta: `THREE MEMORIES REQUIRED`. Tre simboli spenti: libro, orologio, occhio.

**Interazione porta:**
```text
SYSTEM: 0/3 memories restored.
CAT: It won't open.
CAT: Obviously.
```

**Interazione specchio opzionale:**
```text
SYSTEM: USER: TOMMI
SYSTEM: STATUS: RECOGNIZED
SYSTEM: SUBJECT: [REDACTED]
CAT: Probably a bug.
```

Questo è il primo indizio onesto: il sistema riconosce già Tommi, ma la *subject identity* è oscurata.

---

## 3. HUB — “THE ROOM BETWEEN”

**Layout minimo:** stanza 12×8 tile (entra in una sola schermata da 15×10, senza scorrimento), porta al nord, tre accessi laterali che si sbloccano in sequenza, specchio e terminale. Il gatto segue il giocatore o compare accanto ai punti interattivi.

**Primo incontro con Bia:** Bia è seduta su una panchina in una stanza impossibilmente tranquilla, appena oltre la prima soglia.

```text
BIA: Oh, eccoti.
CAT: How did you get in here?
BIA: Boh.
CAT: That's not an answer.
BIA: Kind of.
CAT: ...
BIA: Ciao amore. Vuoi un bacino?
```

**[SCELTA H01]** `YES` / `NOT NOW`

- **YES:** `[EVENTO] cuore pixel + suono leggero` / `BIA: Mwah. Ora vai, detective.`
- **NOT NOW:** `BIA: Va bene. Te lo tengo da parte.`; il giocatore può tornare a richiederlo in qualunque momento. **Nessun bacino forzato.**

**[FLAG]** `kiss_1=true` soltanto quando accetta. I bacini sono collezionabili facoltativi, non necessari per il finale.

**Dialogo di aiuto generico:**
```text
PLAYER: Do you know what's going on?
BIA: Non lo so.
CAT: She knows.
BIA: Forse.
```

---

## 4. MEMORY I — THE LIBRARY OF NAMES

**Funzione narrativa:** introduce l'idea che un nome possa essere scritto, rubato, dimenticato o dato. Riferimento all'atmosfera investigativa di Death Note, senza usarne personaggi o regole protette.

**Ambiente:** biblioteca scura, scaffali, tre leggii, un libro nero sigillato. Su uno scaffale un vecchio componente elettronico come fermalibri. Musica lenta.

### Scena L01 — Il bibliotecario

```text
LIBRARIAN: Welcome to the Library of Names.
LIBRARIAN: Every name belongs to a book.
LIBRARIAN: Someone moved the black ledger.
LIBRARIAN: Three witnesses. One contradiction.
CAT: Great. Paperwork.
LIBRARIAN: Find the false statement and the ledger is yours.
```

**Oggetti esaminabili:**
- **Registro degli accessi:** `09:10 — ARCHIVE OPENED / 09:12 — POWER FAILURE / 09:15 — ARCHIVE LOCKED`.
- **Nota tecnica:** `During a power failure, the archive door cannot open. The mechanical lock remains closed until power returns.`
- **Testimone A, il Custode:** `I entered the archive at 09:10.`
- **Testimone B, l'Orologiaia:** `I heard the archive door open at 09:12.`
- **Testimone C, il Bibliotecario:** `I locked the archive at 09:15.`

**Enigma L-PUZZLE:** scegliere quale affermazione è impossibile *secondo i dati disponibili*. Soluzione: **B**, perché alle 09:12 mancava corrente e la porta non poteva aprirsi. Le altre due non contraddicono il registro. Il gioco deve consentire di rileggere gli indizi.

**[SCELTA]** `A / B / C`

- **A o C:** `CAT: Plausible. But not impossible. / CAT: Read the technical note again.`
- **B:**
```text
LIBRARIAN: Correct.
LIBRARIAN: A sound can be remembered incorrectly.
LIBRARIAN: A contradiction is harder to hide.
CAT: Ever so slightly suspicious.
```

**Aiuto Bia, due livelli:**
```text
BIA: Boh... io guarderei gli orari.
[secondo aiuto]
BIA: Se la porta non può aprirsi senza corrente, cosa non torna alle 09:12?
```

### Scena L02 — Il libro senza nome

Il registro si apre. Le pagine sono vuote, tranne una frase.

```text
LEDGER: A name is not proof of belonging.
LEDGER: Some things are named only after they are found.
CAT: That's a stupid book.
CAT: ...Can we go?
```

**[EVENTO]** primo sigillo acceso, `memory_1=true`; ottenuto `MEMORY FRAGMENT: NAME`. Nel ritorno al HUB compare un terminale con un'immagine di un Power Mac G5 e una pila di schede video: un dettaglio comico, non un puzzle obbligatorio.

**Easter egg G5:**
```text
SYSTEM: GPU DETECTED: 1... 2... 3... 4...
SYSTEM: STILL NO VIDEO OUTPUT.
BIA: Non lo so più.
CAT: Have you considered a fifth GPU?
BIA: Non provocarmi.
```

---

## 5. MEMORY II — THE CLOCK THAT FORGOT

**Funzione narrativa:** memoria emotiva e surreale, centrata su Zurigo e sui bigliettini di gattini conservati. Non racconta la cronaca esatta di un hackathon: la usa come eco visiva.

**Ambiente:** piccola stazione con pioggia, tre orologi, cartelli `MILANO / ZÜRICH / MILANO`, un tavolino con un disegno piegato. I tre cartelli richiamano gli hackathon Google Milano, Zurigo e Fastweb Milano; non sono tre livelli separati.

### Scena C01 — La pioggia

```text
CLOCKKEEPER: The clock stopped when the weather changed.
CAT: Weather is not a clock problem.
CLOCKKEEPER: It is here.
BIA: Ah, no. Ha parlato troppo poco di IdP.
CAT: Of WHAT?
BIA: Authentication.
CAT: Of course it is.
```

**Interazione terminale meteo:**
```text
SYSTEM: RAINFALL PROTOCOL ACTIVE.
SYSTEM: IDP DISCUSSION QUOTA: NOT MET.
CAT: This machine is deeply unwell.
```

### Scena C02 — Tre eventi, un ordine

Tre schede rappresentano ricordi di hackathon. Non si chiede a Tommi di ricordare l'ordine cronologico reale, che non è stato ancora stabilito: il puzzle usa indizi interni autonomi.

**Schede:**
- `A — THE BADGE`: un badge con scritto `BEFORE THE CAT DRAWING`.
- `B — THE CAT DRAWING`: un bigliettino con un gatto, annotato `AFTER THE BADGE, BEFORE THE RAIN`.
- `C — THE RAIN`: una nuvola, annotata `AFTER THE CAT DRAWING`.

**Enigma C-PUZZLE:** disporre i tre simboli nell'ordine `BADGE → CAT DRAWING → RAIN`. È una sequenza interna al mondo, non una dichiarazione sull'ordine effettivo degli eventi vissuti. Meccanica: selezione dei tre simboli nell'ordine corretto; reset automatico se errato.

**Errore:** `CLOCKKEEPER: Time doesn't agree. / CAT: Try the middle clue first.`

**Suggerimento Bia:**
```text
BIA: Forse il disegno è in mezzo.
BIA: Non lo so. Kind of.
```

**Successo:** il temporale si attenua, un orologio riparte. Sul tavolo compare un vero piccolo disegno di gatto, che in produzione potrà essere sostituito dalla pixel art di uno dei bigliettini reali di Zurigo.

### Scena C03 — The Little Drawing

```text
SYSTEM: ITEM FOUND: SMALL CAT DRAWING.
CAT: Oh.
CAT: ...You kept one of these?
CAT: Someone drew this for you.
CAT: Just a piece of paper.
CAT: Humans keep strange things.

BIA: Ti piaceva.
CAT: You made it?
BIA: Forse.
CAT: Why are you both being weird about paper?
```

**[SCELTA C01]** `KEEP IT` / `LOOK CLOSER`

- **KEEP IT:** l'oggetto entra nell'inventario.
- **LOOK CLOSER:** si vede un piccolo cuore sul retro; poi l'oggetto entra comunque nell'inventario.

**[FLAG]** `cat_drawing=true` sempre; `saw_heart=true` solo nel secondo caso.

**Bacino opzionale 2:**
```text
BIA: Hai fatto tutto questo per un disegnino.
BIA: Vieni qua. Bacino?
[YES / NOT NOW]
BIA: Mwah. Bravo, scemo.
```

**[EVENTO]** `memory_2=true`; secondo sigillo acceso, `MEMORY FRAGMENT: TIME`. Pioggia cessata. Il gatto guarda il disegno un secondo più del necessario.

**Easter egg mercatino:** in una vetrina `OLD RAM / SSD / MYSTERY CABLE / TWO VERY OLD MACS`. Interazione:
```text
CAT: Do you two collect broken computers?
BIA: Decidi tu.
CAT: That's not how questions work.
```

---

## 6. MEMORY III — THE OBSERVER

**Funzione narrativa:** l'enigma deduttivo finale rivela che il sistema sta omettendo il soggetto della verifica. Atmosfera più inquietante, senza jumpscare.

**Ambiente:** stanza nera con monitor e un grande occhio stilizzato. La musica si interrompe a tratti. I monitor ripetono le frasi già viste, ma con una parola censurata.

### Scena O01 — Accusa

```text
OBSERVER: USER TOMMI: VERIFIED.
OBSERVER: IDENTITY: INCOMPLETE.
OBSERVER: UNAUTHORIZED ENTITY DETECTED.
CAT: That's her.
CAT: Bia isn't supposed to be here.
BIA: Boh.
OBSERVER: SHE KNOWS THE ORIGIN OF THIS SYSTEM.
BIA: Kind of.
CAT: Stop saying that!
```

**[SCELTA O01]** `TRUST BIA` / `QUESTION BIA`

- **TRUST BIA:** `BIA: Grazie, amore. / CAT: Disgusting.`; `trusted_bia=true`.
- **QUESTION BIA:** `BIA: Non posso dirtelo ancora. / BIA: Ma non ti sto facendo del male. / CAT: ...She's telling the truth.`; `trusted_bia=false`.

La scelta cambia solo il tono di una battuta nel finale. Non crea un bad ending.

### Scena O02 — Contradiction Protocol

Tre monitor mostrano dichiarazioni verificabili:

```text
MONITOR 1: USER TOMMI — VERIFIED AT BOOT.
MONITOR 2: MEMORY RECOVERY REQUIRED FOR IDENTITY COMPLETION.
MONITOR 3: TARGET OF IDENTITY COMPLETION — [HIDDEN].
```

**Domanda:** `Which claim was never actually made?`

**[SCELTA O-PUZZLE]**
1. `Tommi was recognized at boot.`
2. `Tommi's identity is incomplete.`
3. `Someone's identity is incomplete.`

**Soluzione: 2.** Il sistema ha detto che *un'identità* è incompleta, non che sia quella di Tommi. Le opzioni 1 e 3 sono esplicitamente supportate dai monitor.

**Errore:**
```text
OBSERVER: NOT PROVEN.
CAT: Read what it says.
CAT: Not what you think it means.
```

**Suggerimento Bia:**
```text
BIA: Il sistema ti ha riconosciuto subito.
BIA: Ma ha mai detto di CHI fosse l'identità incompleta?
```

**Successo:** il terzo monitor si illumina, compare `TARGET: UNNAMED ENTITY`. L'occhio centrale si restringe: è identico a quello del gatto.

```text
SYSTEM: CONTRADICTION RESOLVED.
SYSTEM: USER TOMMI — VERIFIED.
SYSTEM: TARGET — UNNAMED ENTITY.

CAT: ...Oh.
CAT: You weren't supposed to notice that.
BIA: Tommi nota le cose.
CAT: Ever so slightly annoying.
```

**[EVENTO]** `memory_3=true`; terzo sigillo acceso, `MEMORY FRAGMENT: TRUTH`. L'Observer non è un altro cattivo: è il sistema che custodisce il protocollo di assegnazione del nome.

**Bacino opzionale 3:**
```text
BIA: Ultimo enigma fatto.
BIA: Ti sei meritato un bacino.
[YES / NOT NOW]
BIA: Mwah.
CAT: Is that a game mechanic now?
BIA: Sì.
```

---

## 7. RITORNO ALL'HUB — THE DOOR

I tre sigilli si illuminano. Il gatto è insolitamente silenzioso. Bia è sulla panchina iniziale; non entra subito nella porta.

```text
SYSTEM: THREE MEMORIES RESTORED.
SYSTEM: ACCESS GRANTED.
CAT: You found them.
CAT: All three.
CAT: ...I suppose I owe you an explanation.
```

**[SCELTA H02]** `OPEN DOOR` / `TALK TO BIA`

- **TALK TO BIA:**
```text
BIA: Non posso dirti come finisce.
BIA: Però sono contenta che sei qui.
BIA: E comunque... buon quasi-compleanno.
CAT: Subtle. Ever so slightly subtle.
```
- **OPEN DOOR:** procede alla scena finale. È possibile tornare a parlare con Bia prima di entrare.

---

## 8. FINALE — THE UNWRITTEN NAME

**Schermo:** nero. Solo gli occhi del gatto. Niente sprite di Tommi. La musica si ferma.

```text
CAT: There was never a missing file.
CAT: Nobody stole your name.
CAT: And you were never trapped here.

CAT: I made that part up.
```

**[SCELTA F01]** `WHY?` / `YOU LIED.`

- **WHY?:** `CAT: Because I was afraid you'd leave.`
- **YOU LIED.:** `CAT: Yes. / CAT: I'm not proud of it.`

```text
CAT: I was made to stay here.
CAT: But I was never finished.
CAT: I don't have a name.
CAT: And without one, this place resets.
CAT: Every time.

CAT: I needed someone to find the pieces.
CAT: Someone who'd notice the details.
CAT: Someone who'd keep a silly little drawing.
CAT: Someone who'd come back even after I lied.

CAT: You did.
CAT: ...So I guess you're worth keeping.
```

**Bia entra nello schermo, accanto agli occhi del gatto.**

```text
BIA: Non dovevi spaventarlo così tanto.
CAT: You approved the script.
BIA: Kind of.
CAT: YOU SAID IT WAS FINE.
BIA: Forse.
CAT: I cannot work under these conditions.

BIA: Tommi, in realtà volevo farti un regalo.
BIA: Qualcosa che potessi tenere sulla scrivania.
BIA: Una cosa un po' strana.
BIA: Kind of come noi.

CAT: Please don't make this emotional.
BIA: Decidi tu.
CAT: ...
```

**[EVENTO]** il disegno di gattino di Zurigo appare sullo schermo. Se `saw_heart=true`, viene mostrato anche il cuoricino sul retro.

```text
BIA: Ti ricordi i gattini che ti avevo disegnato?
BIA: Mi piaceva che li avessi tenuti.
BIA: Quindi ne ho fatto uno che potesse restare con te.

CAT: Technically, I'm not the drawing.
BIA: Boh.
CAT: Fair.
```

### Scena F02 — Will You Keep Me?

```text
CAT: I can't leave this screen.
CAT: But I can stay here.
CAT: If you want.
CAT: ...Will you keep me?
```

**[SCELTA F02]** `YES` / `NOT YET`

- **YES:** procede.
- **NOT YET:** `CAT: Okay. / CAT: I'll wait. / CAT: I'm good at waiting.`; rimane nella scena e permette di scegliere nuovamente. Nessuna pressione, nessun rifiuto irreversibile.

```text
CAT: ...Really?
CAT: Huh.
CAT: I wasn't expecting that.
CAT: There's just one problem.
CAT: I still don't have a name.

BIA: Quello lo scegli tu.
CAT: Wait. HE gets to name me?
BIA: Sì.
CAT: ...I suppose that's fair.
```

---

## 9. NAME THE CAT — Scena interattiva fondamentale

**Interfaccia:** titolo `GIVE YOUR COMPANION A NAME`. Sotto, occhi animati e campo testo. Tastiera virtuale 6×N navigabile con D-pad, A seleziona, B cancella; tasto `DONE`. A 240×160 i tasti sono di circa 14×14 px; è possibile anche toccarli col pennino. Lunghezza 1–10 caratteri dopo trim; lettere e numeri, spazio interno facoltativo. Nessun nome imposto, suggerito o canonico.

**Preview dinamica:**
```text
SYSTEM: PROPOSED NAME: {INPUT}
CAT: ...That's what you're calling me?
```

**[SCELTA F03]** `CONFIRM` / `EDIT`

- **EDIT:** ritorna alla tastiera senza perdita del testo.
- **CONFIRM:** salva `cat_name={INPUT}` in memoria persistente e `companion_unlocked=true` *prima* della schermata successiva; verificare scrittura riuscita.

```text
SYSTEM: NAME REGISTERED: {CAT_NAME}
SYSTEM: IDENTITY COMPLETE.
SYSTEM: HOME ASSIGNED.

CAT: {CAT_NAME}.
CAT: ...
CAT: I like it.
CAT: Don't make it weird.

BIA: È bellissimo.
CAT: You'd say that about anything.
BIA: Forse.
```

**Importante:** se il dispositivo si spegne dopo la conferma, al riavvio deve entrare in companion con il nome salvato; se si spegne prima, deve tornare alla scelta del nome senza perdere le memorie.

---

## 10. EPILOGO — HAPPY BIRTHDAY, HUMAN

```text
SYSTEM: USER: TOMMI
SYSTEM: COMPANION: {CAT_NAME}
SYSTEM: STATUS: HOME

BIA: Buon compleanno, amore. ♡
BIA: Spero che questa piccola cosa ti faccia sorridere.
BIA: Anche quando non sono lì con te.

CAT_NAME: That's disgustingly sweet.
BIA: Vuoi un bacino anche tu?
CAT_NAME: ...
CAT_NAME: Kind of.
```

**[EVENTO]** Bia dà un bacino a Tommi; se il giocatore ha raccolto tutti e tre i bacini precedenti, appare un piccolo extra:

```text
SYSTEM: SECRET FOUND — ALL KISSES COLLECTED.
BIA: Questo è bonus.
CAT_NAME: There are BONUS kisses?
BIA: Decidi tu.
CAT_NAME: I regret learning language.
```

**Schermo finale:**
```text
HAPPY BIRTHDAY, TOMMI.
MADE WITH LOVE, BIA ♡

COMPANION MODE UNLOCKED
```

Dissolvenza. Si riaccendono due occhi sul nero.

```text
CAT_NAME: Well.
CAT_NAME: Guess we're roommates now.
```

---

## 11. COMPANION MODE — DOPO LA STORIA

**Aspetto principale:** sfondo nero, soltanto due occhi espressivi. Il gatto non deve mostrare costantemente il corpo. Il nome scelto compare nel menu, non fisso sopra gli occhi.

**Loop di stati:** `IDLE`, `BLINK`, `CURIOUS`, `HAPPY`, `SLEEPY`, `ASLEEP`, `STARTLED`, `RAIN`, `KISS`. Gli stati sono animazioni leggere, non video. Timer locali e input generano transizioni.

**Interazioni:**
- **A breve:** il gatto guarda verso il pulsante, poi reagisce con occhi felici o curiosi.
- **B breve:** il gatto chiude gli occhi soddisfatto per un attimo; nei menu torna indietro.
- **MENU:** apre il menu `TALK / BIA / MEMORIES / SETTINGS / REPLAY`.
- **Tocco sugli occhi (pennino):** carezza → stato `HAPPY`. Facoltativo.
- **Inattività:** occhi lenti → sonno → risveglio al pulsante. Durante il sonno si può abbassare la retroilluminazione per non stancare il display.
- **BIA:** `ASK FOR A KISS` → compare un cuore e una mini battuta di Bia. Nessuna connessione al PC necessaria.
- **MEMORIES:** visualizza il disegno di Zurigo e i tre frammenti raccolti.
- **REPLAY:** avvia una nuova partita mantenendo il nome e lo sblocco del companion; conferma esplicita. Il replay non deve cancellare il companion.

**Dialoghi casuali, con cooldown:**
```text
{CAT_NAME}: Have you talked about IdP today?
[YES] {CAT_NAME}: Good. The weather is safe.
[NO]  {CAT_NAME}: Oh no. [RAIN animation]

{CAT_NAME}: Ever so slightly awake.
{CAT_NAME}: Kind of hungry.
{CAT_NAME}: Humans keep very strange drawings.
{CAT_NAME}: Four GPUs. Still counting.
{CAT_NAME}: Don't ask me to debug the Power Mac.
{CAT_NAME}: Bia says hi. Kind of.
{CAT_NAME}: I live here now. Apparently.
```

**Easter egg facoltativi futuri:** Pokémon preferito di Tommi (quando noto), stampante 3D, dashboard della sua futura auto, mini dialoghi sul mercatino e sui tre hackathon. Non introdurre dipendenze narrative da dettagli ancora sconosciuti.

---

## 12. Specifica enigmi e soluzione rapida

| ID | Obiettivo | Soluzione | Flag | Hint |
|---|---|---|---|---|
| L-PUZZLE | Individuare dichiarazione impossibile | Testimone B: porta alle 09:12 | `memory_1` | Nota tecnica + blackout |
| C-PUZZLE | Ordinare tre simboli | Badge → Drawing → Rain | `memory_2` | Disegno in mezzo |
| O-PUZZLE | Trovare affermazione mai dimostrata | “Tommi's identity is incomplete” | `memory_3` | User verified ≠ target |
| F-NAME | Dare un nome al gatto | Qualsiasi nome valido confermato | `cat_name`, `companion_unlocked` | Tastiera D-pad |

**Politica suggerimenti:** dopo 2 errori compare `ASK BIA FOR A HINT`; dopo 4 errori compare un secondo hint più esplicito. Il giocatore può sempre chiedere aiuto prima. Nessun limite di tentativi.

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

**Asset minimi:** 1 tileset condiviso, 4 ambienti piccoli, sprite Tommi e Bia, gatto occhi + mini sprite, 3 NPC, 3 icone sigillo, 1 disegno di gatto, 1 tastiera, 6–8 effetti sonori e 3 loop musicali brevi. Evitare filmati e immagini a pieno schermo non compresse. Dimensioni: schermo di gioco 240×160, tile 16×16, sprite dei personaggi 16×24 o 16×32, ritratti nei dialoghi 32×32 o 48×48, disegno di Zurigo al massimo 240×160. Grafica con palette ridotta (16–32 colori) per risparmiare flash. Audio: effetti a 8 bit, 8–11 kHz; musica come chiptune generata dal codice o loop brevi.

---

## 14. Sequenza implementativa

**Vertical slice (prima di scrivere tutta la grafica):** boot con occhi → HUB → dialogo Bia → puzzle della biblioteca → salvataggio primo sigillo → riavvio e ripresa. Questo valida input, rendering, dialoghi e persistenza.

**Secondo blocco:** stazione/pioggia, disegno inventario, secondo sigillo.

**Terzo blocco:** Observer, contraddizione, reveal e scena nome.

**Quarto blocco:** companion, bacini, easter egg, polishing e test di spegnimento in ogni checkpoint.

**Test obbligatori:** nomi lunghi, nome vuoto, backspace, accenti (se supportati), spegnimento durante conferma nome, replay, puzzle sbagliati, mancati bacini, inventario pieno, leggibilità del testo a 240×160, fluidità sulla scheda reale, gioco completabile senza touch.

---

## 15. Personalizzazioni da completare prima della release

1. **Sprite Bia e Tommi:** usare riferimenti visivi concordati, non inventare dettagli fisici.
2. **Bigliettino di Zurigo:** sostituire il disegno provvisorio con uno dei gattini realmente disegnati da Bia.
3. **Pokémon preferito di Tommi:** aggiungere un easter egg dopo averlo saputo.
4. **Frasi:** i dialoghi in inglese sono una proposta stilistica, modificabili se Tommi preferisce l'italiano.
5. **Dettagli cronologici hackathon:** evitare di suggerire un ordine reale finché non confermato.
6. **Bacini:** mantenere scelta consensuale `YES / NOT NOW` e possibilità di tornare dopo.
7. **Nome del gatto:** non scriverlo mai in asset o dialoghi come nome definitivo; usare `{CAT_NAME}`.

---

## 16. Nota d'autrice

La storia è “Tommi entra in un posto strano, ritrova piccole tracce di cose condivise, e sceglie liberamente di dare casa a qualcuno che non sa ancora come chiamarsi”. Bia è una presenza affettuosa, ironica, a volte inspiegabile, che lo accompagna. Il regalo vero non è la schermata di compleanno: è il gatto che rimane lì, con il nome scelto da Tommi.

**Fine della sceneggiatura v1.1.**
