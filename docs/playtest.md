# Playtest nel simulatore PC

Guida per la partita completa nel simulatore, prima di provare sulla scheda.
Le soluzioni sono nascoste nei blocchi "Soluzione": aprili solo per verificare.
La partita completa di Bia è già stata svolta; questa guida resta il riferimento
dei percorsi e delle verifiche.

### Extra facoltativi, già coperti dai test

- Anello nello specchio al ritorno dall'Osservatore con tutti e quattro i sigilli,
  una sola volta anche se Bia sta ancora raggiungendo Tommi. Ricaricare conserva
  la scena già vista. Il dialogo resta in basso per lasciare visibile lo specchio.
- Halloween alla seconda lettura dello specchio dopo la prima memoria; il
  riflesso temporaneo finisce con il dialogo e la visita viene salvata.
- Nell'angolo in basso a sinistra, il compressore: due battute del gatto, poi una sola.
- Alberello con luci animate, collisione e passaggio libero intorno. Alberello e
  libro hanno quattro varianti di rilettura senza ripetizioni nel loro mazzo.
- Molletta accanto al tappeto della Biblioteca, chiavi di Nyx accanto agli oggetti
  smarriti in Stazione, ESP32 col saldatore nel corridoio laterale dell'Aula, switch
  di tastiera sul pavimento dell'Osservatore: sono solidi finché stanno per terra.
  LASCIA mantiene l'oggetto, PRENDI lo rimuove e salva.
  Parlando a Bia si restituiscono gli oggetti raccolti, anche in un'altra stanza.
- Quattro restituzioni danno una breve battuta bonus nel finale. Zero o tre
  restituzioni, oppure quattro raccolte senza restituzione, non la sbloccano.
- Libro di Ars Nouveau sul tappeto della Biblioteca: LEGGI contiene il richiamo a
  Palkia; PROVA UN INCANTESIMO fa levitare un gatto di carta tra scintille viola.
  La pausa ferma l'effetto; la sua conclusione e il cambio stanza lo eliminano.
  Gli enigmi non cambiano stato. Dialga e Giratina restano nelle letture esistenti.
- RIGIOCA azzera raccolte e restituzioni conservando nome e sblocco del gatto.

Questi casi sono coperti dalle suite `test_hub_extras`, `test_bia_things`,
`test_library_magic`, `test_object_barks` e dai controlli di salvataggio e
collisione. FPS, audio del gioco e leggibilità sulla scheda restano da misurare.

## 1. Avvio, comandi e salvataggio

Servono SDL2 (trovato con `pkg-config`) e `uv`: prima di compilare, `scripts/prebuild.py`
converte le risorse con `uv run ... tools/build_assets.py`.

```sh
pio run -e native -t exec              # compila e apre la finestra
pio run -e native -t exec -a --fresh   # parte dal prologo ignorando il salvataggio
```

| Tasto PC | Console | Uso |
|---|---|---|
| Frecce | D-pad | muoversi, scegliere |
| Z / Spazio | A | interagire, far avanzare il testo, confermare |
| X / Backspace | B | mostrare subito tutto il testo; indietro nei menu; cancellare una lettera nel nome |
| Invio / Esc | MENU | pausa nelle stanze; menu del gatto nel companion |
| Clic sinistro | pennino | companion (occhi del gatto) e tasti della tastiera del nome |
| Ctrl+1…6 | — | zoom della finestra (Ctrl+L / Ctrl+R ruotano la finestra: evitali) |

- All'avvio c'è sempre la schermata `tommi.exe` / `premi A`.
- Il LED della scheda compare come un **quadratino colorato in alto a destra**.
- Per interagire con oggetti e personaggi ci si mette accanto e si preme A.

**Salvataggio.** Il file è `save.bin` nella cartella da cui parte il programma. Con
`pio run` è la radice del repo (`tommi-exe/save.bin`, ignorato da git). Se lanci
direttamente `.pio/build/native/program`, fallo dalla radice del repo.
Il gioco salva quando entri in una stanza e ai `checkpoint` (enigmi risolti, Kuromi
presa, nome confermato, fine dell'epilogo). Chiudere la finestra **non** salva.

Per ricominciare da zero:

```sh
rm -f save.bin save.bin.tmp   # dalla radice del repo
```

`--fresh` non legge il salvataggio ma non lo protegge: alla prima stanza vera
(l'HUB dopo il prologo) lo sovrascrive. Se vuoi conservarne uno, copialo prima.

## 2. Percorso completo

Prima di ogni capitolo segna l'ora: la durata prevista va da 30 a 45 minuti in tutto.

### Prologo (buio, solo occhi)

- [ ] Testo SYSTEM con `ERRORE.` che trema, poi gli occhi si aprono.
- [ ] "Premi A se riesci a leggere": la battuta dopo deve arrivare naturale.
- [ ] Scelta `NO` / `NO`: prova il secondo ("Hai scelto l'altro no").
- [ ] Scelta `CHI SEI?` / `DOVE SONO?` / `WAIT WYM`: ne vedi solo una per partita.
- [ ] MENU qui **non** apre la pausa (è voluto).

### HUB, la Stanza di Mezzo (primo giro)

Mappa: porta in alto al centro, specchio e terminale in alto a destra, Bia sulla
panchina in alto a sinistra con cuscino e ciotola, tacche sul muro a sinistra,
pianta in basso a destra e alberello in basso a sinistra. Uscite: Biblioteca a
sinistra, Stazione a destra, Aula dalla porta 21.0.1, Osservatore in basso.

- [ ] Scena d'arrivo appena fai un passo.
- [ ] Porta: `0/4 MEMORIE RIPRISTINATE.`
- [ ] Passaggi destra e basso: "chiuso" con battuta del gatto.
- [ ] Bia: primo incontro e **bacino 1** (`SÌ` → cuore sopra Bia). Prova anche `NON ORA`
      in una seconda partita: dopo compare `BACINO?` nel suo menu.
- [ ] Menu di Bia: `COSA SUCCEDE?`, `IL GATTO?`, `CIAO`.
- [ ] Gatto: `PARLA` e `ACCAREZZA`.
- [ ] Oggetti, ognuno **due volte** (la seconda lettura cambia): ciotola, tacche,
      cuscino, pianta (la seconda volta parla Bia), specchio, terminale, alberello.
- [ ] Indizi del gatto qui: **ciotola** e **tacche** (2 di 6).

**Carezze (vale in tutte le stanze, il contatore è unico):** a ogni carezza una battuta a caso fra 16, senza ripetizioni;
alla **10ª** (e poi ogni tanto) il gatto si gira verso di te, chiude
gli occhi e fa le fusa (suono). Con 5 o più carezze c'è una riga in più nel finale.

### Memoria I — Biblioteca dei Nomi

- [ ] Scena d'arrivo col Bibliotecario (`SHHHH`), poi Bia va a leggere sul tappeto.
- [ ] Leggi registro accessi (un orario è una macchia), nota tecnica, i tre testimoni (A, B, C a
      metà stanza; il C fa parlare il Bibliotecario la prima volta) e l'orologio a palette sul
      terzo scaffale. L'ora si legge **solo guardando** l'orologio.
- [ ] Bibliotecario: `HO CAPITO.` (testimone, poi «Perché è impossibile?» con 4 motivi),
      `I NOMI?`, `IL GATTO?`, `IL REGISTRO?` (il menu scorre verso il basso).
- [ ] Sbaglia apposta due volte (anche testimone giusto con motivo sbagliato): la risposta è
      sempre la stessa e compare `CHIEDI AIUTO A BIA` (due livelli, nessuno dice chi mente).
- [ ] Scaffale dei nomi: titoli consumati, solo colori e altezze. Sfilando un libro il posto
      resta vuoto: guarda il legno scuro dietro. Si vede anche sopra un libro basso.
- [ ] Uno scambio sbagliato non dice niente; il clic arriva solo con tutti e cinque giusti.
- [ ] Istruzioni sul leggio: `SALTA ALLA FINE` perde l'indizio, `LEGGI TUTTO` no.
- [ ] Bia: `AIUTO` (prima dove guardare, poi il metodo), `COSA LEGGI?`, `COME VA?`.
      Nessun bacino in biblioteca (è giusto così).
- [ ] Salva e riapri a metà scaffale: l'ordine resta.
- [ ] Oggetti con seconda lettura: scaffale dei nomi, fermalibri, registro nero.
- [ ] Schedario: cassetti `T`, `B`, `G`.
- [ ] Indizi: **schedario `G`** e **fessura dei nomi restituiti** (4 di 6).
- [ ] Facoltativo: carrello dei libri → **segnalibro**.
- [ ] Dopo il sigillo: scena d'uscita del Bibliotecario quando esci a destra.
- [ ] Annota quanto tempo ci hai messo e dove ti sei bloccata: è l'enigma da tarare.

<details><summary>Soluzione</summary>

- Chi mente: **`B: L'OROLOGIAIA`** → **`MANCAVA LA CORRENTE`**. L'orologio a palette è fermo
  alle 09:12, ora del blackout; senza corrente la porta non si apre.
- Scaffale (da sinistra): **blu, rosso, nero, verde, giallo** = N A Y R U. Dalla partenza
  (rosso, blu, verde, giallo, nero) bastano tre scambi: posti 1-2, 3-5, 4-5.
  Sagome: basso-alto-alto-basso-alto. Nero fra blu e verde; nero e giallo non vicini; rosso e
  verde non vicini; blu a sinistra del rosso.
- Carrello: **`BREVE STORIA DEGLI OROLOGI`** → segnalibro.

</details>

### Interludio H1 (HUB)

- [ ] Rientrando, il simbolo del libro sopra la porta si accende; domanda del gatto
      con 4 risposte (`I GUESS` → "È quello che dice LEI").
- [ ] **Terminale G5**: Power Mac e GPU sono sempre nella stanza. Tra la memoria 1 e la 3
      il terminale racconta il mercatino; la seconda volta `GPU RILEVATE: 5`. Se lo salti, lo perdi.
- [ ] Menu di Bia cambia (`IL BIBLIOTECARIO?`); specchio e porta `1/4`.
- [ ] Il passaggio a destra ora porta alla Stazione.

### Memoria II — La stazione sotto la pioggia

- [ ] Arrivo del Clockkeeper ("Arrivederci!"); Bia va al banco del MERCATINO e parla di IdP.
- [ ] Clockkeeper: `ORDINA LE SCHEDE`, `GLI OROLOGI?`, `LA PIOGGIA?`, `LA BIBLIOTECA?` (scorrendo).
- [ ] Bia: `AIUTO`, `I MAC VECCHI?`.
- [ ] Oggetti con seconda lettura: terminale meteo, orologio destro, cartelli, panchina,
      distributore, pozzanghera, oggetti smarriti, tavolino. Più orologi sinistro e
      centrale (17:11), orario sul terzo palo, mercatino e cartellone di PoliNetwork.
- [ ] Collisioni: non si sale sugli orologi né si passa dietro pali, poster e orario (ci si
      ferma sotto, davanti ai tabelloni); i cartelli si leggono da lì. Il MERCATINO si tocca
      solo da davanti o di lato: da sopra ci si ferma prima della tenda. La pozzanghera sotto
      l'orologio di destra è acqua: ci si cammina sopra, e deve sembrare una pozzanghera.
- [ ] Indizi: **pozzanghera** e **oggetti smarriti** (6 di 6).
- [ ] Schede (quattro, una per treno): il retro della pioggia è illeggibile e il Clockkeeper
      dice che «la stazione se lo ricorda». Prova a trovare l'orario da solo. La fila si
      controlla solo quando è completa; sbaglia
      due volte e compare `CHIEDI AIUTO A BIA`. I due aiuti dicono da dove partire e come
      ragionare, mai i posti.
- [ ] Dopo le schede il Clockkeeper spiega gli orologi senza numeri e il primo argomento del
      suo menu diventa `CARICA GLI OROLOGI`.
- [ ] Girare un orologio dice solo l'ora («Le lancette segnano…»), mai se è giusta. Anche
      sulla posizione giusta non succede niente finché non si carica.
- [ ] `CARICA GLI OROLOGI` con una posizione sbagliata: sempre le stesse parole («Il tempo non
      è d'accordo.»), le lancette restano dove sono.
- [ ] Prova a risolverli **senza aiuto**, guardando la stanza. Annota quanto ci metti.
- [ ] Aiuto di Bia sugli orologi: il primo dice dove guardare, il secondo (anche in una
      conversazione dopo) il metodo. Nessuno dei due deve contenere un'ora.
- [ ] Chiudi il gioco a metà degli orologi (dopo un `LASCIA`): riaprendo, le lancette sono dove
      le avevi lasciate.
- [ ] Soluzione: le lancette scattano insieme, la pioggia si attenua, l'orologio di mezzo
      riparte, compare il disegno; `GUARDA MEGLIO` mostra il cuore sul retro. **Bacino 2**
      subito dopo.
- [ ] Facoltativo: biglietteria → **biglietto**.
- [ ] Uscita: tornando verso sinistra arriva il treno con le porte animate, poi l'HUB.
- [ ] **Kuromi**: dopo il treno torna in Stazione: sul tavolino c'è Kuromi → `PRENDILA`
      (salva subito). Si può fare fino all'apertura della porta.

<details><summary>Soluzione</summary>

- Schede: **`STUDYQUEST` → `LA PIOGGIA` → `FASTWEB HACK` → `IL DISEGNO DEL GATTO`**
  (nel gioco si scelgono le prime tre; il disegno va in fondo da solo). Indizi: i tre retri
  leggibili e l'**orario sul terzo palo** (sole, pioggia, pioggia, sole): la pioggia è arrivata
  fradicia, quindi seconda o terza; da terza i retri non tornano.
- Orologi: l'indizio è la **pozzanghera sotto l'orologio di destra**. Riflette un quadrante
  capovolto (gancio in basso): raddrizzato segna **le otto e undici**. Quello di mezzo ha
  ragione e resta sulle **cinque**; quello di sinistra fa il dispetto opposto intorno al mezzo:
  **le due**. Dalla partenza: sinistra 5 volte `AVANTI`, destra 4 volte `AVANTI`, mezzo
  fermo; poi `CARICA GLI OROLOGI` dal Clockkeeper.
- Biglietteria: **`17:11`** (l'orologio fermo). `25:00` ha una battuta di Bia.

</details>

### Memoria — L'Aula (porta in alto a sinistra dell'HUB, dopo la Stazione)

- [ ] Arrivo: Bia dice «Ti aspetto lì.» e va in penultima fila, davanti al banco centrale a destra (non dice più
      «Io mi metto di lato. Come quel giorno, kind of.»).
- [ ] Parete di fondo: finestra al tramonto nell'angolo sinistro, poster blu di PoliNetwork
      leggibile a destra del proiettore. Ai lati della stanza solo buio: niente sporge.
- [ ] Poster: si legge da sotto, guardando in alto (battuta del QR).
- [ ] Al banco 3R: Bia lo raggiunge, gli prende la mano, poche frasi; cuore sopra di lei
      con «Mwah.», poi il gatto: «Non ho visto niente.» Nessuno si siede.
- [ ] Dopo il sigillo: se nell'HUB l'avevi già incontrata, Bia torna a seguirti.

<details><summary>Soluzione</summary>

- PC in ordine: **2L, 2R, 4R, 4L, 1L, 1R, 3R, 3L**; poi stai accanto al banco **3R**.

</details>

### Interludio H2 e H3 (HUB)

- [ ] Simbolo dell'orologio acceso; il gatto chiede di rivedere il disegno:
      prova `MOSTRALO` (abilita una battuta nel companion).
- [ ] Specchio: `PICCOLO. SCURO. FA IL MUSO.`; porta `2/4`; menu di Bia con `IL DISEGNO?`
      e `BACINO?` se il 2 è stato rimandato.
- [ ] Vicino al passaggio in basso: spiffero freddo e scelta del gatto.

### Memoria III — L'Osservatorio

- [ ] Arrivo: la musica si ferma e riparte due volte (voluto), poi l'occhio parla.
- [ ] **Scelta `FIDATI DI BIA` / `DUBITA DI BIA`**: annota quale scegli, cambia una
      riga di Bia nel finale ("Grazie per esserti fidato" / "hai fatto bene a dubitare").
- [ ] Observer: `CHI SEI?`, `PERCHÉ ACCUSI BIA?`. Bia accanto alla sedia: `AIUTO`,
      `SEI UN'INTRUSA?`.
- [ ] Oggetti con seconda lettura: occhio, monitor piccoli (due punti), cavi, armadio
      NAYRU (adesivi), pirata, mele.
- [ ] **Griglia del mana** (pavimento a sinistra): prova a risolverla senza aiuti. Nessuna
      piastrella si illumina finché non è tutto giusto: è voluto. Annota quanto ci metti, se
      hai notato da sola il led di NAYRU e il bollino rosso, e quanti giri hai fatto.
- [ ] La piastrella accanto a NAYRU è avvitata e non gira.
- [ ] Aiuti di Bia sulla griglia: il primo dice dove guardare, il secondo il metodo.
      Controlla che nessuno dei due ti dia la soluzione.
- [ ] Monitor della scrivania: guarda gli schermi da vicino (quadratini). `RICOSTRUISCI`:
      sbaglia due volte apposta → compare `CHIEDI AIUTO A BIA`; l'errore non dice quale
      monitor era sbagliato. Soluzione → **LED rosso**, confronto tra l'occhio dell'Observer e quello del gatto, **bacino 3**.
- [ ] Salva e chiudi a metà griglia: riaprendo le piastrelle sono come le avevi lasciate.
- [ ] Facoltativo, solo dopo l'enigma: terminale a destra (registro accessi).
- [ ] Uscendo dall'alto: battuta "Ci vediamo alla porta". L'occhio resta aperto dopo la soluzione e al rientro, salvo i normali battiti di palpebra.
- [ ] A rivolto verso uno spazio vuoto non fa rispondere Bia alle spalle di Tommi; girandosi verso di lei, da vicino, si può parlarle.

<details><summary>Soluzione</summary>

- Griglia: regole negli adesivi di NAYRU. Il led lampeggia **9** volte: al massimo 9
  piastrelle bagnate, la prima compresa. Il bollino **rosso** (DIN) resta asciutto.
  Rete: NAYRU → (3,0) avvitata → su in (2,0) → a destra nella T di (2,1), che apre un tappo
  in giù (3,1) e sale in (1,1) → a destra nella T di (1,2), che apre un tappo in su (0,2) →
  (1,3) → su in (0,3) → occhio. Le altre sei piastrelle non contano.
  Quarti di giro dalla partenza: `0_2:2 0_3:2 1_1:2 1_2:3 1_3:2 2_0:2 2_1:3 3_1:2`.
- Registro: **TOMMI**, **NAYRU**, **IL GATTO** (cinque quadratini, cinque quadratini,
  nessuno: chi non ha un nome).
- Registro accessi: **`VIOLA`** (prova anche le altre, hanno battute).

</details>

### Porta, finale, nome, epilogo

- [ ] HUB dopo il quarto sigillo: il gatto si sposta davanti alla porta, specchio
      `ENTITÀ SENZA NOME`, tacche "ho smesso di aggiungerle".
- [ ] Porta: `4/4 MEMORIE RIPRISTINATE`, poi `APRI LA PORTA` / `PARLA CON BIA`.
      `PARLA CON BIA` recupera un bacino rimandato alla volta: riparla per il successivo.
- [ ] Finale nel buio, in silenzio. Scelta `PERCHÉ?` / `ERA TUTTO FINTO?` / `WTF`.
- [ ] Righe condizionali da verificare con quello che hai fatto:
  - registro letto → "Magari la prossima volta";
  - almeno 3 indizi → "spazi vuoti", tutti e 6 → "Tutti quanti";
  - almeno 5 carezze → "accarezzasse un gatto maleducato";
  - fiducia/dubbio → riga di Bia;
  - Kuromi presa → compare il disegno di Kuromi.
- [ ] `NON ANCORA` fa aspettare il gatto e ripete la domanda.
- [ ] Tastiera del nome (tasti o clic sui tasti a schermo): massimo 10 caratteri,
      `SPAZIO`, `CANC`, `FATTO`; B cancella. Nome vuoto o solo spazi → suono d'errore.
- [ ] `MODIFICA` torna alla tastiera; `CONFERMA` registra il nome.
- [ ] Biglietto preso → `BIGLIETTO CONVALIDATO. PASSEGGERO: <nome>`.
- [ ] Epilogo: con **tutti e 3 i bacini** compare `SEGRETO TROVATO — TUTTI I BACINI
      RACCOLTI` e il bacino bonus.
- [ ] Schermata `BUON COMPLEANNO, TOMMI ♡`; dopo 2 secondi `MODALITÀ COMPANION SBLOCCATA`,
      A per proseguire.

### Companion

- [ ] Occhi grandi e centrati, arancione vivo, pupilla con due riflessi, naso grigio quasi nero arrotondato
      con bordo grigio sotto gli occhi, senza bocca né baffi; ogni tanto il battito lento dei gatti.
- [ ] Dialogo del gatto: contorno arancione frastagliato con impronte a quattro dita inclinate e cuscinetto a tre lobi; bacini di Bia: cuoricini rosa.
      Battute su pioggia e mana: bordi blu con gocce e viola con rombi. Testo e ritratti restano leggibili,
      anche con il riquadro in alto; una battuta neutra non conserva il bordo precedente.
- [ ] Logo PoliNetwork: targa appesa sopra la scrivania dell'HUB, targa sulla parete est della Biblioteca
      (sotto il varco), foglio col nastro tra i monitor e lo schermo dell'Observer, cartellone della Stazione
      e poster blu dell'Aula. Esamina ognuno: riferimenti al video di Tommi e a «Entra nel team IT… Link in bio!».
      Panca, carrello e FARORE non parlano più di PoliNetwork.
- [ ] Nell'avventura: Bia viola, Bibliotecario pergamena con libri, Clockkeeper azzurro con orologi gialli,
      Observer verde acqua e SYSTEM azzurro chiaro. Il gatto usa le stesse impronte del companion.
- [ ] A = il gatto dice una frase a caso. B = carezza: occhi chiusi ad archetto all'insù, fusa.
      Sinistra/destra = guarda.
- [ ] **Tap breve ovunque** = A al rilascio: parla o conferma la scelta selezionata.
      Tenere il dito appoggiato e poi alzarlo non deve aprire un dialogo.
- [ ] **Dito appoggiato** = le pupille seguono il dito a destra, sinistra, su e giù.
      Sulla scheda provare anche i bordi, per verificare la correzione dell'asse X.
- [ ] **Avanti e indietro sugli occhi** = una carezza, occhi chiusi e fusa.
      Alle carezze 10, 50, 100 e 255 un commento.
- [ ] **Due giri attorno al centro**, in entrambi i versi = spirali, senza contare carezze.
      Dopo una carezza, altri giri nello stesso contatto non devono attivare le spirali:
      alzare il dito e ricominciare permette di cambiare gesto. Il rilascio non vale come A.
- [ ] Otto tap rapidi lo fanno imbronciare; la battuta aspetta la fine del dialogo corrente.
- [ ] **17 volte giù in fretta** (entro 10 secondi): gli occhi sfumano sul viola e tornano
      arancioni, poi una frase strana.
- [ ] La battuta dopo la sfumatura ha bordo e impronte che continuano arancione–viola–arancione
      ogni tre secondi, anche a testo completo. A chiude; la battuta normale successiva torna al bordo fermo.
- [ ] MENU: `PARLA`, `BIA` → `CHIEDI UN BACINO`, `MEMORIE`, poi scorrendo `TORNA NEL GIOCO`,
      `AUDIO`, `RIGIOCA`, `CHIUDI`. `TORNA NEL GIOCO` porta nella stanza centrale; la porta
      grande riporta dal gatto.
- [ ] `MEMORIE` elenca solo ciò che hai raccolto (post-it, Kuromi, segnalibro, biglietto).
- [ ] Senza tasti non si addormenta subito: si guarda in giro, segue un moscerino,
      sonnecchia qualche secondo. Dopo 8 minuti è assonnato, dopo 10 dorme con le "z";
      un tasto o un tocco lo svegliano senza rispondere alle scelte rimaste aperte.
- [ ] Chiudi e riapri: dopo `premi A` si torna dritti al companion.
- [ ] `RIGIOCA`: riparte dal prologo, nella tastiera del nome c'è già il nome scelto,
      l'audio resta com'era. Se chiudi a metà della replay, riapri nella storia.

## 3. Cosa giudicare a occhio e a orecchio

Per ogni capitolo:

- [ ] **Ritmo**: dialoghi troppo lunghi o battute che si trascinano? Pause `{p:…}` giuste?
- [ ] **Leggibilità**: righe che vanno a capo male, pagine del box tagliate, testo sopra
      le immagini, accenti e simboli (`♡`, `—`, `…`) visibili.
- [ ] **Dove andare**: dopo ogni sigillo è chiaro qual è il prossimo passaggio?
      Gli oggetti si trovano senza tentativi a caso?
- [ ] **Musica**: HUB calma, Biblioteca e Stazione "memory", Osservatorio inquietante,
      finale muto. Volume delle voci a lettere, suoni di scelta, bacino, fusa.
- [ ] **LED**: quadratino viola in alto a destra quando parla Bia, rosso nella
      rivelazione dell'Osservatorio, spento altrimenti.
- [ ] **Pausa (MENU)**: si apre anche a metà dialogo o durante una scelta; la storia e le
      animazioni restano ferme; `RIPRENDI` o MENU per tornare.
  - `OGGETTI`: "Non hai ancora raccolto niente." all'inizio; poi `POST-IT ROSA`,
    `KUROMI`, `SEGNALIBRO`, `BIGLIETTO` con immagine o descrizione; A o B indietro.
  - `AUDIO: ATTIVO` / `AUDIO: SPENTO`: cambia subito e resta dopo la riapertura.
- [ ] **Salva e riprendi**: almeno una volta per capitolo chiudi la finestra subito dopo
      un checkpoint (sigillo, Kuromi, cambio stanza) e riapri. Devi trovarti all'ingresso
      dell'ultima stanza con tutto quello che avevi; le scene già viste non si ripetono.
- [ ] **Scenografie**: simboli sopra la porta che si accendono, registro della biblioteca
      dopo il sigillo, pioggia/orologio/treno, occhio e monitor.

## 4. Come segnalarmi un problema

Per ogni problema scrivi una riga così:

```text
[stanza] cosa c'era a schermo (testo esatto o personaggio) → cosa hai premuto → cosa è successo / cosa ti aspettavi
```

Esempio: `[STAZIONE] tavolino dopo il treno, "Il tavolino è vuoto." → A → mi aspettavo Kuromi`.

- Se è un testo: copia la frase così com'è, anche solo l'inizio.
- Se è grafico: uno screenshot della finestra.
- Se il gioco si blocca o si chiude: copia le ultime righe del terminale da cui l'hai
  lanciato (lì finiscono i messaggi come `salvataggio non riuscito`).
- Se dipende dal salvataggio: tieni da parte una copia di `save.bin` in quel momento.
- Segna anche quanto tempo hai impiegato per capitolo.
