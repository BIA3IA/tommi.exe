# Extra approvati: consegna del 7 novembre 2026

Completato il lavoro interrotto su anello, riflesso, luci e ricordi facoltativi,
conservando le modifiche parziali presenti all'inizio della sessione.

- **Anello nello specchio:** compare una sola volta al rientro dall'Osservatore
  dopo tutti e quattro i sigilli, anche con Bia ancora in arrivo. Oscuramento e
  suono accompagnano l'apparizione. Il flag salvato impedisce la ripetizione.
- **Halloween e Natale:** alla seconda lettura dello specchio dopo la prima
  memoria compare il trucco da scheletro; l'alberello ha luci a cubetti animate,
  una collisione e un percorso libero intorno. Durante i riflessi il testo resta
  in basso, lasciando visibile lo specchio.
- **Oggetti dimenticati:** occhiali in Biblioteca, caricabatterie in Stazione,
  borraccia nell'Aula e tessera nell'Osservatore. Si possono lasciare, raccogliere
  e restituire parlando a Bia in qualunque stanza. Raccolte e restituzioni sono
  salvate separatamente; la restituzione non si ripete. Quattro restituzioni
  aggiungono una breve battuta al finale, senza cambiare i sigilli.
- **Libro Art Nouveau:** volume visibile e interattivo sul tappeto della
  Biblioteca, con lettura, incantesimo e chiusura. L'incantesimo evoca un gatto
  di carta con scintille di mana; la lettura contiene il richiamo a Palkia,
  affiancando quelli già presenti a Dialga e Giratina.
- **Riletture:** alberello e libro hanno quattro varianti ciascuno, pescate
  senza ripetizioni fino a esaurimento del mazzo. Le varianti del libro mantengono
  il menu delle azioni.

La pausa ferma gli effetti; cambio stanza e conclusione delle scene eliminano
quelli temporanei. Il replay azzera gli extra conservando nome e sblocco del
gatto. I flag sono aggiunti in coda e il formato dei salvataggi resta invariato.
Nessuna dipendenza nuova: immagini ed effetti usano le primitive del canvas.

## Verifiche finali

| Controllo | Risultato |
| --- | --- |
| Suite C++ completa, con `TOMMI_FRAMES` | **403/403 passati**, nessun salto |
| Suite Python | **204/204 passati** |
| Build PC e ESP32 | Entrambe riuscite |
| ESP32 Flash | **1.168.209 / 3.145.728 byte, 37,1%** |
| ESP32 RAM statica | **55.712 / 327.680 byte, 17,0%** |
| `git diff --check` | Riuscito |

I test comprendono il viaggio completo, interazioni A raggiunte camminando,
raccolte e restituzioni, salvataggi intermedi, bonus con zero/tre/quattro
restituzioni, replay, pausa e termine degli effetti. Il rendering è confrontato
fra fotogramma intero e fasce da 32/64 px, inclusi tutti i 16 stati degli oggetti.
Il nuovo test del salvataggio verifica anche tutti i flag e contatori attivi
insieme, entro il buffer esistente.

La prima suite completa ha individuato assunzioni superate nei test: i piccoli
oggetti sul pavimento venivano trattati come mobili solidi e alcuni percorsi
rettilinei passavano attraverso il nuovo alberello. I controlli sui mobili e sul
follower sono conservati; aggiunti controlli espliciti di attraversamento e
interazione per gli oggetti a terra e un percorso effettivo intorno all'albero.
Una regressione visiva inizialmente rossa ha inoltre confermato che i dialoghi
in alto coprivano lo specchio; la correzione li colloca in basso durante gli effetti.

Comandi finali dalla radice:

```sh
TOMMI_FRAMES=/tmp/tommi-extras-final-frames PLATFORMIO_RUN_JOBS=2 PLATFORMIO_BUILD_DIR=/tmp/tommi-root-current-build pio test -e test
uv run --project tools python -m pytest tools/tests
PLATFORMIO_RUN_JOBS=2 PLATFORMIO_BUILD_DIR=/tmp/tommi-root-current-build pio run -e native -e esp32 -j 2
git diff --check
```

La suite Python è stata eseguita da `tools/` con `uv run python -m pytest`.
La compilazione iniziale ha riportato il warning già presente di LovyanGFX
`Panel_sdl.inl:116`; nessun warning nuovo nei sorgenti del progetto.

Log e immagini ispezionate sono in
[`art_src/verification/extras-2026-11-07/`](../art_src/verification/extras-2026-11-07/).
Immagini principali: [anello](../art_src/verification/extras-2026-11-07/anello.png),
[Halloween](../art_src/verification/extras-2026-11-07/halloween.png),
[alberello](../art_src/verification/extras-2026-11-07/alberello.png),
[incantesimo](../art_src/verification/extras-2026-11-07/incantesimo.png).

La partita completa di Bia era già stata svolta. FPS, audio e leggibilità sulla
scheda fisica non sono stati misurati durante questa sessione. L'espansione del
companion con Wi-Fi e Bluetooth rimane il lavoro successivo concordato.

## Suggerimenti per la revisione

Branch: `feat/story-extras`

Conventional Commit:
`feat(game): add optional keepsakes and mirror apparition`

Titolo PR: `Completa anello, ricordi facoltativi e libro di incantesimi`

Descrizione pronta da incollare:

```text
Al ritorno nell'HUB dopo il quarto sigillo compare un anello dorato nello
specchio. Aggiunge il riflesso di Halloween e l'alberello con luci animate,
garantendo che i dialoghi lascino visibili gli effetti.

Quattro oggetti dimenticati possono essere raccolti e restituiti a Bia per
una battuta bonus nel finale. Un libro Art Nouveau in Biblioteca evoca un
gatto di carta. Gli extra sono facoltativi, si salvano e non risolvono gli
enigmi. Alberello e libro variano le riletture mantenendo le azioni disponibili.

Verifica: 403 test C++, 204 Python, build PC/ESP32 riuscite, rendering a fasce
verificato e immagini ispezionate. Flash ESP32 37,1%; prova hardware non eseguita.
```

Modifiche disponibili nella working tree. Nessun commit, push, PR, merge,
cambio di branch o deploy eseguito durante questa sessione.
