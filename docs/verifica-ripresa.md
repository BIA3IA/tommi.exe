# Ripresa del 6 novembre 2026

Questa passata completa le correzioni all'aula e all'angolo hardware del HUB e
rimuove due incoerenze emerse nella revisione degli agenti.

- L'aula ha quattro file con tre banchi e PC per lato: 24 postazioni distinte.
  Gli otto PC contrassegnati accanto al corridoio mantengono l'enigma esistente;
  gli altri sedici sono scollegati e rispondono senza modificarne il progresso.
  Gli hotspot corrispondono ai singoli banchi. Bianca parte a `(264,280)`, con
  l'intero sprite nel corridoio, e tutti i controlli sono raggiungibili camminando.
- Le camminate narrative cercano un percorso su una griglia da 16 px e verificano
  l'intera impronta dei piedi lungo ciascun segmento. Prima, i passaggi da 24 px
  venivano scartati dalla griglia da 32 px e il ripiego attraversava i mobili.
  Le destinazioni irraggiungibili ora vengono rifiutate. Corretto anche il punto
  iniziale del follower nella stazione, che interferiva con la panchina.
- Il HUB non mostra più la finestra e non conserva una sua interazione invisibile.
  Il Power Mac ha un frontale riconoscibile; quattro GPU sono distribuite vicino
  al case, con collisioni individuali. Il vecchio flag della finestra conserva
  il proprio ID per i salvataggi.
- La biblioteca parte davvero in ordine alfabetico `A N R U Y`, coerente con
  YOGA PER GATTI INESISTENTI e la soluzione NAYRU. Gli ID dei libri e i progressi
  già salvati rimangono invariati. Aggiornati soluzione giocata, salvataggio
  intermedio, visualizzazione dei dorsi e documentazione.

La sequenza dell'aula mantiene gli indizi distribuiti, la verifica soltanto dopo
otto attivazioni distinte e gli aiuti che spiegano il metodo senza elencare la
soluzione. Nessuna dipendenza o immagine di gioco nuova è stata aggiunta.

## Verifica

- Suite completa PlatformIO: **356/356 test C++ passati**, nessun test saltato;
  include il viaggio dal prologo al companion, i nuovi percorsi e i salvataggi.
- Pipeline Python: **203/203 test passati**.
- Build native e ESP32 riuscite. RAM ESP32: **55.536 / 327.680 byte (16,9%)**;
  Flash: **1.145.405 / 3.145.728 byte (36,4%)**.
- Rendering delle scene controllato visivamente; parità a fasce da 32/64 px e
  fotogramma intero verificata dai test, inclusi tutti i 256 stati dei PC.
- Revisione avversariale degli agenti conclusa senza ulteriori blocchi confermati.
  `git diff --check` riuscito.

Comandi dalla radice, con build separata:

```sh
TOMMI_FRAMES=/tmp/tommi-resume-final-frames PLATFORMIO_RUN_JOBS=2 PLATFORMIO_BUILD_DIR=/tmp/tommi-root-current-build pio test -e test
uv run --project tools python -m pytest tools/tests
PLATFORMIO_RUN_JOBS=1 PLATFORMIO_BUILD_DIR=/tmp/tommi-root-current-build pio run -e native -e esp32 -j 1
git diff --check
```

La prima build concorrente è stata interrotta con segnale SIGTERM durante la
compilazione ESP32, senza errore del compilatore; la ripetizione a un solo job è
riuscita. La compilazione nativa iniziale segnala il warning già presente
`-Wsequence-point` in LovyanGFX `Panel_sdl.inl:116`; nessun warning nei sorgenti
del progetto. La verifica Python è stata eseguita da `tools/` con
`uv run python -m pytest`.

Log e immagini sono in
[`art_src/verification/resume-2026-11-06/`](../art_src/verification/resume-2026-11-06/):
[aula](../art_src/verification/resume-2026-11-06/aula.png),
[PC accesi](../art_src/verification/resume-2026-11-06/aula_pc_accesi.png),
[HUB](../art_src/verification/resume-2026-11-06/hub.png),
[hardware](../art_src/verification/resume-2026-11-06/g5_gpu.png).

## Limiti e lavoro restante

La difficoltà e la durata richiedono una partita umana. Audio, display, FPS e
consumo di stack complessivo sul dispositivo fisico non sono stati misurati.
La funzione di ricerca usa un frame di stack compilato di 2.480 byte sull'ESP32,
verificato nell'object file; questo dato non misura il picco dell'intera chiamata.
L'apparizione dell'anello nello specchio resta una scena prevista dal piano,
ancora da implementare. Non è stata rimossa una scena già funzionante insieme
alla finestra.

## Testo pronto per la revisione

Branch suggerito: `fix/aula-hub-movement`

Conventional Commit suggerito:
`fix(game): align classroom layout and route Bia around furniture`

Titolo PR suggerito: `Corregge aula, HUB e percorsi di Bianca`

Descrizione PR pronta da incollare:

```text
L'aula mostra 24 postazioni con otto PC contrassegnati per l'enigma e sedici
scollegati; ogni interazione corrisponde al proprio banco. Bianca occupa il
corridoio e le camminate narrative percorrono gli spazi liberi tra i mobili,
anche nei passaggi più stretti di un tile.

Rimuove la finestra del HUB e la sua interazione, rende riconoscibile il G5 e
distribuisce quattro GPU con collisioni individuali. Corregge inoltre l'ordine
alfabetico iniziale della biblioteca dopo la rinomina NAYRU, mantenendo gli ID
dei salvataggi e la soluzione dedotta dagli indizi.

Verifica: 356 test C++ e 203 Python passati; build PC/ESP32 riuscite; rendering
ispezionato e verificato a fasce; git diff --check pulito. Flash ESP32 36,4%.
Prestazioni hardware e difficoltà restano da valutare con un playtest fisico.
```

Working tree disponibile per la revisione. Nessun commit, push, creazione di PR,
merge, cambio di branch o deploy eseguito durante questa passata.
