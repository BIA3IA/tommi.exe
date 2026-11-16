# Scocca di TOMMI.exe

Scocca per la scheda E32R40T con display da 4", sette switch MX e supporto da
scrivania. I gusci si chiudono con sei viti; batteria, speaker e prolunga USB
stanno nel posteriore.

![Console assemblata](preview/isometrica.png)

Il modello misura circa 218 × 104,2 × 23,7 mm, orecchie comprese. Il corpo è
218 × 84 mm; il piano di giunzione è a 9,5 mm dal fronte. Il supporto misura
circa 100 × 54,4 × 55,2 mm e tiene la console a 65°.

## File della cartella

| File o cartella | Uso |
|---|---|
| `out/*.stl` | Pezzi già orientati per la stampa |
| `out/*.3mf` | Frontale e keycap con le parti colorate allineate |
| `out/*.step` | Modelli CAD dei singoli pezzi, per misure e modifiche |
| `out/console_assemblata.step` | Frontale, posteriore e fermo USB assemblati |
| `case.py` | Geometria della scocca, supporto, provini e controlli degli ingombri |
| `tasti.py` | Keycap, legende e provino degli steli |
| `render.py`, `preview/` | Generatore e immagini delle viste di montaggio |
| `tests/` | Test di esportazione, sede USB e anteprime |
| `pyproject.toml`, `uv.lock` | Dipendenze e comandi Python |

## Prima di stampare

Il CAD controlla gli ingombri impostati in `case.py`. Confrontarli con i
componenti reali prima di stampare i gusci:

| Componente | Misura prevista nel modello | Da verificare |
|---|---|---|
| Batteria | 65 × 35 × 10 mm | Dimensioni della cella con protezione, spinotto e polarità |
| Altoparlante | 22 × 16 × 7 mm | Scatoletta, posizione del foro e innesto nei dentini |
| Interruttore KCD11 | Foro 13 × 9 mm, spazio interno profondo 21 mm | Corpo, terminali e scatto sulla parete |
| Switch MX | Foro 14 × 14 mm su placca da 1,5 mm | Scatto dello switch e innesto dei keycap |
| Prolunga USB-C | Terminali misurati 27 × 13 × 6,5 mm, cavo morbido da 10 cm | Pieghe e montaggio del cavo intero |

Batteria e altoparlante hanno ancora quote da confermare. Per la batteria è
previsto biadesivo spesso al massimo 0,5 mm: con le quote attuali resta circa
1 mm dai componenti sul retro del PCB.

## Cosa stampare

Stampare prima i tre provini, poi i pezzi della console.

| File in `out/` | Quantità | Uso |
|---|---:|---|
| `provino.stl` | 1 | Foro MX, viti M3 e foro dell'interruttore |
| `provino_tasti.stl` | 1 | Tre giochi diversi per la croce degli steli |
| `provino_usb.stl` | 1 | Sede della presa USB, da provare con il fermo |
| `frontale.stl` | 1 | Guscio frontale, faccia esterna sul piatto |
| `posteriore.stl` | 1 | Guscio posteriore, retro sul piatto |
| `supporto.stl` | 1 | Base da scrivania |
| `fermo_usb.stl` | 1 | Fissa la presa USB; si riusa quello del provino |
| `tasti.stl` | 1 | Sette keycap su un piatto, facce sul piatto e steli in alto |
| `cornici_tasti.stl` | 1 | Tre cornici da incollare sul frontale: croce, A/B, MENU |

Per la stampa a colori:

| File in `out/` | Uso |
|---|---|
| `frontale_multicolore.3mf` | Frontale e interno delle orecchie nello stesso oggetto |
| `tasti_multicolore.3mf` | Keycap e legende nello stesso oggetto |
| `frontale_orecchie.stl` | Parte colorata delle orecchie, allineata a `frontale.stl` |
| `tasti_legende.stl` | Legende allineate a `tasti.stl` |
| `orecchie_interno.stl` | Inserti separati per una stampante a un solo colore |

Con i 3MF assegnare i filamenti alle singole parti. Con gli STL multicolore,
caricare insieme guscio e inserti come parti dello stesso oggetto, mantenendo
le origini allineate. Gli inserti separati `orecchie_interno.stl` hanno invece
0,15 mm di gioco per lato e vanno premuti negli incavi dopo la stampa.

Il retro è monocolore. I colori delle anteprime sono indicativi: gusci blu,
orecchie e A/B rosa, croce e MENU bianchi.

### Impostazioni di stampa

Per i gusci, il modello prevede layer da 0,2 mm, quattro perimetri e infill al
20 %. I due ponti sopra gli svasi delle viti sono alti un layer ciascuno:
se si cambia altezza, adeguare `STRATO_PONTE` in `case.py`. Gli STL sono
orientati per stampare senza supporti.

Per i keycap usare layer da 0,12–0,16 mm e infill pieno. Le legende sono incise
per 0,6 mm; in monocolore si possono riempire a mano dopo la stampa.

I gusci entrano dritti su un piatto da 256 × 256 mm. Su 220 × 220 mm occorre
ruotarli di circa 36° e controllare nello slicer lo spazio per skirt o brim.
Il generatore calcola anche l'ingombro sul piatto.

![Keycap orientati per la stampa](preview/tasti_piatto.png)

### Provini

- `provino.stl` ha un foro MX, due fori per il KCD11 e tre torrette M3.
  Le torrette hanno fori da 2,5, 2,7 e 2,9 mm, segnati da una, due e tre tacche.
  Provare la vite senza spaccare la torretta e riportare la misura scelta in
  `FORO_PILOTA_M3`. Controllare anche lo scatto di switch e interruttore.
- `provino_tasti.stl` contiene tre steli con giochi di 0,15, 0,20 e 0,25 mm.
  Il keycap deve entrare con una pressione decisa, restare fermo e sfilarsi
  senza pinze. Impostare il valore scelto in `GIOCO_STELO`, dentro `tasti.py`.
- `provino_usb.stl` riproduce sede e apertura della presa. Provarlo con la
  prolunga vera, `fermo_usb.stl` e il cavo di ricarica che verrà usato.

I keycap sporgono sopra la scocca: 15,4 mm per la croce, 16,6 mm per MENU e
17,2 mm per A/B. Sono tutti cavi, con una gonna che scende attorno allo switch,
e lo stelo è tondo da 5,5 mm come nei keycap commerciali: a fine corsa entra
nell'apertura dello switch. I fori MX fissano gli switch; non guidano il
movimento dei cappucci. Il generatore controlla le distanze a riposo e a fine
corsa.

Lo switch scende di 4 mm, quindi a riposo la gonna resta 4,5 mm sopra la
scocca. Le cornici, alte 5 mm, chiudono quella fessura: la gonna ci sta sempre
dentro e la parte bassa dello switch non si vede. A e B distano 24 mm, quindi
le loro gonne hanno parete da 0,8 mm e restano a 0,6 mm l'una dall'altra; la
loro cornice ha un solo foro per entrambi.

## Presa USB

La prolunga porta la presa sul lato destro. La femmina entra dall'interno,
con la bocca verso l'esterno e il passacavo rivolto al centro. La battuta del
guscio la ferma; il fermo superiore la trattiene con due viti M3 × 8.

| Parte | Ingombro nel modello |
|---|---|
| Maschio | 27 × 13 × 7 mm |
| Sede della femmina | 27 × 13 × 7,5 mm |
| Passacavo | Lunghezza 6 mm, diametro 7,6 mm |
| Cavo tra i passacavi | Lunghezza 100 mm, diametro di progetto 7 mm |
| Apertura USB | 10,4 × 5,2 mm, arretrata di 2 mm dal bordo |

Con il terminale alto 6,5 mm il fermo scende nella sede. Se la bocca non è
centrata nell'apertura, aggiungere un sottile spessore isolante sotto il corpo.
Provare inserimento e sfilamento del caricatore prima di chiudere la console.

Il cavo segue un giro a U sotto A, B e la scheda. La prima curva ha raggio di
progetto 10 mm: va provata con il cavo reale, senza forzare i passacavi.
Montare gli switch con i piedini verso le orecchie per liberare il passaggio.

![Sede della presa e fermo sollevato](preview/presa_usb.png)
![Percorso della prolunga USB](preview/cavo_usb.png)

## Componenti e viti

| Componente | Quantità |
|---|---:|
| Scheda E32R40T | 1 |
| Switch MX | 7 |
| Altoparlante 6 Ω, 1 W | 1 |
| LiPo 1S da 3,7 V, compatibile con il vano | 1 |
| Interruttore KCD11 a due pin | 1 |
| Prolunga USB-C maschio–femmina con cavo morbido da 10 cm | 1 |
| Viti M3 × 6 per la scheda | 4 |
| Viti M3 × 12 per i gusci | 6, più una per il provino |
| Viti M3 × 8 per il fermo USB | 2 |
| Resistenza 10 kΩ per MENU | 1 |
| Spinotti PB1.25 da quattro poli per I2C e SPI | 2 |
| Spinotto PB1.25 da due poli per IO35/IO39 | 1 |
| Filo 26–28 AWG, termorestringente e biadesivo sottile | Quanto serve |

Verificare l'innesto degli spinotti sulla scheda reale. Le viti fanno il filetto
direttamente nella plastica: le teste devono passare nelle sedi. Per la scheda
usare teste di diametro massimo 5,6 mm; per i gusci massimo 6 mm; per il fermo
USB massimo 5,6 mm, alte non più di 3 mm.

## Cablaggio

L'assegnazione dei tasti ai GPIO è nella [guida hardware](../../docs/hardware.md#tasti).
Il profilo firmware da usare con i tasti fisici è `esp32`; `esp32_usb` riceve
invece i comandi dal PC.

Un contatto di ogni switch va al suo GPIO, l'altro al GND comune del connettore
I2C. MENU richiede una resistenza da 10 kΩ fra IO35 e 3,3 V. La presa IO35/IO39
contiene due segnali: IO39 resta libero e non va usato come massa. Anche i
quattro contatti della presa SPI sono segnali; prendere il GND dal connettore I2C.

Lo speaker si collega a SPEAKER. La batteria si collega a BAT, verificando
la polarità effettiva della spina. L'interruttore interrompe il positivo della
batteria. Con l'USB collegata la console può restare accesa anche su OFF;
per ricaricare la batteria attraverso la scheda, l'interruttore deve essere ON.
Fare il cablaggio con USB e batteria scollegate.

`DEEP SLEEP` è disponibile nei menu del gioco. Per riaccendere la scheda si
tiene premuto MENU per tre secondi e si riparte dall'ultimo salvataggio.
L'interruttore scollega la batteria anche dal resto del circuito della scheda.

## Montaggio

1. Provare le viti nei fori con i gusci ancora vuoti. Prefilettare le sei
   colonnine con una M3 × 12 e le quattro torrette della scheda con una M3 × 6.
2. Se si usano gli inserti separati, premerli nelle orecchie. Appoggiare la
   scheda nel frontale con lo schermo verso la finestra e l'USB-C a destra,
   guardando il display. Fissarla con quattro M3 × 6 senza forzare.
3. Inserire gli switch con i piedini verso le orecchie e preparare il cablaggio.
   Tenere i fili lungo i bordi, lontani dalle colonnine e dal percorso USB.
4. Inserire lo speaker nel posteriore, con il foro verso la griglia. La
   scatoletta deve entrare sotto i due dentini senza deformarli; il filo esce
   dalla tacca rivolta al centro.
5. Montare interruttore e batteria. Fissare la cella tra le squadrette con
   biadesivo spesso al massimo 0,5 mm e isolare tutti i collegamenti.
6. Inserire il maschio USB nella scheda, disporre il cavo nel suo percorso e
   fissare la femmina con il fermo e due M3 × 8. Controllare ricarica e
   collegamento al PC prima di chiudere.
7. Accostare i gusci e verificare che nessun filo venga schiacciato. Chiudere
   con sei M3 × 12 dal retro.
8. Premere i keycap sugli steli: frecce verso l'esterno, A in alto, B in basso
   e MENU sotto. Controllare la corsa completa di ogni tasto.
9. Infilare le cornici attorno ai keycap montati: si centrano da sole sui
   tasti. Controllare che ogni tasto scenda senza strisciare, poi incollarle al
   frontale con poca colla, senza farla colare nei fori.

RESET e BOOT si raggiungono dai due fori piccoli sul retro: guardando il retro,
sono a sinistra, RESET in alto e BOOT in basso.

| Interno del frontale | Interno del posteriore |
|---|---|
| ![Frontale](preview/interno_frontale.png) | ![Posteriore](preview/interno_posteriore.png) |

![Vista esplosa](preview/esplosa.png)

| Retro | Console sul supporto |
|---|---|
| ![Retro](preview/retro.png) | ![Supporto](preview/supporto.png) |

## Modificare e rigenerare

I parametri sono all'inizio di `case.py` e `tasti.py`.

| Misura da cambiare | Parametro |
|---|---|
| Batteria e posizione | `BATTERIA`, `BATTERIA_CENTRO` |
| Speaker | `ALTOPARLANTE` |
| Foro del KCD11 | `INTERRUTTORE_FORO` |
| Foro pilota delle viti | `FORO_PILOTA_M3` |
| Incavo e posizione dei tasti | `MX_FORO`, `DPAD`, `TASTO_A`, `TASTO_B`, `TASTO_MENU` |
| Terminali e percorso USB | `USB_MASCHIO`, `USB_FEMMINA`, `USB_PASSACAVO`, `USB_CAVO_*` |
| Orecchie | `ORECCHIE_*` |
| Supporto | `SUPPORTO_ANGOLO`, `SUPPORTO_*` |
| Croce degli steli dei keycap | `GIOCO_STELO` in `tasti.py` |

Servono [uv](https://docs.astral.sh/uv/) e Python 3.11 o 3.12. Dalla cartella
`hardware/case/`:

```sh
uv run make
uv run render
```

`make` esporta STL, STEP e 3MF e controlla geometria e ingombri. Gli STEP
vengono riletti per verificare numero di solidi e volume. `render` genera le
nove anteprime mostrate in questa guida. Per scriverle altrove:

```sh
uv run render --out /percorso/anteprime
```

I controlli possono usare anche lo STEP della scheda. Estrarre il
[modello del produttore](https://www.lcdwiki.com/res/E32R40T/E32R40T_3D.zip)
in `ref/E32R40T_3D.step` oppure indicarlo con `--scheda`:

```sh
uv run make --scheda /percorso/E32R40T_3D.step
```

Dalla radice del repository, eseguire i test con:

```sh
uv run --project hardware/case python -m unittest discover -s hardware/case/tests -v
```

I controlli CAD confrontano le quote del modello. L'innesto dei connettori,
la flessibilità del cavo e le tolleranze della stampa si verificano con i
componenti e i provini.

## Riferimenti

- [Disegno dimensionale E32R40T](https://www.lcdwiki.com/res/E32R40T/E32R40T_Size.pdf),
  per scheda, display e fori di fissaggio.
- [KeyV2](https://github.com/rsheldiii/KeyV2/blob/master/src/functions.scad),
  riferimento per le quote della croce degli steli.
- [Scocca Thingiverse 7361145](https://www.thingiverse.com/thing:7361145),
  usata come confronto per il fissaggio della scheda con quattro viti M3.
