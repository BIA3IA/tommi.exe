# Scocca 3D di TOMMI.exe

Console orizzontale in stile Game Boy Advance per la scheda E32R40T (ESP32-32E,
4.0" 480×320): schermo al centro, croce direzionale a sinistra, A/B in diagonale
a destra, MENU in basso a destra, due orecchie da gatto sul bordo superiore e un
supporto da scrivania separato.

**Stato: prototipo da verificare prima della stampa completa.** I controlli CAD
confrontano gli ingombri impostati nel modello: non confermano da soli le misure
dei componenti comprati. In particolare, batteria, speaker e interruttore hanno
ancora quote da confermare (vedi [Verifica del carrello](#verifica-del-carrello)).
La revisione USB prevede la prolunga deleyCON MK6474 da 50 cm intera. Le misure
dei suoi terminali non sono pubblicate: prima dei gusci stampare e provare anche
`provino_usb.stl` con `fermo_usb.stl` (vedi [Presa di ricarica](#presa-di-ricarica)).

![Fronte](preview/fronte.png)

| Isometrica | Sul supporto | Esplosa |
|---|---|---|
| ![](preview/isometrica.png) | ![](preview/supporto.png) | ![](preview/esplosa.png) |

Altre viste in [`preview/`](preview/): retro, interni dei due gusci, supporto di
lato, keycap montati, sul piatto e dal lato delle legende.
Nelle anteprime i gusci sono blu, A/B rosa e il supporto grigio caldo, solo per
leggerle bene: il colore vero è quello del filamento scelto.

## Misure

- Console chiusa: **218 × 104 × 23,7 mm** (corpo 218 × 84, orecchie alte 22 mm).
- Guscio frontale 9,5 mm, guscio posteriore 14,2 mm.
- Supporto: 100 × 54 × 55 mm, tiene la console a 65°.
- Piatto **256 × 256**: tutto entra dritto.
- Piatto **220 × 220**: i gusci entrano solo **ruotati di circa 36°** (ingombro
  209 × 179 mm). Disattivare skirt e brim, o tenerli molto vicini.

## Generare i file

Serve [uv](https://docs.astral.sh/uv/).

```sh
cd hardware/case
uv run make      # out/*.stl (già orientati per la stampa) e out/*.step + controllo ingombri
uv run render    # anteprime PNG in preview/
```

Per salvare le anteprime altrove, usare `uv run render --out cartella`: in quel
caso `preview/` non viene modificata. Gli STEP esportati vengono riletti per
verificare che conservino solidi e volume.

Test delle esportazioni e dei controlli, dalla radice del repository:

```sh
uv run --project hardware/case python -m unittest discover -s hardware/case/tests -v
```

Il controllo stampa le misure e una lista di verifiche `[ok]` / `[NO]`, ed esce
con errore se qualcosa non torna. Per il controllo completo contro il modello 3D
della scheda, scaricare lo STEP del produttore
([E32R40T_3D.zip](https://www.lcdwiki.com/res/E32R40T/E32R40T_3D.zip)) ed
estrarre `E32R40T_3D.step` in `hardware/case/ref/` (cartella ignorata da git),
oppure passarlo con `--scheda percorso/del/file.step`. Con lo STEP il controllo
impiega circa tre minuti.

## Cosa stampare

| File | Quantità | Orientamento | Supporti |
|---|---|---|---|
| `out/provino.stl` | 1, **per primo** | piatto | no |
| `out/frontale.stl` | 1 | faccia con lo schermo sul piatto | no |
| `out/posteriore.stl` | 1 | retro liscio sul piatto | no |
| `out/supporto.stl` | 1 | base sul piatto | no |
| `out/provino_tasti.stl` | 1, prima dei tasti | già orientato | no |
| `out/provino_usb.stl` | 1, prima dei gusci | fondo sul piatto | no |
| `out/fermo_usb.stl` | 1, riutilizzabile dal provino | faccia piatta sul piatto | no |
| `out/tasti.stl` | 1 piatto da 7 | a testa in giù, stelo in alto | no |
| `out/tasti_legende.stl` | facoltativo | stesso piatto di `tasti.stl` | no |

Pezzi per i colori (vedi [Piano colori](#piano-colori)):

| File | A cosa serve |
|---|---|
| `out/frontale_multicolore.3mf` | guscio frontale + interno delle orecchie, già accoppiati |
| `out/tasti_multicolore.3mf` | keycap + legende, già accoppiati |
| `out/frontale_orecchie.stl` | interno delle orecchie a filo, stessa origine di `frontale.stl` |
| `out/orecchie_interno.stl` | inserti a pressione per le orecchie (senza stampante multicolore) |

Gli STL sono già orientati. Impostazioni consigliate: PLA o PETG, layer 0,2 mm,
4 perimetri (così torrette e colonnine, dove si avvitano le viti, vengono piene),
infill 20 % gyroid, nessun supporto. Le orecchie fanno parte del
contorno, quindi non hanno sbalzi. Gli spigoli sul piatto sono smussati a 45°
anziché raccordati, per lo stesso motivo.

Le orecchie sono alte 22 mm, con il lato esterno curvo, la punta arrotondata
(raggio 2,6) e piegate di 7 mm verso l'esterno. Sono piene per tutto lo spessore
della console: la cavità interna segue solo il corpo, quindi alla base sono
solide per 32 mm di larghezza. Sul fronte hanno un incavo da 1,2 mm per
l'interno rosa, a 1,5 mm o più dal bordo.

Il retro è liscio, senza scritte, cuori, zampine decorative o incavi per inserti.
Restano la griglia dello speaker, le viti e i fori di accesso a RESET e BOOT.
Il guscio posteriore si stampa in un solo colore, senza cambi di filamento.

La zampa del pulsante MENU e della griglia usa lo stesso profilo: cuscinetto
centrale a tre lobi, con una piccola rientranza alla base, e quattro dita ovali
inclinate. Sulla griglia sono **cinque aperture sagomate**, anziché una trama di
forellini tondi. Il disegno mantiene le proporzioni della zampa senza schiacciarla
per riempire il rettangolo dello speaker.

Dietro la griglia un incavo da **0,5 mm** collega l'intera faccia dello speaker
alle aperture; quattro appoggi da Ø **1,8 mm** tengono la scatoletta alla quota
originale, evitando che si appoggi sul fondo dell'incavo e chiuda il passaggio.
La parete esterna resta spessa **1,5 mm**, con almeno **0,8 mm**
di plastica tra i cuscinetti. La griglia si stampa a faccia in giù senza supporti.

Tolleranze: 0,2 mm tra i gusci e 0,6 mm attorno alla finestra dello schermo.
I fori per le viti, il foro dell'interruttore e quelli degli switch dipendono
dalla stampante. Per questo esiste il **provino**, che contiene:

- un foro MX 14 × 14 su placca da 1,5 mm: lo switch deve entrare a scatto e non ballare;
- tre torrette con fori pilota da Ø 2,5, 2,7 e 2,9 mm (una, due e tre tacche sul
  lato): avvitare una M3 × 12 in ognuna e scegliere quella in cui la vite entra
  con un certo sforzo, tiene stretta e non spacca la torretta;
- due fori per il KCD11, 13,0 × 9,0 e 13,4 × 9,4 mm, su pannello da 1,6 mm.

Riportare il valore migliore in `case.py` (`MX_FORO`, `FORO_PILOTA_M3`,
`INTERRUTTORE_FORO`) e rigenerare.

## Presa di ricarica

La presa USB-C della scheda resta dov'è. Una
[prolunga deleyCON MK6474 da 50 cm](https://www.amazon.it/dp/B0FXXNRQLL),
maschio–femmina, la porta sul lato destro. Non tagliare il cavo.
Il vecchio tunnel è stato eliminato: nel posteriore ci sono la sede della
femmina, una battuta anteriore, un fermo rimovibile e due ancoraggi per fascette.
Il frontale non ha più la vecchia apertura USB.

Il fermo si avvita con **due M3 × 8**, testa cilindrica Ø ≤ 5,6 mm e alta ≤ 3 mm.
È inclinato in pianta per lasciare spazio ai tasti e alle viti dei gusci.
Stampare il fermo pieno, layer 0,16–0,20 mm. Le viti servono a trattenere la
presa: non stringerle fino a deformare il corpo del connettore o il fermo.

**Gli ingombri seguenti sono limiti di progetto, non misure certificate del
deleyCON.** L'inserzione conferma modello, lunghezza e funzioni, ma non dà
le quote dei corpi, del passacavo o il raggio minimo di curvatura.

| Parte | Spazio previsto |
|---|---|
| Maschio, dal bordo della presa della scheda all'inizio del tratto flessibile | 28 × 13 × 7 mm |
| Femmina, compreso il passacavo rigido | 32 × 13 × 7,5 mm |
| Cavetto flessibile | diametro massimo ipotizzato 4,4 mm |
| Curva in uscita dal maschio | raggio in pianta 11 mm, con discesa verso il retro |
| Raccolta attorno alla batteria | due livelli, profilo 102 × 46 mm con raggio 15 mm |

`provino_usb.stl` riproduce la sede e la parete d'accesso; usare lo stesso
`fermo_usb.stl` che andrà poi nella console. Inserire la femmina dall'interno,
con la bocca verso l'esterno e il cavetto verso il centro. Centrare la bocca
nell'apertura usando, se servono, sottili spessori di gomma isolante sotto e ai
lati del corpo. Il fermo può scendere per accogliere corpi alti da 6 a 7,5 mm.
Se il corpo è più corto della sede, riempire il gioco contro la battuta
posteriore con uno spessore isolante, senza schiacciare il passacavo.
La tacca posteriore lascia uscire il cavetto; i due fori del fermo sono per le viti.

Provare il cavo di ricarica che verrà usato davvero: deve entrare fino in fondo,
funzionare e sfilarsi senza muovere la femmina. Provare anche la curva del
maschio senza piegare il tratto rigido. Se qualcosa forza o non raggiunge il
connettore, aggiornare le quote e ripetere il provino prima dei gusci.

Il cavo in eccesso ha uno spazio riservato attorno alla batteria, sotto la
scheda. Due fascette larghe al massimo 2,5 mm e spesse al massimo 0,8 mm passano
negli ancoraggi e nelle scanalature del fondo, senza forarlo. Chiuderle solo
quanto basta a tenere raccolto il cavo. Devono restare liberi viti, piedini
degli switch, connettori, batteria e interruttore.

![Sede USB e fermo](preview/presa_usb.png)
![Spazi riservati al cavo](preview/raccolta_usb.png)

La seconda immagine mostra **inviluppi di spazio**, non un percorso continuo
già verificato per tutti i 50 cm. I controlli CAD verificano terminali,
curva iniziale e spazio delle spire con gli ingombri ipotizzati. La disposizione
reale, la flessibilità del cavetto e la chiusura senza schiacciarlo vanno
provate prima di considerare questa revisione pronta per la stampa definitiva.

## Keycap stampati

![Keycap sul piatto](preview/tasti_piatto.png)

Sette keycap a tema in `out/tasti.stl`, tutti su un piatto:

- **croce**: quattro tasti quadrati da 18 mm con una freccia incisa, che insieme
  formano la croce. Hanno la gonna, come i keycap normali;
- **A e B**: tondi da Ø 22,4 mm con la lettera incisa;
- **MENU**: quadrato da 18 mm con angoli arrotondati, con la stessa zampetta della griglia sul retro.

A, B e MENU non hanno gonna: sono "sospesi" sopra lo switch. Una gonna tonda o
stretta, scendendo di 4 mm, urterebbe gli angoli dell'alloggiamento quadrato
dello switch. Il controllo verifica le altezze:

| Tasto | Sommità a riposo | A fine corsa (4 mm) | Margine |
|---|---|---|---|
| Croce | 12,4 mm sopra la scocca | 8,4 mm | la gonna resta 0,8 mm sopra la scocca; 0,5 mm di gioco attorno all'alloggiamento, anche agli angoli |
| MENU | 13,6 mm | 9,6 mm | il fondo passa 0,4 mm sopra l'alloggiamento |
| A, B | 14,2 mm | 10,2 mm | il fondo passa 0,4 mm sopra l'alloggiamento |

I fori quadrati da 14 × 14 mm fissano il **meccanismo MX**, non guidano i keycap.
A e B restano tondi, ma sono stati allargati a Ø 22,4 mm e leggermente distanziati
per coprire gli angoli dell'alloggiamento da 15,6 mm senza toccarsi. MENU è da
18 mm con raggi di 1,5 mm: copre anch'esso gli angoli del suo switch.
Il controllo verifica copertura, distanza tra i cappucci, distanza dal bordo
della console e corsa completa. I keycap sporgono da 12,4 a 14,2 mm a riposo:
non sono pulsanti a filo scocca.

Tra un keycap e l'altro resta almeno 1 mm; dalla cornice dello schermo almeno
4,3 mm.

**Stampa.** Layer 0,12–0,16 mm, infill 100 % (oppure almeno 4 perimetri:
a queste dimensioni è quasi lo stesso), nessun supporto, piatto pulito perché
la faccia superiore è quella appoggiata. Lo stelo ha alla base un colletto a 45°
che lo rinforza, e all'imbocco della croce un invito che aiuta l'inserimento. Il
PLA va bene. Il PETG è più tenace e perdona di più se lo stelo è un po' stretto,
ma lascia la superficie un po' più lucida e filante.

**Legende a due colori.** Frecce, lettere e zampa sono incise per 0,6 mm sulla
faccia che tocca il piatto. I modi per colorarle sono descritti nel
[Piano colori](#piano-colori).

**Scegliere il gioco dello stelo.** La croce femmina segue le misure di
[KeyV2](https://github.com/rsheldiii/KeyV2/blob/master/src/functions.scad):
braccio orizzontale 4,03 × 1,25 mm e verticale 1,15 × 4,23 mm, stelo esterno
7,2 × 5,5 mm, profondità 4 mm, di cui 3,6 occupati dalla croce dello switch. Il
gioco `GIOCO_STELO` (0,20 mm) allarga la croce: tutto sulla lunghezza dei bracci,
un terzo sulla larghezza, come fa KeyV2. Prima dei tasti stampare
`out/provino_tasti.stl`. Sono tre dischetti con lo stelo, segnati da una, due e
tre tacche: 0,15, 0,20 e 0,25 mm. Infilarli su uno switch: quello giusto entra
con una pressione decisa, non cade capovolgendo lo switch e si sfila senza
pinze. Riportare il valore in `GIOCO_STELO` (in `tasti.py`) e rigenerare. Se
anche 0,15 è largo, provare 0,10. Se 0,25 è ancora troppo duro, 0,30.

## Piano colori

Palette suggerita, la stessa delle anteprime:

| Parte | Colore | File |
|---|---|---|
| Gusci frontale e posteriore | blu | `frontale`, `posteriore` |
| Interno delle orecchie | rosa | `frontale_orecchie` oppure `orecchie_interno` |
| Croce | bianco, frecce blu | `tasti` + `tasti_legende` |
| A e B | rosa, lettere bianche | `tasti` + `tasti_legende` |
| MENU | bianco, zampetta rosa | `tasti` + `tasti_legende` |
| Supporto | bianco o grigio | `supporto` |

![Retro liscio](preview/retro.png)
![Orecchie](preview/orecchie.png)

### Con stampante multicolore (AMS, MMU, Prusa XL…)

Aprire `frontale_multicolore.3mf` e `tasti_multicolore.3mf` e assegnare un
filamento a ogni parte. Oppure caricare insieme `frontale.stl` e
`frontale_orecchie.stl`, o `tasti.stl` e `tasti_legende.stl`, come un unico oggetto
con più parti. Le origini sono già allineate.

Gli inserti colorati occupano i primi 1,2 mm sulle orecchie e i primi 0,6 mm sui
keycap. Il retro usa soltanto `posteriore.stl`: è liscio e monocolore.

### Con un solo estrusore

- **Interno delle orecchie:** stampare a parte `orecchie_interno.stl` nel suo
  colore, con la faccia liscia sul piatto. Gli inserti sono 0,15 mm più piccoli
  dell'incavo per lato. Premerli dentro; se ballano, usare una goccia di colla.
- **Keycap, con un cambio filamento.** Stessa idea, con le legende profonde 0,6 mm:
  colore della legenda sul primo layer che inizia a 0,6 mm (con layer da 0,12 è
  quello "0.72"), poi di nuovo il colore del tasto due layer dopo. Un cambio vale
  per tutto il piatto. Per avere lettere bianche su A/B e frecce blu sulla croce,
  dividere il piatto nello slicer e stampare A e B a parte.
- **In alternativa, a mano:** un pennarello acrilico a punta fine (Uniposca PC-1M
  o PC-3M) riempie bene incavi da 0,6–1,2 mm. Passare il pennarello, aspettare un
  minuto e togliere l'eccesso dalla superficie con un panno appena umido o un
  cotton fioc con un po' d'alcol. Con il PETG la vernice tiene meno: fissare con
  uno spray trasparente opaco.

## Minuteria

| Cosa | Quantità | Dove |
|---|---|---|
| Viti M3 × 6, testa cilindrica (ISO 4762 / DIN 912) Ø ≤ 5,6 | 4 | scheda, nelle torrette del guscio frontale |
| Viti M3 × 12, testa cilindrica o bombata Ø ≤ 6 | 6 | chiusura, dal retro nelle colonnine |
| Vite M3 × 12 in più | 1 | per provare i fori del provino |
| Viti M3 × 8, testa cilindrica Ø ≤ 5,6 mm, alta ≤ 3 mm | 2 | fermo della presa USB |
| Prolunga USB-C deleyCON MK6474, 50 cm | 1 | dalla scheda alla presa esterna |
| Fascette, larghezza ≤ 2,5 mm e spessore ≤ 0,8 mm; spessori di gomma isolante | 2 + quanto serve | raccolta cavo e centraggio della presa |
| Switch MX (keycap stampati, vedi sotto) | 7 | |
| Interruttore a bilanciere KCD11 2 pin | 1 | bordo superiore, a destra |
| Altoparlante a scatoletta 6 Ω 1 W (kit Waveshare ESP32-C6-LCD-1.69) e LiPo 1100 mAh (JST 1,25) | 1 + 1 | |
| Resistenza 10 kΩ | 1 | pull-up di MENU (IO35) verso 3,3 V |
| Biadesivo sottile (spessore ≤ 0,5 mm), filo 26–28 AWG | | fissaggio batteria e cablaggio |
| Piedini in gomma per il supporto | 4 | facoltativi |

Niente inserti a caldo: le viti si filettano da sole nella plastica, dentro fori
pilota da Ø 2,7 mm a disegno. I fori stampati escono di solito 0,1–0,2 mm più
stretti, quindi in pratica sono circa 2,5–2,6 mm. È il valore indicato per M3 in
plastica rigida come il PLA ([tabella Accu](https://accu-components.com/us/p/505-selftapping-threaded-insert-pilot-hole-size-charts-for-metal-plastic-wood):
2,5 mm; [Rigid Prints](https://rigid-prints.pages.dev/design-guide/holes-bosses-threads):
diametro della vite meno 0,4 mm). Il provino serve a confermarlo.

- Torrette della scheda: Ø esterno 8 mm, foro profondo 5,5 mm. La M3 × 6, dopo
  aver attraversato il PCB, ha 4,4 mm di filetto e la punta resta 1,1 mm prima del
  fondo. Sopra rimangono 1,35 mm di plastica: la faccia frontale non si buca.
- Colonnine di chiusura: Ø esterno 7,5 mm nel frontale, foro profondo 6,5 mm. La
  M3 × 12 entra dallo svaso del retro (Ø 6,4, profondo 7,7 mm) e ha 5,5 mm di
  filetto, con 1 mm di margine sul fondo. Nel guscio posteriore le colonnine sono
  da Ø 9 mm, perché contengono lo svaso della testa.

In alternativa vanno bene le **viti autofilettanti per plastica** da 3 mm (tipo
PT o WN 1452 K30, oppure le comuni "viti per plastica" a testa cilindrica) nelle
stesse lunghezze, 6 e 12 mm. Hanno un filetto più largo, fatto apposta per la
plastica: tengono meglio e si possono svitare più volte. Se il provino le trova
troppo dure nel foro da 2,7, usare 2,9.

Perché solo viti e niente incastri a scatto: con i gusci stampati a faccia in giù,
le linguette di un incastro verrebbero verticali e si fletterebbero proprio tra
uno strato e l'altro, il punto più debole del PLA. Si spezzerebbero o
cederebbero col tempo, e andrebbero tarate con più stampe di prova. Sei viti sono
più semplici e permettono di riaprire la console per cambiare la batteria.

## Cablaggio

Usare due spinotti **PB1.25 da 4 poli** (I2C e SPI) e uno **PB1.25 da 2 poli**
(IO35/IO39). Leggere le sigle sulla scheda per assegnare i fili: i colori del kit
non stabiliscono la funzione del contatto. Saldare con USB e batteria scollegate.

| Tasto | GPIO | Presa |
|---|---|---|
| SU | IO25 | I2C, sigla SCL |
| GIÙ | IO32 | I2C, sigla SDA |
| SINISTRA | IO21 | SPI, sigla CS |
| DESTRA | IO18 | SPI, sigla SCK |
| A | IO19 | SPI, sigla MISO |
| B | IO23 | SPI, sigla MOSI |
| MENU | IO35 | IO35/IO39 |

Un contatto metallico di ogni switch va al suo GPIO; l'altro va alla **massa
comune GND**, presa dal connettore I2C. I due contatti dello switch sono
intercambiabili. Il perno in plastica non va saldato.

Collegare una sola resistenza **10 kΩ** tra **IO35** e **3,3 V** del connettore
I2C. La presa IO35/IO39 contiene due segnali, **nessuna massa**: lasciare IO39
libero e isolare il suo filo. Anche i quattro contatti della presa SPI sono
segnali: la massa dei relativi switch viene sempre dal GND comune.

Lo speaker già funzionante resta nella presa **SPEAKER**. La LiPo 1S da 3,7 V
va nella presa **BAT**, dopo avere verificato che la polarità della spina
corrisponda ai segni + e − della scheda. L'interruttore a due pin interrompe
soltanto il positivo della batteria. Con USB collegata la console può rimanere
accesa anche se l'interruttore è OFF; per ricaricare la batteria, l'interruttore
deve essere ON.

Per leggere i tasti cablati servirà il firmware **esp32**; il profilo
**esp32_usb** usato nella prova con la tastiera del PC li esclude. In questa
revisione della scocca non viene caricato alcun firmware sulla scheda.

## Montaggio

Se gli interni delle orecchie sono stampati a parte, premerli negli incavi per
primi, con il guscio appoggiato su un panno.

1. **Prefilettare i fori.** Avvitare e svitare una volta una M3 × 12 in ciascuna
   delle 6 colonnine del guscio frontale, tenendola dritta. Fare lo stesso con una
   M3 × 6 nelle 4 torrette attorno alla finestra. Così il filetto si forma prima,
   con il guscio ancora vuoto, e dopo le viti entrano senza sforzare la scheda.
2. **Scheda.** Togliere la pellicola dal touch, appoggiare la scheda nel guscio
   frontale con lo schermo verso la finestra e **l'USB-C verso destra** (guardando
   lo schermo), poi avvitare le 4 M3 × 6. Basta che la scheda non si muova:
   stringendo troppo il filetto nella plastica si rovina. Tra cornice e
   touch restano 0,3 mm d'aria, così il resistivo non registra tocchi fantasma.
3. **Switch e cavi.** Inserire i 7 switch dal davanti fino allo scatto, tutti con
   i **piedini rivolti verso l'alto** (verso le orecchie), per lasciare libera
   l'uscita della prolunga USB sotto B. Ogni switch va tra il suo
   GPIO e GND (vedi [Cablaggio](#cablaggio)). I GPIO sono sui
   connettori JST del bordo superiore della scheda (I2C: 25 e 32; SPI: 18, 19, 21
   e 23; IO35). MENU richiede la resistenza da 10 kΩ verso il 3,3 V del
   connettore I2C. Far correre i fili lungo i bordi, lontano dai terminali e dalla
   curva iniziale della prolunga USB.
4. **Altoparlante.** La scatoletta va nel recinto del guscio posteriore, dietro
   la croce, con il **foro del suono verso la griglia a zampa**. L'incavo interno
   sotto la scatoletta lascia passare il suono verso le cinque aperture anche
   quando il foro dello speaker è decentrato.
   Spingerla giù finché i due dentini sui lati lunghi scattano sopra il bordo:
   non serve colla. Il filo esce dalla tacca sul lato corto verso il centro e va
   al connettore SPEAKER. Se la scatoletta misurata è diversa, aggiornare
   `ALTOPARLANTE` (con 0,3 mm di gioco già compreso nel recinto).
5. **Batteria e interruttore.** Far scattare il KCD11 dall'esterno nel foro del
   bordo superiore. Tagliare il **filo rosso** della batteria e farlo passare
   dall'interruttore: batteria → KCD11 → connettore BAT. Isolare con
   termorestringente. Fissare la batteria tra le quattro squadrette con biadesivo
   spesso al massimo **0,5 mm**. Non usare velcro o spugna spessa sotto la cella:
   ridurrebbero il margine dai componenti. Il JST va verso il connettore BAT,
   sul bordo inferiore della scheda.
6. **Prolunga USB.** Dopo la prova della sede, inserire il maschio nella scheda.
   Posizionare la femmina nella sede del retro, con gli spessori già provati,
   e fissarla con `fermo_usb.stl` e due M3 × 8. Raccogliere il cavetto intero
   attorno alla batteria e fermarlo con le due fascette, lasciando gioco ai
   terminali. Verificare carica e collegamento al PC prima di chiudere.
7. **Chiusura.** Controllare che nessun filo passi sopra le colonnine e che il
   cavo USB non venga schiacciato, accostare i gusci (il bordino del retro centra
   il frontale) e chiudere con
   le 6 M3 × 12 dal retro, senza forzare.
8. **Keycap.** Premerli dritti sugli switch: le frecce puntano verso l'esterno
   della croce, A in alto a destra, B in basso a sinistra, MENU sotto. Per
   toglierli si tirano dritti, meglio con un estrattore a filo.

Per riaprire, ad esempio per cambiare la batteria, basta svitare le 6 viti del
retro. Quando si richiude conviene girare prima la vite all'indietro finché si
sente il piccolo scatto con cui ritrova il filetto, e solo dopo avvitarla. Così
non se ne taglia uno nuovo e il foro dura molte aperture.

**USB-C.** Il caricatore si collega alla femmina fissata sul lato destro, senza
attraversare l'impugnatura. La sede è arretrata di 2 mm, con un incavo esterno
per il corpo della spina. Nel supporto il lato destro resta libero. Confermare
l'inserimento completo della spina sul provino USB.

**RESET e BOOT** si premono con una graffetta dai due fori piccoli sul retro, a
sinistra guardando il retro: in alto RESET, in basso BOOT. Il LED RGB della
scheda è coperto dalla batteria; il firmware lo tiene comunque spento.

## Prima di stampare: due verifiche sulla scheda

- **Verso dell'immagine.** Il modello presume che, con `lcd.setRotation(1)`,
  l'immagine del gioco sia dritta tenendo l'USB-C a destra. Basta accendere la
  scheda e controllare. Se fosse capovolta, conviene cambiare la rotazione nel
  firmware (`setRotation(3)` in `src/platform/esp32/platform_esp32.cpp`,
  verificando anche il touch) invece di ridisegnare la scocca.
- **Ingombro dei JST.** Sono previsti 7 mm oltre il bordo della scheda per spine e
  fili, sopra e sotto.

## Verifica del carrello

Controllo del **9 novembre 2026** sui link indicati da Bia. Le descrizioni dei
venditori sono riportate come tali, senza considerarle disegni dimensionali
certificati.

| Componente | Riscontro | Stato rispetto alla scocca attuale |
|---|---|---|
| [Viti B0DR1ZTWWX](https://www.amazon.it/dp/B0DR1ZTWWX) | La confezione dichiara M3×6 e M3×12, rispettivamente 55 e 30 pezzi. | Lunghezze corrette: 4 M3×6 per la scheda e 6 M3×12 per chiudere, più una per il provino. Verificare la testa: Ø ≤ 5,6 mm sulla scheda, Ø ≤ 6 mm per chiudere. Niente inserti in ottone. |
| [Interruttore VEXUNGA B0CSJTHZHR](https://www.amazon.it/dp/B0CSJTHZHR) | Variante **Mini Interruttore 2 Pin – Nero**, ON/OFF; il venditore dichiara un foro di circa **13 × 9 mm** e un ingombro totale di 15 × 10 × 20 mm. | Il foro CAD è ora **13 × 9 mm**, come dichiarato dal venditore. Il provino offre anche 13,4 × 9,4 mm. Sono riservati **21 mm dietro il pannello**: 18 mm indicati nel disegno del venditore fino ai terminali, più spazio per i fili. L'innesto a scatto va confermato col provino. I 3 A/250 V e 6 A/125 V dichiarati sono valori **AC**, non una portata DC verificata. |
| [Resistenze BOJACK B08FD1XVL6](https://www.amazon.it/dp/B08FD1XVL6) | Assortimento che include 10 kΩ, ¼ W. | Adatto: serve una sola resistenza, tra IO35 e 3,3 V. |
| [Kit saldatore B09B3GRVTM](https://www.amazon.it/dp/B09B3GRVTM) | Il venditore dichiara saldatore regolabile da 80 W, spina EU, punte, stagno, pompetta e supporto con spugna. | Dotazione adatta al cablaggio; non è un componente da inserire nella scocca. |
| [Kit cavetti B0D33JCWM2](https://www.amazon.it/dp/B0D33JCWM2) | Include corpi e fili precablati SH1.0 e PB1.25/PicoBlade, anche da 2 e 4 poli. | Usare i **PB1.25**, non gli SH1.0. Il confronto delle quote nello STEP ufficiale con il disegno Molex PicoBlade 53261 è coerente: corpi da 4,25 mm a 2 poli, 6,75 mm a 4 poli e profondità 4,2 mm. È un'identificazione geometrica, non un codice componente dichiarato da LCDwiki: confermare l'innesto sul pezzo reale. Servono due cavetti da 4 poli e uno da 2 poli per i tasti. |
| [Switch B0H2HPJPKW](https://www.amazon.it/dp/B0H2HPJPKW) | Descritti come compatibili Cherry MX, blu, 3 pin; la descrizione del rumore è contraddittoria. | Compatibili come principio elettrico e attacco previsto. Foro da 14 mm e innesto dei keycap devono essere provati: mancano quote complete di questo modello. I 3 pin indicano normalmente due contatti metallici più il perno plastico. |
| [Batterie B0HBQBDXJ5](https://www.amazon.it/dp/B0HBQBDXJ5) | Variante selezionata **2pcs 1100mAh**, ma titolo e descrizione indicano 2000 mAh e **65 × 35 × 10 mm**; dichiarati 3,7 V, 1S, protezione e connettore Micro JST 1,25. | Il vano CAD accoglie ora l'ingombro dichiarato **65 × 35 × 10 mm**, con 1 mm di gioco per lato. È spostato di 5 mm per evitare il modulo ESP32 e lascia **1,55 mm** sotto i componenti. Con biadesivo da 0,5 mm rimangono 1,05 mm di aria. Se la variante 1100 mAh è più piccola si fissa con lo stesso biadesivo sottile. Capacità effettiva, forma della spina e polarità restano da confermare: le informazioni del venditore sono contraddittorie. |

La [documentazione LCDwiki della E32R40T](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display)
conferma l'ingresso per una LiPo da 3,7 V e la ricarica sulla scheda (corrente
effettiva dichiarata 290 mA). Non specifica la famiglia commerciale delle spine.
Il confronto geometrico con il [disegno ufficiale Molex PicoBlade 53261](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/532/53261/532610271_sd.pdf)
consente di scegliere i PB1.25 del kit: le larghezze e la profondità del corpo
coincidono con quelle delle prese rappresentate nello STEP della scheda. Questo
rende il kit coerente con il modello ufficiale, ma non certifica eventuali
varianti della scheda o dei connettori spediti dal venditore.

Per i tasti, i GPIO 25/32/21/18/19/23/35 corrispondono a quelli esposti e al
firmware. IO35 richiede il pull-up esterno da 10 kΩ; la microSD resta inutilizzata
perché condivide dei pin. Con i tasti saldati serve il profilo **esp32**: quello
**esp32_usb** caricato per la prova esclude gli ingressi dei tasti fisici.

Lo **speaker già posseduto** si collega e funziona, come confermato dalla prova
fisica; questo non ne conferma le misure nel vano stampato. `ALTOPARLANTE` resta
una stima di **22 × 16 × 7 mm**. La tasca e i dentini a scatto non possono essere
garantiti senza misure o una prova di montaggio.

Prima di stampare i gusci completi, confermare ingombro effettivo e polarità
della batteria, verificare gli spinotti e provare
`provino.stl`, `provino_tasti.stl` e `provino_usb.stl` con i componenti reali.
La prolunga va provata intera: dimensioni dei terminali e flessibilità del
cavetto non sono confermate dal solo annuncio.

## Parametri da aggiornare dopo le misure

Tutti in cima a `case.py`; poi `uv run make` ricontrolla gli ingombri.

| Cosa misurare | Parametro | Valore attuale |
|---|---|---|
| Batteria: lunghezza, larghezza, spessore (con il circuito di protezione) | `BATTERIA` | 65 × 35 × 10 mm (ingombro dichiarato B0HBQBDXJ5) |
| Posizione della batteria, se serve spostarla | `BATTERIA_CENTRO` | (5, 0) mm: 5 mm verso destra guardando il fronte |
| Altoparlante: lunghezza, larghezza, spessore della scatoletta | `ALTOPARLANTE` | 22 × 16 × 7 mm (abbondante per una scatoletta da circa 20 × 14 × 6) |
| Foro dell'interruttore (dal provino) | `INTERRUTTORE_FORO` | 13,0 × 9,0 mm |
| Foro pilota delle viti (dal provino) | `FORO_PILOTA_M3` | Ø 2,7 mm |
| Corpo maschio esterno, compreso il passacavo rigido | `USB_MASCHIO` | 28 × 13 × 7 mm, ipotesi |
| Corpo femmina, compreso il passacavo rigido | `USB_FEMMINA` | 32 × 13 × 7,5 mm, ipotesi |
| Cavetto e curve | `USB_CAVO_DIAMETRO`, `USB_CURVA_RAGGIO`, `USB_RACCOLTA` | 4,4 mm; raggio iniziale 11 mm; raccolta 102 × 46, raggio 15 mm, ipotesi |
| Ingresso della spina esterna | `USB_APERTURA`, `USB_ACCESSO` | 10,4 × 5,2 mm; incavo 17 × 11 mm |

La batteria deve restare almeno 0,5 mm sotto i componenti della scheda. Con lo
spessore di 10 mm restano 1,55 mm senza adesivo, oppure **1,05 mm** con
biadesivo da 0,5 mm. Oltre 11 mm il controllo segnala `[NO]` e
bisogna aumentare `PROFONDITA`.

Altri parametri utili: forma e posizione delle orecchie (`ORECCHIE_*`), tasti
(`DPAD`, `TASTO_A`, `TASTO_B`, `TASTO_MENU`, `PASSO_DPAD`), angolo del supporto
(`SUPPORTO_ANGOLO`), keycap (`tasti.py`: altezze, forme, gioco dello stelo).

## Da dove vengono le misure

- Contorno, fori (4 × Ø 3,2 a 104,11 × 53,28 mm), area visibile e spessori:
  [disegno LCDwiki](https://www.lcdwiki.com/res/E32R40T/E32R40T_Size.pdf).
- Posizione e altezza di USB-C, JST, RESET/BOOT e modulo ESP32: STEP del produttore.
- Switch MX: foro 14 × 14 su placca da 1,5 mm, corpo 15,6 mm, 5 mm sotto la placca
  più 3,3 mm di piedini.
- VEXUNGA B0CSJTHZHR: il venditore dichiara un foro di circa 13 × 9 mm.
  Il suo disegno indica 18 mm fino ai terminali, con circa 7 mm di linguette.
  Sono riservati 21 mm dietro il pannello per terminali e fili; il provino
  verifica l'innesto reale nella plastica stampata.
- La scocca di riferimento su Thingiverse (thing:7361145, CC BY-NC-SA) è servita
  solo come confronto: anche lì la scheda è fissata con 4 viti M3 nei suoi fori.
  La geometria qui è disegnata da zero.
