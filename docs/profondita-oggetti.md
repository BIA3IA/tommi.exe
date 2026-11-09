# Basi e profondità degli oggetti alti

## Problema e comportamento

Prima, `tree_collision` occupava tutti i 32×48 pixel dell'albero, chioma compresa.
Anche altri mobili bloccavano la loro intera immagine. Inoltre, il renderer
ordinava per piedi soltanto gli attori: tutti i mobili erano già sullo sfondo,
quindi un personaggio finiva disegnato sopra il mobile anche passando dietro.

Ora si distinguono la base sul pavimento e l'altezza visiva. La chioma o lo
schienale possono coprire un attore senza bloccarne i piedi. Il vaso, il banco e
le altre basi continuano a impedire il passaggio.

## Implementazione

- `RoomScene::draw_objects(canvas, min_y, max_y)` disegna i mobili la cui base è
  nell'intervallo semiaperto `[min_y, max_y)`. Il renderer lo chiama tra gli attori
  già ordinati per piedi, senza allocazioni dinamiche. A pari profondità il
  mobile viene prima dell'attore.
- Gli elementi a pavimento, pareti, ombre, cavi, acqua e tappeti restano nello
  sfondo. I mobili hanno un passaggio dedicato in ciascuna scenografia.
- `draw_actor_overlay` tiene gli occhi chiusi del gatto durante le fusa insieme
  al corpo: anche questo dettaglio viene coperto dalla chioma.
- Dialoghi, scelte, pioggia e altri effetti di interfaccia restano nel loro
  passaggio finale.

| Mobile | Collisione precedente | Base corretta, x/y/larghezza/altezza |
|---|---|---|
| Albero HUB | 144 / 236 / 32 / 48 | 144 / 268 / 32 / 16 |
| Pianta HUB | 416 / 248 / 32 / 8 più tile solido | 416 / 270 / 32 / 12 |
| G5 HUB | 416 / 64 / 32 / 32 | 416 / 80 / 32 / 16 |
| Scrivania HUB | 304 / 48 / 64 / 40 | 304 / 64 / 64 / 24 |
| Schedario Biblioteca | 352 / 192 / 32 / 64 | 352 / 224 / 32 / 32 |
| Panchina Stazione | due tile solidi in altezza | tile inferiore, 32 / 128 / 32 / 32 |
| Oggetti smarriti | 32 / 204 / 64 / 52 | 32 / 224 / 64 / 32 |
| Cartellone Stazione | 128 / 136 / 80 / 48 | 128 / 168 / 80 / 16 |
| Bancarella | 320 / 176 / 96 / 74 | 320 / 218 / 96 / 32 |
| Sedia Osservatore | 216 / 148 / 48 / 48 | 216 / 180 / 48 / 16 |

Rimosso anche il rettangolo che chiudeva tutta la fila dietro gli orologi della
Stazione: restano solidi i quattro piedi della pensilina. Il limite oltre la
linea gialla e le rotaie restano invalicabili.

I banchi dell'Aula e gli altri mobili già dotati di base mantengono le loro
collisioni; ora rispettano l'ordine di profondità. Gli arredi addossati ai muri
non aprono passaggi dentro le pareti. Uscite, spawn, enigmi, flag e contatori
salvati mantengono gli identificatori precedenti.

## Regressioni

`test_prop_depth` attraversa nove passaggi sotto le parti alte e verifica che
il vaso resti solido. Confronta i pixel di scena per chi sta davanti e dietro,
include Tommi, Bia, gatto e fusa, ed esegue lo stesso rendering a schermo intero
e a fasce da 32/64 righe. Le prove originali fallivano prima della correzione.

I test di collisione precedenti sono stati aggiornati per verificare la base
fisica, mantenendo le prove contro i mobili e aggiungendo i passaggi dietro.
I renderer isolati dei test compongono ora sfondo e mobili, come fa la scena.

Frame e log di verifica sono sotto `/tmp/tommi-depth-frames` e
`/tmp/tommi-depth-*.log`. I nuovi FPS sulla scheda e l'effetto del montaggio
fisico della scocca restano da misurare; la correzione non aggiunge buffer a
schermo intero né allarga lo stato salvato.

## Verifica finale

- **414/414 test C++ passati**, compresa la partita completa e i sei nuovi test
  di profondità; **209/209 test Python passati**.
- Build `native`, `esp32` e `esp32_usb` riuscite; `git diff --check` pulito.
- Ispezionati i frame di Tommi dietro l'albero, schedario, banco dell'Aula e
  cartellone della Stazione. Rendering identico a schermo intero e a fasce.
- Il build native mostra il warning già presente in LovyanGFX/SDL su
  `frame_rotation` (`-Wsequence-point`), documentato anche nei log precedenti
  sotto `art_src/aula/verification/native.log`. Nessuna modifica alla dipendenza.
- Firmware USB caricato sulla scheda: hash verificato, avvio confermato dal log
  seriale e finestra comandi riaperta con la porta fisica aperta. Scritta solo
  la partizione applicazione: NVS, preferenza audio spenta e progressi conservati.
  LED RGB posteriore ancora disabilitato.
- Revisione del diff: verificati intervalli di profondità e parità dei piedi,
  trasparenze, dettagli degli attori, limiti dei passaggi, basi solide e
  assenza di cambiamenti ai formati salvati. Nessun problema ulteriore rilevato.

Log: `/tmp/tommi-depth-full-tests.log`, `/tmp/tommi-depth-python.log`,
`/tmp/tommi-depth-builds.log`, `/tmp/tommi-depth-upload.log`,
`/tmp/tommi-depth-boot.log`.

## Handoff

Branch suggerito: `fix/tall-prop-depth`.

Commit suggerito:
`fix(render): use floor footprints and depth sorting for tall props`.

Titolo PR suggerito: `Permette di passare dietro gli oggetti alti`.

Descrizione PR pronta:

```text
L'albero e altri mobili bloccavano l'intera immagine, mentre i personaggi
venivano sempre disegnati sopra gli arredi. Le collisioni ora seguono soltanto
le basi a pavimento; i mobili sono intercalati agli attori secondo la posizione
dei piedi, anche per i dettagli degli occhi del gatto durante le fusa.

Aggiorna le scenografie delle cinque stanze e mantiene basi solide, interazioni,
limiti della banchina e compatibilità dei salvataggi. Include regressioni di
movimento, occlusione davanti/dietro e rendering identico a fasce.

Verifica: 414 test C++ e 209 Python passati; build native e dei due profili ESP32
riuscite, frame ispezionati e diff pulito. Firmware caricato sulla scheda con
verifica hash e avvio riusciti. FPS fisici dopo la modifica ancora da misurare;
warning preesistente nella dipendenza LovyanGFX/SDL nel build native.
```

Modifiche lasciate nella working tree. Nessun commit, push o PR eseguito.
