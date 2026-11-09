<img src="assets/icon.svg" width="64" height="64" alt="">

# TOMMI.exe

Mini console ESP32 con un'avventura pixel art. Piano: [`docs/PIANO.md`](docs/PIANO.md) · Storia: [`docs/STORIA.md`](docs/STORIA.md) · Scocca 3D: [`hardware/case/`](hardware/case/README.md)

## Avvio

```sh
pio run -e native -t exec     # simulatore PC (serve SDL2)
pio run -e esp32 -t upload    # scheda ESP32-32E 4" via USB
pio device monitor -e esp32   # log seriale della scheda
```

Tasti nel simulatore: frecce = D-pad, Z/Spazio = A, X/Backspace = B, Invio/Esc = MENU, Ctrl+1…6 = zoom della finestra.

### Scheda senza tasti fisici

Per la prima prova si può usare la tastiera del PC via USB, guardando il gioco
sul display della scheda. Istruzioni: [`docs/prova-scheda.md`](docs/prova-scheda.md).

Durante l'avventura, **MENU** apre la pausa anche mentre parli o scegli una risposta.
La storia resta ferma finché non scegli **RIPRENDI** o premi di nuovo MENU.
**OGGETTI** mostra i post-it, Kuromi, il segnalibro e il biglietto già raccolti;
A apre un oggetto, B torna indietro. **AUDIO** attiva o spegne i suoni e salva la
preferenza, condivisa con il companion e conservata anche con **RIGIOCA**.
Il prologo, il finale e le scene del nome/compleanno mantengono i propri controlli;
nel companion MENU apre il menu del gatto.

Le stanze hanno tre brevi musiche originali in loop, modificabili in
`assets/audio/music/*.mus`. Il finale mantiene il silenzio previsto dalla storia.
Nel simulatore, un quadratino in alto a destra è viola quando parla Bia e rosso
durante la rivelazione dell'Osservatore. Sulla scheda il LED RGB posteriore resta
sempre spento; le spie disegnate sullo schermo continuano a indicare gli enigmi.

Stazione e Osservatore hanno scenografie disegnate con primitive pixel:
pioggia che si attenua dopo l'enigma, orologio che riparte, treno in arrivo con
porte animate, grande occhio che si restringe e si chiude, monitor e cavi.
Gli oggetti alti bloccano soltanto la base: si passa dietro chiome, schienali e
parti superiori, che coprono il personaggio quando è più indietro.
Le animazioni si fermano durante la pausa. I disegni restano visibili sopra
l'ambiente, con dialoghi e scelte in basso quando c'è un'immagine da guardare.

Le ispezioni ripetute degli oggetti decorativi hanno un repertorio di battute coerenti
con lo stato della storia. Dopo le due letture iniziali, le varianti vengono alternate
senza ripetizioni consecutive, usando tutte quelle dell'oggetto prima di ricominciare.
Gli indizi e i comandi degli enigmi restano sempre consultabili.

L'Aula comprende l'enigma degli otto PC, con indizi su ordine delle file e attraversamenti
del corridoio, suggerimenti progressivi di Bia e salvataggio dei PC già accesi.
Dopo la sequenza si cerca il banco del ricordo, restando in piedi accanto ad esso.
